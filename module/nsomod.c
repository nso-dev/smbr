/* NSO module. No window: the picture is a Texture2D in NSO's raylib.
   Writes go through smb_state_save, which refuses paths outside data_path.
   The ROM is only read, via nsomod_set_rom (or SMBR_ROM if the host has not
   grown the H2 export yet). */
#include "nsomod.h"

#include <raylib.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "smb.h"

#define EXPORT __attribute__((visibility("default")))

static Smb game;
static int started;
static char rom_path[512];
static Texture2D tex;
static uint8_t rgba[SMB_W * SMB_H * 4];
static uint8_t rgb[SMB_W * SMB_H * 3];
static NsomodInput held[2];

static void apply_pad(int player, const NsomodInput *in)
{
    if (!in)
        return;
    smb_set_button(&game, player, SMB_BTN_A, in->a);
    smb_set_button(&game, player, SMB_BTN_B, in->b);
    smb_set_button(&game, player, SMB_BTN_SELECT, in->select);
    smb_set_button(&game, player, SMB_BTN_START, in->start);
    smb_set_button(&game, player, SMB_BTN_UP, in->up);
    smb_set_button(&game, player, SMB_BTN_DOWN, in->down);
    smb_set_button(&game, player, SMB_BTN_LEFT, in->left);
    smb_set_button(&game, player, SMB_BTN_RIGHT, in->right);
}

static bool mod_init(const NsomodConfig *cfg)
{
    char err[256];
    const char *rom;
    Image img;

    if (!cfg || !cfg->data_path || !cfg->data_path[0]) {
        fprintf(stderr, "smbr: init needs a data directory\n");
        return false;
    }
    if (!started) {
        rom = rom_path[0] ? rom_path : getenv("SMBR_ROM");
        if (!rom || !rom[0]) {
            fprintf(stderr, "smbr: call nsomod_set_rom before init (or set SMBR_ROM)\n");
            return false;
        }
        if (!smb_init(&game, rom, cfg->data_path, err, sizeof err)) {
            fprintf(stderr, "%s\n", err);
            return false;
        }
        smb_reset(&game);
        started = 1;
    } else {
        if (!smb_copy_str(game.data_path, sizeof game.data_path, cfg->data_path))
            return false;
    }
    if (tex.id)
        UnloadTexture(tex);
    img = GenImageColor(SMB_W, SMB_H, (Color){0, 0, 0, 255});
    tex = LoadTextureFromImage(img);
    UnloadImage(img);
    if (tex.id)
        SetTextureFilter(tex, TEXTURE_FILTER_POINT);
    return tex.id != 0;
}

static NsomodFrame mod_frame(const NsomodInput *p1)
{
    NsomodFrame frame;
    apply_pad(0, p1 ? p1 : &held[0]);
    apply_pad(1, &held[1]);
    smb_update(&game);
    smb_render(&game);
    smb_rgba(&game, rgba);
    smb_rgb24(&game, rgb);
    if (tex.id)
        UpdateTexture(tex, rgba);
    frame.rgb24 = rgb;
    frame.width = SMB_W;
    frame.height = SMB_H;
    frame.aspect_x = 4;
    frame.aspect_y = 3;
    return frame;
}

static size_t mod_audio(int16_t *out, size_t max)
{
    if (!out || max == 0)
        return 0;
    return smb_audio(&game, out, max);
}

static bool mod_save(const char *path)
{
    return smb_state_save(&game, path) ? true : false;
}

static bool mod_load(const char *path)
{
    return smb_state_load(&game, path) ? true : false;
}

static void mod_shutdown(void)
{
    if (tex.id)
        UnloadTexture(tex);
    tex.id = 0;
    started = 0;
    memset(&game, 0, sizeof game);
    memset(held, 0, sizeof held);
}

static bool snap_save(void *buf)
{
    if (!buf)
        return false;
    smb_state_export(&game, buf);
    return true;
}

static bool snap_load(const void *buf)
{
    if (!buf)
        return false;
    smb_state_import(&game, buf);
    return true;
}

EXPORT const NsomodApi *nsomod_get_api(void)
{
    static const NsomodApi api = {
        .version = NSOMOD_API_VERSION,
        .fb_w = SMB_W,
        .fb_h = SMB_H,
        /* 60.0988. audio_pull returns the 798 or 799 samples this frame queued. */
        .fps = (double)SMB_FPS_NUM / (double)SMB_FPS_DEN,
        .channels = 1,
        .init = mod_init,
        .frame = mod_frame,
        .audio_pull = mod_audio,
        .state_save = mod_save,
        .state_load = mod_load,
        .shutdown = mod_shutdown,
        .keep_loaded = true,
    };
    return &api;
}

EXPORT const char *nsomod_raylib_version(void)
{
    return RAYLIB_VERSION;
}

EXPORT bool nsomod_frame_texture(NsomodTexture *out)
{
    if (!out || !tex.id)
        return false;
    out->id = tex.id;
    out->width = SMB_W;
    out->height = SMB_H;
    out->flip_y = false;
    return true;
}

EXPORT void nsomod_input_pads(const NsomodInput *pads, int count)
{
    int n = count;
    if (n > 2)
        n = 2;
    if (n < 0)
        n = 0;
    memset(held, 0, sizeof held);
    if (pads && n > 0)
        memcpy(held, pads, (size_t)n * sizeof *pads);
}

EXPORT void nsomod_set_rom(const char *path)
{
    if (!path || !smb_copy_str(rom_path, sizeof rom_path, path))
        rom_path[0] = 0;
}

EXPORT const NsomodSnapshot *nsomod_snapshot(void)
{
    static const NsomodSnapshot snap = {
        .size = sizeof(SmbState),
        .save = snap_save,
        .load = snap_load,
    };
    return &snap;
}
