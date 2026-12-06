/* Runs a few frames when SMBR_ROM points at the accepted ROM.
   Exits 0 without that variable so a clean checkout still passes. */
#include "smb.h"

#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    static Smb e;
    char err[256];
    const char *rom = getenv("SMBR_ROM");
    int i;

    if (!rom || !rom[0]) {
        printf("test_run: skip, SMBR_ROM is unset\n");
        return 0;
    }
    if (!smb_init(&e, rom, "/tmp", err, sizeof err)) {
        fprintf(stderr, "test_run: %s\n", err);
        return 1;
    }
    smb_reset(&e);
    if (e.ram[WarmBootValidation & 0x7ff] != 0xa5) {
        fprintf(stderr, "test_run: warm-boot flag is %02x, want a5\n",
                e.ram[WarmBootValidation & 0x7ff]);
        return 1;
    }
    for (i = 0; i < 60; i++)
        smb_update(&e);
    smb_render(&e);
    printf("test_run: reset + 60 frames, pc-less frame ok, oper %02x\n",
           e.ram[OperMode & 0x7ff]);
    return 0;
}
