#pragma once
#include "dungeon.h"
#include "joinery.h"
#include "pelt.h"
#include "rig.h"

// The same brass lips hang over the bridges and above Tambour.
enum {
    MANGROVE = 0x643e34,
    DARK_BARK = 0x382634,
    YOUNG_FERN = 0x8ab94b,
    FROND = 0x307a4a,
    RIVERBED = 0x135264,
    GREEN_FOAM = 0x9cf4dd,
    OLD_BRASS = 0xc87927,
    DRY_BRASS = 0xffd357,
    WAKE_RED = 0xd44330,
    LEDGER_INK = 0x18334c,
    PENCIL = 0xffdf7f,
    FIG_PULP = 0xff9133,
    FOREST_FLOOR = 0x739451,
    VINE_PAINT = 0x88ce62
};
void rainBell(V lip, float size, float tilt, bool tied);
void palmCrown(V p, float span, int n, Color light);
void riverBand(float x, float z, float dx, float dz, float w, Color c);
