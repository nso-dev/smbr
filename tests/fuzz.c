/* Header and suspend-file fuzz. Default is a short run; SMBR_FUZZ sets the count. */
#include "smb.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static uint32_t xorshift(uint32_t *s)
{
    uint32_t x = *s;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    *s = x;
    return x;
}

int main(void)
{
    static Smb e;
    static uint8_t buf[SMB_ROM_SIZE];
    char dir[] = "/tmp/smbr-fuzz-XXXXXX";
    char path[512];
    const char *env = getenv("SMBR_FUZZ");
    unsigned long n = env && env[0] ? strtoul(env, NULL, 10) : 2000;
    unsigned long i;
    uint32_t rng = 0x534d4252u;
    char err[128];

    if (!mkdtemp(dir)) {
        perror("mkdtemp");
        return 1;
    }
    snprintf(e.data_path, sizeof e.data_path, "%s", dir);
    snprintf(path, sizeof path, "%s/fuzz.sav", dir);

    for (i = 0; i < n; i++) {
        size_t len = (size_t)(xorshift(&rng) % (SMB_ROM_SIZE + 1));
        size_t k;
        if (len > sizeof buf)
            len = sizeof buf;
        for (k = 0; k < len; k++)
            buf[k] = (uint8_t)xorshift(&rng);
        smb_load_bytes(&e, buf, len, dir, err, sizeof err);
        {
            FILE *f = fopen(path, "wb");
            size_t m = (size_t)(xorshift(&rng) % 8000);
            if (!f)
                return 1;
            for (k = 0; k < m; k++) {
                uint8_t b = (uint8_t)xorshift(&rng);
                fwrite(&b, 1, 1, f);
            }
            fclose(f);
        }
        snprintf(e.data_path, sizeof e.data_path, "%s", dir);
        smb_state_load(&e, path);
    }
    snprintf(path, sizeof path, "rm -rf '%s'", dir);
    if (system(path) != 0)
        fprintf(stderr, "cleanup failed\n");
    printf("fuzz: %lu inputs, no crash\n", n);
    return 0;
}
