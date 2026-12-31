#pragma once
#include <stdbool.h>

// One warden lit one lamp. This is what became of them, and of their sword.
// Kept in the treasure record, above the four trails.
enum {
    LAMP_STEP = 1 << 14, // Three bits, counted up in the order below
    LONG_READY = 1 << 17, // It's the sword in your hand
    LAMP_RECORD = 15 * LAMP_STEP
};
enum { LAMP_UNREAD, TORN_PAGE, EAST_FACING, BLADE_LIFTED, VEIL_ANSWERED, OWL_CARVED };
enum { KEPT_MOST = 3, KEPT_BLOW = 8, KEPT_TICKS = 600 };
