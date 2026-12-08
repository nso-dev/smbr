/* smbr engine. The frame logic in smb_code.c is a C23 port of
   Mitchell Sternke's SuperMarioBros-C (no upstream license; ported at the
   owner's request). Picture, sound and pads follow that engine. */
#ifndef SMBR_ENGINE_H
#define SMBR_ENGINE_H

#include <stddef.h>
#include <stdint.h>

#include "smb_const.h"

#define SMB_W 256
#define SMB_H 240
#define SMB_AUDIO_CAP 4096
/* NTSC frame rate 60.0988 Hz at 48 kHz: 798 samples, plus one extra
   whenever the remainder accumulator reaches 600988 (411576 per frame). */
#define SMB_AUDIO_HZ 48000
#define SMB_AUDIO_PERIOD 798
#define SMB_FPS_NUM 600988
#define SMB_FPS_DEN 10000
#define SMB_APU_FIR_TAPS 352
#define SMB_APU_HISTORY (SMB_APU_FIR_TAPS + 1)
#define SMB_APU_MAX_PHASES 64
#define SMB_NTSC_CPU_NUM 1789772727ULL
#define SMB_NTSC_CPU_DEN 1000ULL
#define SMB_ROM_SIZE 40976
#define SMB_PRG_SIZE 32768
#define SMB_CHR_SIZE 8192
#define SMB_ROM_SHA1 "ea343f4e445a9050d4b4fbac2c77d0693b1d0922"

enum {
    SMB_BTN_A = 0,
    SMB_BTN_B,
    SMB_BTN_SELECT,
    SMB_BTN_START,
    SMB_BTN_UP,
    SMB_BTN_DOWN,
    SMB_BTN_LEFT,
    SMB_BTN_RIGHT
};

typedef struct Ppu {
    uint8_t ctrl;
    uint8_t mask;
    uint8_t oam_addr;
    uint8_t scroll_x;
    uint8_t scroll_y;
    uint8_t write_toggle;
    uint8_t vram_buffer;
    uint8_t palette[32];
    uint8_t nametable[2048];
    uint8_t oam[256];
    uint16_t address;
    int status_cycle;
} Ppu;

typedef struct Pulse {
    uint8_t enabled;
    uint8_t channel;
    uint8_t length_enabled;
    uint8_t length_value;
    uint16_t timer_period;
    uint16_t timer_value;
    uint8_t duty_mode;
    uint8_t duty_value;
    uint8_t sweep_reload;
    uint8_t sweep_enabled;
    uint8_t sweep_negate;
    uint8_t sweep_shift;
    uint8_t sweep_period;
    uint8_t sweep_value;
    uint8_t envelope_enabled;
    uint8_t envelope_loop;
    uint8_t envelope_start;
    uint8_t envelope_period;
    uint8_t envelope_value;
    uint8_t envelope_volume;
    uint8_t constant_volume;
} Pulse;

typedef struct Triangle {
    uint8_t enabled;
    uint8_t length_enabled;
    uint8_t length_value;
    uint16_t timer_period;
    uint16_t timer_value;
    uint8_t duty_value;
    uint8_t counter_period;
    uint8_t counter_value;
    uint8_t counter_reload;
} Triangle;

typedef struct Noise {
    uint8_t enabled;
    uint8_t mode;
    uint16_t shift;
    uint8_t length_enabled;
    uint8_t length_value;
    uint16_t timer_period;
    uint16_t timer_value;
    uint8_t envelope_enabled;
    uint8_t envelope_loop;
    uint8_t envelope_start;
    uint8_t envelope_period;
    uint8_t envelope_value;
    uint8_t envelope_volume;
    uint8_t constant_volume;
} Noise;

typedef struct Apu {
    union {
        uint32_t frame_state;
        struct {
            uint8_t frame_value;
            uint8_t frame_mode5;
            uint8_t frame_write_pending;
            uint8_t raw_dac;
        };
    };
    uint32_t sample_err;
    int64_t audio_debias;
    int32_t frame_countdown_half;
    uint64_t cpu_cycle_err;
    uint64_t resample_input_count;
    uint64_t resample_input_index;
    uint16_t resample_phase;
    int16_t resample_history[SMB_APU_HISTORY];
    Pulse pulse1;
    Pulse pulse2;
    Triangle triangle;
    Noise noise;
} Apu;

typedef struct Pad {
    uint8_t buttons[8];
    uint8_t index;
    uint8_t strobe;
} Pad;

/* What a suspend file and nsomod_snapshot store. No pointers.
   The ROM image and the audio/pixel buffers stay outside. */
typedef struct SmbState {
    uint8_t a, x, y, s;
    uint8_t c, z, n;
    uint8_t ram[0x800];
    int ret_top;
    int ret_stack[100];
    Ppu ppu;
    Apu apu;
    Pad pad[2];
} SmbState;

typedef struct Smb {
    uint8_t a, x, y, s;
    uint8_t c, z, n;
    uint8_t ram[0x800];
    uint8_t prg[SMB_PRG_SIZE];
    uint8_t chr[SMB_CHR_SIZE];
    int ret_top;
    int ret_stack[100];
    Ppu ppu;
    Apu apu;
    Pad pad[2];
    int16_t audio[SMB_AUDIO_CAP];
    int audio_len;
    uint32_t audio_sample_rate;
    uint32_t audio_fps_num;
    uint32_t audio_fps_den;
    int64_t audio_debias_multiplier;
    uint16_t audio_fir_phases;
    uint32_t audio_ratio_dividend;
    uint32_t audio_phase_next[SMB_APU_MAX_PHASES];
    uint32_t audio_phase_step[SMB_APU_MAX_PHASES];
    int16_t audio_fir[SMB_APU_MAX_PHASES][SMB_APU_FIR_TAPS];
    uint8_t audio_fir_ready;
    uint32_t fb[SMB_W * SMB_H];
    char data_path[512];
    char rom_path[512];
} Smb;

void sha1(const uint8_t *data, size_t n, uint8_t out[20]);
void sha1_hex(const uint8_t dig[20], char hex[41]);

/* err receives a short message. Returns 0 on failure. */
int smb_load_bytes(Smb *e, const uint8_t *rom, size_t n, const char *data_path,
                   char *err, size_t err_n);
int smb_copy_str(char *dst, size_t cap, const char *src);
int smb_set_audio_timing(Smb *e, uint32_t sample_rate, uint32_t fps_num, uint32_t fps_den);
int smb_init(Smb *e, const char *rom_path, const char *data_path,
             char *err, size_t err_n);
void smb_reset(Smb *e);
void smb_update(Smb *e);
void smb_render(Smb *e);
void smb_rgba(const Smb *e, uint8_t *rgba);
void smb_rgb24(const Smb *e, uint8_t *rgb);
void smb_set_button(Smb *e, int player, int button, int down);
size_t smb_audio(Smb *e, int16_t *out, size_t max_frames);

void smb_state_export(const Smb *e, SmbState *s);
void smb_state_import(Smb *e, const SmbState *s);
int smb_state_save(Smb *e, const char *path);
int smb_state_load(Smb *e, const char *path);

void smb_code(Smb *e, int mode);

void smb_zn(Smb *e, uint8_t v);
void smb_set(Smb *e, uint8_t *p, uint8_t v);
void smb_add(Smb *e, uint8_t *p, uint8_t v);
void smb_sub(Smb *e, uint8_t *p, uint8_t v);
void smb_and(Smb *e, uint8_t *p, uint8_t v);
void smb_or(Smb *e, uint8_t *p, uint8_t v);
void smb_xor(Smb *e, uint8_t *p, uint8_t v);
void smb_shl(Smb *e, uint8_t *p, int shift);
void smb_shr(Smb *e, uint8_t *p, int shift);
void smb_inc(Smb *e, uint8_t *p);
void smb_dec(Smb *e, uint8_t *p);
void smb_rol(Smb *e, uint8_t *p);
void smb_ror(Smb *e, uint8_t *p);
uint8_t *smb_mut(Smb *e, uint16_t addr, uint8_t *tmp);
uint8_t smb_read(Smb *e, uint16_t addr);
void smb_write(Smb *e, uint16_t addr, uint8_t v);
uint16_t smb_w(Smb *e, uint16_t addr);
void smb_compare(Smb *e, uint8_t value1, uint8_t value2);
void smb_bit(Smb *e, uint8_t value);
void smb_pha(Smb *e);
void smb_pla(Smb *e);
void smb_push_ret(Smb *e, int index);
int smb_pop_ret(Smb *e);

void ppu_render(Smb *e);
uint8_t ppu_read(Smb *e, uint16_t addr);
void ppu_write(Smb *e, uint16_t addr, uint8_t value);
void ppu_dma(Smb *e, uint8_t page);

void apu_step(Smb *e);
void apu_write(Smb *e, uint16_t addr, uint8_t value);
void apu_set_audio_rate(Smb *e, uint32_t sample_rate);

#endif /* SMBR_ENGINE_H */
