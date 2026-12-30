#include "palace_work.h"

// Veska's armor has two hands. One closes a valve while the other
// covers its catch. Save a valve to uncover that catch during the next
// wind-up. There is always time to give up a strike to keep a valve.
enum GloveCue {
    HOLD_HERE,
    OVER_GAUGE,
    PASS_THROUGH,
    SAVED_VALVE,
    CAUGHT_PLATE,
    NO_PLATE,
    LOOSE_STRING,
    COME_CLOSE,
    ARM_HOT,
    BRACE_EARLY,
    MISSED_VALVE,
    COLD_GLOVE,
    LIT_GLOVE,
    DARK_GLOVE,
    GROWN_VALVE,
    GREEN_CATCH,
    BLOCKED_CAST,
    HAND_REST,
    FIND_VALVE,
    DOG_WARN,
    LOST_FOOTING,
    BELL_THROW,
    BELL_READY,
    FROST_STEP
};

static void tell(Game *g, int line, SoundCue sound) {
    RailFight *r = &g->palace.rail;
    r->cue = line;
    r->fade = 57;
    g->sound = sound;
}

const char *gloveCue(const Game *g) {
    static const char *const lines[] = {
        "Stand on the marked valve.",
        "L as the glove comes down!",
        "Rolled clear. No catch this time.",
        "Safe. X on the open brass!",
        "One catch off. Move on!",
        "Armor shut. Save a valve first.",
        "Hold X to draw, then let go.",
        "Step nearer the brass catch.",
        "Too hot. Release L to cool.",
        "Too hot to hold. Guard later.",
        "Valve lost. Stand inside the ring.",
        "Frost slows the glove.",
        "Glow turns the mirror aside.",
        "Light on the Queen's hand.",
        "Roots guard this valve once.",
        "The roots took the blow!",
        "I haven't learnt that hand.",
        "Let the spell come back.",
        "Move to a valve to plant roots.",
        "Sasha heard the chain.",
        "The boards tipped! Land on a ring.",
        "The bell caught the far latch!",
        "Bell full. X can reach a far catch.",
        "Frost held the boards.",
    };
    const RailFight *r = &g->palace.rail;
    if (r->stage == DROP_GLOVE && r->heat >= HOT_GLOVE - 30 && !r->chill)
        return lines[ARM_HOT];
    return r->fade ? lines[r->cue] : NULL;
}

int gloveCatches(const Save *p) {
    if (practiceOpen(p))
        return p->area == UPPER_GEAR ? 6 : 4;
    return p->area == UPPER_GEAR ? 4 : 3;
}

float valveX(int lane) {
    return (lane - 1) * 3.19f;
}

bool overValve(const RailFight *r, int lane) {
    return dist(r->x - valveX(lane), r->z + .82f) <= 1.28f;
}

// On the upper practice rack the outer plates are one step uphill.
// Between plates the traveler can always cross. Test footing only at
// impact, never while the sign, pause or losing screen owns the pad.
static bool narrow(const Game *g) {
    return g->p.area == UPPER_GEAR && practiceOpen(&g->p);
}

float railDepth(const Game *g, int lane) {
    return narrow(g) ? (lane == 1 ? -1.73f : .54f) : -.82f;
}

bool overGrate(const Game *g, int lane) {
    const RailFight *r = &g->palace.rail;
    if (!narrow(g))
        return overValve(r, lane);
    return dist(r->x - valveX(lane), r->z - railDepth(g, lane)) <= 1.06f;
}

bool gloveKnown(const Game *g) {
    const Palace *w = &g->palace;
    const RailFight *r = &w->rail;
    if (narrow(g) && r->stage == AIM_GLOVE && w->mirror && !r->flare)
        return r->length - r->tick >= (g->p.palace & PLUMMET ? 10 : 25);
    if (r->stage != AIM_GLOVE || r->flare || (g->p.palace & PLUMMET))
        return true;
    return r->tick <= 66 || r->length - r->tick >= (w->mirror ? 23 : 11);
}

static bool weighted(const Save *p) {
    return ovenRing(p, p->weapon) || (p->weapon == SWORD && swordGrip(p) == HEAVY_GRIP);
}

static const int watch[] = {1, 0, 2, 1, 2, 0, 1, 0, 1, 2};
static const int forge[] = {1, 0, 1, 2, 0, 2, 1, 0};

static void windUp(Game *g, bool fresh) {
    static const int low[] = {1, 0, 2, 1, 2, 0};
    static const int high[] = {0, 2, 1, 0, 2, 0, 1, 2};
    Palace *w = &g->palace;
    RailFight *r = &w->rail;
    bool upper = g->p.area == UPPER_GEAR;
    // The last two practice beats have no counterpart in the palace
    // fight. Select the score before looking up the next target.
    if (practiceOpen(&g->p)) {
        w->target = upper ? watch[r->beat] : forge[r->beat];
        w->mirror = upper && w->target != 1 && (r->beat & 1 || r->beat == 2);
        r->length = r->tick = (upper ? 80 : 87) + (fresh ? 33 : 0) + (g->opt.mode ? 0 : 20);
    } else {
        w->target = upper ? high[r->beat] : low[r->beat];
        w->mirror = upper && (r->beat & 1) && w->target != 1;
        r->length = r->tick = (upper ? 78 : 89) + (fresh ? 25 : 0) + (g->opt.mode ? 0 : 20);
    }
    r->stage = AIM_GLOVE;
    if (!w->opening) {
        r->tx = valveX(w->target);
        r->tz = railDepth(g, w->target);
    }
    if (fresh)
        tell(g, HOLD_HERE, WOOD_LOW);
}

static void start(Game *g) {
    palaceShow(g, g->palace.site, GLOVE_FIGHT);
    g->palace.rail = (RailFight){.z = railDepth(g, 1), .lives = g->opt.mode ? 3 : 5};
    windUp(g, true);
}

static void railSpell(Game *g, int hand, bool cuff) {
    Palace *w = &g->palace;
    RailFight *r = &w->rail;
    unsigned k = g->p.school;
    if (!handLearned(k, hand)) {
        if (!cuff)
            tell(g, BLOCKED_CAST, WOOD_LOW);
        return;
    }
    if (!cuff && r->recover) {
        tell(g, HAND_REST, WOOD_LOW);
        return;
    }
    if (hand == ICE_HAND) {
        r->heat = r->steam = 0;
        r->chill = k & LONG_FROST ? 161 : 95;
        tell(g, COLD_GLOVE, FROST_SOUND);
    } else if (hand == BRIGHT_HAND) {
        r->flare = k & BRIEF_GLOW ? 226 : 145;
        tell(g, w->mirror ? LIT_GLOVE : DARK_GLOVE, CHIME);
    } else {
        int lane = r->x < -1.595f ? 0 : r->x > 1.595f ? 2 : 1;
        if (!cuff && !(k & ROOT_REACH) && !overGrate(g, lane)) {
            tell(g, FIND_VALVE, WOOD_LOW);
            return;
        }
        w->root = cuff ? w->target : lane;
        r->vine = k & ROOT_REACH ? 262 : 164;
        tell(g, GROWN_VALVE, RUSTLE);
    }
    r->spell = hand;
    if (cuff)
        r->ward = CUFF_DELAY;
    else {
        r->cast = 15;
        r->recover = g->p.weapon == STAFF ? 162 : 242;
    }
}

static void strikeCatch(Game *g, Cmd c) {
    Palace *w = &g->palace;
    RailFight *r = &w->rail;
    switch (railStroke(g, r, c)) {
    case RAIL_WAIT:
        return;
    case RAIL_CAST:
        railSpell(g, c.hit & A ? ICE_HAND : c.hit & Y ? BRIGHT_HAND : GREEN_HAND, false);
        return;
    case RAIL_SHORT:
        tell(g, LOOSE_STRING, WOOD_LOW);
        return;
    case RAIL_STRIKE:
        break;
    }
    int id = g->p.weapon;
    if (!w->opening) {
        tell(g, NO_PLATE, WOOD_LOW);
        return;
    }
    float reach = id == MAUL ? 2.47f : id == STAFF ? 2.74f : id == SWORD ? 2.08f : 1.57f;
    bool echo = id != BOW && railGap(r) > reach;
    if (echo) {
        if (!w->lesson.bell) {
            tell(g, COME_CLOSE, WOOD_LOW);
            return;
        }
        w->lesson.bell = false;
    }
    r->heading = atan2f(r->tx - r->x, r->tz - r->z);
    w->opening = 0;
    r->spark = 18;
    ++r->broken;
    if (r->broken == gloveCatches(&g->p)) {
        if (practiceOpen(&g->p))
            takeStamp(g, true, !r->spoiled);
        else
            turnGear(g, BY_GLOVE);
        return;
    }
    if (id == BOW && fireflyBow(&g->p) && !w->shaft) {
        w->shaft = SHAFT_DELAY;
        r->flare = SHAFT_TIME;
    }
    if (id == MAUL) {
        // A heavy blow checks the second arm. Room to recover from the swing.
        r->tick += 16;
        r->length += 16;
    }
    tell(g, echo ? BELL_THROW : CAUGHT_PLATE, echo ? BELL : STEEL);
}

static void gloveFalls(Game *g) {
    Palace *w = &g->palace;
    RailFight *r = &w->rail;
    bool near = overGrate(g, w->target);
    bool caught = near && r->guard && !r->steam;
    bool rolled = near && r->evade;
    bool bank = !narrow(g) || near || overGrate(g, 0) || overGrate(g, 1) || overGrate(g, 2);
    bool footing = bank || r->chill;
    bool turned = w->mirror && r->flare && footing;
    bool planted = r->vine && w->root == w->target;
    bool rooted = planted && (footing || (g->p.watchfire & WINTER_FRAME));
    // A well-timed roll on ice may save the valve, even between plates.
    bool slide = !bank && r->chill && r->evade;
    rolled |= slide;
    r->parried = caught && r->guard <= parryWindow(g);
    r->spark = 17;
    w->last = w->target;
    int beats = g->p.area == UPPER_GEAR ? 8 : 6;
    if (practiceOpen(&g->p))
        beats = narrow(g) ? COUNT(watch) : COUNT(forge);
    r->beat = (r->beat + 1) % beats;
    if (!caught && !turned && !rooted && !rolled) {
        r->spoiled = true;
        r->stun = 19;
        r->stage = RESET_GLOVE;
        r->tick = r->length = 83;
        r->guard = r->draw = r->cast = 0;
        tell(g,
             !footing           ? LOST_FOOTING
             : near && r->steam ? BRACE_EARLY
             : near             ? OVER_GAUGE
                                : MISSED_VALVE,
             HURT);
        if (--r->lives == 0)
            w->mode = GLOVE_LOST;
        return;
    }
    if (caught || turned || rooted) {
        w->opening = (g->opt.mode ? 55 : 78) + (r->parried ? 18 : 0);
        r->tx = valveX(w->last);
        r->tz = narrow(g) ? railDepth(g, w->last) + 1.22f : .57f;
    }
    if (caught) {
        if (r->parried) {
            r->heat = 0;
            if ((g->p.watchfire & BELL_KEPT) && g->p.weapon != BOW)
                w->lesson.bell = true;
            if ((g->p.watchfire & FORGE_CLEAR) && ovenRing(&g->p, g->p.weapon))
                r->delay = 0;
        }
        tell(g, w->lesson.bell ? BELL_READY : SAVED_VALVE, STEEL);
    } else if (turned)
        tell(g, LIT_GLOVE, CHIME);
    else if (rooted) {
        r->vine = 0;
        tell(g, GREEN_CATCH, RUSTLE);
    } else
        tell(g, slide ? FROST_STEP : PASS_THROUGH, WHIRL);
    windUp(g, false);
    int hand = cuffHand(g->p.school);
    if (r->parried && hand >= 0 && !r->ward)
        railSpell(g, hand, true);
}

static void defend(Game *g, Cmd c) {
    Palace *w = &g->palace;
    RailFight *r = &w->rail;
    const Save *p = &g->p;
    bool heavy = weighted(p);
    float speed = heavy ? .84f : r->chill ? 1.31f : 1;
    if (!heavy && practiceOpen(p) && p->outfit == FEATHER_MAIL)
        speed = r->chill ? 1.53f : 1.13f;
    if (w->shaft)
        --w->shaft;
    moveOnRail(g, r, c, speed);
    if (r->guard && !r->steam && !r->chill) {
        r->heat += heavy ? 2 : p->outfit == FEATHER_MAIL ? 4 : 3;
        if (narrow(g))
            ++r->heat;
        if (r->heat >= HOT_GLOVE) {
            r->heat = HOT_GLOVE;
            r->steam = 51;
            tell(g, ARM_HOT, SWEEP);
        }
    } else if (r->heat > 0)
        r->heat = r->heat > 3 ? r->heat - 3 : 0;
    if (r->steam)
        r->guard = 0;
    strikeCatch(g, c);
    if (w->mode != GLOVE_FIGHT)
        return;
    if (r->guard)
        r->heading = atan2f(valveX(w->target) - r->x, 1.72f - r->z);
    if (r->chill && (r->age & 1))
        return;
    if (w->opening && !--w->opening)
        tell(g, HOLD_HERE, WOOD_LOW);
    if (--r->tick) {
        if (r->stage == DROP_GLOVE && r->tick == 12)
            g->sound = TONE_HIGH;
        return;
    }
    if (r->stage == RESET_GLOVE)
        windUp(g, true);
    else if (r->stage == AIM_GLOVE) {
        w->opening = 0;
        r->tx = valveX(w->target);
        r->tz = railDepth(g, w->target);
        r->stage = DROP_GLOVE;
        bool dog = p->pets & WALKIES;
        r->tick = r->length =
            (p->area == UPPER_GEAR ? 26 : 32) + (dog ? 9 : 0) + (g->opt.mode ? 0 : 8);
        r->helper = dog ? 30 : 0;
        tell(g, dog ? DOG_WARN : OVER_GAUGE, dog ? SHEPHERD_CALL : WOOD_HIGH);
    } else
        gloveFalls(g);
}

void royalGuard(Game *g, Cmd c) {
    int mode = g->palace.mode;
    if (practiceOpen(&g->p) && g->palace.advice) {
        if (c.hit & (A | B | Y)) {
            g->palace.advice = 0;
            g->sound = UI;
        }
        return;
    }
    if (mode == GLOVE_FIGHT) {
        if (c.hit & (START | SELECT))
            g->palace.mode = GLOVE_BREAK;
        else
            defend(g, c);
        return;
    }
    if (c.hit & B)
        palaceLeave(g);
    else if (mode == GLOVE_BREAK) {
        if (c.hit & (A | START | SELECT))
            g->palace.mode = GLOVE_FIGHT;
    } else if (c.hit & A)
        start(g);
    if (g->palace.mode != GLOVE_FIGHT && (c.hit & Y))
        g->palace.advice = !g->palace.advice;
}
