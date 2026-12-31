// Synthetic pad stress, starting partway through a real recording.
//
//   mash FOLDER TRACE SEED MINUTES
//   mash FOLDER TRACE SEED nosy VISITS
//
// Nosy probes approach nearby things from saved moments in different
// orders. An unexpected order can leave a step missing from the story
// and make the game refuse to write it down.
//
// It plays a real journey up to some moment, puts the walkthrough down and
// starts pressing. Whatever happens, the game has to stay in one piece: there
// is always a save that loads, nobody's ever stuck in a page, and nobody's
// ever stuck in the ground.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game.h"
#include "standing.h"
#include "amber.h"
#include "opening.h"
#include <assert.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

static Game g;
static int tick_;
static bool inBranch;
static unsigned seed;
static int roll(int n) {
    seed = seed * 1664525u + 1013904223u;
    return (int)((seed >> 12) % n);
}
static const char *route;
static int began;
static void fail(const char *what) {
    printf("FAIL %s: %s. Seed %d, tick %d, page %d, %s at %.3f %.3f %.3f\n", route, what, began, tick_, g.page, places[g.p.area].name, g.p.x, g.y, g.p.z);
    if (inBranch) {
        // exit() also closes the inherited input stream and can rewind
        // the parent's shared file position by the unread buffer.
        fflush(stdout);
        _exit(1);
    }
    exit(1);
}
static bool readCommand(FILE *in, Cmd *c) { // As in replay.c
    char line[144];
    *c = (Cmd){0};
    return fgets(line, sizeof line, in) && sscanf(line, "%f %f %u %u %f %f", &c->x, &c->z, &c->held, &c->hit, &c->turn, &c->tilt) >= 4;
}
static void check(void) {
    if (!isfinite(g.p.x) || !isfinite(g.p.z) || !isfinite(g.y))
        fail("nowhere at all");
    if (g.page <= CREATE)
        return;
    Save s = safeProfile(&g);
    if (!valid(&s))
        fail("this can't be saved");
}
// A later save can succeed after an invalid snapshot. Catch the first
// refusal in place, including autosaves made while talking to someone.
static void saveIfAsked(void) {
    if (!g.save)
        return;
    finishSave(&g);
    if (g.card != CARD_OK)
        fail("save refused");
}

static void press(Cmd c) {
    step(&g, c);
    saveIfAsked();
    if (tick_++ % 30 == 0)
        check();
}
// Leave whatever's open, the way that anybody would: B, and then A
static bool playing(void) {
    return g.page == PLAY;
}
static void outOfHere(void) {
    // On the West Yard tread B is a dodge or a resume. Use the
    // displayed exit and check every step, including the rail itself.
    if (g.page == WORKSHOP && (g.bench.mode == FLOOR_ROUTE || g.bench.mode == FLOOR_FIGHT)) {
        press((Cmd){.hit = START, .held = START});
        assert(g.page == WORKSHOP && g.bench.mode == FLOOR_REST);
        press((Cmd){0});
    }
    if (g.page == WORKSHOP && g.bench.mode == FLOOR_REST) {
        press((Cmd){.hit = X, .held = X});
        assert(g.page == WORKSHOP && g.bench.mode == FLOOR_CHOICE);
        press((Cmd){0});
        press((Cmd){.hit = B, .held = B});
        if (!playing())
            fail("step away from the West Yard rail");
    }
    if (g.page == MILL_PAGE && g.mill.mode == MILL_DUEL) {
        press((Cmd){.hit = START, .held = START});
        assert(g.page == MILL_PAGE && g.mill.mode == MILL_HOLD);
        press((Cmd){0});
    }
    if (g.page == MILL_PAGE && g.mill.mode == MILL_HOLD) {
        press((Cmd){.hit = X, .held = X});
        if (!playing())
            fail("step back from Whorl");
    }
    // B dodges Rattlefin, then resumes the bout from the pause screen.
    // Follow the two prompts before trying the usual books and doors.
    if (g.page == GREEN_PAGE && g.green.mode == STAGE_FIGHT) {
        press((Cmd){.hit = START, .held = START});
        assert(g.page == GREEN_PAGE && g.green.mode == STAGE_STOP);
        press((Cmd){0});
    }
    if (g.page == GREEN_PAGE && g.green.mode == STAGE_STOP) {
        press((Cmd){.hit = X, .held = X});
        if (!playing())
            fail("step back from Rattlefin");
    }
    if (g.page == HAUL_PAGE && g.haul.mode == HURTLING) {
        press((Cmd){.hit = START, .held = START});
        assert(g.page == HAUL_PAGE && g.haul.mode == YARD_REST);
        press((Cmd){0});
    }
    if (g.page == HAUL_PAGE && g.haul.mode == YARD_REST) {
        press((Cmd){.hit = B, .held = B});
        if (!playing())
            fail("step back from the cooper's hoop");
    }
    static const unsigned keys[] = {B, B, A, B, START};
    for (int i = 0; i < 3600 && !playing(); i++)
        press((Cmd){.hit = i % 24 ? 0 : keys[i / 24 % 5], .held = i % 24 ? 0 : keys[i / 24 % 5]});
    // Some pages only turn one way, like the end of the story. Just A, then
    for (int i = 0; i < 1200 && !playing(); i++)
        press((Cmd){.hit = i % 24 ? 0 : A, .held = i % 24 ? 0 : A});
}
// Everywhere that can be walked to from here, on a half metre grid
enum { WIDE = 161, CELLS = WIDE * WIDE, CHILDREN = 3 };
static bool reached[CELLS];
static Point cellAt(Point from, int c) {
    return (Point){from.x + (c % WIDE - WIDE / 2) * .5f, from.z + (c / WIDE - WIDE / 2) * .5f};
}
// A search tries many squares in one frozen pose. Once a command runs
// (even the first frame of a greeting), no resident position can be reused.
static Point people[RESIDENTS];
static int here;
static bool standable(Point a, bool full) {
    if (g.p.area == UNDERFAIR && a.z > -3.6f && (!(g.p.amber & FAIR_SPAN) || g.caravan.lowering))
        return false; // Water, until the bridge is down. See move() in motion.c
    if (solid(g.p.area, a.x, a.z, .33f) || boatsStop(&g.p, a.x, a.z, .05f))
        return false;
    if (full)
        return !occupied(&g, g.p.area, a.x, a.z, .33f);
    for (int k = 0; k < here; k++)
        if (closeTo(a.x, a.z, people[k].x, people[k].z, .33f + .33f))
            return false;
    return !otherOccupants(&g, g.p.area, a.x, a.z, .33f);
}
// Keep the complete breadth-first search as a reference for every question
// asked of the quicker search. NOSY_GRID=1 compares both with the same game,
// at the same moment, before any more buttons or random choices.
static bool compareGrid;
static void lookAbout(Point from) {
    static int queue[CELLS];
    static const int way[] = {1, -1, WIDE, -WIDE};
    int head = 0, tail = 0;
    memset(reached, 0, sizeof reached);
    queue[tail++] = CELLS / 2;
    reached[CELLS / 2] = true;
    while (head < tail) {
        int c = queue[head++], u = c % WIDE, v = c / WIDE;
        if (!u || !v || u == WIDE - 1 || v == WIDE - 1)
            continue;
        Point a = cellAt(from, c);
        for (int k = 0; k < 4; k++) {
            int n = c + way[k];
            Point b = cellAt(from, n), mid = {(a.x + b.x) / 2, (a.z + b.z) / 2};
            if (reached[n] || !standable(b, true) || !standable(mid, true) || fabsf(surface(g.p.area, a.x, a.z) - surface(g.p.area, b.x, b.z)) > .3f)
                continue;
            reached[n] = true;
            queue[tail++] = n;
        }
    }
}
// Try the nearest part of the frontier first. We only need a legal path
// from the player to the chosen square. A blocked square cannot be reached.
// A dead end leaves *all* the other paths to try, including detours away
// from the target. No change to which sites or standing places we try.
static unsigned char visited[CELLS];
static int frontier[CELLS], pending;
static void startWalk(Point from) {
    if (compareGrid)
        lookAbout(from);
    here = 0;
    for (int k = 0; k < RESIDENTS; k++)
        if (residentAtSite(&g, g.p.area, k, &people[here]))
            here++;
    memset(visited, 0, sizeof visited);
    visited[CELLS / 2] = 1;
    pending = 1;
    frontier[0] = CELLS / 2;
}
static bool reachable(Point from, int goal) {
    if (visited[goal])
        return true;
    while (pending) {
        int c = frontier[--pending], u = c % WIDE, v = c / WIDE;
        if (!u || !v || u == WIDE - 1 || v == WIDE - 1)
            continue;
        Point a = cellAt(from, c);
        int dx = goal % WIDE - u, dz = goal / WIDE - v;
        int x = dx < 0 ? -1 : 1, z = dz < 0 ? -WIDE : WIDE;
        int along = abs(dx) > abs(dz) ? x : z, across = along == x ? z : x;
        const int way[] = {-along, -across, across, along};
        for (int k = 0; k < 4; k++) {
            int n = c + way[k];
            if (visited[n])
                continue;
            Point b = cellAt(from, n), mid = {(a.x + b.x) / 2, (a.z + b.z) / 2};
            if (!standable(b, false) || !standable(mid, false) ||
                fabsf(surface(g.p.area, a.x, a.z) - surface(g.p.area, b.x, b.z)) > .3f)
                continue;
            visited[n] = 1;
            frontier[pending++] = n;
        }
        if (visited[goal])
            return true;
    }
    return false;
}
static bool goUpTo(int i, Point from) {
    if (!couldBeIn(i, g.p.area)) {
        if (compareGrid)
            assert(liveSite(&g, i).area != g.p.area);
        return false;
    }
    Site s = liveSite(&g, i);
    if (s.area != g.p.area || fabsf(s.x - from.x) > 40 || fabsf(s.z - from.z) > 40)
        return false;
    float x = g.p.x, z = g.p.z, yaw = g.p.yaw;
    int u = (int)lroundf((s.x - from.x) * 2) + WIDE / 2, v = (int)lroundf((s.z - from.z) * 2) + WIDE / 2;
    for (int r = 0; r < 6; r++)
        for (int j = -r; j <= r; j++)
            for (int k = -r; k <= r; k++) {
                int cu = u + k, cv = v + j;
                if ((abs(j) != r && abs(k) != r) || cu < 0 || cv < 0 || cu >= WIDE || cv >= WIDE)
                    continue;
                int cell = cv * WIDE + cu;
                Point at = cellAt(from, cell);
                if (!visited[cell] && (!pending || !standable(at, false))) {
                    if (compareGrid)
                        assert(!reached[cell]);
                    continue;
                }
                // A closed door or a nearer speaker can rule out the
                // interaction without a search across the whole valley.
                float facing = atan2f(s.x - at.x, s.z - at.z);
                g.p.x = at.x, g.p.z = at.z, g.p.yaw = facing;
                bool selected = nearest(&g) == i;
                g.p.x = x, g.p.z = z, g.p.yaw = yaw;
                if (!selected)
                    continue;
                bool walk = reachable(from, cell);
                if (compareGrid)
                    assert(walk == reached[cell]);
                if (walk) {
                    g.p.x = at.x, g.p.z = at.z, g.p.yaw = facing;
                    return true;
                }
            }
    return false;
}
static int nosy(int visits) {
    static int seen[LAST_SITE + 1];
    static const unsigned face[] = {A, A, A, A, A, B, X, Y, R, L, UP, DOWN, LEFT, RIGHT};
    int kinds = 0;
    for (int n = 0; n < visits; n++) {
        outOfHere();
        if (!playing())
            fail("no way out of this page");
        for (int i = 0; i < 90 && (g.y > 0 || g.gait.over || g.gait.gliding); i++)
            press((Cmd){.hit = 0});
        Point from = {g.p.x, g.p.z};
        startWalk(from);
        // The least looked at first, starting anywhere
        // and in a different shuffle each time. Things that belong together
        // are numbered in the order the story wants.
        static const int primes[] = {101, 211, 307, 401, 503, 601, 701, 809};
        int start = roll(LAST_SITE + 1), which = roll(COUNT(primes)), found = -1;
        while (!((LAST_SITE + 1) % primes[which])) // It'd go round and round the same few places
            which = (which + 1) % COUNT(primes);
        const int stride = primes[which];
        for (int often = 0; often < 4 && found < 0; often++)
            for (int k = 0; k <= LAST_SITE && found < 0; k++) {
                int i = (start + k * stride) % (LAST_SITE + 1);
                if (seen[i] == often && goUpTo(i, from))
                    found = i;
            }
        if (found < 0) { // Seen it all. Have a stroll
            for (int i = 0; i < 120; i++)
                press((Cmd){.x = sinf(n), .z = cosf(n)});
            continue;
        }
        kinds += !seen[found]++;
        press((Cmd){.hit = A, .held = A});
        check();
        for (int i = 0, more = 2 + roll(14); i < more; i++) {
            unsigned hit = face[roll(COUNT(face))];
            press((Cmd){.hit = hit, .held = hit});
            for (int k = 0; k < 9; k++)
                press((Cmd){0});
            check();
        }
        if (g.quit || g.page <= CREATE) {
            g.quit = 0;
            for (int i = 0; i < 1200 && g.page <= CREATE; i++)
                press((Cmd){.hit = i % 40 ? 0 : A, .held = i % 40 ? 0 : A});
        }
    }
    return kinds;
}
static int everyMoment(FILE *in, int visits, int matched, bool report, int lines) {
    int moments = 0, wrong = 0, kinds = 0, last = 0;
    Cmd c;
    while (readCommand(in, &c)) {
        step(&g, c);
        bool news = g.save == 1;
        saveIfAsked();
        tick_++;
        // Two things close together are one moment
        if (!news || g.page <= CREATE || g.quit || (last && tick_ - last < 90))
            continue;
        last = tick_, moments++;
        if (report)
            printf("moment %d %d %d %d", tick_, moments, g.p.area, g.page);
        if (tick_ <= matched) {
            puts(" shared");
            continue;
        }
        for (int who = 0; who < CHILDREN; who++) {
            fflush(stdout);
            int say[2];
            assert(!pipe(say));
            pid_t child = fork();
            assert(child >= 0);
            if (!child) { // It has its own copy of everything, and somewhere else to save
                inBranch = true;
                char room[24];
                snprintf(room, sizeof room, "nosy%d-%d", moments, who);
                seed += (moments * CHILDREN + who) * 7919u;
                if (mkdir(room, 0700) || !storage(room))
                    fail("cannot start a separate save folder");
                int n = nosy(visits);
                if (write(say[1], &n, sizeof n) != sizeof n)
                    _exit(3);
                _exit(0);
            }
            close(say[1]);
            int how, n = 0;
            assert(waitpid(child, &how, 0) == child);
            if (read(say[0], &n, sizeof n) != sizeof n)
                how = 1;
            if (report)
                printf(" %d", n);
            kinds += n;
            close(say[0]);
            if (how)
                printf("%s, moment %d\n", route, moments), wrong++;
        }
        if (report)
            putchar('\n');
    }
    if (tick_ != lines || !feof(in) || ferror(in))
        fail("incomplete interaction trace");
    fclose(in);
    if (report)
        printf("opening %d lines %d\n", matched, lines);
    printf("%s %s seed %d, %d things from %d moments\n", wrong ? "FAIL" : "PASS", route, began, kinds, moments);
    return wrong > 0;
}
int main(int argc, char **argv) {
    if (argc < 5)
        return 2;
    route = strrchr(argv[2], '/') ? strrchr(argv[2], '/') + 1 : argv[2];
    began = atoi(argv[3]), seed = began * 7919u + 17;
    FILE *in = fopen(argv[2], "r");
    if (!in || chdir(argv[1]) || !storage("."))
        return 2;
    world();
    init(&g);
    int lines = 0;
    for (int c; (c = fgetc(in)) != EOF;)
        lines += c == '\n';
    rewind(in);
    if (!strcmp(argv[4], "nosy")) {
        compareGrid = getenv("NOSY_GRID") && !strcmp(getenv("NOSY_GRID"), "1");
        bool report = argc > 6 && !strcmp(argv[6], "report");
        int matched = report && argc > 7 ? sameOpening(in, argv[7]) : 0;
        if (matched < 0)
            return 2;
        return everyMoment(in, argc > 5 ? atoi(argv[5]) : 20, matched, report, lines);
    }
    int until = lines < 4000 ? lines : lines / 40 * (1 + roll(39));
    Cmd c;
    while (tick_ < until && readCommand(in, &c))
        press(c);
    fclose(in);
    // Somebody finds the pad
    char *rest;
    long minutes = strtol(argv[4], &rest, 10);
    if (*rest || minutes < 1 || minutes > (INT_MAX - tick_) / 3600)
        return 2;
    int end = tick_ + minutes * 3600, pages[256] = {0}, areas = 0;
    static bool been[AREAS];
    static const unsigned face[] = {A, A, A, A, B, B, X, X, X, Y, Y, L, R, SPRINT, SHOT, UP, DOWN, LEFT, RIGHT, START, SELECT, WONDER};
    float x = 0, z = 0, turn = 0;
    unsigned held = 0;
    bool hurry = false;
    while (tick_ < end) {
        if (roll(50) == 0) {
            float a = roll(628) / 100.f;
            x = roll(5) ? sinf(a) : 0, z = roll(5) ? cosf(a) : 0;
            turn = roll(3) ? 0 : (roll(200) - 100) / 100.f;
            hurry = roll(3) == 0;
        }
        unsigned hit = roll(hurry ? 5 : 16) ? 0 : face[roll(COUNT(face))];
        if (roll(12) == 0)
            held = 0;
        if (hit && roll(3) == 0)
            held |= hit;
        press((Cmd){.x = x, .z = z, .turn = turn, .hit = hit, .held = held | hit});
        if (g.page < COUNT(pages))
            pages[g.page]++;
        areas += !been[g.p.area], been[g.p.area] = true;
        if (g.quit || g.page <= CREATE) { // Put it down, and picked it up again
            g.quit = 0;
            for (int i = 0; i < 1200 && g.page <= CREATE; i++)
                press((Cmd){.hit = i % 40 ? 0 : A, .held = i % 40 ? 0 : A});
        }
        // Every couple of minutes, can they still get out and walk about?
        if (tick_ % 7200 == 0 && g.page > CREATE) {
            outOfHere();
            if (!playing())
                fail("no way out of this page");
        }
    }
    outOfHere();
    if (!playing())
        fail("no way out of this page");
    Save s = safeProfile(&g);
    g.save = 1;
    saveIfAsked();
    static Game again;
    init(&again);
    resume(&again, s);
    if (!valid(&again.p))
        fail("it doesn't load");
    int seen = 0;
    for (int i = 0; i < COUNT(pages); i++)
        seen += pages[i] > 0;
    printf("PASS %s seed %d, %d pages and %d places\n", route, began, seen, areas);
    return 0;
}
