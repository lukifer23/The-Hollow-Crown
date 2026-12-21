#pragma once

// Low two bits remember a prefix of low / high / high. The four bits
// above the flags name the last reached bend, never the active actor.
enum {
    CALL_PREFIX = 3,
    DRUM_TAPPED = 4,
    WHITE_SKETCH = 8,
    BAND_READ = 16,
    ROOT_FOUND = 32,
    WINTER_WORD = 64,
    MOSS_GIFT = 128,
    WALK_SHIFT = 8,
    LISTENER_BITS = 4095,
    BAND_STOP = 4,
    LAST_STOP = 14,
    STAG_TARGET = -25,
    STAG_WATCH = 75
};
static inline int stagBend(const Save *p) {
    return p->listener >> WALK_SHIFT;
}
static inline bool stagCalled(const Save *p) {
    return (p->listener & CALL_PREFIX) == CALL_PREFIX;
}
typedef struct {
    Point at;
    float yaw, phase, speed, look, bow;
    int still, alert, knock, echo;
    bool active, glass;
} Listener;
#define WHITE_SCALE 1.125f
extern const Point whiteTrail[LAST_STOP + 1];
bool validListener(const Save *p);
const Chapter *listenerChapter(const Save *p);
