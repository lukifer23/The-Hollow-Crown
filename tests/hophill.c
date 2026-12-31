#include "conversations.h"
#include "dragonroads.h"
#include <stdlib.h>
#include <string.h>

// Flying lessons. Up, Fetch, and Mind the Curtains, and then how big to be.
static Game t;
static const unsigned three = SAW_HILL | MET_BILLOW | EVERY_CLOCK | EVERY_FIND | EVERY_HILL_LAMP;
static Save onHopHill(unsigned bits) {
    Save p = beforeCrosswinds();
    p.hop = bits;
    p.area = HOP_HILL, p.x = 0, p.z = -18.4f, p.yaw = 0;
    return p;
}
static void start(unsigned bits) {
    t = (Game){.p = onHopHill(bits), .opt = {.mode = 1}};
    t.p.post = t.p.warm = t.p.kinds = t.p.winds = t.p.peak = 0; // That comes after
    resume(&t, t.p);
    t.p.x = 0, t.p.z = -18.4f, t.page = PLAY;
    step(&t, (Cmd){0});
}
static void readable(const char *line) {
    if (strlen(line) > 157 || strchr(line, '%')) {
        fprintf(stderr, "%d letters: %s\n", (int)strlen(line), line);
        abort();
    }
    for (const char *c = line; *c; c++)
        assert(*c >= ' ' && *c <= '~');
}
static void waitTicks(int n) {
    while (n--)
        step(&t, (Cmd){0});
}
static void at(int site) {
    t.p.x = sites[site].x, t.p.z = sites[site].z, t.page = PLAY;
    assert(!solid(HOP_HILL, t.p.x, t.p.z, .32f) && hillSiteOpen(&t.p, site));
    interact(&t, site);
}
// Flown by looking: the nearest clock, by way of some warm air if it's getting low
static Cmd flying(const Game *g) {
    const HillTrip *h = &g->hill;
    const HillPoint *to = NULL;
    float best = 1e6f;
    for (int i = 0; i < HILL_CLOCKS; i++) {
        const float d = dist(h->x - hillClocks[i].x, h->z - hillClocks[i].z);
        if (!(h->caught >> i & 1) && d < best && h->y > hillClocks[i].y - 1.4f)
            best = d, to = hillClocks + i;
    }
    if (!to)
        for (int i = 0; i < WARM_SPOTS; i++) {
            const float d = dist(h->x - warmSpots[i].x, h->z - warmSpots[i].z);
            if (d < best)
                best = d, to = warmSpots + i;
        }
    const float turn = remainderf(atan2f(to->x - h->x, to->z - h->z) - h->yaw, 2 * PI);
    // Round and round the middle of it goes nowhere. Straighten up, and come back
    const float push = best < 5 && fabsf(turn) > 1.2f ? 0 : clamp(3 * turn, -1, 1);
    return (Cmd){.x = push, .hit = h->flaps && !h->flap && (h->y < to->y - .4f || h->y < 1.4f) ? A : 0};
}
static void lessonOne(void) {
    start(SAW_HILL);
    assert(nextHop(&t.p) == BILLOW && !hillSiteOpen(&t.p, TOP_STEP));
    at(BILLOW);
    assert(t.page == TALK && t.p.hop & MET_BILLOW && nextHop(&t.p) == TOP_STEP);
    readable(t.msg);
    // Straight down is a perfectly good landing, and so is walking away
    at(TOP_STEP);
    assert(t.page == HILL_GLIDE);
    waitTicks(20);
    step(&t, (Cmd){.hit = B});
    assert(t.page == PLAY && !t.hill.air && t.p.x == sites[TOP_STEP].x && valid(&t.p));
    // Doing nothing at all gets one, and it stays caught
    at(TOP_STEP);
    int n = 0;
    for (; t.page == HILL_GLIDE; n++) {
        step(&t, (Cmd){0});
        assert(n < 60 * 60 && t.hill.y < 8.5f && dist(t.hill.x / HILL_WIDE, t.hill.z / HILL_DEEP) < 1);
    }
    assert(t.p.hop & CLOCK_CAUGHT && !canGlide(&t.p) && valid(&t.p));
    // Holding on to one side for ever still comes down
    for (int k = -1; k <= 1; k += 2) {
        at(TOP_STEP);
        for (n = 0; t.page == HILL_GLIDE; n++) {
            step(&t, (Cmd){.x = k, .hit = n % 7 == 0 ? A : 0});
            assert(n < 60 * 240 && dist(t.hill.x / HILL_WIDE, t.hill.z / HILL_DEEP) < 1);
        }
    }
    int goes = 0;
    while (!canGlide(&t.p)) {
        const unsigned before = t.p.hop;
        at(TOP_STEP);
        for (n = 0; t.page == HILL_GLIDE; n++) {
            step(&t, flying(&t));
            if (n > 60 * 120)
                fprintf(stderr, "Round and round: %x at %.1f %.1f %.1f\n", t.hill.caught, t.hill.x, t.hill.y, t.hill.z), abort();
        }
        assert((t.p.hop & before) == before && ++goes < 6);
    }
    assert(valid(&t.p) && nextHop(&t.p) == HILL_FIND);
    // And again, for the fun of it, with all five back
    at(TOP_STEP);
    assert(!t.hill.caught);
    step(&t, (Cmd){.hit = B});
    printf("PASS lesson one is Up, in %d more goes, and nobody bumped into anything\n", goes);
}
static void lessonTwo(void) {
    bool turnip = false;
    start(SAW_HILL | MET_BILLOW | EVERY_CLOCK);
    for (int i = 0; i < HILL_FINDS; i++) {
        const int site = HILL_FIND + i;
        assert(nextHop(&t.p) == site);
        for (int go = 0; go < 2 && !(t.p.hop & (unsigned)FIND_FETCHED << i); go++) {
            at(site);
            interact(&t, site); // One thing at a time
            for (int k = 0; k < FETCH_TICKS + 5 && t.hill.fetch; k++)
                waitTicks(1);
            assert(!t.hill.fetch);
            turnip |= t.page == PLAY;
        }
        assert(t.page == TALK && t.dialog == site && !hillSiteOpen(&t.p, site) && valid(&t.p));
        readable(t.msg);
        t.page = PLAY;
    }
    assert(turnip && canFetch(&t.p) && nextHop(&t.p) == HILL_LAMP);
    // Something nice, once a day and no more, if you go for a walk
    Save q = t.p;
    t = (Game){.p = beforeCrosswinds(), .opt = {.mode = 1}};
    t.p.post = t.p.warm = t.p.kinds = t.p.winds = t.p.peak = 0, t.p.hop = q.hop, t.p.flags |= COMPANION, t.p.resting = 0, t.p.area = FIELD, t.p.riding = 0;
    // Check each find, including a full pocket and a later successful try.
    const Save startWalk = t.p;
    const int finds[] = {STARBLOOM, COMB, TROUT, STARBLOOM, SKY_GLASS};
    for (int i = 0; i < COUNT(finds); i++) {
        int id = finds[i];
        t.p = startWalk;
        t.p.clock = 97 * ((i + 5 - t.p.xp % 5) % 5);
        t.page = PLAY, t.moving = 1;
        assert(changeStock(&t.p, id, 99 - stock(&t.p, id)));
        t.hill.stroll = 60 * 70 - 1;
        hillTick(&t);
        assert(t.p.xp == startWalk.xp && !(t.p.hop & BROUGHT_ONE) && stock(&t.p, id) == 99);
        assert(changeStock(&t.p, id, -1));
        t.hill.stroll = 60 * 70 - 1;
        hillTick(&t);
        assert(t.p.xp == startWalk.xp + 5 && (t.p.hop & BROUGHT_ONE) && stock(&t.p, id) == 99);
        assert(valid(&t.p));
    }
    t.p = startWalk;
    int gifts = 0, had = 0;
    for (int day = 0; day < 2; day++) {
        for (int i = 0; i < 60 * 200; i++) {
            t.page = PLAY, t.moving = 1;
            const bool before = t.p.hop & BROUGHT_ONE;
            hillTick(&t);
            gifts += !before && t.p.hop & BROUGHT_ONE;
        }
        assert(gifts == ++had && valid(&t.p));
        hopMorning(&t.p);
        assert(!(t.p.hop & BROUGHT_ONE));
    }
    puts("PASS lesson two is Fetch: five lost things, one turnip, and something nice most days");
}
static void lessonThree(void) {
    start(SAW_HILL | MET_BILLOW | EVERY_CLOCK | EVERY_FIND);
    // Just before the wind, and out it goes
    while (t.hill.wind % WIND_EVERY < WIND_EVERY - WIND_BLOWS - 60)
        waitTicks(1);
    at(HILL_LAMP);
    waitTicks(BREATH_TICKS);
    assert(t.hill.taking[0]);
    waitTicks(60);
    assert(!t.hill.taking[0] && !(t.p.hop & EVERY_HILL_LAMP) && hillWindy(&t));
    for (int i = 0; i < HILL_LAMPS; i++) {
        assert(nextHop(&t.p) == HILL_LAMP + i);
        while (hillWindy(&t))
            waitTicks(1);
        while (t.hill.wind % WIND_EVERY > 60)
            waitTicks(1);
        at(HILL_LAMP + i);
        waitTicks(BREATH_TICKS + LAMP_TAKES + 2);
        assert(t.p.hop & (unsigned)LAMP_LIT << i && !hillSiteOpen(&t.p, HILL_LAMP + i) && valid(&t.p));
    }
    waitTicks(3 * WIND_EVERY); // It stays lit now, whatever the wind says
    assert(canLight(&t.p) && lessonsPassed(&t.p) && nextHop(&t.p) == TALL_POST);
    puts("PASS lesson three is Lamps: seven, and the wind only got the first one");
}
static void bigOrLittle(void) {
    start(three);
    const float small = cinderSize(&t.p);
    at(TALL_POST);
    assert(t.page == HILL_TALL && t.hill.little);
    step(&t, (Cmd){.hit = B});
    assert(t.page == PLAY && t.p.hop == three);
    at(TALL_POST);
    step(&t, (Cmd){.hit = RIGHT});
    step(&t, (Cmd){.hit = A});
    assert(t.page == TALK && cinderGrown(&t.p) && cinderSize(&t.p) > 1.4f * small && nextHop(&t.p) < 0 && sideDone(&t.p, SIDE_LESSONS) && valid(&t.p));
    readable(t.msg);
    // Staying little is every bit as finished
    at(TALL_POST);
    assert(t.page == HILL_TALL && !t.hill.little);
    step(&t, (Cmd){.hit = LEFT});
    step(&t, (Cmd){.hit = A});
    assert(!cinderGrown(&t.p) && cinderSize(&t.p) == small && sideDone(&t.p, SIDE_LESSONS) && valid(&t.p));
    readable(t.msg);
    // And from the Friends page, as often as anybody likes
    for (int i = 0; i < 4; i++) {
        t.page = BOOK, t.bookTab = FRIENDS, t.row = BELLWING;
        step(&t, (Cmd){.hit = SHOT});
        assert(t.page == BOOK && t.bookTab == FRIENDS && cinderGrown(&t.p) == (i % 2 == 0) && valid(&t.p));
    }
    // Everybody says something you can read, however far you've got, and whatever she's called
    static const unsigned far[] = {SAW_HILL | MET_BILLOW, SAW_HILL | MET_BILLOW | CLOCK_CAUGHT, SAW_HILL | MET_BILLOW | EVERY_CLOCK, SAW_HILL | MET_BILLOW | EVERY_CLOCK | FIND_FETCHED,
                                   SAW_HILL | MET_BILLOW | EVERY_CLOCK | EVERY_FIND, (SAW_HILL | MET_BILLOW | EVERY_CLOCK | EVERY_FIND) | LAMP_LIT, three, three | STOOD_TALL, three | STOOD_TALL | GROWN_UP};
    for (int i = 0; i < COUNT(far); i++)
        for (int k = 0; k < 4; k++) {
            start(far[i]);
            assert(valid(&t.p));
            t.hill.again = k;
            at(k == 3 ? HILL_BOARD : BILLOW);
            assert(t.page == TALK);
            readable(t.msg);
            assert(strlen(hillHint(&t.p)) < 160);
        }
    // Kept, and never half kept
    Save back;
    t.p.hop = three | STOOD_TALL | GROWN_UP | BROUGHT_ONE;
    assert(valid(&t.p) && writeSave(1, &t.p) && load(1, &back) > 0 && back.hop == t.p.hop);
    static const unsigned bad[] = {MET_BILLOW, SAW_HILL | CLOCK_CAUGHT, three | GROWN_UP, SAW_HILL | MET_BILLOW | STOOD_TALL, SAW_HILL | BROUGHT_ONE, HOP_BITS + 1u};
    for (int i = 0; i < COUNT(bad); i++) {
        back.hop = bad[i];
        assert(!validHop(&back));
    }
    back.hop = SAW_HILL, back.flags &= ~HATCH;
    assert(!validHop(&back) && !hillOpen(&back) && !sideOpen(&back, SIDE_LESSONS));
    puts("PASS big or little, and it's never the last word");
}
void hillChecks(void) {
    lessonOne();
    lessonTwo();
    lessonThree();
    bigOrLittle();
}

static void shut(void) {
    for (int i = 0; i < 4 && g.page == TALK; i++)
        press(A);
    assert(g.page == PLAY);
}
// Over the stile with a small dragon, and back with whichever size suits
void hillWalk(void) {
    assert(hillOpen(&g.p) && !g.p.hop && sideOpen(&g.p, SIDE_LESSONS) && sideSite(&g.p, SIDE_LESSONS) == HILL_STILE);
    if (g.p.area != BACK_YARD) {
        strollTo(COTTAGE);
        press(A);
        go(0, 0);
        go(1.2f, 3);
        strollTo(BIG_DOOR);
        press(A);
        strollTo(YARD_DOOR);
        press(A);
    }
    strollTo(HILL_STILE);
    press(A);
    assert(g.p.area == HOP_HILL && g.p.hop == SAW_HILL);
    pauseSteps(60);
    mark("overTheStile");
    strollTo(BILLOW);
    press(A);
    pauseSteps(60);
    mark("auntieBillow");
    shut();
    strollTo(TOP_STEP);
    for (int go = 0; go < 6 && !canGlide(&g.p); go++) {
        press(A);
        assert(g.page == HILL_GLIDE);
        for (int i = 0; i < 60 * 90 && g.page == HILL_GLIDE; i++) {
            cmd(flying(&g));
            if (!go && i == 110)
                mark("offTheTopStep");
        }
        assert(g.page == PLAY);
        pauseSteps(30);
    }
    assert(canGlide(&g.p));
    static const int round[HILL_FINDS] = {3, 2, 1, 0, 4};
    for (int i = 0; i < HILL_FINDS; i++) {
        const int k = round[i];
        strollTo(HILL_FIND + k);
        for (int go = 0; go < 2 && !(g.p.hop & (unsigned)FIND_FETCHED << k); go++) {
            press(A);
            for (int n = 0; n < FETCH_TICKS + 10 && g.page == PLAY && g.hill.fetch; n++) {
                pauseSteps(1);
                if (n == 104 && k == 1)
                    mark(go ? "someGlasses" : "aLovelyTurnip");
            }
        }
        assert(g.p.hop & (unsigned)FIND_FETCHED << k);
        shut();
    }
    for (int i = 0; i < HILL_LAMPS; i++) {
        strollTo(HILL_LAMP + i);
        for (int n = 0; n < 2 * WIND_EVERY && (hillWindy(&g) || g.hill.wind % WIND_EVERY > WIND_EVERY - WIND_BLOWS - BREATH_TICKS - LAMP_TAKES - 20); n++)
            pauseSteps(1);
        press(A);
        pauseSteps(16);
        if (i == 3)
            mark("mindTheCurtains");
        for (int n = 0; n < BREATH_TICKS + LAMP_TAKES + 5 && !(g.p.hop & (unsigned)LAMP_LIT << i); n++)
            pauseSteps(1);
        assert(g.p.hop & (unsigned)LAMP_LIT << i);
    }
    strollTo(TALL_POST);
    press(A);
    assert(g.page == HILL_TALL);
    pauseSteps(20);
    mark("howBigIsCinder");
    press(RIGHT);
    press(A);
    pauseSteps(60);
    mark("tallerThanTheDoor");
    shut();
    assert(cinderGrown(&g.p) && sideDone(&g.p, SIDE_LESSONS) && valid(&g.p));
    strollTo(HILL_OUT);
    press(A);
    assert(g.p.area == BACK_YARD);
    strollTo(YARD_OUT);
    press(A);
    strollTo(LEAVE);
    press(A);
    assert(g.p.area == FIELD);
    strollTo(KEEPER);
    look(-3, -1.1f, -.2f);
    pauseSteps(40);
    mark("bigOnTheBell");
    Save kept = safeProfile(&g), back;
    assert(valid(&kept) && writeSave(g.slot, &kept) && load(g.slot, &back) == SLOT_READY && back.hop == g.p.hop);
    puts("PASS three lessons, one turnip, and home with somebody big");
}
