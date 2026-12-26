#pragma once

enum { TUCK_IN_TICKS = 66 };

// A Roost at Home. Room furnishings stay put while the post dragons change
// shifts. The little dragon's bed in the cottage remains a separate gift.
enum {
    ROOST_POSTS = 1, ROOST_SLATES = 2, ROOST_FIRE = 4, ROOST_BUILT = 7,
    ROOST_FED = 8, ROOST_WASHED = 16, ROOST_READ = 32,
    ROOST_TRAY = 64, ROOST_VISITOR = 256, ROOST_STAY = 2048,
    ROOST_GUESTS = 6, ROOST_STAYS = (1 << ROOST_GUESTS) - 1,
    ROOST_MASK = ROOST_STAY * (ROOST_STAYS + 1) - 1,
    ROOST_DAILY = ROOST_FED | ROOST_WASHED | ROOST_READ | 3 * ROOST_TRAY,
    ROOST_LIGHT = 1 << 12, ROOST_CHAIR = 1 << 14, ROOST_STYLE = 1 << 16,
    ROOST_ROOM_MASK = 4 * ROOST_STYLE - 1
};
enum { EMPTY_PAWS, ROOST_BREAKFAST, SOFT_BRUSH, GOOD_BOOK };
enum { PLAIN_BED, STRAW_BED, WOOL_BED, STONE_BED };
#define ROOST_X 17.9f
#define ROOST_Z -17.4f
#define ROOST_W 2.22f
#define ROOST_D 1.62f
#define ROOST_WIDTH 10.5f
#define ROOST_DEPTH 9.5f
#define ROOST_SIDE(i) ((i) % 2 ? 1 : -1)
#define ROOST_ROW(i) (-5.f + 5.f * ((i) / 2))
