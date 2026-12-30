#pragma once
#include "game.h"

// Pause > Field notes. The pause cursor is already parked in oldRow.
// These leaves teach buttons and places to look, never quest solutions.
enum {
    NOTE_FEET, NOTE_ROUTE, NOTE_FRIENDS, NOTE_PACK, NOTE_GROWTH, NOTE_GUARD, NOTE_HOME,
    NOTE_KEEP, NOTE_SPELLS, FIELD_LEAVES, NOTE_ROWS = 8
};
typedef struct {
    const char *name, *use;
} FieldLine;
typedef struct {
    const char *title;
    FieldLine lines[NOTE_ROWS];
} FieldLeaf;
int fieldLeaves(const Save *p);
// Scratch text for one draw, never retained in Game or in a save.
typedef struct {
    char level[24], xp[56], bonus[48], skill[56], next[48], tea[48], marks[48], purse[48], nearby[56];
} FieldInk;
FieldLeaf fieldLeaf(const Save *p, int page, FieldInk *ink);
