#pragma once

// The first two discoveries may happen either way round. The transient
// loop winds home when the traveler leaves the hollow or closes the game.
enum {
    HEARD_KID = 1,
    FOUND_REEL = 2,
    CUT_LOOSE = 4,
    WING_CALL = 8,
    SKY_BITS = 15,
    VEER_TICKS = 236,
    SWEEP_TICKS = 91,
    CROSS_TICKS = 660,
    RESCUE_TICKS = 426
};
enum { SKY_NONE, SKY_RESCUE, SKY_UP, SKY_DOWN };
typedef struct {
    float x, y, z, yaw, pitch, roll, fold, beat;
} SkyPose;
typedef struct {
    int voyage, tick, race, brace, missed, pulse;
    bool carry, first;
    Point origin;
    float glance, tilt;
} HighWind;

bool sailKnown(const Save *p);
bool validWind(const Save *p);
const Chapter *herdChapter(const Save *p);
