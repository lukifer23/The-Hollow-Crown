#pragma once
#include "wall.h"

// Cottages, workshops and the watch in the order of the village houses.
void dfVillageDoor(Wall w,int style,Color cottage,Color roof);
void dfInsideDoor(int house,float depth,Color trim,Color panel);
bool dfOnDoorstep(float x,float z);
