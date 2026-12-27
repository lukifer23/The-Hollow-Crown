#include "game.h"
#include "folio.h"
#include <stdio.h>

// Every way here has been walked by tests/bustle.c, with room for a cart where
// there's a cart. Nobody's in anybody's way: they're no more solid than the
// villagers are, and they stop before they get to you.
#define WAY(...) COUNT(((const Point[]){__VA_ARGS__})), (const Point[]) { __VA_ARGS__ }
enum { HOUR = 60 * MINUTE_TICKS, POLITE = 3, STARE = 40 };
const Outing outings[OUTINGS] = {
    [HAY_CART] = {WINDMERE, 8, 18, true, 1.25f, 0, WAY({-30, 18}, {-19, 10}, {-10, 8}, {3, 13}, {10, 13}, {24, 13}, {34, 11}, {44, 12})},
    [GOOSE_SCHOOL] = {WINDMERE, 7, 12, false, .75f, 0, WAY({30, -14}, {18, -12}, {17, -12}, {16, -14}, {14, -20}, {19, -20}, {26, -24}, {30, -14})},
    [HAT_CHASE] = {WINDMERE, 13, 17, false, 2.5f, 0, WAY({4, 36}, {-10, 36}, {-14, 40}, {-20, 28}, {-12, 25}, {-6, 16}, {-3, 29}, {4, 36})},
    [LATE_STROLL] = {BELLWATER, 17, 21, true, .8f, 0, WAY({36, 40}, {35, 38}, {38, 34}, {39, 27}, {41, 25}, {40, 22}, {44, 17}, {44, 14}, {31, 16}, {24, 14})},
    [WASHTUB] = {BELLWATER, 9, 17, true, .9f, 0, WAY({0, -29}, {.8f, -18}, {-.7f, -8}, {.4f, 7.5f})},
    [SLEDGE_RUN] = {SPINE, 9, 16, true, 1.5f, 0, WAY({0, -20}, {-13, -15}, {-22, -6}, {-24, -4})},
    [LANTERN_WALK] = {BLACKROOT, 19, 24, true, .7f, 0, WAY({34, 8}, {24, 10}, {16, -1}, {13, -4}, {2, -2}, {0, 0}, {-5, -1}, {-10, -5}, {-13, -4})},
    [SNAIL_RACE] = {BELLBOUGH, 9, 15, true, .034f, 0, WAY({7, 14}, {7, 17.4f})},
    [PARCEL_TOWER] = {FIELD, 14, 18, true, 1, 0, WAY({2, -24}, {2, -44}, {-1, -52}, {0, -60})},
    [SHEEP_OUT] = {FIELD, 6, 11, true, .9f, 0, WAY({10, 40}, {11, 41}, {9, 48}, {12, 49}, {17, 49}, {23, 44}, {24, 44}, {31, 40}, {34, 36})},
    [BALLOON] = {FIELD, 10, 14, false, 1.5f, 30, WAY({-96, -52}, {96, 46})},
    [CAT_CAPTAIN] = {MARCH, 8, 19, false, .7f, 0, WAY({-1, 45}, {4, 47}, {10, 45}, {12, 40}, {10, 35}, {4, 33.5f}, {-1, 36}, {-2, 41}, {-1, 45})}};

static float lengthOf(const Outing *o) {
    float d = 0;
    for (int i = 1; i < o->count; i++)
        d += dist(o->way[i].x - o->way[i - 1].x, o->way[i].z - o->way[i - 1].z);
    return d;
}
bool outingAt(const Save *p, int k, int late, float behind, Whereabouts *w) {
    const Outing *o = outings + k;
    int since = (p->clock + 6 * HOUR) % DAY_TICKS - o->opens * HOUR - late;
    float length = lengthOf(o), round = o->back ? 2 * length : length;
    // They only stop when they're home. Whoever has a long way to go sets off once.
    int rounds = (int)((o->shuts - o->opens) * HOUR * DT * o->pace / round);
    float gone = since * DT * o->pace - behind;
    if (since < 0 || gone < 0 || gone >= round * (rounds < 1 ? 1 : rounds))
        return false;
    gone = fmodf(gone, round);
    w->returning = gone > length;
    w->gone = w->returning ? round - gone : gone;
    w->whole = length;
    float left = w->gone;
    int i = 1;
    for (; i < o->count - 1; i++) {
        float d = dist(o->way[i].x - o->way[i - 1].x, o->way[i].z - o->way[i - 1].z);
        if (left <= d)
            break;
        left -= d;
    }
    Point a = o->way[i - 1], b = o->way[i];
    float d = dist(b.x - a.x, b.z - a.z), f = clamp(left / d, 0, 1);
    w->at = (Point){a.x + f * (b.x - a.x), a.z + f * (b.z - a.z)};
    w->yaw = atan2f(b.x - a.x, b.z - a.z) + (w->returning ? PI : 0);
    if (o->back) { // Round at the end of the road, and not all at once. Nobody's a weathercock
        float wide = 1.2f * o->pace, far = gone - length, home = gone < wide && rounds > 1 && since * DT * o->pace > length ? gone : gone - round;
        if (fabsf(far) < wide)
            w->yaw += PI * ((far + wide) / (2 * wide) - w->returning);
        else if (fabsf(home) < wide && (home > 0 || rounds > 1))
            w->yaw += PI * ((home + wide) / (2 * wide) - !w->returning);
    }
    return true;
}

static bool inTheWay(const Save *p, const Outing *o, const Whereabouts *w) {
    if (o->high > 0)
        return false;
    float x = p->x - w->at.x, z = p->z - w->at.z, d = dist(x, z);
    // Only in front of them, so nobody has to wait for you to finish following
    return d < POLITE && (d < .5f || x * sinf(w->yaw) + z * cosf(w->yaw) > 0);
}
bool caughtSight(const Save *p, int k, const Whereabouts *w) {
    float x = w->at.x - p->x, z = w->at.z - p->z, d = dist(x, z);
    return d < (outings[k].high > 0 ? 90 : 13) && x * sinf(p->yaw) + z * cosf(p->yaw) > .8f * d;
}
// From land you can watch both little boats pass and see the balloon.
// Don't guide anybody into the river, or beyond the edge of the valley.
static Point lookout(int k) {
    switch (k) {
    case WASHTUB:
        return (Point){6, -14};
    case CAT_CAPTAIN:
        return (Point){-10, 36};
    case BALLOON:
        return (Point){0, 8};
    default:
        return outings[k].way[1];
    }
}
static bool closeToPasser(const Save *p, int k, Point at) {
    return dist(p->x - at.x, p->z - at.z) < (outings[k].high > 0 ? 90 : 13);
}
Point spyLead(const Game *g, int k) {
    Whereabouts w;
    if (!outingAt(&g->p, k, g->bustle[k].late, 0, &w) ||
        ((k == WASHTUB || k == CAT_CAPTAIN || k == BALLOON) && !closeToPasser(&g->p, k, w.at)))
        return lookout(k);
    return w.at;
}
const Task *spyTask(const Game *g, int k) {
    static Task task;
    static char start[40];
    Whereabouts w;
    const char *what;
    if (!outingAt(&g->p, k, g->bustle[k].late, 0, &w)) {
        int hour = outings[k].opens;
        snprintf(start, sizeof start, "I spy   /   From %d %s", hour % 12 ? hour % 12 : 12, hour < 12 ? "am" : "pm");
        what = start;
    } else if (caughtSight(&g->p, k, &w))
        what = "Keep looking!";
    else if (closeToPasser(&g->p, k, w.at))
        what = "Turn to face it";
    else if (closeToPasser(&g->p, k, lookout(k)) && (k == WASHTUB || k == CAT_CAPTAIN || k == BALLOON))
        what = "Watch it go by";
    else
        what = "I spy   /   Get closer";
    task = (Task){0, SPY_TARGET, what};
    return &task;
}
void bustle(Game *g, bool place) {
    Save *p = &g->p;
    for (int k = 0; k < OUTINGS; k++) {
        Bustle *b = g->bustle + k;
        Whereabouts w;
        if (place || p->area != outings[k].area) {
            *b = (Bustle){0};
            continue;
        }
        if (!outingAt(p, k, b->late, 0, &w)) {
            *b = (Bustle){0};
            continue;
        }
        if (inTheWay(p, outings + k, &w))
            b->late++;
        else if (b->late > 0 && g->tick % 2)
            b->late--;
        b->stare = caughtSight(p, k, &w) ? b->stare + 1 : 0;
        if (b->stare >= STARE && g->page == PLAY && !g->notice) {
            bool marked = spyPin(g) == k;
            if (marked)
                pinDirection(g, 0);
            if (p->spied >> k & 1) {
                if (marked)
                    note(g, spied[k].name);
                continue;
            }
            p->spied |= 1u << k;
            if (!g->save)
                g->save = 1;
            g->sound = CHIME;
            note(g, spiedCount(p) == OUTINGS ? "I spy the last one! See Ivi's book" : "I spy! It's in Ivi's book now");
        }
    }
}
int spiedCount(const Save *p) {
    return __builtin_popcount(p->spied & ALL_SPIED);
}

const Spied spied[OUTINGS] = {
    [HAY_CART] = {"A cart full of hay", "Something tall and yellow, with two big wheels and two long ears.", "The donkey's called Buttons. She knows the way by heart, and lets somebody walk beside her so they won't get lost.", "Eight till six", WHITE_MILL},
    [GOOSE_SCHOOL] = {"Goose school", "Seven of them, in a line, and only one knows where they're going.", "Today's lesson was puddles. Yesterday's was puddles too. They're getting very good at puddles.", "In the morning", WHITE_MILL},
    [HAT_CHASE] = {"A hat, and its owner", "It's red, it's round, and it's always just a bit too far away.", "Every afternoon it's the same hat. You could almost think it enjoys it.", "One till five", ROWAN},
    [LATE_STROLL] = {"Two old friends", "Four boots, side by side, when the lamps come on.", "They've walked here every evening for forty years. They still haven't finished the first conversation.", "Five till nine", FOREST_ROAD},
    [WASHTUB] = {"A very small ship", "It ought to be full of socks, and it's floating.", "The captain says it's a ship until teatime. After that it has to go back to being a washtub.", "Nine till five", PADDLE_HOUSE},
    [SLEDGE_RUN] = {"A picnic on a sledge", "Two lines in the snow, and somebody small in front of them.", "There are nine sandwiches on that sledge. Eight are for the snowmen, just in case.", "Nine till four", YARA},
    [LANTERN_WALK] = {"The lantern walk", "Four little lights in the big dark wood, all in a row.", "They aren't scared of the dark. They bring the lanterns so that the dark won't be lonely.", "After seven at night", BINDERY},
    [SNAIL_RACE] = {"The snail race", "The fastest thing here isn't fast. Look down, near where Tansy works.", "Orange is winning. Orange was winning on Tuesday, too. It's the same race.", "Nine till three", MENDER_BENCH},
    [PARCEL_TOWER] = {"Too many parcels", "Five boxes with a pair of legs, south of Brindlewick.", "They're all for the same person. They're all from the same person, as well. It's a very long joke.", "Two till six", HOBB},
    [SHEEP_OUT] = {"The one that got out", "Woolly, and chewing. Look in the woods north of the bell, early on.", "Somebody's geranium is missing. The sheep says it was like that when she got there.", "Six till eleven", GLASS2},
    [BALLOON] = {"A hot-air balloon", "Stand in Brindlewick in the middle of the day, and look up. No, higher.", "Whoever's in the basket always waves. They've never once worked out how to land.", "Ten till two", KEEPER},
    [CAT_CAPTAIN] = {"Captain Cat", "A white sail on the drowned streets, and whiskers underneath it.", "Nobody taught the cat to sail. Nobody's asked where the boat came from, either.", "Eight till seven", MARCH_BELL}};
bool canSpy(const Save *p, int area) {
    if (area == FIELD)
        return true;
    for (int i = 0; i < FAR_STOPS; i++)
        if (farStops[i].area == area && beenTo(p, i))
            return true;
    return false;
}
int nextSpied(const Save *p) {
    int found = -1;
    for (int k = OUTINGS - 1; k >= 0; k--) {
        Whereabouts w;
        if (p->spied >> k & 1 || !canSpy(p, outings[k].area))
            continue;
        if (outingAt(p, k, 0, 0, &w))
            return k;
        found = k;
    }
    return found;
}
void openSpying(Game *g) {
    g->folioView = LEAF_SPY;
    g->sound = RUSTLE;
}
bool spyInput(Game *g, unsigned hit) {
    int k = g->spying;
    if (hit & (B | X))
        return false;
    if (hit & (UP | DOWN)) {
        g->spying = (k + (hit & UP ? OUTINGS - 1 : 1)) % OUTINGS;
        g->sound = RUSTLE;
    } else if (hit & A) {
        if (!canSpy(&g->p, outings[k].area)) {
            note(g, "You haven't found the way there yet");
            return true;
        }
        g->page = PLAY;
        pinDirection(g, SPY_PIN - k);
        g->sound = CHIME;
        note(g, "I spy   /   Look at it for a moment");
        lightTheWay(g);
    }
    return true;
}
