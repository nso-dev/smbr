#include "smb.h"
#include "test.h"

#include <string.h>

int main(void)
{
    static Smb e;
    memset(&e, 0, sizeof e);
    e.apu.noise.shift = 1;
    apu_step(&e);
    EXPECT(e.audio_len == 790);

    apu_write(&e, 0x4000, 0xbf);
    apu_write(&e, 0x4002, 0x08);
    apu_write(&e, 0x4003, 0x08);
    apu_write(&e, 0x4015, 0x01);
    e.audio_len = 0;
    apu_step(&e);
    EXPECT(e.audio_len == 798);
    EXPECT(e.apu.pulse1.enabled == 1);

    {
        static Smb paced;
        long sum = 0;
        int i;
        memset(&paced, 0, sizeof paced);
        paced.apu.noise.shift = 1;
        for (i = 0; i < 8; i++) {
            paced.audio_len = 0;
            apu_step(&paced);
            sum += paced.audio_len;
        }
        /* Initial 352-cycle FIR latency, then the exact 7/261 phase cadence. */
        EXPECT(sum == 6381L);
    }

    {
        static Smb sequencer;
        memset(&sequencer, 0, sizeof sequencer);
        sequencer.apu.pulse1.channel = 1;
        sequencer.apu.pulse1.length_enabled = 1;
        sequencer.apu.pulse1.length_value = 10;
        /* A $ff write clocks immediately. Mednafen's 5-step timing then
           allows three scheduled events before SMB's next per-frame write. */
        apu_write(&sequencer, 0x4017, 0xff);
        EXPECT(sequencer.apu.frame_value == 1);
        EXPECT(sequencer.apu.pulse1.length_value == 9);
        apu_step(&sequencer);
        EXPECT(sequencer.apu.frame_value == 0);
        EXPECT(sequencer.apu.pulse1.length_value == 8);

        apu_write(&sequencer, 0x4017, 0x00);
        EXPECT(sequencer.apu.frame_value == 0);
        EXPECT(sequencer.apu.pulse1.length_value == 8);
        apu_step(&sequencer);
        EXPECT(sequencer.apu.frame_value == 3);
        EXPECT(sequencer.apu.pulse1.length_value == 6);
    }

    {
        static Smb sweep;
        memset(&sweep, 0, sizeof sweep);
        sweep.apu.pulse1.channel = 1;
        sweep.apu.pulse2.channel = 2;
        sweep.apu.pulse1.timer_period = 1000;
        sweep.apu.pulse2.timer_period = 1000;
        sweep.apu.pulse1.sweep_value = 1;
        sweep.apu.pulse2.sweep_value = 1;
        apu_write(&sweep, 0x4001, 0x8f);
        apu_write(&sweep, 0x4005, 0x8f);
        EXPECT(sweep.apu.pulse1.sweep_enabled == 1);
        EXPECT(sweep.apu.pulse2.sweep_enabled == 1);
        apu_write(&sweep, 0x4017, 0xff);
        EXPECT(sweep.apu.pulse1.timer_period == 992);
        EXPECT(sweep.apu.pulse2.timer_period == 993);
        EXPECT(sweep.apu.pulse1.sweep_value == 1);
        EXPECT(sweep.apu.pulse2.sweep_value == 1);
        apu_step(&sweep);
        EXPECT(sweep.apu.pulse1.timer_period == 984);
        EXPECT(sweep.apu.pulse2.timer_period == 986);
    }

    {
        static Smb zero_shift;
        memset(&zero_shift, 0, sizeof zero_shift);
        zero_shift.apu.pulse1.channel = 1;
        zero_shift.apu.pulse1.timer_period = 1000;
        apu_write(&zero_shift, 0x4001, 0x80);
        EXPECT(zero_shift.apu.pulse1.sweep_enabled == 0);
        apu_write(&zero_shift, 0x4017, 0xff);
        EXPECT(zero_shift.apu.pulse1.timer_period == 1000);
    }

    {
        static Smb dac;
        memset(&dac, 0, sizeof dac);
        apu_write(&dac, 0x4011, 0x1f);
        EXPECT(dac.apu.raw_dac == 31);
        apu_write(&dac, 0x4011, 0x30);
        EXPECT(dac.apu.raw_dac == 48);
        apu_write(&dac, 0x4011, 0xff);
        EXPECT(dac.apu.raw_dac == 127);
    }

    {
        static Smb mixed;
        memset(&mixed, 0, sizeof mixed);
        apu_write(&mixed, 0x4011, 0x1f);
        apu_step(&mixed);
        /* TND lookup[76] is 6382. At 48 kHz Mednafen's DC blocker and gain
           produce this exact opening sequence for a constant mixer input. */
        EXPECT(mixed.audio_debias_multiplier == 8410977);
        EXPECT(mixed.audio[0] == 9552);
        EXPECT(mixed.audio[1] == 9535);
        EXPECT(mixed.audio[2] == 9514);
        EXPECT(mixed.audio[3] == 9498);
        EXPECT(mixed.audio[4] == 9478);
        EXPECT(mixed.audio[5] == 9460);
        EXPECT(mixed.audio[6] == 9442);
        EXPECT(mixed.audio[7] == 9421);
    }

    {
        static Smb sweep_limit;
        memset(&sweep_limit, 0, sizeof sweep_limit);
        sweep_limit.apu.pulse1.channel = 1;
        sweep_limit.apu.pulse1.timer_period = 2000;
        apu_write(&sweep_limit, 0x4001, 0x87);
        apu_write(&sweep_limit, 0x4017, 0xff);
        EXPECT(sweep_limit.apu.pulse1.timer_period == 2015);
        apu_step(&sweep_limit);
        EXPECT(sweep_limit.apu.pulse1.timer_period == 2030);
        apu_write(&sweep_limit, 0x4017, 0xff);
        EXPECT(sweep_limit.apu.pulse1.timer_period == 2045);
        apu_step(&sweep_limit);
        EXPECT(sweep_limit.apu.pulse1.timer_period == 2045);
    }

    {
        static Smb jump;
        memset(&jump, 0, sizeof jump);
        jump.apu.pulse1.channel = 1;
        jump.apu.pulse1.timer_period = 254;
        jump.apu.pulse1.sweep_value = 7;
        jump.apu.pulse1.sweep_period = 8;
        apu_write(&jump, 0x4017, 0xff);
        apu_write(&jump, 0x4001, 0xa7);
        apu_step(&jump);
        EXPECT(jump.apu.pulse1.timer_period == 254);
        EXPECT(jump.apu.pulse1.sweep_value == 3);
        apu_write(&jump, 0x4017, 0xff);
        EXPECT(jump.apu.pulse1.timer_period == 254);
        EXPECT(jump.apu.pulse1.sweep_value == 2);
        apu_step(&jump);
        EXPECT(jump.apu.pulse1.timer_period == 254);
        EXPECT(jump.apu.pulse1.sweep_value == 1);
        apu_write(&jump, 0x4017, 0xff);
        EXPECT(jump.apu.pulse1.timer_period == 255);
        EXPECT(jump.apu.pulse1.sweep_value == 3);
        apu_step(&jump);
        EXPECT(jump.apu.pulse1.timer_period == 255);
        EXPECT(jump.apu.pulse1.sweep_value == 2);
        apu_write(&jump, 0x4017, 0xff);
        EXPECT(jump.apu.pulse1.timer_period == 255);
        apu_step(&jump);
        EXPECT(jump.apu.pulse1.timer_period == 256);
    }

    {
        static Smb death;
        memset(&death, 0, sizeof death);
        death.apu.pulse1.channel = 1;
        death.apu.pulse1.timer_period = 239;
        death.apu.pulse1.sweep_value = 7;
        death.apu.pulse1.sweep_period = 8;
        apu_write(&death, 0x4017, 0xff);
        apu_write(&death, 0x4001, 0x94);
        apu_step(&death);
        EXPECT(death.apu.pulse1.timer_period == 239);
        EXPECT(death.apu.pulse1.sweep_value == 2);
        apu_write(&death, 0x4017, 0xff);
        EXPECT(death.apu.pulse1.timer_period == 239);
        EXPECT(death.apu.pulse1.sweep_value == 1);
        apu_step(&death);
        EXPECT(death.apu.pulse1.timer_period == 253);
        EXPECT(death.apu.pulse1.sweep_value == 2);
        apu_write(&death, 0x4017, 0xff);
        apu_step(&death);
        EXPECT(death.apu.pulse1.timer_period == 268);
        EXPECT(death.apu.pulse1.sweep_value == 2);
        apu_write(&death, 0x4017, 0xff);
        apu_step(&death);
        EXPECT(death.apu.pulse1.timer_period == 284);
    }

    if (g_fails)
        fprintf(stderr, "test_apu: %d failure(s)\n", g_fails);
    return g_fails ? 1 : 0;
}
