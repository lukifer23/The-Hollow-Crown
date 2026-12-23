#include "lake.h"
#include <stddef.h>

// Places are in tens of pixels from the middle of the picture.
const LakeBoard lakeBoards[LAKE_BOARDS] = {
    {4, 0x4, {0x3, 0x7, 0xe, 0xc}, {-15, -5, 5, 15}, {0, 0, 0, 0}},
    {5, 0x0a, {0x13, 0x7, 0xe, 0x1c, 0x19}, {0, 13, 8, -8, -13}, {-8, -2, 7, 7, -2}},
    {7, 0x55, {0x7f, 0x47, 0x0f, 0x1d, 0x39, 0x71, 0x63}, {0, 0, 14, 14, 0, -14, -14}, {0, -8, -4, 4, 8, 4, -4}}};

bool lakeValid(const LakeBoard *b, int state) {
    return b && state >= 0 && !(state >> b->crystals);
}
int lakeTouch(const LakeBoard *b, int state, int crystal) {
    return !lakeValid(b, state) || crystal < 0 || crystal >= b->crystals ? -1 : state ^ b->joined[crystal];
}
bool lakeAwake(const LakeBoard *b, int state) {
    return lakeValid(b, state) && state == (1 << b->crystals) - 1;
}
int lakeHint(const LakeBoard *b, int state, int *crystal) {
    if (!lakeValid(b, state) || !crystal)
        return -1;
    int best = MOST_CRYSTALS + 1;
    // Order never matters and nothing is worth touching twice.
    for (int m = 0; m < 1 << b->crystals; m++) {
        int s = state, n = 0, first = 0;
        for (int i = b->crystals - 1; i >= 0; i--)
            if (m >> i & 1) {
                s ^= b->joined[i];
                first = i;
                n++;
            }
        if (n < best && lakeAwake(b, s)) {
            best = n;
            *crystal = first;
        }
    }
    return best > MOST_CRYSTALS ? -1 : best;
}
