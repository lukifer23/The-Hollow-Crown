#include "game.h"

// Turnspit tracks the warm wax in the mailbag. His head and feet show
// the line he's chosen. The forked trail locks before he starts moving.
// Catch the charge, or go round him as he gathers breath for a tail sweep.
// A single opening can lift just one catch from the harness.
enum {
    MAIL_LINE,
    LOOK_TWICE,
    LAST_BEND,
    CATCH_NOW,
    MISSED_POST,
    HIT_COAT,
    CAUGHT_DOG,
    BARE_SIDE,
    TOO_FAR_BACK,
    HOT_COLLAR,
    TAIL_COMING,
    LAST_TIN,
    COLD_TRACK,
    IN_THE_LIGHT,
    HEDGE_UP,
    HEDGE_DOWN,
    ASH_UNTAUGHT,
    HAND_BUSY,
    DRAW_AGAIN,
    FIRST_PIN,
    SECOND_PIN,
    FOOTPRINTS,
    HOLD_LATE,
    ASH_PREMATURE,
    ON_THE_WRONG_SIDE
};
static const char *const calls[] = {"Stand between him and Sennet.",
                                    "Two paws up. A late turn!",
                                    "Low head. A short run!",
                                    "Catch him with L as he meets you.",
                                    "A tin lost! Stay on the bright line.",
                                    "A burn. Step behind his shoulder.",
                                    "Caught! Let go of L. Strike now.",
                                    "Side open. Get past his front feet.",
                                    "Move nearer for a clear strike.",
                                    "Hard brass. Wait for the catch.",
                                    "Tail coming round! Out of the circle.",
                                    "Last tin! Keep him off the post.",
                                    "Frost slows the charge.",
                                    "Glow shows a catch through brass.",
                                    "Roots around the bag for one rush.",
                                    "Roots caught him. Move round!",
                                    "Learn that hand first.",
                                    "Let your hand rest.",
                                    "Draw to the chime. Then let go.",
                                    "One off. Two catches left.",
                                    "Two off. Last one!",
                                    "Sasha's barking at the new line.",
                                    "Hold L a little later.",
                                    "Too soon. Wait for him to stop.",
                                    "Get behind his front feet."};
const char *turnMemo(const Game *g) {
    const Turnspit *u = &g->bake.dog;
    return u->notice ? calls[u->memo] : NULL;
}

static void call(Game *g, int line, int sound) {
    Turnspit *u = &g->bake.dog;
    u->memo = line;
    u->notice = 81;
    g->sound = sound;
}

static void tick(int *t) {
    if (*t)
        --*t;
}

int turnWarn(const Game *g) {
    const Turnspit *u = &g->bake.dog;
    return (u->round == 0 ? 98 : u->round == 1 ? 119 : 73) + (g->opt.mode ? 0 : 28);
}

int turnRest(const Game *g) {
    return (g->bake.dog.intercepted ? 113 : 86) + (g->opt.mode ? 0 : 23);
}

float turnReach(const Save *p) {
    return p->weapon == MAUL    ? 2.39f
           : p->weapon == STAFF ? 3.27f
           : p->weapon == BOW   ? 7.8f + .2f * stringExtra(bowLimb(p))
                                : 2.13f;
}

// Chest armour shades the leading third. The chain is bare on both
// flanks and the back. A true catch brings his chin up off the links.
bool turnBare(const Game *g) {
    const Turnspit *u = &g->bake.dog;
    if (u->cracked || (u->state != HOUND_OPEN && u->state != HOUND_BREATHE))
        return false;
    float x = u->x - u->dogX, z = u->z - u->dogZ;
    return u->intercepted || u->glow || x * sinf(u->face) + z * cosf(u->face) <= .29f * dist(x, z);
}

static void startState(Turnspit *u, int state) {
    u->state = state;
    u->age = 0;
    u->fromX = u->dogX;
    u->fromZ = u->dogZ;
}

static float mailbox(int round) {
    return round == 1 ? -2.94f : round == 2 ? 3.18f : 0;
}

static void ready(Game *g) {
    Turnspit *u = &g->bake.dog;
    startState(u, HOUND_LOCK);
    u->cracked = u->intercepted = false;
    u->targetX = mailbox(u->round);
    u->targetZ = -3.11f;
    u->face = atan2f(u->targetX - u->dogX, u->targetZ - u->dogZ);
    call(g, MAIL_LINE + u->round, u->round == 1 ? TONE_HIGH : WOOD_LOW);
}

void turnBegin(Game *g) {
    ashPage(g, ASH_RUN);
    g->bake.dog = (Turnspit){.lives = g->opt.mode ? 3 : 5,
                             .tins = g->opt.mode ? 3 : 4,
                             .nails = HOUND_NAILS,
                             .dogX = -2.12f,
                             .dogZ = 3.02f,
                             .z = -2.1f};
    ready(g);
}

static void ashSpell(Game *g, int which, bool cuff) {
    Turnspit *u = &g->bake.dog;
    unsigned k = g->p.school;
    if (!handLearned(k, which)) {
        call(g, ASH_UNTAUGHT, WOOD_LOW);
        return;
    }
    if (!cuff && u->cool) {
        call(g, HAND_BUSY, WOOD_LOW);
        return;
    }
    if (cuff)
        u->ward = CUFF_DELAY;
    else {
        u->cool = g->p.weapon == STAFF ? 143 : 218;
        u->cast = 16;
    }
    u->school = which;
    if (which == ICE_HAND)
        u->frost = k & LONG_FROST ? 290 : 181;
    else if (which == BRIGHT_HAND)
        u->glow = k & BRIEF_GLOW ? 214 : 147;
    else
        u->vine = k & ROOT_REACH ? 335 : 235;
    call(g, COLD_TRACK + which,
         which == ICE_HAND      ? FROST_SOUND
         : which == BRIGHT_HAND ? MAGIC
                                : RUSTLE);
}

static void caught(Game *g) {
    Turnspit *u = &g->bake.dog;
    u->intercepted = true;
    u->spark = 23;
    u->safe = 46;
    u->guard = 0;
    int hand = cuffHand(g->p.school);
    if (hand >= 0 && !u->ward)
        ashSpell(g, hand, true);
    call(g, CAUGHT_DOG, STEEL);
}

static void scald(Game *g, bool post) {
    Turnspit *u = &g->bake.dog;
    u->scorch = true;
    if (post) {
        --u->tins;
        call(g, u->tins == 1 ? LAST_TIN : MISSED_POST, HURT);
    } else {
        --u->lives;
        call(g, u->guard ? HOLD_LATE : HIT_COAT, HURT);
        u->stun = 18;
        u->flash = 24;
        u->safe = 58;
        u->swung = u->guard = u->draw = 0;
    }
    if (!u->lives || !u->tins)
        ashPage(g, ASH_LOST);
}

static void priseCatch(Game *g, Cmd c) {
    Turnspit *u = &g->bake.dog;
    Save *p = &g->p;
    if (u->delay || u->guard || u->dodge || u->stun || u->cast)
        return;
    if (c.hit & (A | Y | R)) {
        u->draw = 0;
        ashSpell(g, c.hit & A ? ICE_HAND : c.hit & Y ? BRIGHT_HAND : GREEN_HAND, false);
        return;
    }
    int w = p->weapon;
    if (w == BOW) {
        int full = pullTime(bowLimb(p));
        if (c.held & X) {
            if (u->draw < 120)
                ++u->draw;
            if (u->draw == full)
                g->sound = WOOD_HIGH;
            return;
        }
        int draw = u->draw;
        u->draw = 0;
        if (!draw)
            return;
        if (draw < full) {
            call(g, DRAW_AGAIN, WOOD_LOW);
            return;
        }
        u->bolt = 12;
    } else if (!(c.hit & X))
        return;
    u->delay = w ? weaponDelay(p, w) : 24;
    u->swung = w == MAUL ? 24 : w == BOW ? 11 : 16;
    if (dist(u->x - u->dogX, u->z - u->dogZ) > turnReach(p)) {
        call(g, TOO_FAR_BACK, WHIRL);
        return;
    }
    // The hammer can arrest a rush head on, but the time to recover
    // leaves fewer steps to reach the open catch.
    if (w == MAUL && u->state == HOUND_RUN && u->age > 2) {
        startState(u, HOUND_OPEN);
        u->intercepted = true;
        call(g, CAUGHT_DOG, STEEL);
        return;
    }
    if (!turnBare(g)) {
        int why = u->cracked                  ? HOT_COLLAR
                  : u->state == HOUND_BREATHE ? ON_THE_WRONG_SIDE
                                              : ASH_PREMATURE;
        call(g, why, STEEL);
        return;
    }
    u->cracked = true;
    u->spark = 26;
    if (!--u->nails)
        ashCross(g, true);
    else
        call(g, u->nails == 2 ? FIRST_PIN : SECOND_PIN, SHATTER_SOUND);
}

static void move(Game *g, Cmd c) {
    Turnspit *u = &g->bake.dog;
    tick(&u->notice);
    tick(&u->stun);
    tick(&u->safe);
    tick(&u->swung);
    tick(&u->delay);
    tick(&u->bolt);
    tick(&u->flash);
    tick(&u->dodge);
    tick(&u->cast);
    tick(&u->cool);
    tick(&u->spark);
    tick(&u->ward);
    tick(&u->frost);
    tick(&u->glow);
    tick(&u->vine);
    tick(&u->helper);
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
    if ((c.hit & B) && !u->delay && !u->stun && !u->cast && !u->dodge) {
        u->draw = 0;
        u->dodge = 14;
        u->delay = 34;
        u->dx = n < .145f ? (u->x > 0 ? -.18f : .18f) : x * .203f;
        u->dz = z * .203f;
        g->sound = WHIRL;
    }
    if ((c.held & L) && !(u->stun || u->cast || u->swung || u->dodge)) {
        if (u->guard < 240)
            ++u->guard;
        u->draw = 0;
    } else
        u->guard = 0;
    float speed = u->stun ? 0 : u->swung ? .028f : u->draw || u->guard ? .052f : .097f;
    float a = u->x, b = u->z;
    u->x = clamp(a + (u->dodge ? u->dx : x * speed), -5.44f, 5.44f);
    u->z = clamp(b + (u->dodge ? u->dz : z * speed), -3.97f, 3.82f);
    // Leave room for the riveted shoulder while walking around it.
    if (u->state == HOUND_BREATHE || u->state == HOUND_OPEN || u->state == HOUND_LOCK) {
        float dx = u->x - u->dogX, dz = u->z - u->dogZ, gap = dist(dx, dz);
        if (gap < 1.09f) {
            if (gap < .001f)
                dx = gap = 1;
            u->x = clamp(u->dogX + dx * 1.09f / gap, -5.44f, 5.44f);
            u->z = clamp(u->dogZ + dz * 1.09f / gap, -3.97f, 3.82f);
        }
    }
    float shift = dist(u->x - a, u->z - b);
    u->pace += .28f * (shift - u->pace);
    u->stride = fmodf(u->stride + shift * 1.91f, PI * 2);
    if (shift > .012f)
        u->heading = atan2f(u->x - a, u->z - b);
}

static void runAt(Game *g) {
    Turnspit *u = &g->bake.dog;
    float speed = u->round == 2 ? .211f : .176f;
    if (u->frost)
        speed *= .54f;
    float dx = u->targetX - u->dogX, dz = u->targetZ - u->dogZ;
    float gap = dist(dx, dz);
    float step = gap > speed ? speed / gap : 1;
    u->dogX += dx * step;
    u->dogZ += dz * step;
    u->trail += speed;
    bool onLine = dist(u->dogX - u->x, u->dogZ - u->z) < 1.21f && !u->dodge && !u->safe;
    if (onLine && u->guard && u->guard <= woodWindow(g)) {
        caught(g);
        startState(u, HOUND_OPEN);
    } else if (u->vine && gap < 1.49f) {
        u->vine = 0;
        startState(u, HOUND_BREATHE);
        call(g, HEDGE_DOWN, RUSTLE);
    } else if (onLine) {
        scald(g, false);
        startState(u, HOUND_BREATHE);
    } else if (step == 1) {
        scald(g, true);
        startState(u, HOUND_BREATHE);
    }
}

static void across(Game *g) {
    Turnspit *u = &g->bake.dog;
    if (++u->age > 600)
        u->age = 600;
    switch (u->state) {
    case HOUND_LOCK:
        // On the middle pass he changes which end of the post he
        // wants. There is a full second to follow the new line.
        if (u->round == 1 && u->age == 39) {
            u->targetX = 1.76f;
            u->face = atan2f(u->targetX - u->dogX, u->targetZ - u->dogZ);
            if (g->p.pets & WALKIES) {
                u->helper = 64;
                call(g, FOOTPRINTS, SHEPHERD_CALL);
            } else
                call(g, LOOK_TWICE, WOOD_HIGH);
        }
        if (u->age == turnWarn(g) - 31)
            call(g, CATCH_NOW, TONE_HIGH);
        if (u->age >= turnWarn(g)) {
            startState(u, HOUND_RUN);
            g->sound = ROAR;
        }
        return;
    case HOUND_RUN:
        runAt(g);
        return;
    case HOUND_BREATHE:
    case HOUND_OPEN:
        if (!u->cracked && u->age == 39)
            call(g, BARE_SIDE, WOOD_LOW);
        if (u->age == turnRest(g) - 35)
            call(g, TAIL_COMING, TONE_MIDDLE);
        if (u->age >= turnRest(g)) {
            startState(u, HOUND_ARC);
            float reach = u->round == 2 ? 3.54f : 2.81f;
            if (!u->dodge && !u->safe && dist(u->x - u->dogX, u->z - u->dogZ) < reach) {
                if (u->guard && u->guard <= woodWindow(g))
                    caught(g);
                else
                    scald(g, false);
            } else
                g->sound = SWEEP;
        }
        return;
    case HOUND_ARC:
        if (u->age >= 22) {
            u->round = (u->round + 1) % 3;
            startState(u, HOUND_WALK);
        }
        return;
    case HOUND_WALK: {
        float target = u->round == 0 ? -2.12f : u->round == 1 ? 3.54f : -3.65f;
        float t = clamp(u->age / 69.f, 0, 1);
        u->dogX = u->fromX + (target - u->fromX) * t;
        u->dogZ = u->fromZ + (3.02f - u->fromZ) * t;
        u->face = atan2f(target - u->fromX, 3.02f - u->fromZ);
        u->trail += .132f;
        if (t >= 1)
            ready(g);
        return;
    }
    }
}

void turnInput(Game *g, Cmd c) {
    Turnspit *u = &g->bake.dog;
    if (c.hit & (START | SELECT)) {
        ashPage(g, ASH_HOLD);
        return;
    }
    u->clock = (u->clock + 1) % 60000;
    u->trail = fmodf(u->trail, 160);
    move(g, c);
    priseCatch(g, c);
    if (g->bake.mode == ASH_RUN)
        across(g);
}
