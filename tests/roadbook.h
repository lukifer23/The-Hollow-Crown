#pragma once

#include "game.h"

// Only for the host's synthetic menu journeys. One process per route.
void hearAndCount(Game *g, int tick, int page, int coins);
void closeRoadbook(void);
