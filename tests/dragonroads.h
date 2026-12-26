#pragma once
#include "pilot.h"

// The map survey needs every door open. The flight lessons go back to
// earlier mornings, before the traveler could have taken these side trips.
// Start those tests without rewards that require the later lessons.
static inline Save beforeCrosswinds(void) {
    Save p = beenEverywhere();
    p.loft = p.shuttleTime = p.gooseTime = 0;
    p.night = p.roost = p.roostRoom = 0;
    return p;
}
