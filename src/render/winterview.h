#pragma once
#include "dungeon.h"
#include "interface.h"

void palaceHead(const char *name);
void palaceKeys(const char *keys);
void palaceWords(const char *name, const char *body, const char *keys);
void palaceChoice(int y, bool selected, const char *text);
void morningPanel(const Game *g);
void practicePanel(const Game *g);
void craftPanel(const Game *g);
void armorPanel(const Game *g);
void gloveFloor(const Game *g);
