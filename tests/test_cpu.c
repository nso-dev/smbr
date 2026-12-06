#include "smb.h"
#include "test.h"

#include <string.h>

int main(void)
{
    static Smb e;
    uint8_t tmp;

    memset(&e, 0, sizeof e);
    smb_set(&e, &e.a, 0);
    smb_add(&e, &e.a, 1);
    EXPECT(e.a == 1 && e.c == 0 && e.z == 0 && e.n == 0);

    e.c = 1;
    smb_set(&e, &e.a, 0);
    e.c = 1;
    smb_add(&e, &e.a, 0xff);
    EXPECT(e.a == 0 && e.c == 1 && e.z == 1);

    e.c = 1;
    smb_set(&e, &e.a, 0);
    e.c = 0;
    smb_sub(&e, &e.a, 1);
    EXPECT(e.a == 0xfe && e.c == 0 && e.n == 1);

    smb_compare(&e, 5, 5);
    EXPECT(e.z == 1 && e.c == 1);
    smb_compare(&e, 1, 2);
    EXPECT(e.c == 0 && e.n == 1);

    e.a = 0x40;
    smb_bit(&e, 0xc0);
    EXPECT(e.n == 1 && e.z == 0 && e.a == 0x40);
    smb_bit(&e, 0x80);
    EXPECT(e.n == 1 && e.z == 1 && e.a == 0x40);

    e.c = 1;
    smb_set(&e, &e.a, 0x80);
    e.c = 1;
    smb_rol(&e, &e.a);
    EXPECT(e.a == 0x01 && e.c == 1 && e.z == 0);

    e.ram[0x10] = 0xff;
    tmp = 0;
    smb_inc(&e, smb_mut(&e, 0x10, &tmp));
    EXPECT(e.ram[0x10] == 0 && e.z == 1);

    e.a = 0x3c;
    e.s = 0xff;
    smb_pha(&e);
    EXPECT(e.ram[0x1ff] == 0x3c && e.s == 0xfe);
    e.a = 0;
    smb_pla(&e);
    EXPECT(e.a == 0x3c && e.z == 0 && e.s == 0xff);

    e.ram[0] = 0x34;
    e.ram[1] = 0x12;
    EXPECT(smb_w(&e, 0) == 0x1234);
    e.ram[0xff] = 0xaa;
    e.ram[0x00] = 0xbb;
    EXPECT(smb_w(&e, 0xff) == (uint16_t)(0xaa | (0xbb << 8)));

    if (g_fails)
        fprintf(stderr, "test_cpu: %d failure(s)\n", g_fails);
    return g_fails ? 1 : 0;
}
