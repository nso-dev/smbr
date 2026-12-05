/* In-process module ABI, API v3. Layout matches nso-dev/nso systems/nsomod.h.
   When NSO_DIR is set, nobuild compiles against that tree's header instead. */
#ifndef NSOMOD_H
#define NSOMOD_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define NSOMOD_API_VERSION 3
#define NSOMOD_API_VERSION_MIN 2

typedef struct NsomodInput {
    bool up, down, left, right;
    bool a, b, x, y, l, r, select, start;
    float lx, ly, rx, ry;
    bool z;
} NsomodInput;

typedef struct NsomodConfig {
    const char *data_path;
    int sample_rate;
} NsomodConfig;

typedef struct NsomodFrame {
    const uint8_t *rgb24;
    int width, height;
    int aspect_x, aspect_y;
} NsomodFrame;

typedef struct NsomodApi {
    int version;
    int fb_w, fb_h;
    double fps;
    int channels;
    bool (*init)(const NsomodConfig *cfg);
    NsomodFrame (*frame)(const NsomodInput *p1);
    size_t (*audio_pull)(int16_t *out, size_t max);
    bool (*state_save)(const char *path);
    bool (*state_load)(const char *path);
    void (*shutdown)(void);
    bool keep_loaded;
} NsomodApi;

#define NSOMOD_ENTRY "nsomod_get_api"
const NsomodApi *nsomod_get_api(void);

typedef struct NsomodSnapshot {
    size_t size;
    bool (*save)(void *buf);
    bool (*load)(const void *buf);
} NsomodSnapshot;

#define NSOMOD_SNAPSHOT_ENTRY "nsomod_snapshot"
typedef const NsomodSnapshot *(*nsomod_snapshot_fn)(void);

#define NSOMOD_RAYLIB_VERSION_ENTRY "nsomod_raylib_version"
typedef const char *(*nsomod_raylib_version_fn)(void);

typedef struct NsomodTexture {
    unsigned int id;
    int width, height;
    bool flip_y;
} NsomodTexture;

#define NSOMOD_FRAME_TEXTURE_ENTRY "nsomod_frame_texture"
typedef bool (*nsomod_frame_texture_fn)(NsomodTexture *out);

#define NSOMOD_INPUT_PADS_ENTRY "nsomod_input_pads"
typedef void (*nsomod_input_pads_fn)(const NsomodInput *pads, int count);

#define NSOMOD_SET_ROM_ENTRY "nsomod_set_rom"
typedef void (*nsomod_set_rom_fn)(const char *path);

#endif
