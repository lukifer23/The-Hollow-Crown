#include "pilot.h"
#include "conversations.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

// An evening in. Through the bookcase, a fire, a chair, a jigsaw, some cards,
// and a game of apples against a cat.
static void says(int site, const char *has, const char *frame) {
    assert(nearest(&g) == site);
    press(A);
    if (g.page != TALK || !strstr(g.msg, has))
        fprintf(stderr, "%s, page %d, says: %s\n", sites[site].name, g.page, g.msg);
    assert(g.page == TALK && g.dialog == site && strstr(g.msg, has) && strlen(g.msg) <= 157);
    if (frame)
        pauseSteps(40), mark(frame);
    press(A);
    assert(g.page == PLAY && valid(&g.p));
}
static void tapTo(int *at, int want, int wide) {
    while (*at / wide != want / wide)
        press(*at / wide < want / wide ? DOWN : UP);
    while (*at % wide != want % wide)
        press(*at % wide < want % wide ? RIGHT : LEFT);
}
static void doJigsaw(bool first) {
    TableTop *t = &g.table;
    for (int i = 0; i < JIGSAW_PIECES; i++) {
        if (t->order[i] == i)
            continue;
        int from = i;
        while (t->order[from] != i)
            from++;
        tapTo(&t->spot, from, JIGSAW_SIDE);
        press(A);
        assert(t->held == from);
        if (first && t->homes > 6)
            mark("jigsaw"), first = false;
        tapTo(&t->spot, i, JIGSAW_SIDE);
        press(A);
        assert(t->held < 0 && t->order[i] == i);
    }
    assert(t->finished && t->homes == JIGSAW_PIECES);
}
static void doPairs(void) { // Peeking, which is allowed in a test
    TableTop *t = &g.table;
    int wide = t->cards == FEW_CARDS ? 4 : 5;
    for (int i = 0; i < t->cards; i++)
        for (int j = i + 1; j < t->cards; j++)
            if (t->card[i] == t->card[j]) {
                tapTo(&t->spot, i, wide), press(A);
                tapTo(&t->spot, j, wide), press(A);
                assert(t->faceUp[i] && t->faceUp[j] && t->first < 0);
            }
    assert(t->finished && t->found == t->cards && t->turns == t->cards / 2);
}
static int sensible(const TableTop *t, int who) { // Win, or stop a win, or else near the middle
    static const int middle[] = {3, 2, 4, 1, 5, 0, 6};
    for (int pass = 0; pass < 2; pass++)
        for (int x = 0; x < APPLES_WIDE; x++) {
            signed char c[APPLES_WIDE * APPLES_HIGH];
            memcpy(c, t->crate, sizeof c);
            int y = crateTop(c, x), as = pass ? YOURS + THEIRS - who : who;
            if (y == APPLES_HIGH)
                continue;
            c[y * APPLES_WIDE + x] = as;
            if (rowOfFour(c, as, NULL))
                return x;
        }
    for (int i = 0; i < APPLES_WIDE; i++)
        if (crateTop(t->crate, middle[i]) < APPLES_HIGH)
            return middle[i];
    return 0;
}
static void beatHim(void) {
    TableTop *t = &g.table;
    for (int games = 0; games < 20 && !(g.p.games & BEATEN); games++) {
        while (!t->finished) {
            if (t->turn == YOURS && !t->fall) {
                int want = sensible(t, YOURS);
                while (t->column != want)
                    press(t->column < want ? RIGHT : LEFT);
                press(A);
                if (t->line == 5)
                    mark("apples");
            } else
                pauseSteps(1);
        }
        if (!(g.p.games & BEATEN))
            press(A);
    }
    assert(g.p.games & BEATEN && t->over == YOURS);
}
void snugWalk(void) {
    assert(g.p.area == HOME && g.p.flags & DEED && !g.p.snug && !g.p.games && sideOpen(&g.p, SIDE_SNUG));
    // The red book is still the second door. The fire is the destination.
    Game reading = g;
    followSide(&reading, SIDE_SNUG, false);
    assert(spotPin(&reading) == SNUG_FIRE && goal(&reading)->site == BIG_DOOR);
    interact(&reading, BIG_DOOR);
    assert(reading.p.area == BIG_ROOM && goal(&reading)->site == SNUG_DOOR);
    interact(&reading, SNUG_DOOR);
    assert(reading.p.area == SNUG && goal(&reading)->site == SNUG_FIRE);
    strollTo(BIG_DOOR);
    use(BIG_DOOR);
    strollTo(SNUG_DOOR);
    look(0, -7, .05f);
    mark("redBook");
    press(A);
    assert(g.p.area == SNUG && g.p.snug == SAW_SNUG && sideSite(&g.p, SIDE_SNUG) == SNUG_FIRE);
    pauseSteps(20);
    strollTo(SNUG_FIRE);
    assert(snugCaller(&g.p) < 0);
    says(SNUG_FIRE, "Three logs", NULL);
    says(SNUG_FIRE, "blow on it", "kindling");
    says(SNUG_FIRE, "up it goes", NULL);
    assert(g.p.snug & FIRE_LIT && g.p.snug & LIT_ONCE && snugCaller(&g.p) >= 0 && sideSite(&g.p, SIDE_SNUG) == SNUG_TABLE);
    go(0, -1.2f);
    look(0, 4, .12f);
    pauseSteps(20);
    mark("theSnug");
    strollTo(SNUG_GUEST);
    says(SNUG_GUEST, "", "somebodysRound");
    says(SNUG_GUEST, "", NULL);
    strollTo(SNUG_FIRE);
    int hue = sparkColor(&g.p);
    says(SNUG_FIRE, "FWOOF", "colorOfFire");
    says(SNUG_FIRE, "toast", NULL);
    assert(sparkColor(&g.p) != hue);
    strollTo(SNUG_CHAIR);
    says(SNUG_CHAIR, "restored", "feetUp");
    strollTo(SNUG_TABLE);
    press(A);
    assert(g.page == TABLE_GAMES && g.table.at == TABLE_MENU);
    pauseSteps(10);
    mark("roundTable");
    press(A);
    assert(g.table.at == TABLE_PICTURES && jigsawKnown(&g.p, 0));
    pauseSteps(10);
    mark("whichPicture");
    press(A);
    assert(g.table.at == TABLE_JIGSAW);
    int xp = g.p.xp;
    doJigsaw(true);
    pauseSteps(10);
    mark("allHome");
    assert(pictureHung(&g.p, 0) && picturesHung(&g.p) == 1 && g.p.xp == xp + 10);
    press(B), press(B);
    press(DOWN), press(A);
    assert(g.table.at == TABLE_PAIRS && g.table.cards == FEW_CARDS);
    doPairs();
    pauseSteps(10);
    mark("pairs");
    press(A); // Deal again, and turn over two that don't match
    TableTop *t = &g.table;
    int other = 1;
    while (t->card[other] == t->card[0])
        other++;
    tapTo(&t->spot, 0, 4), press(A), tapTo(&t->spot, other, 4), press(A);
    assert(t->second == other);
    pauseSteps(80);
    assert(t->first < 0 && t->second < 0 && !t->faceUp[0] && !t->faceUp[other]);
    press(B);
    assert(g.row == MENU_PAIRS);
    press(DOWN), press(DOWN), press(A);
    assert(g.table.at == TABLE_PLAYERS && g.row == CLAUDE_PLAYS);
    press(A);
    beatHim();
    mark("fourInARow");
    press(B), press(B), press(B);
    assert(g.page == PLAY && g.p.area == SNUG);
    strollTo(SNUG_BOOK);
    press(A);
    assert(g.page == SWATCHES);
    press(RIGHT);                    // A berry red front door
    press(DOWN), press(DOWN), press(RIGHT), press(RIGHT); // Duck-egg walls
    press(DOWN), press(LEFT), press(DOWN), press(RIGHT), press(RIGHT);
    pauseSteps(10);
    mark("bookOfColors");
    press(B);
    assert(g.page == PLAY && snugColor(&g.p, FRONT_DOOR) == 1 && snugColor(&g.p, SNUG_PAPER) == 2 && snugColor(&g.p, SNUG_CURTAINS) == SNUG_COLORS - 1 && snugColor(&g.p, SNUG_CHAIRS) == 2);
    Save kept = safeProfile(&g), back;
    assert(valid(&kept) && writeSave(g.slot, &kept) && load(g.slot, &back) == SLOT_READY && back.snug == g.p.snug && back.games == g.p.games && back.area == SNUG);
    strollTo(SNUG_OUT);
    use(SNUG_OUT);
    assert(g.p.area == BIG_ROOM);
    go(0, .3f);
    go(-5.6f, -4.2f);
    use(BIG_OUT);
    go(1.2f, 3);
    go(0, 0);
    go(0, -2.4f);
    use(LEAVE);
    assert(g.p.area == FIELD);
    go(15.4f, -16.4f);
    assert(wind(17, -9) && wind(15.6f, -3));
    look(11, -9, -.1f);
    pauseSteps(20);
    mark("smokeFromTheTower");
    puts("PASS a fire, a jigsaw, a hand of pairs and a cat beaten at apples");
}

// Ordinary controls, after all the adventures. Change out of road
// clothes, light a first fire, sleep, use the souvenir, then Continue.
void lampsAtHome(void) {
    int xp = g.p.xp, gold = g.p.gold;
    unsigned terms = g.p.palace;
    assert(g.p.area == FIELD && (terms & WATCHED_FIRE) && (terms & DAWN_PLATE));
    assert(!(g.p.snug & LIT_ONCE));
    assert(g.p.outfit == STAR_CAPE && g.p.sunrises == 21);
    int coat = WAYFARER;
    press(SELECT);
    press(LEFT);
    press(LEFT);
    assert(g.page == BOOK && g.bookTab == OUTFITS && canWear(&g.p, coat));
    for (int i = 0; g.row != outfitRow(coat) && i <= noutfits; i++)
        press(DOWN);
    press(A);
    press(B);
    assert(g.page == PLAY && g.p.outfit == coat);
    twoOldMarks();
    findCottage("lateHome");
    for (int morning = 0; morning <= 1; morning++) {
        strollTo(BIG_DOOR);
        use(BIG_DOOR);
        strollTo(SNUG_DOOR);
        use(SNUG_DOOR);
        assert(g.p.area == SNUG && snugCaller(&g.p) < 0);
        go(0, .1f);
        look(0, 4, .08f);
        pauseSteps(22);
        if (!morning)
            mark("mantelLamp");
        strollTo(SNUG_FIRE);
        if (morning)
            says(SNUG_FIRE, "watch lamp", "aLongWick");
        else {
            says(SNUG_FIRE, "Three logs", NULL);
            says(SNUG_FIRE, "blow on it", NULL);
        }
        says(SNUG_FIRE, "up it goes", NULL);
        assert(g.p.snug & FIRE_LIT);
        if (morning)
            break;
        strollTo(SNUG_OUT);
        use(SNUG_OUT);
        go(0, .3f);
        go(-5.6f, -4.2f);
        use(BIG_OUT);
        strollTo(BED);
        use(BED);
        for (int i = 0; i < 400 && g.page != PLAY; i++)
            cmd((Cmd){.hit = i % 40 == 39 ? A : 0});
        assert(g.page == PLAY && g.p.area == HOME && !(g.p.snug & FIRE_LIT));
    }
    resumeTrip();
    assert(g.p.area == SNUG && (g.p.snug & FIRE_LIT) && g.p.outfit == coat);
    assert(g.p.sunrises == 22 && roostGuest(&g.p) == KIND_RUSTY);
    strollTo(SNUG_GUEST);
    int k = snugCaller(&g.p);
    if (callerSite(k) == SMITH && (g.p.parcels & TRADE_SENT))
        says(SNUG_GUEST, "gold ships", NULL);
    says(SNUG_GUEST, "", "afterTheWatch");
    assert(k >= 0 && g.snug.recognized == (1u << k));
    says(SNUG_GUEST, "", NULL);
    assert(g.snug.remark[k] == 1 && g.p.palace == terms && g.p.xp == xp && g.p.gold == gold);
    puts("PASS after the last letter, a change of coat, a night at home and the watch lamp");
}

static Game t;
static void everyWord(void) {
    t = (Game){.p = beenEverywhere()};
    t.p.area = SNUG, t.p.x = t.p.z = 0;
    for (int day = 0; day < 2 * SNUG_CALLERS; day++) {
        t.p.sunrises = day;
        t.p.snug = SAW_SNUG | LIT_ONCE;
        for (int site = SNUG_FIRE; site <= SNUG_CHAIR; site++)
            for (int i = 0; i < 24; i++) {
                const char *line = snugVisit(&t, site);
                if (strlen(line) > 157)
                    fprintf(stderr, "%zu: %s\n", strlen(line), line);
                assert(line && strlen(line) <= 157 && valid(&t.p));
            }
        assert(snugOpen(&t.p, SNUG_GUEST) && snugCaller(&t.p) == day % SNUG_CALLERS);
        for (int i = 0; i < 3; i++) {
            const char *line = snugVisit(&t, SNUG_GUEST);
            if (strlen(line) > 157)
                fprintf(stderr, "%zu: %s\n", strlen(line), line);
            assert(strlen(line) <= 157);
        }
    }
    // Out by morning. What color it burns is still up to you
    int hue = sparkColor(&t.p);
    t.p.clock = DAY_TICKS - 10;
    passTime(&t.p, 20);
    assert(!(t.p.snug & FIRE_LIT) && t.p.snug & LIT_ONCE && sparkColor(&t.p) == hue && !snugOpen(&t.p, SNUG_GUEST));
}
static void anyColor(void) {
    Save p = beenEverywhere(), q;
    p.area = HOME, p.x = p.z = 0;
    p.snug = SAW_SNUG;
    for (int k = 0; k < SNUG_CHOICES; k++)
        for (int c = 0; c < 8; c++) {
            p.snug = SAW_SNUG | (unsigned)c << (CHOICES + 3 * k);
            assert(valid(&p) == (c < SNUG_COLORS));
            if (c < SNUG_COLORS)
                assert(*choiceColors[k][c] && writeSave(0, &p) && load(0, &q) == SLOT_READY && q.snug == p.snug);
        }
    p.snug = SNUG_BITS & ~(0x7fffu << CHOICES), p.games = GAMES_BITS;
    assert(valid(&p) && writeSave(0, &p) && load(0, &q) == SLOT_READY && q.games == GAMES_BITS && picturesHung(&q) == JIGSAWS);
    p.snug = 0;
    assert(!valid(&p)); // Pictures on the wall of a room you've never been in
    // Changing just the room number used to let a deed holder light
    // the fire before opening the bookcase, leaving no valid next save.
    p.games = 0;
    p.area = BIG_ROOM;
    assert(valid(&p));
    p.area = SNUG;
    assert(!validSnug(&p) && !valid(&p) && !writeSave(0, &p));
    p.snug = SAW_SNUG;
    assert(valid(&p) && writeSave(0, &p) && load(0, &q) == SLOT_READY && q.area == SNUG);
    p.flags &= ~DEED;
    assert(!valid(&p));
}
static void pressTable(unsigned key) {
    gamesInput(&t, key);
    t.notice = 0;
}
static void everyPicture(void) {
    t = (Game){.p = beenEverywhere()};
    t.p.area = SNUG, t.p.x = t.p.z = 0, t.p.snug = SAW_SNUG, t.p.games = 0;
    // The smallest thing that earns each of the older ones
    t.p.breakfast = 1, t.p.petals = 1, t.p.lamps = 1, t.p.borrowers = 1, t.p.sail = 1, t.p.tracks = 1;
    t.p.amber |= MET_IRIS, t.p.listener |= WHITE_SKETCH;
    for (int k = 0; k < JIGSAWS; k++)
        for (int j = 0; j < k; j++)
            assert(jigsaws[k].plate != jigsaws[j].plate);
    if (jigsawsKnown(&t.p) != JIGSAWS)
        for (int k = 0; k < JIGSAWS; k++)
            if (!jigsawKnown(&t.p, k))
                fprintf(stderr, "never earned: %s\n", jigsaws[k].name);
    assert(jigsawsKnown(&t.p) == JIGSAWS); // All of them can be had
    Save early = {.hp = 100, .flags = DEED};
    assert(jigsawKnown(&early, 0)); // And there's always one
    for (int round = 0; round < 40; round++) {
        t.tick += 977;
        openGames(&t);
        pressTable(A);
        int k = round % JIGSAWS;
        t.row = k;
        pressTable(A);
        assert(t.table.at == TABLE_JIGSAW && t.table.picture == k && t.table.homes <= 2);
        unsigned seen = 0;
        for (int i = 0; i < JIGSAW_PIECES; i++)
            seen |= 1u << t.table.order[i];
        assert(seen == 0xffff);
        if (round % 5 == 4) { // Get up in the middle. Nothing's lost, and nothing's won
            unsigned was = t.p.games;
            pressTable(A);
            pressTable(START);
            assert(t.page == PLAY && t.p.games == was);
            continue;
        }
        for (int i = 0; i < JIGSAW_PIECES; i++)
            if (t.table.order[i] != i) {
                int from = i;
                while (t.table.order[from] != i)
                    from++;
                t.table.spot = from, pressTable(A);
                t.table.spot = i, pressTable(A);
            }
        assert(t.table.finished && pictureHung(&t.p, k) && validSnug(&t.p));
    }
    assert(sideDone(&(Save){.snug = LIT_ONCE, .games = 7}, SIDE_SNUG) && !sideDone(&(Save){.snug = LIT_ONCE, .games = 3}, SIDE_SNUG) && !sideDone(&(Save){.games = 7}, SIDE_SNUG));
}
// Whoever plays sensibly beats the cat, usually gets the better of nobody else, and always gets to the end
static void everyApple(void) {
    enum { GAMES = 60 };
    int won[APPLE_PLAYERS] = {0}, lost[APPLE_PLAYERS] = {0};
    clock_t longest = 0;
    for (int who = 0; who < APPLE_PLAYERS; who++)
        for (int n = 0; n < GAMES; n++) {
            t.tick += 613;
            openGames(&t);
            t.table.at = TABLE_PLAYERS;
            t.row = who;
            pressTable(A);
            TableTop *b = &t.table;
            for (int i = 0; i < 9000 && !b->finished; i++) {
                if (b->turn == YOURS && !b->fall) {
                    b->column = sensible(b, YOURS);
                    pressTable(A);
                } else {
                    clock_t at = clock();
                    pressTable(0);
                    clock_t took = clock() - at;
                    longest = took > longest ? took : longest;
                }
                int yours = 0, theirs = 0;
                for (int k = 0; k < APPLES_WIDE * APPLES_HIGH; k++) {
                    yours += b->crate[k] == YOURS, theirs += b->crate[k] == THEIRS;
                    assert(!b->crate[k] || k < APPLES_WIDE || b->crate[k - APPLES_WIDE]); // Nothing floats
                }
                assert(yours == theirs || yours == theirs + 1);
            }
            assert(b->finished && b->over);
            won[who] += b->over == YOURS, lost[who] += b->over == THEIRS;
        }
    fprintf(stderr, "Apples, of %d: the cat loses %d, Pip loses %d, Velvet loses %d. The longest anybody thought was %.2f ms\n", GAMES, won[0], won[1], won[2], 1000. * longest / CLOCKS_PER_SEC);
    assert(won[CLAUDE_PLAYS] > GAMES * 9 / 10);
    assert(won[PIP_PLAYS] > GAMES / 5);
    assert(won[VELVET_PLAYS] >= 3); // Nobody's unbeatable
    assert(lost[VELVET_PLAYS] > lost[PIP_PLAYS] || won[VELVET_PLAYS] < won[PIP_PLAYS]);
}
// Somebody may have saved, on foot or on Barley, exactly where the tower is now
static void outOfTheWay(void) {
    int moved = 0;
    for (float x = 7.6f; x < 14; x += .23f)
        for (float z = -9; z < -7; z += .23f)
            for (int riding = 0; riding < 2; riding++) {
                Save p = {.hp = 100, .area = FIELD, .x = x, .z = z, .gold = 9, .riding = riding, .sunhart = riding ? MET_AMA | FED_ROWAN | COURIER : 0, .apples = riding ? 7 : 0};
                assert(recoverPosition(&p) && valid(&p) && p.gold == 9 && p.area == FIELD);
                float d = dist(p.x - x, p.z - z);
                assert(!solid(FIELD, p.x, p.z, .31f) && d < 5);
                Point next, from = {p.x, p.z}, bell = {0, -4};
                assert(walkableLine(FIELD, from, bell, .32f) || nextStep(FIELD, from, bell, .32f, &next));
                moved += d > .01f;
            }
    assert(moved > 200);
}
// A caller, a fire and the next caller each have their own place.
static void firstWords(void) {
    t = (Game){.p = beenEverywhere()};
    t.p.area = SNUG;
    t.p.x = t.p.z = 0;
    t.p.snug = SAW_SNUG | FIRE_LIT | LIT_ONCE;
    t.p.sunrises = 0;
    assert(callerSite(snugCaller(&t.p)) == KEEPER);
    const char *first = snugVisit(&t, SNUG_GUEST);
    const char *color = snugVisit(&t, SNUG_FIRE);
    const char *second = snugVisit(&t, SNUG_GUEST);
    t.p.sunrises = 2;
    t.p.parcels |= TRADE_SENT;
    assert(callerSite(snugCaller(&t.p)) == SMITH);
    const char *glass = snugVisit(&t, SNUG_GUEST);
    const char *toast = snugVisit(&t, SNUG_FIRE);
    const char *brick = snugVisit(&t, SNUG_GUEST);
    assert(strstr(first, "chimney") && strstr(color, "FWOOF") && strstr(second, "gran"));
    assert(strstr(glass, "gold ships") && strstr(toast, "toast") && strstr(brick, "one brick"));
    t.p.sunrises = 1;
    assert(strstr(snugVisit(&t, SNUG_GUEST), "I look after"));
    t.p.sunrises = 0;
    assert(strstr(snugVisit(&t, SNUG_GUEST), "bell does"));
    puts("PASS sparks, toast and three callers keep their own turns");
}

static void carriedHome(void) {
    for (int lamp = 0; lamp < 2; lamp++) {
        t = (Game){.p = beenEverywhere()};
        t.p.area = SNUG;
        t.p.x = t.p.z = 0;
        t.p.palace = PLATE_STEP | (lamp ? WATCHED_FIRE : STREET_FIRES);
        t.p.snug = SAW_SNUG;
        int xp = t.p.xp, gold = t.p.gold;
        assert(strstr(snugVisit(&t, SNUG_FIRE), "Three logs"));
        assert(strstr(snugVisit(&t, SNUG_FIRE), "dry twigs"));
        assert(strstr(snugVisit(&t, SNUG_FIRE), "up it goes"));
        snugMorning(&t.p);
        const char *kindling = snugVisit(&t, SNUG_FIRE);
        assert(strstr(kindling, lamp ? "watch lamp" : "brick from Ashbank"));
        assert(t.snug.laid == 2 && snugCaller(&t.p) < 0);
        assert(strstr(snugVisit(&t, SNUG_FIRE), "up it goes"));
        t.p.parcels |= TRADE_SENT;
        for (int day = 0; day < SNUG_CALLERS; day++) {
            t.p.sunrises = day;
            assert(snugCaller(&t.p) == day);
            Site who = liveSite(&t, SNUG_GUEST);
            t.dialog = SNUG_GUEST;
            assert(!strcmp(talkHeading(&t), sites[callerSite(day)].name));
            assert(who.area == SNUG && who.x == sites[SNUG_GUEST].x && who.z == sites[SNUG_GUEST].z);
            if (callerSite(day) == SMITH)
                assert(strstr(snugVisit(&t, SNUG_GUEST), "gold ships"));
            const char *road = snugVisit(&t, SNUG_GUEST);
            assert(road && *road && strlen(road) <= 157 && !t.snug.remark[day]);
            assert(t.snug.recognized == (1u << (day + 1)) - 1);
            for (int i = 0; i < 4; i++) {
                const char *own = snugVisit(&t, SNUG_GUEST);
                assert(own && strcmp(road, own) && t.snug.remark[day] == (i + 1) % 3);
            }
        }
        assert(t.p.xp == xp && t.p.gold == gold);
    }
    puts("PASS both parcels, first lighting and rekindling, six neighbors, glass and twelve memories");
}

void firesideChecks(void) {
    firstWords();
    carriedHome();
    everyWord();
    anyColor();
    everyPicture();
    everyApple();
    outOfTheWay();
    puts("PASS the Snug: a fire that lasts till morning, sixteen jigsaws, and apples to the end");
}
