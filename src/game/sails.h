#pragma once
#include "game.h"

// One spindle. The four sails raise and lower the sack twice
// per revolution. Use the same phase for the wooden pawl.
static inline float sailTurn(int pose) {
    return pose * DT * .342f;
}

static inline float sackLift(int pose) {
    return .5f - .5f * cosf(2 * sailTurn(pose));
}

static inline int windTooth(int pose) {
    return 1 + (int)(sailTurn(pose) * (4 / PI));
}
