#include "game.h"

// Everything on this floor goes through the same clock. One unit is a
// simulation tick. The relief, the sounds and the catches share the warnings.
// Stay in the room in the save. A departure never leaves a traveler underneath.
float treadDot(int lane) {
    return (lane - 1) * TREAD_WIDTH;
}
int treadBeat(const Workshop *b) {
    return b->duration - b->clock;
}
float treadHeight(const Workshop *b, int lane) {
    if (!b->fighting && b->brake && lane == 1)
        return .09f;
    return .09f + .132f * (1 + sinf(.041f * b->time + 2.09f * lane));
}
bool treadReady(const Workshop *b, int lane) {
    return fabsf(b->x - treadDot(lane)) < .95f;
}
int treadGear(const Workshop *b, int lane) {
    return b->cog >> (lane * 2) & 3;
}
static void message(Game *g, int id, int sound) {
    workNote(&g->bench, id);
    g->sound = sound;
}
static void swing(Game *g, int phase, int ticks) {
    Workshop *b = &g->bench;
    b->phase = phase;
    b->duration = b->clock = ticks;
}
static void setUp(Game *g) {
    Workshop *b = &g->bench;
    int index = b->turn++ % 3;
    // In the hardest round the first of the pair has no pin. It can
    // still be blocked. The brass stripe shows where the real pin rises.
    b->blank = g->opt.mode == 2 && b->step == 2 && !b->side;
    b->latch = 0;
    b->lane = b->step == 0   ? (index + 1) % 3
              : b->step == 1 ? (index & 1 ? 0 : 2)
              : b->side      ? (b->lane + 2) % 3
                             : index;
    int ticks = b->step == 0 ? 84 : b->step == 1 ? 69 : b->side ? 33 : 65;
    swing(g, TREAD_WARN, ticks + (g->opt.mode ? 0 : 20));
    g->sound = b->step == 0 ? WEIGHT : b->step == 1 ? TONE_MIDDLE : TONE_TOP;
}
void treadStart(Game *g, bool fight) {
    if (g->page != WORKSHOP || g->p.area != DRILL_YARD || !(g->p.hammer & HEARD_HAMMER))
        return;
    g->bench = (Workshop){.prev = PLAY,
                          .mode = fight ? FLOOR_FIGHT : FLOOR_ROUTE,
                          .fighting = fight,
                          .z = fight ? -1.38f : TREAD_HOME,
                          .lives = 3,
                          .cog = 1 | (2 << 2) | (3 << 4)};
    if (fight)
        setUp(g);
    else
        g->sound = TONGS;
}
static void pauseTread(Game *g) {
    Workshop *b = &g->bench;
    b->page = b->mode;
    b->mode = FLOOR_REST;
    g->sound = UI;
}
static void board(Game *g) {
    int row = g->bench.fighting;
    g->bench = (Workshop){.mode = FLOOR_CHOICE, .prev = PLAY, .row = row};
    g->sound = UI;
}
static void pace(Game *g, Cmd c) {
    Workshop *b = &g->bench;
    float x = c.x, z = c.z;
    if (c.held & (LEFT | RIGHT | UP | DOWN)) {
        x = !!(c.held & RIGHT) - !!(c.held & LEFT);
        z = !!(c.held & UP) - !!(c.held & DOWN);
    }
    float size = dist(x, z);
    if (size > 1) {
        x /= size;
        z /= size;
    }
    if (size < .15f)
        x = z = 0;
    if (b->fighting && (c.hit & B) && !b->recoil && !b->rest && !b->dodge && !b->wheel) {
        b->dx = x;
        b->dz = x || z ? z : -1;
        b->dodge = 11;
        b->rest = 32;
        b->guard = b->draw = 0;
        g->sound = SWEEP;
    }
    float speed = b->recoil ? 0 : b->wheel ? .029f : b->draw || b->shield ? .058f : .096f;
    if (b->dodge) {
        x = b->dx;
        z = b->dz;
        speed = .215f;
    }
    float ox = b->x, oz = b->z;
    b->x = clamp(ox + x * speed, -TREAD_EDGE, TREAD_EDGE);
    // Stop before the gear housings, with room to read even the
    // middle arrow over a tall traveler's head.
    b->z = clamp(oz + z * speed, TREAD_HOME, b->fighting ? 1.71f : 1.0f);
    float d = dist(b->x - ox, b->z - oz);
    b->moved = d > .004f;
    if (b->moved) {
        b->stride = fmodf(b->stride + d * 3.63f, 2 * PI);
        b->yaw = atan2f(x, z);
    }
    if (b->fighting && (!b->moved || b->shield || b->draw || b->wheel))
        b->yaw = atan2f(treadDot(b->lane) - b->x, TREAD_LATCH - b->z);
}

// Every wheel clicks in quarters. Left drives itself and middle, middle
// drives itself and right, right drives all three. The gear train is
// reversible. From every arrangement there is a way home in <= 9 clicks.
static void turn(Workshop *b, int lane) {
    for (int i = 0; i < TREAD_POSTS; i++) {
        if ((lane == 0 && i == 2) || (lane == 1 && i == 0))
            continue;
        int j = 2 * i, angle = (treadGear(b, i) + 1) & 3;
        b->cog = (b->cog & ~(3 << j)) | (angle << j);
    }
}
static void inspect(Game *g, Cmd c) {
    Workshop *b = &g->bench;
    pace(g, c);
    if (c.hit & B) {
        pauseTread(g);
        return;
    }
    if (!b->brake) {
        // Sasha can take the loose cord on the safe side of the rail.
        // Without her, keep A down as the middle plate rises and falls.
        if ((c.hit & Y) && (g->p.pets & WALKIES)) {
            b->brake = 2;
            message(g, WORK_PAW, CHIME);
        } else if (c.held & A) {
            if (!treadReady(b, 1) || b->z > -1.65f)
                workNote(b, WORK_STEP);
            else if (treadHeight(b, 1) > .149f)
                workNote(b, WORK_LOW);
            else {
                b->brake = 1;
                message(g, WORK_BRAKED, TONGS);
            }
        }
        return;
    }
    if (!(c.hit & A))
        return;
    if (!b->cog) {
        if (treadReady(b, 0) && b->z < -1.66f)
            treadEnd(g, true);
        else
            workNote(b, WORK_WIND);
        return;
    }
    for (int i = 0; i < TREAD_POSTS; i++) {
        if (b->z < .28f || !treadReady(b, i))
            continue;
        turn(b, i);
        b->bolt = i;
        b->spark = 14;
        message(g, b->cog ? WORK_ROUTE : WORK_WIND, b->cog ? TONGS : CHIME);
        return;
    }
    workNote(b, WORK_ROUTE);
}

// One press down a single tread, one sweep across the middle, then
// a pair of blows a lane apart. Get clear, catch the head with a fresh
// guard, or interrupt the descending arm. A glancing block protects,
// but it can't drive the latch home.
bool treadHit(const Workshop *b) {
    return b->step == 1 ? fabsf(b->z + .43f) < 1.1f : fabsf(b->x - treadDot(b->lane)) < 1.11f;
}
float treadHead(const Workshop *b) {
    if (b->phase == TREAD_WARN)
        return .35f + .65f * clamp(treadBeat(b) / 28.f, 0, 1);
    if (b->phase == TREAD_FALL) {
        float t = treadBeat(b) / (float)b->duration;
        return 1 - t * t;
    }
    if (b->phase == TREAD_BACK)
        return .35f * treadBeat(b) / b->duration;
    return b->phase == TREAD_LOCK ? clamp(treadBeat(b) / 18.f, 0, .35f) : 0;
}

static void pin(Game *g, int why) {
    Workshop *b = &g->bench;
    swing(g, TREAD_LOCK, 46);
    b->spark = 21;
    b->guard = b->draw = b->wheel = b->latch = b->stop = 0;
    message(g, why, TRUE_NOTE);
}
static void land(Game *g) {
    Workshop *b = &g->bench;
    bool exposed = treadHit(b) && !b->dodge && !b->recoil;
    if (exposed && b->shield && b->guard && !b->blank) {
        pin(g, WORK_CATCH);
        return;
    }
    if (exposed && !b->shield) {
        b->hit = true;
        b->recoil = 22;
        b->draw = b->wheel = b->latch = 0;
        if (!--b->lives) {
            treadEnd(g, false);
            return;
        }
        message(g, WORK_BREAK, HURT);
    } else if (exposed) {
        b->block = 36;
        message(g, WORK_BLOCK, STEEL);
    } else {
        g->sound = WEIGHT;
    }
    if (b->step == 2 && !b->side) {
        b->side = 1;
        setUp(g);
    } else {
        b->side = 0;
        swing(g, TREAD_OPEN, (b->step == 1 ? 56 : 73) + (g->opt.mode ? 0 : 24));
    }
}
static void mechanism(Game *g) {
    Workshop *b = &g->bench;
    if (b->stop) {
        b->stop--;
        return;
    }
    if (--b->clock > 0)
        return;
    switch (b->phase) {
    case TREAD_WARN:
        swing(g, TREAD_FALL, b->step == 2 ? 17 : 22);
        g->sound = SWEEP;
        break;
    case TREAD_FALL:
        land(g);
        break;
    case TREAD_OPEN:
        swing(g, TREAD_BACK, 32);
        break;
    case TREAD_BACK:
        setUp(g);
        break;
    case TREAD_LOCK:
        if (++b->step == TREAD_BEATS)
            treadEnd(g, true);
        else {
            b->side = b->turn = 0;
            setUp(g);
        }
        break;
    }
}

// The arrow takes eleven ticks to cross the floor. On the first
// blow of a pair the pin moves at impact. A late arrow must never
// change direction and catch the other arm.
bool fireflyWindow(const Game *g) {
    const Workshop *b = &g->bench;
    if (b->blank || b->stop || b->bolt || !fireflyBow(&g->p) || b->z > TREAD_LATCH - FAR_RANGE ||
        !treadReady(b, b->lane))
        return false;
    if (b->phase == TREAD_WARN)
        return b->clock <= 24;
    return b->phase == TREAD_FALL && (b->step != 2 || b->side || b->clock > TREAD_FLIGHT);
}

static void loose(Game *g) {
    Workshop *b = &g->bench;
    bool full = b->draw == NOCKED + pullTime(bowLimb(&g->p));
    b->draw = 0;
    b->arrow = TREAD_FLIGHT;
    b->ax = b->x;
    b->az = b->z;
    b->cool = 18;
    g->sound = LOOSE;
    if (!full || !treadReady(b, b->lane)) {
        workNote(b, full ? WORK_AIM : WORK_WAIT);
        return;
    }
    if (b->phase == TREAD_OPEN || b->stop) {
        b->latch = 1;
    } else if (fireflyWindow(g)) {
        b->latch = 2;
        b->bolt = SHAFT_DELAY;
    } else {
        workNote(b, WORK_MISSED);
    }
}
static void hands(Game *g, Cmd c) {
    Workshop *b = &g->bench;
    const Save *p = &g->p;
    if (b->arrow && !--b->arrow && b->latch) {
        pin(g, b->latch == 2 ? WORK_FLASH : WORK_GOOD);
        return;
    }
    if (b->wheel && --b->wheel == 8) {
        if (!treadReady(b, b->lane) || b->z < .22f)
            workNote(b, WORK_CLOSE);
        else if (b->phase == TREAD_OPEN || b->stop ||
                 (!b->blank && p->weapon == MAUL && b->phase == TREAD_FALL))
            pin(g, WORK_GOOD);
        else
            workNote(b, WORK_MISSED);
        return;
    }
    b->shield = false;
    if (b->dodge || b->recoil || b->wheel || b->phase == TREAD_LOCK)
        return;
    if (b->draw) {
        if (!(c.held & SHOT))
            loose(g);
        else if (b->draw < NOCKED + pullTime(bowLimb(p)) &&
                 ++b->draw == NOCKED + pullTime(bowLimb(p)))
            g->sound = CHIME;
    } else if ((c.held & L) && !b->block) {
        b->shield = true;
        if (!b->blank && (c.hit & A) && (p->school & TUB_LESSON) && !b->frost &&
            (b->phase == TREAD_FALL || b->phase == TREAD_OPEN)) {
            b->stop = p->school & LONG_FROST ? 112 : 77;
            b->frost = 275;
            b->guard = 0;
            message(g, WORK_ICE, MAGIC);
        } else if ((c.hit & L) && !b->guard && !b->cool) {
            b->guard = parryWindow(g);
            b->cool = 26;
            g->sound = STEEL;
        }
    } else if (!b->cool && (c.hit & SHOT)) {
        b->draw = 1;
    } else if (!b->cool && (c.hit & X)) {
        b->wheel = p->weapon == MAUL                                  ? 26
                   : swordGrip(p) == QUICK_GRIP && p->weapon == SWORD ? 14
                                                                      : 18;
        b->cool = (p->weapon == MAUL ? 40 : p->weapon == SWORD ? yardDelay(swordGrip(p)) : 26)
                  + (ovenRing(p, p->weapon) ? 7 : 0);
        g->sound = SWEEP;
    }
}
void treadInput(Game *g, Cmd c) {
    Workshop *b = &g->bench;
    if (b->mode == FLOOR_REST) {
        if (c.hit & X)
            board(g);
        else if (c.hit & (START | A | B))
            b->mode = b->page;
        return;
    }
    if (b->mode == FLOOR_RESULT) {
        if (c.hit & X)
            treadStart(g, b->fighting);
        else if (c.hit & (A | B | START))
            board(g);
        return;
    }
    if (c.hit & (START | SELECT)) {
        pauseTread(g);
        return;
    }
    b->time = (b->time + 1) % 180000;
    if (b->spark)
        b->spark--;
    if (!b->fighting) {
        inspect(g, c);
        return;
    }
    if (b->guard)
        b->guard--;
    if (b->block)
        b->block--;
    if (b->dodge)
        b->dodge--;
    if (b->recoil)
        b->recoil--;
    if (b->rest)
        b->rest--;
    if (b->bolt)
        b->bolt--;
    if (b->frost)
        b->frost--;
    if (b->cool)
        b->cool--;
    pace(g, c);
    hands(g, c);
    mechanism(g);
}
