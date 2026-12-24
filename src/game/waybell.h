#pragma once
// A bell in every place on the world map. Ring one, and you can be beside any
// other that you've already found.
enum { WAYBELL_BITS = (1 << FAR_STOPS) - 1 }; // One for each that has been rung
const char *bellName(int stop);
const char *bellWords(const Save *p, int stop);
int bellSite(int stop);
int bellsRung(const Save *p);
bool bellReady(const Save *p, int stop); // Somewhere to go, from anywhere
void ringWaybell(Game *g, int site);
void pealTick(Game *g);
bool rideBell(Game *g, int stop);
