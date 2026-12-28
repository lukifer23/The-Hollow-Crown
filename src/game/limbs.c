#include "game.h"
#include "roster.h"

int bowLimb(const Save *p) {
    return holds(p, BOW) ? ASH_BOW : (int)(p->hammer & LIMB_MASK);
}
const char *limbName(int limb) {
    static const char *const names[] = {"Ash", "Willow", "Horn"};
    return names[limb];
}
int pullTime(int limb) {
    return limb == WILLOW_BOW ? 14 : limb == HORN_BOW ? 30 : STRING_POWER;
}
int stringExtra(int limb) {
    return limb == WILLOW_BOW ? 4 : limb == HORN_BOW ? 13 : STRING_EXTRA;
}
bool fireflyBow(const Save *p) {
    return (p->hammer & ARROW_LIGHT) && !holds(p, BOW);
}

// The glass socket is paid for once, even if later removed. It's a
// different piece from the pair of shoes that hold the interchangeable limbs.
const char *bowOrder(const Save *p, int choice) {
    if (!(p->flags & ARMED) || (unsigned)choice > LIMBS)
        return "Ask Talla for a bow first";
    if (choice == LIMBS) {
        if (!(p->school & PAN_LESSON))
            return "Try Tuck's mirrors in Hushwater";
        if (!(p->hammer & ARROW_GLASS) && !stock(p, SKY_GLASS))
            return "Bring one sky glass for the socket";
    } else {
        if ((unsigned)choice == (p->hammer & LIMB_MASK))
            return "Already on the bow";
        if (!(p->hammer & PAID_LIMBS) && (p->gold < LIMB_COST || !stock(p, SKY_GLASS)))
            return "Bring one sky glass and eight coins";
    }
    return NULL;
}
bool orderBow(Game *g, int choice) {
    Workshop *b = &g->bench;
    if (g->page != WORKSHOP || b->prev != SHOP || g->shop != ANVIL || b->mode != BENCH_PAY ||
        g->p.area != FIELD || b->choice != choice || bowOrder(&g->p, choice))
        return false;
    Save p = g->p;
    if (choice == LIMBS) {
        if (!(p.hammer & ARROW_GLASS) && !changeStock(&p, SKY_GLASS, -1))
            return false;
        p.hammer = (p.hammer | ARROW_GLASS) ^ ARROW_LIGHT;
    } else {
        if (!(p.hammer & PAID_LIMBS)) {
            if (!changeStock(&p, SKY_GLASS, -1))
                return false;
            p.gold -= LIMB_COST;
            p.hammer |= PAID_LIMBS;
        }
        p.hammer = (p.hammer & ~LIMB_MASK) | choice;
    }
    if (!validHammer(&p))
        return false;
    g->p = p;
    g->save = 1;
    g->sound = TONGS;
    b->mode = BENCH_ORDER;
    return true;
}

// One flash per arrow, even if an expert keeps shooting through the line.
// An early contact spends the chance but never the cooldown. No damage,
// secondary projectiles or triggers from returned shots.
void nimbleShot(Game *g, Missile *b, int id) {
    if (!b->firefly)
        return;
    b->firefly = false;
    Casts *c = &g->magic;
    const Enemy *e = &g->enemy[id];
    if (c->shaftDelay || b->owner >= 0 || b->weapon != BOW || !b->charged || b->reflected ||
        b->passed || id == CAPTAIN || id == VESPER || g->parade.active ||
        dist(e->x - b->origin.x, e->z - b->origin.z) < FAR_RANGE)
        return;
    c->sx = e->x;
    c->sz = e->z;
    c->shaft = SHAFT_TIME;
    c->shaftDelay = SHAFT_DELAY;
    for (FoeList local = foesIn(g->p.area); local.at != local.end; ++local.at) {
        int i = *local.at;
        Enemy *at = g->enemy + i;
        if ((!at->wind && !at->drive) || !canChill(g, i) || is(encounters[i].kind, LEADER) ||
            bigFoe(i) || dist(at->x - c->sx, at->z - c->sz) > 3 ||
            !clear(g->p.area, c->sx, c->sz, at->x, at->z))
            continue;
        at->state = RECOVER;
        at->wind = at->drive = 0;
        if (at->stun < 47)
            at->stun = 47;
        impact(g, at->x, at->z, 1.2f, 0xffe59b, 2);
    }
    g->sound = CHIME;
}
