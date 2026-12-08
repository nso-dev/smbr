/* Standalone player. The ROM is baked in at build time, so this is just ./smbr.
   The NSO module does not open a window. Keys match SuperMarioBros-C:
   X A, Z B, Backspace Select, Enter Start, arrows, R reset, Esc quit. */
#include "smb.h"

#include <raylib.h>

#include <stdatomic.h>
#include <stdio.h>
#include <string.h>

extern const unsigned char smb_embedded_rom[];
extern const unsigned int smb_embedded_rom_len;

/* The audio device asks for however many frames its period is (often more
   than one game frame). The game thread queues one configured frame of audio;
   this callback copies out exactly what the device asked for. */
#define AUDIO_RING 16384
#define AUDIO_PRIME 4096
static int16_t audio_ring[AUDIO_RING];
static atomic_uint audio_w;
static atomic_uint audio_r;

static void audio_callback(void *buffer, unsigned int frames)
{
    int16_t *out = buffer;
    unsigned int i;
    unsigned int r = atomic_load_explicit(&audio_r, memory_order_relaxed);
    unsigned int w = atomic_load_explicit(&audio_w, memory_order_acquire);
    for (i = 0; i < frames; i++) {
        if (r == w) {
            out[i] = 0;
            continue;
        }
        out[i] = audio_ring[r % AUDIO_RING];
        r++;
    }
    atomic_store_explicit(&audio_r, r, memory_order_release);
}

static void audio_push(const int16_t *src, size_t n)
{
    size_t i;
    unsigned int w = atomic_load_explicit(&audio_w, memory_order_relaxed);
    unsigned int r = atomic_load_explicit(&audio_r, memory_order_acquire);
    for (i = 0; i < n; i++) {
        if (w - r >= AUDIO_RING)
            break;
        audio_ring[w % AUDIO_RING] = src[i];
        w++;
    }
    atomic_store_explicit(&audio_w, w, memory_order_release);
}

static unsigned int audio_queued(void)
{
    unsigned int w = atomic_load_explicit(&audio_w, memory_order_relaxed);
    unsigned int r = atomic_load_explicit(&audio_r, memory_order_acquire);
    return w - r;
}

static void audio_clear(void)
{
    unsigned int w = atomic_load_explicit(&audio_w, memory_order_relaxed);
    atomic_store_explicit(&audio_r, w, memory_order_relaxed);
}

static void buttons(Smb *e)
{
    smb_set_button(e, 0, SMB_BTN_A, IsKeyDown(KEY_X));
    smb_set_button(e, 0, SMB_BTN_B, IsKeyDown(KEY_Z));
    smb_set_button(e, 0, SMB_BTN_SELECT, IsKeyDown(KEY_BACKSPACE));
    smb_set_button(e, 0, SMB_BTN_START, IsKeyDown(KEY_ENTER));
    smb_set_button(e, 0, SMB_BTN_UP, IsKeyDown(KEY_UP));
    smb_set_button(e, 0, SMB_BTN_DOWN, IsKeyDown(KEY_DOWN));
    smb_set_button(e, 0, SMB_BTN_LEFT, IsKeyDown(KEY_LEFT));
    smb_set_button(e, 0, SMB_BTN_RIGHT, IsKeyDown(KEY_RIGHT));
}

int main(void)
{
    static Smb game;
    static uint8_t rgba[SMB_W * SMB_H * 4];
    char err[256];
    Image img;
    Texture2D tex;
    AudioStream stream;
    int16_t samples[SMB_AUDIO_CAP];
    int audio_on = 0;

    if (!smb_load_bytes(&game, smb_embedded_rom, smb_embedded_rom_len, ".",
                        err, sizeof err)) {
        fprintf(stderr, "%s\n", err);
        return 1;
    }
    if (!smb_set_audio_timing(&game, SMB_AUDIO_HZ, 60, 1)) {
        fprintf(stderr, "smbr: invalid audio timing\n");
        return 1;
    }
    smb_reset(&game);

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(SMB_W * 3, SMB_H * 3, "Super Mario Bros.");
    SetTargetFPS(60);
    InitAudioDevice();
    stream = LoadAudioStream(SMB_AUDIO_HZ, 16, 1);
    SetAudioStreamCallback(stream, audio_callback);
    img = GenImageColor(SMB_W, SMB_H, (Color){0, 0, 0, 255});
    tex = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(tex, TEXTURE_FILTER_POINT);

    while (!WindowShouldClose() && !IsKeyPressed(KEY_ESCAPE)) {
        int sw, sh, scale, dw, dh, dx, dy;
        size_t n;
        if (IsKeyPressed(KEY_R)) {
            if (audio_on)
                StopAudioStream(stream);
            audio_on = 0;
            audio_clear();
            smb_reset(&game);
            game.audio_len = 0;
        }
        buttons(&game);
        smb_update(&game);
        smb_render(&game);
        smb_rgba(&game, rgba);
        UpdateTexture(tex, rgba);
        n = smb_audio(&game, samples, sizeof samples / sizeof samples[0]);
        if (n)
            audio_push(samples, n);
        if (!audio_on && audio_queued() >= AUDIO_PRIME) {
            PlayAudioStream(stream);
            audio_on = 1;
        }

        sw = GetScreenWidth();
        sh = GetScreenHeight();
        scale = sw / SMB_W;
        if (sh / SMB_H < scale)
            scale = sh / SMB_H;
        if (scale < 1)
            scale = 1;
        dw = SMB_W * scale;
        dh = SMB_H * scale;
        dx = (sw - dw) / 2;
        dy = (sh - dh) / 2;
        BeginDrawing();
        ClearBackground(BLACK);
        DrawTexturePro(tex, (Rectangle){0, 0, SMB_W, SMB_H},
                       (Rectangle){(float)dx, (float)dy, (float)dw, (float)dh},
                       (Vector2){0, 0}, 0, WHITE);
        EndDrawing();
    }

    UnloadTexture(tex);
    if (audio_on)
        StopAudioStream(stream);
    SetAudioStreamCallback(stream, NULL);
    UnloadAudioStream(stream);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
