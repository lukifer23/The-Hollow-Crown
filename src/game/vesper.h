#pragma once

// A seal holds one wing, one eye or the crown. Only the number released
// matters after crossing the still line. A live attack is never serialized.
enum {
    FREE_WINGS = 3,
    SAW_HERON = 4,
    READ_TRACT = 8,
    HEARD_BARLEY = 16,
    HEARD_THRONE = 32,
    HEARD_BOTH = 64,
    LIFT_OPEN = 128,
    RAISED_WING = 256,
    SOUND_HORN = 512,
    COURT_SIGNAL = RAISED_WING | SOUND_HORN,
    KEEPER_BITS = 1023
};
enum { RAY_ATTACK, FAN_ATTACK, TIDE_ATTACK };
enum { LOCK_HP = 62, DRAW_RAY = 43, FLOOD_TICKS = 84, IDLE_WINGS = 64 };
#define STILL_LINE (-10.5f)
#define WAVE_RATE .248f
#define SUN_FAN .408f
typedef struct {
    int dazzle, loose, ray, listen, pulse;
    bool awake, aimed, answered;
    float bearing;
} Sunbird;
static inline int unbound(const Save *p) {
    return p->keeper & FREE_WINGS;
}
static inline bool inMeridian(int area) {
    return area == MERIDIAN || area == HOURWELL;
}
static inline bool atMirror(int id, float x, float z) {
    return dist(x - sites[id].x, z - sites[id].z) <= 1.73f;
}
static inline bool seekingDawn(const Save *p) {
    return p->area == MERIDIAN && p->z > STILL_LINE && unbound(p) < FREE_WINGS;
}
static inline bool vesperCast(const Save *p) {
    return seekingDawn(p) && atMirror(MOON_SOCKET + unbound(p), p->x, p->z);
}
static inline float meridianRadius(const Enemy *e) {
    return (FLOOD_TICKS - e->wave) * WAVE_RATE;
}
bool validKeeper(const Save *p);
const Chapter *heronChapter(const Save *p);
