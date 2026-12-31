#include "charge.h"
#include "compass.h"
#include "progress.h"
#include "conversations.h"
#include "everywhere.h"
#include "level.h"
#include "pilot.h"
#include <string.h>

// She keeps whatever worked last. These are her rules, one at a time, then
// the whole bout by hand and the whole bout from the rail.
static Save friendly(unsigned rival) {
    Save p = everywhere;
    p.badges = GRADUATED;
    p.bestBout = 900;
    p.flags |= ARMED;
    p.weapon = SWORD;
    p.rival = rival;
    p.area = TRAINING;
    p.x = 0, p.z = -.9f;
    p.yaw = 0;
    return p;
}
static void rivalRecords(void) {
    for (unsigned k = 0; k <= RIVAL_BITS + 1; ++k) {
        Save p = friendly(k), back;
        unsigned habit = k / HABIT_STEP & 7;
        bool ok = k <= RIVAL_BITS && habit < HABITS_KNOWN && (!(k & HELD_FLOOR) || k & CAP_READ) &&
                  (!(k & CALLED_FLOOR) || k & TICK_READ) && (!habit || k & (CAP_READ | TICK_READ));
        assert(valid(&p) == ok);
        if (ok && k % 5 == 1)
            assert(writeSave(2, &p) && load(2, &back) == SLOT_READY && back.rival == k);
        p.bestBout = 0; // Nobody meets her best cap before the first clock
        assert(valid(&p) == !k);
    }
    Save p = friendly(0);
    p.blades = p.archery = p.magic = p.defense = p.exploration = p.crafting = 34;
    p.xp = 34 * XP_PER_LEVEL - 1;
    assert(!rivalReady(&p));
    p.xp = 34 * XP_PER_LEVEL;
    assert(rivalReady(&p));
    p.xp = 0;
    p.crafting = 35; // A cook's as good as anybody
    assert(rivalReady(&p));
    p.bestBout = 0;
    assert(!rivalReady(&p));
    puts("PASS every record of the best cap, and nobody turned away for how they got good");
}
static Game bout(int mode, unsigned rival, int site) {
    Game t;
    resume(&t, friendly(rival | CAP_READ | TICK_READ));
    t.opt.mode = mode;
    rivalVisit(&t, site);
    assert(t.bout.remembers && t.bout.rail == (site == ENSIGN_TICK) && t.bout.feathers == CAP_FEATHERS);
    assert(t.bout.breaths == RIVAL_BREATHS + !mode);
    t.bout.lull = 0;
    return t;
}
static void hitWith(Game *t, int weapon) {
    t->bout.lull = 0;
    rivalStruck(t, weapon);
}
static void rivalRules(void) {
    static const int arms[] = {SWORD, BOW, STAFF, MAUL}, kinds[] = {BY_CUT, BY_ARROW, BY_SPARK, BY_MAUL};
    for (int mode = 0; mode < 3; ++mode)
        for (int a = 0; a < COUNT(arms); ++a) {
            // The habit you came in with doesn't work first time.
            Game t = bout(mode, kinds[a] * HABIT_STEP, BEST_CAP);
            hitWith(&t, arms[a]);
            assert(t.bout.feathers == CAP_FEATHERS && t.bout.caught == 1);
            int b = (a + 1) % COUNT(arms), c = (a + 2) % COUNT(arms);
            hitWith(&t, arms[b]);
            assert(t.bout.feathers == CAP_FEATHERS - 1 && t.bout.watching == kinds[b]);
            // Three at once is one feather, not three.
            rivalStruck(&t, arms[c]);
            assert(t.bout.feathers == CAP_FEATHERS - 1);
            hitWith(&t, arms[b]);
            assert(t.bout.feathers == CAP_FEATHERS - 1 && t.bout.caught == 2);
            hitWith(&t, arms[a]);
            // She keeps two in mind on Legend, and yours was one of them.
            assert(t.bout.feathers == CAP_FEATHERS - (mode == 2 ? 1 : 2));
            hitWith(&t, arms[c]);
            assert(t.bout.feathers == CAP_FEATHERS - (mode == 2 ? 2 : 3));
            // Off her balance, anything's an answer. Once.
            t.enemy[CAPTAIN].stun = 60;
            hitWith(&t, arms[c]);
            assert(t.bout.watching == BY_ANSWER);
            t.enemy[CAPTAIN].stun = 60;
            int left = t.bout.feathers;
            hitWith(&t, arms[b]);
            assert(t.bout.feathers == left && !t.enemy[CAPTAIN].stun);
        }
    // Standing well back gets you two. Then she wants to see your face.
    Game t = bout(1, 0, BEST_CAP);
    t.p.z = -7;
    hitWith(&t, BOW), hitWith(&t, STAFF);
    assert(t.bout.feathers == CAP_FEATHERS - 2);
    hitWith(&t, BOW);
    assert(t.bout.feathers == CAP_FEATHERS - 2 && strstr(t.msg, "closer"));
    t.p.z = -.9f;
    hitWith(&t, BOW);
    assert(t.bout.feathers == CAP_FEATHERS - 3);
    puts("PASS she's ready for what worked, whatever that was, and it's never the end of the bout");
}
// Leave everything alone and let three (or four) wings land.
static void rivalLosing(void) {
    for (int mode = 0; mode < 3; ++mode)
        for (int rail = 0; rail < 2; ++rail) {
            Game t = bout(mode, 0, rail ? ENSIGN_TICK : BEST_CAP);
            int hp = t.p.hp, xp = t.p.xp, gold = t.p.gold, ticks = 0;
            if (rail)
                t.p.z = -7;
            while (t.bout.running && ticks++ < 3000)
                rivalTick(&t);
            assert(!t.bout.running && !stoodUp(&t.p) && t.p.hp == hp && t.p.xp == xp && t.p.gold == gold);
            assert(t.enemy[CAPTAIN].wait && valid(&t.p));
        }
    puts("PASS losing to her costs nothing but the bout");
}
// Tick waits to be told, and what you'd do yourself doesn't count.
static void rivalRail(void) {
    Game t = bout(1, 0, ENSIGN_TICK);
    t.p.z = -7;
    rivalStruck(&t, BOW);
    assert(t.bout.feathers == CAP_FEATHERS);
    Cmd c = railCall(&t, (Cmd){.hit = X, .held = X | L});
    assert(!c.hit && !c.held && t.bout.called == BY_CUT);
    railCall(&t, (Cmd){.hit = R});
    assert(t.bout.called == BY_CUT); // One thing at a time
    for (int i = 0; i < TICK_MOVE + 1; ++i)
        rivalTick(&t);
    assert(!t.bout.called && t.bout.feathers == CAP_FEATHERS - 1 && t.bout.watching == BY_CUT);
    // Her call has to come in the last few ticks to turn the wing.
    for (int early = 0; early < 2; ++early) {
        t = bout(1, 0, ENSIGN_TICK);
        Enemy *e = t.enemy + CAPTAIN;
        while (!(e->wind && e->wind == (early ? 24 : 6)))
            rivalTick(&t);
        railCall(&t, (Cmd){.hit = L});
        while (e->wind)
            rivalTick(&t);
        assert(t.bout.breaths == RIVAL_BREATHS && !!e->stun == !early);
    }
    Cmd same = {.hit = X | A, .held = L};
    t.bout.rail = false;
    c = railCall(&t, same);
    assert(c.hit == same.hit && c.held == same.held);
    puts("PASS four words from the rail, a moment early");
}
// Climb the whole ladder and see which level really is the next to give
// anything. Every mix of ranks, every level that anything hangs on.
static int gains(const Save *p) {
    int n = experienceBonus(p);
    for (int k = 0; k < SKILL_COUNT; ++k)
        n += 100 * unlockedSteps(travelerLevel(p), rank(p, k));
    return n;
}
static void promisedLevels(void) {
    static const int points[] = {0, 5, 15, 35, 60, 100}, stops[] = {1, 5, 8, 9, 11, 12, 34, 35, 99, 100, 101, 258, 1900};
    int none = 0, named = 0;
    for (int mix = 0; mix < 36; ++mix)
        for (int at = 0; at < COUNT(stops); ++at) {
            Save p = {.blades = points[mix % 6], .defense = points[mix / 6], .xp = (stops[at] - 1) * XP_PER_LEVEL + 7};
            int had = gains(&p), want = 0, skill;
            for (int lv = stops[at] + 1; lv <= 120 && !want; ++lv) {
                Save later = p;
                later.xp = (lv - 1) * XP_PER_LEVEL;
                if (gains(&later) > had)
                    want = lv;
            }
            assert(nextGrowth(&p, &skill) == want);
            char line[72];
            levelLine(&p, line, sizeof line);
            assert(strstr(line, want ? "level " : "learned") || (!want && stops[at] < 100 && strstr(line, "Practice")));
            assert((want && want > LAST_POWER_LEVEL) == (skill >= 0));
            named += want > 0;
            none += !want;
        }
    assert(named > 100 && none > 100);
    printf("PASS %d travelers told which level comes next, and %d told there isn't one\n", named, none);
}
void rivalChecks(void) {
    promisedLevels();
    rivalRecords();
    rivalRules();
    rivalLosing();
    rivalRail();
}

static int nextMove(void) {
    static const int order[] = {BY_CUT, BY_SPARK, BY_ARROW};
    const Bout *b = &g.bout;
    if (b->feathers == 1)
        return BY_CUT;
    for (int i = 0; i < COUNT(order); ++i)
        if (order[i] != b->watching && order[i] != b->before)
            return order[i];
    return BY_CUT;
}
static int keyFor(int kind) {
    return kind == BY_CUT ? X : kind == BY_SPARK ? R : SHOT;
}
static void rest(int ticks) {
    for (int i = 0; i < ticks; ++i)
        cmd((Cmd){0});
}
static void takeA(const char *name) {
    if (name)
        mark(name);
}
// Guard late, answer when she's off balance, and otherwise pick something
// she isn't watching for. Stop with this many feathers still on the cap.
static void seeItThrough(int until, const char *wingFrame, const char *flurryFrame, const char *guardFrame) {
    int cool = 0;
    for (int i = 0; i < 6000 && g.bout.running && g.bout.feathers > until; ++i) {
        const Enemy *e = g.enemy + CAPTAIN;
        const Bout *b = &g.bout;
        Cmd c = {0};
        cool -= cool > 0;
        if (e->wind && e->wind <= (b->rail ? 9 : 5) && !b->hold) {
            c.held = L;
            c.hit = b->rail ? b->guard || b->called ? 0 : L : e->wind == 5 ? L : 0;
        } else if (e->stun && b->watching != BY_ANSWER && !b->lull && !b->flurry && !cool) {
            c.hit = c.held = X;
            cool = 26;
        } else if (!e->stun && !b->lull && !b->flurry && !cool && !g.cool && !g.attack && (!e->wind || e->wind > 30)) {
            c.hit = c.held = keyFor(nextMove());
            cool = 26;
        }
        cmd(c);
        if (wingFrame && b->running && e->wind && e->wind < 30)
            takeA(wingFrame), wingFrame = NULL;
        if (flurryFrame && b->running && b->flurry && e->wind == 12)
            takeA(flurryFrame), flurryFrame = NULL;
        if (guardFrame && b->running && b->guard && e->wind && e->wind < 4)
            takeA(guardFrame), guardFrame = NULL;
        assert(g.page == PLAY && g.p.area == TRAINING);
    }
    if (wingFrame || flurryFrame || guardFrame)
        fprintf(stderr, "Never saw %s %s %s, feathers %d breaths %d caught %d\n", wingFrame ? wingFrame : "", flurryFrame ? flurryFrame : "", guardFrame ? guardFrame : "", g.bout.feathers, g.bout.breaths, g.bout.caught);
    assert(!wingFrame && !flurryFrame && !guardFrame);
}
static void hello(int site, const char *word, const char *frame) {
    look(sites[site].x, sites[site].z, .1f);
    assert(nearest(&g) == site);
    press(A);
    assert(g.page == TALK && g.dialog == site && strstr(g.msg, word) && strlen(g.msg) < 158);
    rest(40);
    mark(frame);
    press(A);
    assert(g.page == PLAY && !g.bout.running);
}
void oldFriendWalk(void) {
    ringFor(MAP_VALE);
    strollTo(WATCH_DOOR);
    use(WATCH_DOOR);
    assert(g.p.area == TRAINING && travelerLevel(&g.p) < LAST_POWER_LEVEL && rank(&g.p, BLADES) == 4);
    passWatch();
    assert(!rivalReady(&g.p) && !siteStands(&g, BEST_CAP));
    raceHer();
    assert(rivalReady(&g.p) && siteStands(&g, BEST_CAP) && siteStands(&g, ENSIGN_TICK));
    const int xp = g.p.xp, gold = g.p.gold, best = g.p.bestBout;

    go(-5.6f, -3.4f);
    hello(BEST_CAP, "whatever worked", "bestCap");
    use(BEST_CAP);
    assert(g.bout.remembers && !g.bout.watching);
    go(-.1f, -1.2f);
    look(0, 1.5f, .16f);
    // The same cut twice. She's ready for the second, and it costs a breath.
    while (g.bout.lull || g.enemy[CAPTAIN].wind)
        cmd((Cmd){0});
    press(X);
    rest(8);
    assert(g.bout.feathers == CAP_FEATHERS - 1 && g.bout.watching == BY_CUT);
    mark("firstFeather");
    while (g.bout.lull || g.attack || g.cool || g.enemy[CAPTAIN].wind)
        cmd((Cmd){0});
    press(X);
    rest(8);
    assert(g.bout.feathers == CAP_FEATHERS - 1 && g.bout.caught == 1);
    mark("sheWasWaiting");
    while (g.bout.breaths == RIVAL_BREATHS)
        cmd((Cmd){0});
    rest(4);
    mark("oneBadTurn");
    seeItThrough(1, "wingUp", NULL, NULL);
    assert(g.bout.breaths == RIVAL_BREATHS - 1);
    seeItThrough(0, NULL, "holdOn", NULL);
    rest(24);
    assert(!g.bout.running && (g.p.rival & HELD_FLOOR) && !(g.p.rival & CALLED_FLOOR));
    mark("sheBows");
    resumeTrip();
    assert(stoodUp(&g.p) && (g.p.rival / HABIT_STEP & 7));

    go(-6.5f, .1f);
    look(-7.7f, .3f, .05f);
    rest(20);
    mark("tickOnHerStool");
    hello(ENSIGN_TICK, "teapot", "sheCanDoEverything");
    use(ENSIGN_TICK);
    assert(g.bout.rail && g.bout.watching);
    go(-3.6f, -3.3f);
    look(.1f, .2f, .16f);
    seeItThrough(2, "callForTick", NULL, "saucepanLid");
    // Do nothing for once. Tick's had worse. She used to be a teapot.
    int breaths = g.bout.breaths;
    while (g.bout.breaths == breaths)
        cmd((Cmd){0});
    rest(5);
    mark("tickSitsDown");
    seeItThrough(0, NULL, "tickHoldsOn", NULL);
    rest(24);
    assert(!g.bout.running && (g.p.rival & CALLED_FLOOR));
    mark("sheBowsToTick");
    go(-4.8f, -2.4f);
    look(sites[BEST_CAP].x, sites[BEST_CAP].z - 1.5f, .05f);
    rest(20);
    mark("giltFeather");
    resumeTrip();
    assert(g.p.xp == xp && g.p.gold == gold && g.p.bestBout == best && valid(&g.p));
    puts("PASS six feathers by hand, six from the rail, and not a coin or a lesson for either");
}
