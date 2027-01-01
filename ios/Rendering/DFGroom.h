#pragma once
#include "petlook.h"

// The household animals use changing cross sections rather than a
// fixed skeleton. Keep their surface coordinates with the coat.
void dfGroomClear(void);
int dfGroomCheckpoint(void);
const Vertex *dfGroomRewind(int checkpoint);
int dfGroomSubmit(void);
#ifdef DF_REPLAY_AUDIT
int dfGroomFacets(unsigned kind);
#endif
void dfGroomBegin(const Sitter *s,int pet);
void dfGroomEnd(void);
bool dfGroomFine(void);
bool dfFurLock(const Frame *f,V root,V direction,V normal,float width,float length,Color a,Color b);
bool dfPinion(const Frame *f,V root,V tip,V out,float width,Color a,Color b,Color gold);
bool dfBeard(const Frame *f,V root,V direction,float width,float length,Color a,Color b);
bool dfPetStand(int pet,float x,float z,float turn);
bool dfSashaTag(const Frame *f,V at,V up);
