/* Fail if any 16-byte run of the ROM appears in the tree.
   Skips when SMBR_ROM is unset. third_party/, build/ and .git/ are not scanned:
   the disassembly is not part of this repo, and build output is not shipped. */
#include <dirent.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

#define WIN 16

static uint8_t *g_rom;
static size_t g_rom_n;
static uint32_t *g_off;
static size_t g_off_n;
static int g_hits;

static int cmp_off(const void *a, const void *b)
{
    uint32_t ia = *(const uint32_t *)a;
    uint32_t ib = *(const uint32_t *)b;
    return memcmp(g_rom + ia, g_rom + ib, WIN);
}

static int cmp_key(const void *key, const void *elem)
{
    uint32_t i = *(const uint32_t *)elem;
    return memcmp(key, g_rom + i, WIN);
}

static int skip_dir(const char *name)
{
    return strcmp(name, ".") == 0 || strcmp(name, "..") == 0 ||
           strcmp(name, ".git") == 0 || strcmp(name, "build") == 0 ||
           strcmp(name, "third_party") == 0;
}

static void scan_file(const char *path)
{
    FILE *f;
    long sz;
    uint8_t *buf;
    long i;

    f = fopen(path, "rb");
    if (!f)
        return;
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return;
    }
    sz = ftell(f);
    if (sz < WIN || sz > 32 * 1024 * 1024) {
        fclose(f);
        return;
    }
    rewind(f);
    buf = malloc((size_t)sz);
    if (!buf) {
        fclose(f);
        return;
    }
    if (fread(buf, 1, (size_t)sz, f) != (size_t)sz) {
        free(buf);
        fclose(f);
        return;
    }
    fclose(f);
    for (i = 0; i + WIN <= sz; i++) {
        if (bsearch(buf + i, g_off, g_off_n, sizeof *g_off, cmp_key)) {
            fprintf(stderr, "leakcheck: %s offset %ld matches 16 ROM bytes\n", path, i);
            g_hits++;
            break;
        }
    }
    free(buf);
}

static void walk(const char *path)
{
    DIR *d;
    struct dirent *de;

    d = opendir(path);
    if (!d) {
        scan_file(path);
        return;
    }
    while ((de = readdir(d)) != NULL) {
        char child[4096];
        struct stat st;
        if (skip_dir(de->d_name))
            continue;
        if (snprintf(child, sizeof child, "%s/%s", path, de->d_name) >= (int)sizeof child)
            continue;
        if (stat(child, &st) != 0)
            continue;
        if (S_ISDIR(st.st_mode))
            walk(child);
        else if (S_ISREG(st.st_mode))
            scan_file(child);
    }
    closedir(d);
}

int main(void)
{
    const char *rom_path = getenv("SMBR_ROM");
    FILE *f;
    long sz;
    size_t i;

    if (!rom_path || !rom_path[0]) {
        printf("leakcheck: skip, SMBR_ROM is unset\n");
        return 0;
    }
    f = fopen(rom_path, "rb");
    if (!f) {
        fprintf(stderr, "leakcheck: cannot open %s\n", rom_path);
        return 1;
    }
    fseek(f, 0, SEEK_END);
    sz = ftell(f);
    rewind(f);
    if (sz < WIN) {
        fprintf(stderr, "leakcheck: ROM is too small\n");
        fclose(f);
        return 1;
    }
    g_rom = malloc((size_t)sz);
    if (!g_rom || fread(g_rom, 1, (size_t)sz, f) != (size_t)sz) {
        fprintf(stderr, "leakcheck: short read\n");
        fclose(f);
        return 1;
    }
    fclose(f);
    g_rom_n = (size_t)sz;
    g_off_n = g_rom_n - (WIN - 1);
    g_off = malloc(g_off_n * sizeof *g_off);
    if (!g_off)
        return 1;
    for (i = 0; i < g_off_n; i++)
        g_off[i] = (uint32_t)i;
    qsort(g_off, g_off_n, sizeof *g_off, cmp_off);
    walk(".");
    free(g_off);
    free(g_rom);
    if (g_hits) {
        fprintf(stderr, "leakcheck: %d file(s) contain ROM bytes\n", g_hits);
        return 1;
    }
    printf("leakcheck: no 16-byte ROM run in the tree\n");
    return 0;
}
