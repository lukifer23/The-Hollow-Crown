#include "game.h"

// A padded oar turns on a peg. Its shadow tells the truth on the way
// down. At the wash house a shoulder may dip before the other end turns.
int heavySide(int leg, int turn) {
    static const int posts[WATCH_LEGS][WATCH_TURNS] = {{0, 1, 2}, {2, 0, 1, 0}, {0, 2, 0, 2, 1}};
    return posts[leg][turn];
}
int sweepSide(int leg, int turn) {
    static const int reply[WATCH_LEGS][WATCH_TURNS] = {{1, 2, 1}, {0, 1, 0, 2}, {2, 1, 2, 0, 2}};
    return reply[leg][turn];
}
int watchLimit(int leg) {
    return watchTurns(leg) - 1;
}
int cartGuard(const Game *g) {
    return 21 + guardWindow(&g->p, !g->opt.mode);
}
int cartStride(const Save *p) {
    if (p->weapon == SWORD && swordGrip(p) == HEAVY_GRIP)
        return 11;
    if (p->outfit == FEATHER_MAIL || (p->weapon == SWORD && swordGrip(p) == QUICK_GRIP))
        return 6;
    return 8;
}
bool showSweep(const Game *g) {
    const Save *p = &g->p;
    return !g->escort.leg || cuffHand(p->school) == BRIGHT_HAND ||
        (p->weapon == BOW && fireflyBow(p)) || sleeveGlow(p);
}
static void beat(Game *g, int phase, int length) {
    Escort *e = &g->escort;
    e->phase = phase;
    e->age = 0;
    e->length = length;
}
static void approach(Game *g) {
    Escort *e = &g->escort;
    e->side = heavySide(e->leg, e->turn);
    e->caught = e->propped = false;
    e->strike = e->frosted = e->trick = 0;
    beat(g, APPROACH_CART, 66 - 8 * e->leg + (!g->opt.mode ? 27 : 0));
    g->sound = TONE_LOW;
}
void loadSupper(Game *g) {
    Escort *e = &g->escort;
    *e = (Escort){.mode = CART_WALK, .armed = e->armed, .leg = e->leg,
                  .choice = e->armed, .from = 1, .lane = 1,
                  .relief = {.together = e->relief.together && (g->p.convoy & DRIVER_CUP)}};
    if (e->armed)
        approach(g);
}
bool cartReady(const Save *p, int skill) {
    return (unsigned)skill < SKILL_COUNT && (p->convoy & (CART_SKILL << skill));
}

bool boatWindow(const Game *g, int skill) {
    const Escort *e = &g->escort;
    if (!cartReady(&g->p, skill) || (e->spent & (1u << skill)))
        return false;
    if (!e->armed)
        return skill == cartHand(g) && !e->moving;
    bool here = e->lane == e->side && !e->moving;
    switch (skill) {
    case BLADES: return e->phase == SWEEP_STEP && here && !e->strike;
    case ARCHERY: return e->phase == REPLY_STEP && !e->strike;
    case SORCERY: return e->phase == FALSE_STEP;
    case DEFENSE: return e->phase == LOWER_OAR && here;
    case EXPLORING: return e->phase == SWEEP_STEP && !here;
    case CRAFT: return e->phase == REPLY_STEP && !e->caught && !e->strike;
    }
    return false;
}
static void reply(Game *g) {
    Escort *e = &g->escort;
    e->strike = 1;
    ++e->connects;
    e->swing = 22;
    cartNote(g, CART_COUNTER);
    g->sound = STEEL;
}
static void playBoat(Game *g) {
    Escort *e = &g->escort;
    int skill = watchSkill(&g->p, e->active);
    if (!boatWindow(g, skill)) {
        cartNote(g, skill >= 0 && (e->spent & (1u << skill)) ? CART_USED : CART_NO_MATCH);
        return;
    }
    e->spent |= 1u << skill;
    e->trick = skill + 1;
    cartNote(g, CART_WORKED);
    g->sound = CHIME;
    switch (skill) {
    case BLADES:
    case ARCHERY:
        reply(g);
        break;
    case SORCERY:
        e->frosted = handLearned(g->p.school, ICE_HAND) ? 54 : 35;
        g->sound = FROST_SOUND;
        break;
    case DEFENSE:
        e->propped = true;
        break;
    case EXPLORING:
        e->from = e->lane;
        e->lane = e->side;
        e->moving = 4;
        break;
    case CRAFT:
        // Hold it down, then get to the post and land the reply.
        e->caught = true;
        e->length += 64;
        g->sound = TONGS;
        break;
    }
}
static void spill(Game *g, int why) {
    ++g->escort.hurts;
    g->escort.sting = 23;
    cartNote(g, why);
    g->sound = SPLASH;
}

static void nextBeat(Game *g) {
    Escort *e = &g->escort;
    const Save *p = &g->p;
    int extra = !g->opt.mode ? 19 : 0;
    bool here = e->lane == e->side && !e->moving;
    switch (e->phase) {
    case APPROACH_CART:
        beat(g, LOWER_OAR, 33 - 4 * e->leg + extra / 2);
        g->sound = DOWNSTROKE;
        break;
    case LOWER_OAR:
        if (e->propped || (here && e->guard > 0 && e->guard <= cartGuard(g))) {
            cartNote(g, CART_GUARD);
            g->sound = STEEL;
        } else if (here && !e->rooted && cuffHand(p->school) == GREEN_HAND) {
            e->rooted = true;
            cartNote(g, CART_ROOT);
            g->sound = MAGIC;
        } else
            spill(g, !here ? CART_WRONG : e->guard ? CART_EARLY : CART_LATE);
        // A visible shoulder drops on the unused post. Glow keeps the
        // true destination lit even while the shaft is pointing away.
        e->side = e->leg ? 3 - e->side - sweepSide(e->leg, e->turn) : sweepSide(e->leg, e->turn);
        beat(g, FALSE_STEP, 27 + (e->turn * 7 % 13));
        break;
    case FALSE_STEP:
        e->side = sweepSide(e->leg, e->turn);
        beat(g, SWEEP_STEP, 54 - 9 * e->leg + extra + e->frosted);
        g->sound = SWEEP;
        break;
    case SWEEP_STEP:
        e->caught = e->strike || (here && !e->guard);
        if (!e->caught)
            cartNote(g, !here ? CART_SLIP : CART_RELEASE);
        beat(g, REPLY_STEP, 42 - 6 * e->leg + extra + e->frosted +
             (cuffHand(p->school) == ICE_HAND ? 21 : 0));
        if (e->caught && !e->strike)
            g->sound = TONE_HIGH;
        break;
    case REPLY_STEP:
        if (!e->strike)
            spill(g, e->caught ? CART_LATE : CART_SLIP);
        beat(g, SALUTE_STEP, 28);
        break;
    case SALUTE_STEP:
        if (++e->turn >= watchTurns(e->leg)) {
            if (e->connects < watchLimit(e->leg))
                cartNote(g, CART_NEEDED);
            landSupper(g, e->connects >= watchLimit(e->leg));
        } else {
            approach(g);
            if (e->hurts < 3)
                meetRelief(g);
        }
        break;
    }
    if (e->hurts >= 3)
        landSupper(g, false);
}
void steerCart(Game *g, Cmd c) {
    Escort *e = &g->escort;
    if (!e->armed) {
        underCover(g, c.hit);
        return;
    }
    if (e->moving)
        --e->moving;
    if (e->swing)
        --e->swing;
    if (e->sting)
        --e->sting;
    if (e->press)
        --e->press;
    if (c.held & L) {
        if (e->guard <= cartGuard(g))
            ++e->guard;
    } else
        e->guard = 0;
    int dir = !!(c.hit & RIGHT) - !!(c.hit & LEFT);
    if (dir && !e->moving && !e->guard && !e->swing &&
        (unsigned)(e->lane + dir) < 3) {
        e->from = e->lane;
        e->lane += dir;
        e->moving = cartStride(&g->p);
    }
    if ((c.hit & R) && watchSkill(&g->p, 1) >= 0)
        e->active ^= 1;
    else if (c.hit & Y)
        playBoat(g);
    else if ((c.hit & X) && !e->strike && !e->press) {
        if (e->phase == REPLY_STEP && e->caught && e->lane == e->side && !e->moving && !e->guard)
            reply(g);
        else {
            e->press = 15;
            cartNote(g, e->guard ? CART_RELEASE : e->phase == REPLY_STEP ? CART_SLIP : CART_EARLY);
            g->sound = WOOD_LOW;
        }
    }
    if (++e->age >= e->length)
        nextBeat(g);
}
