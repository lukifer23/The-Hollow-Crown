#pragma once
#include "render.h"

// Optional adjacent sample on a continuous, interpolated play frame.
// Never use these presentation values to select targets or drive gameplay.
const Game *dfPriorPlay(const Game *sample);
void dfFieldOpponent(const Game *sample,int id,V position,Point grade);
float dfActorFacing(const Game *sample);
float dfGuardTransfer(const Game *sample,float *nearby);
Point dfCombatDrift(const Game *sample);
float dfRoundOrbit(const Game *sample);
