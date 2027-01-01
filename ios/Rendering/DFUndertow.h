#pragma once
#include "rig.h"

// Drowned suits keep their collapsing silhouette, and the wisp goes
// dark inside a falling cage. Farther figures use the original models.
bool dfCryptRelic(V stand);
void dfCryptAdvance(const Game *sample);
bool dfCryptOpponent(const Enemy *enemy,int kind,V pos,float t,const Game *sample);
#ifdef DF_REPLAY_AUDIT
typedef struct {
    V hand,tip,grip,bell,head;
    V hip[2],knee[2],ankle[2],heel[2],toe[2];
    V shoulder[2],elbow[2];
    float charge,release,guard,scale,ring,call;
    unsigned triangles;
    int kind;
    bool lit;
} DFUndertowTrace;
extern DFUndertowTrace dfUndertowTrace,dfCryptTrace[CRYPT_END-CRYPT_FOES];
#endif
