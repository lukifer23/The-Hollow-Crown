#include "game.h"

// Three lengths of chain, not a second health bar. Cutting the knot
// before the downbeat interrupts a whole attack. A pillar stops both
// the current and a charge. The arc on the floor never changes aim
// once the mouth closes. A miss always buys a quiet beat.
static const char *const warnings[] = {[WARN_NONE] = "",
                                       [WARN_CLOSER] = "Too far. Come within the small ring.",
                                       [WARN_DODGE] = "Clear!",
                                       [WARN_BREATH] = "Wait for the gills to open.",
                                       [WARN_COOLDOWN] = "Wait for your hand to come back.",
                                       [WARN_HIT] = "A lamp went out. Get behind a pillar.",
                                       [WARN_CATCH] = "Guard! Strike before the fish turns.",
                                       [WARN_PILLAR] = "Hit the pillar! Go round it and strike.",
                                       [WARN_SPENT] = "Guard down. Let it recover.",
                                       [WARN_LOW] = "Held. Try raising the guard a little later.",
                                       [WARN_STEADY] = "One end free. Now the other one!"};
const char *finWarning(int n) {
    return warnings[n];
}
float finReach(int id) {
    return id == BOW     ? 6.5f
           : id == STAFF ? 4.24f
           : id == MAUL  ? 2.57f
           : id == SWORD ? 2.91f
                         : 2.73f;
}
int finLength(int n, int state) {
    switch (state) {
    case FIN_RISE:
        return 78 - 9 * n;
    case FIN_DRAG:
        return 74 - 8 * n;
    case FIN_BREATH:
        return 50 - 9 * n;
    case FIN_LASH:
        return 53 - 8 * n;
    case FIN_SWEEP:
        return 64 - 8 * n;
    case FIN_DASH:
        return 29 - 5 * n;
    case FIN_REST:
        return 86 - 10 * n;
    default:
        return 52;
    }
}
static void tell(Singer *s, int n, int duration) {
    s->warning = n;
    s->notice = duration;
}
static bool post(float x, float z, float r) {
    return dist(fabsf(x) - 3.91f, z - 3.05f) < .695f + r;
}
bool safeAtPillar(float x, float z, float tx, float tz) {
    float dx = tx - x, dz = tz - z, dd = dx * dx + dz * dz;
    if (dd < .001f)
        return false;
    for (int i = -1; i <= 1; i += 2) {
        float u = 3.91f * i - x, v = 3.05f - z;
        float t = clamp((u * dx + v * dz) / dd, 0, 1);
        if (dist(u - t * dx, v - t * dz) < .742f)
            return true;
    }
    return false;
}
static void moveFeet(Singer *s, float dx, float dz) {
    float x = clamp(s->x + dx, -5.803f, 5.803f);
    float z = clamp(s->z + dz, -3.87f, 5.87f);
    if (!post(x, s->z, .346f))
        s->x = x;
    if (!post(s->x, z, .346f))
        s->z = z;
}
// This is the exact line shown to the player throughout the wind-up.
// A fast dash can cover half a metre in a tick. Stop at the near edge
// of a pillar even if the end of the step lies beyond the post.
static void lineUp(Singer *s) {
    float angle = atan2f(s->x - s->fx, s->z - s->fz);
    float dx = sinf(angle), dz = cosf(angle);
    s->endX = s->fx;
    s->endZ = s->fz;
    s->blocked = false;
    for (int i = 0; i < 216; i++) {
        float x = s->endX + dx * .056f, z = s->endZ + dz * .056f;
        if (fabsf(x) > 5.61f || z < -3.58f || z > 5.62f)
            break;
        if (post(x, z, .431f)) {
            s->blocked = true;
            break;
        }
        s->endX = x;
        s->endZ = z;
    }
}
static void change(Game *g, int state) {
    Singer *s = &g->fin;
    int n = houseRound(g->p.curtain);
    s->state = state;
    s->length = finLength(n, state);
    s->age = 0;
    s->fromX = s->fx;
    s->fromZ = s->fz;
    if (state == FIN_RISE) {
        // The fish slides beneath the planks to return to a pipe.
        s->endX = (s->turn % 2 ? 1 : -1) * (n == 1 ? 1.41f : 1.82f);
        s->endZ = n == 1 ? 1.71f : 2.802f;
        s->cut = s->braced = s->blocked = s->exposed = false;
        g->sound = HORN_LOW;
    } else if (state == FIN_BREATH)
        g->sound = GLASS_CALL;
    else if (state == FIN_DRAG)
        g->sound = WHIRL;
    else if (state == FIN_SWEEP)
        g->sound = DOWNSTROKE;
    else if (state == FIN_LASH) {
        lineUp(s);
        g->sound = ROAR;
    } else if (state == FIN_DASH) {
        g->sound = SWEEP;
        s->cut = false;
    } else if (state == FIN_WIN)
        g->sound = SHATTER_SOUND;
}
void finBegin(Game *g) {
    g->fin = (Singer){.x = 0,
                      .z = -2.889f,
                      .fx = 0,
                      .fz = 5.79f,
                      .heading = PI,
                      .lives = 3,
                      .grit = 100,
                      .clean = true};
    theaterPage(g, STAGE_FIGHT);
    change(g, FIN_RISE);
}
static void knock(Game *g) {
    Singer *s = &g->fin;
    if (s->cut)
        return;
    s->cut = true;
    if (s->dodge || s->hurt) {
        tell(s, WARN_DODGE, 32);
        return;
    }
    if (s->shield && s->grit >= 18) {
        s->grit -= 18;
        g->sound = STEEL;
        if (s->shield <= parryWindow(g)) {
            s->braced = true;
            s->recover = 0;
            tell(s, WARN_CATCH, 59);
        } else
            tell(s, WARN_LOW, 48);
        return;
    }
    s->hurt = 49;
    s->clean = false;
    s->charge = s->reel = 0;
    --s->lives;
    g->sound = HURT;
    float away = atan2f(s->x - s->fx, s->z - s->fz);
    for (int i = 0; i < 9; i++)
        moveFeet(s, sinf(away) * .122f, cosf(away) * .122f);
    tell(s, WARN_HIT, 53);
    if (s->lives <= 0)
        theaterPage(g, STAGE_REST);
}
static void aim(Game *g, Cmd c) {
    Singer *s = &g->fin;
    float x = c.x, z = c.z;
    if (c.held & (LEFT | RIGHT | UP | DOWN)) {
        x = !!(c.held & RIGHT) - !!(c.held & LEFT);
        z = !!(c.held & UP) - !!(c.held & DOWN);
    }
    float speed = dist(x, z);
    if (speed < .145f)
        x = z = 0;
    else if (speed > 1) {
        x /= speed;
        z /= speed;
    }
    if (s->notice && !--s->notice)
        s->warning = 0;
    if (s->hurt)
        --s->hurt;
    if (s->recover)
        --s->recover;
    if (s->reel)
        --s->reel;
    if (s->charge)
        --s->charge;
    if (s->dodge)
        --s->dodge;
    if ((c.hit & B) && !s->recover && !s->dodge && !s->reel) {
        float angle = speed >= .145f ? atan2f(x, z) : atan2f(s->fz - s->z, s->x - s->fx);
        s->dx = sinf(angle) * .157f;
        s->dz = cosf(angle) * .157f;
        s->dodge = 16;
        s->recover = 32;
        g->sound = WHIRL;
    }
    if ((c.held & L) && !s->dodge && !s->reel && !s->recover) {
        if (s->grit > 0) {
            ++s->shield;
            --s->grit;
        } else {
            s->shield = 0;
            tell(s, WARN_SPENT, 27);
        }
    } else {
        s->shield = 0;
        if (s->grit < 100)
            s->grit++;
    }
    float rate = s->charge ? .026f : s->shield ? .043f : .09f;
    float dx = s->dodge ? s->dx : x * rate, dz = s->dodge ? s->dz : z * rate;
    s->move = (int)clamp(dist(dx, dz) * 1100, 0, 100);
    s->step = fmodf(s->step + dist(dx, dz) * 1.721f, 2 * PI);
    if (s->state == FIN_DRAG && !s->dodge && !safeAtPillar(s->x, s->z, s->fx, s->fz)) {
        float pull = s->shield ? .012f : .062f;
        float t = pull / fmaxf(.73f, dist(s->fx - s->x, s->fz - s->z));
        dx += t * (s->fx - s->x);
        dz += t * (s->fz - s->z);
    }
    moveFeet(s, dx, dz);
    s->face = atan2f(s->fx - s->x, s->fz - s->z);
    if (s->state != FIN_DASH && s->state != FIN_RISE) {
        // Even under suction a hook and two outstretched arms fit
        // between the mouth and the traveler. No jitter at rest.
        float give = clamp(1.94f - dist(s->fx - s->x, s->fz - s->z), 0, .216f);
        moveFeet(s, -give * sinf(s->face), -give * cosf(s->face));
    }
}
static void cut(Game *g) {
    Singer *s = &g->fin;
    int n = houseRound(g->p.curtain);
    if (!(s->state == FIN_BREATH || (s->state == FIN_REST && s->exposed))) {
        tell(s, WARN_BREATH, 29);
        return;
    }
    if (dist(s->x - s->fx, s->z - s->fz) > finReach(g->p.weapon) ||
        safeAtPillar(s->x, s->z, s->fx, s->fz)) {
        tell(s, WARN_CLOSER, 28);
        return;
    }
    ++s->hits;
    if (n == 2 && s->hits == 1) {
        tell(s, WARN_STEADY, 76);
        ++s->turn;
        change(g, FIN_RISE);
        g->sound = STEEL;
        return;
    }
    change(g, FIN_WIN);
}
static void strikeNote(Game *g, Cmd c) {
    Singer *s = &g->fin;
    const Save *p = &g->p;
    if (c.hit & X) {
        if (!s->recover && !s->shield && !s->dodge) {
            s->charge = p->weapon == MAUL ? 10 : p->weapon == BOW ? 5 : 3;
            s->reel = 15;
            s->recover = p->weapon ? weaponDelay(p, p->weapon) : 27;
            g->sound = p->weapon == BOW ? LOOSE : STEEL;
        } else if (!s->warning)
            tell(s, WARN_COOLDOWN, 14);
    }
    if (s->charge == 1)
        cut(g);
}
static void sweep(Game *g) {
    Singer *s = &g->fin;
    if (dist(s->x - s->fx, s->z - s->fz) < 3.69f && !safeAtPillar(s->x, s->z, s->fx, s->fz))
        knock(g);
    if (g->green.mode != STAGE_FIGHT)
        return;
    if (s->braced) {
        s->endX = s->fx;
        s->endZ = s->fz;
        s->exposed = true;
        change(g, FIN_REST);
    } else
        change(g, FIN_DRAG);
}
void finTick(Game *g, Cmd c) {
    Singer *s = &g->fin;
    int n = houseRound(g->p.curtain);
    ++s->age;
    if (s->state == FIN_WIN) {
        if (s->age >= s->length) {
            if (n == 2 && s->clean)
                g->p.curtain |= SINGER_BADGE;
            houseRelease(g, true);
        }
        return;
    }
    aim(g, c);
    strikeNote(g, c);
    if (s->state == FIN_WIN)
        return;
    float u = (float)s->age / s->length;
    if (s->state != FIN_LASH && s->state != FIN_DASH) {
        float turn = atan2f(s->x - s->fx, s->z - s->fz) - s->heading;
        s->heading += clamp(atan2f(sinf(turn), cosf(turn)), -.124f, .124f);
    } else
        s->heading = atan2f(s->endX - s->fromX, s->endZ - s->fromZ);
    if (s->state == FIN_REST && s->braced && s->age <= 10) {
        float left = (10 - s->age) * .1f;
        s->fx = s->endX + (s->fromX - s->endX) * left * left;
        s->fz = s->endZ + (s->fromZ - s->endZ) * left * left;
    }
    if (s->state == FIN_RISE || s->state == FIN_DASH) {
        if (s->state == FIN_RISE)
            u = u * u * (3 - 2 * u);
        s->fx = s->fromX + (s->endX - s->fromX) * u;
        s->fz = s->fromZ + (s->endZ - s->fromZ) * u;
        if (s->state == FIN_DASH && !s->cut && dist(s->x - s->fx, s->z - s->fz) < 1.283f) {
            knock(g);
            if (g->green.mode != STAGE_FIGHT)
                return;
            if (s->braced) {
                // Set her back along water she actually crossed. Never
                // shove her through a post or the edge of the boards.
                float length = dist(s->fx - s->fromX, s->fz - s->fromZ);
                float give = .782f / fmaxf(.782f, length);
                s->endX = s->fx + give * (s->fromX - s->fx);
                s->endZ = s->fz + give * (s->fromZ - s->fz);
                s->exposed = true;
                change(g, FIN_REST);
                return;
            }
        }
    }
    if (s->age < s->length)
        return;
    switch (s->state) {
    case FIN_RISE:
        if (n == 1 && !(s->turn & 1))
            change(g, FIN_LASH);
        else if (n == 2 && !(s->turn & 1))
            change(g, FIN_SWEEP);
        else
            change(g, FIN_DRAG);
        break;
    case FIN_SWEEP:
        sweep(g);
        break;
    case FIN_DRAG:
        change(g, FIN_BREATH);
        break;
    case FIN_BREATH:
        change(g, FIN_LASH);
        break;
    case FIN_LASH:
        change(g, FIN_DASH);
        break;
    case FIN_DASH:
        s->exposed = s->blocked;
        if (s->blocked) {
            tell(s, WARN_PILLAR, 66);
            g->sound = WOOD_LOW;
        }
        change(g, FIN_REST);
        break;
    case FIN_REST:
        ++s->turn;
        change(g, FIN_RISE);
        break;
    }
}
