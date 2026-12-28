#pragma once

#include "game.h"

void palaceShow(Game *g, int site, int mode);
void palaceLeave(Game *g);
void markPalace(Game *g, unsigned change, unsigned value, int xp);
void workTheLine(Game *g, unsigned h);
void turnGear(Game *g, int method);
void royalGuard(Game *g, Cmd c);
void lastFire(Game *g, unsigned h);
