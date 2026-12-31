#include "game.h"
#include "level.h"
#include "fieldcraft.h"

// What she's watching for, and what she says when she sees it coming.
static const char *const habitName[HABITS_KNOWN] = {
    "", "a cut", "an answer", "an arrow", "a spark", "the maul"};
const char *habitWord(int kind) {
    return habitName[(unsigned)kind < HABITS_KNOWN ? kind : 0];
}
bool validRival(const Save *p) {
    unsigned k = p->rival;
    if (!k)
        return true;
    int habit = k / HABIT_STEP & 7;
    return !(k & ~(unsigned)RIVAL_BITS) && p->bestBout && habit < HABITS_KNOWN &&
           (!(k & HELD_FLOOR) || k & CAP_READ) && (!(k & CALLED_FLOOR) || k & TICK_READ) &&
           (!habit || k & (CAP_READ | TICK_READ));
}
// A practiced hand, whichever hand it is. Levels alone will do, too.
bool rivalReady(const Save *p) {
    if (!p->bestBout)
        return false;
    if (p->rival || travelerLevel(p) >= markLevel(2, 0))
        return true;
    for (int k = 0; k < SKILL_COUNT; ++k)
        if (rank(p, k) >= FIELD_RANK)
            return true;
    return false;
}
bool stoodUp(const Save *p) {
    return p->rival & (HELD_FLOOR | CALLED_FLOOR);
}

// The stand and the stool, once they're out. Someone already in the way
// can always step clear.
bool rivalBlocks(const Save *p, int area, float x, float z, float r) {
    if (area != TRAINING || !rivalReady(p))
        return false;
    for (int i = BEST_CAP; i <= ENSIGN_TICK; ++i) {
        const Site *s = sites + i;
        if (dist(x - s->x, z - s->z) < r + .36f && dist(p->x - s->x, p->z - s->z) > .62f)
            return true;
    }
    return false;
}

static void begin(Game *g, bool rail) {
    trackQuest(g, Q_FEN);
    resetCoach(g);
    g->fight = (Fight){.focus = CAPTAIN};
    g->mana = g->energy = 100;
    g->attack = g->cool = g->dodge = g->shield = 0;
    Bout *b = &g->bout;
    b->running = b->remembers = true;
    b->rail = rail;
    b->feathers = CAP_FEATHERS;
    b->breaths = RIVAL_BREATHS + !g->opt.mode;
    b->watching = g->p.rival / HABIT_STEP & 7;
    b->lull = 40;
    b->pupil = (Enemy){.hp = 1, .x = TICK_X, .z = TICK_Z};
    if (b->watching) {
        char line[72];
        snprintf(line, sizeof line, "She remembers %s   /   Try something else", habitWord(b->watching));
        note(g, line);
    } else
        note(g, rail ? "Six feathers   /   Call for Tick" : "Six feathers   /   Never the same thing twice");
    g->sound = BELL;
}
static void finish(Game *g, bool won) {
    Bout *b = &g->bout;
    int most = NO_HABIT;
    for (int k = 1; k < HABITS_KNOWN; ++k)
        if (b->used[k] > (most ? b->used[most] : 0))
            most = k;
    Save *p = &g->p;
    unsigned was = p->rival, mark = b->rail ? CALLED_FLOOR : HELD_FLOOR;
    if (most)
        p->rival = (p->rival & ~(unsigned)HABIT_BITS) | most * HABIT_STEP;
    if (won)
        p->rival |= mark;
    if (p->rival != was)
        g->save = 1;
    bool first = won && !(was & (HELD_FLOOR | CALLED_FLOOR)), rail = b->rail;
    resetCoach(g);
    g->enemy[CAPTAIN].stun = won ? 110 : 0; // A bow
    g->sound = won ? BELL : WOOD_LOW;
    note(g, first ? "The last feather!   She bows" : won ? "Six feathers   /   She bows again" :
            rail ? "Tick sits down   /   She keeps her feathers" : "She keeps her feathers   /   Another go?");
}
void rivalVisit(Game *g, int site) {
    Save *p = &g->p;
    bool rail = site == ENSIGN_TICK;
    unsigned bit = rail ? TICK_READ : CAP_READ;
    if (g->bout.running) {
        resetCoach(g);
        note(g, "The cap goes back on its stand");
        return;
    }
    if (p->rival & bit) {
        begin(g, rail);
        return;
    }
    p->rival |= bit;
    g->save = 1;
    g->sound = rail ? WOOD_HIGH : RUSTLE;
    g->page = TALK;
    g->stories.mode = 0;
    g->speaking = 0;
    g->dialog = site;
    g->notice = 0;
    snprintf(g->msg, sizeof g->msg, "%s", rail ?
        "Tick is very small, and was a teapot. She'd like a go. She can do everything except choose. If you stand at the rail and call, she'll do it." :
        "It's the Captain's best cap. Six gold feathers. There's a card. 'FOR OLD FRIENDS. I shall be watching for whatever worked last time.'");
}
const char *rivalAction(const Game *g, int site) {
    if (g->bout.running)
        return g->bout.remembers ? "Stop here" : "Stop the clock";
    if (site == ENSIGN_TICK)
        return g->p.rival & TICK_READ ? "Call for Tick" : "Hello, Tick";
    return g->p.rival & CAP_READ ? "Hand her the best cap" : "Look at the best cap";
}

static bool watchedFor(const Game *g, int kind) {
    const Bout *b = &g->bout;
    return kind == b->watching || (g->opt.mode == 2 && kind == b->before);
}
static bool offBalance(const Game *g) {
    return g->enemy[CAPTAIN].stun > 0;
}
// Anything that lands while she's off balance is an answer.
static void touch(Game *g, int kind, bool far) {
    Bout *b = &g->bout;
    Enemy *e = g->enemy + CAPTAIN;
    if (b->lull || !b->feathers)
        return;
    if (offBalance(g))
        kind = BY_ANSWER;
    // The last one only comes loose once she's given it everything.
    const char *why = b->flurry ? "Hold on!   Let it blow past" :
                      b->feathers == 1 && !b->puffed ? "She's hanging on to that one!" :
                      far && (b->away >= 2 || b->feathers == 1) ? b->rail ? "Wings shut!   Call for a cut" : "Wings shut!   Come closer" :
                      watchedFor(g, kind) ? "She was waiting for that!" : NULL;
    if (why) {
        ++b->caught;
        b->lull = 34;
        e->stun = 0;
        if (e->wait > 16)
            e->wait = 16;
        g->sound = WOOD_LOW;
        note(g, why);
        return;
    }
    b->before = b->watching;
    b->watching = kind;
    ++b->used[kind];
    b->away = far ? b->away + 1 : 0;
    b->lull = 48;
    b->second = false;
    if (!--b->feathers) {
        finish(g, true);
        return;
    }
    g->sound = CHIME;
    char line[72];
    snprintf(line, sizeof line, "A feather!   %d left   /   Now she's watching for %s", b->feathers, habitWord(kind));
    note(g, line);
}
void rivalStruck(Game *g, int weapon) {
    if (g->bout.rail) {
        if (!g->notice)
            note(g, "This one's Tick's   /   Call from the rail");
        return;
    }
    const Enemy *e = g->enemy + CAPTAIN;
    bool far = dist(g->p.x - e->x, g->p.z - e->z) > species[BRASS_OWL].reach;
    touch(g, weapon == BOW ? BY_ARROW : weapon == STAFF ? BY_SPARK : weapon == MAUL ? BY_MAUL : BY_CUT, far);
}

// From the rail the same four buttons are words. Tick does them a
// moment later, so a call has to come before you'd have done it.
Cmd railCall(Game *g, Cmd c) {
    Bout *b = &g->bout;
    if (!b->running || !b->rail)
        return c;
    int call = c.hit & L ? BY_ANSWER : c.hit & X ? BY_CUT : c.hit & R ? BY_SPARK : c.hit & SHOT ? BY_ARROW : 0;
    if (call && !b->called && !b->guard) {
        if (call == BY_ANSWER)
            b->guard = TICK_GUARD;
        else {
            b->called = call;
            b->calledFor = TICK_MOVE;
        }
        g->sound = WOOD_HIGH;
    }
    unsigned words = L | X | R | SHOT;
    c.hit &= ~words;
    c.held &= ~words;
    return c;
}
static void pupil(Game *g) {
    Bout *b = &g->bout;
    Enemy *t = &b->pupil;
    const Enemy *e = g->enemy + CAPTAIN;
    t->yaw = atan2f(e->x - t->x, e->z - t->z);
    if (t->flash)
        --t->flash;
    if (t->wait)
        --t->wait;
    else
        t->state = 0;
    if (b->guard)
        --b->guard;
    if (b->called) {
        t->wind = b->called == BY_CUT ? b->calledFor : 0;
        t->windLength = TICK_MOVE;
        if (--b->calledFor)
            return;
        int kind = b->called;
        b->called = 0;
        t->wind = 0;
        t->state = RECOVER;
        t->wait = species[BRASS_OWL].rest / 5;
        ++t->attacks;
        impact(g, e->x, e->z, 1.18f, kind == BY_SPARK ? 0x86ffff : 0xffdc64, 1);
        g->enemy[CAPTAIN].flash = 10;
        touch(g, kind, kind != BY_CUT);
    }
}

static int wing(const Game *g, bool quick) {
    return (quick ? SHORT_WING : species[BRASS_OWL].windup) + (g->opt.mode ? 0 : 12);
}
static void raise(Game *g, bool quick) {
    Enemy *e = g->enemy + CAPTAIN;
    e->wind = e->windLength = wing(g, quick);
    e->state = WARNING;
    g->sound = RUSTLE;
}
static void breathLost(Game *g) {
    Bout *b = &g->bout;
    b->perfect = 0;
    if (!--b->breaths) {
        finish(g, false);
        return;
    }
    note(g, b->breaths == 1 ? "One breath left   /   Hold on" : b->breaths == 2 ? "Two breaths left" : "Three breaths left");
}
// One wing, then two, then everything she's got. Between them she rests.
static void wingLanded(Game *g, bool there) {
    Bout *b = &g->bout;
    Enemy *e = g->enemy + CAPTAIN;
    e->state = RECOVER;
    e->wait = species[BRASS_OWL].rest;
    ++e->attacks;
    g->sound = SWEEP;
    bool lost = false, perfect = false;
    if (there && b->rail) {
        perfect = b->guard && TICK_GUARD - b->guard <= TICK_PERFECT;
        lost = !b->guard;
        b->pupil.flash = lost ? 12 : 0;
        impact(g, b->pupil.x, b->pupil.z, .7f, perfect ? 0x8ffff6 : lost ? 0xff8a5c : 0xffbd6b, 2);
        g->sound = perfect ? BELL : lost ? RUSTLE : STEEL;
        if (perfect) {
            e->stun = 60;
            note(g, "Perfect!   Tick's got her off balance");
        }
        b->guard = 0;
    } else if (there) {
        g->fight.hurtTime = 0;
        hurt(g, CAPTAIN, false);
        perfect = e->stun > 0;
        lost = g->fight.hurtTime > 0;
    }
    b->perfect = perfect ? b->perfect + 1 : 0;
    if (lost) {
        breathLost(g);
        if (!b->running)
            return;
    }
    if (b->flurry) {
        if (--b->flurry) {
            e->stun = 0; // Nothing stops this one. It has to blow past.
            raise(g, true);
        } else {
            // Nobody can keep that up and keep an eye out as well.
            b->watching = b->before = NO_HABIT;
            b->puffed = true;
            e->wait = 150;
            note(g, "She's out of puff!   Now");
        }
        return;
    }
    if (b->second)
        b->second = false;
    else if (!e->stun && b->feathers <= PAIRS_FROM) {
        b->second = true;
        raise(g, true);
    }
}
void rivalTick(Game *g) {
    Bout *b = &g->bout;
    Enemy *e = g->enemy + CAPTAIN;
    if (e->flash)
        --e->flash;
    if (b->lull)
        --b->lull;
    if (b->rail) {
        pupil(g);
        if (!b->running)
            return;
    }
    if (e->stun) {
        --e->stun;
        return;
    }
    const Species *s = species + BRASS_OWL;
    float px = b->rail ? b->pupil.x : g->p.x, pz = b->rail ? b->pupil.z : g->p.z;
    float x = px - e->x, z = pz - e->z, d = dist(x, z);
    if (!e->wind) {
        float turn = remainderf(atan2f(x, z) - e->yaw, 2 * PI);
        e->yaw = remainderf(e->yaw + clamp(turn, -.106f, .106f), 2 * PI);
        if (e->wait)
            --e->wait;
        if (!e->wait && d < s->reach) {
            if (b->feathers == 1) {
                b->flurry = 3;
                b->puffed = false;
                note(g, "Everything she's got!   Hold on");
            } else if (b->perfect >= 2 && g->opt.mode) {
                b->hold = HELD_WING;
                b->perfect = 0;
            }
            e->aim = e->yaw;
            raise(g, false);
        }
        return;
    }
    if (e->wind > e->windLength - 14)
        e->yaw = e->aim = atan2f(x, z);
    // Two perfect guards running, and she lets the third one wait.
    if (b->hold && e->wind == HOLD_AT) {
        --b->hold;
        return;
    }
    if (--e->wind)
        return;
    wingLanded(g, d <= s->reach && x * sinf(e->aim) + z * cosf(e->aim) > d * .26f);
}
const char *rivalBanner(const Game *g) {
    const Bout *b = &g->bout;
    const Enemy *e = g->enemy + CAPTAIN;
    return b->hold && e->wind == HOLD_AT ? "She's waiting for you..." :
           b->flurry ? b->rail ? "Hold on!   Call L1" : "Hold on!   Guard or roll" :
           e->stun ? "Off balance!   Now" :
           e->wind ? b->second ? "And the other wing!" : "Wing!" :
           b->watching ? "She's watching you" : "Captain Clack";
}
