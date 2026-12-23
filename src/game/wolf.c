#include "game.h"
#include "hoofbeat.h"

// Dumpling's day. She isn't an opponent: she has no health, no attack and no
// place in the encounter list. While the road is dark she sleeps against the
// path. Once a lamp is lit she keeps to her den, walks out to each lit post in
// turn, sits a while, and always comes home. Nothing here is ever saved.
const Point roadPosts[ROADS] = {{33.5f, 17.9f}, {39.8f, 13.2f}, {46.2f, 12.9f}};
// The mouth of the den, then a clear place to sit under each lamp in turn.
static const Point gateway = {40.7f, 16.9f};
static const Point lampside[ROADS] = {{34.6f, 16.2f}, {38.7f, 15.1f}, {44.9f, 15}};
enum { REST_TICKS = 900, SIT_TICKS = 420, FRIENDLY = 300 };
static const float trot = 1.85f;

static Point along(const Dumpling *b) {
    return b->leg == 0 ? gateway : b->homeward ? dumplingDen : lampside[b->spot];
}
static void settle(Game *g) {
    int lit = roadsLit(&g->p);
    Point at = lit ? dumplingDen : dumplingBed;
    g->dumpling = (Dumpling){.at = at,
                           .yaw = lit ? PI : -2.25f,
                           .lie = 1,
                           .mode = lit ? AT_HOME : ON_THE_PATH,
                           .wait = REST_TICKS / 3,
                           .here = true};
}
static float ease(float now, float to, float by) {
    return now + clamp(to - now, -by, by);
}
static void walk(Game *g, float d) {
    Dumpling *b = &g->dumpling;
    Point to = along(b);
    float x = to.x - b->at.x, z = to.z - b->at.z, left = dist(x, z);
    if (left < .32f) {
        if (!b->leg) {
            b->leg = 1;
            return;
        }
        b->mode = b->homeward ? AT_HOME : BY_LAMP;
        b->wait = b->homeward ? REST_TICKS : SIT_TICKS;
        if (b->homeward)
            b->spot = (b->spot + 1) % ROADS;
        return;
    }
    // People go first. She stops well short and sits until they've passed.
    float px = g->p.x - b->at.x, pz = g->p.z - b->at.z;
    bool ahead = px * sinf(b->yaw) + pz * cosf(b->yaw) > -.3f;
    if (d < 2.4f && ahead) {
        b->mode = HELD_UP;
        b->wait = FRIENDLY;
        return;
    }
    float turn = remainderf(atan2f(x, z) - b->yaw, 2 * PI);
    b->yaw = remainderf(b->yaw + clamp(turn, -.06f, .06f), 2 * PI);
    // Get up before setting off, and slow down for a corner or a lamp post.
    float pace = b->lie > .05f || b->sit > .05f || fabsf(turn) > .9f ? 0 : trot;
    pace *= clamp(.35f + left * .5f, 0, 1);
    b->speed = ease(b->speed, pace, .05f);
    float u = b->at.x + b->speed * DT * sinf(b->yaw), v = b->at.z + b->speed * DT * cosf(b->yaw);
    if (solid(BELLBOUGH, u, v, .45f) || occupied(g, BELLBOUGH, u, v, .7f)) {
        b->speed = 0;
        return;
    }
    b->stride = nextStride(b->stride, b->speed * DT, legScale(HOUND_STEP),
                           animalEffort(HOUND_STEP, b->speed / species[HOUND].speed));
    b->at = (Point){u, v};
}
void dumplingTick(Game *g) {
    Dumpling *b = &g->dumpling;
    if (g->p.area != BELLBOUGH) {
        b->here = false;
        return;
    }
    if (!b->here)
        settle(g);
    // The day the pups are first seen is the day they start to grow.
    if (roadsLit(&g->p) && !g->p.pupDay)
        g->p.pupDay = g->p.sunrises + 1;
    float px = g->p.x - b->at.x, pz = g->p.z - b->at.z, d = dist(px, pz);
    if (b->wait > 0)
        --b->wait;
    if (b->joy > 0)
        --b->joy;
    bool walking = b->mode == TROTTING;
    if (!walking)
        b->speed = ease(b->speed, 0, .09f);
    b->lie = ease(b->lie, b->mode == ON_THE_PATH || b->mode == AT_HOME, .03f);
    b->sit = ease(b->sit, b->mode == BY_LAMP || b->mode == HELD_UP, .035f);
    // Her head follows whoever is near. Asleep on the path she opens one eye.
    float side = remainderf(atan2f(px, pz) - b->yaw, 2 * PI);
    b->look = ease(b->look, d < 6 && fabsf(side) < 2.2f ? clamp(side, -.85f, .85f) : 0, .035f);
    b->awake = ease(b->awake, b->mode != ON_THE_PATH && (b->mode != AT_HOME || d < 6) ? 1
                              : d < 3.4f || b->joy                                    ? .5f
                                                                                      : 0,
                    .025f);
    switch (b->mode) {
    case AT_HOME:
        // She stays home with her family while Dot does the rounds.
        if (!b->wait && !b->joy && d > 2.4f && !g->nightWalk.active) {
            b->spot %= roadsLit(&g->p);
            b->homeward = false;
            b->leg = 0;
            b->mode = TROTTING;
        }
        break;
    case BY_LAMP:
        if (!b->wait && !b->joy) {
            b->homeward = true;
            b->leg = 0;
            b->mode = TROTTING;
        }
        break;
    case HELD_UP:
        if (!b->joy && d > 3.1f)
            b->mode = TROTTING;
        break;
    case TROTTING:
        walk(g, d);
        break;
    default:
        break;
    }
}
const char *patDumpling(Game *g) {
    Dumpling *b = &g->dumpling;
    if (!b->here)
        settle(g);
    b->joy = FRIENDLY;
    g->sound = RUSTLE;
    if (b->mode == ON_THE_PATH)
        return "One gold eye opens. It looks at your boots, then at you. The wolf sighs, tucks in "
               "her tail and goes back to sleep.";
    int stage = pupStage(&g->p);
    if (b->mode == AT_HOME && stage == PUP_STAGES - 1)
        return "Four half grown wolves sit up very straight and try to look fierce. One of them "
               "hiccups. Dumpling leans on your knee.";
    if (b->mode == AT_HOME && stage >= 2)
        return "The pups have found their legs, and your bootlaces. Dumpling watches with one eye. "
               "She looks like somebody who could use a nap.";
    if (b->mode == AT_HOME)
        return "Dumpling lifts her chin so you can reach the good spot. Four small noses poke out "
               "to see who it is.";
    if (b->mode == TROTTING)
        b->mode = HELD_UP;
    return "You scratch behind one enormous ear. Dumpling leans on you until you nearly fall over. "
           "Thump, thump, thump goes her tail.";
}
