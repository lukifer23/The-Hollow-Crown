#pragma once
#include "game.h"

// Levels count journeys. Only the first eight increases add damage.
// Keep the slot, pause screen, pack and the actual strike in agreement.
enum { XP_PER_LEVEL = 50, LAST_POWER_LEVEL = 9 };
static inline int levelFromXP(int xp) {
    return 1 + xp / XP_PER_LEVEL;
}
static inline int travelerLevel(const Save *p) {
    return levelFromXP(p->xp);
}
static inline int experienceBonus(const Save *p) {
    int level = travelerLevel(p);
    return 2 * ((level > LAST_POWER_LEVEL ? LAST_POWER_LEVEL : level) - 1);
}
