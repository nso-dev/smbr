/* nobuild.c — one-file build recipe for smbr.
   cc -o nobuild nobuild.c && ./nobuild */
#define _DEFAULT_SOURCE
#define NOBUILD_IMPLEMENTATION
#include "nobuild.h"

static const char *cc(void)
{
    const char *compiler = getenv("CC");
    return compiler && compiler[0] ? compiler : "cc";
}

static void run_command(Cstr_Array line)
{
    Cmd cmd = {.line = line};
    INFO("CMD: %s", cmd_show(cmd));
    cmd_run_sync(cmd);
}

/* Some checks need to continue after a failed command. Start those commands
   through nobuild's process API, then inspect the exit status here. */
static int run_command_ok(Cstr_Array line)
{
    Cmd cmd = {.line = line};
    int status = 0;
    Pid pid;

    INFO("CMD: %s", cmd_show(cmd));
    pid = cmd_run_async(cmd, NULL, NULL);
    while (waitpid(pid, &status, 0) < 0) {
        if (errno != EINTR) {
            PANIC("could not wait on command: %s", strerror(errno));
        }
    }

    return WIFEXITED(status) && WEXITSTATUS(status) == 0;
}

static void rebuild_self(int argc, char **argv)
{
    const char *binary_path = argv[0];

    if (!is_path1_modified_after_path2(__FILE__, binary_path) &&
        !is_path1_modified_after_path2("nobuild.h", binary_path)) {
        return;
    }

    INFO("REBUILD %s", binary_path);
    RENAME(binary_path, CONCAT(binary_path, ".old"));
    run_command(cstr_array_make(cc(), "-o", binary_path, __FILE__, NULL));

    Cmd cmd = {
        .line = {
            .elems = (Cstr *)argv,
            .count = (size_t)argc,
        },
    };
    INFO("CMD: %s", cmd_show(cmd));
    cmd_run_sync(cmd);
    exit(0);
}

static const Cstr cflags[] = {
    "-std=c23", "-O3", "-Wall", "-Wextra", "-Werror",
    "-fPIC", "-fvisibility=hidden",
    "-D_POSIX_C_SOURCE=200809L", "-D_DEFAULT_SOURCE",
    "-D_FORTIFY_SOURCE=2",
    "-Icore", "-Iinclude",
};

static const Cstr core_sources[] = {
    "core/sha1.c", "core/ppu.c", "core/apu.c",
    "core/smb.c", "core/state.c", "core/smb_code.c",
};

#define ARRAY_COUNT(array) (sizeof(array) / sizeof((array)[0]))

static Cstr object_path_for(Cstr source_path)
{
    const char *base = strrchr(source_path, '/');
    base = base ? base + 1 : source_path;
    return CONCAT("build/", NOEXT(base), ".o");
}

static Cstr binary_path_for(Cstr source_path)
{
    const char *base = strrchr(source_path, '/');
    base = base ? base + 1 : source_path;
    return CONCAT("build/", NOEXT(base));
}

static int target_needs_rebuild(Cstr target, Cstr_Array inputs)
{
    if (!PATH_EXISTS(target)) {
        return 1;
    }
    for (size_t i = 0; i < inputs.count; ++i) {
        if (!PATH_EXISTS(inputs.elems[i]) ||
            is_path1_modified_after_path2(inputs.elems[i], target)) {
            return 1;
        }
    }
    return 0;
}

static void ensure_build_dir(void)
{
    if (!IS_DIR("build")) {
        MKDIRS("build");
    }
}

static int compile_one(Cstr source_path, Cstr object_path, int module)
{
    Cstr_Array args;
    const char *nso_dir = getenv("NSO_DIR");
    const char *raylib_version = getenv("SMBR_RAYLIB_VERSION");
    int needs_compile = !PATH_EXISTS(object_path);

    if (!needs_compile &&
        is_path1_modified_after_path2(source_path, object_path)) {
        needs_compile = 1;
    }
    if (!needs_compile &&
        (strncmp(source_path, "core/", 5) == 0 ||
         strncmp(source_path, "frontend/", 9) == 0 ||
         strncmp(source_path, "tests/", 6) == 0 ||
         strcmp(source_path, "tools/romsha.c") == 0 ||
         module)) {
        if (is_path1_modified_after_path2("core/smb.h", object_path) ||
            is_path1_modified_after_path2("core/smb_const.h", object_path)) {
            needs_compile = 1;
        }
    }
    if (!needs_compile && strncmp(source_path, "tests/", 6) == 0 &&
        is_path1_modified_after_path2("tests/test.h", object_path)) {
        needs_compile = 1;
    }
    if (!needs_compile && module) {
        Cstr host_header = NULL;
        if (nso_dir && nso_dir[0]) {
            host_header = PATH(nso_dir, "systems", "nsomod.h");
        }
        if (PATH_EXISTS("module/nsomod.h") &&
            is_path1_modified_after_path2("module/nsomod.h", object_path)) {
            needs_compile = 1;
        }
        if (host_header && PATH_EXISTS(host_header) &&
            is_path1_modified_after_path2(host_header, object_path)) {
            needs_compile = 1;
        }
    }
    if (!needs_compile) {
        return 0;
    }

    args = cstr_array_make(cc(), "-c", NULL);
    if (module && nso_dir && nso_dir[0]) {
        args = cstr_array_append(args, CONCAT("-I", nso_dir, "/systems"));
    }
    for (size_t i = 0; i < ARRAY_COUNT(cflags); ++i) {
        args = cstr_array_append(args, cflags[i]);
    }
    if (module) {
        args = cstr_array_append(args, "-Imodule");
        if (raylib_version && raylib_version[0]) {
            args = cstr_array_append(
                args,
                CONCAT("-DRAYLIB_VERSION=\"", raylib_version, "\""));
        }
    }
    args = cstr_array_append(args, "-o");
    args = cstr_array_append(args, object_path);
    args = cstr_array_append(args, source_path);
    run_command(args);
    return 1;
}

static int build_core(void)
{
    int changed = 0;
    ensure_build_dir();
    for (size_t i = 0; i < ARRAY_COUNT(core_sources); ++i) {
        changed |= compile_one(core_sources[i],
                               object_path_for(core_sources[i]), 0);
    }
    return changed;
}

static void link_with(Cstr output_path, Cstr extra_source, int module,
                      int force_relink,
                      Cstr_Array extra_libs)
{
    Cstr_Array args = cstr_array_make(cc(), "-o", output_path, NULL);
    Cstr_Array inputs = {0};
    int changed = 0;

    if (extra_source) {
        Cstr object_path = object_path_for(extra_source);
        changed |= compile_one(extra_source, object_path, module);
        args = cstr_array_append(args, object_path);
        inputs = cstr_array_make(object_path, NULL);
    }

    for (size_t i = 0; i < ARRAY_COUNT(core_sources); ++i) {
        Cstr object_path = object_path_for(core_sources[i]);
        args = cstr_array_append(args, object_path);
        if (inputs.count == 0) {
            inputs = cstr_array_make(object_path, NULL);
        } else {
            inputs = cstr_array_append(inputs, object_path);
        }
    }
    for (size_t i = 0; i < extra_libs.count; ++i) {
        args = cstr_array_append(args, extra_libs.elems[i]);
    }

    if (force_relink || changed || target_needs_rebuild(output_path, inputs)) {
        run_command(args);
    }
}

static const char *g_rom;
static int g_player_built;

static int run_rom_verifier(Cstr path)
{
    int changed;
    Cstr_Array inputs;

    ensure_build_dir();
    changed = compile_one("core/sha1.c", "build/sha1.o", 0);
    changed |= compile_one("tools/romsha.c", "build/romsha.o", 0);
    inputs = cstr_array_make("build/romsha.o", "build/sha1.o", NULL);
    if (changed || target_needs_rebuild("build/romsha", inputs)) {
        run_command(cstr_array_make(cc(), "-o", "build/romsha",
                                    "build/romsha.o", "build/sha1.o", NULL));
    }
    return run_command_ok(cstr_array_make("build/romsha", path, NULL));
}

static char g_rom_buf[512];

static void use_rom(Cstr path, int must_exist, int remember)
{
    char resolved[sizeof(g_rom_buf)];

    if (!path || !path[0]) {
        if (must_exist) {
            PANIC("pass the ROM once: ./nobuild /path/to/game.nes");
        }
        return;
    }

    if (!realpath(path, resolved)) {
        if (must_exist) {
            PANIC("cannot find ROM %s", path);
        }
        INFO("remembered ROM is gone (%s); pass the path again", path);
        return;
    }

    if (!run_rom_verifier(resolved)) {
        PANIC("need Super Mario Bros. (World) PRG0, 40976 bytes");
    }

    memcpy(g_rom_buf, resolved, strlen(resolved) + 1);
    g_rom = g_rom_buf;

    if (remember) {
        FILE *file = fopen(".smbr-rom", "w");
        if (!file) {
            PANIC("cannot remember ROM path: %s", strerror(errno));
        }
        fprintf(file, "%s\n", resolved);
        fclose(file);
    }
}

static int saved_rom(char *destination, size_t size)
{
    FILE *file = fopen(".smbr-rom", "r");
    size_t length;

    if (!file) {
        return 0;
    }
    if (!fgets(destination, (int)size, file)) {
        fclose(file);
        return 0;
    }
    fclose(file);

    length = strlen(destination);
    if (length && destination[length - 1] == '\n') {
        destination[length - 1] = '\0';
    }
    return destination[0] != '\0';
}

static int files_equal(Cstr left_path, Cstr right_path)
{
    FILE *left = fopen(left_path, "rb");
    FILE *right = fopen(right_path, "rb");
    int left_byte;
    int right_byte;

    if (!left || !right) {
        if (left) fclose(left);
        if (right) fclose(right);
        return 0;
    }

    do {
        left_byte = fgetc(left);
        right_byte = fgetc(right);
        if (left_byte != right_byte) {
            fclose(left);
            fclose(right);
            return 0;
        }
    } while (left_byte != EOF);

    fclose(left);
    fclose(right);
    return 1;
}

static int embed_rom(void)
{
    const Cstr output_path = "build/embedded_rom.c";
    const Cstr temporary_path = "build/embedded_rom.c.tmp";
    FILE *input = NULL;
    FILE *output;
    int byte;
    int column = 0;
    unsigned int length = 0;

    output = fopen(temporary_path, "w");
    if (!output) {
        PANIC("cannot write %s: %s", temporary_path, strerror(errno));
    }

    fputs("/* Baked by nobuild from the ROM passed on the first build. */\n", output);
    fputs("const unsigned char smb_embedded_rom[] = {\n", output);
    if (g_rom) {
        input = fopen(g_rom, "rb");
        if (!input) {
            PANIC("cannot read ROM %s: %s", g_rom, strerror(errno));
        }
        while ((byte = fgetc(input)) != EOF) {
            fprintf(output, "0x%02x,", byte);
            ++length;
            if (++column == 16) {
                fputc('\n', output);
                column = 0;
            }
        }
        fclose(input);
    } else {
        /* No-ROM checks can build, but this object cannot start a game. */
        fputs("0,\n", output);
    }
    if (column) {
        fputc('\n', output);
    }
    fprintf(output, "};\nconst unsigned int smb_embedded_rom_len = %u;\n", length);
    if (fclose(output) != 0) {
        PANIC("could not finish writing %s: %s", temporary_path, strerror(errno));
    }

    if (PATH_EXISTS(output_path) && files_equal(output_path, temporary_path)) {
        RM(temporary_path);
        return 0;
    }

    RENAME(temporary_path, output_path);
    return 1;
}

static int build_module(void)
{
    int changed;
    int embedded_rom_changed;
    Cstr_Array args;
    Cstr_Array inputs;

    ensure_build_dir();
    changed = build_core();
    embedded_rom_changed = embed_rom();
    if (embedded_rom_changed && PATH_EXISTS("build/embedded_rom.o")) {
        RM("build/embedded_rom.o");
    }
    changed |= embedded_rom_changed;
    changed |= compile_one("build/embedded_rom.c", "build/embedded_rom.o", 0);
    changed |= compile_one("module/nsomod.c", "build/nsomod.o", 1);

    args = cstr_array_make(cc(), "-shared", "-fPIC", "-fvisibility=hidden",
                           "-o", "build/libsmbrmod.so",
                           "build/nsomod.o", "build/embedded_rom.o", NULL);
    inputs = cstr_array_make("build/nsomod.o", "build/embedded_rom.o", NULL);
    for (size_t i = 0; i < ARRAY_COUNT(core_sources); ++i) {
        Cstr object_path = object_path_for(core_sources[i]);
        args = cstr_array_append(args, object_path);
        inputs = cstr_array_append(inputs, object_path);
    }
    args = cstr_array_append(args, "-lm");
    args = cstr_array_append(args, "-Wl,--version-script,module/export.map");
    inputs = cstr_array_append(inputs, "module/export.map");
    if (changed || target_needs_rebuild("build/libsmbrmod.so", inputs)) {
        run_command(args);
    }
    return changed;
}

static void build_player(int force_relink)
{
    int changed;
    Cstr_Array args;
    Cstr_Array inputs;

    if (!g_rom) {
        INFO("pass the ROM once: ./nobuild /path/to/Super Mario Bros. (World).nes");
        return;
    }

    changed = force_relink | build_core();
    changed |= compile_one("build/embedded_rom.c", "build/embedded_rom.o", 0);
    changed |= compile_one("frontend/main.c", "build/main.o", 0);

    args = cstr_array_make(cc(), "-o", "smbr",
                           "build/main.o", "build/embedded_rom.o",
                           "build/sha1.o", "build/ppu.o", "build/apu.o",
                           "build/smb.o", "build/state.o", "build/smb_code.o",
                           "-lraylib", "-lm", "-ldl", "-lpthread", NULL);
    inputs = cstr_array_make("build/main.o", "build/embedded_rom.o", NULL);
    for (size_t i = 0; i < ARRAY_COUNT(core_sources); ++i) {
        inputs = cstr_array_append(inputs, object_path_for(core_sources[i]));
    }
    if (changed || target_needs_rebuild("smbr", inputs)) {
        run_command(args);
    }
    g_player_built = 1;
}

static int build_game(void)
{
    int changed = build_module();
    build_player(changed);
    return changed;
}

static void build_tests(int force_relink)
{
    static const Cstr tests[] = {
        "tests/test_sha.c", "tests/test_rom.c", "tests/test_cpu.c",
        "tests/test_ppu.c", "tests/test_apu.c", "tests/test_state.c",
        "tests/test_run.c", "tests/test_picture.c", "tests/fuzz.c",
    };

    force_relink |= build_core();
    {
        int changed = compile_one("tools/leakcheck.c", "build/leakcheck.o", 0);
        Cstr_Array inputs = cstr_array_make("build/leakcheck.o", NULL);
        if (changed || target_needs_rebuild("build/leakcheck", inputs)) {
            run_command(cstr_array_make(cc(), "-o", "build/leakcheck",
                                        "build/leakcheck.o", NULL));
        }
    }

    for (size_t i = 0; i < ARRAY_COUNT(tests); ++i) {
        link_with(binary_path_for(tests[i]), tests[i], 0, force_relink,
                  cstr_array_make("-lm", NULL));
    }
}

static int source_contains(Cstr path, Cstr needle)
{
    char line[1024];
    FILE *file = fopen(path, "r");

    if (!file) {
        PANIC("cannot read %s: %s", path, strerror(errno));
    }
    while (fgets(line, sizeof(line), file)) {
        if (strstr(line, needle)) {
            fclose(file);
            return 1;
        }
    }
    fclose(file);
    return 0;
}

static int defined_exports_ok(void)
{
    char line[256];
    FILE *file;
    int bad = 0;
    int good = 0;

    CHAIN(CHAIN_CMD("nm", "-D", "--defined-only", "build/libsmbrmod.so"),
          OUT("build/exports.txt"));

    file = fopen("build/exports.txt", "r");
    if (!file) {
        PANIC("cannot read build/exports.txt: %s", strerror(errno));
    }
    while (fgets(line, sizeof(line), file)) {
        char *name = strrchr(line, ' ');
        if (!name) {
            continue;
        }
        ++name;
        if (strncmp(name, "nsomod_", 7) != 0) {
            fprintf(stderr, "unexpected export: %s", line);
            ++bad;
        } else {
            ++good;
        }
    }
    fclose(file);
    if (good < 4) {
        ++bad;
    }
    return bad == 0;
}

static void check(void)
{
    static const Cstr binaries[] = {
        "build/test_sha", "build/test_rom", "build/test_cpu",
        "build/test_ppu", "build/test_apu", "build/test_state",
        "build/test_run", "build/test_picture", "build/fuzz", "build/leakcheck",
    };
    int failed = 0;
    int game_changed;

    /* Build products remain available even when one or more checks fail. */
    game_changed = build_game();
    build_tests(game_changed);
    if (source_contains("core/smb_code.c", "_data[") ||
        source_contains("core/smb_const.h", "_data[")) {
        PANIC("embedded data table in core sources");
    }

    for (size_t i = 0; i < ARRAY_COUNT(binaries); ++i) {
        INFO("RUN %s", binaries[i]);
        if (!run_command_ok(cstr_array_make(binaries[i], NULL))) {
            INFO("FAIL %s", binaries[i]);
            ++failed;
        }
    }

    if (!defined_exports_ok()) {
        INFO("FAIL libsmbrmod.so exports");
        ++failed;
    }
    if (!run_command_ok(cstr_array_make(
            "sh", "-c",
            "ldd build/libsmbrmod.so | grep -E 'raylib|SDL|GL' && exit 1 || exit 0",
            NULL))) {
        INFO("FAIL libsmbrmod.so is linked to raylib, SDL or GL");
        ++failed;
    }

    if (failed) {
        INFO("%d check(s) failed; build/libsmbrmod.so and ./smbr were still built",
             failed);
        exit(1);
    }
    INFO("check passed");
}

static int is_command(Cstr string)
{
    return strcmp(string, "build") == 0 || strcmp(string, "module") == 0 ||
           strcmp(string, "check") == 0 || strcmp(string, "clean") == 0 ||
           strcmp(string, "-h") == 0 || strcmp(string, "help") == 0;
}

static void usage(Cstr argv0)
{
    printf("usage: %s [path.nes|module path.nes|check|clean]\n", argv0);
    printf("  path.nes   first build only: bake that ROM into ./smbr\n");
    printf("  module ROM  build build/libsmbrmod.so only, with the ROM embedded\n");
    printf("  (no args)  rebuild build/libsmbrmod.so and ./smbr\n");
    printf("  check      build those, then run tests (a failure leaves the binaries)\n");
    printf("  clean      remove build/ (the remembered ROM path stays)\n");
}

int main(int argc, char **argv)
{
    const char *arg;
    const char *given = NULL;
    char saved[512];

    rebuild_self(argc, argv);

    if (argc >= 2 && strcmp(argv[1], "module") == 0) {
        if (argc < 3 || !argv[2][0]) {
            PANIC("module requires the user's ROM path");
        }
        use_rom(argv[2], 1, 0);
        build_module();
        return 0;
    }

    if (argc >= 2 && !is_command(argv[1])) {
        given = argv[1];
    }
    arg = (argc < 2 || given) ? "build" : argv[1];

    if (given) {
        use_rom(given, 1, 1);
    } else if (getenv("SMBR_ROM") && getenv("SMBR_ROM")[0]) {
        use_rom(getenv("SMBR_ROM"), 1, 1);
    } else if (saved_rom(saved, sizeof(saved))) {
        use_rom(saved, 0, 0);
    }

    if (strcmp(arg, "build") == 0) {
        build_game();
        if (!g_player_built) {
            return 1;
        }
    } else if (strcmp(arg, "check") == 0) {
        check();
    } else if (strcmp(arg, "clean") == 0) {
        if (PATH_EXISTS("build")) {
            RM("build");
        }
    } else if (strcmp(arg, "-h") == 0 || strcmp(arg, "help") == 0) {
        usage(argv[0]);
    } else {
        usage(argv[0]);
        return 1;
    }
    return 0;
}
