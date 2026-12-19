#pragma once
enum { RIVER_KEY = 1, LIGHT_KEY = 2, BOTH_KEYS = 3, RILL_COUNT = 9, MIRRORS = 5 };
enum Glyph { RUNE_MOON, RUNE_STAR, RUNE_SUN, RUNE_FOG };
typedef struct {
    int count, target;
    bool lit;
    Point points[MIRRORS * 4 + 2];
} LightPath;
bool tilted(int mask, int site);
LightPath traceLight(int mask);
int stoneNumber(int tile);
Point stoneAt(int index);
void walkRill(Game *g);
bool cradleOpen(const Save *p);
const char *below(Game *g, int i);
const Task *hushGoal(const Game *g, int quest);
const char *hushHint(const Game *g);
