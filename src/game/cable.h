#pragma once

// Saved facts. The selector, the brake weights and the ride exist only in play.
enum {
    LINE_TARGET = -21,
    WIRE_BOOK = 1,
    GLASS_RAIN = 2,
    GLASS_STAR = 4,
    GLASS_HOME = 8,
    GLASS_WORDS = GLASS_RAIN | GLASS_STAR | GLASS_HOME,
    WIRE_BRAKE = 16,
    WIRE_LIGHT = 32,
    WIRE_READY = WIRE_BRAKE | WIRE_LIGHT,
    WIRE_LETTER = 64,
    WIRE_ALL = WIRE_BOOK | GLASS_WORDS | WIRE_READY | WIRE_LETTER,
    REEDS = 7,
    WIRE_SPANS = 24
};
typedef struct {
    int reed, pane, glass[3], block, peg[2], soundTime, tested;
    int tick, direction, release;
    bool hint, active, letter, braking, fromEast;
    float angle, distance;
} Cable;

extern const char *const glassNames[3];
extern const int reedGlass[REEDS];
extern const float reedHeight[REEDS];
bool validCable(const Save *p);
bool lineStation(int mark);
bool wireReady(const Save *p);
int lineLead(const Save *p);
const Chapter *lineChapter(const Save *p);
Point wirePoint(float t);
float wireHeight(float t);
int wirePull(const Cable *l);
