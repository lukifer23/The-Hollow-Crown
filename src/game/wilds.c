#include "roadtime.h"
#include "game.h"

_Static_assert((int)WILD_KINDS == (int)WILD_PAGES && LEAF_PIGEON - LEAF_BADGER + 1 == (int)WILD_KINDS, "One stable page for each neighbor");
const Haunt haunts[HAUNTS] = {
    {BROOM_BADGER, FIELD, WILLOWS_DISTRICT, 1, {-127.5f, 73.5f}, 2.2f},
    {BROOM_BADGER, FIELD, WILLOWS_DISTRICT, 1, {-108.5f, 101}, .6f},
    {BROOM_BADGER, FIELD, WILLOWS_DISTRICT, 1, {-142, 69}, 1.5f},
    {PUDDLE_FROG, FIELD, GREYWATER, 5, {125, 35.5f}, .1f},
    {PUDDLE_FROG, FIELD, GREYWATER, 4, {138, 24.5f}, 0},
    {PUDDLE_FROG, FIELD, GREYWATER, 5, {112.5f, 23}, -.2f},
    {PUDDLE_FROG, BELLWATER, BELL_STREAM, 4, {-7.5f, 32}, -1.5f},
    {PUDDLE_FROG, BELLWATER, BELL_STREAM, 5, {-7.5f, -7.5f}, -1.5f},
    {MITTEN_FOX, SPINE, WHITE_SPINE, 1, {16.5f, 27}, 3.4f},
    {MITTEN_FOX, SPINE, WHITE_SPINE, 1, {-20.5f, 32.5f}, 2.6f},
    {MITTEN_FOX, SPINE, WHITE_SPINE, 1, {27.5f, -15}, -1.4f},
    {MITTEN_FOX, SPINE, WHITE_SPINE, 1, {37.5f, 9.5f}, -2},
    {TRUFFLE_PIG, BLACKROOT, ROOT_EDGE, 5, {14.5f, 20.5f}, 3.1f},
    {TRUFFLE_PIG, BLACKROOT, ROOT_EDGE, 4, {-36, -10}, .4f},
    {TRUFFLE_PIG, BLACKROOT, ROOT_EDGE, 5, {33.5f, -10.5f}, -.3f},
    {TRUFFLE_PIG, BLACKROOT, ROOT_EDGE, 5, {-35, 59}, 2.4f},
    {BUTTON_SQUIRREL, BELLBOUGH, BOUGH_PATHS, 2, {-11.5f, 26.5f}, 3.1f},
    {BUTTON_SQUIRREL, BELLBOUGH, BOUGH_PATHS, 2, {-34.5f, 37.5f}, 2.2f},
    {BUTTON_SQUIRREL, BELLBOUGH, BOUGH_PATHS, 1, {37, 25.5f}, 3.3f},
    {BUTTON_SQUIRREL, BELLBOUGH, BOUGH_PATHS, 2, {17.5f, 3.5f}, 0},
    {CINDER_MOUSE, EMBERFALL, EMBER_TOWN, 4, {-14, 7}, 1.6f},
    {CINDER_MOUSE, EMBERFALL, EMBER_TOWN, 4, {13, 8.5f}, -1.6f},
    {CINDER_MOUSE, EMBERFALL, EMBER_TOWN, 3, {-12.5f, -4}, 1.6f},
    {SAND_SEAL, GLASS_COAST, SHINING_SHORE, 3, {-17.5f, -19}, 1.2f},
    {SAND_SEAL, GLASS_COAST, SHINING_SHORE, 3, {17.5f, -13}, -1.2f},
    {SAND_SEAL, GLASS_COAST, SHINING_SHORE, 2, {-15, 7.5f}, 1.8f},
    {SAND_SEAL, GLASS_COAST, SHINING_SHORE, 3, {15, 6.5f}, -1.8f},
    {CROWN_PIGEON, KINGS_REST, CAPITAL_STREETS, 5, {-14, -18}, .8f},
    {CROWN_PIGEON, KINGS_REST, CAPITAL_STREETS, 4, {14, -17.5f}, -.8f},
    {CROWN_PIGEON, KINGS_REST, CAPITAL_STREETS, 5, {-6, 8.5f}, 1.5f},
    {CROWN_PIGEON, KINGS_REST, CAPITAL_STREETS, 5, {8, 7.5f}, -1.5f},
    {CROWN_PIGEON, KINGS_REST, CAPITAL_STREETS, 3, {-17, 17}, 2.4f},
    {MITTEN_FOX, SPINE, WHITE_SPINE, 1, {-34.5f, -6}, 1.3f}};
static const struct {
    float reach, shyness; // Meters at which they're seen, and at which boots are too loud
    int voice;
    const char *look, *hello, *hint;
} manners[WILD_KINDS] = {
    [BROOM_BADGER] = {7, 5, SNUFFLE, "Find the broom badger", "Broom badger!   Hold L1 for a closer look",
                      "Somebody in Willowwood sweeps the front step every night. By day it's only a nose and a snore. Go when it's dark."},
    [PUDDLE_FROG] = {7, 3.4f, RIBBIT, "Find the puddle frogs", "Puddle frogs!   Hold L1 for a closer look",
                     "There's shouting in the wet grass by the river at Greywater. It isn't an argument. It's leapfrog."},
    [MITTEN_FOX] = {8.5f, 6, SQUEAK, "Find the mitten fox", "Mitten fox!   Hold L1 for a closer look",
                    "White fox, white snow, four black mittens. On the White Spine, look for the mittens."},
    [TRUFFLE_PIG] = {8, 4.5f, SNUFFLE, "Find the truffle pigs", "Truffle pigs!   Hold L1 for a closer look",
                     "A mother and her piglets walk in a line in Blackroot. The last one is always late. Wait for the last one."},
    [BUTTON_SQUIRREL] = {6.5f, 4.5f, SQUEAK, "Find the button squirrel", "Button squirrel!   Hold L1 for a closer look",
                         "Has your coat lost a button in Bellbough? Look under the trees. Somebody is burying them for the winter."},
    [CINDER_MOUSE] = {5.5f, 3.2f, SQUEAK, "Find the cinder mice", "Cinder mice!   Hold L1 for a closer look",
                      "There's a warm brick in Emberfall, and there's a queue for it. It's a very small queue. Mind your feet."},
    [SAND_SEAL] = {8.5f, 3.2f, SEAL_BARK, "Find the sand seals", "Sand seals!   Hold L1 for a closer look",
                   "Those aren't rocks on the Glass Coast. Rocks don't scratch. If one waves, it's only polite to stand still."},
    [CROWN_PIGEON] = {7, 3.6f, SOFT_COO, "Find the crown pigeons", "Crown pigeons!   Hold L1 for a closer look",
                      "The pigeons in King's Rest never left. They held on to the crumbs, and the manners. Watch who bows."}};

// Badgers keep badger hours.
bool upAndAbout(const Save *p, int kind) {
    return kind != BROOM_BADGER || roadNight(localMinute(p));
}
bool wildNoted(const Save *p, int kind) {
    return p->wildLife[kind] & ACTION_NOTED;
}
int wildCount(const Save *p) {
    int n = 0;
    for (int k = 0; k < WILD_KINDS; k++)
        n += wildNoted(p, k);
    return n;
}
bool wildFriend(const Save *p) {
    return p->frames & FRAMES_FULL;
}
bool validWilds(const Save *p) {
    if (p->frames & ~(unsigned)FRAMES_BITS || ((p->frames & FRAMES_FULL) && (!(p->frames & READ_FRAMES) || wildCount(p) != WILD_KINDS)))
        return false;
    for (int k = 0; k < WILD_KINDS; k++) {
        unsigned v = p->wildLife[k];
        bool home = !v;
        for (int h = 0; h < HAUNTS && !home; h++)
            home = haunts[h].kind == k && haunts[h].district == (v & LOCALE_BITS);
        if (!home || (v & 0x8000))
            return false;
        if (v & RAIN_NOTED && (k == CINDER_MOUSE || k == SAND_SEAL || k == CROWN_PIGEON)) // There's no such weather there
            return false;
    }
    return true;
}

static Point turned(const Haunt *h, float side, float ahead) {
    return (Point){h->at.x + side * cosf(h->yaw) + ahead * sinf(h->yaw), h->at.z - side * sinf(h->yaw) + ahead * cosf(h->yaw)};
}
static float hop(float beat) { // 0 on the ground, 1 at the top, and a rest between
    return beat < .4f ? sinf(beat * PI / .4f) : 0;
}
static float ease(float x) {
    x = clamp(x, 0, 1);
    return x * x * (3 - 2 * x);
}
// The youngest stops first. The rest notice the gap, wait together
// and carry on when it closes. The braking ramps have slope <= 1:
// nobody ever runs backwards. Keep the first snout clear of Mum.
static float pigTrack(const Haunt *h, int i, float t, float *turn) {
    float angle = t * .38f, lap = fmodf(angle, 2 * PI);
    float wait = ease((lap - 1.24f) / .57f);
    angle -= .37f * wait * (1 - ease((lap - 2.09f) / 1.22f));
    if (i == h->count - 1)
        angle -= .78f * ease(lap / 1.2f) * (1 - ease((lap - 1.25f) / .81f));
    if (turn)
        *turn = !i ? 1.57f * ease((lap - .98f) / .56f) * (1 - ease((lap - 1.72f) / .64f)) : 0;
    return angle - (i ? .76f + (i - 1) * .42f : 0);
}

// White Spine. One of every four listening spells ends in a pounce
// even on an empty road. The fox hunts closer while being watched.
// Ease the forefeet to a stop before the dive. A buried nose must not
// slide round the circle or suddenly point back along the trail.
static float snowTrail(float t, float attention, Beast *pose) {
    float cycle = t * .3f, beat = cycle - floorf(cycle);
    float hunt = fmodf(cycle, 4) < 1 ? 1 : ease(attention * 2);
    float jump = clamp((beat - .34f) / .16f, 0, 1);
    if (pose) {
        pose->crouch = hunt * ease((beat - .23f) / .08f) * ease((.37f - beat) / .06f);
        pose->up = .59f * hunt * 4 * jump * (1 - jump);
        pose->dive = hunt * ease((beat - .41f) / .09f) * ease((.89f - beat) / .12f);
        pose->splash = hunt * ease((beat - .49f) / .015f) * ease((.63f - beat) / .125f);
    }
    // Two smooth ramps, with equal position and velocity at the seam.
    float hold = ease((beat - .4f) / .10f) * ease((1 - beat) / .23f);
    float clock = t + hunt * hold * (.50f - beat) / .3f;
    return clock * .5f + .8f * sinf(clock * .31f);
}

// Where one of them would be with nobody about.
static Point stroll(const Haunt *h, int i, float t, float act, float *up) {
    float a = i * 2 * PI / h->count + h->at.x;
    *up = 0;
    switch (h->kind) {
    case BROOM_BADGER:
        return turned(h, .55f * sinf(t * .55f), .55f);
    case PUDDLE_FROG: {
        // Round and round, and over the one in front when somebody's watching.
        float beat = t * .42f + i * .37f, turn = floorf(beat) + ease((beat - floorf(beat)) / .4f), r = 1.05f + .25f * sinf(a * 3);
        *up = hop(beat - floorf(beat)) * (.34f + .42f * act);
        return turned(h, r * sinf(a + turn * .7f), r * cosf(a + turn * .7f));
    }
    case MITTEN_FOX: {
        float r = 1.3f * (1 - .7f * ease(act * 1.25f)), w = snowTrail(t, act, NULL);
        return turned(h, r * sinf(w), r * cosf(w));
    }
    case TRUFFLE_PIG: {
        float w = pigTrack(h, i, t, NULL);
        return turned(h, 1.75f * sinf(w), 1.35f * cosf(w));
    }
    case BUTTON_SQUIRREL: {
        float beat = t * .23f + i * .5f, k = floorf(beat), go = ease((beat - k) * 3), from = k * 2.4f + i, to = from + 2.4f;
        *up = .12f * fabsf(sinf(go * PI * 3)) * (go > 0 && go < 1);
        return turned(h, .8f * ((1 - go) * sinf(from) + go * sinf(to)) + .5f * i, .8f * ((1 - go) * cosf(from) + go * cosf(to)));
    }
    case CINDER_MOUSE: {
        // The one at the front has the brick. Then everybody moves up.
        float beat = t * .2f, k = floorf(beat), place = fmodf(i + h->count * 100 - fmodf(k, h->count), h->count), go = ease((beat - k) * 5 - 4);
        if (place == 0) { // Off the brick, round the side and back to the end
            *up = .085f * (1 - ease(go * 4));
            return turned(h, .62f * sinf(go * PI), .98f - (h->count - 1) * .42f * go);
        }
        *up = place == 1 ? .085f * ease(go * 4 - 3) : 0;
        return turned(h, .07f * sinf(place - go), .98f - .42f * (place - go));
    }
    case SAND_SEAL:
        return turned(h, 1.25f * (i - (h->count - 1) * .5f), .3f * (i % 2));
    default: {
        // One king on the paving stone. Each courtier has room to bow.
        // The ring tightens when someone stops to look.
        float step = t * .29f + .45f * sinf(t * .81f);
        if (!i)
            return turned(h, .17f * sinf(step), .12f * cosf(step));
        float arc = 2 * PI / (h->count - 1);
        float side = arc * (i - .5f) + .08f * sinf(t + i);
        float w = step + side, r = 1.19f + .11f * sinf(1.6f * t + i) - .17f * act;
        return turned(h, r * sinf(w), r * cosf(w));
    }
    }
}
// A friend can join in only after the traveler stops to watch. Never
// steer toward an unseen animal, or move a foot off the proven trail.
static int audience(int kind) {
    return kind == PUDDLE_FROG    ? FIND_DOG
           : kind == MITTEN_FOX   ? FIND_REED
           : kind == CROWN_PIGEON ? FIND_CINDER
                                  : OWN_FEET;
}
static bool settlingIn(const Game *g) {
    return g->page == PLAY && !g->moving && g->target < 0 && !g->y && !g->fight.conflict &&
           !g->attack && !g->dodge && !g->shield && !g->p.riding && !g->braid.ahead &&
           !g->next.lights && !drawing(g);
}
bool watchNeighbor(const Game *g, int who, float x, float z, float *heading) {
    const Neighbors *n = &g->neighbors;
    if (!n->looking || n->act < .22f || !settlingIn(g))
        return false;
    const Haunt *h = haunts + n->looking - 1;
    if (h->area != g->p.area || who != audience(h->kind) || dist(x - g->p.x, z - g->p.z) > 3 ||
        !clear(h->area, x, z, h->at.x, h->at.z))
        return false;
    if (heading)
        *heading = atan2f(h->at.x - x, h->at.z - z);
    return true;
}
static bool visitor(const Game *g, const Haunt *h, Point *at) {
    int who = audience(h->kind);
    if (who == FIND_DOG) {
        if (!(g->p.pets & WALKIES))
            return false;
        *at = (Point){g->pets.dog.x, g->pets.dog.z};
    } else {
        int i = who - FIND_REED;
        if ((unsigned)i >= PETS || !following(&g->p, i))
            return false;
        const Buddy *b = &g->party.pet[i];
        if (!b->active)
            return false;
        *at = (Point){b->x, b->z};
    }
    return watchNeighbor(g, who, at->x, at->z, NULL);
}
static float turnsTo(Point at, Point from, float yaw, float act) {
    float to = atan2f(at.x - from.x, at.z - from.z);
    return yaw + ease((act - .22f) / .78f) * remainderf(to - yaw, 2 * PI);
}

Beast beastAt(const Game *g, int spot, int i) {
    const Haunt *h = haunts + spot;
    float t = g->tick * DT + spot * 7.3f, act = g->neighbors.looking == spot + 1 ? g->neighbors.act : 0, shy = ease(g->neighbors.shy[spot]), up, was;
    Beast b = {.at = stroll(h, i, t, act, &up), .up = up};
    Point old = stroll(h, i, t - .1f, act, &was);
    float dx = b.at.x - old.x, dz = b.at.z - old.z, moved = dist(dx, dz);
    b.pace = clamp(moved * 10 / 1.1f, 0, 1);
    b.yaw = moved > .004f && h->kind != SAND_SEAL && h->kind != BROOM_BADGER ? atan2f(dx, dz) : h->yaw + (h->kind == SAND_SEAL ? .5f * (i - 1) : .2f * i);
    b.phase = t * 9 + i * 1.7f;
    if (h->kind == TRUFFLE_PIG) {
        float turn;
        float w = pigTrack(h, i, t, &turn);
        b.yaw = h->yaw + atan2f(1.75f * cosf(w), -1.35f * sinf(w)) + turn;
        b.phase = w * (i ? 38 : 23);
    }
    Point guest = {0};
    bool company = !i && act > .22f && audience(h->kind) != OWN_FEET && visitor(g, h, &guest);
    if (h->kind == PUDDLE_FROG) {
        // Out in a shower one call sets off the next. Throats swell in
        // turn, higher jumps end in a visible splash. A dog at the bank
        // gets an answering hop from the first frog, even in dry grass.
        float beat = t * .42f + i * .37f;
        float u = beat - floorf(beat), wet = weatherAt(&g->p).rain;
        float call = clamp((u - .70f) / .29f, 0, 1);
        float answer = company ? ease((act - .22f) / .78f) : 0;
        b.up += hop(u) * (.29f * wet + .26f * answer) * (1 - shy);
        b.splash = wet * clamp(1 - (u - .40f) / .17f, 0, 1) * (u >= .40f) * (1 - shy);
        b.throat = (1 - wet) * fmaxf(0, sinf(t * 1.7f + i * 2.2f)) + wet * sinf(PI * call);
        if (answer > 0)
            b.yaw = turnsTo(guest, b.at, b.yaw, answer * ease((u - .37f) * 8) * ease((1 - u) * 8));
    }
    if (h->kind == MITTEN_FOX) {
        float ear = fmodf(t * .3f, 1);
        b.yaw = h->yaw + PI * .5f + snowTrail(t, act, &b);
        if (company)
            b.yaw = turnsTo(guest, b.at, b.yaw, act * ease(ear * 12) * ease((.34f - ear) * 12));
        b.dive *= 1 - shy;
        b.up *= 1 - shy;
        b.splash *= 1 - shy;
        b.crouch *= 1 - shy;
    }
    if (h->kind == CROWN_PIGEON) { // Up, round and down again
        if (act > 0) {
            Point royal = stroll(h, 0, t, act, &was);
            float x = i ? royal.x : g->p.x, z = i ? royal.z : g->p.z;
            float look = atan2f(x - b.at.x, z - b.at.z);
            b.yaw += ease(act) * remainderf(look - b.yaw, 2 * PI);
            if (company)
                b.yaw = turnsTo(guest, b.at, b.yaw, act);
        }
        b.up += 1.7f * shy;
        b.pace = fmaxf(b.pace, shy);
    } else if (shy > 0 && h->kind != BROOM_BADGER) {
        Point den = turned(h, .5f * (i - (h->count - 1) * .5f), h->kind == SAND_SEAL ? -.5f : -1.4f);
        b.at.x += (den.x - b.at.x) * shy;
        b.at.z += (den.z - b.at.z) * shy;
        if (shy < .97f)
            b.pace = 1;
    }
    return b;
}

Point wildLead(const Game *g, int kind) {
    const Save *p = &g->p;
    Point best = {p->x, p->z};
    float near = 1e9f;
    for (int h = 0; h < HAUNTS; h++) {
        if (haunts[h].kind != kind || haunts[h].area != p->area)
            continue;
        float d = dist(p->x - haunts[h].at.x, p->z - haunts[h].at.z);
        if (d < near) {
            near = d;
            best = haunts[h].at;
        }
    }
    return best;
}
int wildArea(int kind) {
    int h = 0;
    while (haunts[h].kind != kind)
        h++;
    return haunts[h].area;
}
// If frogs live here too, don't send the traveler to another river.
int wildSearchArea(int kind, int here) {
    for (int h = 0; h < HAUNTS; h++)
        if (haunts[h].kind == kind && haunts[h].area == here)
            return here;
    return wildArea(kind);
}
int wildPin(const Game *g) {
    int k = WILD_PIN - g->pin;
    return (unsigned)k < WILD_KINDS ? k : -1;
}
const Task *wildTask(const Game *g) {
    static Task here;
    int k = wildPin(g);
    if (k < 0)
        return NULL;
    int to = wildSearchArea(k, g->p.area);
    if (to != g->p.area)
        return areaWay(g->p.area, to);
    here = (Task){0, NEIGHBOR_TARGET, upAndAbout(&g->p, k) ? manners[k].look : "Asleep. Come back when it's dark"};
    return &here;
}
// The next one worth looking for: somewhere already walked to, if there is one.
int nextNeighbor(const Save *p) {
    for (int pass = 0; pass < 2; pass++)
        for (int k = 0; k < WILD_KINDS; k++)
            if (!wildNoted(p, k) && (pass || beenTo(p, farStopOf(wildArea(k)))))
                return k;
    return -1;
}

static int watching(const Game *g) {
    const Save *p = &g->p;
    if (g->moving || g->y || g->fight.conflict || g->attack || g->dodge || p->riding || drawing(g) || g->page != PLAY)
        return -1;
    int match = -1;
    float near = 100;
    for (int k = 0; k < HAUNTS; k++) {
        const Haunt *h = haunts + k;
        if (h->area != p->area || g->neighbors.shy[k] > .4f)
            continue;
        float x = h->at.x - p->x, z = h->at.z - p->z, d = dist(x, z);
        if (d > manners[h->kind].reach || d > near || d < .4f || x * sinf(p->yaw) + z * cosf(p->yaw) < .84f * d || !clear(h->area, p->x, p->z, h->at.x, h->at.z))
            continue;
        near = d;
        match = k;
    }
    return match;
}
// Boots, swords and hooves. A friend of everybody can be as loud as they like.
static void mindBoots(Game *g, Cmd c) {
    const Save *p = &g->p;
    bool loud = !wildFriend(p) && (g->attack || g->dodge || (g->moving && !(c.held & L) && (p->riding || p->outfit != MOSSCLOAK)));
    for (int k = 0; k < HAUNTS; k++) {
        const Haunt *h = haunts + k;
        if (h->area != p->area)
            continue;
        float d = dist(h->at.x - p->x, h->at.z - p->z), *shy = g->neighbors.shy + k;
        bool scared = (loud && d < manners[h->kind].shyness * (1 - .4f * weatherAt(p).fog) * (fedOn(p, BLUE_TROUT) ? .6f : 1)) || d < (h->kind == SAND_SEAL ? 1.6f : 2);
        *shy = clamp(*shy + (scared ? .045f : -.009f), 0, 1);
    }
}
// The same short, still look as everywhere else.
bool studyNeighbors(Game *g, Cmd c) {
    Wildlife *w = &g->wild;
    Save *p = &g->p;
    Neighbors *n = &g->neighbors;
    // Walking out of range or starting another sketch can return
    // before we look at L1. The old lens belongs to the old subject.
    n->glass = false;
    n->looking = 0;
    mindBoots(g, c);
    int spot = watching(g), key = -32 - spot;
    if (spot < 0 || w->subject >= 0) { // A sketch comes first
        n->act = 0;
        return false;
    }
    int k = haunts[spot].kind, page = LEAF_BADGER + k;
    bool awake = upAndAbout(p, k);
    if (w->spray != key) {
        w->spray = key;
        w->still = 0;
        n->act = 0;
    }
    w->glass = w->road = 0;
    n->looking = spot + 1;
    n->glass = (c.held & L) && !(c.hit & A);
    n->act = clamp(n->act + (w->still > 26 && awake ? .016f : -.03f), 0, 1);
    if (w->still >= FLOWER_STUDY)
        return true;
    if (!awake && w->still >= 26) // A snore, however long anybody listens
        return true;
    if (++w->still == 26) {
        if (!g->sound)
            g->sound = manners[k].voice;
        if (!p->wildLife[k]) {
            unsigned v = haunts[spot].district | (roadNight(localMinute(p)) ? DUSK_NOTED : 0);
            if (outside(p->area) && weatherAt(p).rain > .25f)
                v |= RAIN_NOTED;
            p->wildLife[k] = (uint16_t)v;
            p->latestNote = page + 1;
            g->leafStage[page] = PICTURE;
            g->save = 1;
        }
        if (storyGuide(g) && !g->notice && !n->glass && !wildNoted(p, k))
            note(g, awake ? manners[k].hello : "Fast asleep   /   Come back when it's dark");
    }
    // A short answer to the first call, only in a shower. Don't
    // repeat it every time a frog jumps or compete with a reward.
    if (k == PUDDLE_FROG && w->still == 78 && !g->sound && weatherAt(p).rain > .25f)
        g->sound = RIBBIT;
    if (w->still == FLOWER_STUDY && !wildNoted(p, k)) {
        p->wildLife[k] |= ACTION_NOTED;
        p->latestNote = page + 1;
        g->leafStage[page] = FIELD_NOTE;
        gainExperience(p, 8);
        train(g, EXPLORING, 6);
        if (wildPin(g) == k)
            g->pin = 0;
        g->save = 1;
        if (!g->sound)
            g->sound = CHIME;
        char line[80];
        if (wildCount(p) == WILD_KINDS)
            snprintf(line, sizeof line, "All eight!   Visit Ivi's frames in Brindlewick");
        else
            snprintf(line, sizeof line, "%s!   %d of %d   /   Skills / X / Up", folio[page].name, wildCount(p), WILD_KINDS);
        note(g, line);
    }
    return true;
}

// Ivi puts them out after the bell, or as soon as anybody has seen one of the eight.
bool framesOpen(const Save *p) {
    for (int k = 0; k < WILD_KINDS; k++)
        if (p->wildLife[k])
            return true;
    return completed(p, Q_BELL) || p->frames;
}
const char *framesVisit(Game *g) {
    static char page[200];
    Save *p = &g->p;
    g->sound = RUSTLE;
    if (wildFriend(p))
        return "Eight frames, all full. Underneath, somebody very small has written HELLO in mud.";
    int count = wildCount(p);
    if (count == WILD_KINDS) {
        // A traveler can finish the whole set before finding the display.
        p->frames |= READ_FRAMES | FRAMES_FULL;
        int before = p->gold;
        giveCoins(g, 120);
        int paid = p->gold - before;
        gainExperience(p, 40);
        g->save = 1;
        g->sound = TRUE_NOTE;
        char gift[52] = "Your purse is full.";
        if (paid)
            snprintf(gift, sizeof gift, "Ivi gives you %d coin%s.", paid, paid == 1 ? "" : "s");
        snprintf(page, sizeof page, "All eight! %s Ivi's magic word is 'hello'. Animals won't run from your boots now.", gift);
        return page;
    }
    if (!(p->frames & READ_FRAMES)) {
        p->frames |= READ_FRAMES;
        g->save = 1;
        if (!count)
            return "Eight empty frames. 'Stand still and they'll come out. Read this again for a clue. - Ivi'";
        snprintf(page, sizeof page, "%d of 8 frames filled. 'Look who's moved in! Read this again for your next clue. - Ivi'", count);
        return page;
    }
    int k = nextNeighbor(p);
    pinDirection(g, WILD_PIN - k);
    g->sound = RUSTLE;
    snprintf(page, sizeof page, "%s", manners[k].hint);
    return page;
}
const char *wildHint(int kind) {
    return manners[kind].hint;
}
