#include "pilot.h"
#include "conversations.h"

static void page(int mode) {
    if (g.page != RAIN_PAGE || g.rain.mode != mode || !valid(&g.p))
        fprintf(stderr, "Tallrain: wanted %d, got %d:%d in %s, chart %06x, log %x, %s\n", mode,
                g.page, g.rain.mode, places[g.p.area].name, g.p.tallrain, g.p.passage, g.msg);
    assert(g.page == RAIN_PAGE && g.rain.mode == mode && valid(&g.p));
}
static void openSite(int id) {
    assert(g.page == PLAY && g.p.area == sites[id].area);
    strollTo(id);
    assert(nearest(&g) == id);
    press(A);
}
static void returnBoat(void) {
    openSite(RAIN_JETTY);
    page(RAIN_BACK);
    press(A);
    assert(g.page == PLAY && g.p.area == SHIP_DECK);
    resumeTrip();
}
static void learnKnots(void) {
    int xp = g.p.xp, gold = g.p.gold;
    assert(!(g.p.tallrain & TIDE_LESSON));
    press(R);
    page(RAIN_KNOTS);
    if (xp < 5000) {
        assert(!knotCredit(&g.p));
        press(A);
        page(RAIN_TRY);
        press(A);
        assert(g.rain.message && !g.rain.score);
        press(LEFT);
        press(A);
        assert(g.rain.score == 1);
        press(B);
        page(RAIN_KNOTS);
        assert(!(g.p.tallrain & TIDE_LESSON));
        press(A);
        press(LEFT);
        press(A);
        mark("paperFerry");
        press(RIGHT);
        press(A);
        page(RAIN_KNOTS);
        assert(g.p.tallrain & TIDE_LESSON);
        press(UP);
        assert(g.rain.pick == 1);
    } else {
        assert(knotCredit(&g.p) && (g.p.school & WATER_RIGHT));
        assert(!g.rain.pick && !(g.p.tallrain & TIDE_LESSON));
    }
    mark("aLengthOfLine");
    press(A);
    page(RAIN_LEGEND);
    assert((g.p.tallrain & TIDE_KNOT) == (xp < 5000 ? SLIP_KNOT : FAST_KNOT));
    assert(g.p.xp == xp && g.p.gold == gold);
    press(R);
    press(DOWN);
    press(B);
    page(RAIN_LEGEND);
    assert((g.p.tallrain & TIDE_KNOT) == (xp < 5000 ? SLIP_KNOT : FAST_KNOT));
}
static void upRiver(bool first) {
    if (first) {
        assert(!g.p.tallrain && !hasLead(&g.p, Q_TALLRAIN));
        press(SELECT);
        assert(g.page == BOOK && journalRow(&g.p, Q_TALLRAIN) < 0);
        press(SPRINT);
        for (int i = 0; i < g.index.count && g.index.ids[g.index.cursor] != Q_TALLRAIN; i++)
            press(UP);
        assert(g.page == CONTENTS && g.index.ids[g.index.cursor] == Q_TALLRAIN);
        mark("theBlankInTheMiddle");
        press(X);
        resumeTrip();
        assert(hasLead(&g.p, Q_TALLRAIN) && g.p.tracked == Q_TALLRAIN &&
               goal(&g)->site == SALT_TENDER);
        openSite(SALT_TENDER);
        assert(g.page == SHIP_PAGE);
        press(A);
        assert(g.p.area == SHIP_DECK && goal(&g)->site == RAIN_PASSAGE);
        approach(RAIN_PASSAGE, 4.25f, NULL);
        look(3.23f, 10.31f, .1f);
        pauseSteps(54);
        mark("eastward");
    }
    openSite(RAIN_PASSAGE);
    page(RAIN_OUT);
    if (first) {
        press(B);
        assert(!g.p.tallrain && g.p.area == SHIP_DECK);
        press(A);
    }
    press(A);
    assert(g.page == PLAY && g.p.area == TALLRAIN);
    resumeTrip();
    if (first) {
        assert(goal(&g)->site == PINDA && !hasLead(&g.p, Q_TALLRAIN));
        look(0, 10, .056f);
        pauseSteps(72);
        mark("lastFerry");
        openSite(PINDA);
        page(RAIN_ASK);
        pauseSteps(70);
        mark("twoPencils");
        press(A);
        page(RAIN_STORY);
        press(B);
        assert(!(g.p.tallrain & FERRY_SHEET));
        press(A);
        press(A);
        press(A);
        page(RAIN_LEGEND);
        assert(g.p.tallrain == (SAILED_EAST | FERRY_SHEET));
        learnKnots();
        press(B);
        unsigned learned = g.p.tallrain;
        resumeTrip();
        assert(learned == g.p.tallrain && (learned & TIDE_LESSON));
        assert(goal(&g)->site == TALL_MOTH);
    }
}
static void plot(int i) {
    int xp = g.p.xp;
    openSite(TALL_MOTH + i);
    page(RAIN_CHART);
    press(A);
    assert(g.rain.message && !(g.p.tallrain & (MOTH_BANK << i)));
    press(X);
    // Read the two mouths of each bamboo strip. Work down at Fan
    // and up at Ibis. Use the controls, including real linked rolls.
    const int slots[3][3] = {{1, 3, 2}, {3, 1, 2}, {0, 1, 3}};
    for (int j = 0; j < 3; j++) {
        int row = i == 2 ? 2 - j : j;
        while (g.rain.row != row)
            press(DOWN);
        for (int k = 0; k < 5 && g.rain.tile[row] != slots[i][row]; k++)
            press(g.rain.place == 1 ? LEFT : RIGHT);
        assert(g.rain.tile[row] == slots[i][row]);
        pauseSteps(24);
    }
    assert(soundMap(&g.rain));
    mark(((const char *[]){"mothBoard", "fanBoard", "ibisBoard"})[i]);
    press(A);
    page(RAIN_LINE);
    assert(g.p.xp == xp + 10 && (g.p.tallrain & (MOTH_BANK << i)));
    pauseSteps(66);
    press(X);
    pauseSteps(26);
    mark(((const char *[]){"mothAnswers", "fanAnswers", "ibisAnswers"})[i]);
    press(B);
    resumeTrip();
    openSite(TALL_MOTH + i);
    page(RAIN_LINE);
    press(A);
    assert(g.page == PLAY && g.p.xp == xp + 10);
}
static void resin(bool freePod) {
    int gold = g.p.gold, price = pitchCost(&g.p);
    if (freePod) {
        openSite(RESIN_TREE);
        page(RAIN_BASKET);
        press(A);
        assert(g.p.tallrain & POD_FOUND);
        press(A);
        assert(g.page == PLAY && g.p.gold == gold);
    }
    openSite(POD_STALL);
    page(RAIN_COAT);
    if (!freePod) {
        press(A);
        page(RAIN_PAY);
        press(B);
        assert(g.p.gold == gold && !(g.p.tallrain & POD_FOUND));
        press(A);
        press(A);
        assert((g.p.tallrain & POD_BOUGHT) && g.p.gold == gold - price);
        press(B);
        resumeTrip();
        openSite(POD_STALL);
    }
    page(RAIN_COAT);
    press(A);
    page(RAIN_BENCH);
    mark("rubberFromAFig");
    press(B);
    assert(!(g.p.tallrain & RESIN_SHOES));
    for (int n = 0; n < 3; n++) {
        press(A);
        press(A);
        assert(g.p.tallrain & RESIN_SHOES);
        assert(!!(g.p.tallrain & SHOES_ON) == !(n % 2));
        press(B);
        resumeTrip();
        assert(g.p.gold == gold - (freePod ? 0 : price));
        if (n < 2)
            openSite(POD_STALL);
    }
}
static void legend(void) {
    press(SELECT);
    assert(g.page == BOOK && g.row == Q_TALLRAIN);
    mark("ferryBook");
    press(Y);
    page(RAIN_LEGEND);
    press(RIGHT);
    press(X);
    pauseSteps(29);
    mark("myRiver");
    unsigned knot = g.p.tallrain & TIDE_KNOT;
    press(R);
    page(RAIN_KNOTS);
    while (g.rain.pick != 2)
        press(DOWN);
    press(A);
    assert(!(g.p.tallrain & TIDE_KNOT) && (g.p.tallrain & TIDE_LESSON));
    press(R);
    press(DOWN);
    assert(!g.rain.pick);
    if (knot == SLIP_KNOT)
        press(DOWN);
    press(A);
    assert((g.p.tallrain & TIDE_KNOT) == knot);
    press(B);
    assert(g.page == BOOK && g.row == Q_TALLRAIN);
    press(B);
    assert(g.page == PLAY);
}
static void followCalls(void) {
    page(RAIN_GATE);
    press(A);
    page(RAIN_ROPES);
    press(RIGHT);
    press(A);
    assert(g.rain.message == 1 && !(g.p.tallrain & THREE_MUFFLES));
    press(Y);
    press(DOWN);
    press(X);
    page(RAIN_LEGEND);
    press(B);
    assert(g.rain.pick == 1 && !g.rain.place);
    press(LEFT);
    press(A);
    assert(g.p.tallrain & MOTH_WRAP);
    press(B);
    press(B);
    resumeTrip();
    openSite(BELL_GROVE);
    press(X);
    press(A);
    page(RAIN_MARCH);
    pauseSteps(57);
    press(START);
    press(B);
    page(RAIN_GATE);
    assert(g.p.tallrain & MOTH_WRAP);
    press(A);
    assert(g.rain.place == 1);
    press(RIGHT);
    pauseSteps(25);
    mark("wrongClapper");
    press(A);
    assert(g.p.tallrain & FAN_WRAP);
    press(DOWN);
    press(LEFT);
    press(X);
    pauseSteps(54);
    press(A);
    assert((g.p.tallrain & THREE_MUFFLES) == THREE_MUFFLES);
    page(RAIN_REST);
    press(A);
    assert(!(g.p.tallrain & CAUGHT_ECHO));
}
// Cross the open strip. Watch the bronze pad, then catch the echo
// six ticks from its mark. No magic or purchased weapons required.
static Cmd keepTime(const Game *now) {
    const Tambour *d = &now->drum;
    float tx = 3.18f * drumSide(d), tz = d->step == DRUM_REACH ? drumPlateZ(d) : -3.75f;
    float x = tx - d->x, z = tz - d->z;
    Cmd out = {.x = clamp(x * 5, -1, 1), .z = clamp(z * 5, -1, 1)};
    if (d->step == DRUM_REACH) {
        if (now->p.weapon == BOW) {
            if (d->draw < pullTime(bowLimb(&now->p)))
                out.held = X;
        } else if (dist(x, z) < 1.52f)
            out.hit = out.held = X;
    } else if (d->step >= DRUM_LIFT) {
        out.x = out.z = 0;
        if (d->step == DRUM_ECHO && d->length - d->beat <= 6)
            out.held = L;
    }
    return out;
}
static void meetTambour(void) {
    press(X);
    page(RAIN_LISTEN);
    press(RIGHT);
    press(LEFT);
    press(A);
    page(RAIN_MARCH);
    pauseSteps(42);
    press(START);
    page(RAIN_STOP);
    int was = g.drum.beat;
    pauseSteps(43);
    assert(g.drum.beat == was);
    press(A);
    for (int t = 0; t < 3000 && g.rain.mode == RAIN_MARCH; t++) {
        Tambour *d = &g.drum;
        if (d->step == DRUM_LOOK && d->beat == 66 && !d->round)
            mark("heRingsForBoats");
        if (d->step == DRUM_SWEEP && d->beat == 29 && d->round == 2)
            mark("twoShadows");
        if (d->step == DRUM_ECHO && d->beat == d->length - 5 && !d->round)
            mark("answeringStrike");
        if (d->step == DRUM_LAND && d->beat == 9 && d->round == 1)
            mark("ferryCatch");
        cmd(keepTime(&g));
    }
    page(RAIN_REST);
    assert((g.p.tallrain & CAUGHT_ECHO) && (g.p.tallrain & RINGER_STAR) && g.drum.caught == 3);
    press(A);
}
static void backForTea(bool fought) {
    int xp = g.p.xp, gold = g.p.gold;
    openSite(PINDA);
    assert(g.page == TALK && g.dialog == PINDA && (g.p.tallrain & PINDA_POST));
    mark("tomorrowsRun");
    sayGoodbye();
    returnBoat();
    openSite(RAIN_PASSAGE);
    press(X);
    assert(g.p.tallrain & MAP_POSTED);
    press(B);
    openSite(SHIP_STAIR);
    openSite(GALLEY_BRIM);
    assert(g.page == TALK && g.dialog == GALLEY_BRIM && (g.p.tallrain & RETURN_CARGO));
    mark("orangePeel");
    sayGoodbye();
    resumeTrip();
    assert((g.p.tallrain & (MAP_POSTED | RETURN_CARGO)) == (MAP_POSTED | RETURN_CARGO));
    openSite(MESS_POT);
    assert(g.page == SHIP_PAGE && g.helm.mode == SEA_STEW);
    mark("allInOnePiece");
    press(B);
    openSite(GALLEY_STAIR);
    openSite(SHIP_STERN);
    press(A);
    assert(g.p.area == FIELD && g.page == PLAY);
    resumeTrip();
    assert(completed(&g.p, Q_TALLRAIN) && (g.p.tallrain & NEW_CHANNEL));
    assert(!!(g.p.tallrain & CAUGHT_ECHO) == fought && g.p.tracked == Q_TALLRAIN);
    assert(g.p.xp == xp && g.p.gold == gold);
}
void tallrainWalk(bool fought) {
    int xp = g.p.xp;
    upRiver(true);
    if (fought)
        plot(0);
    else {
        resin(false);
        openSite(RAIN_LEDGE);
        press(Y);
        assert(g.p.tallrain & SAW_BEACON);
        mark("shiningSix");
        press(B);
        openSite(WATER_STAIR);
        press(A);
        press(R);
        assert((g.p.tallrain & (FROST_STONE | VINE_PATH)) == (FROST_STONE | VINE_PATH));
        mark("aFigHasStairs");
        press(X);
        assert(g.page == PLAY && g.p.area == TALLRAIN && g.p.z > 20);
        openSite(RESIN_TREE);
        press(X);
        assert(g.page == PLAY && g.p.z < 0);
        plot(2);
    }
    returnBoat();
    upRiver(false);
    plot(1);
    plot(fought ? 2 : 0);
    assert(g.p.xp == xp + 30 && goal(&g)->site == BELL_GROVE);
    if (fought)
        resin(true);
    legend();
    approach(BELL_GROVE, 8, NULL);
    look(2, 31, -.045f);
    pauseSteps(62);
    mark("underSixBells");
    openSite(BELL_GROVE);
    page(RAIN_GATE);
    if (fought)
        meetTambour();
    else
        followCalls();
    assert(g.page == PLAY && g.p.xp == xp + 30 && goal(&g)->site == FERRY_POST);
    resumeTrip();
    approach(FERRY_POST, 7, NULL);
    look(8, -32, .06f);
    pauseSteps(85);
    mark("ferryAtLast");
    openSite(FERRY_POST);
    page(RAIN_HOME);
    mark("twoForTheMap");
    press(B);
    assert(!completed(&g.p, Q_TALLRAIN));
    press(A);
    press(A);
    page(RAIN_POST);
    assert(g.p.xp == xp + 115 && completed(&g.p, Q_TALLRAIN));
    mark("firstOranges");
    press(A);
    resumeTrip();
    openSite(FERRY_POST);
    assert(g.page == TALK && g.p.xp == xp + 115);
    sayGoodbye();
    backForTea(fought);
    printf("PASS river %06x lead %d, XP %d gold %d\n", g.p.tallrain, g.p.tracked, g.p.xp, g.p.gold);
}

// A second crossing from an empty pocket. This traveler follows the
// ropes with no river lesson, magic, gear or recorded bout to lean on.
void quietFerry(void) {
    assert(g.p.gold == 0 && !g.p.tallrain);
    int xp = g.p.xp;
    openSite(SALT_TENDER);
    press(A);
    openSite(RAIN_PASSAGE);
    press(A);
    openSite(PINDA);
    press(A);
    press(A);
    page(RAIN_LEGEND);
    press(B);
    plot(1);
    plot(2);
    plot(0);
    openSite(BELL_GROVE);
    page(RAIN_GATE);
    press(A);
    press(A);
    assert(g.p.tallrain & MOTH_WRAP);
    press(DOWN);
    press(RIGHT);
    press(A);
    press(DOWN);
    press(LEFT);
    press(A);
    page(RAIN_REST);
    press(A);
    openSite(FERRY_POST);
    press(A);
    press(A);
    returnBoat();
    openSite(SHIP_STERN);
    press(A);
    assert(g.p.area == FIELD && g.page == PLAY && completed(&g.p, Q_TALLRAIN));
    assert(g.p.xp == xp + 115 && !g.p.gold && !g.p.school &&
           g.p.tallrain == (SAILED_EAST | FERRY_SHEET | TALL_CHART | THREE_MUFFLES | NEW_CHANNEL | FERRY_HOME));
    resumeTrip();
}

static void proveStrips(void) {
    for (int place = 0; place < RAIN_STATIONS; place++) {
        int solved = 0;
        for (int i = 0; i < 125; i++) {
            Game a = {
                .page = RAIN_PAGE,
                .rain = {.mode = RAIN_CHART, .place = place, .tile = {i % 5, i / 5 % 5, i / 25}}};
            Rainbook *r = &a.rain;
            bool fits = true;
            for (int c = 0; c < 5; c++) {
                if (!!(bendCell(r, 0, c) & LINE_UP) != (c == bankPin(place, false)))
                    fits = false;
                if (!!(bendCell(r, 2, c) & LINE_DOWN) != (c == bankPin(place, true)))
                    fits = false;
                for (int row = 0; row < 3; row++) {
                    int tile = bendCell(r, row, c);
                    if ((!c && (tile & LINE_LEFT)) || (c == 4 && (tile & LINE_RIGHT)))
                        fits = false;
                    if (row && !!(tile & LINE_UP) != !!(bendCell(r, row - 1, c) & LINE_DOWN))
                        fits = false;
                }
            }
            assert(fits == soundMap(r));
            if (fits)
                solved++;
            for (int j = 0; j < 3; j++) {
                r->row = place == 2 ? 2 - j : j;
                int target = bankPin(place, false);
                for (int y = 0; y < r->row; y++)
                    for (int x = 0; x < 5; x++)
                        if (bendCell(r, y, x) & LINE_DOWN)
                            target = x;
                for (int n = 0; n < 5 && r->tile[r->row] != target; n++)
                    rainInput(&a, (Cmd){.hit = RIGHT});
            }
            if (place < 2)
                assert(soundMap(r));
            else {
                rainInput(&a, (Cmd){.hit = X});
                for (int n = 0; n < 3; n++)
                    rainInput(&a, (Cmd){.hit = UP});
                const int top[] = {0, 1, 3};
                for (int j = 2; j >= 0; j--) {
                    r->row = j;
                    for (int n = 0; n < 5 && r->tile[j] != top[j]; n++)
                        rainInput(&a, (Cmd){.hit = LEFT});
                }
                assert(soundMap(r));
            }
            rainInput(&a, (Cmd){.hit = A});
            assert(r->mode == RAIN_LINE && a.p.xp == 10 && (a.p.tallrain & (MOTH_BANK << place)));
        }
        assert(solved == 1);
    }
}
static void everyClapper(void) {
    unsigned old = SAILED_EAST | FERRY_SHEET | TALL_CHART;
    for (unsigned mask = 0; mask < 8; mask++)
        for (int i = 0; i < 3; i++)
            for (int side = 0; side < 2; side++) {
                Game a = {.p = {.tallrain = old | mask * MOTH_WRAP, .passage = FIRST_VOYAGE},
                          .page = RAIN_PAGE,
                          .rain = {.place = i, .mode = RAIN_ROPES, .pick = side}};
                unsigned held = a.p.tallrain;
                rainInput(&a, (Cmd){.hit = A});
                unsigned wrap = i == 1 ? !side : side;
                if (wrap || (held & (MOTH_WRAP << i)))
                    assert(a.p.tallrain == held && !a.save);
                else {
                    assert((a.p.tallrain & (MOTH_WRAP << i)) && a.save);
                    assert(validRain(&a.p));
                }
            }
    Save p = {.area = TALLRAIN,
              .passage = FIRST_VOYAGE,
              .tallrain = old | NEW_CHANNEL | CAUGHT_ECHO | FERRY_HOME};
    assert(validRain(&p));
    unsigned complete = p.tallrain;
    for (unsigned bit = 1; bit <= FERRY_HOME; bit <<= 1) {
        p.tallrain = complete ^ bit;
        assert(validRain(&p) == (bit == FERRY_HOME || !!(bit & THREE_MUFFLES)));
    }
    p.tallrain = complete | TIDE_LESSON;
    assert(validRain(&p));
    for (int n = 23; n < 32; n++) {
        p.tallrain = complete | (1u << n);
        assert(!validRain(&p));
    }
    p.tallrain = complete | TIDE_LESSON | TIDE_KNOT;
    assert(!validRain(&p));
    p.tallrain = SAILED_EAST | TIDE_LESSON;
    assert(!validRain(&p));
    p.tallrain = complete | THREE_MUFFLES;
    assert(!validRain(&p));
    p.tallrain = complete | SHOES_ON;
    assert(!validRain(&p));
    p.tallrain = complete | POD_BOUGHT;
    assert(!validRain(&p));
    p.tallrain = complete | VINE_PATH;
    assert(!validRain(&p));
    p.school = BED_LESSON;
    assert(validRain(&p));
    p.passage = 0;
    assert(!validRain(&p));
    p.tallrain = 0;
    assert(!validRain(&p));
    p.area = FIELD;
    assert(validRain(&p));
}
static void catchTrials(void) {
    int weapons[] = {0, SWORD, BOW, MAUL, STAFF};
    for (int n = 0; n < COUNT(weapons); n++)
        for (int both = 0; both < 4; both++) {
            Game a = {.p = {.area = TALLRAIN,
                            .tallrain = SAILED_EAST | FERRY_SHEET | TALL_CHART,
                            .weapon = weapons[n],
                            .passage = FIRST_VOYAGE},
                      .page = RAIN_PAGE};
            a.opt.mode = both % 2;
            if (both & 2)
                a.p.tallrain |= POD_FOUND | RESIN_SHOES | SHOES_ON;
            drumStart(&a);
            controllerAway(&a);
            assert(a.rain.mode == RAIN_STOP);
            Tambour paused = a.drum;
            for (int k = 0; k < 200; k++)
                rainInput(&a, (Cmd){.held = RIGHT});
            assert(paused.beat == a.drum.beat && paused.x == a.drum.x);
            rainInput(&a, (Cmd){.hit = START});
            for (int k = 0; k < 3200 && a.rain.mode == RAIN_MARCH; k++)
                rainInput(&a, keepTime(&a));
            assert(a.rain.mode == RAIN_REST && a.drum.caught == 3 && a.save);
            assert((a.p.tallrain & RINGER_STAR) && (a.p.tallrain & CAUGHT_ECHO) && validRain(&a.p));
            a.p.tallrain ^= CAUGHT_ECHO | THREE_MUFFLES;
            unsigned k = a.p.tallrain;
            a.save = 0;
            warned(&a, true);
            assert(a.p.tallrain == k && !a.save);
        }
    Game a = {.page = RAIN_PAGE};
    drumStart(&a);
    for (int i = 0; i < 5; i++) {
        a.drum.step = DRUM_ECHO;
        a.drum.beat = a.drum.length - 1;
        a.drum.safe = 0;
        rainInput(&a, (Cmd){0});
    }
    assert(a.rain.mode == RAIN_KNOCKED && !a.save);
    rainInput(&a, (Cmd){.hit = B});
    assert(a.rain.mode == RAIN_GATE);
    rainInput(&a, (Cmd){.hit = A});
    assert(a.rain.mode == RAIN_ROPES);
}
// The trip above tries both beginnings on the controller. Here isolate
// the qualifications, the combinations and a changed mind at the chart.
static void knotTrials(void) {
    Game t = {.p = {.passage = FIRST_VOYAGE, .tallrain = SAILED_EAST | FERRY_SHEET},
              .page = RAIN_PAGE};
    for (int i = 0; i < 4; i++) {
        t.p.passage = FIRST_VOYAGE | ((i & 1) ? WATCH_STAR : 0);
        t.p.school = i & 2 ? WATER_RIGHT : OPEN_RUN;
        t.p.xp = 4999;
        assert(!knotCredit(&t.p));
        t.p.xp = 5000;
        assert(knotCredit(&t.p) == !!i);
    }
    readRain(&t, true);
    rainInput(&t, (Cmd){.hit = R});
    assert(t.rain.mode == RAIN_KNOTS && !t.save);
    rainInput(&t, (Cmd){.hit = A});
    assert(t.save && (t.p.tallrain & TIDE_KNOT) == FAST_KNOT);
    t.save = 0;
    rainInput(&t, (Cmd){.hit = R});
    rainInput(&t, (Cmd){.hit = A});
    assert(!t.save && t.p.xp == 5000 && t.rain.book);
    rainInput(&t, (Cmd){.hit = B});
    assert(t.page == BOOK);
    t.page = RAIN_PAGE;
    t.rain = (Rainbook){.mode = RAIN_CHART, .place = 1};
    rainInput(&t, (Cmd){.hit = RIGHT});
    assert(t.rain.tile[0] == 1 && t.rain.tile[1] == 0);
    t.p.tallrain ^= FAST_KNOT | SLIP_KNOT;
    rainInput(&t, (Cmd){.hit = RIGHT});
    assert(t.rain.tile[0] == 2 && t.rain.tile[1] == 1);
    for (int leg = 0; leg < 2; leg++)
        for (int i = 0; i < RIVER_SPAN; i++) {
            t.save = 0;
            t.p.tallrain = SAILED_EAST | FERRY_SHEET;
            t.rain = (Rainbook){.mode = RAIN_TRY, .score = leg, .pick = i};
            rainInput(&t, (Cmd){.hit = A});
            bool landed = i == (leg ? 3 : 1);
            assert(!!t.rain.message == !landed);
            assert((t.rain.mode == RAIN_KNOTS) == (leg && landed));
            assert(!!(t.p.tallrain & TIDE_LESSON) == !!t.save);
            assert(!!t.save == (leg && landed));
        }
}

static void drumKit(Game *a, int weapon, unsigned magic) {
    *a = (Game){.p = {.area = TALLRAIN,
                      .passage = FIRST_VOYAGE,
                      .weapon = weapon,
                      .school = magic,
                      .tallrain = SAILED_EAST | FERRY_SHEET | TALL_CHART},
                .page = RAIN_PAGE};
    a->opt.mode = 1;
    drumStart(a);
}
// A hand used freely, that hand on a fitted cuff, and a traveler
// still looking for a teacher are three different ways to reach a bell.
static void handsAtTheGrove(void) {
    Game a;
    Tambour *d = &a.drum;
    static const unsigned cast[] = {A, Y, R};
    static const unsigned advanced[] = {LONG_FROST, BRIEF_GLOW, ROOT_REACH};
    for (int hand = 0; hand < HANDS; hand++) {
        Cmd tell = {.hit = cast[hand]};
        drumKit(&a, STAFF, 0);
        rainInput(&a, tell);
        assert(!d->cool && !d->cast && d->advice == LEARN_FIRST && !a.save);
        int base = 0;
        int *effect[] = {&d->frost, &d->glow, &d->roots};
        for (int far = 0; far < 2; far++) {
            drumKit(&a, far ? STAFF : SWORD, (TUB_LESSON << hand) | (far ? advanced[hand] : 0));
            rainInput(&a, tell);
            assert(*effect[hand] > base && !*effect[(hand + 1) % 3] && !*effect[(hand + 2) % 3]);
            base = *effect[hand];
            assert(d->cool == (far ? 150 : 225) && d->cast == 15 && !d->assist);
            rainInput(&a, (Cmd){.hit = START});
            // A confirms Continue. Holding the cast button, or
            // pressing either other spell, leaves time stopped.
            for (int i = 0; i < 180; i++)
                rainInput(&a, (Cmd){.held = cast[hand], .hit = cast[hand] & ~A});
            assert(a.rain.mode == RAIN_STOP && *effect[hand] == base && d->cast == 15);
            rainInput(&a, (Cmd){.hit = far ? START : A});
            assert(a.rain.mode == RAIN_MARCH && *effect[hand] == base && d->cast == 15);
            for (int i = 0; i < 15; i++)
                rainInput(&a, (Cmd){0});
            rainInput(&a, tell);
            assert(*effect[hand] == base - 16 && d->advice == TOO_SOON);
            // Meet the first swing at its low point.
            d->step = DRUM_SWEEP;
            d->beat = 46;
            d->length = 92;
            d->x = 0;
            d->z = -.4f;
            rainInput(&a, (Cmd){0});
            if (hand == GREEN_HAND)
                assert(!d->hits && !d->roots && d->advice == VINE_HELD);
            else
                assert(d->hits == 1 && d->stun && d->safe);
            rainInput(&a, (Cmd){.hit = SELECT});
            rainInput(&a, (Cmd){.hit = B});
            assert(a.rain.mode == RAIN_GATE && !a.save);
            drumStart(&a);
            assert(!d->frost && !d->roots && !d->glow && !d->cool);
        }
        drumKit(&a, SWORD, SCHOOL_LESSONS | HAS_CUFF | (hand + 1) * CUFF_RUNE);
        for (int call = 0; call < 2; call++) {
            d->step = DRUM_ECHO;
            d->length = 29;
            d->beat = 28;
            d->guard = 0;
            rainInput(&a, (Cmd){.held = L});
            assert(d->guarded && d->caught == call + 1 && !d->cast && !d->cool);
            if (!call) {
                base = *effect[hand];
                assert(base && d->assist == CUFF_DELAY && d->advice == CUFF_CAUGHT);
            } else
                assert(*effect[hand] == base - 1 && d->assist == CUFF_DELAY - 1);
        }
        assert(!a.save);
    }
}

static void ridingTheCurrent(void) {
    Game a;
    Tambour *d = &a.drum;
    for (int n = 0; n < 7; n++) {
        drumKit(&a, SWORD, 0);
        d->step = DRUM_REACH;
        d->round = 1;
        d->length = 150;
        d->z = -.36f;
        assert(drumFlow(d) < 0);
        if (n > 0)
            a.p.tallrain |= TIDE_LESSON | (n == 1 ? FAST_KNOT : SLIP_KNOT);
        if (n < 2) {
            rainInput(&a, (Cmd){.held = L | DOWN});
            assert((d->x == 0 && d->z == -.36f) == (n == 1));
            rainInput(&a, (Cmd){.held = DOWN});
            assert(d->x < 0 && d->z < -.36f);
        } else {
            d->x = 5.74f; // Catch the westward flow and land within striking distance.
            if (n == 3)
                a.p.tallrain |= POD_FOUND | RESIN_SHOES | SHOES_ON;
            if (n == 4)
                d->frost = 50;
            unsigned direction = n == 5 ? RIGHT : n == 6 ? 0 : LEFT;
            rainInput(&a, (Cmd){.hit = B, .held = direction});
            assert(d->dodge == 17 && d->delay == (n == 2 ? 17 : 38));
            for (int j = 0; j < 16; j++)
                rainInput(&a, (Cmd){0});
            rainInput(&a, (Cmd){.hit = X});
            assert(!!d->swung == (n == 2));
            assert((d->step == DRUM_LIFT) == (n == 2));
        }
        assert(!a.save && validRain(&a.p));
    }
    // Catch the same echo with the same input. The little clip buys
    // the last four ticks, at the cost of having to step in to strike.
    for (int fitted = 0; fitted <= 1; ++fitted) {
        drumKit(&a, SWORD, 0);
        d->step = DRUM_ECHO;
        d->length = 31;
        int window = echoWindow(&a);
        float reach = drumReach(&a.p, d);
        a.p.sundrift = LENS_FOUND | LENS_SET | (fitted ? LENS_FITTED : 0);
        assert(echoWindow(&a) == window + 4 * fitted);
        assert(fabsf(drumReach(&a.p, d) - (reach - .36f * fitted)) < .001f);
        d->beat = d->length - window - 4;
        for (int tick = 0; tick < window + 4; ++tick)
            rainInput(&a, (Cmd){.held = L});
        assert(d->caught == fitted && (d->step == DRUM_LAND) == !!fitted);
    }
    drumKit(&a, SWORD, 0);
    a.p.trials = YARD_ENTERED | FITTING_PAID | HEAVY_GRIP * FITTING;
    a.p.outfit = FEATHER_MAIL;
    d->frost = d->glow = 90;
    d->step = DRUM_ECHO;
    d->length = 25;
    assert(echoWindow(&a) == d->length);
    for (int i = 0; i < 25; i++)
        rainInput(&a, (Cmd){.held = L});
    assert(d->step == DRUM_LAND && d->caught == 1);
    for (int walk = 0; walk < 2; walk++)
        for (int n = 0; n < 2; n++) {
            drumKit(&a, MAUL, 0);
            if (walk)
                a.p.pets = WALKIES;
            d->cycle = n;
            d->beat = d->length / 2;
            rainInput(&a, (Cmd){0});
            assert((d->advice == PUP_WARN) == !!walk);
            if (walk)
                assert(a.sound == WOOF &&
                       strstr(drumMessage(d), drumSide(d) > 0 ? "right" : "left"));
        }
}

// Replay the same hands with and without their preparation. Each traveler
// earns the star. Removing just the preparation must change a real outcome.
static void expeditionKit(void) {
    enum { HOLD, THROW_LIGHT, CROSS, STILL_WATER, STRING, KITS };
    const int weapons[] = {SWORD, STAFF, MAUL, SWORD, BOW};
    const int spells[] = {0, BRIGHT_HAND + 1, GREEN_HAND + 1, ICE_HAND + 1, 0};
    for (int plan = 0; plan < KITS; ++plan) {
        Game a, plain;
        drumKit(&plain, weapons[plan], 0);
        a = plain;
        if (spells[plan])
            a.p.school = TUB_LESSON << (spells[plan] - 1);
        if (plan == HOLD)
            a.p.trials = YARD_ENTERED | FITTING_PAID | HEAVY_GRIP * FITTING;
        if (plan == STRING)
            a.p.hammer = WILLOW_BOW;
        const Tambour *d = &a.drum;
        bool different = false;
        for (int t = 0; t < 2600 && a.rain.mode == RAIN_MARCH; ++t) {
            Cmd c = keepTime(&a);
            if (plan == HOLD && d->step == DRUM_ECHO && d->length - d->beat <= 13)
                c.held = L; // The old guard would be three ticks early.
            if (plan == CROSS && !d->round) {
                if (d->step == DRUM_LOOK)
                    c = (Cmd){.z = clamp((bellLane(d, 0) - d->z) * 5, -1, 1)};
                if (d->step == DRUM_SWEEP)
                    c = (Cmd){.hit = d->beat ? 0 : R}; // Grow cover in the bell's path.
            }
            if (plan == THROW_LIGHT && d->step == DRUM_REACH) {
                float r = dist(3.18f * drumSide(d) - d->x, drumPlateZ(d) - d->z);
                if (!d->beat)
                    c.hit = Y;
                else if (!d->cast && r < 4.28f)
                    c.hit = c.held = X; // Strike across the gap.
            }
            if (plan == STILL_WATER && d->round && d->step == DRUM_REACH && !d->beat)
                c.hit = A;
            if (plan == STILL_WATER && d->round && d->step == DRUM_ECHO && d->length - d->beat <= 16)
                c.held = L;
            rainInput(&a, c);
            if (different)
                continue;
            rainInput(&plain, c);
            const Tambour *p = &plain.drum;
            if (plan == HOLD || plan == STILL_WATER)
                different = d->step == DRUM_LAND && p->step == DRUM_RESET && p->advice == TOO_EARLY;
            if (plan == THROW_LIGHT)
                different = d->step == DRUM_LIFT && p->advice == MISSED_BRASS;
            if (plan == CROSS)
                different = d->advice == VINE_HELD && p->hits == 1;
            if (plan == STRING)
                different = d->step == DRUM_LIFT && p->advice == HOLD_STRING;
        }
        if (!different || a.rain.mode != RAIN_REST || !(a.p.tallrain & RINGER_STAR))
            fprintf(stderr, "Kit %d, different %d, catches %d, hits %d, miss %d, step %d, other %d\n",
                    plan, different, d->caught, d->hits, d->miss, d->step, plain.drum.advice);
        assert(different && a.rain.mode == RAIN_REST && d->caught == 3);
        assert((a.p.tallrain & RINGER_STAR) && validRain(&a.p) && !plain.save);
    }
    puts("PASS five ways to earn the bell star, five distinct costs of changing gear or lessons");
}

void rainChecks(void) {
    expeditionKit();
    knotTrials();
    handsAtTheGrove();
    ridingTheCurrent();
    puts("PASS two knots, seven ways across a current, three hands, three cuffs and Sasha on "
         "either bank");
    proveStrips();
    everyClapper();
    catchTrials();
    puts("PASS three bends, 375 strip settings, 48 pairs, 20 bell bouts and an untimed return");
}
