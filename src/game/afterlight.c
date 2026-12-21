#include "game.h"

// One source for the etched circles, overhead chart and pressure checks.
Point sealCenter(int id) {
    static const Point dies[] = {{-3.68f, .53f}, {0, -.27f}, {3.68f, .53f}};
    if (id >= STAR_DIE && id <= SUN_DIE)
        return dies[id - STAR_DIE];
    int site = id == QUILL_PAD   ? PEN_PLATE
               : id == WAX_PAD   ? WAX_PLATE
               : id == GUEST_PAD ? WEST_MAT
                                 : SUN_DAIS;
    return (Point){sites[site].x, sites[site].z};
}
int footSeal(int area, float x, float z) {
    int start, count;
    switch (area) {
    case SCRIPTORIUM:
        start = QUILL_PAD;
        count = 2;
        break;
    case GREAT_HALL:
        start = GUEST_PAD;
        count = 2;
        break;
    case SHIELD_FORGE:
        start = STAR_DIE;
        count = 3;
        break;
    default:
        return 0;
    }
    for (int n = start; n < start + count; n++) {
        Point pt = sealCenter(n);
        if (dist(x - pt.x, z - pt.z) < 1.29f)
            return n;
    }
    return NO_IMPRINT;
}
int shadowSeat(const Game *g) {
    return g->shade.set ? footSeal(g->p.area, g->shade.foot.x, g->shade.foot.z) : NO_IMPRINT;
}
void castShade(Game *g, Cmd *c) {
    const Save *p = &g->p;
    Afterlight *s = &g->shade;
    // L1 + R1 still invokes Hearthfire. A held shoulder through a room
    // transition must neither cast again nor drain mana.
    if (((c->held | c->hit) & L) || !((c->held | c->hit) & R))
        return;
    if (p->area == MERIDIAN && !vesperCast(p))
        return;
    bool press = c->hit & R;
    c->held &= ~R;
    c->hit &= ~R;
    if (!press)
        return;
    if (g->mana < SHADE_PRICE) {
        note(g, "Afterlight needs 12 mana");
        return;
    }
    if (g->y > 0 || g->attack || g->dodge || drawing(g)) {
        note(g, "Stand on the floor to cast");
        return;
    }
    g->mana -= SHADE_PRICE;
    s->set = true;
    s->foot = (Point){p->x, p->z};
    s->facing = p->yaw;
    s->age = 0;
    g->sound = GLASS_CALL;
    impact(g, p->x, p->z, .44f, 0x83fbfc, 1);
    note(g, p->area == MERIDIAN                            ? "The mirror holds your shadow"
            : p->area == EMBER_RISE && onAnvil(p->x, p->z) ? "Your shadow works the bellows"
            : shadowSeat(g)                                ? "Your shadow holds the ring"
                                                           : "Afterlight   /   Shadow cast");
}
// The smith's stroke finishes even if the note is still open. It is
// presentation only. Releasing the die is atomic on the lever pull.
void hammerStroke(Game *g) {
    Afterlight *s = &g->shade;
    if (s->blow > 0) {
        if (--s->blow == 35) {
            Point anvil = sealCenter(s->die);
            impact(g, anvil.x, anvil.z, .22f, 0xffd065, 2);
            g->sound = BELL_DROP;
        }
    }
}
void castShadow(Game *g) {
    Afterlight *s = &g->shade;
    if (s->set && s->age < IMPRINT_TICKS)
        ++s->age;
    if (s->ray > 0)
        --s->ray;
    hammerStroke(g);
    if (g->p.area != SCRIPTORIUM || (g->p.watch & PRESS_OPEN))
        return;
    int player = g->y == 0 ? footSeal(SCRIPTORIUM, g->p.x, g->p.z) : 0;
    int other = shadowSeat(g);
    if (player && other && other != player) {
        if (++s->press == PRESS_TICKS) {
            g->p.watch |= PRESS_OPEN;
            g->save = 1;
            g->sound = TRUE_NOTE;
            note(g, "A second sheet under the press");
        }
    } else if (s->press)
        --s->press;
}
