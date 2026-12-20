#include "room.h"

// Bay centers are beyond the original wall, outside the walking volume.
// The window seats open towards the center of the room.
Point roomBay(int spot) {
    bool left = spot < BAY_FIRST + 2;
    return (Point){left ? -5.66f : 5.66f,
                   spot == BAY_FIRST || spot == BAY_LAST ? -3.623f : -1.2075f};
}

static int defaultSpot(const Save *p, int id) {
    switch (id) {
    case SEED_CHEST:
        return (p->flags & DEED) ? BAY_FIRST : 0;
    case READING_CHAIR:
        return (p->flags & DEED) ? BAY_FIRST + 1 : 0;
    case BRASS_WORK:
        return p->breakfast ? LEFT_LEDGE : 0;
    case SALT_LIGHT:
        return p->lamps == LAMPS_KEPT ? RIGHT_LEDGE : 0;
    case LOFT_CUPS:
        return p->teaSet ? EAST_GLASS : 0;
    default:
        return 0;
    }
}
int placedAt(const Save *p, int id) {
    if (!id)
        return 0;
    int word = p->room.item[id];
    if (word)
        return word == PUT_AWAY ? 0 : word & 255;
    int at = defaultSpot(p, id);
    if (at) {
        // A later gift never displaces an object the player already placed.
        for (int k = 1; k < FURNITURE_IDS; ++k)
            if ((p->room.item[k] & 255) == at)
                return 0;
    }
    return at;
}
int displayTurn(const Save *p, int id) {
    return p->room.item[id] >> 8;
}
int onDisplay(const Save *p, int spot) {
    if (spot < SILL_FIRST || spot > BAY_LAST)
        return 0;
    for (int id = 1; id < FURNITURE_IDS; ++id)
        if (placedAt(p, id) == spot)
            return id;
    return 0;
}
