#pragma once
#include "game.h"
#include <assert.h>

// Everybody's front door has been knocked at, and nothing has been bought.
static Save shopper(void) {
    Save p = {.hp = 100, .gold = 900, .z = -5};
    p.homes = 1u << SWEET_HOUSE;
    p.calls = (1u << SECOND_BOWL) | (1u << UPSIDE_BAKERY);
    p.visits = (1u << (TOAST_WORKS - FIRST_VISIT)) | (1u << (QUIET_KITCHEN - FIRST_VISIT)) | (1u << (COCOA_HOUSE - FIRST_VISIT));
    assert(valid(&p));
    return p;
}
