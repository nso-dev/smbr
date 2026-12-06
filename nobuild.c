/* nobuild.c — one-file build for smbr.
   cc -o nobuild nobuild.c && ./nobuild
   Same shape as Jefferson's cfl nobuild: rebuild yourself, then CMD(). */
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static const char *cc(void)
{
    const char *c = getenv("CC");
    return c && c[0] ? c : "cc";
}

static void info(const char *fmt, ...)
{
    va_list ap;
    fputs("[INFO] ", stderr);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
}

static void panic(const char *fmt, ...)
{
    va_list ap;
    fputs("[ERRO] ", stderr);
    va_start(ap, fmt);
    vfprintf(stderr, fmt, ap);
    va_end(ap);
    fputc('\n', stderr);
    exit(1);
}

static void cmd(char *const *argv)
{
    pid_t pid;
    int status;
    int i;

    fputs("[INFO] CMD:", stderr);
    for (i = 0; argv[i]; i++)
        fprintf(stderr, " %s", argv[i]);
    fputc('\n', stderr);

    pid = fork();
    if (pid < 0)
        panic("fork: %s", strerror(errno));
    if (pid == 0) {
        execvp(argv[0], argv);
        panic("exec %s: %s", argv[0], strerror(errno));
    }
    if (waitpid(pid, &status, 0) < 0)
        panic("wait: %s", strerror(errno));
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0)
        panic("command failed (%d)", WIFEXITED(status) ? WEXITSTATUS(status) : -1);
}

static int newer(const char *a, const char *b)
{
    struct stat sa, sb;
    if (stat(a, &sa) != 0)
        return 0;
    if (stat(b, &sb) != 0)
        return 1;
    return sa.st_mtime > sb.st_mtime;
}

static void rebuild_self(int argc, char **argv)
{
    if (!newer("nobuild.c", argv[0]))
        return;
    info("REBUILD %s", argv[0]);
    rename(argv[0], "nobuild.old");
    {
        char *av[] = {(char *)cc(), "-o", argv[0], "nobuild.c", NULL};
        cmd(av);
    }
    execv(argv[0], argv);
    panic("re-exec: %s", strerror(errno));
    (void)argc;
}

static void ensure_dir(const char *path)
{
    if (mkdir(path, 0755) != 0 && errno != EEXIST)
        panic("mkdir %s: %s", path, strerror(errno));
}

static const char *cflags[] = {
    "-std=c23", "-O3", "-Wall", "-Wextra", "-Werror",
    "-fPIC", "-fvisibility=hidden",
    "-D_POSIX_C_SOURCE=200809L", "-D_DEFAULT_SOURCE",
    "-D_FORTIFY_SOURCE=2",
    "-Icore", "-Iinclude",
    NULL
};

static const char *core_src[] = {
    "core/sha1.c", "core/ppu.c", "core/apu.c",
    "core/smb.c", "core/state.c", "core/smb_code.c",
    NULL
};

static int raylib_header(void)
{
    char *av[] = {
        (char *)cc(), "-std=c23", "-x", "c", "-c", "-", "-o", "/dev/null", NULL
    };
    pid_t pid;
    int status;
    int pipefd[2];

    if (pipe(pipefd) != 0)
        return 0;
    pid = fork();
    if (pid < 0)
        return 0;
    if (pid == 0) {
        int devnull = open("/dev/null", O_WRONLY);
        dup2(pipefd[0], 0);
        if (devnull >= 0) {
            dup2(devnull, 2);
            close(devnull);
        }
        close(pipefd[0]);
        close(pipefd[1]);
        execvp(av[0], av);
        _exit(127);
    }
    close(pipefd[0]);
    {
        const char *src = "#include <raylib.h>\n";
        size_t len = strlen(src);
        if (write(pipefd[1], src, len) != (ssize_t)len) {
            close(pipefd[1]);
            waitpid(pid, &status, 0);
            return 0;
        }
    }
    close(pipefd[1]);
    if (waitpid(pid, &status, 0) < 0)
        return 0;
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

static void compile_one(const char *src, const char *obj, int module)
{
    char *av[40];
    int n = 0;
    int i;
    const char *nso = getenv("NSO_DIR");
    const char *rayver = getenv("SMBR_RAYLIB_VERSION");

    if (!newer(src, obj) && !newer("core/smb.h", obj) && !newer("core/smb_const.h", obj))
        return;
    av[n++] = (char *)cc();
    av[n++] = "-c";
    if (module && nso && nso[0]) {
        static char inc[512];
        snprintf(inc, sizeof inc, "-I%s/systems", nso);
        av[n++] = inc; /* NSO's host ABI must take precedence over the fallback header. */
    }
    for (i = 0; cflags[i]; i++)
        av[n++] = (char *)cflags[i];
    if (module) {
        static char version_flag[256];
        av[n++] = "-Imodule";
        if (rayver && rayver[0]) {
            snprintf(version_flag, sizeof version_flag, "-DRAYLIB_VERSION=\"%s\"", rayver);
            av[n++] = version_flag;
        }
    }
    av[n++] = "-o";
    av[n++] = (char *)obj;
    av[n++] = (char *)src;
    av[n++] = NULL;
    cmd(av);
}

static void build_core(void)
{
    int i;
    ensure_dir("build");
    for (i = 0; core_src[i]; i++) {
        char obj[128];
        const char *base = strrchr(core_src[i], '/');
        base = base ? base + 1 : core_src[i];
        snprintf(obj, sizeof obj, "build/%s", base);
        memcpy(strrchr(obj, '.'), ".o", 3);
        compile_one(core_src[i], obj, 0);
    }
}

static char objstore[16][128];

static void link_with(const char *out, const char *extra_src, int with_module_inc,
                      char *const *extra_libs)
{
    char *av[48];
    int n = 0;
    int i;
    int slot = 0;

    av[n++] = (char *)cc();
    av[n++] = "-o";
    av[n++] = (char *)out;
    if (extra_src) {
        const char *base = strrchr(extra_src, '/');
        char obj[128];
        base = base ? base + 1 : extra_src;
        snprintf(obj, sizeof obj, "build/%s", base);
        memcpy(strrchr(obj, '.'), ".o", 3);
        compile_one(extra_src, obj, with_module_inc);
        snprintf(objstore[slot], sizeof objstore[slot], "%s", obj);
        av[n++] = objstore[slot++];
    }
    for (i = 0; core_src[i]; i++) {
        const char *cb = strrchr(core_src[i], '/');
        cb = cb ? cb + 1 : core_src[i];
        snprintf(objstore[slot], sizeof objstore[slot], "build/%s", cb);
        memcpy(strrchr(objstore[slot], '.'), ".o", 3);
        av[n++] = objstore[slot++];
    }
    if (extra_libs) {
        for (i = 0; extra_libs[i]; i++)
            av[n++] = extra_libs[i];
    }
    av[n++] = NULL;
    cmd(av);
}

static void embed_rom(void);

static void build_module(void)
{
    char *av[48];
    int n = 0;
    int i;
    int slot = 0;
    ensure_dir("build");
    build_core();
    embed_rom();
    compile_one("build/embedded_rom.c", "build/embedded_rom.o", 0);
    av[n++] = (char *)cc();
    av[n++] = "-shared";
    av[n++] = "-fPIC";
    av[n++] = "-fvisibility=hidden";
    av[n++] = "-o";
    av[n++] = "build/libsmbrmod.so";
    compile_one("module/nsomod.c", "build/nsomod.o", 1);
    av[n++] = "build/nsomod.o";
    av[n++] = "build/embedded_rom.o";
    for (i = 0; core_src[i]; i++) {
        const char *cb = strrchr(core_src[i], '/');
        cb = cb ? cb + 1 : core_src[i];
        snprintf(objstore[slot], sizeof objstore[slot], "build/%s", cb);
        memcpy(strrchr(objstore[slot], '.'), ".o", 3);
        av[n++] = objstore[slot++];
    }
    av[n++] = "-Wl,--version-script,module/export.map";
    av[n++] = NULL;
    cmd(av);
}

static int run_ok(char *const *argv)
{
    pid_t pid = fork();
    int status;
    if (pid < 0)
        panic("fork");
    if (pid == 0) {
        execvp(argv[0], argv);
        _exit(127);
    }
    if (waitpid(pid, &status, 0) < 0)
        return 0;
    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

static const char *g_rom;
static int g_player_built;

static void verify_rom(const char *path)
{
    char *link[8];
    char *run[4];
    ensure_dir("build");
    compile_one("core/sha1.c", "build/sha1.o", 0);
    compile_one("tools/romsha.c", "build/romsha.o", 0);
    link[0] = (char *)cc();
    link[1] = "-o";
    link[2] = "build/romsha";
    link[3] = "build/romsha.o";
    link[4] = "build/sha1.o";
    link[5] = NULL;
    cmd(link);
    run[0] = "build/romsha";
    run[1] = (char *)path;
    run[2] = NULL;
    if (!run_ok(run))
        panic("need Super Mario Bros. (World) PRG0, 40976 bytes");
}

static char g_rom_buf[512];

static void use_rom(const char *path, int must, int remember)
{
    char resolved[512];
    if (!path || !path[0]) {
        if (must)
            panic("pass the ROM once: ./nobuild /path/to/game.nes");
        return;
    }
    if (!realpath(path, resolved)) {
        if (must)
            panic("cannot find ROM %s", path);
        info("remembered ROM is gone (%s); pass the path again", path);
        return;
    }
    verify_rom(resolved);
    memcpy(g_rom_buf, resolved, strlen(resolved) + 1);
    g_rom = g_rom_buf;
    if (remember) {
        FILE *f = fopen(".smbr-rom", "w");
        if (!f)
            panic("cannot remember ROM path");
        fprintf(f, "%s\n", resolved);
        fclose(f);
    }
}

static int saved_rom(char *dst, size_t n)
{
    FILE *f = fopen(".smbr-rom", "r");
    size_t len;
    if (!f)
        return 0;
    if (!fgets(dst, (int)n, f)) {
        fclose(f);
        return 0;
    }
    fclose(f);
    len = strlen(dst);
    if (len && dst[len - 1] == '\n')
        dst[len - 1] = 0;
    return dst[0] != 0;
}

static void embed_rom(void)
{
    FILE *in;
    FILE *out;
    int b;
    int col = 0;
    unsigned int n = 0;
    out = fopen("build/embedded_rom.c", "w");
    if (!out)
        panic("cannot write build/embedded_rom.c");
    fputs("/* Baked by nobuild from the ROM passed on the first build. */\n", out);
    fputs("const unsigned char smb_embedded_rom[] = {\n", out);
    if (g_rom) {
        in = fopen(g_rom, "rb");
        if (!in)
            panic("cannot read ROM %s", g_rom);
        while ((b = fgetc(in)) != EOF) {
            fprintf(out, "0x%02x,", b);
            n++;
            if (++col == 16) {
                fputc('\n', out);
                col = 0;
            }
        }
        fclose(in);
    } else {
        /* Keep no-ROM checks buildable; this object cannot start a game. */
        fputs("0,\n", out);
    }
    if (col)
        fputc('\n', out);
    fprintf(out, "};\nconst unsigned int smb_embedded_rom_len = %u;\n", n);
    fclose(out);
}

static void build_player(void)
{
    char *av[24];
    int n = 0;
    if (!g_rom) {
        info("pass the ROM once: ./nobuild /path/to/Super\\ Mario\\ Bros.\\ \\(World\\).nes");
        return;
    }
    if (!raylib_header())
        panic("raylib.h not found; ./nobuild builds ./smbr and needs raylib");
    build_core();
    compile_one("frontend/main.c", "build/main.o", 0);
    av[n++] = (char *)cc();
    av[n++] = "-o";
    av[n++] = "smbr";
    av[n++] = "build/main.o";
    av[n++] = "build/embedded_rom.o";
    av[n++] = "build/sha1.o";
    av[n++] = "build/ppu.o";
    av[n++] = "build/apu.o";
    av[n++] = "build/smb.o";
    av[n++] = "build/state.o";
    av[n++] = "build/smb_code.o";
    av[n++] = "-lraylib";
    av[n++] = "-lm";
    av[n++] = "-ldl";
    av[n++] = "-lpthread";
    av[n++] = NULL;
    cmd(av);
    g_player_built = 1;
}

static void build_game(void)
{
    build_module();
    build_player();
}

static void build_tests(void)
{
    static const char *tests[] = {
        "tests/test_sha.c", "tests/test_rom.c", "tests/test_cpu.c",
        "tests/test_ppu.c", "tests/test_apu.c", "tests/test_state.c",
        "tests/test_run.c", "tests/test_picture.c", "tests/fuzz.c", NULL
    };
    int i;
    build_core();
    compile_one("tools/leakcheck.c", "build/leakcheck.o", 0);
    {
        char *av[] = {(char *)cc(), "-o", "build/leakcheck", "build/leakcheck.o", NULL};
        cmd(av);
    }
    for (i = 0; tests[i]; i++) {
        char out[128];
        const char *base = strrchr(tests[i], '/');
        base = base ? base + 1 : tests[i];
        snprintf(out, sizeof out, "build/%s", base);
        memcpy(strrchr(out, '.'), "", 1);
        link_with(out, tests[i], 0, NULL);
    }
}

static void build_game_only(void)
{
    build_game();
}

static int defined_exports_ok(void)
{
    char line[256];
    FILE *p;
    int bad = 0;
    int good = 0;
    p = popen("nm -D --defined-only build/libsmbrmod.so", "r");
    if (!p)
        panic("nm");
    while (fgets(line, sizeof line, p)) {
        char *name = strrchr(line, ' ');
        if (!name)
            continue;
        name++;
        if (strncmp(name, "nsomod_", 7) != 0) {
            fprintf(stderr, "unexpected export: %s", line);
            bad++;
        } else {
            good++;
        }
    }
    pclose(p);
    if (good < 4)
        bad++;
    return bad == 0;
}

static void check(void)
{
    static const char *bins[] = {
        "build/test_sha", "build/test_rom", "build/test_cpu",
        "build/test_ppu", "build/test_apu", "build/test_state",
        "build/test_run", "build/test_picture", "build/fuzz", "build/leakcheck", NULL
    };
    int i;
    int failed = 0;
    /* The module and the player are built before any test, and a test
       failure does not remove them. */
    build_game();
    build_tests();
    if (system("grep -n '_data\\[' core/smb_code.c core/smb_const.h >/dev/null") == 0)
        panic("embedded data table in core sources");
    for (i = 0; bins[i]; i++) {
        char *av[] = {(char *)bins[i], NULL};
        info("RUN %s", bins[i]);
        if (!run_ok(av)) {
            info("FAIL %s", bins[i]);
            failed++;
        }
    }
    if (!defined_exports_ok()) {
        info("FAIL libsmbrmod.so exports");
        failed++;
    }
    {
        char *av[] = {"sh", "-c",
                      "ldd build/libsmbrmod.so | grep -E 'raylib|SDL|GL' && exit 1 || exit 0",
                      NULL};
        if (!run_ok(av)) {
            info("FAIL libsmbrmod.so is linked to raylib, SDL or GL");
            failed++;
        }
    }
    if (failed) {
        info("%d check(s) failed; build/libsmbrmod.so and ./smbr were still built", failed);
        exit(1);
    }
    info("check passed");
}

static void wipe(void)
{
    char *av[] = {"rm", "-rf", "build", NULL};
    cmd(av);
}

static void usage(const char *argv0)
{
    printf("usage: %s [path.nes|module path.nes|check|clean]\n", argv0);
    printf("  path.nes   first build only: bake that ROM into ./smbr\n");
    printf("  module ROM  build build/libsmbrmod.so only, with the ROM embedded\n");
    printf("  (no args)  rebuild build/libsmbrmod.so and ./smbr\n");
    printf("  check      build those, then run tests (a failure leaves the binaries)\n");
    printf("  clean      remove build/ (the remembered ROM path stays)\n");
}

static int is_command(const char *s)
{
    return strcmp(s, "build") == 0 || strcmp(s, "module") == 0 || strcmp(s, "check") == 0 ||
           strcmp(s, "clean") == 0 || strcmp(s, "-h") == 0 ||
           strcmp(s, "help") == 0;
}

int main(int argc, char **argv)
{
    const char *arg;
    const char *given = NULL;
    char saved[512];
    rebuild_self(argc, argv);
    if (argc >= 2 && strcmp(argv[1], "module") == 0) {
        if (argc < 3 || !argv[2][0])
            panic("module requires the user's ROM path");
        use_rom(argv[2], 1, 0);
        build_module();
        return 0;
    }
    if (argc >= 2 && !is_command(argv[1]))
        given = argv[1];
    arg = (argc < 2 || given) ? "build" : argv[1];
    if (given)
        use_rom(given, 1, 1);
    else if (getenv("SMBR_ROM") && getenv("SMBR_ROM")[0])
        use_rom(getenv("SMBR_ROM"), 1, 1);
    else if (saved_rom(saved, sizeof saved))
        use_rom(saved, 0, 0);
    if (strcmp(arg, "build") == 0) {
        build_game_only();
        if (!g_player_built)
            return 1;
    } else if (strcmp(arg, "check") == 0)
        check();
    else if (strcmp(arg, "clean") == 0)
        wipe();
    else if (strcmp(arg, "-h") == 0 || strcmp(arg, "help") == 0)
        usage(argv[0]);
    else {
        usage(argv[0]);
        return 1;
    }
    return 0;
}
