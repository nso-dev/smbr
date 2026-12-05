/* With SMBR_ROM, the title screen must be on by frame 90: rendering enabled,
   background color no longer the power-on gray, and the picture not one flat
   color. Without SMBR_ROM this skips so ./nobuild check still runs. */
#include "smb.h"

#include <stdio.h>
#include <stdlib.h>

int main(void)
{
    static Smb e;
    char err[256];
    const char *rom = getenv("SMBR_ROM");
    int frame;
    uint32_t first;
    int varied;
    int i;

    if (!rom || !rom[0]) {
        printf("test_picture: skip, SMBR_ROM is unset\n");
        return 0;
    }
    if (!smb_init(&e, rom, "/tmp", err, sizeof err)) {
        fprintf(stderr, "test_picture: %s\n", err);
        return 1;
    }
    smb_reset(&e);
    for (frame = 0; frame < 90; frame++)
        smb_update(&e);
    smb_render(&e);
    if ((e.ppu.mask & 0x18) == 0) {
        fprintf(stderr, "test_picture: rendering still off, mask %02x\n", e.ppu.mask);
        return 1;
    }
    if (e.ppu.palette[0] == 0) {
        fprintf(stderr, "test_picture: background palette was never loaded\n");
        return 1;
    }
    first = e.fb[0];
    varied = 0;
    for (i = 1; i < SMB_W * SMB_H; i++) {
        if (e.fb[i] != first) {
            varied = 1;
            break;
        }
    }
    if (!varied) {
        fprintf(stderr, "test_picture: frame 90 is a single color %08x\n", first);
        return 1;
    }
    printf("test_picture: frame 90 mask %02x palette0 %02x\n", e.ppu.mask, e.ppu.palette[0]);
    return 0;
}
