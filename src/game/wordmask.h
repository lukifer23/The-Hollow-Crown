#pragma once
#include <stdint.h>

// Saved catalogues use zero-based IDs. A word which ends exactly at the
// current count is full, even when the remainder on division by 32 is zero.
static inline uint32_t catalogueMask(int count, int word) {
    if (count <= 0 || (unsigned)word > (unsigned)(count - 1) / 32)
        return 0;
    int left = count - 32 * word;
    return left >= 32 ? UINT32_MAX : (UINT32_C(1) << left) - 1;
}
