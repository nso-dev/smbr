/* Audio unit, using Mednafen's NES frame, sweep, DAC and mixer rules.
   SMB writes $ff to $4017 and updates the DMC DAC during gameplay frames. */
#include "smb.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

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
    p->sweep_period = (uint8_t)(((value >> 4) & 7) + 1);
    p->sweep_negate = (uint8_t)(((value >> 3) & 1) == 1);
    p->sweep_shift = (uint8_t)(value & 7);
    p->sweep_enabled = (uint8_t)((value & 0x80) != 0 && p->sweep_shift != 0);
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

static int pulse_period_can_advance(const Pulse *p)
{
    uint32_t target;

    if (p->length_value == 0 || p->timer_period < 8)
        return 0;
    if (p->sweep_negate)
        return 1;
    target = (uint32_t)p->timer_period +
             (p->timer_period >> p->sweep_shift);
    if (target & 0x800)
        return 0;
    return 1;
}

static void pulse_step_timer(Pulse *p)
{
    uint16_t reload = (uint16_t)((p->timer_period + 1u) * 2u);

    if (p->timer_value > 1) {
        p->timer_value--;
    } else {
        p->timer_value = reload;
        if (pulse_period_can_advance(p))
            p->duty_value = (uint8_t)((p->duty_value + 1) & 7);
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
        uint32_t target = (uint32_t)p->timer_period + delta;
        if (target < 0x800)
            p->timer_period = (uint16_t)target;
    }
}

static void pulse_step_sweep(Pulse *p)
{
    if (p->sweep_value > 0)
        p->sweep_value--;

    if (p->sweep_value == 0) {
        p->sweep_value = p->sweep_period;
        if (p->sweep_enabled && p->timer_period >= 8)
            pulse_do_sweep(p);
    }

    if (p->sweep_reload) {
        p->sweep_value = p->sweep_period;
        p->sweep_reload = 0;
    }
}

static void pulse_step_length(Pulse *p)
{
    if (p->length_enabled && p->length_value > 0)
        p->length_value--;
}

static uint8_t pulse_output(const Pulse *p)
{
    uint16_t sweep_target;

    if (!p->enabled || p->length_value == 0)
        return 0;
    if (duty_table[p->duty_mode][p->duty_value] == 0)
        return 0;
    if (p->timer_period < 8 || p->timer_period > 0x7ff)
        return 0;
    if (!p->sweep_negate) {
        sweep_target = (uint16_t)(p->timer_period +
                                  (p->timer_period >> p->sweep_shift));
        if (sweep_target & 0x0800)
            return 0;
    }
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

static uint32_t pulse_mix_level(unsigned pulse)
{
    if (pulse == 0)
        return 0;
    return (uint32_t)(16.0 * 16 * 16 * 4 * 95.52 /
                      (8128.0 / pulse + 100.0));
}

static uint32_t tnd_mix_level(unsigned tnd)
{
    if (tnd == 0)
        return 0;
    return (uint32_t)(16.0 * 16 * 16 * 4 * 163.67 /
                      (24329.0 / tnd + 100.0));
}

static int32_t mix(const Smb *e)
{
    unsigned pulse = pulse_output(&e->apu.pulse1) +
                     pulse_output(&e->apu.pulse2);
    unsigned triangle = triangle_table[e->apu.triangle.duty_value] * 3u;
    unsigned noise = noise_output(&e->apu.noise) * 2u;
    uint32_t mixed = pulse_mix_level(pulse) +
                     tnd_mix_level(e->apu.raw_dac + triangle + noise);

    return (int32_t)mixed;
}

typedef struct FirSortEntry {
    uint16_t index;
    int16_t coefficient;
} FirSortEntry;

static double bessel_i0(double x)
{
    int n = 1;
    double diff = 1.0;
    double sum = 1.0;

    x /= 2.0;
    x *= x;
    do {
        diff *= x / ((double)n * n);
        sum += diff;
        n++;
    } while (diff / sum >= 1.0 / 16777216.0);
    return sum;
}

static int generate_audio_fir(Smb *e, uint32_t sample_rate)
{
    const unsigned taps = SMB_APU_FIR_TAPS;
    const double beta = 5.658;
    const double required_bandwidth = 3.62 / SMB_APU_FIR_TAPS;
    const double input_rate = 1789772.72727272;
    const double rate_error = 0.00004;
    double *filter;
    double findo = 0.0;
    double input_per_output = input_rate / sample_rate;
    unsigned phases = 0;
    unsigned dividend;
    unsigned phase;
    double approximate_ratio;
    double cutoff;
    double cutoff_robot;
    double cutoff_human;
    const double i0_beta = bessel_i0(beta);

    do {
        phases++;
        findo += input_per_output;
        approximate_ratio = floor(0.5 + findo) / phases;
    } while (phases < SMB_APU_MAX_PHASES &&
             fabs(1.0 - approximate_ratio / input_per_output) > rate_error);

    dividend = (unsigned)floor(0.5 + findo);
    if (phases == 0 || phases > SMB_APU_MAX_PHASES || dividend == 0)
        return 0;

    e->audio_fir_phases = (uint16_t)phases;
    e->audio_ratio_dividend = dividend;
    for (phase = 0; phase < phases; phase++) {
        unsigned index_pos = phase * dividend / phases;
        unsigned previous = phase == 0 ? 0 : (phase - 1) * dividend / phases;
        e->audio_phase_next[phase] = (phase + 1) % phases;
        e->audio_phase_step[phase] = index_pos - previous;
    }
    e->audio_phase_step[0] = dividend -
                             ((phases - 1) * dividend / phases);

    approximate_ratio = (double)dividend / phases;
    cutoff_robot = (1.0 / approximate_ratio - required_bandwidth) / phases;
    cutoff_human = ((24000.0 * 2.0) / input_rate) / phases;
    cutoff = cutoff_human < cutoff_robot ? cutoff_human : cutoff_robot;
    if (cutoff <= 0.0)
        return 0;

    filter = (double *)malloc((size_t)taps * phases * sizeof *filter);
    if (!filter)
        return 0;

    {
        const unsigned half = taps / 2;
        const double fs = cutoff / 2.0;
        unsigned i;
        double sum = 0.0;

        for (i = 0; i < half; i++) {
            double k = 0.5 + i;
            double r = sin(3.14159265358979323846 * 2.0 * k * fs) /
                       (3.14159265358979323846 * k);
            double ratio = k / half;
            double window = bessel_i0(beta * sqrt(1.0 - ratio * ratio)) /
                            i0_beta;
            r *= window;
            filter[half + i] = r;
            filter[half - i - 1] = r;
        }
        for (i = 0; i < taps * phases; i++)
            sum += filter[i];
        for (i = 0; i < taps * phases; i++)
            filter[i] /= sum;
    }

    for (phase = 0; phase < phases; phase++) {
        const unsigned source_phase = phases - 1 -
            (unsigned)(((uint64_t)phase * dividend) % phases);
        FirSortEntry sorted[SMB_APU_FIR_TAPS];
        double sum_d = 0.0;
        int64_t sum_i = 0;
        double sum_error;
        unsigned i;

        for (i = 0; i < taps; i++) {
            double c = filter[i * phases + source_phase] *
                       (double)(1U << 19) * phases;
            int32_t rounded = (int32_t)floor(0.5 + c);
            e->audio_fir[phase][i] = (int16_t)rounded;
            sorted[i].index = (uint16_t)i;
            sorted[i].coefficient = (int16_t)rounded;
            sum_d += c;
            sum_i += rounded;
        }

        for (i = 1; i < taps; i++) {
            FirSortEntry item = sorted[i];
            unsigned j = i;
            while (j > 0 &&
                   abs((int)sorted[j - 1].coefficient) <
                   abs((int)item.coefficient)) {
                sorted[j] = sorted[j - 1];
                j--;
            }
            sorted[j] = item;
        }

        sum_error = (sum_d < (double)(1U << 19) ?
                     sum_d : (double)(1U << 19)) - (double)sum_i;
        for (double threshold = 0.5625; sum_error != 0.0;
             threshold += 0.0625) {
            for (i = 0; i < taps; i++) {
                const unsigned index = sorted[i].index;
                const double c = filter[index * phases + source_phase] *
                                 (double)(1U << 19) * phases;
                int adjustment;
                int32_t adjusted;

                if (sum_error >= 0.75)
                    adjustment = 1;
                else if (sum_error <= -0.75)
                    adjustment = -1;
                else {
                    sum_error = 0.0;
                    break;
                }
                adjusted = (int32_t)e->audio_fir[phase][index] + adjustment;
                if (fabs(adjusted - c) < threshold &&
                    adjusted >= -32768 && adjusted < 32767) {
                    e->audio_fir[phase][index] = (int16_t)adjusted;
                    sum_error -= adjustment;
                }
            }
        }
    }

    free(filter);
    e->audio_fir_ready = 1;
    return 1;
}

/* The 352-tap, quality-0 Kaiser sinc and DC blocker use Mednafen's NTSC
   resampling ratio, cutoff, fixed-point coefficients and 5.216592 ms bias
   time constant. All filtering stays in C and uses the project's existing
   system math library. */
void apu_set_audio_rate(Smb *e, uint32_t sample_rate)
{
    const double log_base = 0.48988012564474974;
    double x;
    double term;
    double exp_minus_one;
    unsigned n;

    if (!e)
        return;
    e->audio_fir_ready = 0;
    e->audio_debias_multiplier = 0;
    if (sample_rate >= 2000) {
        x = log_base / (0.005216592 * (double)sample_rate);
        term = x;
        exp_minus_one = x;
        for (n = 2; n <= 12; n++) {
            term *= x / (double)n;
            exp_minus_one += term;
        }
        e->audio_debias_multiplier =
            (int64_t)((double)(UINT64_C(1) << 32) * exp_minus_one);
        e->audio_fir_ready = (uint8_t)generate_audio_fir(e, sample_rate);
    }
    e->apu.audio_debias = 0;
    e->apu.frame_countdown_half = 14915;
    e->apu.cpu_cycle_err = 0;
    e->apu.resample_input_count = 0;
    e->apu.resample_input_index = 0;
    e->apu.resample_phase = 0;
    memset(e->apu.resample_history, 0, sizeof e->apu.resample_history);
}

static int16_t output_sample(Smb *e, int32_t sample)
{
    int32_t sample_q16 = (int32_t)((uint32_t)sample << 16);
    int64_t delta = (int64_t)sample_q16 - e->apu.audio_debias;

    e->apu.audio_debias +=
        (delta * e->audio_debias_multiplier) >> 32;
    return (int16_t)(((sample - (e->apu.audio_debias >> 16)) * 384) >> 8);
}

static int32_t resample_wave(Smb *e, uint16_t phase)
{
    int32_t first[8] = { 0 };
    int32_t second[8] = { 0 };
    int32_t sum = 0;
    const unsigned start = (unsigned)(e->apu.resample_input_index %
                                      SMB_APU_HISTORY);
    unsigned i;

    for (i = 0; i < SMB_APU_FIR_TAPS / 2; i += 8) {
        unsigned j;
        for (j = 0; j < 8; j++) {
            unsigned input = start + i + j;
            if (input >= SMB_APU_HISTORY)
                input -= SMB_APU_HISTORY;
            first[j] += (int32_t)e->apu.resample_history[input] *
                        e->audio_fir[phase][i + j];
        }
    }
    for (i = 0; i < 8; i++)
        first[i] >>= 4;

    for (i = SMB_APU_FIR_TAPS / 2; i < SMB_APU_FIR_TAPS; i += 8) {
        unsigned j;
        for (j = 0; j < 8; j++) {
            unsigned input = start + i + j;
            if (input >= SMB_APU_HISTORY)
                input -= SMB_APU_HISTORY;
            second[j] += (int32_t)e->apu.resample_history[input] *
                         e->audio_fir[phase][i + j];
        }
    }
    for (i = 0; i < 8; i++)
        second[i] >>= 4;
    for (i = 0; i < 8; i++)
        sum += first[i] + second[i];
    return sum >> 15;
}

static void push_wave_sample(Smb *e, int32_t sample)
{
    Apu *apu = &e->apu;
    uint64_t input_count = apu->resample_input_count;

    apu->resample_history[input_count % SMB_APU_HISTORY] = (int16_t)sample;
    apu->resample_input_count++;
    if (!e->audio_fir_ready || e->audio_fir_phases == 0)
        return;

    while (apu->resample_input_index + SMB_APU_FIR_TAPS <
           apu->resample_input_count) {
        uint16_t phase = apu->resample_phase;
        int32_t filtered = resample_wave(e, phase);

        if (e->audio_len < SMB_AUDIO_CAP)
            e->audio[e->audio_len++] = output_sample(e, filtered);
        apu->resample_phase = (uint16_t)e->audio_phase_next[phase];
        apu->resample_input_index += e->audio_phase_step[apu->resample_phase];
    }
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

static void step_frame_counter(Smb *e)
{
    Apu *apu = &e->apu;

    /* Mednafen advances this on CPU-cycle deadlines. SMB writes $ff to $4017
       once per active frame: the write clocks immediately, then three timed
       events occur before the next write resets the phase. */
    apu->frame_value = (apu->frame_value + 1) & 3;
    step_envelope(e);
    if (apu->frame_value & 1) {
        step_sweep(e);
        step_length(e);
    }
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
    case 0x4011: e->apu.raw_dac = (uint8_t)(value & 0x7f); break;
    case 0x4015: write_control(e, value); break;
    case 0x4017:
        e->apu.frame_value = 0;
        e->apu.frame_mode5 = (uint8_t)((value & 0x80) != 0);
        e->apu.frame_write_pending = 1;
        e->apu.frame_countdown_half = 14915;
        if (e->apu.frame_mode5)
            step_frame_counter(e);
        break;
    default:
        break;
    }
}

void apu_step(Smb *e)
{
    uint32_t fps_num = e->audio_fps_num ? e->audio_fps_num : SMB_FPS_NUM;
    uint32_t fps_den = e->audio_fps_den ? e->audio_fps_den : SMB_FPS_DEN;
    uint64_t cycle_denominator = SMB_NTSC_CPU_DEN * (uint64_t)fps_num;
    uint64_t cycle_numerator = SMB_NTSC_CPU_NUM * (uint64_t)fps_den +
                               e->apu.cpu_cycle_err;
    uint32_t cycles;
    uint32_t cycle;

    if (!e->audio_fir_ready || e->audio_debias_multiplier == 0) {
        uint32_t rate = e->audio_sample_rate ?
                        e->audio_sample_rate : SMB_AUDIO_HZ;
        apu_set_audio_rate(e, rate);
    }

    cycles = (uint32_t)(cycle_numerator / cycle_denominator);
    e->apu.cpu_cycle_err = cycle_numerator % cycle_denominator;
    if (e->apu.frame_countdown_half == 0)
        e->apu.frame_countdown_half = 14915;

    for (cycle = 0; cycle < cycles; cycle++) {
        push_wave_sample(e, mix(e));
        pulse_step_timer(&e->apu.pulse1);
        pulse_step_timer(&e->apu.pulse2);
        noise_step_timer(&e->apu.noise);
        tri_step_timer(&e->apu.triangle);

        e->apu.frame_countdown_half -= 2;
        if (e->apu.frame_countdown_half <= 0) {
            /* Five-step mode skips the fourth timed event. Mednafen applies
               this extension inside FrameSoundUpdate, then adds one normal
               interval in the CPU hook. */
            if (e->apu.frame_mode5 && e->apu.frame_value == 3)
                e->apu.frame_countdown_half += 14915;
            step_frame_counter(e);
            e->apu.frame_countdown_half += 14915;
        }
    }
    e->apu.frame_write_pending = 0;
}
