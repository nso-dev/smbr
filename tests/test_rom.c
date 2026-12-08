#include "smb.h"
#include "test.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void fill_header(uint8_t *rom)
{
    memset(rom, 0, SMB_ROM_SIZE);
    rom[0] = 'N';
    rom[1] = 'E';
    rom[2] = 'S';
    rom[3] = 0x1a;
    rom[4] = 2;
    rom[5] = 1;
    rom[6] = 0x01;
}

static void reject(const uint8_t *rom, size_t n, const char *needle)
{
    static Smb e;
    char err[256];
    err[0] = 0;
    EXPECT(smb_load_bytes(&e, rom, n, "/tmp", err, sizeof err) == 0);
    EXPECT(strstr(err, needle) != NULL);
}

int main(void)
{
    static uint8_t rom[SMB_ROM_SIZE];
    char err[256];
    const char *env = getenv("SMBR_ROM");

    fill_header(rom);
    reject(rom, 100, "bytes");
    rom[0] = 'X';
    reject(rom, SMB_ROM_SIZE, "iNES");
    fill_header(rom);
    rom[6] = 0x00;
    reject(rom, SMB_ROM_SIZE, "mapper 0");
    fill_header(rom);
    rom[6] = 0x11;
    reject(rom, SMB_ROM_SIZE, "mapper 0");
    fill_header(rom);
    rom[6] = 0x05;
    reject(rom, SMB_ROM_SIZE, "trainer");
    fill_header(rom);
    reject(rom, SMB_ROM_SIZE, "SHA-1");

    if (!env || !env[0]) {
        printf("test_rom: skip accept-path, SMBR_ROM is unset\n");
    } else {
        static Smb e;
        EXPECT(smb_init(&e, env, "/tmp", err, sizeof err) == 1);
        if (g_fails == 0) {
            FILE *f = fopen(env, "rb");
            uint8_t b;
            EXPECT(f != NULL);
            if (f) {
                fseek(f, 16, SEEK_SET);
                EXPECT(fread(&b, 1, 1, f) == 1);
                EXPECT(e.prg[0] == b);
                fseek(f, 16 + SMB_PRG_SIZE, SEEK_SET);
                EXPECT(fread(&b, 1, 1, f) == 1);
                EXPECT(e.chr[0] == b);
                fclose(f);
            }
        }
    }
    if (g_fails)
        fprintf(stderr, "test_rom: %d failure(s)\n", g_fails);
    return g_fails ? 1 : 0;
}
