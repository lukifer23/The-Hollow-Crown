#pragma once

// Tag 235. The low three bits have independent effects on the story.
// Above them, each ring owns three bits of rotation in eighths of a turn.
enum {
    CLASS_TARGET = -18,
    CHALK_MAP = 1,
    KEEL_PRINT = 2,
    BOTH_TRACES = CHALK_MAP | KEEL_PRINT,
    EIGHTH_LIGHT = 4,
    PANES = BOATS + 1,
    SHUTTERS = 3,
    GLASS_BITS = 3 + 3 * SHUTTERS
};
typedef struct {
    int bend;
    const char *name;
    Color glass;
} Shutter;
extern const int raySource;
extern const Shutter shutters[SHUTTERS];
typedef struct {
    int ring, glow, wrong;
    bool help, keel, changed;
    float tween[SHUTTERS];
} SchoolView;

const char *keelNote(const Save *p);
bool schoolKnown(const Save *p);
bool schoolValid(const Save *p);
int classLead(const Save *p);
int ringPosition(const Save *p, int ring);
int litRings(const Save *p);
int firstRay(int ring);
int nextTurn(const Save *p, int ring);
const Chapter *classChapter(const Save *p);
const Task *classTask(const Save *p, int quest);
const char *classHint(const Save *p, int quest);
