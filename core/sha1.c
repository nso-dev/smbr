#include "smb.h"

#include <string.h>

typedef struct Sha1 {
    uint32_t h[5];
    uint64_t nbits;
    uint8_t buf[64];
    size_t n;
} Sha1;

static uint32_t rol32(uint32_t v, int n)
{
    return (v << n) | (v >> (32 - n));
}

static void sha1_block(Sha1 *s, const uint8_t b[64])
{
    uint32_t w[80];
    uint32_t a, b1, c, d, e;
    int i;

    for (i = 0; i < 16; i++) {
        w[i] = ((uint32_t)b[i * 4] << 24) | ((uint32_t)b[i * 4 + 1] << 16) |
               ((uint32_t)b[i * 4 + 2] << 8) | (uint32_t)b[i * 4 + 3];
    }
    for (i = 16; i < 80; i++)
        w[i] = rol32(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);

    a = s->h[0];
    b1 = s->h[1];
    c = s->h[2];
    d = s->h[3];
    e = s->h[4];
    for (i = 0; i < 80; i++) {
        uint32_t f, k, tmp;
        if (i < 20) {
            f = (b1 & c) | (~b1 & d);
            k = 0x5A827999u;
        } else if (i < 40) {
            f = b1 ^ c ^ d;
            k = 0x6ED9EBA1u;
        } else if (i < 60) {
            f = (b1 & c) | (b1 & d) | (c & d);
            k = 0x8F1BBCDCu;
        } else {
            f = b1 ^ c ^ d;
            k = 0xCA62C1D6u;
        }
        tmp = rol32(a, 5) + f + e + k + w[i];
        e = d;
        d = c;
        c = rol32(b1, 30);
        b1 = a;
        a = tmp;
    }
    s->h[0] += a;
    s->h[1] += b1;
    s->h[2] += c;
    s->h[3] += d;
    s->h[4] += e;
}

void sha1(const uint8_t *data, size_t n, uint8_t out[20])
{
    Sha1 s;
    uint8_t tail[128];
    size_t i;
    uint64_t bits;

    s.h[0] = 0x67452301u;
    s.h[1] = 0xEFCDAB89u;
    s.h[2] = 0x98BADCFEu;
    s.h[3] = 0x10325476u;
    s.h[4] = 0xC3D2E1F0u;
    s.nbits = 0;
    s.n = 0;

    while (n > 0) {
        size_t take = 64 - s.n;
        if (take > n)
            take = n;
        memcpy(s.buf + s.n, data, take);
        s.n += take;
        data += take;
        n -= take;
        if (s.n == 64) {
            sha1_block(&s, s.buf);
            s.nbits += 512;
            s.n = 0;
        }
    }

    bits = s.nbits + (uint64_t)s.n * 8;
    memcpy(tail, s.buf, s.n);
    tail[s.n] = 0x80;
    if (s.n + 1 <= 56) {
        memset(tail + s.n + 1, 0, 56 - (s.n + 1));
        for (i = 0; i < 8; i++)
            tail[63 - i] = (uint8_t)(bits >> (8 * i));
        sha1_block(&s, tail);
    } else {
        memset(tail + s.n + 1, 0, 64 - (s.n + 1));
        sha1_block(&s, tail);
        memset(tail, 0, 56);
        for (i = 0; i < 8; i++)
            tail[63 - i] = (uint8_t)(bits >> (8 * i));
        sha1_block(&s, tail);
    }

    for (i = 0; i < 5; i++) {
        out[i * 4] = (uint8_t)(s.h[i] >> 24);
        out[i * 4 + 1] = (uint8_t)(s.h[i] >> 16);
        out[i * 4 + 2] = (uint8_t)(s.h[i] >> 8);
        out[i * 4 + 3] = (uint8_t)s.h[i];
    }
}

void sha1_hex(const uint8_t dig[20], char hex[41])
{
    static const char *digits = "0123456789abcdef";
    int i;
    for (i = 0; i < 20; i++) {
        hex[i * 2] = digits[dig[i] >> 4];
        hex[i * 2 + 1] = digits[dig[i] & 0xf];
    }
    hex[40] = 0;
}
