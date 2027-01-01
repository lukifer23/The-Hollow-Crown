#pragma once
#include "render.h"

// Built with the rest of the room on entry. No simulation random state.
void dfCrag(float x,float z,float radius,float height,int seed,bool snowy);
void dfSnowBank(float x,float z,float wide,float deep,float height,int seed);
void dfGullySnow(int first);
void dfCorrieFloor(int first);
void dfSweptIce(void);
