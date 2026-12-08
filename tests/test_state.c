#include "smb.h"
#include "test.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

int main(void)
{
    static Smb e;
    char dir[] = "/tmp/smbr-state-XXXXXX";
    char path[512];
    char outside[] = "/tmp/smbr-not-a-save.sav";
    uint8_t saved_a;

    if (!mkdtemp(dir)) {
        perror("mkdtemp");
        return 1;
    }
    snprintf(e.data_path, sizeof e.data_path, "%s", dir);
    e.a = 0x42;
    e.ram[10] = 0x99;
    e.s = 0xfd;
    e.ret_top = 1;
    e.ret_stack[1] = 7;
    snprintf(path, sizeof path, "%s/Suspend point 1.sav", dir);
    EXPECT(smb_state_save(&e, path) == 1);
    EXPECT(access(path, R_OK) == 0);

    saved_a = e.a;
    e.a = 0;
    e.ram[10] = 0;
    e.ret_top = 0;
    EXPECT(smb_state_load(&e, path) == 1);
    EXPECT(e.a == saved_a && e.ram[10] == 0x99 && e.ret_top == 1 && e.ret_stack[1] == 7);

    EXPECT(smb_state_save(&e, outside) == 0);
    EXPECT(smb_state_load(&e, outside) == 0);

    {
        FILE *f = fopen(path, "wb");
        uint8_t junk[8] = {0};
        EXPECT(f != NULL);
        if (f) {
            fwrite(junk, 1, sizeof junk, f);
            fclose(f);
        }
        e.a = 0x11;
        EXPECT(smb_state_load(&e, path) == 0);
        EXPECT(e.a == 0x11);
    }

    {
        char tmp[sizeof path + 8];
        size_t len = strlen(path);
        EXPECT(len + 4 < sizeof tmp);
        if (len + 4 < sizeof tmp) {
            memcpy(tmp, path, len);
            memcpy(tmp + len, ".tmp", 5);
            EXPECT(access(tmp, F_OK) != 0);
        }
    }

    snprintf(path, sizeof path, "rm -rf %s", dir);
    if (system(path) != 0)
        fprintf(stderr, "cleanup failed\n");
    if (g_fails)
        fprintf(stderr, "test_state: %d failure(s)\n", g_fails);
    return g_fails ? 1 : 0;
}
