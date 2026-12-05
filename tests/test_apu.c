#include "smb.h"
#include "test.h"

#include <string.h>

int main(void)
{
    static Smb e;
    memset(&e, 0, sizeof e);
    e.apu.noise.shift = 1;
    apu_step(&e);
    EXPECT(e.audio_len == 48000 / 60);

    apu_write(&e, 0x4000, 0xbf);
    apu_write(&e, 0x4002, 0x08);
    apu_write(&e, 0x4003, 0x08);
    apu_write(&e, 0x4015, 0x01);
    e.audio_len = 0;
    apu_step(&e);
    EXPECT(e.audio_len == 48000 / 60);
    EXPECT(e.apu.pulse1.enabled == 1);

    if (g_fails)
        fprintf(stderr, "test_apu: %d failure(s)\n", g_fails);
    return g_fails ? 1 : 0;
}
