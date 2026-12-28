#pragma once
#include "game.h"

// The scenery pass still tests each live position against this radius
// and the camera, in site order. Only fixed, outlying places can be cut.
enum { SITE_RADIUS = 44 };
const uint16_t *sceneSites(int area, float x, float z, int *count);
