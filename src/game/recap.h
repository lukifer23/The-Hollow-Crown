#pragma once
#include "game.h"

// Two pictures share this leaf. The roses appear only after the word.
enum { THORN_PLATE = 29 };

// One read of an unchanged book. Keep this on the stack, never across
// an action or a reload. A single page can still use storyCard.
typedef struct {
    uint64_t w[PRINT_WORDS];
} Prints;

Prints witnessed(const Save *p);
int printTotal(Prints pages);
const char *storyPart(int plate);
bool severalParts(Prints pages);
StoryCard readCard(const Save *p, Prints pages, int row);
StoryCard activityNotes(const Save *p, int plate);
