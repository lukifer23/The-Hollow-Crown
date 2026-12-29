#include "conversations.h"
#include "pilot.h"
#include "room.h"
#include <stdlib.h>
#include <string.h>

// The Midwinter Fair. Three games that anybody can win, fifteen things to make,
// one tree and one very long table. Nothing gets lost and nothing gets spoiled.
Save beenEverywhere(void);
#define ALL_MADE ((1u << HAND_MADE) - 1)
#define ALL_LIT (((1u << TREE_LANTERNS) - 1) * HAS_LANTERN)
#define ALL_HUNG (((1u << TREE_LANTERNS) - 1) * LANTERN_UP)
static const unsigned won = HOOPS_TO_WIN | TIN_TO_WIN << 4 | 95 << 8;
static Save upTheLane(unsigned bits) {
    Save p = beenEverywhere();
    p.made = bits, p.fairBest = bits & 7u * HAS_LANTERN ? won : 0;
    p.gold = 900;
    p.riding = 0, p.outfit = WAYFARER, p.finery = p.dressed = 0;
    p.pets &= ~(WALKIES | ON_SHOULDER);
    p.together = 0;
    p.followArea = p.followFlag = p.followPlace = p.followWork = 0;
    p.area = SNOW_FAIR, p.x = 0, p.z = -18.6f, p.yaw = 0;
    assert(valid(&p));
    return p;
}
static void readable(const char *line) {
    if (strlen(line) > 157)
        fprintf(stderr, "%d letters is too long: %s\n", (int)strlen(line), line);
    assert(line[0] && strlen(line) <= 157);
    for (const char *c = line; *c; c++)
        assert(*c >= ' ' && *c <= '~');
}
static void says(int site, const char *word) {
    if (nearest(&g) != site)
        fprintf(stderr, "Wanted %s, nearest is %d at %.1f %.1f in %s\n", sites[site].name, nearest(&g), g.p.x, g.p.z, places[g.p.area].name);
    assert(nearest(&g) == site);
    press(A);
    if (g.page != TALK || (word && !strstr(g.msg, word)))
        fprintf(stderr, "%s, page %d: %s\n", sites[site].name, g.page, g.msg);
    assert(g.page == TALK && g.dialog == site && (!word || strstr(g.msg, word)));
    readable(g.msg);
}
static void shut(void) {
    for (int i = 0; i < 3 && g.page == TALK; i++)
        press(A);
    assert(g.page == PLAY);
}
// Played by looking at the screen: slide till it's lined up, and let go when the marker's there.
static void aimAt(float to) {
    for (int i = 0; i < 400 && fabsf(g.fair.aim - to) > .03f; i++)
        cmd((Cmd){.x = clamp((to - g.fair.aim) * 6, -1, 1)});
}
static void settle(void) {
    for (int i = 0; i < 200 && g.page == FAIR_GAME && (g.fair.flying || g.fair.over); i++)
        pauseSteps(1);
}
static void playHoops(int good) {
    for (int k = 0; k < HOOPS; k++) {
        assert(g.page == FAIR_GAME && g.fair.game == HOOP_GAME + 1 && g.fair.shots == k);
        bool on = k < good;
        aimAt(on ? hoopPegs[k].x : -.98f);
        for (int i = 0; i < 400 && fabsf(g.fair.power - (on ? hoopPegs[k].z : .05f)) > .03f; i++)
            pauseSteps(1);
        press(A);
        assert(g.fair.shots == k + 1 && g.fair.flying);
        settle();
        if (g.page == FAIR_GAME)
            assert(g.fair.score == (k < good ? k + 1 : good));
    }
    assert(g.page == TALK && g.dialog == HOOP_STALL);
    readable(g.msg);
}
static void playBell(bool good) {
    for (int k = 0; k < SWINGS && g.page == FAIR_GAME; k++) {
        for (int i = 0; i < 400 && (good ? g.fair.power < .96f : fabsf(g.fair.power - .3f) > .04f); i++)
            pauseSteps(1);
        press(A);
        settle();
    }
    assert(g.page == TALK && g.dialog == BELL_POLE);
    readable(g.msg);
}
static void playSnow(int good) {
    int hit = 0;
    for (int k = 0; k < SNOWBALLS && g.page == FAIR_GAME; k++) {
        if (hit < good) { // One of the ones that's still up, a little way ahead of it
            int who = 0;
            while (g.fair.hit >> who & 1)
                who++;
            for (int i = 0; i < 600; i++) {
                Game soon = g;
                soon.poseTime += BALL_FLIES + 1;
                float to = tinMan(&soon, who).x / 2.4f;
                if (fabsf(g.fair.aim - to) < .04f)
                    break;
                cmd((Cmd){.x = clamp((to - g.fair.aim) * 8, -1, 1)});
            }
        } else
            aimAt(-1);
        press(A);
        int before = g.fair.score;
        settle();
        hit += hit < good && (g.page != FAIR_GAME || g.fair.score > before);
    }
    assert(g.page == TALK && g.dialog == SNOW_ALLEY);
    readable(g.msg);
}
static void pick(int job) {
    assert(g.page == MAKING_PAGE);
    while (g.fair.col != job / BENCH_ROWS)
        press(RIGHT);
    while (g.fair.row != job % BENCH_ROWS)
        press(DOWN);
    assert(benchJob(&g) == job);
}
static void makeOne(int job) {
    pick(job);
    int gold = g.p.gold, item = benchJobs[job].needs.item, had = item ? stock(&g.p, item) : 0;
    press(A);
    if (!g.fair.stroke)
        fprintf(stderr, "%s, with %d coins\n", g.msg, gold);
    assert(g.fair.stroke == 1 && g.p.gold == gold);
    for (int k = 0; k < STROKES; k++) {
        for (int i = 0; i < 400 && (g.fair.rest || fabsf(g.fair.needle) > .2f); i++)
            pauseSteps(1);
        press(A);
        assert(g.fair.last);
    }
    assert(!g.fair.stroke && handMade(&g.p, job) && g.p.gold == gold - benchJobs[job].coins && valid(&g.p));
    if (item)
        assert(stock(&g.p, item) == had - benchJobs[job].needs.count);
    pauseSteps(20);
}
static void hang(int k) {
    strollTo(GREAT_TREE);
    assert(!strcmp(liveSite(&g, GREAT_TREE).name, "Hang a lantern up"));
    says(GREAT_TREE, lanternNames[k]);
    assert(lanternUp(&g.p, k));
    shut();
}
static void supper(bool marks) {
    press(A);
    assert(feastOn(&g) && g.fair.page == 1);
    for (int k = 1; k <= FEAST_PAGES; k++) {
        assert(feastOn(&g) && g.fair.page == k && !strcmp(g.msg, feastLine(k)));
        readable(g.msg);
        pauseSteps(k == 1 ? 260 : 60);
        if (marks && k == 1)
            mark("lampsUpTheLane");
        if (marks && k == 3)
            mark("parsnipEatsTheTablecloth");
        if (marks && k == 5)
            mark("theGreatTree");
        press(A);
    }
    assert(g.page == PLAY && !g.fair.page && valid(&g.p));
}
void midwinterWalk(void) {
    assert(sideOpen(&g.p, SIDE_FAIR) && !g.p.made && sideSite(&g.p, SIDE_FAIR) == LANE_GATE);
    // Shopping first, with pocket money, at Vico's. Five sun teas for the table and six starblooms for the coat
    if (g.p.area == BACK_YARD) {
        strollTo(YARD_OUT);
        press(A);
        strollTo(LEAVE);
        press(A);
    }
    strollTo(TRADER);
    press(A);
    for (int i = 0; i < 4 && g.page != SHOP; i++) // He's got news first
        press(A);
    assert(g.page == SHOP && g.shop == BUY);
    fprintf(stderr, "Pocket money %d\n", g.p.gold);
    while (stock(&g.p, SUN_TEA) < FEAST_DISHES)
        press(A);
    press(DOWN);
    while (stock(&g.p, STARBLOOM) < 6)
        press(A);
    press(B);
    strollTo(COTTAGE);
    press(A);
    go(0, 0);
    go(1.2f, 3);
    strollTo(BIG_DOOR);
    press(A);
    strollTo(YARD_DOOR);
    press(A);
    assert(g.p.area == BACK_YARD);
    strollTo(LANE_GATE);
    mark("snowThroughTheGate");
    press(A);
    assert(g.p.area == SNOW_FAIR && g.p.made == SAW_SNOWFAIR && sideOpen(&g.p, SIDE_MAKING));
    pauseSteps(30);
    mark("upTheLane");
    strollTo(NUTMEG);
    says(NUTMEG, NULL);
    shut();
    strollTo(PARSNIP);
    says(PARSNIP, NULL);
    shut();
    strollTo(QUOITS);
    says(QUOITS, "that's the game");
    mark("meetQuoits");
    shut();
    strollTo(BODGE);
    says(BODGE, "I'm Bodge");
    mark("meetBodge");
    shut();
    strollTo(QUOITS);
    says(QUOITS, "Left and right");
    mark("aimHere");
    shut();
    strollTo(HOOP_STALL);
    press(A);
    pauseSteps(30);
    mark("fiveHoops");
    playHoops(4);
    assert(hasLantern(&g.p, STAR_LANTERN) && fairBest(&g.p, HOOP_GAME) == 4);
    shut();
    strollTo(BODGE);
    says(BODGE, "You don't have to be strong");
    mark("mindYourThumb");
    shut();
    strollTo(BELL_POLE);
    press(A);
    playBell(true);
    assert(hasLantern(&g.p, MOON_LANTERN));
    shut();
    strollTo(SNOW_ALLEY);
    press(A);
    pauseSteps(30);
    mark("tinSnowmen");
    playSnow(TIN_MEN);
    assert(hasLantern(&g.p, SNOW_LANTERN) && fairBest(&g.p, BALL_GAME) >= TIN_TO_WIN);
    shut();
    for (int k = 0; k < FISH_LANTERN; k++)
        hang(k);
    strollTo(SHED_DOOR);
    press(A);
    assert(g.p.area == SHED_ROOM);
    strollTo(BOBBIN);
    says(BOBBIN, NULL);
    shut();
    strollTo(WORK_BENCH);
    press(A);
    for (int k = 0; k < 3; k++)
        makeOne(HAND_MADE + k);
    press(B);
    strollTo(SHED_OUT);
    press(A);
    for (int k = FISH_LANTERN; k < TREE_LANTERNS; k++)
        hang(k);
    mark("sixLanterns");
    strollTo(FEAST_TABLE);
    for (int k = 0; k < FEAST_DISHES; k++) {
        says(FEAST_TABLE, NULL);
        assert(dishesOut(&g.p) == k + 1);
        shut();
    }
    int gold = g.p.gold;
    supper(true);
    assert(g.p.made & FEASTED && g.p.gold == gold + 100 && nextFair(&g.p) < 0 && sideDone(&g.p, SIDE_FAIR) && !sideDone(&g.p, SIDE_MAKING));
    // Supper pays for a new coat
    strollTo(SHED_DOOR);
    press(A);
    strollTo(WORK_BENCH);
    press(A);
    for (int part = 0; part < SET_PARTS; part++)
        makeOne(BERRY_SET * SET_PARTS + part);
    assert(wholeSet(&g.p) == BERRY_SET && knownDesign(&g.p, BERRY_ROCKER) && !knownDesign(&g.p, HIVE_LAMP));
    mark("madeByHand");
    press(B);
    strollTo(SHED_OUT);
    press(A);
    pauseSteps(20);
    mark("newCoatNewFriend");
    strollTo(LANE_OUT);
    press(A);
    assert(g.p.area == BACK_YARD);
    pauseSteps(40);
    Save kept = safeProfile(&g), back;
    assert(valid(&kept) && writeSave(g.slot, &kept) && load(g.slot, &back) == SLOT_READY && back.made == g.p.made && back.fairBest == g.p.fairBest);
    puts("PASS three games, six lanterns, one coat and a very long supper");
}
void snowfairChecks(void) {
    // The quick way round the stalls, then the long way. Everybody gets
    // their introduction and advice, even if somebody else spoke in between.
    for (int i = 0; i < 2; ++i) {
        static Game talk;
        talk = (Game){.p = upTheLane(SAW_SNOWFAIR)};
        int first = i ? QUOITS : BODGE;
        int other = i ? BODGE : QUOITS;
        assert(strstr(snowfairVisit(&talk, first), i ? "that's the game" : "I'm Bodge"));
        snowfairVisit(&talk, PARSNIP);
        assert(strstr(snowfairVisit(&talk, other), i ? "I'm Bodge" : "that's the game"));
        assert(strstr(snowfairVisit(&talk, first), i ? "Left and right" : "on time"));
        assert(strstr(snowfairVisit(&talk, other), i ? "on time" : "Left and right"));
    }
    // A damaged Warm Rock record changed area 120 to 104 and left the
    // feast table usable. Two dishes later the traveler couldn't save.
    Save lost = upTheLane(SAW_SNOWFAIR);
    lost.x = -4.5957f;
    lost.z = 8.5989f;
    assert(valid(&lost));
    lost.made = 0;
    assert(!validSnowfair(&lost) && !valid(&lost) && !writeSave(1, &lost));
    lost.area = SHED_ROOM;
    lost.x = 0;
    lost.z = -3;
    assert(!validSnowfair(&lost) && !valid(&lost));
    lost.made = SAW_SNOWFAIR;
    assert(valid(&lost));
    // Losing costs nothing, and says something kind
    resume(&g, upTheLane(SAW_SNOWFAIR));
    int gold = g.p.gold;
    strollTo(HOOP_STALL);
    for (int k = 0; k < 3; k++) {
        press(A);
        playHoops(2);
        shut();
    }
    assert(!hasLantern(&g.p, STAR_LANTERN) && fairBest(&g.p, HOOP_GAME) == 2 && g.p.gold == gold && valid(&g.p));
    press(A);
    press(B);
    assert(g.page == PLAY && !g.fair.game);
    press(A);
    playHoops(3);
    assert(hasLantern(&g.p, STAR_LANTERN) && g.p.gold == gold + 15);
    shut();
    press(A);
    playHoops(5);
    assert(g.p.gold == gold + 15 && fairBest(&g.p, HOOP_GAME) == 5);
    shut();
    strollTo(BELL_POLE);
    press(A);
    playBell(false);
    assert(!hasLantern(&g.p, MOON_LANTERN) && valid(&g.p));
    shut();
    strollTo(SNOW_ALLEY);
    press(A);
    playSnow(1);
    assert(!hasLantern(&g.p, SNOW_LANTERN) && valid(&g.p));
    shut();
    // Every single thing on the bench, and then every one of them on and off
    Save p = upTheLane(SAW_SNOWFAIR);
    p.area = SHED_ROOM, p.x = 0, p.z = -3;
    resume(&g, p);
    strollTo(WORK_BENCH);
    press(A);
    g.p.gold = 9;
    pick(HAND_MADE);
    press(A);
    assert(!g.fair.stroke && g.notice && g.p.gold == 9);
    g.p.gold = 2000;
    int had = stock(&g.p, COMB);
    changeStock(&g.p, COMB, -had);
    pick(BEE_SET * SET_PARTS);
    press(A);
    assert(!g.fair.stroke && strstr(g.msg, item(COMB)->name));
    pick(0);
    changeStock(&g.p, STARBLOOM, 6 - stock(&g.p, STARBLOOM));
    press(A);
    press(B); // Halfway through, and never mind
    assert(!g.fair.stroke && g.page == MAKING_PAGE && g.p.gold == 2000 && !handMade(&g.p, 0));
    for (int job = 0; job < BENCH_JOBS; job++) {
        const BenchJob *b = benchJobs + job;
        assert(strlen(b->name) <= 24 && strlen(b->words) <= 110);
        if (b->needs.count)
            changeStock(&g.p, b->needs.item, 6 - stock(&g.p, b->needs.item));
        makeOne(job);
        int set = job / SET_PARTS;
        if (job < HAND_MADE && job % SET_PARTS == MADE_GRIPS)
            assert(wholeSet(&g.p) == set);
        if (job < HAND_MADE && job % SET_PARTS < MADE_PIECE) {
            pauseSteps(5);
            press(A);
            assert(wholeSet(&g.p) != set && valid(&g.p));
            press(A);
            assert(valid(&g.p));
        }
    }
    assert(madeCount(&g.p) == HAND_MADE && sideDone(&g.p, SIDE_MAKING));
    for (int k = 0; k < HAND_SETS; k++) {
        assert(canWear(&g.p, setCoats[k]) && ownsFinery(&g.p, setHats[k]) && knownDesign(&g.p, setPieces[k]));
        for (int part = 0; part < MADE_PIECE; part++) {
            pick(k * SET_PARTS + part);
            Save was = g.p;
            press(A);
            if (part == MADE_COAT ? was.outfit == setCoats[k] : part == MADE_HAT ? finerOn(&was, HAT_PLACE) == setHats[k] : gripsOn(&was) == k + 1)
                press(A);
        }
        assert(wholeSet(&g.p) == k);
    }
    press(B);
    assert(g.page == PLAY);
    // Nobody can buy one, and everybody can take them round again
    Save q = upTheLane(SAW_SNOWFAIR);
    for (int k = 0; k < HAND_SETS; k++)
        assert(!canWear(&q, setCoats[k]) && buyFinery(&q, setHats[k]) && !ownsFinery(&q, setHats[k]) && !knownDesign(&q, setPieces[k]) && q.gold == 900);
    // Nothing to eat, and then the whole table, with a supper that waits for the tree
    q = upTheLane(SAW_SNOWFAIR);
    for (int i = 0; i < ngoods; i++)
        if (edible(goods[i].id))
            changeStock(&q, goods[i].id, -stock(&q, goods[i].id));
    resume(&g, q);
    strollTo(FEAST_TABLE);
    says(FEAST_TABLE, "sun tea");
    assert(!dishesOut(&g.p));
    shut();
    changeStock(&g.p, SUN_TEA, 5);
    for (int k = 0; k < FEAST_DISHES; k++)
        says(FEAST_TABLE, item(SUN_TEA)->name), shut();
    assert(!stock(&g.p, SUN_TEA) && dishesOut(&g.p) == FEAST_DISHES && nextFair(&g.p) == HOOP_STALL);
    says(FEAST_TABLE, "six lanterns"), shut();
    q = upTheLane(SAW_SNOWFAIR | ALL_MADE | ALL_LIT | ALL_HUNG | (unsigned)FEAST_DISHES * DISHES_OUT);
    assert(nextFair(&q) == FEAST_TABLE);
    resume(&g, q);
    strollTo(FEAST_TABLE);
    for (int k = 0; k < 2; k++) { // Twice, and it's only paid for once
        gold = g.p.gold;
        supper(false);
        assert(g.p.made & FEASTED && g.p.gold == gold + (k ? 0 : 100));
    }
    // Everybody has something to say, and it fits
    static const int folk[] = {NUTMEG, QUOITS, BODGE, PARSNIP, FAIR_FIRE, SNOW_CASTLE, SLEDGES, GREAT_TREE};
    for (int i = 0; i < COUNT(folk); i++) {
        strollTo(folk[i]);
        for (int k = 0; k < 4; k++)
            says(folk[i], NULL), shut();
    }
    // Everything the save might say, and everything it can't
    static const unsigned never[] = {1, HAS_LANTERN, FEASTED, SAW_SNOWFAIR | FEASTED, SAW_SNOWFAIR | LANTERN_UP, SAW_SNOWFAIR | 1u * GRIPS_ON, SAW_SNOWFAIR | 6u * DISHES_OUT, SAW_SNOWFAIR | HAS_LANTERN, 1u << 31 | SAW_SNOWFAIR};
    for (int i = 0; i < COUNT(never); i++) {
        q = upTheLane(SAW_SNOWFAIR);
        q.made = never[i];
        assert(!valid(&q));
    }
    q = upTheLane(SAW_SNOWFAIR);
    q.outfit = BEE_COAT;
    assert(!valid(&q));
    q.outfit = WAYFARER, q.fairBest = won;
    assert(!valid(&q)); // Won, and nothing to show for it
    // Home again by a different sunrise, with everything you made
    q = upTheLane(SAW_SNOWFAIR | ALL_MADE | ALL_LIT | ALL_HUNG | 2u * GRIPS_ON);
    q.outfit = BEE_COAT, wearFinery(&q, BEE_BONNET, true);
    assert(valid(&q) && wholeSet(&q) == BEE_SET);
    Save back;
    assert(writeSave(1, &q) && load(1, &back) == SLOT_READY && back.made == q.made && back.fairBest == q.fairBest && wholeSet(&back) == BEE_SET && !back.finery);
    q.table |= RANG_HOME;
    Save next = dawnAgain(&q, 0);
    assert(madeCount(&next) == HAND_MADE && wholeSet(&next) == BEE_SET && !hasLantern(&next, 0) && !next.fairBest && valid(&next));
    puts("PASS hoops, hammers, snowballs, twelve things to make and one goat");
}
