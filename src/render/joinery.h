#pragma once
#include "masonry.h"

// What the insides of the houses in Brindlewick are made of. See homes.c for
// the rooms and furnish.c for everything that has been carried in since.
enum { OAKDARK = 0x5f3a34, OAK = 0x8d5a3c, HONEYPINE = 0xc48a54, LINEN = 0xf6ecd2, BRASSY = 0xe8b04c, INKY = 0x2c2a44 };
enum { CEILING_AT = 5 };
void rug(float x, float z, float r, Color a, Color b);
void legs(float x, float z, float w, float d, float h, Color c);
void ledge(const Face *f, float u, float y, float half, Color c);
void jar(V m, float r, float h, Color c);
void kitten(V at, float turn, int who, float t, bool asleep);
void furnishRoom(int house);
void furnishScene(const Game *g, int house, float t);
