#pragma once
#include "fieldcraft.h"
#include "game.h"

enum { TWO_STYLES = FIELD_STYLES, UNMARKED, FLYING_SPARKS };

extern bool watchingDuel;
Cmd prepareDuel(Cmd c, int kit, int n, bool watch, int *cast);
Cmd duel(int n, bool patient);
void startDuel(const Game *t);
void startHunt(const Game *t, int wolf);
void finishHunt(void);
void watchDuel(const Game *t);
int finishDuel(int kit);
