#include "game.h"
#include <stdlib.h>

// The cooper's demonstration ring wants a whole wheel. Each charge takes
// it past the traveler to a post. Only the raised post knocks a pin loose.
// Its return can still hurt. The three wooden tokens belong to this bout.
static void phase(IronHoop *r, int state, int duration) {
    r->phase = state;
    r->span = duration;
    r->tick = 0;
}
static void signalHoop(IronHoop *r, int message, int ticks) {
    r->message = message;
    r->show = ticks;
}
static void gather(IronHoop *r) {
    static const int peg[] = {1, 0, 2, 1, 2, 0};
    r->post = peg[r->round];
    r->round = (r->round + 1) % COUNT(peg);
    r->braced = false;
    r->z = 0;
    r->aimed = r->lane;
    phase(r, IRON_GATHER, r->pins * 12 + 52);
}
void rollHoop(Game *g, bool rack) {
    g->haul = (Haul){.mode = HURTLING};
    IronHoop *r = &g->haul.iron;
    r->rack = rack;
    r->lane = 1;
    r->hearts = g->opt.mode ? 3 : 5;
    r->pins = 3;
    gather(r);
    g->sound = BELL_DROP;
}
const char *hoopCue(const IronHoop *r) {
    static const char *const words[] = {
        "Line up with the raised post",
        "It's aiming here! Step across",
        "Post hit! Watch the rebound",
        "Brace held. Let it return",
        "Ouch! Step out after the lock",
        "Good hit! Find the next post",
        "It missed the post. Try again",
        "Wait for the open pin",
        "Move to the pin's lane",
        "Too late. Draw it back",
        "Pin out! X to strike",
        "Clean block! The pin stays out"
    };
    if (r->rack) {
        if (r->phase == IRON_AIM)
            return "Step off LOCKED. Watch BOUNCE";
        if (r->phase == IRON_RETURN && !r->braced && !r->hurt)
            return "Dodge the bounce or tap L1 as it hits";
        if (r->phase == IRON_OPEN && r->braced && r->show && r->message == RING_BRACE)
            return "Turned aside! X by the rack";
        if (!r->show && r->phase == IRON_GATHER)
            return "Lure it to the rack. Watch the arrow";
    }
    if (r->show)
        return words[r->message];
    switch (r->phase) {
    case IRON_GATHER: return words[RING_PLACE];
    case IRON_AIM: return words[RING_KEY];
    case IRON_RUN: return "Let the hoop pass";
    case IRON_RETURN: return "Stay clear on the way back";
    case IRON_OPEN: return words[RING_OPEN];
    default: return "Watch for the next post";
    }
}

static void feet(Game *g, Cmd c) {
    IronHoop *r = &g->haul.iron;
    if (r->show)
        r->show--;
    if (r->hurt)
        r->hurt--;
    if (r->step)
        r->step--;
    if (r->swing)
        r->swing--;
    if (r->cooldown)
        r->cooldown--;
    int d = c.x > .5f ? 1 : c.x < -.5f ? -1 : 0;
    if ((c.held | c.hit) & (LEFT | RIGHT))
        d = !!((c.held | c.hit) & RIGHT) - !!((c.held | c.hit) & LEFT);
    if (!r->step && !r->swing && !r->hurt &&
        ((d && d != r->command) || (c.hit & (LEFT | RIGHT | B)))) {
        if (!d && (c.hit & B))
            d = r->lane == 2 ? -1 : 1;
        if (r->lane + d >= 0 && r->lane + d <= 2 && d) {
            r->from = r->lane;
            r->lane += d;
            r->step = 12;
            g->sound = WHIRL;
        }
    }
    r->command = d;
    if ((c.held & L) && !r->swing && !r->step && !r->hurt) {
        if (r->guard < 90)
            r->guard++;
    } else
        r->guard = 0;
}

static void brush(Game *g, bool back) {
    IronHoop *r = &g->haul.iron;
    if (r->hurt || r->step || r->aimed != r->lane)
        return;
    if (r->guard && r->guard <= parryWindow(g)) {
        r->braced = back;
        signalHoop(r, RING_BRACE, 32);
        g->sound = BELL;
    } else if (r->guard && !back) {
        signalHoop(r, RING_BLOCK, 28);
        g->sound = STEEL;
    } else {
        r->hearts--;
        r->hurt = 40;
        g->sound = HURT;
        signalHoop(r, RING_BOOM, 42);
    }
}

static void hitPin(Game *g) {
    IronHoop *r = &g->haul.iron;
    const Save *p = &g->p;
    int arm = p->weapon;
    r->swing = arm == MAUL ? 21 : 13;
    r->cooldown = arm == SWORD ? yardDelay(swordGrip(p)) : arm == BOW ? 39 :
                  arm == STAFF ? 33 : arm == MAUL ? 36 : 22;
    if (r->phase != IRON_OPEN) {
        signalHoop(r, RING_EARLY, 20);
        g->sound = STEEL;
        return;
    }
    // Shoot across a lane. A mallet catches the next pin too if brought
    // round while the hoop is still spinning. A loaned stick works fine.
    int gap = abs(r->lane - r->aimed);
    bool distant = arm == BOW || arm == STAFF;
    if (gap && !(gap == 1 && (distant || (arm == MAUL && r->tick < 25)))) {
        signalHoop(r, RING_REACH, 21);
        g->sound = SWEEP;
        return;
    }
    r->pins--;
    g->sound = arm == BOW ? LOOSE : arm == STAFF ? MAGIC : TONGS;
    signalHoop(r, RING_OVER, 30);
    phase(r, IRON_SHORT, 33);
}

bool hoopStep(Game *g, Cmd c) {
    IronHoop *r = &g->haul.iron;
    feet(g, c);
    if ((c.hit & X) && !r->step && !r->cooldown && !r->guard && !r->hurt)
        hitPin(g);
    if (!r->pins)
        return true;
    ++r->tick;
    float t = (float)r->tick / r->span;
    switch (r->phase) {
    case IRON_GATHER:
        r->aimed = r->lane;
        if (r->tick == r->span) {
            g->sound = WEIGHT;
            r->show = 0;
            phase(r, IRON_AIM, 14 + r->pins * 5);
        }
        break;
    case IRON_AIM:
        if (r->tick == r->span) {
            g->sound = WHIRL;
            phase(r, IRON_RUN, 30 + r->pins * 6);
        }
        break;
    case IRON_RUN:
        r->z = t;
        if (r->tick == r->span * 2 / 3)
            brush(g, false);
        if (r->tick == r->span) {
            if (r->post == r->aimed) {
                phase(r, IRON_RETURN, 33);
                if (!r->hurt)
                    signalHoop(r, RING_CAUGHT, 23);
                g->sound = DOWNSTROKE;
            } else {
                signalHoop(r, RING_SLIP, 42);
                phase(r, IRON_SHORT, 29);
            }
        }
        break;
    case IRON_RETURN:
        // At the rack, swing across a lane before crossing the traveler.
        // A well timed brace throws it back and holds the pin for longer.
        if (r->rack && r->tick == 16)
            r->aimed = rackLane(r);
        r->z = 1 - t * .54f;
        if (r->tick == 20)
            brush(g, true);
        if (r->tick == r->span) {
            if (r->rack && r->braced)
                r->aimed = r->post;
            phase(r, IRON_OPEN, (g->opt.mode ? 47 : 72) + 6 * r->pins + (r->braced ? 18 : 0));
            g->sound = CHIME;
        }
        break;
    case IRON_OPEN:
        if (r->tick == r->span) {
            signalHoop(r, RING_EMPTY, 34);
            phase(r, IRON_SHORT, 22);
        }
        break;
    case IRON_SHORT:
        if (r->tick == r->span)
            gather(r);
        break;
    }
    return !r->hearts;
}
