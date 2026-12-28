#pragma once

// Practice. A stamp is both the outcome and the receipt for that lesson.
// The bits four places higher are earned by a clean run or bringing the
// little bird home. A course remains open after either kind of success.
enum {
    FORGE_CLEAR = 1u,
    ROAD_CLEAR = 2u,
    LOWER_STAMP = FORGE_CLEAR | ROAD_CLEAR,
    GUARD_CLEAR = 4u,
    SLED_CLEAR = 8u,
    UPPER_STAMP = GUARD_CLEAR | SLED_CLEAR,
    FOUR_TRIALS = LOWER_STAMP | UPPER_STAMP,
    WATCH_HONORS = FOUR_TRIALS << 4,
    BELL_KEPT = 1u << 8,
    WINTER_FRAME = 1u << 9,
    RESCUE_FIRST = 1u << 10,
    APPLE_SHELTER = 1u << 11,
    LETTER_LANDED = 1u << 12,
    SOCKS_SENT = 1u << 13,
    NEEDLE_KEPT = ROAD_CLEAR | SLED_CLEAR,
    WATCH_RECORD = FOUR_TRIALS | WATCH_HONORS | BELL_KEPT | WINTER_FRAME | RESCUE_FIRST |
        APPLE_SHELTER | LETTER_LANDED | SOCKS_SENT
};

// Each rescue has its own tiny route. A leading one followed by two bits
// per move makes undo exact. Zero means no moves. Never serialize a pose,
// hint, selection, fuel estimate or the contents of the practice sled.
enum {
    SLED_COLS = 5,
    SLED_ROWS = 4,
    ROAD_POSTS = SLED_COLS * SLED_ROWS,
    ROAD_MOVES = 14,
    THREAD_MODE = 1u << (2 * ROAD_MOVES + 1),
    ROUTE_MASK = (THREAD_MODE << 1) - 1,
    BRAZIER_COAL = 7
};
enum { SLED_UP, SLED_LEFT, SLED_RIGHT, SLED_DOWN };
enum { SLED_GO, SLED_WALL, SLED_COLD, SLED_ROPE, SLED_HOME };
enum { ROAD_PAIR = 3, SLED_WREN = 4 };
typedef struct {
    int spot, coal, moves;
    unsigned aboard, taken;
    bool threaded, used;
} Sleigh;

typedef struct {
    // The grid alternates stations and edges. Blank edges are shut.
    char grid[2 * SLED_ROWS - 1][2 * SLED_COLS];
    int coal;
} WhiteMap;

typedef struct {
    Sleigh sled;
    int face, message, from, slide, turn, next;
    bool award, star, bell;
} RailLesson;
