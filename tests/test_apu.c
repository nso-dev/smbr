#include "smb.h"
#include "test.h"

#include <string.h>

int main(void)
{
    static Smb e;
    memset(&e, 0, sizeof e);
    e.apu.noise.shift = 1;
    apu_step(&e);
    EXPECT(e.audio_len == SMB_AUDIO_PERIOD);

    apu_write(&e, 0x4000, 0xbf);
    apu_write(&e, 0x4002, 0x08);
    apu_write(&e, 0x4003, 0x08);
    apu_write(&e, 0x4015, 0x01);
    e.audio_len = 0;
    apu_step(&e);
    EXPECT(e.audio_len == SMB_AUDIO_PERIOD + 1);
    EXPECT(e.apu.pulse1.enabled == 1);

    {
        static Smb paced;
        long sum = 0;
        int i;
        memset(&paced, 0, sizeof paced);
        paced.apu.noise.shift = 1;
        for (i = 0; i < 10000; i++) {
            paced.audio_len = 0;
            apu_step(&paced);
            sum += paced.audio_len;
        }
        /* 798 samples plus the 411576/600988 remainder, over 10000 frames. */
        EXPECT(sum == 7986848L);
    }

    if (g_fails)
        fprintf(stderr, "test_apu: %d failure(s)\n", g_fails);
    return g_fails ? 1 : 0;
}
