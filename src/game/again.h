#pragma once
#include <stdbool.h>

// Another dawn. The same story from the first morning, for somebody who has
// already heard the end. It lives in a slot of its own, and nobody in it has
// met you yet.
enum {
    SECOND_DAWN = 1,
    LAST_SHARED = 2, // What was chosen last time. Exactly one of these.
    LAST_RETURNED = 4,
    KEEPSAKE_SHIFT = 3, // Two bits. One thing you chose to bring.
    JOURNEY_SHIFT = 5,  // Three bits. How many times you've been round before.
    MOST_JOURNEYS = 7,
    FOUND_LIGHT = 1 << 8, // Eight of them, in places you've stood before
    ALL_LIGHTS = 255 << 8,
    SAT_DOWN = 1 << 16, // On the hill, when all eight had come
    AGAIN_BITS = (1 << 17) - 1,
    LIGHTS = 8
};
enum { WOODEN_SPOON, PAPER_BOAT, GLASS_BUTTON, LITTLE_CHAIR, SOUVENIRS };
// What came along in the trunk. Bits 1 to 16 are coats, 24 and up are cloak signs.
enum { TRUNK_COATS = 16, TRUNK_SIGNS = 24 };
#define TRUNK_BITS (0x1fffeu | 0x38u << TRUNK_SIGNS) // Hare, wing and kettle
