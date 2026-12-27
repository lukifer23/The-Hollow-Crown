#include "game.h"

// One hunts the stove, the other hunts the guard. The first has a metal
// breastplate. The second goes high, over a guard, and commits to the last
// warm footprint it saw. Both tell you where, then when. No health bar.
enum {
    HOT_LEFT,
    HOT_RIGHT,
    PALE_MARK,
    BARE_PLATE,
    NO_NEEDLE,
    DOWN_SIGHT,
    WRONG_SIDE,
    LEAP_BACK,
    GOOD_CATCH,
    WET_PACK,
    LATE_STEP,
    GOT_ONE,
    NEW_FLAME,
    COLD_JAWS,
    SHOW_JAWS,
    HIDE_FLAME,
    NOT_YET,
    REST_FINGERS,
    BRAMBLE,
    ON_BARK
};
static const char *const cries[] = {"Catch the low one at the left fire.",
                                    "Catch the low one at the right fire.",
                                    "White forks! Leave the tracks.",
                                    "Plate open. Strike now!",
                                    "Draw to the chime, then release.",
                                    "Closer to the low one.",
                                    "Watch the other pot!",
                                    "Step clear of the white forks!",
                                    "Caught! Now leave the tracks.",
                                    "A hot coal lost. Guard the fire.",
                                    "Claws on the bag. Move off the forks.",
                                    "Both clear. The next shutter!",
                                    "Wind turns. Follow the flame.",
                                    "Frost slows the low leap.",
                                    "Glow parts the breastplate.",
                                    "A root catch at your feet.",
                                    "Learn that hand first.",
                                    "Let your hand rest.",
                                    "Briars caught the low one.",
                                    "Sasha heard the change!"};

const char *packAdvice(const Game *g) {
    const GreyHold *h = &g->grey.hold;
    return h->fade ? cries[h->advice] : NULL;
}

static void warn(Game *g, int message, int sound) {
    GreyHold *h = &g->grey.hold;
    h->advice = message;
    h->fade = 76;
    g->sound = sound;
}

int hotMarten(const GreyHold *h) {
    return h->stage == 1;
}

static void split(Game *g) {
    GreyHold *h = &g->grey.hold;
    int low = hotMarten(h);
    h->age = h->rest = 0;
    for (int i = 0; i < 2; ++i) {
        Marten *m = h->pair + i;
        bool high = i != low;
        m->fromX = m->x;
        m->fromZ = m->z;
        m->tick = 0;
        m->action = MARTEN_CIRCLE;
        m->turned = false;
        m->warning = (h->stage == 2 ? 100
                      : h->stage    ? 80
                                    : 103) +
                     (high ? 58 : 0) + (g->opt.mode ? 0 : 33);
        m->toX = high ? h->x : low ? 1.74f : -1.74f;
        m->toZ = high ? h->z : -2.45f;
    }
    warn(g, low ? HOT_RIGHT : HOT_LEFT, BELL_DROP);
}

void packBegin(Game *g) {
    greyPage(g, GREY_RUN);
    GreyHold *h = &g->grey.hold;
    *h = (GreyHold){.z = -1.79f,
                    .lives = g->opt.mode ? 3 : 4,
                    .pair = {{.x = -4.66f, .z = 2.88f}, {.x = 4.66f, .z = 2.88f}}};
    split(g);
}

static void tick(int *p) {
    if (*p > 0)
        --*p;
}

static void charm(Game *g, int which, bool bound) {
    GreyHold *h = &g->grey.hold;
    unsigned known = g->p.school;
    if (!handLearned(known, which)) {
        if (!bound)
            warn(g, NOT_YET, WOOD_LOW);
        return;
    }
    if (bound)
        h->ward = CUFF_DELAY;
    else {
        if (h->cool) {
            warn(g, REST_FINGERS, WOOD_LOW);
            return;
        }
        h->cool = g->p.weapon == STAFF ? 146 : 218;
        h->cast = 14;
    }
    h->school = which;
    if (which == ICE_HAND) {
        h->frost = known & LONG_FROST ? 330 : 211;
        warn(g, COLD_JAWS, FROST_SOUND);
    } else if (which == BRIGHT_HAND) {
        h->glow = known & BRIEF_GLOW ? 256 : 152;
        warn(g, SHOW_JAWS, MAGIC);
    } else {
        h->root = known & ROOT_REACH ? 356 : 222;
        h->rootX = h->x;
        h->rootZ = h->z;
        warn(g, HIDE_FLAME, RUSTLE);
    }
}

static void feet(Game *g, Cmd c) {
    GreyHold *h = &g->grey.hold;
    tick(&h->fade);
    tick(&h->stun);
    tick(&h->delay);
    tick(&h->lash);
    tick(&h->dodge);
    tick(&h->cool);
    tick(&h->ward);
    tick(&h->spark);
    tick(&h->cast);
    tick(&h->frost);
    tick(&h->glow);
    tick(&h->root);
    tick(&h->helper);
    tick(&h->bow);
    float x = c.x, z = c.z;
    if (c.held & (UP | DOWN | LEFT | RIGHT)) {
        x = !!(c.held & RIGHT) - !!(c.held & LEFT);
        z = !!(c.held & UP) - !!(c.held & DOWN);
    }
    float n = dist(x, z);
    if (n < .145f)
        x = z = 0;
    else if (n > 1) {
        x /= n;
        z /= n;
    }
    if ((c.hit & B) && !(h->stun || h->cast || h->delay)) {
        h->dodge = 14;
        h->delay = 34;
        h->draw = 0;
        h->dx = n < .145f ? (h->x > 0 ? -.188f : .188f) : x * .205f;
        h->dz = z * .205f;
        g->sound = WHIRL;
    }
    if ((c.held & L) && !(h->dodge || h->stun || h->lash || h->cast)) {
        if (h->guard < 240)
            ++h->guard;
        h->draw = 0;
    } else
        h->guard = 0;
    float rate = h->stun ? 0 : h->lash ? .029f : h->guard || h->draw ? .051f : .097f;
    float a = h->x, b = h->z;
    h->x = clamp(a + (h->dodge ? h->dx : x * rate), -5.5f, 5.5f);
    h->z = clamp(b + (h->dodge ? h->dz : z * rate), -3.72f, 3.86f);
    h->pace = dist(h->x - a, h->z - b);
    h->stride = fmodf(h->stride + h->pace, 160);
    Marten *low = h->pair + hotMarten(h);
    if (h->lash || h->guard || h->draw)
        h->heading = atan2f(low->x - h->x, low->z - h->z);
    else if (n >= .145f)
        h->heading = atan2f(x, z);
}

static void turnAside(Game *g, Marten *m, bool block) {
    GreyHold *h = &g->grey.hold;
    m->action = MARTEN_LAND;
    m->tick = 0;
    m->turned = true;
    h->spark = 21;
    h->guard = 0;
    warn(g, GOOD_CATCH, STEEL);
    if (block) {
        int hand = cuffHand(g->p.school);
        if (hand >= 0 && !h->ward)
            charm(g, hand, true);
    }
}

static void reach(Game *g, Cmd c) {
    GreyHold *h = &g->grey.hold;
    const Save *p = &g->p;
    if (h->stun || h->dodge || h->guard || h->cast || h->delay)
        return;
    if (c.hit & (A | Y | R)) {
        h->draw = 0;
        charm(g, c.hit & A ? ICE_HAND : c.hit & Y ? BRIGHT_HAND : GREEN_HAND, false);
        return;
    }
    int w = p->weapon;
    if (w == BOW) {
        int full = pullTime(bowLimb(p));
        if (c.held & X) {
            if (h->draw < 120)
                ++h->draw;
            if (h->draw == full)
                g->sound = WOOD_HIGH;
            return;
        }
        int draw = h->draw;
        h->draw = 0;
        if (!draw)
            return;
        if (draw < full) {
            warn(g, NO_NEEDLE, WOOD_LOW);
            return;
        }
        h->bow = 12;
    } else if (!(c.hit & X))
        return;
    h->delay = w ? weaponDelay(p, w) : 24;
    h->lash = w == MAUL ? 24 : w == BOW ? 11 : 16;
    int id = hotMarten(h);
    Marten *m = h->pair + id;
    h->target = id;
    h->heading = atan2f(m->x - h->x, m->z - h->z);
    if (m->action == MARTEN_LAND)
        return;
    if (dist(m->x - h->x, m->z - h->z) > turnReach(p)) {
        warn(g, DOWN_SIGHT, WHIRL);
        return;
    }
    if (m->action == MARTEN_LEAP ||
        (m->action == MARTEN_CROUCH && (h->glow || (w == MAUL && m->warning - m->tick <= 26))))
        turnAside(g, m, false);
    else
        warn(g, WRONG_SIDE, WOOD_LOW);
}

static void circle(GreyHold *h, Marten *m, int id) {
    float u = ++m->tick / 62.f, side = id ? 1.f : -1.f;
    m->x = m->fromX + (side * 3.94f - m->fromX) * u + side * .61f * sinf(PI * u);
    m->z = m->fromZ + (3.12f - m->fromZ) * u;
    m->face = atan2f(m->toX - m->x, m->toZ - m->z);
    if (m->tick == 62) {
        m->tick = 0;
        m->action = MARTEN_CROUCH;
        // A sidewind on the last shutter. Only the low runner changes
        // target, with another full second for the guard to cross.
        if (h->stage == 2 && !id)
            m->toX = -1.74f;
    }
}

static void sight(Game *g, Marten *m, bool high) {
    GreyHold *h = &g->grey.hold;
    ++m->tick;
    int left = m->warning - m->tick;
    if (high) {
        if (left >= 30) {
            m->toX = h->x;
            m->toZ = h->z;
        }
        if (left == 30)
            warn(g, PALE_MARK, TONE_HIGH);
    } else {
        if (h->stage == 2 && m->tick == 33) {
            m->toX = 1.74f;
            if (g->p.pets & WALKIES) {
                h->helper = 73;
                warn(g, ON_BARK, SHEPHERD_CALL);
            } else
                warn(g, NEW_FLAME, RUSTLE);
        }
        if (left == 26)
            g->sound = WOOD_HIGH;
    }
    m->face = atan2f(m->toX - m->x, m->toZ - m->z);
    if (!left) {
        m->action = MARTEN_LEAP;
        m->fromX = m->x;
        m->fromZ = m->z;
        m->tick = 0;
        warn(g, high ? LEAP_BACK : BARE_PLATE, high ? SWEEP : ROAR);
    }
}

static void leap(Game *g, Marten *m, bool high) {
    GreyHold *h = &g->grey.hold;
    int end = high ? 58 : 80;
    m->tick += !high && h->frost ? 1 : 2;
    float u = clamp((float)m->tick / end, 0, 1);
    m->x = m->fromX + (m->toX - m->fromX) * u;
    m->z = m->fromZ + (m->toZ - m->fromZ) * u;
    float gap = dist(h->x - m->x, h->z - m->z);
    if (!high) {
        if (gap < 1.17f && h->guard && h->guard <= woodWindow(g)) {
            turnAside(g, m, true);
            return;
        }
        if (h->root && dist(m->x - h->rootX, m->z - h->rootZ) < 1.37f) {
            h->root = 0;
            turnAside(g, m, false);
            warn(g, BRAMBLE, RUSTLE);
            return;
        }
    }
    if (m->tick < end)
        return;
    m->tick = 0;
    m->action = MARTEN_LAND;
    m->turned = high && (gap > 1.41f || h->dodge);
    if (!m->turned) {
        h->stained = true;
        if (high) {
            h->stun = 18;
            h->draw = 0;
        }
        warn(g, high ? LATE_STEP : WET_PACK, WOOD_LOW);
    }
}

void packStep(Game *g, Cmd c) {
    GreyHold *h = &g->grey.hold;
    if (c.hit & (START | SELECT)) {
        greyPage(g, GREY_PAUSE);
        return;
    }
    ++h->age;
    feet(g, c);
    reach(g, c);
    if (h->rest) {
        if (!--h->rest)
            split(g);
        return;
    }
    for (int i = 0; i < 2; ++i) {
        Marten *m = h->pair + i;
        if (m->action == MARTEN_CIRCLE)
            circle(h, m, i);
        else if (m->action == MARTEN_CROUCH)
            sight(g, m, i != hotMarten(h));
        else if (m->action == MARTEN_LEAP)
            leap(g, m, i != hotMarten(h));
        else
            ++m->tick;
    }
    if (h->pair[0].action != MARTEN_LAND || h->pair[1].action != MARTEN_LAND)
        return;
    if (h->pair[0].turned && h->pair[1].turned) {
        if (++h->stage == 3) {
            packWon(g, true);
            return;
        }
        warn(g, GOT_ONE, CHIME);
    } else if (!--h->lives) {
        greyPage(g, GREY_LOST);
        return;
    }
    h->rest = g->opt.mode ? 64 : 88;
}
