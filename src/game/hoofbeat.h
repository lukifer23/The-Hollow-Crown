#pragma once
#include "game.h"

// Scale the author's stride, independently of the actor's size.
typedef enum { HART_STEP, EWE_STEP, IBEX_STEP, HOUND_STEP, QUADRUPEDS } StepKind;
static inline float legScale(StepKind kind) {
    static const float scale[] = {1, .284f, .612f, .574f};
    return scale[kind];
}

// A fawn's flight and Bran's rush for the barn are short bounds.
// The hound changes gait early to spring into a charge.
static inline float animalEffort(StepKind kind, float pace) {
    static const float reach[] = {1, .97f, .859f, .921f};
    return clamp(pace * reach[kind], 0, 1);
}

static inline float beastSpeed(int kind, float effort, float scale) {
    return kind == WIND_FAWN ? fminf(1, effort * kinds[kind].speed / (GALLOP_SPEED * scale))
                             : animalEffort(kind == FOLD_LAMB ? EWE_STEP : IBEX_STEP, effort);
}

// One cycle per four hoof strikes. Distance is in bind-space metres.
// The renderer uses the same support interval as the simulation clock.
typedef struct {
    float length, support, drive, trot, gallop;
} Hoofbeat;
typedef struct {
    float reach, height, tip;
    bool grounded;
} HoofStep;

static inline float gaitMix(float t) {
    t = clamp(t, 0, 1);
    return t * t * (3 - 2 * t);
}

static inline Hoofbeat hoofbeat(float effort) {
    float drive = sqrtf(clamp(9 * effort, 0, 1));
    float trot = gaitMix((effort - .17f) / .192f);
    float gallop = gaitMix((effort - .647f) / .268f);
    float length = (.91f + 4.38f * effort) * drive;
    float support = fminf(.644f - .244f * trot, .833f / fmaxf(.1f, length));
    return (Hoofbeat){length, support, drive, trot, gallop};
}

static inline float nextStride(float angle, float metres, float scale, float effort) {
    float distance = fmaxf(.35f, hoofbeat(effort).length) * scale;
    return fmodf(angle + metres * (2 * PI) / distance, 2 * PI);
}

static inline Point hartFoot(int i) {
    return (Point){(i & 1 ? 1 : -1) * (i < 2 ? .227f : .248f), i < 2 ? .491f : -.559f};
}
// One hare cycle is a bound. A longer leap carries a running hare
// instead of speeding up the same little hop indefinitely.
#define REED_SIZE .864f
static inline float boundLength(float speed) {
    return (.66f + .249f * fminf(speed, 12.f)) * sqrtf(clamp(speed / .82f, 0, 1));
}
static inline float nextBound(float phase, float meters, float size, float speed) {
    float length = fmaxf(.16f, size * boundLength(speed));
    return fmodf(phase + meters * 2 * PI / length, 2 * PI);
}
void settleMount(Game *g);
HoofStep hoofprint(Hoofbeat gait, float angle, int leg);
