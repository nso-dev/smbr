/* Audio unit, ported from SuperMarioBros-C source/Emulation/APU.cpp.
   One frame is four quarter-frames of 3729 timer steps. Output is unsigned
   8-bit in the engine buffer; smb_audio shifts it to int16. */
#include "smb.h"

/* 48000 * 10000 = 798 * 600988 + 411576 */

static const uint8_t length_table[32] = {
    10, 254, 20, 2, 40, 4, 80, 6, 160, 8, 60, 10, 14, 12, 26, 14,
    12, 16, 24, 18, 48, 20, 96, 22, 192, 24, 72, 26, 16, 28, 32, 30
};

static const uint8_t duty_table[4][8] = {
    {0, 1, 0, 0, 0, 0, 0, 0},
    {0, 1, 1, 0, 0, 0, 0, 0},
    {0, 1, 1, 1, 1, 0, 0, 0},
    {1, 0, 0, 1, 1, 1, 1, 1}
};

static const uint8_t triangle_table[32] = {
    15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0,
    0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15
};

static const uint16_t noise_table[16] = {
    4, 8, 16, 32, 64, 96, 128, 160, 202, 254, 380, 508, 762, 1016, 2034, 4068
};

static void pulse_control(Pulse *p, uint8_t value)
{
    p->duty_mode = (uint8_t)((value >> 6) & 3);
    p->length_enabled = (uint8_t)(((value >> 5) & 1) == 0);
    p->envelope_loop = (uint8_t)(((value >> 5) & 1) == 1);
    p->envelope_enabled = (uint8_t)(((value >> 4) & 1) == 0);
    p->envelope_period = (uint8_t)(value & 15);
    p->constant_volume = (uint8_t)(value & 15);
    p->envelope_start = 1;
}

static void pulse_sweep(Pulse *p, uint8_t value)
{
    p->sweep_enabled = (uint8_t)(((value >> 7) & 1) == 1);
    p->sweep_period = (uint8_t)(((value >> 4) & 7) + 1);
    p->sweep_negate = (uint8_t)(((value >> 3) & 1) == 1);
    p->sweep_shift = (uint8_t)(value & 7);
    p->sweep_reload = 1;
}

static void pulse_timer_low(Pulse *p, uint8_t value)
{
    p->timer_period = (uint16_t)((p->timer_period & 0xff00) | value);
}

static void pulse_timer_high(Pulse *p, uint8_t value)
{
    p->length_value = length_table[value >> 3];
    p->timer_period = (uint16_t)((p->timer_period & 0xff) | ((uint16_t)(value & 7) << 8));
    p->envelope_start = 1;
    p->duty_value = 0;
}

static void pulse_step_timer(Pulse *p)
{
    if (p->timer_value == 0) {
        p->timer_value = p->timer_period;
        p->duty_value = (uint8_t)((p->duty_value + 1) % 8);
    } else {
        p->timer_value--;
    }
}

static void pulse_step_envelope(Pulse *p)
{
    if (p->envelope_start) {
        p->envelope_volume = 15;
        p->envelope_value = p->envelope_period;
        p->envelope_start = 0;
    } else if (p->envelope_value > 0) {
        p->envelope_value--;
    } else {
        if (p->envelope_volume > 0)
            p->envelope_volume--;
        else if (p->envelope_loop)
            p->envelope_volume = 15;
        p->envelope_value = p->envelope_period;
    }
}

static void pulse_do_sweep(Pulse *p)
{
    uint16_t delta = (uint16_t)(p->timer_period >> p->sweep_shift);
    if (p->sweep_negate) {
        p->timer_period = (uint16_t)(p->timer_period - delta);
        if (p->channel == 1)
            p->timer_period--;
    } else {
        p->timer_period = (uint16_t)(p->timer_period + delta);
    }
}

static void pulse_step_sweep(Pulse *p)
{
    if (p->sweep_reload) {
        if (p->sweep_enabled && p->sweep_value == 0)
            pulse_do_sweep(p);
        p->sweep_value = p->sweep_period;
        p->sweep_reload = 0;
    } else if (p->sweep_value > 0) {
        p->sweep_value--;
    } else {
        if (p->sweep_enabled)
            pulse_do_sweep(p);
        p->sweep_value = p->sweep_period;
    }
}

static void pulse_step_length(Pulse *p)
{
    if (p->length_enabled && p->length_value > 0)
        p->length_value--;
}

static uint8_t pulse_output(const Pulse *p)
{
    if (!p->enabled || p->length_value == 0)
        return 0;
    if (duty_table[p->duty_mode][p->duty_value] == 0)
        return 0;
    if (p->timer_period < 8 || p->timer_period > 0x7ff)
        return 0;
    if (p->envelope_enabled)
        return p->envelope_volume;
    return p->constant_volume;
}

static void tri_control(Triangle *t, uint8_t value)
{
    t->length_enabled = (uint8_t)(((value >> 7) & 1) == 0);
    t->counter_period = (uint8_t)(value & 0x7f);
}

static void tri_timer_low(Triangle *t, uint8_t value)
{
    t->timer_period = (uint16_t)((t->timer_period & 0xff00) | value);
}

static void tri_timer_high(Triangle *t, uint8_t value)
{
    t->length_value = length_table[value >> 3];
    t->timer_period = (uint16_t)((t->timer_period & 0x00ff) | ((uint16_t)(value & 7) << 8));
    t->timer_value = t->timer_period;
    t->counter_reload = 1;
}

static void tri_step_timer(Triangle *t)
{
    if (t->timer_value == 0) {
        t->timer_value = t->timer_period;
        if (t->length_value > 0 && t->counter_value > 0)
            t->duty_value = (uint8_t)((t->duty_value + 1) % 32);
    } else {
        t->timer_value--;
    }
}

static void tri_step_length(Triangle *t)
{
    if (t->length_enabled && t->length_value > 0)
        t->length_value--;
}

static void tri_step_counter(Triangle *t)
{
    if (t->counter_reload)
        t->counter_value = t->counter_period;
    else if (t->counter_value > 0)
        t->counter_value--;
    if (t->length_enabled)
        t->counter_reload = 0;
}

static uint8_t tri_output(const Triangle *t)
{
    if (!t->enabled || t->length_value == 0 || t->counter_value == 0)
        return 0;
    return triangle_table[t->duty_value];
}

static void noise_control(Noise *n, uint8_t value)
{
    n->length_enabled = (uint8_t)(((value >> 5) & 1) == 0);
    n->envelope_loop = (uint8_t)(((value >> 5) & 1) == 1);
    n->envelope_enabled = (uint8_t)(((value >> 4) & 1) == 0);
    n->envelope_period = (uint8_t)(value & 15);
    n->constant_volume = (uint8_t)(value & 15);
    n->envelope_start = 1;
}

static void noise_period(Noise *n, uint8_t value)
{
    n->mode = (uint8_t)((value & 0x80) == 0x80);
    n->timer_period = noise_table[value & 0x0f];
}

static void noise_length(Noise *n, uint8_t value)
{
    n->length_value = length_table[value >> 3];
    n->envelope_start = 1;
}

static void noise_step_timer(Noise *n)
{
    if (n->timer_value == 0) {
        uint8_t shift = n->mode ? 6 : 1;
        uint16_t b1 = (uint16_t)(n->shift & 1);
        uint16_t b2 = (uint16_t)((n->shift >> shift) & 1);
        n->timer_value = n->timer_period;
        n->shift = (uint16_t)(n->shift >> 1);
        n->shift = (uint16_t)(n->shift | ((b1 ^ b2) << 14));
    } else {
        n->timer_value--;
    }
}

static void noise_step_envelope(Noise *n)
{
    if (n->envelope_start) {
        n->envelope_volume = 15;
        n->envelope_value = n->envelope_period;
        n->envelope_start = 0;
    } else if (n->envelope_value > 0) {
        n->envelope_value--;
    } else {
        if (n->envelope_volume > 0)
            n->envelope_volume--;
        else if (n->envelope_loop)
            n->envelope_volume = 15;
        n->envelope_value = n->envelope_period;
    }
}

static void noise_step_length(Noise *n)
{
    if (n->length_enabled && n->length_value > 0)
        n->length_value--;
}

static uint8_t noise_output(const Noise *n)
{
    if (!n->enabled || n->length_value == 0)
        return 0;
    if ((n->shift & 1) == 1)
        return 0;
    if (n->envelope_enabled)
        return n->envelope_volume;
    return n->constant_volume;
}

static uint8_t mix(const Smb *e)
{
    double pulse_out = 0.00752 * (pulse_output(&e->apu.pulse1) + pulse_output(&e->apu.pulse2));
    double tnd_out = 0.00851 * tri_output(&e->apu.triangle) + 0.00494 * noise_output(&e->apu.noise);
    double sample = 255.0 * (pulse_out + tnd_out);
    if (sample < 0)
        sample = 0;
    if (sample > 255)
        sample = 255;
    return (uint8_t)sample;
}

static void step_envelope(Smb *e)
{
    pulse_step_envelope(&e->apu.pulse1);
    pulse_step_envelope(&e->apu.pulse2);
    tri_step_counter(&e->apu.triangle);
    noise_step_envelope(&e->apu.noise);
}

static void step_sweep(Smb *e)
{
    pulse_step_sweep(&e->apu.pulse1);
    pulse_step_sweep(&e->apu.pulse2);
}

static void step_length(Smb *e)
{
    pulse_step_length(&e->apu.pulse1);
    pulse_step_length(&e->apu.pulse2);
    tri_step_length(&e->apu.triangle);
    noise_step_length(&e->apu.noise);
}

static void write_control(Smb *e, uint8_t value)
{
    e->apu.pulse1.enabled = (uint8_t)((value & 1) == 1);
    e->apu.pulse2.enabled = (uint8_t)((value & 2) == 2);
    e->apu.triangle.enabled = (uint8_t)((value & 4) == 4);
    e->apu.noise.enabled = (uint8_t)((value & 8) == 8);
    if (!e->apu.pulse1.enabled)
        e->apu.pulse1.length_value = 0;
    if (!e->apu.pulse2.enabled)
        e->apu.pulse2.length_value = 0;
    if (!e->apu.triangle.enabled)
        e->apu.triangle.length_value = 0;
    if (!e->apu.noise.enabled)
        e->apu.noise.length_value = 0;
}

void apu_write(Smb *e, uint16_t address, uint8_t value)
{
    switch (address) {
    case 0x4000: pulse_control(&e->apu.pulse1, value); break;
    case 0x4001: pulse_sweep(&e->apu.pulse1, value); break;
    case 0x4002: pulse_timer_low(&e->apu.pulse1, value); break;
    case 0x4003: pulse_timer_high(&e->apu.pulse1, value); break;
    case 0x4004: pulse_control(&e->apu.pulse2, value); break;
    case 0x4005: pulse_sweep(&e->apu.pulse2, value); break;
    case 0x4006: pulse_timer_low(&e->apu.pulse2, value); break;
    case 0x4007: pulse_timer_high(&e->apu.pulse2, value); break;
    case 0x4008: tri_control(&e->apu.triangle, value); break;
    case 0x400a: tri_timer_low(&e->apu.triangle, value); break;
    case 0x400b: tri_timer_high(&e->apu.triangle, value); break;
    case 0x400c: noise_control(&e->apu.noise, value); break;
    case 0x400d:
    case 0x400e: noise_period(&e->apu.noise, value); break;
    case 0x400f: noise_length(&e->apu.noise, value); break;
    case 0x4015: write_control(e, value); break;
    case 0x4017:
        step_envelope(e);
        step_sweep(e);
        step_length(e);
        break;
    default:
        break;
    }
}

static int frame_samples(Smb *e)
{
    int n = SMB_AUDIO_PERIOD;
    e->apu.sample_err += 411576u;
    if (e->apu.sample_err >= (uint32_t)SMB_FPS_NUM) {
        e->apu.sample_err -= (uint32_t)SMB_FPS_NUM;
        n++;
    }
    return n;
}

void apu_step(Smb *e)
{
    int quarter;
    int total = frame_samples(e);
    int base = total / 4;
    int extra = total % 4;

    for (quarter = 0; quarter < 4; quarter++) {
        int samples = base + (quarter < extra ? 1 : 0);
        int j = 0;
        int step;
        e->apu.frame_value = (e->apu.frame_value + 1) % 5;
        switch (e->apu.frame_value) {
        case 1:
        case 3:
            step_envelope(e);
            break;
        case 0:
        case 2:
            step_envelope(e);
            step_sweep(e);
            step_length(e);
            break;
        default:
            break;
        }
        if (e->audio_len + samples > SMB_AUDIO_CAP)
            samples = SMB_AUDIO_CAP - e->audio_len;
        if (samples < 0)
            samples = 0;
        for (step = 0; step < 3729; step++) {
            if (samples > 0 && j < samples &&
                (step / 3729.0) > (j / (double)samples)) {
                e->audio[e->audio_len + j] = mix(e);
                j++;
            }
            pulse_step_timer(&e->apu.pulse1);
            pulse_step_timer(&e->apu.pulse2);
            noise_step_timer(&e->apu.noise);
            tri_step_timer(&e->apu.triangle);
            tri_step_timer(&e->apu.triangle);
        }
        e->audio_len += samples;
    }
}
