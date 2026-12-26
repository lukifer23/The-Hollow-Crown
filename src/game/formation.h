#pragma once

#include "game.h"

// Seats on either side of a traveler when stepping through a door, ringing
// a waybell or resuming a walk. Check the whole step out from the player.
// The dog and the other walker must never start on the same breadcrumb.
Point walkArrival(const Game *g, bool dog);
