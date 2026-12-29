#include "barrow.h"
#include "conversations.h"
#include "pilot.h"
#include <stdlib.h>
#include <string.h>

// The Muddy Knees Club, from the first morning with an empty purse. Then the
// slow parts, nights and ranks, from saves made for it.
static void turnTo(float yaw) {
    for (int i = 0; i < 300 && fabsf(remainderf(yaw - g.p.yaw, 2 * PI)) > .1f; i++)
        cmd((Cmd){.turn = remainderf(yaw - g.p.yaw, 2 * PI) > 0 ? 1 : -1});
}
static void face(float x, float z, int site) {
    trailTo(x, z);
    Site s = liveSite(&g, site);
    float yaw = atan2f(s.x - g.p.x, s.z - g.p.z);
    if (fabsf(remainderf(yaw - g.p.yaw, 2 * PI)) > 1.5f)
        turnTo(yaw);
    look(s.x, s.z, .1f);
    if (nearest(&g) != site)
        fprintf(stderr, "Wanted %d %s, nearest is %d at %.1f %.1f in %d\n", site, s.name, nearest(&g), g.p.x, g.p.z, g.p.area);
    assert(nearest(&g) == site);
}
static void bye(void) {
    assert(g.page == TALK && strlen(g.msg) <= 157 && valid(&g.p));
    pauseSteps(20);
    sayGoodbye();
}
static void hear(const char *word, const char *frame) {
    press(A);
    if (g.page != TALK || !strstr(g.msg, word))
        fprintf(stderr, "Wanted '%s': page %d %s\n", word, g.page, g.msg);
    assert(g.page == TALK && strstr(g.msg, word));
    if (frame) {
        pauseSteps(20);
        mark(frame);
    }
    bye();
}
static void row(int want) {
    while (g.club.row != want)
        press(DOWN);
}
// What somebody careful does: knock where the answer will tell them most.
static int bestKnock(const signed char *heard) {
    int best = -1, least = 99;
    for (int at = 0; at < ROCK_WIDE * ROCK_HIGH; at++) {
        int split[12] = {0}, left = 0, worst = 0;
        for (int spot = 0; spot < ROCK_WIDE * ROCK_HIGH; spot++) {
            bool fits = true;
            for (int k = 0; k < ROCK_WIDE * ROCK_HIGH && fits; k++)
                fits = !heard[k] || heard[k] - 1 == abs(spot % ROCK_WIDE - k % ROCK_WIDE) + abs(spot / ROCK_WIDE - k / ROCK_WIDE);
            if (!fits)
                continue;
            left++;
            split[abs(spot % ROCK_WIDE - at % ROCK_WIDE) + abs(spot / ROCK_WIDE - at / ROCK_WIDE)]++;
        }
        for (int d = 1; d < 12; d++)
            worst = split[d] > worst ? split[d] : worst;
        if (!heard[at] && (worst < least || (worst == least && split[0]))) {
            least = worst;
            best = at;
        }
        assert(left);
    }
    return best;
}
static void crack(const char *frame) {
    press(A);
    assert(g.page == MUDDY_KNEES && g.club.mode == CLUB_ROCK && g.club.knocks == knocksFor(&g.p));
    for (int n = 0; g.page == MUDDY_KNEES && n < 10; n++) {
        int at = bestKnock(g.club.heard);
        while (g.club.col != at % ROCK_WIDE)
            press(RIGHT);
        while (g.club.line != at / ROCK_WIDE)
            press(DOWN);
        if (frame && n == 2)
            mark(frame);
        press(A);
    }
    assert(g.page == TALK && g.club.found);
    bye();
}
static void track(int k, const char *frame) {
    int site = SPOOR + k;
    Point from = clues[k][0];
    face(from.x, from.z + 1, site);
    hear("Follow the prints", NULL);
    assert(g.club.trail == k + 1 && g.club.clue == 1);
    for (int i = 1; i < CLUES; i++) {
        Point to = clues[k][i], last = clues[k][i - 1];
        float d = dist(to.x - last.x, to.z - last.z);
        face(to.x - 1.1f * (to.x - last.x) / d, to.z - 1.1f * (to.z - last.z) / d, site);
        if (frame && i == CLUES - 1) {
            pauseSteps(12);
            mark("atHome");
        }
        press(A);
        if (i == CLUES - 1)
            break;
        assert(g.page == MUDDY_KNEES && g.club.mode == CLUB_FORK);
        row(rightFeet(&g));
        if (frame && i == 1)
            mark(frame);
        press(A);
        assert(g.page == PLAY && g.club.clue == i + 1);
    }
    assert(g.page == TALK && !g.club.trail);
}
static void tend(int i) {
    face(sites[PLOT + i].x, sites[PLOT + i].z + 1.35f, PLOT + i);
}
// A new traveler has no cottage bed. The seat by Barometer lets a gardener
// stay out overnight and return for a real harvest without owning property.
void waitForMorning(void) {
    int day = g.p.sunrises;
    for (int i = 0; i < 8 && day == g.p.sunrises; i++) {
        strollTo(WEATHER_SEAT);
        use(WEATHER_SEAT);
        assert(g.page == PLAY);
        pauseSteps(16);
    }
    assert(g.p.sunrises == day + 1);
}
static void harvest(bool sell) {
    resumeTrip();
    assert(g.p.gold == (sell ? 6 : 14) && bedCrop(bedAt(g.p.patch, 0)) == SUNBEAN &&
           bedCrop(bedAt(g.p.patch, 1)) == GOURD && !g.p.spoor && nextCurio(&g.p, 0) < 0);
    waitForMorning();
    assert(bedReady(&g.p, 0));
    if (!bedReady(&g.p, 1)) {
        strollTo(PLOT + 1);
        use(PLOT + 1);
        assert(g.page == PLAY && (bedAt(g.p.patch, 1) & WET));
        waitForMorning();
    }
    assert(bedReady(&g.p, 0) && bedReady(&g.p, 1));
    resumeTrip();
    for (int i = 0; i < 2; i++) {
        int crop = i ? GOURD : SUNBEAN;
        assert(!cropsHeld(&g.p, crop));
        strollTo(PLOT + i);
        if (sell && !i)
            mark("beansOnTheVine");
        assert(nearest(&g) == PLOT + i);
        press(A);
        assert(g.page == TALK && !bedAt(g.p.patch, i) && cropsHeld(&g.p, crop));
        assert(!strcmp(liveSite(&g, PLOT + i).name, "Your harvest"));
        if (sell && !i)
            mark("twoSunbeans");
        bye();
        assert(!strcmp(liveSite(&g, PLOT + i).name, "An empty bed"));
    }
    int worth = barrowWorth(&g.p), gold = g.p.gold;
    assert(worth == cropsHeld(&g.p, SUNBEAN) * crops[SUNBEAN].price +
                        cropsHeld(&g.p, GOURD) * crops[GOURD].price);
    assert(worth > 0 && knowsLike(&g.p, SUNBEAN) && knowsLike(&g.p, GOURD));
    resumeTrip();
    strollTo(BURDOCK);
    use(BURDOCK);
    assert(g.page == MUDDY_KNEES && g.club.mode == CLUB_CART);
    assert(canMake(&g.p, COMPOST) && !canMake(&g.p, SOFT_BOOTS));
    if (!sell) {
        row(CART_MAKE + COMPOST);
        press(A);
        assert(madeIt(&g.p, COMPOST) && !canMake(&g.p, COMPOST));
        mark("compost");
        press(A);
        assert(!strcmp(g.msg, "You've already got one"));
        press(B);
        resumeTrip();
        assert(g.p.gold == gold && madeIt(&g.p, COMPOST) && !barrowWorth(&g.p));
        return;
    }
    mark("sellOrCompost");
    press(A);
    assert(g.p.gold == gold + worth && !barrowWorth(&g.p));
    mark("soldTogether");
    press(B);
    resumeTrip();
    assert(g.p.gold == gold + worth && !barrowWorth(&g.p));
    assert(!bedAt(g.p.patch, 0) && !bedAt(g.p.patch, 1));
    puts("PASS two wet beds from an empty purse, two happy crops, sale and return");
}
static void plantAndWater(int bed, int crop) {
    strollTo(PLOT + bed);
    use(PLOT + bed);
    assert(g.page == MUDDY_KNEES && g.club.mode == CLUB_SEEDS);
    row(crop - 1);
    press(A);
    assert(g.page == PLAY);
    press(A);
    assert(bedAt(g.p.patch, bed) == (crop | WET));
}
void tradesWalk(void) {
    init(&g);
    press(A);
    press(A);
    assert(g.p.area == FIELD && !g.p.gold && !g.p.club);
    trailTo(12, -34);
    face(20.2f, -34.6f, BURDOCK);
    hear("Muddy Knees Club", "burdock");
    assert(g.p.club == IN_CLUB && g.p.gold == 5);
    // Beans at the end of the row, and a gourd with somebody to laugh with
    tend(0);
    press(A);
    assert(g.page == MUDDY_KNEES && g.club.mode == CLUB_SEEDS);
    pauseSteps(10);
    mark("seeds");
    row(MOON_CABBAGE - 1);
    mark("lockedSeeds");
    press(A);
    assert(g.page == MUDDY_KNEES && g.p.gold == 5); // Not yet
    row(SUNBEAN - 1);
    press(A);
    assert(g.page == PLAY && g.p.gold == 4 && bedCrop(bedAt(g.p.patch, 0)) == SUNBEAN);
    press(A);
    assert(g.page == PLAY && bedAt(g.p.patch, 0) & WET);
    hear("Nice and muddy", NULL);
    tend(1);
    press(A);
    row(GOURD - 1);
    press(A);
    press(A);
    assert(bedAt(g.p.patch, 1) == (GOURD | WET) && g.p.gold == 3);
    // A rock
    face(28.4f, -36, SEAM_ROCK);
    crack("knock");
    assert(g.p.finds & 1 && marksIn(&g.p, KNOCKING) == 5 && tradeRank(&g.p, KNOCKING) == 1);
    // And feet, all the way round to the back of the wood
    trailTo(12, -34);
    trailTo(0, -30);
    track(0, "fork");
    pauseSteps(20);
    mark("tuft");
    bye();
    assert(giftsHeld(&g.p, 0) == 1 && tradeRank(&g.p, FOLLOWING) == 1 && !clubOpen(&g.p, SPOOR));
    face(20.2f, -34.6f, BURDOCK);
    press(A);
    assert(g.page == MUDDY_KNEES && g.club.mode == CLUB_CART && barrowWorth(&g.p) == 3);
    press(A);
    assert(g.p.gold == 6 && !barrowWorth(&g.p));
    pauseSteps(6);
    mark("cart");
    row(CART_MAKE);
    mark("missingCompost");
    row(CART_NOTES);
    press(A);
    press(A);
    assert(g.club.mode == CLUB_BOOK && g.club.row == KNOCKING);
    pauseSteps(6);
    mark("clubBook");
    press(B);
    assert(g.page == PLAY && valid(&g.p));
    harvest(true);
    // Give up a second sale for compost. Come back to a bed that stayed
    // wet without a second visit, a pet watering it or another button.
    plantAndWater(0, SUNBEAN);
    plantAndWater(1, GOURD);
    harvest(false);
    plantAndWater(1, GOURD);
    int day = g.p.sunrises;
    waitForMorning();
    assert(bedAt(g.p.patch, 1) & WET);
    if (!bedReady(&g.p, 1))
        waitForMorning();
    resumeTrip();
    assert(g.p.sunrises > day && bedReady(&g.p, 1) && (bedAt(g.p.patch, 1) & WET));
    assert(madeIt(&g.p, COMPOST) && !barrowWorth(&g.p) && g.p.gold == 13 && g.p.xp == 16);
    puts("PASS second harvest into compost, wet bed after the night and a reload");
}

static const Save morning = {.z = -27, .hp = 100, .area = FIELD, .gold = 100, .xp = 900, .flags = PRINTS | BOSS | HATCH | PAID | DEED, .puzzle = 3, .tracked = Q_BELL};
static unsigned member(int grow, int knock, int follow) {
    return IN_CLUB | (unsigned)grow << CLUB_MARKS | (unsigned)knock << (CLUB_MARKS + 7) | (unsigned)follow << (CLUB_MARKS + 14);
}
static void refuse(Save p) {
    assert(!validClub(&p) && !valid(&p));
}
static void saved(void) {
    Save back;
    assert(valid(&g.p) && writeSave(0, &g.p) && load(0, &back) > 0);
    assert(back.club == g.p.club && back.patch == g.p.patch && back.finds == g.p.finds && back.barrow == g.p.barrow && back.spoor == g.p.spoor);
}
static void put(int i, int bed) {
    g.p.patch = (g.p.patch & ~(127u << BED_BITS * i)) | (unsigned)bed << BED_BITS * i;
}
static int pick(int i) {
    int crop = bedCrop(bedAt(g.p.patch, i)), before = cropsHeld(&g.p, crop);
    assert(bedReady(&g.p, i));
    g.dialog = PLOT + i;
    const char *line = clubVisit(&g, PLOT + i);
    assert(line && strlen(line) <= 157 && !bedAt(g.p.patch, i));
    return cropsHeld(&g.p, crop) - before;
}
static void nights(void) {
    Save p = morning;
    p.club = member(100, 0, 0);
    resume(&g, p);
    // Dry things stay as they are. Nothing in here ever dies.
    put(0, SUNBEAN);
    put(1, GOURD);
    put(2, SUNBEAN);
    put(3, SHY_CARROT | HAPPY);
    clubMorning(&g.p);
    assert(!bedNights(bedAt(g.p.patch, 0)) && !bedNights(bedAt(g.p.patch, 1)) && bedNights(bedAt(g.p.patch, 3)) == 1);
    for (int k = 0; k < 2; k++) {
        for (int i = 0; i < 3; i++)
            put(i, bedAt(g.p.patch, i) | WET);
        clubMorning(&g.p);
        assert(!(bedAt(g.p.patch, 0) & WET));
    }
    saved();
    assert(bedReady(&g.p, 0) && bedReady(&g.p, 1) && bedReady(&g.p, 2) && bedReady(&g.p, 3));
    assert(pick(2) == 3 && pick(0) == 4 && pick(3) == 4 && pick(1) == 4); // Only the one in the middle isn't pleased
    assert((g.p.finds >> KNOWS_LIKE & 31) == (1 | 2 | 8));
    // Two marrows, a cabbage after dark, and a carrot that got wet
    put(0, MARROW);
    put(3, MARROW);
    g.p.clock = 15 * 60 * MINUTE_TICKS; // Nine at night
    put(1, MOON_CABBAGE);
    assert(!clubVisit(&g, PLOT + 1) && bedAt(g.p.patch, 1) & HAPPY);
    put(2, SHY_CARROT | HAPPY);
    assert(!clubVisit(&g, PLOT + 2) && !(bedAt(g.p.patch, 2) & HAPPY));
    clubMorning(&g.p);
    assert(!bedNights(bedAt(g.p.patch, 2)) && !(bedAt(g.p.patch, 2) & WET) && bedNights(bedAt(g.p.patch, 1)) == 1);
    g.p.club |= 1u << (CLUB_MADE + COMPOST); // Stays wet from now on
    for (int i = 0; i < 4; i++)
        if (i != 2)
            put(i, bedAt(g.p.patch, i) | WET);
    for (int k = 0; k < 3; k++)
        clubMorning(&g.p);
    assert(pick(0) == 4 && pick(3) == 4 && pick(1) == 4 && pick(2) == 3);
    assert((g.p.finds >> KNOWS_LIKE & 31) == 31);
    // Somebody at home with a watering can
    g.p.cottage = 127;
    g.p.company = 7 | 63 * DID_FAVOR | PARTNER | ALL_READY | MOVED_IN;
    put(0, GOURD);
    put(1, SHY_CARROT | HAPPY);
    clubMorning(&g.p);
    assert(bedNights(bedAt(g.p.patch, 0)) == 1 && bedNights(bedAt(g.p.patch, 1)) == 1);
    // A full barrow asks to be sold, and the bed waits
    g.p.barrow = MOST;
    put(0, SUNBEAN | 1 << 3);
    assert(strstr(clubVisit(&g, PLOT), "full") && bedReady(&g.p, 0));
    g.p.barrow = MOST - 1;
    int had = cropsHeld(&g.p, SUNBEAN);
    const char *explain = clubVisit(&g, PLOT);
    assert(strstr(explain, "too full for 3 sunbeans"));
    assert(bedReady(&g.p, 0) && cropsHeld(&g.p, SUNBEAN) == had);
    saved();
}
static void rocks(void) {
    // Five knocks are always enough for somebody who thinks about it
    for (int spot = 0; spot < ROCK_WIDE * ROCK_HIGH; spot++) {
        signed char heard[ROCK_WIDE * ROCK_HIGH] = {0};
        int n = 0, at;
        do {
            at = bestKnock(heard);
            heard[at] = (signed char)(1 + abs(spot % ROCK_WIDE - at % ROCK_WIDE) + abs(spot / ROCK_WIDE - at / ROCK_WIDE));
            n++;
        } while (at != spot);
        assert(n <= 5);
    }
    Save p = morning;
    p.club = member(0, 0, 0);
    int spots[ROCK_WIDE * ROCK_HIGH] = {0};
    for (p.sunrises = 0; p.sunrises < 200; p.sunrises++)
        for (int k = 0; k < ROCKS_HERE; k++)
            spots[hollowAt(&p, k)]++;
    for (int i = 0; i < ROCK_WIDE * ROCK_HIGH; i++)
        assert(spots[i] > 25 && spots[i] < 80);
    p.sunrises = 3;
    for (int vein = 0; vein < ROCKS_HERE; vein++) {
        p.area = sites[SEAM_ROCK + vein].area;
        p.x = sites[SEAM_ROCK + vein].x;
        float side = vein == 1 ? 1 : -1; // The river's on the south side of that one
        p.z = sites[SEAM_ROCK + vein].z + 2.4f * side;
        for (int day = 0; day < 3; day++) {
            p.club = member(0, day ? 60 : 0, 0);
            p.sunrises++;
            p.finds &= (1u << KNOCKED) - 1;
            resume(&g, p);
            int glass = g.p.glass;
            assert(clubBlocks(&g.p, p.area, sites[SEAM_ROCK + vein].x, sites[SEAM_ROCK + vein].z, .3f));
            face(sites[SEAM_ROCK + vein].x, sites[SEAM_ROCK + vein].z + 1.6f * side, SEAM_ROCK + vein);
            crack(NULL);
            assert(!clubOpen(&g.p, SEAM_ROCK + vein) && g.p.glass == glass + (day == 2));
            saved();
            p = g.p;
        }
    }
    assert((p.finds & 4095) == 4095);
    // Walking off after a knock still uses the rock up
    p.finds &= 4095;
    resume(&g, p);
    clubVisit(&g, SEAM_ROCK);
    press(B);
    assert(g.page == PLAY && clubOpen(&g.p, SEAM_ROCK));
    clubVisit(&g, SEAM_ROCK);
    if (g.club.line * ROCK_WIDE + g.club.col == hollowAt(&g.p, 0))
        press(LEFT);
    press(A);
    press(B);
    assert(g.page == PLAY && !clubOpen(&g.p, SEAM_ROCK));
}
static void trailsEnd(void) {
    Save p = morning;
    for (int k = 0; k < SPOORS; k++) {
        p.club = member(0, 0, 60);
        p.area = sites[SPOOR + k].area;
        p.x = clues[k][0].x;
        p.z = clues[k][0].z + 2;
        resume(&g, p);
        track(k, NULL);
        bye();
        assert(giftsHeld(&g.p, k) == 1 && g.p.finds >> (KNOWS_FEET + k) & 1);
        saved();
        p = g.p;
    }
    // One twig is too many. Two are, in soft boots.
    for (int boots = 0; boots < 2; boots++)
        for (int twigs = 0; twigs < 3; twigs++) {
            Save q = morning;
            q.club = member(0, 0, 0) | (unsigned)boots << (CLUB_MADE + SOFT_BOOTS);
            resume(&g, q);
            clubVisit(&g, SPOOR);
            for (int i = 1; i < CLUES - 1; i++) {
                clubVisit(&g, SPOOR);
                assert(g.club.mode == CLUB_FORK);
                bool seen[SPOORS] = {0};
                for (int f = 0; f < FEET; f++) { // Three different animals, one of them right
                    assert(!seen[feetAt(&g, f)] && (feetAt(&g, f) == 0) == (f == rightFeet(&g)));
                    seen[feetAt(&g, f)] = true;
                }
                g.club.row = (rightFeet(&g) + 1) % FEET;
                if (i <= twigs)
                    clubInput(&g, A);
                g.club.row = rightFeet(&g);
                clubInput(&g, A);
            }
            clubVisit(&g, SPOOR);
            assert(g.page == TALK && strlen(g.msg) <= 157 && giftsHeld(&g.p, 0) == (twigs <= boots) && !clubOpen(&g.p, SPOOR));
        }
}
static void fullPurse(void) {
    Save p = morning;
    p.club = member(100, 0, 100);
    p.barrow = 2 | (3u << 5) | (1u << WALKED);
    p.spoor = 1;
    int coins = barrowWorth(&p);
    assert(coins > 2 && valid(&p));
    for (int room = 0; room <= coins; ++room) {
        p.gold = 9999 - room;
        assert(writeSave(0, &p));
        Game t = {0};
        memcpy(&t.p, &p, sizeof p);
        assert(!clubVisit(&t, BURDOCK) && t.page == MUDDY_KNEES && t.club.row == CART_SELL);
        char line[64];
        clubKeys(&t.p, CLUB_CART, CART_SELL, line, sizeof line);
        assert(strstr(line, room < coins ? "Purse too full" : "A  Sell"));
        clubInput(&t, A);
        if (room < coins) {
            assert(!t.save && t.notice && strstr(t.msg, "purse") && !memcmp(&t.p, &p, sizeof p));
            assert(load(0, &t.p) == SLOT_READY && barrowWorth(&t.p) == coins &&
                   t.p.gold == 9999 - room);
            t.p.gold = 9999 - coins;
            clubInput(&t, A);
        }
        assert(t.save && t.p.gold == 9999 && !barrowWorth(&t.p) &&
               t.p.barrow == (1u << WALKED) && !t.p.spoor);
        assert(writeSave(0, &t.p) && load(0, &t.p) == SLOT_READY);
        t.save = 0;
        clubInput(&t, A);
        clubKeys(&t.p, CLUB_CART, CART_SELL, line, sizeof line);
        assert(strstr(line, "Empty") && !strstr(line, "A  Sell"));
        assert(!t.save && t.p.gold == 9999 && !barrowWorth(&t.p));
    }
    puts("PASS Burdock keeps the whole barrow until the price fits, then pays once");
}
static void advertised(void) {
    char line[64];
    const char *costs[] = {"2 beans, 2 gourds", "3 sky glass", "2 tufts, 1 feather"};
    for (int k = 0; k < MAKES; k++) {
        clubCost(NULL, k, line, sizeof line);
        assert(!strcmp(line, costs[k]));
        for (int first = 0; first <= 4; first++)
            for (int second = 0; second <= 3; second++) {
                Save p = morning;
                p.club = member(15, 15, 15);
                p.barrow = first | (second << 5);
                p.glass = first;
                p.spoor = first | (second << 5);
                int n = k == LONG_HAMMER ? 3 : 2;
                int m = k == LONG_HAMMER ? 0 : k == SOFT_BOOTS ? 1 : 2;
                bool ready = first >= n && second >= m;
                assert(canMake(&p, k) == ready);
                clubKeys(&p, CLUB_CART, CART_MAKE + k, line, sizeof line);
                assert(strstr(line, ready ? "A  Make it" : "Need ") && strlen(line) < 43);
                if (k == COMPOST && first == 1 && second == 0)
                    assert(strstr(line, "Need 1 bean, 2 gourds"));
                Game t = {.p = p, .page = MUDDY_KNEES, .club = {.mode = CLUB_CART, .row = CART_MAKE + k}};
                clubInput(&t, A);
                assert(!!t.save == ready && madeIt(&t.p, k) == ready);
                if (!ready) {
                    assert(!memcmp(&p, &t.p, sizeof p));
                    continue;
                }
                assert(t.p.barrow == p.barrow - (k == COMPOST ? 2 + (2 << 5) : 0));
                assert(t.p.spoor == p.spoor - (k == SOFT_BOOTS ? 2 + (1 << 5) : 0));
                assert(t.p.glass == p.glass - (k == LONG_HAMMER ? 3 : 0));
                clubKeys(&t.p, CLUB_CART, t.club.row, line, sizeof line);
                assert(!strcmp(line, "B  Bye"));
                t.save = 0;
                Save once = t.p;
                clubInput(&t, A);
                assert(!t.save && !memcmp(&once, &t.p, sizeof once));
            }
    }
    Save p = morning;
    p.club = IN_CLUB;
    clubKeys(&p, CLUB_SEEDS, MOON_CABBAGE - 1, line, sizeof line);
    assert(!strcmp(line, "B  Back"));
    p.gold = 0;
    clubKeys(&p, CLUB_SEEDS, SUNBEAN - 1, line, sizeof line);
    assert(strstr(line, "Not enough coins"));
    p.gold = 1;
    clubKeys(&p, CLUB_SEEDS, SUNBEAN - 1, line, sizeof line);
    assert(strstr(line, "A  Plant"));
}
static void roomForEverything(void) {
    Save base = morning;
    base.flags |= ARMED;
    base.weapon = SWORD;
    base.club = member(100, 100, 100);
    base.tackle = MET_FATHOM;
    base.show = BEEN_TO_SHOW | 63u << JUDGES_PLEASED | 6u << RED_RIBBONS;
    base.showbook = RED_RIBBON << BEST_RIBBON;
    assert(valid(&base));
    for (int i = 1; i <= CROPS; i++) {
        for (int happy = 0; happy < 2; happy++)
            for (int room = 0; room <= 5; room++) {
                Save p = base;
                p.patch = i | crops[i].nights << 3 | happy * HAPPY;
                int want = 1 + tradeRank(&p, GROWING) / 2 + happy;
                assert(giveGoods(&p, CROP_GOODS + i, MOST - room));
                assert(cropsHeld(&p, i) == MOST - room && cropOpen(&p, i) && valid(&p));
                Game t = {.p = p, .page = PLAY};
                const char *line = clubVisit(&t, PLOT);
                assert(line && strlen(line) <= 157);
                if (room < want) {
                    assert(strstr(line, "full") && !t.save && !memcmp(&p, &t.p, sizeof p));
                    assert(writeSave(0, &t.p) && load(0, &t.p) == SLOT_READY);
                    assert(bedReady(&t.p, 0) && cropsHeld(&t.p, i) == MOST - room);
                    assert(giveGoods(&t.p, CROP_GOODS + i, room - want));
                    line = clubVisit(&t, PLOT);
                }
                assert(atoi(line) == want && !bedAt(t.p.patch, 0) && t.save && valid(&t.p));
                assert(cropsHeld(&t.p, i) == MOST - (room > want ? room - want : 0));
                for (int j = 1; j <= CROPS; j++)
                    assert(j == i || !cropsHeld(&t.p, j));
                assert(writeSave(0, &t.p) && load(0, &t.p) == SLOT_READY);
                int count = cropsHeld(&t.p, i);
                assert(!clubVisit(&t, PLOT) && t.club.mode == CLUB_SEEDS && cropsHeld(&t.p, i) == count);
            }
    }
    assert(!giveGoods(&base, CROP_GOODS + CROPS + 1, 1));
    for (int k = 0; k < SPOORS; k++) {
        Game t = {.p = base, .page = PLAY};
        t.p.spoor = (unsigned)MOST << (5 * k);
        t.p.finds |= 1u << (KNOWS_FEET + k);
        assert(valid(&t.p) && clubOpen(&t.p, SPOOR + k));
        assert(strstr(clubVisit(&t, SPOOR + k), "no room") && !t.club.trail && !t.save);
        t.p.spoor -= 1u << (5 * k);
        assert(clubVisit(&t, SPOOR + k) && t.club.trail == k + 1);
    }
    Game rock = {.p = base, .page = PLAY};
    rock.p.glass = 99;
    rock.p.gold = MAX_COINS - 1;
    rock.p.finds = 3;
    assert(valid(&rock.p) && strstr(clubVisit(&rock, SEAM_ROCK), "two coins"));
    assert(!rock.save && rock.page == PLAY && clubOpen(&rock.p, SEAM_ROCK));
    rock.p.gold--;
    assert(!clubVisit(&rock, SEAM_ROCK) && rock.page == MUDDY_KNEES);
    puts("PASS seven crops at capacity, full gifts and glass, recovery without lost harvests");
}
void tradesChecks(void) {
    roomForEverything();
    advertised();
    fullPurse();
    Save p = morning;
    p.patch = SUNBEAN;
    refuse(p); // Whose garden?
    p.club = member(0, 0, 0);
    p.patch = MARROW;
    refuse(p); // Off the high shelf
    p.patch = WET;
    refuse(p); // Nothing in it
    p.patch = SUNBEAN | 2 << 3;
    refuse(p); // Overnight, twice
    p.patch = 6;
    refuse(p);
    p.patch = 0;
    p.club = member(101, 0, 0);
    refuse(p);
    p.club = member(0, 0, 0) | PRESIDENT;
    refuse(p);
    // The geometry tool can link prompts without the trade tables. Compare
    // the two at each possible age so a new crop cannot ripen a day early.
    Game sample = {.page = PLAY};
    for (int crop = 1; crop <= CROPS; crop++)
        for (int age = 0; age <= crops[crop].nights; age++) {
            sample.p.patch = crop | (age << 3);
            const char *s = liveSite(&sample, PLOT).name;
            bool pick = !strncmp(s, "Pick ", 5) || !strncmp(s, "Untie ", 6);
            assert(pick == bedReady(&sample.p, 0));
        }
    nights();
    rocks();
    trailsEnd();
    // Three things to make
    p = morning;
    p.club = member(15, 15, 15);
    p.barrow = 2 | 2 << 5;
    p.spoor = 2 | 1 << 5;
    p.glass = 3;
    p.x = 20.2f;
    p.z = -37;
    resume(&g, p);
    face(20.2f, -34.8f, BURDOCK);
    press(A);
    for (int k = 0; k < MAKES; k++) {
        row(CART_MAKE + k);
        assert(canMake(&g.p, k));
        press(A);
        assert(madeIt(&g.p, k) && !canMake(&g.p, k));
        press(A);
    }
    assert(!g.p.barrow && !g.p.spoor && !g.p.glass && knocksFor(&g.p) == 7 && fullMember(&g.p) && sideDone(&g.p, SIDE_CLUB));
    press(B);
    saved();
    // Everything there is to know
    int gold = g.p.gold;
    g.p.finds = (1u << KNOCKED) - 1;
    Game full = {.p = g.p};
    full.p.gold = MAX_COINS;
    full.p.clubPay = 5; // Still owed from the first meeting.
    assert(valid(&full.p) && clubVisit(&full, BURDOCK) && (full.p.club & PRESIDENT));
    assert(valid(&full.p) && full.p.clubPay == 65 && full.p.gold == MAX_COINS);
    assert(!clubVisit(&full, BURDOCK) && full.page == MUDDY_KNEES);
    full.p.gold -= 65;
    assert(clubVisit(&full, BURDOCK) && !full.p.clubPay && full.p.gold == MAX_COINS);
    full.p.gold = 2;
    assert(!clubVisit(&full, BURDOCK) && full.p.gold == 2 && valid(&full.p));
    hear("YOU are", NULL);
    assert(g.p.club & PRESIDENT && g.p.gold == gold + 60);
    press(A);
    assert(g.page == MUDDY_KNEES && g.p.gold == gold + 60); // Elected once
    press(B);
    saved();
    // Three more rows under Skills, for members
    g.page = BOOK;
    g.bookTab = SKILLS;
    g.row = 0;
    press(UP);
    assert(g.row == SKILL_COUNT + TRADES - 1);
    press(A);
    assert(g.page == MUDDY_KNEES && g.club.mode == CLUB_BOOK && g.club.row == FOLLOWING);
    press(B);
    resume(&g, morning);
    assert(sideOpen(&g.p, SIDE_CLUB) && !sideDone(&g.p, SIDE_CLUB) && !clubOpen(&g.p, PLOT) && !clubOpen(&g.p, SEAM_ROCK) && !clubOpen(&g.p, SPOOR) && clubOpen(&g.p, BURDOCK));
    g.page = BOOK;
    g.bookTab = SKILLS;
    g.row = 0;
    press(UP);
    assert(g.row == SKILL_COUNT - 1);
    puts("PASS four beds, five secrets, twelve curios, five pairs of feet and one new president");
}
