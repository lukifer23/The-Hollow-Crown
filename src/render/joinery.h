#pragma once
#include "masonry.h"

// What the insides of the houses in Brindlewick are made of. See homes.c for
// the rooms and furnish.c for everything that has been carried in since.
enum { OAKDARK = 0x5f3a34, OAK = 0x8d5a3c, HONEYPINE = 0xc48a54, LINEN = 0xf6ecd2, BRASSY = 0xe8b04c, INKY = 0x2c2a44 };
enum { CEILING_AT = 5 };
void laneGate(void); // snowfair.c
void hillStile(void); // hophill.c
void rug(float x, float z, float r, Color a, Color b);
void legs(float x, float z, float w, float d, float h, Color c);
void ledge(const Face *f, float u, float y, float half, Color c);
void jar(V m, float r, float h, Color c);
void kitten(V at, float turn, int who, float t, bool asleep);
typedef struct {
    Color wall, panel, trim, boards;
} Decor;
void paneledWalls(const Decor *c, float w, float d);
void roomShell(const Decor *c, float w, float d);
void roomLamps(int area, Color shadeColor);
void pane(const Face *f, float u, Color curtain);
void ball(V c, float r, Color col);
void stool(float x, float z, float h, Color seat);
void pot(float x, float z, float s, int plant);
void doorway2(float w, float d, int area);
void leftBehind(int area); // What a ruin was for, and who was last there
void papered(float w, float d, Color wall, Color sprig);
void cogwheel(V c, float r, int teeth, float turn, Color col);
void furnishRoom(int house);
void furnishScene(const Game *g, int house, float t);
