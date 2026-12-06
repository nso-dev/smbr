/* Suspend file: "SMBR", version, size, CRC32, then SmbState.
   Written as path.tmp and renamed. A load that fails leaves the live game. */
#include "smb.h"

#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define SMB_STATE_VERSION 1u

static uint32_t crc32(const void *data, size_t n)
{
    const uint8_t *p = data;
    uint32_t crc = 0xffffffffu;
    size_t i;
    int b;
    for (i = 0; i < n; i++) {
        crc ^= p[i];
        for (b = 0; b < 8; b++) {
            uint32_t mask = (crc & 1u) ? 0xedb88320u : 0u;
            crc = (crc >> 1) ^ mask;
        }
    }
    return ~crc;
}

void smb_state_export(const Smb *e, SmbState *s)
{
    memset(s, 0, sizeof *s);
    s->a = e->a;
    s->x = e->x;
    s->y = e->y;
    s->s = e->s;
    s->c = e->c;
    s->z = e->z;
    s->n = e->n;
    memcpy(s->ram, e->ram, sizeof s->ram);
    s->ret_top = e->ret_top;
    memcpy(s->ret_stack, e->ret_stack, sizeof s->ret_stack);
    s->ppu = e->ppu;
    s->apu = e->apu;
    s->pad[0] = e->pad[0];
    s->pad[1] = e->pad[1];
}

void smb_state_import(Smb *e, const SmbState *s)
{
    e->a = s->a;
    e->x = s->x;
    e->y = s->y;
    e->s = s->s;
    e->c = s->c;
    e->z = s->z;
    e->n = s->n;
    memcpy(e->ram, s->ram, sizeof e->ram);
    e->ret_top = s->ret_top;
    memcpy(e->ret_stack, s->ret_stack, sizeof e->ret_stack);
    e->ppu = s->ppu;
    e->apu = s->apu;
    e->pad[0] = s->pad[0];
    e->pad[1] = s->pad[1];
    e->audio_len = 0;
}

static int path_under(const char *dir, const char *file)
{
    char dreal[PATH_MAX];
    char parent[PATH_MAX];
    char preal[PATH_MAX];
    char *slash;
    size_t n;

    if (!dir || !dir[0] || !file || !file[0])
        return 0;
    if (!realpath(dir, dreal))
        return 0;
    if (strlen(file) >= sizeof parent)
        return 0;
    memcpy(parent, file, strlen(file) + 1);
    slash = strrchr(parent, '/');
    if (!slash || slash[1] == 0 || strcmp(slash + 1, ".") == 0 || strcmp(slash + 1, "..") == 0)
        return 0;
    if (slash == parent) {
        if (!realpath("/", preal))
            return 0;
    } else {
        *slash = 0;
        if (!realpath(parent, preal))
            return 0;
    }
    n = strlen(dreal);
    if (strncmp(preal, dreal, n) != 0)
        return 0;
    return preal[n] == 0 || preal[n] == '/';
}

static void put_u32(uint8_t *p, uint32_t v)
{
    p[0] = (uint8_t)v;
    p[1] = (uint8_t)(v >> 8);
    p[2] = (uint8_t)(v >> 16);
    p[3] = (uint8_t)(v >> 24);
}

static uint32_t get_u32(const uint8_t *p)
{
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

int smb_state_save(Smb *e, const char *path)
{
    SmbState state;
    uint8_t hdr[16];
    char tmp[PATH_MAX];
    FILE *f;
    uint32_t sum;
    size_t n;

    if (!path_under(e->data_path, path))
        return 0;
    {
        size_t len = strlen(path);
        if (len + 4 >= sizeof tmp)
            return 0;
        memcpy(tmp, path, len);
        memcpy(tmp + len, ".tmp", 5);
    }
    smb_state_export(e, &state);
    sum = crc32(&state, sizeof state);
    memcpy(hdr, "SMBR", 4);
    put_u32(hdr + 4, SMB_STATE_VERSION);
    put_u32(hdr + 8, (uint32_t)sizeof state);
    put_u32(hdr + 12, sum);
    f = fopen(tmp, "wb");
    if (!f)
        return 0;
    n = fwrite(hdr, 1, sizeof hdr, f);
    n += fwrite(&state, 1, sizeof state, f);
    if (fflush(f) != 0 || fsync(fileno(f)) != 0) {
        fclose(f);
        unlink(tmp);
        return 0;
    }
    if (fclose(f) != 0 || n != sizeof hdr + sizeof state) {
        unlink(tmp);
        return 0;
    }
    if (rename(tmp, path) != 0) {
        unlink(tmp);
        return 0;
    }
    return 1;
}

int smb_state_load(Smb *e, const char *path)
{
    uint8_t hdr[16];
    SmbState state;
    FILE *f;
    size_t n;

    if (!path_under(e->data_path, path))
        return 0;
    f = fopen(path, "rb");
    if (!f)
        return 0;
    n = fread(hdr, 1, sizeof hdr, f);
    if (n != sizeof hdr || memcmp(hdr, "SMBR", 4) != 0 ||
        get_u32(hdr + 4) != SMB_STATE_VERSION ||
        get_u32(hdr + 8) != (uint32_t)sizeof state) {
        fclose(f);
        return 0;
    }
    n = fread(&state, 1, sizeof state, f);
    if (n != sizeof state || fgetc(f) != EOF) {
        fclose(f);
        return 0;
    }
    fclose(f);
    if (get_u32(hdr + 12) != crc32(&state, sizeof state))
        return 0;
    smb_state_import(e, &state);
    return 1;
}
