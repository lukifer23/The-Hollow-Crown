#pragma once
#include "conversations.h"

// Local to the simulation and the development reader. No save fields.
typedef struct {
    int tick;
    Point at;
    float yaw;
    const char *caption;
    bool moving, home;
    unsigned char activity;
} Stop;
typedef struct {
    int start, count;
} Plan;
#include "routines.inc"
