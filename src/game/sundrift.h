#pragma once

// The Minute Garden. The people on the two shifts share one minute.
// The dials have physical stops. A solved clock, latch or stair stays open.
enum { DUNE_W = 30, DUNE_D = 36, WELL_W = 16, WELL_D = 20, SHADE_HOURS = 12 };
enum {
    FOUND_SANDS = 1,
    MET_TAVI = 2,
    WEST_SHADE = 4,
    EAST_SHADE = 8,
    TWIN_SHADE = WEST_SHADE | EAST_SHADE,
    UNDER_SAND = 16,
    LATCH_ONE = 32,   // The lamp keeper's stair
    LATCH_TWO = 64,   // The lost workshop
    LATCH_FOUR = 128, // The buried garden
    SPARE_TOOTH = 256,
    SUN_GARDEN = 512,
    LAMP_GARDEN = 1024,
    GARDEN_FLOW = SUN_GARDEN | LAMP_GARDEN,
    TAVI_SAT = 2048,
    LENS_FOUND = 4096,
    LENS_FITTED = 8192,
    GARDEN_SHOOT = 16384,
    GARDEN_STORY = 32768,
    SHORT_POUR = 65536,
    GARDEN_PLUM = 131072,
    // The two glasses are saved together on putting down the handles.
    // 0..5 cups in the tall glass and 0..3 in the short one.
    CUP_LEVEL = 1u << 18,
    WATER_LINES = 31u * CUP_LEVEL,
    LENS_SET = 1u << 23,
    SANDS_BITS = (1u << 24) - 1
};
enum SandPage {
    SAND_SAIL,
    SAND_DEPART,
    SAND_INTRO,
    SAND_TELL,
    SAND_READ,
    SAND_DIAL,
    SAND_BELOW,
    SAND_RISE,
    SAND_POUR,
    SAND_MINUTE,
    SAND_CHOOSE,
    SAND_CHECK,
    SAND_WOKEN,
    SAND_LENS,
    SAND_BED,
    SAND_FIT,
    SAND_STAIR,
    SAND_REST,
    SAND_CUPS
};
enum SandNote {
    SAND_CLEAR,
    MISALIGNED,
    CLOCK_READY,
    EMPTY_GLASS,
    WRONG_LEVEL,
    WATER_SET,
    SPROUTED,
    IN_POCKET
};
enum GlassMove { TAKE_WATER, TIP_WATER, POUR_ACROSS, GLASS_MOVES };
typedef struct {
    int mode, age, pick, station, hand[2], note, turns;
    int glass[2], from[2], flow, step, cooled;
    bool book, clue;
} Sandbook;
