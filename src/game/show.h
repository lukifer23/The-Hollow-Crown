#pragma once
#include <stdbool.h>

// The Muddy Show. A tent by the south gate, three tables, and a different judge every
// morning who only cares about one thing. Nobody comes last. There are ribbons
// for everybody, and the third one's yellow.
enum { GREW_IT, CAUGHT_IT, COOKED_IT, SHOW_TABLES };
enum { IS_LOUD = 1, IS_QUIET = 2, IS_SILLY = 4, IS_SHINY = 8, IS_WARM = 16, IS_BIG = 32 };
enum { SHOW_JUDGES = 6, RIVALS = 4, ENOUGH_RIBBONS = 6 };
enum { NO_RIBBON, RED_RIBBON, BLUE_RIBBON, YELLOW_RIBBON };
enum { // The first word
    BEEN_TO_SHOW = 1,
    TODAYS_RIBBONS = 1, // Two bits a table
    JUDGES_PLEASED = 7,
    RED_RIBBONS = 13, // Five bits, and then it stops counting
    SHOW_CUPS = 18,   // Three
    MELONS = 21,      // Five each. The wheelbarrow's word is full
    SPROUTS = 26,
    SHOW_BITS = 0x7fffffff
};
enum { // The second: what's on the tables, two secrets, and your best ribbon on each
    ON_TABLE = 0, // Five bits a table, counting from one
    SHOW_SECRETS = 15,
    BEST_RIBBON = 17,
    SHOWBOOK_BITS = (1 << 23) - 1
};
typedef struct {
    const char *name, *hint, *yes, *no; // What gets said about something they love, and about something they don't
    int likes;
} Judge;
typedef struct {
    int table, row, from; // From: ticks since the ribbon went on. Only for looking at
} ShowTent;
typedef struct {
    float x, z, wide, deep; // The tent
} ShowPlan;
extern const ShowPlan showPlan;
extern const Judge judges[SHOW_JUDGES];
