#pragma once
#include <math.h>

// Vico's frame faces west. The canvas runs beyond both edges of the
// counter and is nine stripes long. Feet still fit underneath.
#define FRUIT_X 6.71f
#define FRUIT_Z (-6.97f)
#define CLOTH_FRONT 1.27f
#define CLOTH_BACK 1.06f
#define STRIPE_WIDTH .407f

// Signed distance in the most separated axis, including room for
// the lens at the scalloped hem and the peak of the roof.
static inline float awningGap(float x, float z, float height) {
    float across = fmaxf(FRUIT_X - CLOTH_FRONT - x, x - FRUIT_X - CLOTH_BACK);
    float end = fabsf(z - FRUIT_Z) - 4.5f * STRIPE_WIDTH;
    return fmaxf(fmaxf(across, end) - .25f, fmaxf(1.72f - height, height - 3.51f));
}
