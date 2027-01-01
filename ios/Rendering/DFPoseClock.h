#pragma once
#include "render.h"

// Optional adjacent sample on a continuous, interpolated play frame.
// Never use these presentation values to select targets or drive gameplay.
const Game *dfPriorPlay(const Game *sample);
void dfFieldOpponent(const Game *sample,int id,V position,Point grade);
bool dfHallEye(const Game *sample,V *position,float *length);
void dfFinishTravelerPose(const Game *g);
void dfFinishResidentPoses(const Game *g);
float dfActorFacing(const Game *sample);
float dfThreatSight(const Game *sample,V *center);
float dfRiverOpening(const Game *sample);
float dfFindOpening(const Game *sample);
float dfGuardTransfer(const Game *sample,float *nearby);
Point dfCombatDrift(const Game *sample);
float dfRoundOrbit(const Game *sample);
void dfAdvanceOutings(const Game *g);
float dfAnimalFacing(const Game *sample,int index);
