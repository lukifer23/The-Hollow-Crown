#pragma once
#include "wall.h"

// Cottages, workshops and the watch in the order of the village houses.
void dfVillageDoor(Wall w,int style,Color cottage,Color roof);
void dfInsideDoor(int house,float depth,Color trim,Color panel);
bool dfOnDoorstep(float x,float z);
void dfCorrieDoor(const Game *game,int index);
void dfDiscardedDoor(float x,float z,int index,Color paint);
// The site marks where the traveler stands, just short of the handle.
static inline V dfBasketBase(void) {
    const Site *spot=sites+HOLLOW_FIND+THE_DRAUGHT;
    return (V){spot->x,0,spot->z+.9f};
}
void dfFrozenBasket(void);

#if defined(DF_REPLAY_AUDIT)
extern struct DFDoorTrace { V pivot,knob; float angle; int faces,coverage; } dfDoorTrace;
#endif
