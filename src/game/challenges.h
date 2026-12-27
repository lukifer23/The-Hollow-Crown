#pragma once
#include "game.h"

// A destination carried by a live opponent. These are transient task sites,
// separate from signed map pins. The saved destination is still the room.
enum { FOE_TARGET = -1024 };
bool huntBookDue(const Save *p);
const Task *faceFoe(int n, const char *action);
const Task *kingDirection(const Game *g);
const Task *challengeDirection(const Game *g);
bool keepChallenge(Game *g, int area);
