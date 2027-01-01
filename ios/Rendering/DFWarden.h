#pragma once
#include "rig.h"

void dfWardenAdvance(const Game *sample);
bool dfDrawWarden(const Game *sample,float t);

#ifdef DF_REPLAY_AUDIT
typedef struct {
    V brow,lip,reed,cup,rim,shoulder[2],elbow[2],wrist[2];
    V shaft,tip,loan,spare;
    float openness,voice,age;
    unsigned triangles;
} DFWardenTrace;
extern DFWardenTrace dfWardenTrace;
#endif
