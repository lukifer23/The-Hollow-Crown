#pragma once
#include "dungeon.h"
#include "joinery.h"
#include "rig.h"
#include "pelt.h"

enum {
    STEP_BARK = 0x694039,
    STEP_HEART = 0xa85735,
    STEP_PITCH = 0x36263a,
    STEP_LICHEN = 0x8db749,
    STEP_FIR = 0x1d6458,
    STEP_CROWN = 0x36876a,
    STEP_CREAM = 0xffebba,
    STEP_RED = 0xde3934,
    STEP_FERN = 0x43c18b,
    STEP_WAX = 0xffc449,
    STEP_LAKE = 0x3992aa,
    STEP_SLATE = 0x535065
};
void farstepTwig(V foot, float scale, float phase, float walk, bool sneeze, bool returning);
void farstepFir(V base, float height, float wide, int layers, int sides, Color c);
void farstepTracks(V heel, float size, Color c);
void marchView(const Game *g);
void keeperPosts(const Game *g);
void keeperView(const Game *g);
