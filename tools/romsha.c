/* Accept only the World PRG0 dump. Used by nobuild before the ROM is baked in. */
#include "smb.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

int main(int argc, char **argv)
{
    FILE *f;
    uint8_t *buf;
    uint8_t dig[20];
    char hex[41];
    long sz;
    size_t n;

    if (argc != 2) {
        fprintf(stderr, "usage: romsha file.nes\n");
        return 2;
    }
    f = fopen(argv[1], "rb");
    if (!f) {
        perror(argv[1]);
        return 1;
    }
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        return 1;
    }
    sz = ftell(f);
    if (sz != SMB_ROM_SIZE) {
        fprintf(stderr, "smbr: ROM is %ld bytes, want %d\n", sz, SMB_ROM_SIZE);
        fclose(f);
        return 1;
    }
    rewind(f);
    buf = malloc((size_t)sz);
    if (!buf) {
        fclose(f);
        return 1;
    }
    n = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    if (n != (size_t)sz) {
        free(buf);
        return 1;
    }
    sha1(buf, n, dig);
    sha1_hex(dig, hex);
    free(buf);
    if (strcmp(hex, SMB_ROM_SHA1) != 0) {
        fprintf(stderr, "smbr: SHA-1 %s is not Super Mario Bros. (World) PRG0\n", hex);
        return 1;
    }
    return 0;
}
