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
static void cue(Game *g, int line, SoundCue sound) {
    RailFight *r = &g->furnace.ram;
    r->cue = line;
    r->fade = 68;
    g->sound = sound;
}
const char *hammerCue(const Game *g) {
    const RailFight *r = &g->furnace.ram;
    if (r->stage == RAM_EXPOSED && (!r->fade || (r->cue != NO_STRING && r->cue != OUT_REACH)))
        return calls[FREE_PIN];
    if (r->heat >= RAM_BOIL - 131 && !ramCooling(r) && !r->chill &&
        (r->stage == RAM_REST || !r->fade))
        return calls[ROOM_HOT];
    return r->fade ? calls[r->cue] : NULL;
}
int ramBeats(const RailFight *r) {
    return r->broken + 1;
}
bool ramCooling(const RailFight *r) {
    return !r->steam && dist(r->x, r->z + 2.35f) < 1.13f;
}
bool ramLoose(const Game *g) {
    const RailFight *r = &g->furnace.ram;
    if (r->stage == RAM_EXPOSED)
        return true;
    if (r->beat + 1 != ramBeats(r) || r->stage != RAM_FALL)
        return false;
    return r->flare || (g->p.weapon == MAUL && r->tick <= 11);
}
static void stage(RailFight *r, int next, int ticks) {
    r->stage = next;
    r->length = r->tick = ticks;
}
static void lift(Game *g) {
    RailFight *r = &g->furnace.ram;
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
    w->ram = (RailFight){.lives = g->opt.mode ? 3 : 4, .heat = 175, .z = -.77f};
    lift(g);
}
static void spell(Game *g, int hand, bool bound) {
    RailFight *r = &g->furnace.ram;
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
static void reachPin(Game *g, Cmd c) {
    RailFight *r = &g->furnace.ram;
    int w = g->p.weapon;
    switch (railStroke(g, r, c)) {
    case RAIL_WAIT: return;
    case RAIL_SHORT:
        cue(g, NO_STRING, WOOD_LOW);
        return;
    case RAIL_CAST:
        spell(g, c.hit & A ? ICE_HAND : c.hit & Y ? BRIGHT_HAND : GREEN_HAND, false);
        return;
    case RAIL_STRIKE: break;
    }
    if (!ramLoose(g)) {
        cue(g, EARLY_BLOW, WOOD_LOW);
        return;
    }
    float reach = w == MAUL ? 2.24f : w == STAFF ? 2.72f : w == SWORD ? 2.04f : 1.54f;
    if (w != BOW && railGap(r) > reach) {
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
    RailFight *r = &g->furnace.ram;
    r->spoiled = true;
    r->stun = 17;
    r->draw = r->guard = r->cast = 0;
    r->heat = steam ? 100 : r->heat / 2;
    r->beat = 0;
    stage(r, RAM_REST, 97);
    cue(g, steam ? BOILED : RAM_KNOCKED, HURT);
    if (--r->lives <= 0)
        g->furnace.mode = RAM_LOST;
}
static void fall(Game *g) {
    RailFight *r = &g->furnace.ram;
    bool close = railGap(r) < 1.4f;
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
        cue(g, r->beat + 1 < ramBeats(r) ? ANOTHER_ARM : FREE_PIN, WEIGHT);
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
    RailFight *r = &g->furnace.ram;
    moveOnRail(g, r, c, 1);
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
