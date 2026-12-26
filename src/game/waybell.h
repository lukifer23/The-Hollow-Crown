#pragma once
// A bell in every place on the world map. Ring one, and you can be beside any
// other that you've already found.
// One bit for each that has been rung, in p->bells and then p->moreBells
#include "wordmask.h"
_Static_assert(FAR_STOPS <= 64, "Reserve another waybell word before adding stop 65");
#define FIRST_BELLS catalogueMask(FAR_STOPS, 0)
#define MORE_BELLS catalogueMask(FAR_STOPS, 1)
bool bellRung(const Save *p, int stop);
const char *bellName(int stop);
const char *bellWords(const Save *p, int stop);
int bellSite(int stop);
int bellsRung(const Save *p);
bool bellReady(const Save *p, int stop); // Somewhere to go, from anywhere
void ringWaybell(Game *g, int site);
void pealTick(Game *g);
bool rideBell(Game *g, int stop);
