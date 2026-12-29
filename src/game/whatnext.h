#pragma once
#include <stdbool.h>

// "What shall I do next?" Click a stick, and here are a few ideas. The other
// two pages are "Where can I...?" and "Where's...?". Nothing in here is saved.
enum { NEXT_IDEAS, NEXT_WHERE, NEXT_WHO, NEXT_TABS };
enum { IDEA_STORY, IDEA_CHAPTER, IDEA_HELLO, IDEA_SIDE, IDEA_PLACE, IDEA_ERRAND, IDEA_PERSON };
enum {
    ERRAND_HOME, ERRAND_SLEEP, ERRAND_COOK, ERRAND_FISH, ERRAND_TRADE, ERRAND_FORGE, ERRAND_SWEETS, ERRAND_CLOTHES,
    ERRAND_BELL, ERRAND_PETS, ERRAND_SWING, ERRAND_GROW, ERRAND_SHOW, ERRAND_TREASURE, ERRAND_FIRE, ERRAND_GAME, ERRANDS
};
enum { IDEAS_SHOWN = 5, NEXT_MOST = 256, LIGHTS_FOR = 45 * 60 };
// Leave the last step clear for the prompt. Only promise lights if
// there is room for at least one before that last step.
#define LIGHT_GAP 1.25f
static inline int lightsAlong(float length) {
    return length > 1.5f ? (int)((length - 1.5f) / LIGHT_GAP) : 0;
}

typedef struct {
    short kind, id;
} Idea;
typedef struct {
    int tab;
    unsigned turn;
    int from, row, count, at;
    int lights; // Ticks left of the lights on the ground, after somebody asked
    Idea list[NEXT_MOST];
} NextUp;
enum { RUN_HELD, RUN_PRESSED, RUN_ALWAYS }; // The setting for small hands
