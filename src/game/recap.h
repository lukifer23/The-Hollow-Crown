#pragma once
#include "game.h"

// One read of an unchanged book. Keep this on the stack, never across
// an action or a reload. A single page can still use storyCard.
typedef struct {
    uint64_t w[PRINT_WORDS];
} Prints;

Prints witnessed(const Save *p);
int printTotal(Prints pages);
StoryCard readCard(const Save *p, Prints pages, int row);
