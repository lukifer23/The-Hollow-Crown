#include "game.h"

float railGap(const RailFight *r) {
    return dist(r->x - r->tx, r->z - r->tz);
}

static void countDown(int *i) {
    if (*i > 0)
        --*i;
}
void moveOnRail(Game *g, RailFight *r, Cmd c, float speed) {
    countDown(&r->fade);
    countDown(&r->stun);
    countDown(&r->spark);
    countDown(&r->helper);
    countDown(&r->steam);
    countDown(&r->evade);
    countDown(&r->delay);
    countDown(&r->lash);
    countDown(&r->bow);
    countDown(&r->cast);
    countDown(&r->recover);
    countDown(&r->chill);
    countDown(&r->flare);
    countDown(&r->vine);
    countDown(&r->ward);
    r->age = (r->age + 1) % 3600;
    float x = c.x, z = c.z;
    if (c.held & (RIGHT | LEFT | UP | DOWN)) {
        x = !!(c.held & RIGHT) - !!(c.held & LEFT);
        z = !!(c.held & UP) - !!(c.held & DOWN);
    }
    float d = dist(x, z);
    if (d < .145f)
        x = z = 0;
    else if (d > 1) {
        x /= d;
        z /= d;
    }
    if ((c.hit & B) && !r->stun && !r->delay && !r->cast) {
        r->evade = 15;
        r->delay = (int)(34 * dodgeEase(&g->p));
        r->draw = 0;
        r->dx = d < .145f ? (r->x > 0 ? -.19f : .19f) : x * .19f;
        r->dz = z * .19f;
        g->sound = WHIRL;
    }
    if ((c.held & L) && !r->stun && !r->evade && !r->lash && !r->cast) {
        if (r->guard < 240)
            ++r->guard;
        r->draw = 0;
    } else
        r->guard = 0;
    float rate = r->stun ? 0 : r->lash ? .029f : r->draw || r->guard ? .051f : .099f;
    rate *= speed;
    float a = r->x, b = r->z;
    r->x = clamp(a + (r->evade ? r->dx : x * rate), -4.96f, 4.96f);
    r->z = clamp(b + (r->evade ? r->dz : z * rate), -3.4f, 3.39f);
    r->pace = dist(r->x - a, r->z - b);
    r->stride = fmodf(r->stride + r->pace, 160);
    if ((r->lash || r->guard || r->draw) && railGap(r) > .04f)
        r->heading = atan2f(r->tx - r->x, r->tz - r->z);
    else if (r->pace > 0)
        r->heading = atan2f(r->x - a, r->z - b);
}
enum RailInput railStroke(Game *g, RailFight *r, Cmd c) {
    const Save *p = &g->p;
    if (r->stun || r->cast || r->evade || r->guard || r->delay)
        return RAIL_WAIT;
    if (c.hit & (A | Y | R)) {
        r->draw = 0;
        return RAIL_CAST;
    }
    int w = p->weapon;
    if (w == BOW) {
        int full = pullTime(bowLimb(p));
        if (c.held & X) {
            if (r->draw < 120 && ++r->draw == full)
                g->sound = WOOD_HIGH;
            return RAIL_WAIT;
        }
        int n = r->draw;
        r->draw = 0;
        if (!n)
            return RAIL_WAIT;
        if (n < full)
            return RAIL_SHORT;
        r->bow = 12;
    } else if (!(c.hit & X))
        return RAIL_WAIT;
    r->delay = w ? weaponDelay(p, w) : 24;
    r->lash = w == MAUL ? 24 : w == BOW ? 11 : 16;
    return RAIL_STRIKE;
}
