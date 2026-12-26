#pragma once
#include <stdint.h>

// Constant initializers for the late traveler in camera and board tests.
// A full word never shifts by 32. Exercise this against the same one-bit
// reference as catalogueMask, including the first ID of every new word.
#define TEST_WORD(n, w) \
    ((n) <= 32*(w) ? 0u : (n) >= 32*((w)+1) ? UINT32_MAX : UINT32_MAX >> ((0u-(unsigned)(n)) & 31))
#define TEST_NEWS {TEST_WORD(NEWS_LAST, 0), TEST_WORD(NEWS_LAST, 1), TEST_WORD(NEWS_LAST, 2)}
#define TEST_TUNES {TEST_WORD(THEMES, 0), TEST_WORD(THEMES, 1), TEST_WORD(THEMES, 2), \
                    TEST_WORD(THEMES, 3), TEST_WORD(THEMES, 4), TEST_WORD(THEMES, 5), \
                    TEST_WORD(THEMES, 6), TEST_WORD(THEMES, 7)}
