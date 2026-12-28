#pragma once

#include "game.h"

void palaceShow(Game *g, int site, int mode);
void palaceLeave(Game *g);
void markPalace(Game *g, unsigned change, unsigned value, int xp);
void workTheLine(Game *g, unsigned h);
void turnGear(Game *g, int method);
void royalGuard(Game *g, Cmd c);
void startRescue(Game *g, int site);
void rescueInput(Game *g, unsigned h);
void practiceInput(Game *g, unsigned h);
void takeStamp(Game *g, bool red, bool honors);
void lostFound(Game *g, unsigned h);
void lastFire(Game *g, unsigned h);
