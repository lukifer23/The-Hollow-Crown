#pragma once
#include "rig.h"

// The view model has its own skeleton, lens and ink. The source pose
// and its grip points are shared with the ordinary weapon renderer.
enum { FIST, SLEEVE, RIM, FINGER, CURL = FINGER + 4 };
enum { SKIN, SHADE, NAIL, CORD, CLOTH, TRIM, METAL, LINING, PIPING, EMBER, WRIST };

V dfClosedHand(const Rig *r, int weapon, bool other);
void dfStringHand(Rig *r, float release);
void dfSpellHand(Rig *r, float open);
void dfBracer(const Rig *r);
