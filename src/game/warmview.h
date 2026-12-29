#pragma once
#include "game.h"

// Where the adults watch the lamps, and how much room the lens has.
Point warmLedge(int i);
float warmArm(const Game *g, float dx, float dz, float wanted);
