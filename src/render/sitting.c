#include "dungeon.h"
#include "rig.h"
#include "animal.h"
#include "petlook.h"

// A painted stool in Talla's window. Every model here belongs to the
// actual traveler. Move the lens, never the party following on the road.
void portraitFriend(const Game *g) {
    const Portrait *q = &g->portrait;
    const Save *p = &g->p;
    const bool self = q->tab == PORTRAIT_SELF;
    const int friend = self ? sittingWith(p, q->row) : SITTING_ALONE;
    const bool close = self && q->detail;
    const bool perched = friend == SITTING_BIRD;
    const bool seated = friend && !perched && !close;
    float t = g->poseTime * DT;
    float a = PI - .42f + q->turn;
    float shift = seated ? -.22f : 0;
    eye = close ? (V){0, 1.61f, -1.85f} : (V){0, 1.51f, -3.78f};
    yaw = 0;
    pitch = close ? .068f : .157f;
    day = 1;
    if (!close) {
        taper(0, -.224f, 0, .82f, .92f, .117f, 20, 0x663b3d);
        taper(0, -.107f, 0, .92f, .97f, .063f, 20, 0xa65237);
        taper(0, -.044f, 0, .97f, .97f, .034f, 20, 0xe4a24c);
        taper(0, -.010f, 0, .97f, .89f, .010f, 20, 0x7a493e);
        taper(0, 0, 0, .89f, .86f, .008f, 20, 0x5c3c42);
        taper(shift, .008f, 0, .335f, .30f, .005f, 12, 0x332338);
        if (seated)
            taper(.45f, .008f, -.25f, .305f, .28f, .005f, 12, 0x332338);
    }
    traveler(g, (V){shift, 0, 0}, a);
    stats.actors = 1;
    if (perched) {
        macaw(&(Sitter){.at = shoulderNow, .turn = a + .23f, .t = t, .size = .72f,
                        .mood = SIT, .who = ON_THE_PAGE, .look = NOWHERE});
        stats.actors++;
    }
    if (!seated)
        return;
    float turn = PI + .66f + sinf(t * 1.52f) * .092f;
    V at = {.488f, .014f, -.26f};
    if (friend == SITTING_DOG) {
        bigDog(&(Sitter){.at = at, .turn = turn, .t = t, .size = .87f, .mood = SIT_DOG,
                         .who = ON_THE_PAGE, .look = NOWHERE});
    } else if (friend == SITTING_HARE) {
        hare(at, turn, t, 1.13f, PI, 0, showing(g, RABBIT_PLACE));
    } else {
        at.x = .436f;
        perchedDrake(at, PI + .53f, t, cinderGrown(p) ? .43f : .36f, showing(g, BELLWING_PLACE));
    }
    stats.actors++;
}
