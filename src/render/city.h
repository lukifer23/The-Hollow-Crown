#pragma once
#include "render.h"

// Everything in the city is one of these.
enum {
    COBBLE_BLUE = 0x5a5f80,
    WALLPLUM = 0x6a5a82,
    WALLSLATE = 0x56648c,
    WALLROSE = 0x86627c,
    ROOFINK = 0x343258,
    ROOFTEAL = 0x2f4f66,
    SHUTTER = 0x3d3a5e,
    CRACKLIGHT = 0xffc873,
    PIPEGOLD = 0xd9a648,
    PIPELIT = 0xffdc8a,
    PALACE = 0x7d7ca4,
    PALACEDARK = 0x4a4a74,
    CURTAIN = 0x8c3350,
    CURTAINDARK = 0x5f2340,
    THRONEGOLD = 0xe2ad4a,
    HONEYWOOD = 0xb98452,
    LIDPLUM = 0x3a3358,
    LIDDARK = 0x241f40,
    TIN = 0xa9b6c8,
    TINDARK = 0x62708c,
    TINLIT = 0xe4eef6,
    SUNSTRIPE = 0xffe9a8
};
static const Color cityFires[] = {0x5fa8ff, 0xf4fbff, 0x6fd39a, 0xffd25a, 0xff6f5e}; // River, wing, glass, lamp, hammer
static inline float speck(int i) {
    float v = sinf(i * 53.7f + 4.1f) * 27183.3f;
    return v - floorf(v);
}
