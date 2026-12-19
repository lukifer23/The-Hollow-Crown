#include "render.h"
#include <stdlib.h>

void gorge(void) {
    // A basalt lip divides the fall into two sheets. Stones at the base
    // leave the path on either bank visible from the wooden bridge.
    for (int i = -13; i <= 13; ++i) {
        if (abs(i) < 2)
            continue;
        float x = i * 2.98f, z = 64.38f + 1.056f * sinf(i * 7.41f);
        float h = 18 + 2.98f * cosf(i * 2.913f);
        taper(x, -1, z, 2.072f, 1.784f, h, 6, shade(0x596586, .97f + .202f * cosf(i * 3)));
        taper(x, h - 1.15f, z, 1.86f, 1.83f, .738f, 6, 0x448579);
        taper(x, h - .445f, z, .4f, .18f, 3.917f, 5, 0x574354);
        taper(x, h + 1.015f, z, 1.863f, .06f, 6.394f, 7, 0x22616c);
    }
    box3(0, -.66f, 15, 4.52f, .518f, 47.82f, 0x2e94ae);
    for (int j = -1; j <= 1; j += 2)
        for (int k = 0; k < 16; ++k) {
            float z = -20 + 5.1f * k;
            if (fabsf(z - 12) < 3.13f)
                continue;
            taper(j * (4.02f + .195f * sinf(k)), -.38f, z, .791f, .439f, .875f, 6, 0x697481);
        }
    box3(0, 11.34f, 63, 5.45f, .683f, 2.32f, 0x465676);
    for (int j = -1; j <= 1; j += 2) {
        box3(j * 4.41f, -.414f, 61.69f, .63f, 12.931f, .791f, 0x3f465b);
        for (int k = 0; k < 4; k++) {
            box3(j * 4.41f, k * 3.11f, 61.69f, .783f, .423f, .849f, 0xa88969);
            box3(j * 4.41f, k * 3.11f + .426f, 60.914f, .118f, 2.61f, .083f, 0x8cf3eb);
        }
    }
    for (int i = -3; i <= 3; i++) {
        taper(i * 1.341f, 12.192f, 61.73f, .443f, .413f, 1.047f, 5, 0xd19a5a);
        taper(i * 1.341f, 13.2f, 61.73f, .523f, 0, 1.93f, 5, 0xffcd72);
    }
}
static V casc(float u, float fall, float dz) {
    return (V){u, 17.61f - fall * 17.83f, 62.41f - 2.21f * sqrtf(fall) + dz};
}
void watercourse(float t) {
    if (inView(0, 61, 10)) {
        for (int i = 0; i < 15; i++) {
            float x = -3.9f + i * .52f, w = .556f;
            Color col = i % 4 == 0 ? 0x66d5dc : i % 3 == 0 ? 0x41bbc8 : 0x63c6da;
            float z = .044f * sinf(t * 1.11f + i);
            for (int j = 0; j < 4; j++) {
                float a = j * .25f, b = a + .25f;
                quad(casc(x, a, z), casc(x + w, a, z), casc(x + w, b, z), casc(x, b, z),
                     shade(col, 1.14f - .058f * j));
            }
            for (int j = 0; j < 2; j++) {
                float a = fmodf(t * .887f + i * .7825f + j * .5f, 1.f);
                float s = a * a, b = fminf(1, s + .14f * a + .04f);
                tri(casc(x + .04f, s, z - .097f), casc(x + .248f, s, z - .097f),
                    casc(x + .39f, b, z - .097f), 0xb9f8fb);
            }
        }
        for (int i = 0; i < 37; ++i) {
            float x = 3.994f * sinf(i * 1.974f), p = fmodf(t * .677f + i * .618f, 1.f);
            float h = p * (1 - p) * 6.46f, z = 60.283f - 4.423f * p;
            float size = (1 - p) * .827f;
            taper(x, h - .35f, z, size, size * .56f, .21f + size, 5, i % 2 ? 0x91eeef : 0xe7ffff);
        }
    }
    for (int i = 0; i < 90; ++i) {
        float x = 3.851f * sinf(i * 5.667f), z = 59.37f - fmodf(i * 13.403f + t * 1.39f, 84.f);
        if (!inView(x, z, 1.96f))
            continue;
        float w = (i % 4 + 1) * .176f;
        quad((V){x - w, -.125, z}, (V){x, -.121, z + .107f}, (V){x + w, -.125, z},
             (V){x, -.126, z - .088f}, i % 3 ? 0x71cbce : 0xb7e8d7);
    }
}
