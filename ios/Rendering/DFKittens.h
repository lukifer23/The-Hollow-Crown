#pragma once
#include "DFPaws.h"

// Feet in the six houses before the return to Tibb. The camera,
// artwork and scene taps share the perch, even inside a container.
V dfKittenPerch(int house);

static const float DFKitSize=.224f;
typedef struct {
    DFStride stride;
    V feet;
    int who,lead;
    float sleep,sit,air,bat,watch,yaw,pitch;
} DFKittenPose;
void dfDrawKitten(const DFKittenPose *k,float t);

typedef struct { V end,tip; } DFCatToy;
extern const V dfCatPot;
V dfKittenBed(int who);
V dfKittenChair(void);
void dfHotelAdvance(const Game *g);
void dfHotelGuests(const Game *g);
DFCatToy dfCatToy(const Game *g);
void dfFeatherPot(void);
void dfFeatherWand(const Game *g);
#ifdef DF_REPLAY_AUDIT
typedef struct {
    int active,travel;
    V tip,sole[KITTENS][4],toe[KITTENS][4];
    int draws[KITTENS];
    float toeHeight[KITTENS],floorHeight[KITTENS];
    DFKittenPose traveler[KITTENS];
} DFHotelTrace;
extern DFHotelTrace dfHotelTrace;
extern bool dfCheckPadContact;
V dfHotelPosition(int who,float *bat);
#endif
