#include "humanoid.h"

void dressHands(const Rig *r, Pose p, bool sharp) {
    V hand = grip(r, 1);
    Joint h;
    rotateJoint(&h, r->pose + WAIST, (V){0, 0, 0}, .42f + .92f * p.lift - .95f * p.attack,
                .44f - .95f * p.attack, -.07f);
    h.pos = hand;
#define LOCAL(x, y, z) transform(&h, (V){x, y, z})
    if (p.weapon == SWORD) {
        Color metal = sharp ? 0x9bedfd : 0xc7d8df;
        limb(LOCAL(0, 0, -.22), LOCAL(0, 0, .18), .032, .035, 5, 0x663935);
        limb(LOCAL(0, 0, -.24), LOCAL(0, 0, -.16), .056, .043, 6, 0xf0ae44);
        limb(LOCAL(-.19, 0, .146), LOCAL(.19, 0, .146), .043, .043, 6, 0xf9b93c);
        V a = LOCAL(-.071, 0, .16), b = LOCAL(.071, 0, .16), v = LOCAL(0, .032, .16),
          w = LOCAL(0, -.032, .16);
        V tip = LOCAL(0, 0, 1.19);
        tri(a, v, tip, metal);
        tri(v, b, tip, 0xfffde0);
        tri(b, w, tip, metal);
        tri(w, a, tip, 0x7aaabd);
        if (sharp)
            limb(LOCAL(0, .035, .18), LOCAL(0, .014, .928), .018, .007, 4, 0xffffff);
    } else if (p.weapon == STAFF) {
        rotateJoint(&h, r->pose + RIBS, (V){0}, p.attack * .9f, 0, -.15f);
        h.pos = hand;
        limb(LOCAL(0, -.64, 0), LOCAL(0, .851, 0), .031, .047, 6, 0x823d2a);
        for (int k = -1; k <= 1; k += 2)
            limb(LOCAL(0, .77, 0), LOCAL(.148 * k, 1.074, 0), .053, .015, 5, 0xfbae43);
        limb(LOCAL(0, .87, 0), LOCAL(0, 1.073, 0), .01, .106, 6, 0x1cb8ce);
        limb(LOCAL(0, 1.073, 0), LOCAL(0, 1.254, 0), .106, 0, 6, 0xadffff);
    } else if (p.weapon == BOW) {
        rotateJoint(&h, r->pose + RIBS, (V){0}, .131f, 0, -.324f);
        if (p.attack)
            hand = grip(r, 0);
        h.pos = hand;
        for (int k = -1; k <= 1; k += 2) {
            V a = LOCAL(0, k * .44, .09), b = LOCAL(0, k * .719, -.19);
            limb(hand, a, .043, .033, 5, 0xa35533);
            limb(a, b, .036, .014, 5, 0xe89449);
            limb(b, LOCAL(0, 0, -.19 - .39 * p.attack), .007, .007, 3, 0xffefc9);
        }
    }
    if (p.guard) {
        h = r->pose[RIBS];
        h.pos = grip(r, 0);
        limb(LOCAL(0, 0, 0), LOCAL(0, 0, .13), .471, .453, 10, 0xf5b947);
        limb(LOCAL(0, 0, .13), LOCAL(0, 0, .196), .396, .365, 10, 0x254f73);
        limb(LOCAL(0, 0, .19), LOCAL(0, 0, .288), .17, .094, 8, 0xefad32);
    }
#undef LOCAL
}
