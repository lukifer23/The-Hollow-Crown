#include "game.h"

// A teacher, with one side of the mill on his back. Strip the three
// tangles off the clutch. Nothing here takes health, supplies or mana
// from the traveler. The whole practice floor pauses inside START.
static void pointOut(Whorl *w, int msg, int duration) {
    w->message = msg;
    w->left = duration;
}
const char *whorlMessage(const Whorl *w) {
    static const char *const says[] = {"",
                                       "A bell lost! Step out or guard.",
                                       "Held. Try raising L1 later.",
                                       "Missed it. Watch the next turn.",
                                       "Move round to the marked side.",
                                       "The shell has shut. Try again.",
                                       "Your guard cast the spell!",
                                       "Check the mark on the shell.",
                                       "Let your hand come back.",
                                       "Wait for the mark to open.",
                                       "Perfect guard! Space to cast.",
                                       "One tooth free!",
                                       "Move closer to the buckle.",
                                       "Clear!",
                                       "Let your guard rest."};
    return says[w->message];
}
static void state(Whorl *w, int mode, int n) {
    w->state = mode;
    w->duration = n;
    w->age = 0;
}
static void circle(Game *g) {
    Whorl *w = &g->shell;
    w->hand = raceHand((w->round + w->hits) % 3);
    w->kind = (w->turn & 1) ? -1 : 1;
    w->returning = w->parried = w->spent = w->success = false;
    w->ax = w->sx;
    w->az = w->sz;
    w->tx = w->kind * -2.16f;
    w->tz = 2.94f;
    state(w, WHORL_CIRCLE, 87 - 10 * w->round + (g->opt.mode ? 0 : 24));
}
void whorlBegin(Game *g) {
    int r = g->mill.practice ? g->mill.practice - 1 : runsOpen(g->p.school);
    if ((unsigned)r >= 3)
        return;
    millPage(g, MILL_DUEL);
    g->shell = (Whorl){.round = r,
                       .life = g->opt.mode ? 3 : 5,
                       .energy = 100,
                       .z = -3.5f,
                       .sz = 3.62f,
                       .grip = g->p.weapon == SWORD ? swordGrip(&g->p) : ORIGINAL_GRIP,
                       .repeat = g->mill.practice != 0};
    circle(g);
    g->sound = BELL_DROP;
}
static void feet(Whorl *w, float x, float z) {
    w->x = clamp(w->x + x, -6.87f, 6.87f);
    w->z = clamp(w->z + z, -5.45f, 5.45f);
}
static void stride(Game *g, Cmd c) {
    Whorl *w = &g->shell;
    float x = c.x, z = c.z;
    if (c.held & (LEFT | RIGHT | UP | DOWN)) {
        x = !!(c.held & RIGHT) - !!(c.held & LEFT);
        z = !!(c.held & UP) - !!(c.held & DOWN);
    }
    float pace = dist(x, z);
    if (pace < .145f)
        x = z = 0;
    if (pace > 1) {
        x /= pace;
        z /= pace;
    }
    if (w->left && !--w->left)
        w->message = 0;
    if (w->hurt)
        --w->hurt;
    if (w->blink)
        --w->blink;
    if (w->rune)
        --w->rune;
    if (w->delay)
        --w->delay;
    if (w->spell)
        --w->spell;
    if (w->swing)
        --w->swing;
    if (w->spark)
        --w->spark;
    if (w->recoil)
        --w->recoil;
    if (w->dodge)
        --w->dodge;
    if ((c.hit & B) && !w->recoil && !w->delay && !w->dodge) {
        float yaw = pace >= .145f ? atan2f(x, z) : atan2f(w->sz - w->z, w->x - w->sx);
        w->dx = .189f * sinf(yaw);
        w->dz = .189f * cosf(yaw);
        w->dodge = 16;
        w->delay = 30;
        g->sound = WHIRL;
    }
    if ((c.held & L) && !w->dodge && !w->recoil && !w->swing && !w->spell) {
        if (w->energy > 0) {
            w->energy--;
            w->guard++;
        } else {
            w->guard = 0;
            pointOut(w, WHIRL_TIRED, 20);
        }
    } else {
        w->guard = 0;
        if (w->energy < 100)
            w->energy++;
    }
    float rate = w->recoil ? .02f : w->guard ? .054f : w->swing ? .035f : .104f;
    float dx = w->dodge ? w->dx : x * rate, dz = w->dodge ? w->dz : z * rate;
    feet(w, dx, dz);
    w->feet = fmodf(w->feet + dist(dx, dz) * 1.9f, 2 * PI);
    w->spin = dist(dx, dz) * 850;
}
// Glow reads the dry side. The first two currents at the broken wheel
// give the exposed sides for Frost. At a wall he leans back into play.
// A missed turn gives exactly one new wind-up and one last turn.
bool whirlSide(const Whorl *w) {
    if (w->hand == BRIGHT_HAND)
        return w->state == WHORL_TELL;
    return w->hand == ICE_HAND &&
           (w->state == WHORL_TURN || (w->returning && w->state == WHORL_TELL));
}
bool whorlReady(const Whorl *w) {
    if (w->hand == ICE_HAND)
        return w->state == WHORL_TURN ||
               (w->returning && w->state == WHORL_TELL && w->age >= w->duration / 3);
    return w->state == WHORL_TELL && w->age >= w->duration / (w->hand == GREEN_HAND ? 2 : 3);
}
static void expose(Game *g, bool guard) {
    Whorl *w = &g->shell;
    int longer = (w->hand == ICE_HAND && (g->p.school & LONG_FROST)) ||
                 (w->hand == BRIGHT_HAND && (g->p.school & BRIEF_GLOW));
    state(w, WHORL_OPEN, 72 + (g->opt.mode ? 0 : 32) + longer * 26);
    w->success = true;
    w->guard = w->delay = 0;
    w->spell = 12;
    w->spark = 35;
    pointOut(w, guard ? WHIRL_RUNE : WHIRL_NONE, 18);
    g->sound = w->hand == ICE_HAND ? FROST_SOUND : w->hand == GREEN_HAND ? RUSTLE : MAGIC;
}
// Input and the two lines under the clock share the same limits.
// The spell animation holds both hands even after the shell opens.
static bool busy(const Whorl *w) {
    return w->dodge || w->spell || w->delay || w->recoil;
}
static bool wrongBank(const Whorl *w) {
    return whirlSide(w) && w->kind * (w->x - w->sx) < .74f;
}
int whorlObstacle(const Game *g) {
    const Whorl *w = &g->shell;
    if (busy(w))
        return WHIRL_WAIT;
    float d = dist(w->x - w->sx, w->z - w->sz);
    if (w->state == WHORL_OPEN)
        return d > finReach(g->p.weapon) ? WHIRL_FAR : WHIRL_NONE;
    if (!whorlReady(w))
        return WHIRL_EARLY;
    if (wrongBank(w))
        return WHIRL_EDGE;
    unsigned k = g->p.school;
    float reach = w->hand == ICE_HAND ? (k & LONG_FROST ? 5.3f : 6.6f)
                  : w->hand == GREEN_HAND ? (k & ROOT_REACH ? 6.8f : 4.8f)
                                          : 6.18f;
    return d > reach ? WHIRL_FAR : WHIRL_NONE;
}
const char *whorlCue(const Game *g) {
    const Whorl *w = &g->shell;
    if (w->state == WHORL_REST) {
        if (w->hits > w->round)
            return "Free!";
        if (!w->success)
            return "Look for the next mark";
        return dist(w->x - w->sx, w->z - w->sz) < WHORL_SPACE ? "Back out past the chalk"
                                                               : "Stay out for more time";
    }
    if (w->state == WHORL_CHARGE)
        return w->hand == GREEN_HAND ? "Leap! Step clear or guard" :
               w->returning ? "Second rush! Step clear" : "Step aside or guard!";
    if (w->state == WHORL_TURN && w->hand != ICE_HAND)
        return "Wait for the next turn";
    int stop = whorlObstacle(g);
    if (stop == WHIRL_WAIT && (w->state == WHORL_OPEN || whorlReady(w)))
        return w->spell ? "Let the spell settle" : "Recover your footing";
    if (wrongBank(w))
        return w->kind > 0 ? "Go right of the shell" : "Go left of the shell";
    if (stop == WHIRL_FAR)
        return w->state == WHORL_OPEN ? "Inside the ring!" : "Get closer to the shell";
    if (w->state == WHORL_OPEN)
        return "X   Free a tooth!";
    if (w->hand == ICE_HAND) {
        if (w->returning && w->state == WHORL_TELL)
            return stop ? "He turns back. Watch!" : "A   Stop the next rush!";
        return stop ? "Dodge, then cast Frost" : "A   Ice on the turn!";
    }
    if (w->hand == GREEN_HAND)
        return stop ? "Growing before he leaps" : "R1   Hold him!";
    return stop ? "Glow on the dry side" : "Y   Shine now!";
}

static void teach(Game *g, int hand) {
    Whorl *w = &g->shell;
    int warning = whorlObstacle(g);
    if (warning == WHIRL_WAIT) {
        pointOut(w, WHIRL_WAIT, 14);
        return;
    }
    if (hand != w->hand)
        warning = WHIRL_WRONG;
    else if (w->state == WHORL_OPEN)
        warning = WHIRL_LATE;
    if (!warning)
        expose(g, false);
    else {
        pointOut(w, warning, 23);
        w->delay = 16;
        g->sound = WOOD_LOW;
    }
}
static void strikeTooth(Game *g) {
    Whorl *w = &g->shell;
    int warning = whorlObstacle(g);
    if (warning == WHIRL_WAIT) {
        pointOut(w, WHIRL_WAIT, 14);
        return;
    }
    int id = g->p.weapon;
    w->swing = 17;
    w->delay = id == SWORD   ? yardDelay(w->grip)
               : id == MAUL  ? 36
               : id == BOW   ? 39
               : id == STAFF ? 33
                             : 22;
    if (ovenRing(&g->p, id))
        w->delay += 7;
    if (w->state != WHORL_OPEN) {
        pointOut(w, WHIRL_EARLY, 24);
        g->sound = STEEL;
        return;
    }
    if (warning == WHIRL_FAR) {
        pointOut(w, WHIRL_FAR, 20);
        g->sound = WHIRL;
        return;
    }
    w->hits++;
    state(w, WHORL_REST, 43);
    pointOut(w, WHIRL_STRIKE, 43);
    w->spark = 24;
    g->sound = BELL;
}
static void touch(Game *g) {
    Whorl *w = &g->shell;
    if (w->spent || w->hurt)
        return;
    w->spent = true;
    if (w->dodge) {
        pointOut(w, WHIRL_DODGE, 26);
        return;
    }
    if (w->guard) {
        bool parry = w->guard <= parryWindow(g);
        g->sound = parry ? BELL : STEEL;
        w->energy = parry ? 100 : (int)fmaxf(0, w->energy - 34);
        w->parried = parry;
        if (!w->rune && w->hand == cuffHand(g->p.school)) {
            w->rune = CUFF_DELAY;
            expose(g, true);
            return;
        }
        pointOut(w, parry ? WHIRL_PARRY : WHIRL_GUARD, 30);
    } else {
        w->life--;
        w->hurt = 65;
        w->recoil = 13;
        pointOut(w, WHIRL_HIT, 40);
        g->sound = HURT;
        if (!w->life)
            millPage(g, MILL_REST);
    }
}
static void between(Whorl *w, float t) {
    w->sx = w->ax + (w->tx - w->ax) * t;
    w->sz = w->az + (w->tz - w->az) * t;
}
static int frostBank(float x, bool returning) {
    return x < -3.8f ? 1 : x > 3.8f ? -1 : millCurrent(returning);
}
static void throwLine(Game *g) {
    Whorl *w = &g->shell;
    w->ax = w->sx;
    w->az = w->sz;
    w->heading = atan2f(w->x - w->ax, w->z - w->az);
    float run = w->hand == ICE_HAND      ? 10.f
                : w->hand == BRIGHT_HAND ? 4.7f
                                         : dist(w->x - w->ax, w->z - w->az);
    w->tx = clamp(w->ax + run * sinf(w->heading), -5.68f, 5.68f);
    w->tz = clamp(w->az + run * cosf(w->heading), -4.32f, 4.32f);
    if (w->hand == ICE_HAND)
        w->kind = frostBank(w->returning ? w->sx : w->tx, w->returning);
    state(w, WHORL_TELL, 86 - 9 * w->round + (g->opt.mode ? 0 : 32) + (w->room ? 24 : 0));
    pointOut(w, WHIRL_NONE, 0);
    g->sound = WOOD_HIGH;
}
void whorlStep(Game *g, Cmd c) {
    Whorl *w = &g->shell;
    stride(g, c);
    w->clock = (w->clock + 1) % 360000;
    ++w->age;
    float t = clamp((float)w->age / w->duration, 0, 1);
    if (w->state == WHORL_CIRCLE)
        between(w, t * t * (3 - 2 * t));
    if (w->state == WHORL_CHARGE) {
        if (w->hand == GREEN_HAND) {
            between(w, t);
            if (t > .82f && dist(w->x - w->tx, w->z - w->tz) < 2.8f)
                touch(g);
        } else {
            between(w, 1 - (1 - t) * (1 - t));
            if (dist(w->x - w->sx, w->z - w->sz) < (w->hand == BRIGHT_HAND ? 2.67f : 1.73f))
                touch(g);
        }
        if (g->mill.mode != MILL_DUEL)
            return;
    }
    w->yaw = atan2f(w->sx - w->x, w->sz - w->z);
    if (w->state != WHORL_CHARGE) {
        float give = clamp(1.95f - dist(w->x - w->sx, w->z - w->sz), 0, .26f);
        feet(w, -give * sinf(w->yaw), -give * cosf(w->yaw));
    }
    if (w->state != WHORL_REST) {
        if (c.hit & X)
            strikeTooth(g);
        else if (c.hit & (A | Y | WONDER | R))
            teach(g, c.hit & A ? ICE_HAND : c.hit & Y ? BRIGHT_HAND : GREEN_HAND);
    }
    if (w->state == WHORL_TELL && w->age == w->duration / (w->hand == GREEN_HAND ? 2 : 3))
        g->sound = CHIME;
    if (w->age < w->duration)
        return;
    switch (w->state) {
    case WHORL_CIRCLE:
        throwLine(g);
        break;
    case WHORL_TELL:
        state(w, WHORL_CHARGE, w->hand == GREEN_HAND ? 31 : w->hand == ICE_HAND ? 24 : 32);
        g->sound = WHIRL;
        break;
    case WHORL_CHARGE:
        if (w->hand == ICE_HAND && w->returning)
            w->kind = frostBank(w->sx, true);
        state(w, WHORL_TURN,
              (w->hand == ICE_HAND ? 56 : 26) + (w->parried ? 25 : 0) + (g->opt.mode ? 0 : 24));
        if (w->hand == ICE_HAND)
            g->sound = CHIME;
        break;
    case WHORL_TURN:
        if (w->hand == ICE_HAND && !w->returning) {
            w->returning = true;
            w->parried = w->spent = w->room = false;
            throwLine(g);
            break;
        }
        // Fall through.
    case WHORL_OPEN:
        w->success = false;
        pointOut(w, WHIRL_MISS, 30);
        state(w, WHORL_REST, 37);
        break;
    case WHORL_REST:
        if (w->hits > w->round) {
            if (!w->repeat)
                spillway(g, true);
            else {
                if (w->round == 2 && !(g->p.school & WON_WHIRL)) {
                    g->p.school |= WON_WHIRL;
                    g->save = 1;
                }
                millPage(g, MILL_PRACTICE);
                g->sound = TRUE_NOTE;
            }
        } else {
            w->room = w->success && dist(w->x - w->sx, w->z - w->sz) >= WHORL_SPACE;
            w->turn ^= 1;
            circle(g);
        }
        break;
    }
}
