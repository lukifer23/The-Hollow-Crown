// What a small child does: press everything, all the time, for ages.
//
//   mash FOLDER TRACE SEED MINUTES
//
// It plays a real journey up to some moment, puts the walkthrough down and
// starts pressing. Whatever happens, the game has to stay in one piece: there
// is always a save that loads, nobody's ever stuck in a page, and nobody's
// ever stuck in the ground.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static Game g;
static int tick_;
static unsigned seed;
static int roll(int n) {
    seed = seed * 1664525u + 1013904223u;
    return (int)((seed >> 12) % n);
}
static const char *route;
static int began;
static void fail(const char *what) {
    printf("FAIL %s: %s. Seed %d, tick %d, page %d, %s at %.3f %.3f %.3f\n", route, what, began, tick_, g.page, places[g.p.area].name, g.p.x, g.y, g.p.z);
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
static void press(Cmd c) {
    step(&g, c);
    if (g.save)
        finishSave(&g);
    if (tick_++ % 30 == 0)
        check();
}
// Leave whatever's open, the way that anybody would: B, and then A
static bool playing(void) {
    return g.page == PLAY;
}
static void outOfHere(void) {
    static const unsigned keys[] = {B, B, A, B, START};
    for (int i = 0; i < 3600 && !playing(); i++)
        press((Cmd){.hit = i % 24 ? 0 : keys[i / 24 % 5], .held = i % 24 ? 0 : keys[i / 24 % 5]});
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
    int until = lines < 4000 ? lines : lines / 40 * (1 + roll(39));
    Cmd c;
    while (tick_ < until && readCommand(in, &c))
        press(c);
    fclose(in);
    // Somebody finds the pad
    int end = tick_ + atoi(argv[4]) * 3600, pages[256] = {0}, areas = 0;
    static bool been[AREAS];
    static const unsigned face[] = {A, A, A, A, B, B, X, X, X, Y, Y, L, R, SPRINT, SHOT, UP, DOWN, LEFT, RIGHT, START, SELECT};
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
    finishSave(&g);
    if (g.card != CARD_OK)
        fail("it wouldn't save");
    static Game again;
    init(&again);
    resume(&again, s);
    if (!valid(&again.p))
        fail("it doesn't load");
    int seen = 0;
    for (int i = 0; i < COUNT(pages); i++)
        seen += pages[i] > 0;
    printf("PASS %s seed %d, %d pages and %d places\n", route, began, seen, areas);
}
