#include "game.h"

const AnimalKind kinds[] = {
    [MEADOW_HARE] = {"Meadow hare", "The lane into Brindlewick and the grass by Ivi's pear tree.",
                     "A hare beats the ground with its heels to test the heat. A warm patch means "
                     "a buried lamp. The village grew up over a warren.",
                     FIELD, 1, .21f, 4.6f, 3.7f},
    [FOLD_LAMB] = {"Cloud lamb",
                   "The pasture behind Len, near the south end of Brindlewick bridge.",
                   "A lamb's first fleece is pale as moonlight. The bells are tuned in threes so "
                   "Len can tell which voice is missing.",
                   FIELD, 2, .31f, 2.6f, 1.5f},
    [WIND_FAWN] = {"Reed fawn", "Look along the trail above the mill in Windmere. Approach slowly.",
                   "A young sunhart sheds one fork of its antlers each winter. The hollow tips "
                   "make fine whistles. The post runners wear them for luck.",
                   WINDMERE, 4, .38f, 5.29f, 5.3f},
    [SKIMMER] = {"River kite", "The western bank of Bellwater, close to the timber bridge.",
                 "A kite can stop in midair. When the waterwheel turns backwards, so does the "
                 "little fish snatcher. Nobody knows why.",
                 BELLWATER, 8, .24f, 4.64f, 3.9f},
};

const Habitat habitat[FLOCK_SIZE] = {
    {MEADOW_HARE, FIELD, {3.45f, -20}, .85f},        {MEADOW_HARE, FIELD, {-2.19f, -18.6f}, .81f},
    {MEADOW_HARE, FIELD, {3.35f, 13.1f}, .92f},      {MEADOW_HARE, FIELD, {-4.2f, 12}, .74f},
    {FOLD_LAMB, FIELD, {-4.2f, 20.3f}, 1},           {FOLD_LAMB, FIELD, {-5.2f, 21.46f}, .86f},
    {FOLD_LAMB, FIELD, {-6.48f, 20}, .94f},          {WIND_FAWN, WINDMERE, {-7, 37}, .71f},
    {WIND_FAWN, WINDMERE, {-4.56f, 41.26f}, .62f},   {WIND_FAWN, WINDMERE, {1.36f, 59.66f}, .7f},
    {MEADOW_HARE, WINDMERE, {21.96f, 34.92f}, .81f}, {SKIMMER, BELLWATER, {-8.31f, 15}, .85f},
    {SKIMMER, BELLWATER, {-11.46f, 25}, .94f},       {SKIMMER, BELLWATER, {8.25f, 57}, 1}};

static const Chapter guide[] = {
    {1,
     {0, WILD_TARGET, "Sketch a meadow hare"},
     "Ivi's patients miss the sound of the woods. Draw them a book of animals. Face one from a few "
     "steps away. Stand still and hold L1 or F.",
     "Look along the south lane or in the grass north of the bell in Brindlewick. Hold L1 or F to "
     "make a sketch."},
    {2,
     {0, WILD_TARGET, "Sketch a cloud lamb"},
     "Ivi lent a lock of fleece for the binding. The book needs a picture of its owner.",
     "Look behind Len in Brindlewick, just west of the bridge. Hold L1 or F while facing a lamb."},
    {4,
     {0, WILD_TARGET, "Sketch a reed fawn"},
     "How can a sunhart walk on dry leaves without making a sound? The children want to see its "
     "feet.",
     "Take the west road to Windmere. Go uphill past the mill and face a fawn from a few steps "
     "away. Stand still and hold L1 or F."},
    {8,
     {0, WILD_TARGET, "Sketch a river kite"},
     "One page left. Ivi has a feather as blue as the river at Bellwater. What could the rest of "
     "the bird look like?",
     "Go east from Brindlewick to Bellwater. Look upstream from the west end of the bridge. Hold "
     "L1 or F near the blue birds."},
    {16,
     {0, HEALER, "Show the book to Ivi"},
     "Four animals, four pages. Even the tiny river kite stayed still for a moment.",
     "Meet Ivi west of the road in Brindlewick. The healer wears flowers."},
    {0,
     {0, -1, "Quiet step learned"},
     "Ivi pinned the pages above the beds. The children can tell the story of every animal in the "
     "valley.",
     "Hold L1 or F before wild enemies spot you. They'll only notice you at close range. Open "
     "Skills and press X to read your book."},
};

int unseenKind(const Save *p) {
    for (int i = 0; i < KINDS; i++)
        if (!(p->sketches & kinds[i].stamp))
            return i;
    return KINDS;
}
const Chapter *pages(const Save *p) {
    return &guide[unseenKind(p) + p->softStep];
}

const Task *roadTo(int from, int to) {
    static const Task exits[] = {{0, WEST_ROAD, "West to Windmere"},
                                 {0, EAST_ROAD, "East to Bellwater"},
                                 {0, WIND_BACK, "East to Brindlewick"},
                                 {0, FALLS_BACK, "West to Brindlewick"}};
    if (from == FIELD)
        return &exits[to != WINDMERE];
    return &exits[2 + (from != WINDMERE)];
}
Point animalLead(const Game *g) {
    const Save *p = &g->p;
    int target = unseenKind(p);
    Point at = {p->x, p->z};
    float best = 1e5f;
    for (int i = 0; i < FLOCK_SIZE; i++) {
        if (habitat[i].kind != target || habitat[i].area != p->area)
            continue;
        Point a = g->wild.animal[i].at;
        float d = dist(p->x - a.x, p->z - a.z);
        if (d < best) {
            at = a;
            best = d;
        }
    }
    return at;
}
void guideInput(Game *g, Cmd c) {
    if (c.hit & SELECT)
        g->page = PLAY;
    else if (c.hit & B) {
        g->page = BOOK;
        g->row = EXPLORING;
    } else if (c.hit & A) {
        trackQuest(g, Q_WILD);
        g->page = PLAY;
        note(g, "Following Ivi's field guide");
    } else
        g->row = (g->row + KINDS + !!(c.hit & (RIGHT | DOWN)) - !!(c.hit & (LEFT | UP))) % KINDS;
}

static float randomUnit(Animal *a) {
    a->seed = a->seed * 1664525u + 1013904223u;
    return (a->seed >> 8) * (1.f / 16777216);
}
void placeWildlife(Game *g) {
    g->wild = (Wildlife){.area = g->p.area, .subject = -1};
    for (int n = 0; n < FLOCK_SIZE; n++) {
        const Habitat *h = &habitat[n];
        if (h->area != g->p.area)
            continue;
        Animal *a = g->wild.animal + n;
        a->at = a->aim = h->den;
        a->face = 2.49f * n + .54f;
        a->seed = 0x991u * (n + 5);
        a->pause = 42 + 11 * (n % 6);
        a->lift = h->kind == SKIMMER ? 1.26f : 0;
    }
}

static bool freeOfFlock(const Wildlife *w, Point at, int n, float r) {
    for (int k = 0; k < FLOCK_SIZE; k++) {
        if (k == n || habitat[k].area != w->area)
            continue;
        Point near = w->animal[k].at;
        if (dist(near.x - at.x, near.z - at.z) < r + kinds[habitat[k].kind].radius)
            return false;
    }
    return true;
}

static void choose(Game *g, int n, bool flee) {
    const Habitat *h = habitat + n;
    const AnimalKind *kind = kinds + h->kind;
    Animal *a = g->wild.animal + n;
    float best = -10000;
    a->aim = a->at;
    for (int attempt = 0; attempt < 8; attempt++) {
        float dir = randomUnit(a) * 2 * PI;
        float length = (flee ? 2.55f : .45f) + randomUnit(a) * (flee ? 2.1f : 1.9f);
        Point to = {a->at.x + length * sinf(dir), a->at.z + length * cosf(dir)};
        float origin = dist(to.x - h->den.x, to.z - h->den.z);
        float away = dist(g->p.x - to.x, g->p.z - to.z);
        if (origin > (flee ? 7.1f : 3.3f) || away < 1.3f ||
            solid(h->area, to.x, to.z, kind->radius) ||
            occupied(h->area, to.x, to.z, kind->radius) ||
            !clear(h->area, a->at.x, a->at.z, to.x, to.z) ||
            !freeOfFlock(&g->wild, to, n, kind->radius))
            continue;
        float score = (flee ? away : randomUnit(a) * 2) - origin * (flee ? .29f : .43f);
        if (score > best) {
            a->aim = to;
            best = score;
        }
    }
    a->pause = 0;
    a->rethink = 36;
    a->flee = flee ? 53 : 0;
}

static void wander(Game *g, int n, bool alarm, float d) {
    const Habitat *h = habitat + n;
    const AnimalKind *kind = kinds + h->kind;
    Animal *a = g->wild.animal + n;
    bool bird = h->kind == SKIMMER;
    if (a->rethink)
        --a->rethink;
    if (a->flee)
        --a->flee;
    if (!a->rethink && (d < 1.15f || (alarm && d < kind->shy))) {
        choose(g, n, true);
        if (bird && !g->sound)
            g->sound = BIRD;
    }
    if (bird)
        a->lift += clamp((a->flee ? 2.95f : 1.26f) - a->lift, -.038f, .083f);
    a->pace *= .82f;
    if (a->pause) {
        if (!--a->pause)
            choose(g, n, false);
        return;
    }
    float dx = a->aim.x - a->at.x, dz = a->aim.z - a->at.z;
    float length = dist(dx, dz);
    if (length > .07f) {
        float speed = kind->speed * (a->flee ? 1 : bird ? .65f : .276f);
        float fraction = fminf(speed * DT / length, 1);
        Point next = {a->at.x + dx * fraction, a->at.z + dz * fraction};
        if (!solid(h->area, next.x, next.z, kind->radius) &&
            !occupied(h->area, next.x, next.z, kind->radius) &&
            freeOfFlock(&g->wild, next, n, kind->radius)) {
            a->at = next;
            a->phase = fmodf(a->phase + fraction * length * (h->kind == WIND_FAWN ? 2.91f : 5.38f),
                             2 * PI);
            a->face = remainderf(
                a->face + clamp(remainderf(atan2f(dx, dz) - a->face, 2 * PI), -.19f, .19f), 2 * PI);
            a->pace += .18f * speed / kind->speed;
            return;
        }
    }
    a->pause = bird ? 14 : 69 + (int)(132 * randomUnit(a));
}

void studyWildlife(Game *g, Cmd c) {
    Save *p = &g->p;
    if (!outside(p->area))
        return;
    Wildlife *w = &g->wild;
    bool drawing = w->progress && (c.held & L) && !g->moving && !g->y;
    int target = -1;
    float near = 1e5f;
    for (int i = 0; i < FLOCK_SIZE; i++) {
        const Habitat *h = habitat + i;
        if (h->area != p->area)
            continue;
        Animal *a = g->wild.animal + i;
        float dx = a->at.x - p->x, dz = a->at.z - p->z, d = dist(dx, dz);
        if (d > 38)
            continue;
        if (drawing && w->subject == i) {
            a->pace *= .78f;
            {
                float angle = atan2f(-dx, -dz) + (h->kind == SKIMMER ? .69f : .46f);
                a->face += clamp(remainderf(angle - a->face, 2 * PI), -.08f, .08f);
            }
        } else
            wander(g, i, g->attack || g->dodge || (g->moving && !(c.held & L)), d);
        if (d > 8.6f || d < .65f ||
            (drawing ? w->subject != i : (p->sketches & kinds[h->kind].stamp)) ||
            g->fight.conflict || p->riding || g->attack)
            continue;
        float dot = (dx * sinf(p->yaw) + dz * cosf(p->yaw)) / d;
        float score = d * (2 - dot);
        if (score < near && dot > .736f && clear(p->area, p->x, p->z, a->at.x, a->at.z)) {
            near = score;
            target = i;
        }
    }
    if (w->subject != target || g->moving || g->y || !(c.held & L))
        w->progress = 0;
    w->subject = target;
    if (target < 0 || g->moving || g->y || !(c.held & L))
        return;
    if (w->progress == SKETCH_TIME)
        return;
    if (!w->progress)
        g->notice = 0;
    if (++w->progress == SKETCH_TIME) {
        const AnimalKind *k = &kinds[habitat[target].kind];
        p->sketches |= k->stamp;

        gainExperience(p, 8);
        train(g, EXPLORING, 6);
        char line[80];
        snprintf(line, sizeof line, "%s drawn!   Skills / X   Field guide", k->name);
        note(g, line);
        g->save = 1;
        g->sound = CHIME;
    }
}
