#pragma once
#include "dungeon.h"
#include "pelt.h"

// The same painted toys travel on the big fish, play each game and
// come home in the order chosen for the parade.
enum {
    ENAMEL = 0x248a94,
    HONEY = 0xffbd48,
    COTTON = 0xffefc8,
    PIPING = 0xcd4142,
    JAM = 0x9d2545,
    BELT = 0x43243a,
    BUTTON = 0x211e35,
    MINT = 0x8bf1ca
};
void knotOnHisSeat(V at, float scale, float t, bool wave);
void plateToy(V at, int plate, float scale, float t, float tilt);
void sockToy(V at, float scale, float t, float tilt);
void slipperToys(V at, float scale, float t, float stride);
void floatToy(V at, int town, float scale, float t);
