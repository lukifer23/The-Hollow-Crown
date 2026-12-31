// Fourteen people who don't know the answers. Each starts a new traveler and
// lives for a good many hours by their own habits: who follows the needle, who
// forgets what they were doing, who won't fight, who puts it down every ten
// minutes. Nobody's told where anything is. They have the game's own needle,
// its book and its suggestions, and otherwise they press what a person might.
//
//   lives FOLDER SEED HOURS [WHO]
//
// They're bad at puzzles, so this isn't about finishing. It's about whether
// anything in any order leaves somebody lost, stuck or unable to save.
#define main mashing
#include "mash.c"
#include "level.h"
#undef main

typedef struct {
    const char *name;
    int follow, roam, fresh; // Out of a hundred, each time they wonder what to do. Fresh is another story from the book
    int curious;             // Out of a hundred, that they press something other than A
    int arms;                // Whether they'll fight, and what with
    int sitting;             // Minutes before they put it down
} Habit;
enum { AWAY, BLADE, SPELL, ARROW };
static const Habit habits[] = {
    {"A first-time explorer", 60, 30, 5, 25, BLADE, 25},
    {"B peaceful", 55, 35, 8, 20, AWAY, 30},
    {"C warrior", 70, 15, 12, 10, BLADE, 40},
    {"D mage", 70, 15, 12, 15, SPELL, 40},
    {"E investor", 35, 55, 8, 35, BLADE, 30},
    {"F companion seeker", 55, 35, 8, 30, AWAY, 30},
    {"G homemaker", 35, 58, 5, 40, AWAY, 45},
    {"H collector", 25, 70, 4, 35, ARROW, 60},
    {"I completionist", 88, 4, 8, 5, BLADE, 60},
    {"J chaotic order", 40, 10, 50, 45, BLADE, 12},
    {"K back after a while", 60, 25, 14, 20, BLADE, 4},
    {"L veteran", 80, 8, 12, 8, ARROW, 90},
    {"M legacy", 65, 20, 14, 20, SPELL, 20},
    {"N no needle at all", 0, 96, 3, 40, BLADE, 30}};
static const Habit *me;
static struct {
    int walks, arrived, lost, falls, sittings, fights, rides, refused, changes;
    float walked;
} log_;
static bool been[AREAS], asked[LAST_SITE + 1];
static int lostAt[LAST_SITE + 1];

static void walls(void);
// FIRSTS=1 prints when each new kind of thing first happened
static void firsts(void) {
    static Save was;
    static unsigned seen;
    static int began_ = -1;
    if (began_ != began)
        began_ = began, seen = 0, was = g.p;
    const Save *p = &g.p;
    int done = pageCount(finishedStories(p)), open = pageCount(bookPages(p));
    static int doneThen, openThen;
    if (!seen)
        doneThen = done, openThen = open;
    const struct { const char *what; bool now; } list[] = {
        {"spoke to somebody", g.page == TALK}, {"a story to follow", open > openThen}, {"earned something", p->xp > was.xp},
        {"coins", p->gold > was.gold}, {"spent some", p->gold < was.gold}, {"a fight", g.fight.conflict},
        {"went indoors", !outside(p->area)}, {"a story finished", done > doneThen}, {"left the valley", outside(p->area) && p->area != FIELD},
        {"a level", levelFromXP(p->xp) > levelFromXP(was.xp)}};
    for (int i = 0; i < COUNT(list); i++)
        if (list[i].now && !(seen & 1u << (i + 1))) {
            seen |= 1u << (i + 1);
            printf("first\t%s\t%d\n", list[i].what, tick_ / 60);
        }
    seen |= 1;
    was = *p;
}
static void live1(Cmd c) {
    if (getenv("FIRSTS"))
        firsts();
    press(c);
    walls();
}
#define press live1 // For everything from here on
static void tap(unsigned hit) {
    press((Cmd){.hit = hit, .held = hit});
    for (int i = 0; i < 8; i++)
        press((Cmd){0});
}
static void backToTitle(void) { // Whoever ends up at the title picks the same traveler again
    g.quit = 0;
    for (int i = 0; i < 1200 && g.page <= CREATE; i++)
        press((Cmd){.hit = i % 40 ? 0 : A, .held = i % 40 ? 0 : A});
    if (g.page <= CREATE)
        fail("can't get back in from the title");
}
static void leave(void) {
    if (g.quit || g.page <= CREATE)
        backToTitle();
    outOfHere();
    if (g.quit || g.page <= CREATE)
        backToTitle();
    if (!playing())
        fail("no way out of this page");
}
// Put it down, and pick it up another day. What comes back is what went in.
static const char *folder;
static bool canRefuse(void) {
#ifdef HANDOVER // On a Tekko's card there's no such thing as a folder you can't write to
    bool shut = !chmod(folder, 0500) && access(folder, W_OK);
    chmod(folder, 0700);
    return shut;
#else
    return true;
#endif
}
static void sitDown(void) {
    leave();
    if (log_.sittings % 3 == 1 && canRefuse()) { // The card won't take it this time. Nothing may be lost over that
        if (chmod(folder, 0500))
            fail("cannot close the folder");
        g.save = 1; // Without this there's nothing to refuse
        finishSave(&g);
        int said = g.card;
        if (chmod(folder, 0700))
            fail("cannot open the folder");
        if (said == CARD_OK)
            fail("a refused save was called a good one");
        log_.refused++;
        for (int i = 0; i < 120; i++)
            step(&g, (Cmd){0}); // Without mash's rule that every save works
        leave();
        g.card = CARD_OK;
    }
    g.save = 1;
    saveIfAsked();
    Save kept = safeProfile(&g), back;
    if (load(g.slot, &back) <= 0 || !valid(&back))
        fail("it won't load again");
    for (int q = 0; q < QUEST_COUNT; q++)
        if (completed(&kept, q) != completed(&back, q))
            fail("a story changed overnight");
    if (kept.gold != back.gold || kept.xp != back.xp || kept.area != back.area)
        fail("something was lost overnight");
    int slot = g.slot;
    static Game morning;
    init(&morning);
    morning.slot = slot;
    morning.opt = g.opt;
    resume(&morning, back);
    g = morning;
    for (int i = 0; i < 30; i++)
        press((Cmd){0});
    log_.sittings++;
}
static int enough; // They've had it with fighting until then
static Enemy *trouble(float reach) {
    Enemy *best = NULL;
    for (int i = 0; i < ENCOUNTERS; i++)
        if (g.enemy[i].hp > 0 && encounters[i].area == g.p.area && dist(g.enemy[i].x - g.p.x, g.enemy[i].z - g.p.z) < reach)
            best = g.enemy + i, reach = dist(best->x - g.p.x, best->z - g.p.z);
    return best;
}
// In Vico's cart, or up on the wire. The cart waits at each bend for the brake
// it's showing. Most people hold it, and some have had enough.
static bool riding(void) {
    return g.cart.active || g.line.active;
}
static void towards(float x, float z, bool away, unsigned hit, unsigned held) {
    float a = atan2f(x - g.p.x, z - g.p.z) - g.p.yaw + (away ? PI : 0);
    // Looking where they're going, more or less. Nothing answers to somebody's back
    float look = away ? 0 : remainderf(a, 2 * PI);
    press((Cmd){.x = sinf(a), .z = cosf(a), .turn = fabsf(look) > .2f ? clamp(look, -.8f, .8f) : 0, .hit = hit, .held = held | hit});
}
// Inside a wall, or something as good as one. Being next to it doesn't count
static void walls(void) {
    static int in, since;
    static Point from;
    static int area;
    bool bad = playing() && !riding() && g.y <= 0 && !g.gait.over && solid(g.p.area, g.p.x, g.p.z, .28f);
    if (!bad)
        in = 0, since = tick_, from = (Point){g.p.x, g.p.z}, area = g.p.area;
    else if (++in == 20) {
        printf("%s came from %s at %.2f %.2f, tick %d\n", me->name, places[area].name, from.x, from.z, since);
        fail("inside a wall");
    }
}
static bool willing(float reach) {
    return me->arms && g.p.weapon && tick_ > enough && trouble(reach);
}
static void fight(void) {
    log_.fights++;
    for (int i = 0; i < 1500 && playing(); i++) {
        const Enemy *e = trouble(9);
        if (!e)
            return;
        float d = dist(e->x - g.p.x, e->z - g.p.z);
        unsigned hit = 0;
        if (i % 19 == 7)
            hit = me->arms == SPELL && i % 38 == 7 ? R : me->arms == ARROW && d > 3 ? SHOT : d < 2.6f ? X : 0;
        if (roll(110) == 0)
            hit = roll(2) ? B : LEFT;
        towards(e->x, e->z, d < 1.1f || (me->arms == ARROW && d < 4), hit, d > 4 && me->arms != ARROW ? SPRINT : 0);
    }
    enough = tick_ + 1800; // It's behind something, or it's too much for them
}
// Somebody's talking, or there's a page open. Mostly A, and not always
static void seeWhatHappens(void) {
    static const unsigned face[] = {A, B, X, Y, L, R, UP, DOWN, DOWN, LEFT, RIGHT, SHOT};
    for (int i = 0, enough = 6 + roll(34); i < enough && !playing() && !g.quit && g.page > CREATE; i++)
        tap(roll(100) < me->curious ? face[roll(COUNT(face))] : A);
    leave();
}
static void ride(void) {
    bool nerve = roll(4);
    log_.rides++;
    for (int i = 0; i < 20000 && playing() && riding(); i++) {
        bool off = !nerve && g.cart.active && i == 400;
        press((Cmd){.held = g.cart.active ? (unsigned)cartHandle(&g) : 0, .hit = off ? B : 0});
    }
    if (playing() && riding())
        fail("the ride never ends");
    if (!playing())
        seeWhatHappens();
}
// What's round about, for whoever has to find out why: walls, things, people and foes
static void picture(void) {
    Point to;
    float left;
    bool way = guideTurn(&g, &to, &left);
    printf("  way %d, next %.2f %.2f of %d, mindful %d\n", way, to.x, to.z, g.guide.count, g.guide.mindful);
    for (float z = g.p.z - 4; z <= g.p.z + 4; z += .4f) {
        for (float x = g.p.x - 8; x <= g.p.x + 8; x += .25f) {
            char c = solid(g.p.area, x, z, .32f)                      ? '#'
                     : otherOccupants(&g, g.p.area, x, z, .32f)       ? 'o'
                     : occupied(&g, g.p.area, x, z, .32f)             ? 'r'
                     : boatsStop(&g.p, x, z, 0)                       ? 'b'
                                                                      : '.';
            for (int i = 0; i < ENCOUNTERS; i++)
                if (g.enemy[i].hp > 0 && encounters[i].area == g.p.area && dist(g.enemy[i].x - x, g.enemy[i].z - z) < .3f)
                    c = 'E';
            putchar(way && dist(to.x - x, to.z - z) < .2f ? '*' : dist(g.p.x - x, g.p.z - z) < .2f ? '@' : c);
        }
        putchar('\n');
    }
}
// Go where the needle says. True if they got there
static void anotherStory(void);
static bool followIt(void) {
    const Task *t = goal(&g);
    int want = t ? t->site : -1, area = g.p.area, still = 0, tries = 0;
    Point last = {g.p.x, g.p.z}, trail[16] = {{0}}, aims[16] = {{0}};
    int steps = 0;
    log_.walks++;
    for (int i = 0; i < 16000 && playing(); i++) {
        t = goal(&g);
        if (riding())
            return true;
        if (!t || t->site != want || g.p.area != area)
            return true; // The story's moved on, or they've gone through a door
        if (want >= 0 && nearest(&g) == want) {
            log_.arrived++;
            tap(A);
            seeWhatHappens();
            return true;
        }
        const Enemy *e = trouble(2.2f);
        if (willing(5)) {
            fight();
            continue;
        }
        Point to = {g.p.x, g.p.z};
        float d = 0;
        if (!guideTurn(&g, &to, &d))
            break;
        if (want < 0 && d < 2.2f) { // A flag on the map, or an animal. There's nothing to press
            log_.arrived++;
            anotherStory();
            return true;
        }
        if (i % 40 == 0)
            trail[steps++ % COUNT(trail)] = (Point){g.p.x, g.p.z}, aims[(steps - 1) % COUNT(trail)] = to;
        towards(to.x, to.z, false, e && !(i % 40) ? B : 0, SPRINT);
        float gone = dist(g.p.x - last.x, g.p.z - last.z);
        if (gone > .28f) {
            log_.walked += gone;
            last = (Point){g.p.x, g.p.z}, still = 0;
        } else if (++still > 60) { // Round it, as anybody would
            float a = roll(628) / 100.f;
            for (int k = 0; k < 45 && playing(); k++)
                press((Cmd){.x = sinf(a), .z = cosf(a), .hit = k == 5 && tries > 2 ? Y : 0});
            still = 0;
            if (++tries > 7)
                break;
        }
    }
    if (!playing()) {
        seeWhatHappens();
        return true;
    }
    t = goal(&g);
    if (t && t->site == want && want >= 0 && g.p.area == area) {
        log_.lost++;
        if (!lostAt[want]++)
            printf("lost %s: %s in %s, from %.1f %.1f, %s, clock %d, story %d, tick %d, route %d %d/%d, riding %d, y %.2f, over %d gliding %d cart %d line %d, tries %d\n", me->name, sites[want].name, places[area].name, g.p.x, g.p.z, t->goal, g.p.clock, g.p.tracked, tick_, g.guide.found, g.guide.next, g.guide.count, g.p.riding, g.y, g.gait.over, g.gait.gliding, g.cart.active, g.line.active, tries);
        if (lostAt[want] == 1 && getenv("PICTURE")) {
            for (int k = 0; k < COUNT(trail); k++)
                printf("  %.2f %.2f toward %.2f %.2f\n", trail[(steps + k) % COUNT(trail)].x, trail[(steps + k) % COUNT(trail)].z, aims[(steps + k) % COUNT(trail)].x, aims[(steps + k) % COUNT(trail)].z);
            picture();
        }
    }
    return false;
}
// Wander up to something, and see
static void lookAround(void) {
    int pick = -1, seen = 0;
    float near = 6 + roll(30);
    for (int i = 0; i <= LAST_SITE; i++) {
        if (!couldBeIn(i, g.p.area))
            continue;
        Site s = liveSite(&g, i);
        if (s.area != g.p.area || dist(s.x - g.p.x, s.z - g.p.z) > near || (asked[i] && roll(4)))
            continue;
        if (!roll(++seen))
            pick = i;
    }
    if (pick < 0) {
        float a = roll(628) / 100.f;
        for (int i = 0; i < 200 && playing(); i++)
            press((Cmd){.x = sinf(a), .z = cosf(a), .held = SPRINT});
        if (!playing())
            seeWhatHappens();
        return;
    }
    int area = g.p.area;
    for (int i = 0; i < 900 && playing() && g.p.area == area; i++) {
        if (nearest(&g) == pick)
            break;
        if (willing(5)) {
            fight();
            continue;
        }
        Site s = liveSite(&g, pick);
        Point from = {g.p.x, g.p.z}, to = {s.x, s.z}, next = to;
        if (!walkableLine(g.p.area, from, to, .32f) && !nextStep(g.p.area, from, to, .32f, &next))
            break;
        towards(next.x, next.z, false, 0, SPRINT);
    }
    if (playing() && nearest(&g) >= 0) {
        asked[nearest(&g)] = true;
        tap(A);
    }
    seeWhatHappens();
}
static void anotherStory(void) {
    log_.changes++;
    if (roll(3)) {
        tap(SELECT);
        for (int i = roll(14); i > 0; i--)
            tap(DOWN);
        tap(X);
    } else {
        tap(WONDER);
        for (int i = roll(4); i > 0; i--)
            tap(DOWN);
        tap(A);
    }
    leave();
}
static void live(int ticks) {
    int end = tick_ + ticks, sit = tick_ + me->sitting * 3600, lying = 0, same = -1, times = 0;
    while (tick_ < end) {
        if (!playing())
            seeWhatHappens();
        while (riding() && tick_ < end)
            ride();
        if (g.p.hp <= 0)
            log_.falls++;
        been[g.p.area] = true;
        if (tick_ > sit) {
            sitDown();
            sit = tick_ + me->sitting * 3600;
        }
        int now = tick_, what = roll(100);
        const Task *t = goal(&g);
        int want = t ? t->site : -1;
        times = want == same ? times + 1 : 0, same = want;
        if (times > 9) { // It's too hard. Something else, then
            if (getenv("HARD"))
                printf("hard\t%d\t%s\t%s\t%s\t%s\n", g.p.tracked, questTitle(g.p.tracked), t ? t->goal : "-", places[g.p.area].name, hintFor(&g, g.p.tracked));
            if (g.p.area == KITE_SEA) // The screen says how to get down
                for (int i = 0; i < 90 && g.p.area == KITE_SEA; i++)
                    press((Cmd){.held = DOWN});
            anotherStory(), times = 0;
        }
        else if (what < me->follow)
            followIt();
        else if (what < me->follow + me->roam)
            lookAround();
        else if (what < me->follow + me->roam + me->fresh)
            anotherStory();
        else
            for (int i = 0; i < 600 && playing(); i++) // Nothing at all for ten seconds
                press((Cmd){0});
        lying = tick_ == now ? lying + 1 : 0;
        if (lying > 50)
            fail("time has stopped");
        check();
    }
    sitDown();
}
static void tell(const char *who, int ticks) {
    int done = 0, leads = 0, stood = 0;
    for (int q = 0; q < QUEST_COUNT; q++)
        done += completed(&g.p, q), leads += hasLead(&g.p, q);
    for (int a = 0; a < AREAS; a++)
        stood += been[a];
    printf("life %s: %.1f h, %d places, %d stories finished, %d open, %d coins, %d XP, %.1f km, %d of %d walks arrived, %d lost, "
           "%d fights, %d rides, %d sittings, %d refused\n",
           who, ticks / 216000.f, stood, done, leads, g.p.gold, g.p.xp, log_.walked / 1000, log_.arrived, log_.walks, log_.lost, log_.fights,
           log_.rides, log_.sittings, log_.refused);
}
static bool born(int k, int seed_, const char *room) {
    folder = room;
    if ((mkdir(room, 0700) && access(room, W_OK)) || !storage(room))
        return false;
    me = habits + k, route = me->name, tick_ = enough = 0;
    began = seed_, seed = (began * 31u + k) * 7919u + 17;
    memset(&log_, 0, sizeof log_), memset(been, 0, sizeof been), memset(asked, 0, sizeof asked), memset(lostAt, 0, sizeof lostAt);
    init(&g);
    return true;
}
// A game somebody last played years ago, taken up again
static bool oldGame(const char *hex, const char *room) {
    unsigned char data[8192];
    size_t n = 0;
    unsigned v;
    FILE *in = fopen(hex, "r");
    if (!in)
        return false;
    while (n < sizeof data && fscanf(in, "%2x", &v) == 1)
        data[n++] = v;
    fclose(in);
    char path[64];
    snprintf(path, sizeof path, "%s/dawn-0-0.save", room);
    FILE *out = fopen(path, "wb");
    bool ok = out && fwrite(data, 1, n, out) == n;
    return !(out && fclose(out)) && ok;
}
//   lives FOLDER SEED HOURS [WHO]
//   lives FOLDER SEED MINUTES old/one.hex old/two.hex ...
#ifndef HANDOVER // It only wants the people
int main(int argc, char **argv) {
    if (argc < 4)
        return 2;
    int first = atoi(argv[2]), length = atoi(argv[3]);
    bool old = argc > 4 && strstr(argv[4], ".hex");
    if (length < 1 || length > 1200) {
        fprintf(stderr, "Between 1 and 1200, not %d\n", length);
        return 2;
    }
    setvbuf(stdout, NULL, _IOLBF, 0);
    char *from[256];
    int count = 0;
    if (old)
        for (int i = 4; i < argc && count < 256; i++)
            assert(from[count++] = realpath(argv[i], NULL));
    if (chdir(argv[1]))
        return 2;
    world();
    for (int k = 0; k < count; k++) {
        char room[24], *name = strrchr(from[k], '/') + 1;
        snprintf(room, sizeof room, "old%d", k);
        if (!born(k % COUNT(habits), first, room) || !oldGame(from[k], room))
            return 2;
        route = name;
        Save p;
        if (load(0, &p) <= 0 || !valid(&p)) {
            printf("not a whole game: %s\n", name);
            continue;
        }
        resume(&g, p);
        live(length * 3600);
        tell(name, length * 3600);
    }
    if (old)
        return puts("PASS old lives"), 0;
    int only = argc > 4 ? atoi(argv[4]) : -1;
    for (int k = 0; k < COUNT(habits); k++) {
        if (only >= 0 && k != only)
            continue;
        char room[24];
        snprintf(room, sizeof room, "life%d", k);
        if (!born(k, first, room))
            return 2;
        for (int i = 0; i < 60 && g.page <= CREATE; i++)
            tap(A);
        live(length * 216000);
        tell(me->name, length * 216000);
    }
    return puts("PASS lives"), 0;
}
#endif
