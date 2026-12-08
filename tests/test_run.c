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
    for (i = 0; i < 650; i++) {
        smb_set_button(&e, 0, SMB_BTN_START, i == 110);
        smb_set_button(&e, 0, SMB_BTN_A, i == 300);
        smb_set_button(&e, 0, SMB_BTN_RIGHT, i > 450);
        smb_update(&e);
        /* Source-derived Mednafen timer/DAC states during small jump and
           death music; $4017 is reset by SMB on every active frame. */
        if ((i == 301 && (e.apu.pulse1.timer_period != 254 || e.apu.raw_dac != 0x1f)) ||
            (i == 302 && (e.apu.pulse1.timer_period != 254 || e.apu.raw_dac != 0x20)) ||
            (i == 303 && (e.apu.pulse1.timer_period != 255 || e.apu.raw_dac != 0x21)) ||
            (i == 642 && (e.apu.pulse1.timer_period != 239 || e.apu.raw_dac != 0x30)) ||
            (i == 643 && (e.apu.pulse1.timer_period != 253 || e.apu.raw_dac != 0x2f)) ||
            (i == 644 && (e.apu.pulse1.timer_period != 268 || e.apu.raw_dac != 0x2e)) ||
            (i == 645 && (e.apu.pulse1.timer_period != 240 || e.apu.raw_dac != 0x2d)) ||
            (i == 646 && (e.apu.pulse1.timer_period != 255 || e.apu.raw_dac != 0x2c)) ||
            (i == 647 && (e.apu.pulse1.timer_period != 270 || e.apu.raw_dac != 0x2b))) {
            fprintf(stderr,
                    "test_run: APU state mismatch at frame %d: timer=%u DAC=%u\n",
                    i, e.apu.pulse1.timer_period, e.apu.raw_dac);
            return 1;
        }
    }
    smb_render(&e);
    printf("test_run: reset + 650 frames, jump/death APU values ok, oper %02x\n",
           e.ram[OperMode & 0x7ff]);
    return 0;
}
