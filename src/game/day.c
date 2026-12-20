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
    }
    if (p->crop && p->crop < 3601) {
        p->crop += ticks;
        if (p->crop > 3601)
            p->crop = 3601;
    }
    p->catchWait = ticks >= p->catchWait ? 0 : p->catchWait - ticks;
}
