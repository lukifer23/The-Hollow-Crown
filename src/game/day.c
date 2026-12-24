#include "game.h"

// Day zero starts at six in the morning. Dialogue, menus and activities
// that have their own clock freeze travel time. Never consult wall time.
int localMinute(const Save *p) {
    return (p->clock / MINUTE_TICKS + 6 * 60) % (24 * 60);
}

void passTime(Save *p, int ticks) {
    // One tick for ordinary play or at most a day when resting.
    if (ticks <= 0 || ticks > DAY_TICKS)
        return;
    p->clock += ticks;
    if (p->clock >= DAY_TICKS) {
        p->clock -= DAY_TICKS;
        p->sunrises = (p->sunrises + 1) % 100000;
        p->picked = p->harvest = 0;
        innMorning(p);
        emberMorning(p);
        homesMorning(p);
        cottageMorning(p);
        troveMorning(p);
        companyMorning(p);
        clubMorning(p);
        p->works &= ~BED_PICKED;
        if (p->fold & WOOL_GIFT)
            p->fold |= TURNOUT;
    }
    if (p->crop && p->crop < 3601) {
        p->crop += ticks;
        if (p->crop > 3601)
            p->crop = 3601;
    }
    p->catchWait = ticks >= p->catchWait ? 0 : p->catchWait - ticks;
}

static float ease(float x) {
    x = clamp(x, 0, 1);
    return x * x * (3 - 2 * x);
}

// A slow band of cloud crosses the valley from the sea, arriving at
// Bellwater before town. At the same time snow reaches the high pass.
// No RNG state or real-world timestamps enter the forecast.
Weather weatherAt(const Save *p) {
    float hour = p->clock / (float)(MINUTE_TICKS * 60) + 6;
    if (hour >= 24)
        hour -= 24;
    Weather w = {.sun = ease((hour - 4.64f) / 1.57f) * ease((20.31f - hour) / 3.26f)};
    if (p->area != FIELD && p->area != WINDMERE && p->area != BELLWATER && p->area != SPINE)
        return w;
    w.mist = ease((hour - 4.3f) / .82f) * ease((7.02f - hour) / 1.84f);
    static const float peak[5] = {13.25f, 16.8f, 9.68f, 0, 19.05f};
    float front = peak[p->sunrises % COUNT(peak)];
    float zone = p->area == WINDMERE ? -1.15f : p->area == BELLWATER ? 1.15f : 0;
    float t = hour + p->x * .0037f + zone - front;
    float wet = front ? ease((1.02f - fabsf(t)) / .635f) : 0;
    w.cloud = front ? ease((1.87f - fabsf(t)) / .967f) : 0;
    w.wind = .17f + .25f * ease((hour - 6) / 5) * ease((21 - hour) / 6) + .58f * w.cloud;
    if (p->area == SPINE)
        w.snow = wet;
    else {
        w.rain = wet;
        w.bow = front ? ease((t - .55f) / .4f) * ease((2.3f - t) / .6f) * ease((w.sun - .45f) / .3f) : 0;
    }
    return w;
}
