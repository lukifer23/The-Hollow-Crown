#include "pilot.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

static Game t;
static void tap(unsigned b) {
    step(&t, (Cmd){.hit = b, .held = b});
    step(&t, (Cmd){0});
}
static Save grower(void) {
    Save p = {.hp = 100, .x = sites[SHOW_BENCH].x, .z = sites[SHOW_BENCH].z - .4f, .gold = 10, .show = BEEN_TO_SHOW, .tackle = MET_FATHOM, .club = IN_CLUB};
    p.flags = ARMED | BOSS | HATCH | PAID | DEED;
    p.puzzle = 3;
    p.weapon = SWORD;
    p.xp = 900;
    assert(valid(&p));
    return p;
}
static void enterThing(int table, int k) {
    assert(!showVisit(&t, SHOW_BENCH + table) && t.page == SHOW_TABLE && t.show.table == table);
    int list[SHOW_ROWS], n = showEntries(&t.p, table, list);
    for (int i = 0; i < n && list[t.show.row] != k; i++)
        tap(DOWN);
    assert(n && list[t.show.row] == k);
    tap(A);
}
static void meet(Save *p, int kind) {
    if (kind >= OLD_FISH)
        p->shoal[(kind - OLD_FISH) / 4] |= (unsigned)fishes[kind].low << (kind - OLD_FISH) % 4 * 7;
}
static void judgesAreFair(void) {
    int met = 0;
    Save p = grower();
    for (int day = 0; day < SHOW_JUDGES; day++) {
        p.sunrises = day;
        int who = judgeToday(&p);
        const Judge *j = judges + who;
        met |= 1 << who;
        t = (Game){.p = p};
        assert(!strcmp(liveSite(&t, SHOW_JUDGE).name, j->name)); // On the box, and on the page
        assert(strlen(j->hint) <= 157 && strlen(j->yes) <= 157 && strlen(j->no) <= 157);
        for (int table = 0; table < SHOW_TABLES; table++) { // On any day, on any table, there's a red ribbon to be had
            int loves = 0, last = table == GREW_IT ? BARROW_CROPS : table == CAUGHT_IT ? FISH_KINDS : DISHES;
            for (int k = 1; k <= last; k++)
                loves += !!(entryLikes(table, k) & j->likes);
            assert(loves >= 1);
        }
    }
    assert(met == (1 << SHOW_JUDGES) - 1);
    // Every fish and dish is somebody's favorite. Except the trout, and it knows
    for (int table = 0; table < SHOW_TABLES; table++)
        for (int k = 1; k <= (table == GREW_IT ? CROPS : table == CAUGHT_IT ? FISH_KINDS : DISHES); k++)
            assert(entryLikes(table, k) || (table == CAUGHT_IT && k - 1 == A_TROUT));
}
static void sixMornings(void) {
    t = (Game){.p = grower(), .opt = {.mode = 1}};
    t.p.show = 0;
    assert(sideOpen(&t.p, SIDE_SHOW) && sideSite(&t.p, SIDE_SHOW) == SHOW_JUDGE && !sideDone(&t.p, SIDE_SHOW));
    assert(strstr(showVisit(&t, SHOW_JUDGE), "Muddy Show") && t.p.show == BEEN_TO_SHOW && valid(&t.p));
    for (int k = OLD_FISH; k < FISH_KINDS - 1; k++)
        meet(&t.p, k);
    t.p.barrow = 3 | 3 << 5 | 3 << 10 | 3 << 15 | 3 << 20; // Three of everything that grows in Burdock's beds
    assert(valid(&t.p));
    assert(!cropOpen(&t.p, CLOUD_MELON) && !seedsWon(&t.p, GRUMPY_SPROUT));
    for (int day = 0; day < SHOW_JUDGES; day++) {
        assert(t.p.sunrises == day && (!day || t.page == PLAY));
        int likes = judges[judgeToday(&t.p)].likes, crop = 1, fish = OLD_FISH + 1;
        while (!(entryLikes(GREW_IT, crop) & likes))
            crop++;
        while (!(entryLikes(CAUGHT_IT, fish) & likes))
            fish++;
        int gold = t.p.gold, had = cropsHeld(&t.p, crop), reds = redRibbons(&t.p);
        enterThing(GREW_IT, crop);
        assert(ribbonToday(&t.p, GREW_IT) == RED_RIBBON && onTable(&t.p, GREW_IT) == crop && cropsHeld(&t.p, crop) == had - 1 && t.p.gold == gold + 10 && t.save);
        if (!day)
            assert(strstr(t.msg, "melon") && seedsWon(&t.p, CLOUD_MELON));
        tap(A); // Once a day is plenty
        assert(t.p.gold == gold + 10 && redRibbons(&t.p) == reds + 1);
        tap(B);
        enterThing(CAUGHT_IT, fish);
        assert(ribbonToday(&t.p, CAUGHT_IT) == RED_RIBBON && fishBest(&t.p, fish - 1) == fishes[fish - 1].low); // It went home after
        tap(B);
        assert(valid(&t.p) && judgesPleased(&t.p) == day + 1 && sideDone(&t.p, SIDE_SHOW) == (redRibbons(&t.p) >= ENOUGH_RIBBONS));
        Save back;
        assert(writeSave(1, &t.p) && load(1, &back) > 0 && back.show == t.p.show && back.showbook == t.p.showbook);
        passTime(&t.p, DAY_TICKS);
        assert(!onTable(&t.p, GREW_IT) && !ribbonToday(&t.p, CAUGHT_IT) && bestRibbon(&t.p, GREW_IT) == RED_RIBBON && valid(&t.p));
    }
    assert(judgesPleased(&t.p) == SHOW_JUDGES && seedsWon(&t.p, GRUMPY_SPROUT) && !showCups(&t.p));
}
static void bestInShow(void) {
    t = (Game){.p = grower(), .opt = {.mode = 1}};
    t.p.sunrises = 0; // The goose. She likes things to be shiny
    assert(judges[judgeToday(&t.p)].likes == IS_SHINY);
    t.p.barrow = 1 << 5 * (MOON_CABBAGE - 1) | 1 << 5 * (GOURD - 1);
    meet(&t.p, RAINDROP);
    t.p.pot = 1u << STAR_JAM;
    assert(valid(&t.p));
    enterThing(GREW_IT, MOON_CABBAGE), tap(B);
    enterThing(CAUGHT_IT, RAINDROP + 1), tap(B);
    enterThing(COOKED_IT, STAR_JAM);
    assert(!ribbonToday(&t.p, COOKED_IT) && t.notice); // Nothing to make it from
    tap(B);
    t.p.herbs = 2, t.p.honey = 1;
    int gold = t.p.gold;
    // The third red earns a whole cup on top of its ribbon. Keep the
    // jam and both earlier ribbons if the full prize would not fit.
    Game two = t;
    for (int room = 0; room <= 30; ++room) {
        t = two;
        t.save = 0;
        t.p.gold = 9999 - room;
        enterThing(COOKED_IT, STAR_JAM);
        if (room < 30) {
            assert(!t.save && t.notice && strstr(t.msg, "purse") && !showCups(&t.p) &&
                   t.p.gold == 9999 - room && t.p.herbs == 2 && t.p.honey == 1 &&
                   t.p.xp == two.p.xp && t.p.showbook == two.p.showbook && t.p.show == two.p.show);
            t.p.gold = 9969;
            tap(A);
        }
        assert(t.save && t.p.gold == 9999 && showCups(&t.p) == 1 &&
               !t.p.herbs && !t.p.honey && valid(&t.p));
        tap(A);
        assert(showCups(&t.p) == 1 && t.p.gold == 9999);
    }
    t = two;
    enterThing(COOKED_IT, STAR_JAM);
    assert(showCups(&t.p) == 1 && t.p.gold == gold + 30 && !t.p.herbs && !t.p.honey && strstr(t.msg, "BEST IN SHOW") && valid(&t.p));
    // Nobody goes home without a ribbon
    t = (Game){.p = grower(), .opt = {.mode = 1}};
    t.p.barrow = 1 << 5 * (GOURD - 1);
    t.p.catches = 1, t.p.longest = fishes[A_TROUT].low;
    enterThing(GREW_IT, GOURD);
    assert(ribbonToday(&t.p, GREW_IT) > RED_RIBBON && !redRibbons(&t.p) && t.p.gold > 10);
    tap(R);
    assert(t.show.table == CAUGHT_IT);
    tap(A);
    assert(ribbonToday(&t.p, CAUGHT_IT) == YELLOW_RIBBON && valid(&t.p));
    tap(R), tap(R), tap(L);
    assert(t.show.table == COOKED_IT);
    // Ribbons nobody could have won
    const Save fair = t.p;
    t.p.show |= 1u << JUDGES_PLEASED;
    assert(!validShow(&t.p));
    t.p = fair, t.p.show |= 1u << SHOW_CUPS;
    assert(!validShow(&t.p));
    t.p = fair, t.p.show |= 1u << MELONS;
    assert(!validShow(&t.p));
    t.p = fair, t.p.showbook &= ~31u;
    assert(!validShow(&t.p));
    t.p = fair, t.p.show &= ~1u;
    assert(!validShow(&t.p));
}
static void twoOddPlants(void) {
    for (int crop = CLOUD_MELON; crop <= GRUMPY_SPROUT; crop++) {
        t = (Game){.p = grower(), .opt = {.mode = 1}};
        t.p.show |= 63u << JUDGES_PLEASED | 6u << RED_RIBBONS;
        t.p.showbook = RED_RIBBON << BEST_RIBBON;
        t.p.club |= 100u << CLUB_MARKS;
        t.p.x = sites[PLOT].x, t.p.z = sites[PLOT].z + 1.35f;
        assert(valid(&t.p) && cropOpen(&t.p, crop));
        clubVisit(&t, PLOT);
        assert(t.page == MUDDY_KNEES && t.club.mode == CLUB_SEEDS);
        for (int i = 1; i < crop; i++)
            tap(DOWN);
        tap(A);
        assert(bedCrop(bedAt(t.p.patch, 0)) == crop && t.page == PLAY);
        for (int night = 0; night < crops[crop].nights; night++) {
            for (int i = 0; i < 96; i++) { // Wait for what it likes
                float hour = 6 + t.p.clock * 24.f / DAY_TICKS;
                hour = hour >= 24 ? hour - 24 : hour;
                if (crop == CLOUD_MELON ? weatherAt(&t.p).rain > .1f : hour >= 5 && hour < 9)
                    break;
                assert(i < 95);
                passTime(&t.p, DAY_TICKS / 48);
            }
            clubVisit(&t, PLOT);
            assert(bedAt(t.p.patch, 0) & HAPPY);
            passTime(&t.p, DAY_TICKS);
            assert(valid(&t.p));
        }
        assert(bedReady(&t.p, 0));
        t.dialog = PLOT;
        const char *line = clubVisit(&t, PLOT);
        assert(cropsHeld(&t.p, crop) == 4 && knowsLike(&t.p, crop) && strstr(line, "HAPPY") && strlen(line) <= 157 && valid(&t.p));
        Save back;
        assert(writeSave(1, &t.p) && load(1, &back) > 0 && cropsHeld(&back, crop) == 4);
    }
    // They sell with everything else on Burdock's cart
    assert(barrowWorth(&t.p) >= 4 * crops[GRUMPY_SPROUT].price);
}
void showChecks(void) {
    judgesAreFair();
    sixMornings();
    bestInShow();
    twoOddPlants();
    puts("PASS six judges, three tables, two odd plants and a ribbon for everybody");
}
static void northward(void) {
    for (int i = 0; i < 300 && fabsf(remainderf(g.p.yaw, 2 * PI)) > .06f; i++)
        cmd((Cmd){.turn = remainderf(g.p.yaw, 2 * PI) > 0 ? -1 : 1});
}
// The same box on six different mornings. Come back on the seventh
// to find the original judge again with the ingredients still in the bag.
static void judgeWeek(void) {
    const int start = judgeToday(&g.p), coins = g.p.gold;
    int met = 1 << start;
    for (int day = 1; day <= SHOW_JUDGES; day++) {
        waitForMorning();
        strollTo(SHOW_JUDGE);
        int who = judgeToday(&g.p);
        assert((met >> who & 1) == (day == SHOW_JUDGES));
        assert(!strcmp(liveSite(&g, SHOW_JUDGE).name, judges[who].name));
        press(A);
        assert(g.page == TALK && g.dialog == SHOW_JUDGE && !strcmp(g.msg, judges[who].hint));
        assert(g.lastHello && everybody[g.lastHello - 1].judge == who);
        assert(folkMet(&g.p, g.lastHello - 1));
        met |= 1 << who;
        pauseSteps(20);
        if (day == 1)
            mark("aNewJudge");
        if (day == SHOW_JUDGES - 1)
            mark("lastOfSix");
        press(A);
        assert(g.page == PLAY && dishReady(&g.p, STAR_JAM) && g.p.gold == coins && !redRibbons(&g.p));
    }
    assert(met == (1 << SHOW_JUDGES) - 1 && judgeToday(&g.p) == start);
    resumeTrip();
    for (int i = 0; i < FOLK_PAGES; i++)
        if (everybody[i].site == SHOW_JUDGE)
            assert(folkMet(&g.p, i));
}
// From the cottage: buy what jam needs, take it to the goose, and win.
void muddyShowWalk(void) {
    assert(g.p.area == FIELD && knowsDish(&g.p, STAR_JAM));
    strollTo(TRADER);
    press(A);
    for (int i = 0; i < 4 && g.page != SHOP; i++)
        press(A);
    assert(g.page == SHOP);
    assert(g.shop == BUY);
    press(RIGHT);
    press(DOWN);
    assert(g.shop == SELL && g.row == 1);
    int purse = g.p.gold;
    press(Y);
    assert(g.page == FINERY_BOX && g.row == RED_BOW);
    press(X);
    press(A);
    assert(g.box.sure);
    mark("thinkingItOver");
    press(B);
    assert(!g.box.sure && g.page == FINERY_BOX);
    press(B);
    assert(g.page == SHOP && g.shop == SELL && g.row == 1 && g.p.gold == purse && !ownsFinery(&g.p, RED_BOW));
    mark("backToSell");
    press(LEFT);
    assert(g.shop == BUY && !g.row);
    press(DOWN);
    press(Y);
    press(A);
    press(A);
    press(B);
    assert(g.page == SHOP && g.shop == BUY && g.row == 1 && g.p.gold == purse - 20 && finerOn(&g.p, HAT_PLACE) == RED_BOW);
    press(UP);
    press(DOWN), press(A), press(A);
    press(DOWN), press(A);
    press(B);
    assert(dishReady(&g.p, STAR_JAM));
    go(0, -20);
    go(.4f, -27);
    go(0, -32.4f);
    go(showPlan.x + 1.2f, showPlan.z - 4.6f);
    northward();
    pauseSteps(20);
    mark("muddyShow");
    strollTo(SHOW_JUDGE);
    press(A);
    assert(g.page == TALK && g.p.show == BEEN_TO_SHOW);
    press(A);
    press(A);
    assert(g.page == TALK && judges[judgeToday(&g.p)].likes == IS_SHINY);
    pauseSteps(40);
    mark("theFlap");
    pauseSteps(32);
    mark("theJudge");
    press(A);
    judgeWeek();
    press(START);
    press(UP);
    press(UP);
    assert(g.page == PAUSE && g.row == 5);
    press(A);
    assert(g.page == PAD_CHECK);
    mark("whichButton");
    press(B);
    assert(g.page == PAUSE && g.row == 5);
    press(B);
    assert(g.page == PLAY);
    strollTo(SHOW_BENCH + COOKED_IT);
    look(sites[SHOW_BENCH + COOKED_IT].x, sites[SHOW_BENCH + COOKED_IT].z + 1, .1f);
    press(A);
    assert(g.page == SHOW_TABLE);
    pauseSteps(10);
    mark("showTable");
    int gold = g.p.gold;
    while (g.p.pot && onTable(&g.p, COOKED_IT) == 0 && g.show.row)
        press(UP);
    press(A);
    pauseSteps(40);
    mark("redRibbon");
    assert(ribbonToday(&g.p, COOKED_IT) == RED_RIBBON && g.p.gold == gold + 10 && seedsWon(&g.p, CLOUD_MELON));
    press(B);
    assert(g.page == PLAY && valid(&g.p));
    go(sites[SHOW_BENCH + COOKED_IT].x - .3f, sites[SHOW_BENCH + COOKED_IT].z - 1.1f);
    northward();
    pauseSteps(400); // Until any news has had its turn
    mark("onTheTable");
    puts("PASS a jar of star jam, one goose and a red ribbon");
}
