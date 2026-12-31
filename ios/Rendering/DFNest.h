#pragma once
#include "render.h"

// Woven once when the valley enters the room cache.
void dfNestBasket(int which);

// Returns true when the close mesh was drawn.
bool dfNestDetail(const Game *g,int which,float t,Color shell);
