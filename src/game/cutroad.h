#pragma once

// Three hired carts at the Slate Cut. Each notch is cut just once.
// No deadline. Dawn and a request to wait change the welcome back.
enum {
    AVIS_NOTE = 1, AVIS_WOOL = 2, AVIS_SIGN = 4, AVIS_WAIT = 8, AVIS_HERE = 16,
    AVIS_DAWN = 32, AVIS_HOME = 64,
    AVIS_STONE = 128, AVIS_RUBBINGS = 7 * AVIS_STONE,
    AVIS_CART = 1024, AVIS_BITS = 65535,
    VIA_SHELTER = 1, VIA_GUARD = 2, NIGHT_CARTS = 3
};
static inline int passengerRoute(unsigned k, int i) {
    return i >= 0 && i < NIGHT_CARTS ? (int)((k >> (10 + 2 * i)) & 3) : 0;
}
static inline int cartsHome(unsigned k) {
    return passengerRoute(k, 2) ? 3 : passengerRoute(k, 1) ? 2 : passengerRoute(k, 0) ? 1 : 0;
}

#define SLATE_LINE (-10.5f)
#define SLATE_REFUGE (-16.2f)
#define SLATE_POST_X 4.35f
#define SLATE_POST_Z .65f
#define SLATE_RADIUS .91f
#define SLATE_COVER_Z (-4.6f)
#define SLATE_COVER_R 1.58f
#define SLATE_CHARGE .239f
enum { STONE_BEAT = 94, SLATE_WIND = 78, CHARGE_TICKS = 72 };
#define AVIS_GATE_X 17.f
#define AVIS_GATE_Z (-92.f)
#define AVIS_CAMP_X 6.f
#define AVIS_CAMP_Z (-30.f)
#define AVIS_MITT_X 7.f
#define AVIS_MITT_Z (-57.f)
enum { PASS_CART = 264, HORN_BEATS = 3 };

// The patrol reforms on retreat. No moving, attacking or aiming state
// crosses a transition. Wheels are for the short ride out of the pass.
typedef struct {
    int wheels, wall, stones, covered, grace;
    bool engaged, ringing, cracked, regroup;
} Patrol;
