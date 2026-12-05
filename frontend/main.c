/* Standalone player. This is the only program that opens a window.
   The NSO module does not. Keys match SuperMarioBros-C: X A, Z B,
   Backspace Select, Enter Start, arrows, R reset, Esc quit. */
#include "smb.h"

#include <raylib.h>

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *rom_arg(int argc, char **argv)
{
    int i;
    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--rom") == 0 && i + 1 < argc)
            return argv[i + 1];
    }
    return getenv("SMBR_ROM");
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

int main(int argc, char **argv)
{
    static Smb game;
    static uint8_t rgba[SMB_W * SMB_H * 4];
    char err[256];
    const char *rom = rom_arg(argc, argv);
    Image img;
    Texture2D tex;
    AudioStream stream;
    int16_t samples[4096];

    if (!rom || !rom[0]) {
        fprintf(stderr, "usage: smbr --rom path.nes\nSMBR_ROM is also read.\n");
        return 1;
    }
    if (!smb_init(&game, rom, ".", err, sizeof err)) {
        fprintf(stderr, "%s\n", err);
        return 1;
    }
    smb_reset(&game);

    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(SMB_W * 3, SMB_H * 3, "Super Mario Bros.");
    SetTargetFPS(60);
    InitAudioDevice();
    stream = LoadAudioStream(48000, 16, 1);
    PlayAudioStream(stream);
    img = GenImageColor(SMB_W, SMB_H, (Color){0, 0, 0, 255});
    tex = LoadTextureFromImage(img);
    UnloadImage(img);
    SetTextureFilter(tex, TEXTURE_FILTER_POINT);

    while (!WindowShouldClose() && !IsKeyPressed(KEY_ESCAPE)) {
        int sw, sh, scale, dw, dh, dx, dy;
        size_t n;
        if (IsKeyPressed(KEY_R))
            smb_reset(&game);
        buttons(&game);
        smb_update(&game);
        smb_render(&game);
        smb_rgba(&game, rgba);
        UpdateTexture(tex, rgba);
        n = smb_audio(&game, samples, sizeof samples / sizeof samples[0]);
        if (n)
            UpdateAudioStream(stream, samples, (unsigned int)n);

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
    StopAudioStream(stream);
    UnloadAudioStream(stream);
    CloseAudioDevice();
    CloseWindow();
    return 0;
}
