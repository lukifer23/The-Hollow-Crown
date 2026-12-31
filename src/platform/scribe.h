#pragma once
#include "game.h"

// Someone to write the save down while the game goes on. A card can take a fifth
// of a second to say it's finished, and that used to be a fifth of a second
// with nothing moving.
//
// The order never changes. There is one page on the desk at a time, it's a copy,
// and it goes through the same two banks and the same syncs. "Saved" still
// means the card has said so. Anything that reads a save waits for the desk to
// clear first, and so does everything a player asks for by hand.
bool openDesk(void);
void saveSoon(Game *g);   // In place of finishSave
bool collectSave(Game *g); // Each tick. True when there was news of the last one
void closeDesk(Game *g);  // Wait for the last page, then go home
