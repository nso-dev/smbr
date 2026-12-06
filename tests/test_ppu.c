#include "smb.h"
#include "test.h"

#include <string.h>

int main(void)
{
    static Smb e;
    uint8_t first, second;

    memset(&e, 0, sizeof e);
    ppu_render(&e);
    EXPECT(e.fb[0] == 0x007c7c7cu);
    EXPECT(e.fb[SMB_W * SMB_H - 1] == 0x007c7c7cu);

    first = ppu_read(&e, 0x2002);
    second = ppu_read(&e, 0x2002);
    EXPECT(first == 0xc0);
    EXPECT(second == 0x00);
    EXPECT(e.ppu.write_toggle == 0);

    ppu_write(&e, 0x2000, 0x90);
    EXPECT(e.ppu.ctrl == 0x90);
    ppu_write(&e, 0x2006, 0x3f);
    ppu_write(&e, 0x2006, 0x00);
    ppu_write(&e, 0x2007, 0x22);
    EXPECT(e.ppu.palette[0] == 0x22);

    if (g_fails)
        fprintf(stderr, "test_ppu: %d failure(s)\n", g_fails);
    return g_fails ? 1 : 0;
}
