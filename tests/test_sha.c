#include "smb.h"
#include "test.h"

#include <string.h>

static void expect_hex(const char *text, const char *want)
{
    uint8_t dig[20];
    char hex[41];
    sha1((const uint8_t *)text, strlen(text), dig);
    sha1_hex(dig, hex);
    EXPECT(strcmp(hex, want) == 0);
}

int main(void)
{
    expect_hex("", "da39a3ee5e6b4b0d3255bfef95601890afd80709");
    expect_hex("abc", "a9993e364706816aba3e25717850c26c9cd0d89d");
    if (g_fails)
        fprintf(stderr, "test_sha: %d failure(s)\n", g_fails);
    return g_fails ? 1 : 0;
}
