#pragma once
#include "game.h"

// Optional adjacent sample on a continuous, interpolated play frame.
// Never use these presentation values to select targets or drive gameplay.
const Game *dfPriorPlay(const Game *sample);
float dfActorFacing(const Game *sample);
float dfGuardTransfer(const Game *sample,float *nearby);
Point dfDodgeDrift(const Game *sample);
float dfRoundOrbit(const Game *sample);
