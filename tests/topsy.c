#include "conversations.h"
#include "pilot.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// The Other Way Up, end to end. Nobody can fall up, fall down, or has to fight the lights.
enum { ISLES_DONE = LOOKED_UP * 2 - 1, POT_DONE = FIFTH_UP * 2 - 1, SEA_DONE = (SAW_HIGH_TIDE * 2 - 1) | FOUND_SIXTH | SIXTH_UP, PLAY_DONE = (IN_LINE * 2 - 1) | FOUND_SEVENTH | SEVENTH_UP, HAD_THE_LOT = SAW_TOPSIDE * 2 - 1 };
static Save rock(unsigned topsy, int area, float x, float z) { // Seven stars up, and one of them hanging by its knees
    Save p = {.hp = 100, .area = area, .x = x, .z = z, .xp = 900, .flags = ARMED | BOSS | HATCH | PAID | DEED, .puzzle = 3, .weapon = SWORD,
              .knock = ENTERED_BOUGH | MET_JOSS, .frost = FROST_KNOWN, .crypt = CRYPT_BITS, .briar = BRIAR_BITS, .wild = WILD_BITS, .court = COURT_BITS,
              .inn = INN_OPENED | (CELLAR_HOARD * 2 - READ_CELLAR) | (HIRED_FIG * 2 - 1), .hold = HOLD_BITS, .march = MARCH_BITS, .marchSites = MARCH_SIGHTS,
              .choir = (CHOIR_BITS & ~BELL_CHOSEN) | BELL_HOME, .ember = EMBER_BITS & ~SEAM_TODAY, .deep = DEEP_BITS, .coast = COAST_BITS, .city = CITY_BITS,
              .table = TABLE_BITS & ~RETURNED_HOURS, .sunrises = 1, .snow = MET_YARA | WOKE_RIME | RANG_GONG, .suns = SUNS_ALL, .isles = ISLES_DONE, .teapot = POT_DONE, .wave = SEA_DONE, .playtime = PLAY_DONE, .topsy = topsy};
    return p;
}
static void shut(void) {
    for (int i = 0; i < 12 && g.page == TALK; i++)
        press(B);
    assert(g.page == PLAY);
}
static void hear(int site, const char *words) {
    press(A);
    if (g.page != TALK || g.dialog != site || (words && !strstr(g.msg, words)))
        fprintf(stderr, "At %d wanted '%s'. Page %d, dialog %d, '%s', nearest %d, at %.1f %.1f\n", site, words ? words : "", g.page, g.dialog, g.msg, nearest(&g), g.p.x, g.p.z);
    assert(g.page == TALK && g.dialog == site && (!words || strstr(g.msg, words)) && strlen(g.msg) <= 157);
}
static void headFor(float x, float z, float stop, unsigned hit) {
    float dx = x - g.p.x, dz = z - g.p.z, d = fmaxf(.01f, dist(dx, dz)), c = cosf(g.p.yaw), q = sinf(g.p.yaw), k = d > stop ? 1 : 0;
    cmd((Cmd){.x = k * (dx * c - dz * q) / d, .z = k * (dx * q + dz * c) / d, .hit = hit});
}
static void flyTo(int area, const char *picture) { // Whichever line of the menu it's on
    if (g.page == POT_CHOICE) {
        int at[POT_PLACES], n = potPlaces(&g.p, at);
        for (int i = 0; i < n && at[g.row] != area; i++)
            press(DOWN);
        assert(at[g.row] == area);
        if (picture)
            mark(picture);
        press(A);
    }
    assert(potFlying(&g) && g.p.area == area && valid(&g.p));
    pauseSteps(200);
    press(B);
    assert(g.page == PLAY);
}
static void eatSupper(const char *picture) { // From the end to the start
    static const char *const said[SUPPERS] = {NULL, "Three of four", "Two of four", "One of four"};
    for (int k = WASHING_UP; k >= SAY_HELLO; k--) {
        strollTo(COURSE + k);
        if (k != SAY_HELLO) {
            press(A);
            assert(g.page == PLAY && g.topsy.supper == SUPPERS - k && strstr(g.msg, said[k]));
        } else {
            hear(COURSE + k, "What a good start");
            if (picture)
                mark(picture);
            shut();
        }
    }
    assert(g.p.topsy & SAID_HELLO && ownsFinery(&g.p, HEAD_BOOT));
}
// From Nought to the eighth star, by way of a waltz
void topsyWalk(void) {
    assert(completed(&g.p, Q_PLAY) && !g.p.topsy && g.p.area == STARLESS && valid(&g.p) && !completed(&g.p, Q_TOPSY));
    go(-.9f, 3.4f);
    look(sites[NOUGHT].x, sites[NOUGHT].z, .06f);
    hear(NOUGHT, "upside down");
    shut();
    assert(g.p.tracked == Q_TOPSY && g.p.topsy == ASKED_TOPSY && goal(&g)->site == POT_STEP);
    go(-3, .8f);
    go(-5, 2.8f);
    look(-4.4f, 5, .06f);
    use(POT_STEP);
    strollTo(POT_WHEEL);
    press(A);
    assert(g.page == POT_CHOICE);
    flyTo(TOPSY, "holdOnToYourHat");
    pauseSteps(170);
    go(.6f, -8.6f);
    look(0, 5, -.12f);
    pauseSteps(30);
    mark("topsy");
    strollTo(OVERHEAD);
    hear(OVERHEAD, "GOODBYE!");
    mark("goodbye");
    shut();
    strollTo(COURSE + PUDDING_TROLLEY); // Not yet
    hear(COURSE + PUDDING_TROLLEY, "claps");
    shut();
    strollTo(UPSY);
    hear(UPSY, NULL);
    mark("shoesForYourHead");
    shut();
    eatSupper("helloAtLast");
    assert(goal(&g)->site == TURN_OVER);
    strollTo(TURN_OVER);
    use(TURN_OVER);
    assert(g.p.area == TOPSIDE && g.p.topsy & SAW_TOPSIDE && valid(&g.p));
    pauseSteps(30);
    mark("theOtherWayUp");
    for (int i = 0; i <= NOT_A_LANTERN; i++) { // The needle goes round them one at a time
        assert(goal(&g)->site == TOP_LANTERN + i);
        strollTo(TOP_LANTERN + i);
        if (i == NOT_A_LANTERN)
            pauseSteps(20), mark("sevenLanterns");
        hear(TOP_LANTERN + i, i == NOT_A_LANTERN ? "NOT a lantern" : "It's a lantern");
        if (i == NOT_A_LANTERN) {
            pauseSteps(4);
            mark("numberEightLeans");
            pauseSteps(20);
            mark("numberEightWinks");
        }
        shut();
    }
    strollTo(DANCE_SIGN);
    hear(DANCE_SIGN, "DANGER");
    shut();
    go(.9f, 2.6f);
    look(0, 13, -.04f);
    pauseSteps(60);
    mark("grandBallroom");
    strollTo(UNCLE_LOFT);
    hear(UNCLE_LOFT, "music box");
    mark("uncleLoft");
    shut();
    strollTo(DANCE_SIGN);
    hear(DANCE_SIGN, "'Me?'");
    shut();
    assert(g.p.topsy & DANCED && !(g.p.topsy & HAS_WALTZ) && valid(&g.p));
    pauseSteps(STILL_TICKS + 60);
    strollTo(CHANDELIER_FRIEND);
    hear(CHANDELIER_FRIEND, NULL);
    mark("mayIHaveThisOne");
    shut();
    strollTo(CLOAK_BOX);
    hear(CLOAK_BOX, "nine hundred buttons");
    shut();
    strollTo(TURN_BACK);
    use(TURN_BACK);
    assert(g.p.area == TOPSY);
    strollTo(TOPSY_POT);
    press(A);
    flyTo(STARLESS, NULL);
    go(-3, .8f);
    go(-.9f, 3.4f);
    look(sites[NOUGHT].x, sites[NOUGHT].z, .06f);
    hear(NOUGHT, "DEDICATION");
    shut();
    assert(completed(&g.p, Q_TOPSY) && g.topsy.rising > 0);
    look(-1.2f, 6, -.2f);
    pauseSteps(44);
    mark("numberEight");
    pauseSteps(RISING_TICKS);
    Save kept = safeProfile(&g), back;
    assert(valid(&kept) && writeSave(g.slot, &kept) && load(g.slot, &back) == SLOT_READY && back.topsy == g.p.topsy);
    puts("PASS supper from the end to the start, a lantern that wasn't one, and the eighth star");
}
static void fightChandelier(int mode, int hp) {
    Save p = rock(HAD_THE_LOT, TOPSIDE, 0, 5.4f);
    p.hp = hp;
    p.tea = 3;
    resume(&g, p);
    g.opt.mode = mode;
    assert(!tuneHeard(&g.p, M_ONETWOTHREE));
    int darks = 0, wasDark = 0, paid = 0;
    for (int n = 0; n < 24000 && g.enemy[CHANDELIER_FOE].hp > 0; n++) {
        Enemy *e = g.enemy + CHANDELIER_FOE;
        int wick = -1;
        float near = 1e9f;
        for (int k = BALL_FOES; k < CHANDELIER_FOE; k++) {
            float d = dist(g.enemy[k].x - g.p.x, g.enemy[k].z - g.p.z);
            if (g.enemy[k].hp > 0 && d < near)
                near = d, wick = k;
        }
        darks += g.topsy.dark && !wasDark;
        wasDark = g.topsy.dark;
        paid |= g.topsy.paid;
        assert(!solid(TOPSIDE, g.p.x, g.p.z, .3f) && (!g.topsy.dark || !candlesLit(&g)));
        if (g.page != PLAY)
            press(B);
        else if (g.p.hp < 55 && g.p.tea)
            drinkTea();
        else if (e->wind && e->wind < 10 && g.energy > 20 && dist(e->x - g.p.x, e->z - g.p.z) < 5)
            headFor(g.p.x - (e->x - g.p.x), g.p.z - (e->z - g.p.z), .1f, B);
        else if (wick >= 0)
            headFor(g.enemy[wick].x, g.enemy[wick].z, 1.3f, n % 6 == 0 ? X : 0);
        else
            headFor(e->x, e->z, 1.9f, n % 6 == 0 ? X : 0);
        if (g.p.area != TOPSIDE)
            break;
    }
    fprintf(stderr, "     mode %d, entry %d, the Chandelier has %d left, traveler %d, %d cups, dark %d times\n", mode, hp, g.enemy[CHANDELIER_FOE].hp, g.p.hp, g.p.tea, darks);
    assert(g.p.topsy & BEAT_CHANDELIER && darks && paid == (1 << WICKS) - 1 && valid(&g.p) && research(&g.p, LEAF_CHANDELIER) == FIELD_NOTE);
    for (int n = BALL_FOES; n < BALL_END; n++)
        assert(g.enemy[n].hp <= 0);
    pauseSteps(GONE_DARK * 2); // And they stay out
    assert(!candlesLit(&g));
    assert(tuneHeard(&g.p, M_ONETWOTHREE));
    assert(hp == 100 || g.p.tea < 3);
}

void topsyChecks(void) {
    // The bits come in the right order, or not at all
    for (unsigned k = 0; k <= TOPSY_BITS; k++) {
        Save p = rock(k, FIELD, 0, -27);
        bool calm = k & (BEAT_CHANDELIER | DANCED);
        bool fine = !k || (k & ASKED_TOPSY && (k == ASKED_TOPSY || k & SAW_TOPSY) && (!(k & SAID_HELLO) || k & MET_OVERHEAD) && (!(k & SAW_TOPSIDE) || k & SAID_HELLO) &&
                           (!(k & (FOUND_EIGHTH | SAW_CHANDELIER)) || k & SAW_TOPSIDE) && (!(k & HAS_WALTZ) || (k & SAW_CHANDELIER && !calm)) && (!calm || k & SAW_CHANDELIER) &&
                           !(k & BEAT_CHANDELIER && k & DANCED) && (!(k & CLOAKROOM) || calm) && (!(k & EIGHTH_UP) || k & FOUND_EIGHTH));
        assert(validTopsy(&p) == fine);
    }
    Save p = rock(TOPSY_BITS + 1, FIELD, 0, -27);
    assert(!valid(&p));
    p = rock(ASKED_TOPSY, FIELD, 0, -27);
    p.playtime = PLAY_DONE & ~SEVENTH_UP;
    assert(!valid(&p)); // Number seven first
    p = rock(ASKED_TOPSY, TOPSY, 0, -11);
    assert(!valid(&p));
    p = rock(SAID_HELLO * 2 - 1, TOPSIDE, 0, -18);
    assert(!valid(&p)); // Not till you've turned over
    // Every order you could have supper in. Only one of them's supper, and nobody ever gets stuck
    int orders = 0;
    for (int code = 0; code < 24; code++, orders++) {
        int order[SUPPERS], left[SUPPERS] = {0, 1, 2, 3}, n = SUPPERS;
        for (int i = 0, k = code; i < SUPPERS; i++) {
            int at = k % n;
            k /= n;
            order[i] = left[at];
            for (int j = at; j < n - 1; j++)
                left[j] = left[j + 1];
            n--;
        }
        Game t = {.page = PLAY, .p = rock(MET_OVERHEAD * 2 - 1, TOPSY, 0, 0)};
        int rounds = 0;
        for (; !(t.p.topsy & SAID_HELLO); rounds++)
            for (int i = 0; i < SUPPERS && !(t.p.topsy & SAID_HELLO); i++) {
                int had = t.topsy.supper, want = WASHING_UP - had;
                static const char *const says[SUPPERS] = {"HELLO", "SOUP", "PUDDING", "washing"};
                const char *help = topsyVisit(&t, OVERHEAD), *said = topsyVisit(&t, COURSE + order[i]);
                assert(strlen(help) <= 157 && strstr(help, want == WASHING_UP ? "LAST thing comes FIRST" : says[want]));
                assert(t.topsy.supper == had + (order[i] == want) && (!said || strlen(said) <= 157));
                assert(order[i] == want || !said || order[i] > want || strstr(said, "claps"));
                t.p.tracked = Q_TOPSY;
                const Task *now = topsyNow(&t);
                assert(t.p.topsy & SAID_HELLO || !t.topsy.supper || (now && (t.topsy.tries > 1 ? now->site == COURSE + WASHING_UP - t.topsy.supper : now->site == OVERHEAD)));
            }
        assert(rounds <= SUPPERS && valid(&t.p));
    }
    assert(orders == 24);
    // The needle takes you round all seven lanterns, wherever you've been already
    for (unsigned lit = 0; lit < 1u << TOP_LANTERNS; lit++) {
        Game t = {.page = PLAY, .p = rock(HAD_THE_LOT, TOPSIDE, 0, -10)};
        t.p.tracked = Q_TOPSY;
        t.topsy.lit = lit;
        const Task *now = topsyNow(&t) ? topsyNow(&t) : &topsyChapter(&t.p)->task;
        assert(lit == (1u << TOP_LANTERNS) - 1 || !(lit >> (now->site - TOP_LANTERN) & 1));
    }
    // Anybody can walk, run or jump all day and stay on, whichever way up it is
    for (int area = TOPSY; area <= TOPSIDE; area++)
        for (int k = 0; k < 24; k++) {
            p = rock(HAD_THE_LOT, area, 0, area == TOPSY ? -9 : -15);
            p.yaw = k * PI / 12;
            resume(&g, p);
            for (int n = 0; n < 600; n++) {
                step(&g, (Cmd){.z = n < 420, .held = SPRINT, .hit = n % 60 == 30 ? Y : 0});
                assert(area == TOPSY ? dist(g.p.x, g.p.z) < TOPSY_ROUND : fabsf(g.p.x) < TOPSIDE_WIDE && fabsf(g.p.z) < TOPSIDE_DEEP);
                if (g.page != PLAY)
                    break;
            }
            Save kept = safeProfile(&g);
            assert(valid(&kept) && !solid(area, kept.x, kept.z, .3f));
        }
    // The rope waits for you to finish
    resume(&g, rock(MET_OVERHEAD * 2 - 1, TOPSY, 0, 10.4f));
    look(0, 12.8f, 0);
    assert(nearest(&g) != TURN_OVER);
    // The gold line, in all three modes. Nothing goes over it, either way
    for (int mode = 0; mode < 3; mode++)
        for (int at = -1; at <= 1; at++) {
            resume(&g, rock(HAD_THE_LOT, TOPSIDE, 2.4f * at, DANCE_LINE - 1.6f));
            g.opt.mode = mode;
            int hp = g.enemy[CHANDELIER_FOE].hp;
            assert(hostile(&g, CHANDELIER_FOE));
            for (int i = 0; i < 1500; i++) {
                step(&g, (Cmd){0});
                for (int n = BALL_FOES; n < BALL_END; n++)
                    assert(g.enemy[n].hp <= 0 || g.enemy[n].z > DANCE_LINE);
                assert(g.p.hp == 100);
            }
            strike(&g, CHANDELIER_FOE, BOW, 60);
            assert(g.enemy[CHANDELIER_FOE].hp == hp);
        }
    // Keep the original Adventure fight. Repeat the whole room from
    // below the quick-use threshold on each difficulty.
    fightChandelier(1, 100);
    for (int mode = 0; mode < 3; ++mode)
        fightChandelier(mode, 54);
    // Either way it's the same Chandelier, and the same box, once
    for (int way = 0; way < 2; way++) {
        resume(&g, rock(HAD_THE_LOT | SAW_CHANDELIER | (way ? BEAT_CHANDELIER : DANCED), TOPSIDE, 0, 5.4f));
        assert(!hostile(&g, CHANDELIER_FOE));
        strollTo(CHANDELIER_FRIEND);
        hear(CHANDELIER_FRIEND, NULL);
        shut();
        strollTo(CLOAK_BOX);
        int gold = g.p.gold;
        hear(CLOAK_BOX, "buttons");
        shut();
        assert(g.p.gold == gold + 50 && stock(&g.p, SKY_GLASS) == 2);
        hear(CLOAK_BOX, "ticket");
        shut();
        assert(g.p.gold == gold + 50);
    }
    // You can finish the story and never go near the ballroom
    resume(&g, rock(MET_OVERHEAD * 2 - 1, TOPSY, 0, -9));
    eatSupper(NULL);
    strollTo(TURN_OVER);
    use(TURN_OVER);
    strollTo(TOP_LANTERN + NOT_A_LANTERN); // Straight to it, if you like
    hear(TOP_LANTERN + NOT_A_LANTERN, "NOT a lantern");
    shut();
    assert(!(g.p.topsy & SAW_CHANDELIER) && g.p.hp == 100 && goal(&g)->site == TURN_BACK);
    // Leave halfway through supper, and it starts again from the end
    resume(&g, rock(MET_OVERHEAD * 2 - 1, TOPSY, 0, -9));
    strollTo(COURSE + WASHING_UP);
    press(A);
    assert(g.topsy.supper == 1);
    Save kept = safeProfile(&g);
    resume(&g, kept);
    assert(!g.topsy.supper && valid(&g.p) && topsyTask(&g.p, Q_TOPSY)->site == COURSE + WASHING_UP);
    // Everywhere that the teapot goes, from everywhere it stops
    static const int from[] = {SEA_POT, HALF_POT, POT_WHEEL, PLAY_POT, TOPSY_POT};
    for (int i = 0; i < COUNT(from); i++) {
        p = rock(HAD_THE_LOT | FOUND_EIGHTH | EIGHTH_UP, sites[from[i]].area, 0, from[i] == POT_WHEEL ? -3 : from[i] == HALF_POT ? -9 : -11.2f);
        assert(valid(&p));
        int at[POT_PLACES], n = potPlaces(&p, at);
        assert(n == 4);
        for (int k = 0; k < n; k++) {
            resume(&g, p);
            strollTo(from[i]);
            press(A);
            assert(g.page == POT_CHOICE);
            flyTo(at[k], NULL);
            assert(!solid(at[k], g.p.x, g.p.z, .32f));
        }
    }
    // Topsy has one map entry and two floors. Uncle Loft's page is
    // visible before his rope is usable, including after a reload.
    int loft = 0;
    while (loft < FOLK_PAGES && everybody[loft].site != UNCLE_LOFT)
        ++loft;
    assert(loft < FOLK_PAGES);
    for (unsigned meal = SAW_TOPSY; meal <= SAID_HELLO; meal <<= 1) {
        resume(&g, rock(2 * meal - 1, TOPSY, 0, -9));
        sayHello(&g, OVERHEAD);
        sayHello(&g, UPSY);
        assert(folkNear(&g.p, loft) && !folkMet(&g.p, loft));
        assert(folkAbout(&g.p, loft) == siteStands(&g, TURN_OVER));
        followSide(&g, SIDE_BOOK, false);
        if (meal < SAID_HELLO) {
            assert(strstr(folkAway(&g.p, loft), meal == SAW_TOPSY ? "Overhead" : "supper"));
            assert(nextFolk(&g.p) != loft && goal(&g)->site != TURN_OVER);
        } else {
            assert(nextFolk(&g.p) == loft && goal(&g)->site == TURN_OVER);
            strollTo(TURN_OVER);
            use(TURN_OVER);
            assert(g.p.area == TOPSIDE && goal(&g)->site == UNCLE_LOFT && siteStands(&g, UNCLE_LOFT));
        }
    }
    // Everybody, three times round, says something that fits. Before, during and after
    static const int town[] = {OVERHEAD, UPSY, COURSE + SAY_HELLO, COURSE + SOUP_POT, COURSE + PUDDING_TROLLEY};
    static const int over[] = {UNCLE_LOFT, TOP_LANTERN, TOP_LANTERN + 1, TOP_LANTERN + 2, TOP_LANTERN + 3, TOP_LANTERN + 4, TOP_LANTERN + 5, TOP_LANTERN + 6, DANCE_SIGN};
    static const unsigned when[] = {SAW_TOPSY * 2 - 1, MET_OVERHEAD * 2 - 1, SAID_HELLO * 2 - 1, HAD_THE_LOT | FOUND_EIGHTH | SAW_CHANDELIER | DANCED};
    for (int w = 0; w < COUNT(when); w++) {
        resume(&g, rock(when[w], TOPSY, 0, -9));
        for (int i = 0; i < COUNT(town) * 3; i++) {
            strollTo(town[i % COUNT(town)]);
            hear(town[i % COUNT(town)], NULL);
            shut();
        }
    }
    for (int w = 0; w < 2; w++) {
        resume(&g, rock(w ? when[3] : (unsigned)HAD_THE_LOT, TOPSIDE, 0, -17));
        for (int i = 0; i < COUNT(over) * 3; i++) {
            strollTo(over[i % COUNT(over)]);
            hear(over[i % COUNT(over)], NULL);
            shut();
        }
    }
    puts("PASS 24 ways to have supper, seven lanterns, and a Chandelier that only wanted asking");
}
