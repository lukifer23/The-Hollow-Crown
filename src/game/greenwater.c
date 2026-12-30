#include "game.h"

// One continuous swim, with the shell of the old shop on the west and
// the school balcony to the east. Depth grows down. The same bounds
// supply the masonry and the collision volumes.
const DiveGoal diveGoals[DIVE_GOALS] = {{-6.3f, 2.46f, 4, "Basket shop"},
                                        {0, 11.16f, 8, "Actors' stair"},
                                        {6.44f, -.27f, 7, "Balcony"}};
const SunkenBlock ruins[] = {
    {0, 3.46f, 1.28f, 1.29f, 3.22f},          {-6.32f, 3.22f, 2.086f, 1.803f, 5.432f},
    {6.45f, 1.316f, 1.986f, 1.998f, 8.261f},  {-6.91f, -4.36f, 1.35f, 1.11f, 7.23f},
    {6.894f, 7.959f, 1.513f, 1.339f, 4.624f}, {-5.157f, 9.79f, 1.22f, .737f, 6.428f}};
const int ruinCount = COUNT(ruins);
bool swimClear(float x, float z, float depth) {
    if (fabsf(x) > 9.74f || z > 11.86f || z < -6.14f || depth < 1 || depth > 9.66f)
        return false;
    for (int i = 0; i < ruinCount; i++) {
        const SunkenBlock *b = ruins + i;
        if (depth > b->top - .59f && fabsf(x - b->x) < b->w + .517f &&
            fabsf(z - b->z) < b->d + .729f)
            return false;
    }
    return true;
}
float greenCurrent(float z, float depth) {
    float reach = clamp(2.4f - fabsf(z - 7.533f), 0, 1);
    return reach * clamp(depth - 4, 0, 1) * 1.764f;
}
void diveIn(Game *g) {
    g->green = (GreenWater){.chosen = (g->p.curtain & HAS_SPOOL) ? DOWN_THEATER : DOWN_WIRE,
                            .z = -5.317f,
                            .depth = 1.22f};
    theaterPage(g, BELOW_WATER);
    g->sound = SPLASH;
}
int nearDiveGoal(const GreenWater *d) {
    for (int i = 0; i < DIVE_GOALS; i++) {
        const DiveGoal *t = diveGoals + i;
        if (fabsf(d->depth - t->depth) < 1.1f && dist(d->x - t->x, d->z - t->z) < 1.751f)
            return i;
    }
    return -1;
}
static void reachFor(Game *g, int at) {
    GreenWater *d = &g->green;
    Save *p = &g->p;
    if (at == DOWN_THEATER && (p->curtain & LIFELINE)) {
        toFootlights(g);
        return;
    }
    unsigned found = at == DOWN_SCRIPT ? PROMPT_CARD : at == DOWN_WIRE ? REED_SPOOL : 0;
    // If Teasel already sold you one, this one stays in the shop.
    bool newItem = found && !(p->curtain & (found == REED_SPOOL ? HAS_SPOOL : found));
    if (newItem) {
        p->curtain |= found;
        g->save = 1;
    }
    d->chosen = at;
    theaterPage(g, DIVER_FOUND);
    d->message = newItem;
    g->sound = newItem ? TRUE_NOTE : GLASS_CALL;
}
bool canHook(const GreenWater *d) {
    return d->z > 5.616f && d->z < 10.451f && d->depth > 5.45f && fabsf(d->x) < 3.28f;
}
static void steer(Game *g, Cmd c) {
    GreenWater *d = &g->green;
    int near = nearDiveGoal(d);
    if (d->hold > 0)
        --d->hold;
    if (c.hit & Y) {
        d->chosen = (d->chosen + 1) % DIVE_GOALS;
        d->hold = 0;
        g->sound = UI;
    }
    if ((c.hit & A) && near >= 0) {
        reachFor(g, near);
        return;
    }
    if (c.hit & A) {
        if (canHook(d) && (g->p.curtain & LIFELINE)) {
            d->turn = 1;
            d->hold = 0;
            d->side = d->swim = d->sink = 0;
            g->sound = LOOSE;
        } else {
            d->hold = 109;
            g->sound = HUSH_PLOP;
        }
    }
    if (d->turn) {
        // All three axes run together. The entire channel between the
        // arch and the far lip of the chimney is clear at this depth.
        float x = -d->x, z = 11.16f - d->z, y = 8 - d->depth;
        float scale = fminf(1, .094f / fmaxf(.001f, sqrtf(x * x + z * z + y * y)));
        d->x += x * scale;
        d->z += z * scale;
        d->depth += y * scale;
        d->face *= .93f;
        d->kick += .079f;
        if (scale == 1) {
            d->turn = 0;
            g->sound = TONE_TOP;
        }
        return;
    }
    float x = c.x, z = c.z;
    if (c.held & (LEFT | RIGHT))
        x = !!(c.held & RIGHT) - !!(c.held & LEFT);
    if (c.held & (UP | DOWN))
        z = !!(c.held & UP) - !!(c.held & DOWN);
    float mag = dist(x, z);
    if (mag < .155f)
        x = z = 0;
    float speed = (c.held & SPRINT ? 5.1f : 3.83f) / fmaxf(1, mag);
    d->side += (x * speed - d->side) * .156f;
    d->swim += (z * speed - d->swim) * .156f;
    d->sink += ((!!(c.held & R) - !!(c.held & L)) * 3.49f - d->sink) * .219f;
    float flow = greenCurrent(d->z, d->depth);
    float tx = d->x + (d->side + flow) * DT, tz = d->z + d->swim * DT, h = d->depth + d->sink * DT;
    if (swimClear(tx, d->z, d->depth))
        d->x = tx;
    else
        d->side = 0;
    if (swimClear(d->x, tz, d->depth))
        d->z = tz;
    else
        d->swim = 0;
    if (swimClear(d->x, d->z, h))
        d->depth = h;
    else
        d->sink = 0;
    if (x || z) {
        float delta = atan2f(x, z) - d->face;
        d->face += atan2f(sinf(delta), cosf(delta)) * .184f;
        if (fabsf(d->face) > PI)
            d->face -= copysignf(2 * PI, d->face);
    }
    d->kick =
        fmodf(d->kick + .026f + dist(d->side, d->swim) * .026f + fabsf(d->sink) * .013f, 2 * PI);
    if (near < 0 && nearDiveGoal(d) >= 0)
        g->sound = TONE_HIGH;
}

void greenSwim(Game *g, Cmd c) {
    steer(g, c);
    GreenWater *d = &g->green;
    // The hook stops all three velocities at once. Bring the shoulders
    // round over several ticks without delaying the hook or the landing.
    float speed = d->turn ? 1 : clamp(dist(d->side, d->swim) * .261f, 0, 1);
    float dive = .83f * speed + .131f * d->sink;
    d->pitch += clamp((dive - d->pitch) * .195f, -.067f, .067f);
    d->pull = clamp(d->pull + (d->turn ? .09375f : -.078125f), 0, 1);
}
