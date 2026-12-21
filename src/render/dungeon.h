#pragma once
#include "render.h"

enum {
    BASALT = 0x252543,
    SLATE = 0x504a71,
    SLAB = 0x686084,
    COPPER = 0xb76a3d,
    BRONZE = 0x845149,
    SUNLIT = 0xffc25b,
    MOONLIT = 0x8cffe7,
    PEARL = 0xfff1ba
};
void plaque(float x, float y, float z, float r, Color c);
void wheel(V center, float r, float width, int segments, Color c);
void dais(float x, float y, float z, float r, float w, int n, Color c);
void rune(int kind, V center, float radius, bool upright, Color c);
void depths(int area);
void growthChart(void);
void keepersLog(void);
void recordCamera(int site);
void devices(Game *g);
void aqueduct(int area);
void watchStone(int area);
void runningWorks(const Game *g, float t);
void lockWaters(const Game *g,float t);
void irrigation(const Game *g,float t);
void pilotPanel(const Game *g);
void chooseRiver(Game *g);
void underMap(Game *g);
void lockPanel(Game *g);
