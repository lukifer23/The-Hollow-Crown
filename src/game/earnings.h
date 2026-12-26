#pragma once
#include "game.h"

// Amounts actually received. A full purse contributes no coins.
void appendEarnings(char *text, size_t capacity, int xp, int coins);
void earningsNote(Game *g, const char *what, int beforeXP, int beforeGold);
