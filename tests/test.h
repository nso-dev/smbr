#ifndef SMB_TEST_H
#define SMB_TEST_H

#include <stdio.h>

static int g_fails;

#define EXPECT(cond)                                                       \
    do {                                                                   \
        if (!(cond)) {                                                     \
            fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            g_fails++;                                                     \
        }                                                                  \
    } while (0)

#endif
