#pragma once
#include "game.h"

// Minutes on a village clock. A handover belongs to the incoming shift.
// The empty record is closed. All day is [0,1440), and sunset to sunrise
// crosses midnight. Sleeping, waiting and reload query the same hours.
typedef struct {
    uint16_t start, end;
} ShiftHours;
_Static_assert(DAY_TICKS == 24 * 60 * MINUTE_TICKS, "one world day");

static inline bool onShift(int minute, ShiftHours hours) {
    return hours.start <= hours.end ? minute >= hours.start && minute < hours.end
                                    : minute >= hours.start || minute < hours.end;
}
static inline bool roadNight(int minute) {
    return onShift(minute, (ShiftHours){18 * 60, 6 * 60});
}

// Six o'clock is tick zero. Preserve the fraction of a minute remaining
// until the change. Equal clock readings need no wait.
static inline int ticksToMinute(const Save *p, int minute) {
    int then = ((minute + 18 * 60) % (24 * 60)) * MINUTE_TICKS;
    return (then + DAY_TICKS - p->clock) % DAY_TICKS;
}
ShiftHours dryingShift(const Save *p);
