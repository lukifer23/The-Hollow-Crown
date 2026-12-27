#include "game.h"

// The same lines drive both the swinging bell shadows and their hits.
// Spend the first beat crossing them. Stop the exposed clapper on the
// second. His answering strike has to be caught on the third.
const char *drumMessage(const Tambour *d) {
    static const char *const lines[] = {"",
                                        "A hit! Slip past the shadow.",
                                        "Raised too soon. Wait for the ring.",
                                        "Watch the arm. Strike when it opens.",
                                        "Closer to the brass pad.",
                                        "The bell is moving. Try the next pass.",
                                        "Caught the swing!",
                                        "An answering note!",
                                        "Learn that hand at Osier.",
                                        "Give your hands a moment.",
                                        "Hold X until the bow bends.",
                                        "The roots caught it!",
                                        "The cuff sang!",
                                        "The flood has stopped.",
                                        "The pad shines wider.",
                                        "Roots can catch one swing.",
                                        "Sasha saw the arm move!",
                                        "Slip knot! Strike on landing."};
    if (d->text && d->advice == PUP_WARN)
        return drumSide(d) > 0 ? "Sasha points right. Watch for the pad!"
                               : "Sasha points left. Watch for the pad!";
    return d->text ? lines[d->advice] : "";
}
static void message(Game *g, int what, int sound) {
    g->drum.advice = what;
    g->drum.text = 72;
    g->sound = sound;
}
static void beat(Tambour *d, int state, int length) {
    d->beat = 0;
    d->step = state;
    d->length = length;
}
int drumSide(const Tambour *d) {
    return ((d->round + d->cycle) & 1) ? 1 : -1;
}
float drumPlateZ(const Tambour *d) {
    return d->round == 1 ? -.36f : 2.13f;
}
float bellLane(const Tambour *d, int hand) {
    if (!d->round)
        return -.4f;
    return (hand ? 1.f : -1.f) * (d->round == 2 ? .8f + 1.24f * fabsf(bellSweep(d)) / 7.f : 1.84f);
}
float bellSweep(const Tambour *d) {
    float t = d->step == DRUM_LOOK ? 0 : d->step == DRUM_SWEEP ? (float)d->beat / d->length : 1;
    return -7.f * cosf(PI * t) * drumSide(d);
}
float bellX(const Tambour *d, int hand) {
    return hand ? -bellSweep(d) : bellSweep(d);
}
// The flood reverses halfway through the last approach. Rubber soles
// grip the wet boards. They also take longer to lift from dry wood.
float drumFlow(const Tambour *d) {
    if (!d->round || d->frost || (d->step != DRUM_SWEEP && d->step != DRUM_REACH))
        return 0;
    int dir = drumSide(d);
    if (d->round == 2 && d->step == DRUM_REACH && d->beat < d->length / 2)
        dir = -dir;
    return -(d->round == 1 ? .036f : .049f) * dir;
}
float drumReach(const Save *p, const Tambour *d) {
    float reach = p->weapon == MAUL    ? 2.42f
                  : p->weapon == STAFF ? 3.18f
                  : p->weapon == BOW   ? 5.8f + .2f * stringExtra(bowLimb(p))
                                       : 1.94f;
    return reach + (d->glow ? 1.55f : 0) - (p->sundrift & LENS_FITTED ? .36f : 0);
}
int echoWindow(const Game *g) {
    // A long catch can cover the whole answering note. It cannot
    // start during the previous lift, or extend past the gauge.
    int window = parryWindow(g) + (g->p.sundrift & LENS_FITTED ? 4 : 0) + (g->drum.glow ? 6 : 0) + (g->drum.frost ? 8 : 0);
    return g->drum.step == DRUM_ECHO && window > g->drum.length ? g->drum.length : window;
}
static void beginTurn(Game *g) {
    Tambour *d = &g->drum;
    d->guarded = false;
    d->guard = d->draw = 0;
    beat(d, DRUM_LOOK, 112 - d->round * 13 + (g->opt.mode ? 0 : 32));
    g->sound = BELL_DROP;
}
void drumStart(Game *g) {
    g->drum = (Tambour){.z = -3.5f, .lives = g->opt.mode ? 3 : 5};
    rainPage(g, RAIN_MARCH);
    beginTurn(g);
}
static void decline(int *v) {
    if (*v > 0)
        --*v;
}
static void walkFloor(Game *g, Cmd c) {
    Tambour *d = &g->drum;
    decline(&d->delay);
    decline(&d->stun);
    decline(&d->safe);
    decline(&d->swung);
    decline(&d->dodge);
    decline(&d->bolt);
    decline(&d->cool);
    decline(&d->cast);
    decline(&d->roots);
    decline(&d->glow);
    decline(&d->frost);
    decline(&d->text);
    decline(&d->lash);
    decline(&d->parry);
    decline(&d->assist);
    float x = c.x, z = c.z;
    if (c.held & (RIGHT | LEFT | UP | DOWN)) {
        x = !!(c.held & RIGHT) - !!(c.held & LEFT);
        z = !!(c.held & UP) - !!(c.held & DOWN);
    }
    float r = dist(x, z);
    if (r < .145f)
        x = z = 0;
    if (r > 1) {
        x /= r;
        z /= r;
    }
    if ((c.hit & B) && !d->dodge && !d->delay && !d->stun && !d->cast) {
        d->dx = .207f * x;
        d->dz = .207f * (r < .145f ? -1 : z);
        d->dodge = 17;
        d->delay = 38;
        // A bare sole rides the current. A diagonal dodge counts when it
        // points downriver, but a stationary roll and a dodge on ice do not.
        if ((g->p.tallrain & (SLIP_KNOT | SHOES_ON)) == SLIP_KNOT && x * drumFlow(d) > .012f) {
            d->delay = d->dodge;
            message(g, SKIMMED, WHIRL);
        }
        d->draw = 0;
        g->sound = WHIRL;
    }
    bool guard = (c.held & L) && !(d->dodge || d->stun || d->swung || d->cast);
    d->guard = guard ? (d->guard < 240 ? d->guard + 1 : 240) : 0;
    if (d->guard)
        d->draw = 0;
    float rate = d->stun ? .012f : d->guard ? .049f : d->swung || d->draw ? .033f : .096f;
    float flow = drumFlow(d);
    if (g->p.tallrain & SHOES_ON) {
        if (flow)
            flow *= .19f;
        else
            rate *= .79f;
    }
    if ((g->p.tallrain & FAST_KNOT) && flow && d->guard)
        rate = flow = 0;
    float dx = d->dodge ? d->dx : x * rate, dz = d->dodge ? d->dz : z * rate;
    d->x = clamp(d->x + dx + flow, -5.87f, 5.87f);
    d->z = clamp(d->z + dz, -4.24f, 3.65f);
    d->face = atan2f(3.18f * drumSide(d) - d->x, drumPlateZ(d) - d->z);
    float pace = dist(dx, dz);
    d->stride = fmodf(d->stride + pace * 1.76f, 2 * PI);
    d->pace += .28f * (pace - d->pace);
    if (pace > .01f)
        d->heading = atan2f(dx, dz);
    d->phase = (d->phase + 1) % 36000;
}
static void ringSpell(Game *g, int hand, bool cuff) {
    Tambour *d = &g->drum;
    unsigned k = g->p.school;
    if (!handLearned(k, hand)) {
        message(g, LEARN_FIRST, WOOD_LOW);
        return;
    }
    if (!cuff && d->cool) {
        message(g, TOO_SOON, WOOD_LOW);
        return;
    }
    if (!cuff) {
        d->cool = g->p.weapon == STAFF ? 150 : 225;
        d->cast = 15;
    } else
        d->assist = CUFF_DELAY;
    if (hand == ICE_HAND)
        d->frost = k & LONG_FROST ? 245 : 160;
    if (hand == BRIGHT_HAND)
        d->glow = k & BRIEF_GLOW ? 176 : 123;
    if (hand == GREEN_HAND)
        d->roots = k & ROOT_REACH ? 260 : 184;
    message(g, cuff ? CUFF_CAUGHT : ICE_DOWN + hand,
            hand == ICE_HAND     ? FROST_SOUND
            : hand == GREEN_HAND ? RUSTLE
                                 : MAGIC);
}
static void wound(Game *g) {
    Tambour *d = &g->drum;
    d->hits++;
    d->stun = 21;
    d->safe = 59;
    d->guard = d->draw = 0;
    message(g, LOST_FOOT, HURT);
    if (!--d->lives) {
        rainPage(g, RAIN_KNOCKED);
        g->sound = WOOD_LOW;
    }
}
static void swing(Game *g) {
    Tambour *d = &g->drum;
    if (d->safe || d->dodge)
        return;
    for (int i = 0; i < 1 + (d->round != 0); i++) {
        if (dist(d->x - bellX(d, i), d->z - bellLane(d, i)) > 1.17f)
            continue;
        if (d->roots) {
            d->roots = 0;
            d->safe = 34;
            message(g, VINE_HELD, RUSTLE);
        } else if (d->guard && d->guard <= echoWindow(g)) {
            d->safe = 36;
            d->parry = 18;
            message(g, SHIELD_HELD, STEEL);
            int hand = cuffHand(g->p.school);
            if (hand >= 0 && !d->assist)
                ringSpell(g, hand, true);
        } else
            wound(g);
        return;
    }
}
static void interrupt(Game *g, Cmd c) {
    Tambour *d = &g->drum;
    if (d->delay || d->dodge || d->stun || d->guard || d->cast)
        return;
    if (c.hit & (A | Y | R)) {
        d->draw = 0;
        ringSpell(g, c.hit & A ? ICE_HAND : c.hit & Y ? BRIGHT_HAND : GREEN_HAND, false);
        return;
    }
    int weapon = g->p.weapon;
    if (weapon == BOW) {
        if (c.held & X) {
            if (d->draw < 100)
                d->draw++;
            if (d->draw == pullTime(bowLimb(&g->p)))
                g->sound = WOOD_HIGH;
            return;
        }
        if (!d->draw)
            return;
        int draw = d->draw;
        d->draw = 0;
        if (draw < pullTime(bowLimb(&g->p))) {
            message(g, HOLD_STRING, WOOD_LOW);
            return;
        }
        d->bolt = 13;
    } else if (!(c.hit & X))
        return;
    d->swung = weapon == MAUL ? 26 : weapon == BOW ? 12 : 16;
    d->delay = weapon ? weaponDelay(&g->p, weapon) : 26;
    if (d->step != DRUM_REACH) {
        message(g, WAIT_FOR_BRASS, WHIRL);
        return;
    }
    float dx = 3.18f * drumSide(d) - d->x, dz = drumPlateZ(d) - d->z;
    if (dist(dx, dz) > drumReach(&g->p, d)) {
        message(g, MISSED_BRASS, WHIRL);
        return;
    }
    d->text = 0;
    d->lash = 18;
    // A maul can hold the arm up longer but takes time to recover.
    beat(d, DRUM_LIFT, 57 - 10 * d->round + (weapon == MAUL ? 24 : 0) + (g->opt.mode ? 0 : 25));
    g->sound = STEEL;
}
static void reset(Game *g) {
    Tambour *d = &g->drum;
    d->miss = 1;
    beat(d, DRUM_RESET, 77);
}
static void answer(Game *g) {
    Tambour *d = &g->drum;
    if (d->guard && d->guard <= echoWindow(g)) {
        d->parry = 23;
        d->guarded = true;
        d->caught++;
        message(g, BELL_CAUGHT, TRUE_NOTE);
        int hand = cuffHand(g->p.school);
        if (hand >= 0 && !d->assist)
            ringSpell(g, hand, true);
        beat(d, DRUM_LAND, 65);
    } else {
        if (d->guard)
            message(g, TOO_EARLY, WOOD_LOW);
        else if (d->dodge || d->safe)
            message(g, NIPPED, WHIRL);
        else if (d->roots) {
            d->roots = 0;
            message(g, VINE_HELD, RUSTLE);
        } else
            wound(g);
        reset(g);
    }
}
void drumStep(Game *g, Cmd c) {
    Tambour *d = &g->drum;
    if (g->rain.mode == RAIN_STOP) {
        if (c.hit & (B | SELECT))
            rainPage(g, RAIN_GATE);
        else if (c.hit & (START | A))
            rainPage(g, RAIN_MARCH);
        return;
    }
    if (c.hit & (START | SELECT)) {
        rainPage(g, RAIN_STOP);
        return;
    }
    walkFloor(g, c);
    if (d->step <= DRUM_REACH)
        interrupt(g, c);
    if (d->step == DRUM_SWEEP)
        swing(g);
    if (g->rain.mode != RAIN_MARCH)
        return;
    if (d->step == DRUM_LOOK && d->beat == d->length / 2) {
        if (g->p.pets & WALKIES)
            message(g, PUP_WARN, WOOF);
        else
            g->sound = WOOD_HIGH;
    }
    if (++d->beat < d->length)
        return;
    switch (d->step) {
    case DRUM_LOOK:
        beat(d, DRUM_SWEEP, 92 - d->round * 9 + (g->opt.mode ? 0 : 25));
        g->sound = WHIRL;
        break;
    case DRUM_SWEEP:
        beat(d, DRUM_REACH, 174 - d->round * 17 + (g->opt.mode ? 0 : 55));
        g->sound = BELL;
        break;
    case DRUM_REACH:
        message(g, NIPPED, WOOD_LOW);
        reset(g);
        break;
    case DRUM_LIFT:
        beat(d, DRUM_ECHO, 31 - 3 * d->round + (g->opt.mode ? 0 : 13));
        g->sound = DEEP_BELL;
        break;
    case DRUM_ECHO:
        answer(g);
        break;
    case DRUM_LAND:
        if (d->round == 2) {
            warned(g, true);
            return;
        }
        d->round++;
        d->cycle = 0;
        beginTurn(g);
        break;
    case DRUM_RESET:
        d->cycle ^= 1;
        beginTurn(g);
        break;
    }
}
