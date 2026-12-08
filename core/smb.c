#include "smb.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint8_t pad_read(Pad *pad);
static void pad_write(Pad *pad, uint8_t value);

int smb_copy_str(char *dst, size_t cap, const char *src)
{
    size_t n;
    if (!dst || cap == 0)
        return 0;
    if (!src)
        src = "";
    n = strlen(src);
    if (n >= cap)
        return 0;
    memcpy(dst, src, n + 1);
    return 1;
}

int smb_set_audio_timing(Smb *e, uint32_t sample_rate, uint32_t fps_num, uint32_t fps_den)
{
    uint64_t samples_num;
    uint64_t max_frame_samples;

    if (!e || sample_rate == 0 || fps_num == 0 || fps_den == 0)
        return 0;
    samples_num = (uint64_t)sample_rate * fps_den;
    max_frame_samples = samples_num / fps_num + (samples_num % fps_num != 0);
    if (max_frame_samples > SMB_AUDIO_CAP)
        return 0;
    e->audio_sample_rate = sample_rate;
    e->audio_fps_num = fps_num;
    e->audio_fps_den = fps_den;
    e->apu.sample_err = 0;
    e->apu.audio_debias = 0;
    apu_set_audio_rate(e, sample_rate);
    e->audio_len = 0;
    return 1;
}

static void boot_parts(Smb *e)
{
    e->apu.pulse1.channel = 1;
    e->apu.pulse2.channel = 2;
    e->apu.pulse1.timer_value = 2048;
    e->apu.pulse2.timer_value = 2048;
    e->apu.triangle.timer_value = 1;
    e->apu.noise.shift = 1;
    e->apu.noise.timer_value = 2048;
    e->pad[0].strobe = 1;
    e->pad[1].strobe = 1;
}

static int header_ok(const uint8_t *rom, size_t n, char *err, size_t err_n)
{
    unsigned mapper;
    if (n != SMB_ROM_SIZE) {
        snprintf(err, err_n, "smbr: ROM is %zu bytes, want %d", n, SMB_ROM_SIZE);
        return 0;
    }
    if (rom[0] != 'N' || rom[1] != 'E' || rom[2] != 'S' || rom[3] != 0x1a) {
        snprintf(err, err_n, "smbr: not an iNES file");
        return 0;
    }
    mapper = (unsigned)(rom[6] >> 4) | ((unsigned)(rom[7] & 0xf0));
    if (rom[4] != 2 || rom[5] != 1 || mapper != 0 || (rom[6] & 0x01) == 0 ||
        (rom[6] & 0x04) != 0) {
        snprintf(err, err_n,
                 "smbr: need mapper 0, vertical mirroring, 32KB PRG, 8KB CHR, no trainer");
        return 0;
    }
    return 1;
}

int smb_load_bytes(Smb *e, const uint8_t *rom, size_t n, const char *data_path,
                   char *err, size_t err_n)
{
    uint8_t dig[20];
    char hex[41];

    if (!e || !rom || !err || err_n == 0)
        return 0;
    memset(e, 0, sizeof *e);
    boot_parts(e);
    e->audio_sample_rate = SMB_AUDIO_HZ;
    e->audio_fps_num = SMB_FPS_NUM;
    e->audio_fps_den = SMB_FPS_DEN;
    apu_set_audio_rate(e, SMB_AUDIO_HZ);
    if (data_path && !smb_copy_str(e->data_path, sizeof e->data_path, data_path)) {
        snprintf(err, err_n, "smbr: data path is too long");
        return 0;
    }
    if (!header_ok(rom, n, err, err_n))
        return 0;
    sha1(rom, n, dig);
    sha1_hex(dig, hex);
    if (strcmp(hex, SMB_ROM_SHA1) != 0) {
        snprintf(err, err_n,
                 "smbr: SHA-1 %s is not Super Mario Bros. (World) PRG0 (%s)",
                 hex, SMB_ROM_SHA1);
        return 0;
    }
    memcpy(e->prg, rom + 16, SMB_PRG_SIZE);
    memcpy(e->chr, rom + 16 + SMB_PRG_SIZE, SMB_CHR_SIZE);
    err[0] = 0;
    return 1;
}

int smb_init(Smb *e, const char *rom_path, const char *data_path,
             char *err, size_t err_n)
{
    FILE *f;
    uint8_t *buf;
    long sz;
    size_t n;
    int ok;

    if (!rom_path || !rom_path[0]) {
        snprintf(err, err_n, "smbr: no ROM path");
        return 0;
    }
    f = fopen(rom_path, "rb");
    if (!f) {
        const char *prefix = "smbr: cannot open ROM ";
        size_t pn = strlen(prefix);
        size_t rn;
        size_t room;
        if (!err || err_n == 0)
            return 0;
        if (pn >= err_n) {
            err[0] = 0;
            return 0;
        }
        memcpy(err, prefix, pn);
        room = err_n - 1 - pn;
        rn = strlen(rom_path);
        if (rn > room)
            rn = room;
        memcpy(err + pn, rom_path, rn);
        err[pn + rn] = 0;
        return 0;
    }
    if (fseek(f, 0, SEEK_END) != 0) {
        fclose(f);
        snprintf(err, err_n, "smbr: cannot size ROM");
        return 0;
    }
    sz = ftell(f);
    if (sz < 0 || sz > 1024 * 1024) {
        fclose(f);
        snprintf(err, err_n, "smbr: ROM size rejected");
        return 0;
    }
    rewind(f);
    buf = malloc(sizeof *buf * (size_t)sz);
    if (!buf) {
        fclose(f);
        snprintf(err, err_n, "smbr: out of memory");
        return 0;
    }
    n = fread(buf, 1, (size_t)sz, f);
    fclose(f);
    if (n != (size_t)sz) {
        free(buf);
        snprintf(err, err_n, "smbr: short read of ROM");
        return 0;
    }
    ok = smb_load_bytes(e, buf, n, data_path, err, err_n);
    free(buf);
    if (ok && !smb_copy_str(e->rom_path, sizeof e->rom_path, rom_path)) {
        snprintf(err, err_n, "smbr: ROM path is too long");
        return 0;
    }
    return ok;
}

void smb_reset(Smb *e)
{
    smb_code(e, 0);
}

void smb_update(Smb *e)
{
    smb_code(e, 1);
    apu_step(e);
}

void smb_render(Smb *e)
{
    ppu_render(e);
}

static void unpack(uint32_t p, uint8_t *r, uint8_t *g, uint8_t *b)
{
    *r = (uint8_t)((p >> 16) & 0xff);
    *g = (uint8_t)((p >> 8) & 0xff);
    *b = (uint8_t)(p & 0xff);
}

void smb_rgba(const Smb *e, uint8_t *rgba)
{
    int i;
    for (i = 0; i < SMB_W * SMB_H; i++) {
        unpack(e->fb[i], &rgba[i * 4], &rgba[i * 4 + 1], &rgba[i * 4 + 2]);
        rgba[i * 4 + 3] = 255;
    }
}

void smb_rgb24(const Smb *e, uint8_t *rgb)
{
    int i;
    for (i = 0; i < SMB_W * SMB_H; i++)
        unpack(e->fb[i], &rgb[i * 3], &rgb[i * 3 + 1], &rgb[i * 3 + 2]);
}

void smb_set_button(Smb *e, int player, int button, int down)
{
    if (player < 0 || player > 1 || button < 0 || button > 7)
        return;
    e->pad[player].buttons[button] = down ? 1 : 0;
}

size_t smb_audio(Smb *e, int16_t *out, size_t max_frames)
{
    size_t n;
    size_t i;
    if (!out || max_frames == 0 || e->audio_len <= 0)
        return 0;
    n = (size_t)e->audio_len;
    if (n > max_frames)
        n = max_frames;
    for (i = 0; i < n; i++)
        out[i] = e->audio[i];
    e->audio_len -= (int)n;
    memmove(e->audio, e->audio + n,
            (size_t)e->audio_len * sizeof e->audio[0]);
    return n;
}

void smb_zn(Smb *e, uint8_t v)
{
    e->z = (uint8_t)(v == 0);
    e->n = (uint8_t)((v & 0x80) != 0);
}

void smb_set(Smb *e, uint8_t *p, uint8_t v)
{
    *p = v;
    smb_zn(e, v);
}

void smb_add(Smb *e, uint8_t *p, uint8_t v)
{
    uint16_t temp = (uint16_t)(*p + v + (e->c ? 1 : 0));
    *p = (uint8_t)temp;
    smb_zn(e, *p);
    e->c = (uint8_t)(temp > 0xff);
}

void smb_sub(Smb *e, uint8_t *p, uint8_t v)
{
    uint16_t temp = (uint16_t)(*p - v - (e->c ? 0 : 1));
    *p = (uint8_t)temp;
    smb_zn(e, *p);
    e->c = (uint8_t)(temp < 0x100);
}

void smb_and(Smb *e, uint8_t *p, uint8_t v)
{
    *p = (uint8_t)(*p & v);
    smb_zn(e, *p);
}

void smb_or(Smb *e, uint8_t *p, uint8_t v)
{
    *p = (uint8_t)(*p | v);
    smb_zn(e, *p);
}

void smb_xor(Smb *e, uint8_t *p, uint8_t v)
{
    *p = (uint8_t)(*p ^ v);
    smb_zn(e, *p);
}

void smb_shl(Smb *e, uint8_t *p, int shift)
{
    int i;
    for (i = 0; i < shift; i++) {
        e->c = (uint8_t)((*p & 0x80) != 0);
        *p = (uint8_t)((*p << 1) & 0xfe);
        smb_zn(e, *p);
    }
}

void smb_shr(Smb *e, uint8_t *p, int shift)
{
    int i;
    for (i = 0; i < shift; i++) {
        e->c = (uint8_t)((*p & 0x01) != 0);
        *p = (uint8_t)((*p >> 1) & 0x7f);
        smb_zn(e, *p);
    }
}

void smb_inc(Smb *e, uint8_t *p)
{
    *p = (uint8_t)(*p + 1);
    smb_zn(e, *p);
}

void smb_dec(Smb *e, uint8_t *p)
{
    *p = (uint8_t)(*p - 1);
    smb_zn(e, *p);
}

void smb_rol(Smb *e, uint8_t *p)
{
    uint8_t bit7 = (uint8_t)((*p & 0x80) != 0);
    *p = (uint8_t)(*p << 1);
    if (e->c)
        *p |= 1;
    e->c = bit7;
    smb_zn(e, *p);
}

void smb_ror(Smb *e, uint8_t *p)
{
    uint8_t bit0 = (uint8_t)((*p & 0x01) != 0);
    *p = (uint8_t)(*p >> 1);
    if (e->c)
        *p |= 0x80;
    e->c = bit0;
    smb_zn(e, *p);
}

static uint8_t *smb_ptr(Smb *e, uint16_t address)
{
    if (address >= 0x8000)
        return e->prg + (address - 0x8000);
    if (address < 0x2000)
        return e->ram + (address & 0x7ff);
    return NULL;
}

uint8_t *smb_mut(Smb *e, uint16_t addr, uint8_t *tmp)
{
    uint8_t *p = smb_ptr(e, addr);
    if (p)
        return p;
    *tmp = smb_read(e, addr);
    return tmp;
}

uint8_t smb_read(Smb *e, uint16_t address)
{
    if (address >= 0x8000)
        return e->prg[address - 0x8000];
    if (address < 0x2000)
        return e->ram[address & 0x7ff];
    if (address < 0x4000)
        return ppu_read(e, (uint16_t)(0x2000 + (address & 0x7)));
    if (address < 0x4020) {
        if (address == 0x4016)
            return pad_read(&e->pad[0]);
        if (address == 0x4017)
            return pad_read(&e->pad[1]);
    }
    return 0;
}

void smb_write(Smb *e, uint16_t address, uint8_t value)
{
    if (address < 0x2000) {
        e->ram[address & 0x7ff] = value;
        return;
    }
    if (address < 0x4000) {
        ppu_write(e, (uint16_t)(0x2000 + (address & 0x7)), value);
        return;
    }
    if (address < 0x4020) {
        if (address == 0x4014) {
            ppu_dma(e, value);
            return;
        }
        if (address == 0x4016) {
            pad_write(&e->pad[0], value);
            pad_write(&e->pad[1], value);
            return;
        }
        apu_write(e, address, value);
    }
}

uint16_t smb_w(Smb *e, uint16_t address)
{
    uint8_t a = (uint8_t)address;
    return (uint16_t)smb_read(e, a) +
           (uint16_t)((uint16_t)smb_read(e, (uint8_t)(a + 1)) << 8);
}

void smb_compare(Smb *e, uint8_t value1, uint8_t value2)
{
    uint8_t result = (uint8_t)(value1 - value2);
    e->c = (uint8_t)(value1 >= value2);
    smb_zn(e, result);
}

void smb_bit(Smb *e, uint8_t value)
{
    e->n = (uint8_t)((value & 0x80) != 0);
    e->z = (uint8_t)((e->a & value) == 0);
}

void smb_pha(Smb *e)
{
    smb_write(e, (uint16_t)(0x100 | e->s), e->a);
    e->s--;
}

void smb_pla(Smb *e)
{
    e->s++;
    smb_set(e, &e->a, smb_read(e, (uint16_t)(0x100 | e->s)));
}

void smb_push_ret(Smb *e, int index)
{
    e->ret_stack[++e->ret_top] = index;
}

int smb_pop_ret(Smb *e)
{
    return e->ret_stack[e->ret_top--];
}

static uint8_t pad_read(Pad *pad)
{
    uint8_t value = 1;
    if (pad->index < 8)
        value = pad->buttons[pad->index] ? 0x41 : 0x40;
    if ((pad->strobe & 1) == 0)
        pad->index++;
    return value;
}

static void pad_write(Pad *pad, uint8_t value)
{
    if ((value & 1) == 0 && (pad->strobe & 1) == 1)
        pad->index = 0;
    pad->strobe = value;
}
