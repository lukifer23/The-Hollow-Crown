#include "game.h"

// The two arms share one drive. The long wind-up belongs to the
// second hammer. Last blow in each cycle frees a pin until it rises.
// Only the attempt owns a clock. Losing a pin never hurts the traveler.
enum Call {
    CATCH_ONCE,
    CATCH_TWICE,
    CATCH_THREE,
    LATE_ARM,
    QUICK_ARM,
    ANOTHER_ARM,
    LAST_BLOW,
    FREE_PIN,
    MISSED_PIN,
    CAUGHT,
    ONE_PIN,
    ROOM_HOT,
    BOILED,
    FOUND_ICE,
    FOUND_CHALK,
    FOUND_VINE,
    NOT_SEEN,
    WAIT_HAND,
    NO_STRING,
    OUT_REACH,
    EARLY_BLOW,
    SAVED_BY_ROOT,
    IN_WATER,
    ONE_BARK,
    RAM_KNOCKED,
};
static const char *const calls[] = {
    "One blow. Watch the circle.",
    "Two blows. Watch for the delay.",
    "Three blows. Watch the last.",
    "Wait for the long arm!",
    "A quick stroke!",
    "Another hammer is coming.",
    "Last one. Mind the ring!",
    "Pin out! Strike it with X.",
    "It slid back in. Try again.",
    "Caught! The arm lifts.",
    "Pin clear. Cool the wheel.",
    "Hot! Stand on the blue grate.",
    "Steam! Cool at the grate.",
    "Frost on the wheel.",
    "Glow shows the last pin early.",
    "Roots under the hammer.",
    "Learn that hand first.",
    "Give your hand a rest.",
    "Draw to the chime.",
    "Move closer to the pin.",
    "Wait for the last blow.",
    "Roots took the blow!",
    "Cold water on the wheel.",
    "Sasha heard the catch.",
    "Step clear or catch with L.",
};
static void cue(Game *g, int line, int sound) {
    Triphammer *r = &g->furnace.ram;
    r->cue = line;
    r->fade = 68;
    g->sound = sound;
}
const char *hammerCue(const Game *g) {
    const Triphammer *r = &g->furnace.ram;
    if (r->stage == RAM_EXPOSED && (!r->fade || (r->cue != NO_STRING && r->cue != OUT_REACH)))
        return calls[FREE_PIN];
    if (r->heat >= RAM_BOIL - 131 && !ramCooling(r) && !r->chill &&
        (r->stage == RAM_REST || !r->fade))
        return calls[ROOM_HOT];
    return r->fade ? calls[r->cue] : NULL;
}
int ramBeats(const Triphammer *r) {
    return r->broken + 1;
}
float ramGap(const Triphammer *r) {
    return dist(r->x - r->tx, r->z - r->tz);
}
bool ramCooling(const Triphammer *r) {
    return !r->steam && dist(r->x, r->z + 2.35f) < 1.13f;
}
bool ramLoose(const Game *g) {
    const Triphammer *r = &g->furnace.ram;
    if (r->stage == RAM_EXPOSED)
        return true;
    if (r->beat + 1 != ramBeats(r) || r->stage != RAM_FALL)
        return false;
    return r->flare || (g->p.weapon == MAUL && r->tick <= 11);
}
static void stage(Triphammer *r, int next, int ticks) {
    r->stage = next;
    r->length = r->tick = ticks;
}
static void lift(Game *g) {
    Triphammer *r = &g->furnace.ram;
    int delay = !r->beat ? 59 : r->beat == 1 ? 74 : 22;
    r->tx = r->x;
    r->tz = r->z;
    r->parried = false;
    stage(r, RAM_LIFT, delay + (g->opt.mode ? 0 : 11));
    int first = r->broken == 2 ? CATCH_THREE : r->broken ? CATCH_TWICE : CATCH_ONCE;
    cue(g, !r->beat ? first : r->beat == 1 ? LATE_ARM : QUICK_ARM, WOOD_LOW);
}
void hammerStart(Game *g) {
    Furnace *w = &g->furnace;
    w->mode = RAM_RUN;
    w->ram = (Triphammer){.lives = g->opt.mode ? 3 : 4, .heat = 175, .z = -.77f};
    lift(g);
}
static void spell(Game *g, int hand, bool bound) {
    Triphammer *r = &g->furnace.ram;
    unsigned k = g->p.school;
    if (!handLearned(k, hand)) {
        if (!bound)
            cue(g, NOT_SEEN, WOOD_LOW);
        return;
    }
    if (bound)
        r->ward = CUFF_DELAY;
    else {
        if (r->recover) {
            cue(g, WAIT_HAND, WOOD_LOW);
            return;
        }
        r->recover = g->p.weapon == STAFF ? 143 : 230;
        r->cast = 13;
    }
    r->spell = hand;
    if (hand == ICE_HAND) {
        r->chill = k & LONG_FROST ? 162 : 96;
        r->heat = r->heat > 190 ? r->heat - 190 : 0;
        cue(g, FOUND_ICE, FROST_SOUND);
    } else if (hand == BRIGHT_HAND) {
        r->flare = k & BRIEF_GLOW ? 240 : 141;
        cue(g, FOUND_CHALK, CHIME);
    } else {
        r->vine = k & ROOT_REACH ? 247 : 151;
        cue(g, FOUND_VINE, RUSTLE);
    }
}
static void countDown(int *i) {
    if (*i > 0)
        --*i;
}
static void move(Game *g, Cmd c) {
    Triphammer *r = &g->furnace.ram;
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
    float a = r->x, b = r->z;
    r->x = clamp(a + (r->evade ? r->dx : x * rate), -4.96f, 4.96f);
    r->z = clamp(b + (r->evade ? r->dz : z * rate), -3.4f, 3.39f);
    r->pace = dist(r->x - a, r->z - b);
    r->stride = fmodf(r->stride + r->pace, 160);
    if ((r->lash || r->guard || r->draw) && ramGap(r) > .04f)
        r->heading = atan2f(r->tx - r->x, r->tz - r->z);
    else if (r->pace > 0)
        r->heading = atan2f(r->x - a, r->z - b);
}
static void reachPin(Game *g, Cmd c) {
    Triphammer *r = &g->furnace.ram;
    const Save *p = &g->p;
    if (r->stun || r->cast || r->evade || r->guard || r->delay)
        return;
    if (c.hit & (A | Y | R)) {
        r->draw = 0;
        spell(g, c.hit & A ? ICE_HAND : c.hit & Y ? BRIGHT_HAND : GREEN_HAND, false);
        return;
    }
    int w = p->weapon;
    if (w == BOW) {
        int full = pullTime(bowLimb(p));
        if (c.held & X) {
            if (r->draw < 120 && ++r->draw == full)
                g->sound = WOOD_HIGH;
            return;
        }
        int n = r->draw;
        r->draw = 0;
        if (!n)
            return;
        if (n < full) {
            cue(g, NO_STRING, WOOD_LOW);
            return;
        }
        r->bow = 12;
    } else if (!(c.hit & X))
        return;
    r->delay = w ? weaponDelay(p, w) : 24;
    r->lash = w == MAUL ? 24 : w == BOW ? 11 : 16;
    if (!ramLoose(g)) {
        cue(g, EARLY_BLOW, WOOD_LOW);
        return;
    }
    float reach = w == MAUL ? 2.24f : w == STAFF ? 2.72f : w == SWORD ? 2.04f : 1.54f;
    if (w != BOW && ramGap(r) > reach) {
        cue(g, OUT_REACH, WOOD_LOW);
        return;
    }
    r->spark = 18;
    ++r->broken;
    if (r->broken == IRON_BANDS) {
        loadClear(g, true);
        return;
    }
    r->beat = 0;
    stage(r, RAM_REST, 94);
    cue(g, ONE_PIN, STEEL);
}
static void fault(Game *g, bool steam) {
    Triphammer *r = &g->furnace.ram;
    r->spoiled = true;
    r->stun = 17;
    r->draw = r->guard = r->cast = 0;
    r->heat = steam ? 100 : r->heat / 2;
    r->beat = 0;
    stage(r, RAM_REST, 97);
    cue(g, steam ? BOILED : RAM_KNOCKED, BOOM);
    if (--r->lives <= 0)
        g->furnace.mode = RAM_LOST;
}
static void fall(Game *g) {
    Triphammer *r = &g->furnace.ram;
    bool close = ramGap(r) < 1.4f;
    r->spark = 16;
    // The plate blows its own fuse if the machine pounds it. Step
    // off before the sights settle or be ready to face a dry spell.
    if (dist(r->tx, r->tz + 2.35f) < 1.58f)
        r->steam = 152;
    if (close && r->guard && r->guard <= parryWindow(g)) {
        r->parried = true;
        r->guard = 0;
        r->heat = r->heat > 45 ? r->heat - 45 : 0;
        cue(g, CAUGHT, STEEL);
        int hand = cuffHand(g->p.school);
        if (hand >= 0 && !r->ward)
            spell(g, hand, true);
    } else if (close && !r->evade) {
        if (!r->vine) {
            fault(g, false);
            return;
        }
        r->vine = 0;
        r->parried = true;
        cue(g, SAVED_BY_ROOT, RUSTLE);
    } else {
        r->heat += 47;
        cue(g, r->beat + 1 < ramBeats(r) ? ANOTHER_ARM : FREE_PIN, BOOM);
    }
    if (r->beat + 1 < ramBeats(r))
        stage(r, RAM_REBOUND, 19);
    else
        stage(r, RAM_EXPOSED, (g->opt.mode ? 74 : 104) + (r->parried ? 40 : 0));
}
void hammerStep(Game *g, Cmd c) {
    if (c.hit & (START | SELECT)) {
        hammerRest(g);
        return;
    }
    Triphammer *r = &g->furnace.ram;
    move(g, c);
    reachPin(g, c);
    if (g->furnace.mode != RAM_RUN)
        return;
    if (ramCooling(r)) {
        if (r->heat >= 120 && r->heat < 129 && r->stage == RAM_REST)
            cue(g, IN_WATER, SPLASH);
        r->heat = r->heat > 9 ? r->heat - 9 : 0;
    } else if (!r->chill && ++r->heat >= RAM_BOIL) {
        fault(g, true);
        return;
    }
    --r->tick;
    switch (r->stage) {
    case RAM_LIFT:
        r->tx = r->x;
        r->tz = r->z;
        if (!r->tick) {
            bool dog = (g->p.pets & WALKIES) != 0;
            stage(r, RAM_FALL, (g->opt.mode ? 25 : 34) + (dog ? 9 : 0));
            if (dog) {
                r->helper = 28;
                cue(g, ONE_BARK, SHEPHERD_CALL);
            } else
                cue(g, r->beat + 1 == ramBeats(r) ? LAST_BLOW : ANOTHER_ARM, TONE_HIGH);
        }
        break;
    case RAM_FALL:
        if (r->tick == 12)
            g->sound = WOOD_HIGH;
        if (!r->tick) {
            fall(g);
            if (r->heat >= RAM_BOIL)
                fault(g, true);
        }
        break;
    case RAM_REBOUND:
        if (!r->tick) {
            ++r->beat;
            lift(g);
        }
        break;
    case RAM_EXPOSED:
        if (!r->tick) {
            r->beat = 0;
            stage(r, RAM_REST, 70);
            cue(g, MISSED_PIN, WOOD_LOW);
        }
        break;
    case RAM_REST:
        if (!r->tick)
            lift(g);
        break;
    }
}
