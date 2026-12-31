#include "pilot.h"
#include "conversations.h"

static void goToWagon(void) {
    go(-4, -22.7f);
    go(-9, -22.6f);
    look(-10, -18.6f, .053f);
    use(AMBER_WAGON);
    assert(g.page == WAYBILL && !g.deskBook.copy);
}

static void agreeTo(int review) {
    assert(g.page == WAYBILL && g.deskBook.review == review && !g.deskBook.agree);
    press(RIGHT);
    press(A);
}

static void newLine(int k, const char *offer) {
    int gold = g.p.gold;
    press(X);
    assert(g.deskBook.review == BACK_RUN && g.p.partnership == k - 1);
    press(A);
    assert(!g.deskBook.review && g.p.partnership == k - 1 && g.p.gold == gold);
    press(X);
    mark(offer);
    agreeTo(BACK_RUN);
    assert(!g.deskBook.review && g.p.partnership == k && g.p.gold == gold - runs[k - 1].cost);
}

static void dayAtRiver(void) {
    go(-4, -22.7f);
    go(4, -18);
    use(HERB1);
    go(0, -8);
    go(0, 19);
    visitReader(SHEPHERD, NULL);
    use(SHEPHERD);
    assert(g.p.gold == 10);
    hikeTo(-6, 23);
    landFish();
    pauseSteps(245);
    recordLap(2);
    landFish();
    recordLap(0);
    assert(g.p.fish == 2);
    hikeTo(-13, 37);
    use(GLASS1);
    hikeTo(16, 52);
    use(GLASS2);
    hikeTo(13, 16);
    use(HIVE2);
    assert(g.p.glass == 2 && g.p.honey == 1);
    hikeTo(5, -9);
    use(TRADER);
    assert(g.page == SHOP && g.shop == SELL);
    press(DOWN);
    press(DOWN);
    press(A);
    press(DOWN);
    press(A);
    press(A);
    assert(!g.p.glass && !g.p.honey && g.p.gold == 24);
    press(B);
    go(0, -10);
    go(0, -18);
}

static void byCart(int i) {
    press(LEFT);
    assert(g.deskBook.tab == COACHES && openForBusiness(&g.p, i));
    for (int j = 0; j < i; j++)
        press(DOWN);
    press(A);
    agreeTo(OUTBOUND);
    assert(g.page == PLAY && nearbySign(&g) == coachStop(i));
}

static void delivery(int i, int choice) {
    assert(g.page == PLAY && !delivered(&g.p, i));
    int before = g.p.gold;
    const Request *order = &runs[i].request[choice - 1];
    int amount = stock(&g.p, order->cargo.item);
    press(A);
    assert(g.page == SIGNPOST);
    press(Y);
    assert(g.page == WAYBILL && g.deskBook.review == HOMEWARD);
    press(X);
    if (i == 0)
        mark("fishOrder");
    press(X);
    if (i == 0)
        mark("ropesInstead");
    if (choice == 1)
        press(X);
    agreeTo(choice == 1 ? LOAD_MEAL : LOAD_TOOLS);
    assert(delivered(&g.p, i) == choice && g.p.gold == before + order->price &&
           stock(&g.p, order->cargo.item) == amount - order->cargo.count);
    press(B);
    assert(g.page == SIGNPOST);
    press(B);
    resumeTrip();
    assert(delivered(&g.p, i) == choice);
    press(A);
    press(Y);
    press(X);
    assert(g.deskBook.review == HOMEWARD && g.p.gold == before + order->price);
    agreeTo(HOMEWARD);
    assert(g.page == PLAY && nearest(&g) == AMBER_WAGON);
}

static void dayOfTrade(void) {
    // Visit Marn to wait for dawn. The skip is free of caravan income.
    visitReader(INNKEEPER, NULL);
    greetReader(INNKEEPER, NULL);
    int till = g.p.till, morning = g.p.sunrises;
    press(Y);
    assert(g.page == PLAY && g.p.sunrises == morning + 1 &&
           g.p.till - till <= freightRate(&g.p, 2));
    hikeTo(-13, 37);
    use(GLASS1);
    hikeTo(-15, 47);
    use(CHEST);
    assert(g.p.gold == 12 && g.p.tea >= 2);
    hikeTo(16, 52);
    use(GLASS2);
    assert(g.p.glass == 2);
    hikeTo(5, -9);
    use(TRADER);
    assert(g.page == SHOP && g.shop == BUY);
    press(RIGHT);
    assert(g.shop == SELL);
    press(UP);
    press(A);
    press(A);
    press(B);
    assert(g.p.gold == 20);
    hikeTo(80, -64);
    go(80, -63.7f);
    inspectMark(GOLDEN_MILL, "windmillCrew");
    assert(lineVisited(&g.p, 1));
    hikeTo(152, 46);
    inspectMark(SPLIT_MILL, "journeyman");
    assert(lineVisited(&g.p, 2));
    // Chart future trade lines the day before they are funded.
    hikeTo(400, -38);
    inspectMark(WATCH_SEAL, "lastWatchTrade");
    hikeTo(80, -68);
    go(runs[1].stop.x, runs[1].stop.z);
    look(signs[coachStop(1)].x, signs[coachStop(1)].z, -.05f);
    mark("gannetPost");
    delivery(1, 2);
    assert(g.p.gold == 44 && !g.p.glass && freightRate(&g.p, 2) == 7);
    printf("Savings %d / %d\n", g.p.till, DAY_TICKS);
    use(AMBER_WAGON);
    till = g.p.till;
    assert(till >= DAY_TICKS);
    mark("onTheRoad");
    press(A);
    assert(g.p.till == till % DAY_TICKS && g.p.gold == 44 + till / DAY_TICKS);
    int gold = g.p.gold;
    mark("ourShare");
    press(A);
    assert(g.p.gold == gold);
    press(B);
    resumeTrip();
    use(AMBER_WAGON);
    press(A);
    assert(g.p.gold == gold);
    newLine(3, "ropeShop");
    press(RIGHT);
    mark("threeSuppliers");
    press(LEFT);
    byCart(2);
    assert(!g.p.glass);
    press(A);
    press(Y);
    mark("millRunner");
    agreeTo(HOMEWARD);
    assert(g.page == PLAY && g.p.gold == gold - 42 && !delivered(&g.p, 2));
    go(-6.4f, -25.35f);
    look(-10, -19, .074f);
    pauseSteps(161);
    mark("storefront");
    resumeTrip();
    assert(g.p.partnership == 3);
    puts(
        "PASS Dawn, future destinations by foot, bonus pay, one withdrawal, mill trade and return");
}

void merchantWalk(void) {
    amberWalk(false);
    assert((g.p.dispatch & EARLY_HOBB) && (g.p.dispatch & FIRST_WEIGHHOUSE));
    go(-4, -18);
    goToWagon();
    mark("emptyBooks");
    press(X);
    agreeTo(BACK_RUN);
    assert(!g.p.gold && !g.p.partnership && g.notice);
    press(B);
    press(B);
    dayAtRiver();
    goToWagon();
    newLine(1, "firstRun");
    press(B);
    resumeTrip();
    look(-10, -19, .012f);
    mark("ironTyres");
    use(AMBER_WAGON);
    byCart(0);
    mark("threeWoods");
    delivery(0, 1);
    use(AMBER_WAGON);
    assert(unitCost(&g.p, 0) == 5 && !g.p.fish && g.p.gold == 24);
    newLine(2, "awning");
    press(B);
    resumeTrip();
    readAccount(WAGON_TRADE, "secondTeam");
    go(-6.22f, -25.18f);
    look(-10, -19, .09f);
    pauseSteps(161);
    mark("ourStall");
    press(SELECT);
    press(RIGHT);
    press(SHOT);
    assert(g.page == WAYBILL && g.deskBook.copy);
    mark("travelBook");
    press(RIGHT);
    press(A);
    assert(!g.deskBook.review);
    press(B);
    assert(g.page == BOOK && g.bookTab == PACK);
    press(B);
    resumeTrip();
    dayOfTrade();
    puts("PASS A river livelihood, wagon repaired, first pantry commission and second investment");
}

static void questionOnRoad(int who, const char *topic, const char *picture) {
    assert(goal(&g)->site == who);
    seek(who, NULL);
    greetReader(who, NULL);
    askReader(topic, picture);
    press(B);
    if (g.page == TALK)
        press(B);
    assert(g.page == PLAY && valid(&g.p));
}

// Check both orders of helping Penny and investing. Work on copies so
// the traveling character keeps the original route, money and decisions.
static void caravanPages(bool slept) {
    static Game copy;
    copy = g;
    assert(!g.p.partnership && slept == !!(g.p.dispatch & PENNY_REST));
    for (int k = 0; k <= RUNS; ++k) {
        copy.p.partnership = k;
        assert(valid(&copy.p));
        const char *entry = questStory(&copy, Q_AMBER);
        assert(!!strstr(entry, "basket") == slept && !strstr(entry, "mean to open"));
        assert(!!strstr(entry, "partner") == !!k);
        int cards = 0;
        for (int i = 0; i < recapCount(&copy.p); i++) {
            StoryCard page = storyCard(&copy.p, i);
            if (page.quest != Q_AMBER)
                continue;
            cards++;
            assert(!!strstr(page.memory, "Six Feet Trading") == (k == RUNS));
            assert(!!strstr(page.question, "next trip") == !!k);
            if (slept && !k)
                assert(strstr(page.memory, "hum"));
        }
        assert(cards == 1 && completed(&copy.p, Q_AMBER));
    }
}
void basketWalk(void) {
    caravanPages(false);
    int before = g.p.gold, xp = g.p.xp;
    assert((g.p.amber & AMBER_RETURN) && !basketKnown(&g.p));
    press(SELECT);
    press(SPRINT);
    assert(g.page == CONTENTS && g.index.leads);
    for (int i = 0; i < QUEST_COUNT && g.index.ids[g.index.cursor] != Q_BASKET; i++)
        press(UP);
    assert(g.index.ids[g.index.cursor] == Q_BASKET);
    mark("bedNotice");
    press(X);
    assert(g.page == PLAY && g.p.tracked == Q_BASKET && !basketKnown(&g.p));
    questionOnRoad(IRIS_WAIN, "sleep on", "aCoilOfFlax");
    assert(needsWool(&g.p));
    assert(!strcmp(hintFor(&g, Q_AMBER), basketChapter(&g.p)->hint));
    resumeTrip();
    press(SELECT);
    assert(g.page == BOOK && g.row == Q_BASKET);
    mark("sixFeet");
    press(B);
    questionOnRoad(SHEPHERD, "short wool", "lenNest");
    assert(spareWool(&g.p) && !needsWool(&g.p));
    assert(!strcmp(hintFor(&g, Q_AMBER), basketChapter(&g.p)->hint));
    resumeTrip();
    questionOnRoad(IRIS_WAIN, "Len sent", "irisWool");
    assert(linedBasket(&g.p) && !completed(&g.p, Q_BASKET));
    assert(!strcmp(hintFor(&g, Q_AMBER), basketChapter(&g.p)->hint));
    resumeTrip();
    seek(PENNY, NULL);
    press(A);
    assert(g.dialog == PENNY && g.page == TALK && strstr(g.msg, "lantern"));
    pauseSteps(94);
    mark("sweetDreams");
    press(B);
    resumeTrip();
    use(PENNY);
    assert(completed(&g.p, Q_BASKET) && g.p.gold == before && g.p.xp == xp);
    caravanPages(true);
    puts("PASS A bed for six feet, family notice, R1 at moving Len, lined basket and lamp");
}

static void pickRun(int morning) {
    hikeTo(4, -18);
    use(HERB1);
    hikeTo(-6, -4);
    use(HERB2);
    if (morning < 3) {
        hikeTo(-16, -8);
        use(HIVE1);
    }
    hikeTo(-14, 17);
    use(HERB3);
    hikeTo(-13, 37);
    use(GLASS1);
    if (morning > 1) {
        hikeTo(-4, 56);
        use(HERB4);
    }
    hikeTo(16, 52);
    use(GLASS2);
    if (morning < 3) {
        hikeTo(13, 16);
        use(HIVE2);
    }
}

static void dawnAtHome(void) {
    int before = g.p.sunrises;
    go(-1.5f, 1.62f);
    use(BED);
    assert(g.p.sunrises == before + 1 && !g.p.picked && !g.p.harvest);
    go(0, 0);
    go(0, -3);
    use(LEAVE);
}

static void ship(int job) {
    use(AMBER_WAGON);
    byCart(job);
    delivery(job, 2);
}

// The five crews can be supplied from a normal traveler's own pack. This
// is also the continuation of the published 0.70a Odyssey save fixture.
void companyWalk(void) {
    assert(g.p.gold == 146 && g.p.tea == 4 && !g.p.partnership && !g.p.honey && !g.p.glass);
    dawnAtHome();
    pickRun(1);
    assert(g.p.herbs == 3 && g.p.honey == 2 && g.p.glass == 2);
    hikeTo(5, -9);
    use(TRADER);
    assert(g.page == SHOP && g.shop == BUY);
    press(RIGHT);
    press(UP);
    press(A);
    press(A);
    press(B);
    assert(g.p.gold == 154 && g.p.tea == 2);
    hikeTo(-9, -23);
    go(-9, -22.65f);
    use(AMBER_WAGON);
    newLine(1, "lateTyres");
    byCart(0);
    delivery(0, 2);
    use(AMBER_WAGON);
    newLine(2, "marketCloth");
    byCart(1);
    delivery(1, 2);
    use(AMBER_WAGON);
    newLine(3, "shopRoof");
    newLine(4, "twoTeams");
    assert(g.p.gold == 44 && !g.p.glass && !g.p.herbs && freightRate(&g.p, 4) == 18);
    press(LEFT);
    for (int i = 0; i < 3; i++)
        press(DOWN);
    assert(!lineVisited(&g.p, 3));
    press(A);
    assert(g.page == WAYBILL && !g.deskBook.review && g.notice);
    mark("visitGateFirst");
    press(B);
    go(-6.44f, -25.3f);
    look(-10, -19, .056f);
    pauseSteps(178);
    mark("uphillAndDown");
    hikeTo(400, -38);
    inspectMark(WATCH_SEAL, "arriveAsTraders");
    assert(openForBusiness(&g.p, 3));
    hikeTo(262, 12);
    go(runs[3].stop.x, runs[3].stop.z);
    press(A);
    press(Y);
    agreeTo(HOMEWARD);
    assert(g.page == PLAY && nearest(&g) == AMBER_WAGON);
    findCottage("seekSupplies");
    dawnAtHome();
    pickRun(2);
    hikeTo(-9, -23);
    go(-9, -22.65f);
    ship(2);
    assert(g.p.gold == 67 && !g.p.honey && g.p.herbs == 4 && g.p.glass == 2);
    shareFind(IRIS_WAIN, "two teams", "aMapStain");
    findCottage("herbsHome");
    dawnAtHome();
    pickRun(3);
    assert(g.p.herbs == 8 && g.p.glass == 4);
    hikeTo(-11, 0);
    use(DOOR);
    go(0, 1.6f);
    use(HEARTH);
    for (int i = 0; i < 4; i++)
        press(A);
    assert(g.p.tea == 6 && !g.p.herbs);
    press(B);
    go(0, -3);
    use(RETURN);
    hikeTo(-9, -23);
    go(-9, -22.65f);
    ship(3);
    assert(g.p.gold == 107 && !g.p.glass);
    use(AMBER_WAGON);
    newLine(5, "newName");
    press(LEFT);
    press(UP);
    mark("fiveLines");
    press(A);
    agreeTo(OUTBOUND);
    assert(g.page == PLAY && nearbySign(&g) == coachStop(4));
    pauseSteps(162);
    mark("coastalCrew");
    delivery(4, 2);
    assert(g.p.gold == 51 && !g.p.tea && freightRate(&g.p, 5) == 29);
    use(AMBER_WAGON);
    mark("fullCompany");
    press(RIGHT);
    press(UP);
    press(A);
    mark("buyCordial");
    agreeTo(BUY_GOODS);
    assert(g.p.cordial == 1 && g.p.gold == 44);
    press(B);
    resumeTrip();
    go(-5.7f, -25.5f);
    look(-8.15f, -19, -.067f);
    pauseSteps(181);
    mark("theCompany");
    shareFind(HOBB, "company name", "appleWood");
    findCottage("homeFromCopper");
    resumeTrip();
    assert(g.p.gold == 44 && g.p.partnership == 5 && g.p.cordial == 1 && g.p.crafting == 69);
    printf("PASS Three trading days, two teams, five stops and %d/51840 credit\n", g.p.till);
}

void oldTrader(void) {
    init(&g);
    assert(g.slotState[0] == SLOT_READY);
    press(A);
    assert(g.p.area == HOME && g.p.xp == 1766 && !g.p.partnership && !g.p.till && !g.p.dispatch);
    assert(!metBefore(&g.p, HOBB) && !metBefore(&g.p, IRIS_WAIN));
    assert(samePages(finishedStories(&g.p), firstPages(Q_AMBER + 1)));
    resumeTrip();
    companyWalk();
    assert(!completed(&g.p, Q_BASKET) && !basketKnown(&g.p) &&
           !(g.p.dispatch & (EARLY_HOBB | LATE_HOBB | FIRST_WEIGHHOUSE | FIRST_BARGE)));
    puts("PASS No invented history from the 0.70a traveler");
}

static void stops(Save *p) {
    p->amber = amberHousehold() | BOOT_MARK;
    for (int row = 1; row < RUNS; ++row) {
        int id = runs[row].destination;
        p->visited[id / 32] |= 1u << (id % 32);
    }
}

static void checkTradeMargins(void) {
    // Include every cheap stock price and all kitchen inputs. Unpriced
    // goods (such as a trout) cannot be bought, so test only cash cycles.
    int cheap[256] = {0}, selling[256] = {0};
    for (int k = 0; k < stalls[SELL].count; k++) {
        Deal deal = stalls[SELL].deals[k];
        assert(deal.item > 0 && deal.item < COUNT(cheap));
        selling[deal.item] = deal.coins;
    }
    for (int k = 0; k < stalls[BUY].count; k++) {
        Deal deal = stalls[BUY].deals[k];
        assert(deal.item > 0 && deal.item < COUNT(cheap));
        cheap[deal.item] = -deal.coins;
    }
    for (int i = 0; i < RUNS; i++) {
        const Contract *r = runs + i;
        int id = r->offer.item;
        int low = -r->offer.coins - 1;
        assert(id > 0 && id < COUNT(cheap) && low > 0 && selling[id] < low);
        assert(coachStop(i) >= 0 && (i == 0 || (r->destination >= 0 && r->destination < NMARKS)));
        assert(!solid(FIELD, r->stop.x, r->stop.z, .4f) && r->cost > 0 && r->minutes > 0);
        if (!cheap[id] || low < cheap[id])
            cheap[id] = low;
        for (int n = 0; n < 2; n++) {
            Request job = r->request[n];
            assert(item(job.cargo.item) && job.price > 0 && job.cargo.count > 0 &&
                   job.price > job.cargo.count * selling[job.cargo.item]);
        }
        for (int j = 0; j < i; j++)
            assert(runs[j].key != r->key);
    }
    for (int k = 0; k < stalls[KITCHEN].count; k++) {
        Deal d = stalls[KITCHEN].deals[k];
        bool available = true;
        int total = 0;
        for (int j = 0; j < COUNT(d.needs); j++) {
            Cost cost = d.needs[j];
            if (cost.item && !cheap[cost.item])
                available = false;
            total += cheap[cost.item] * cost.count;
        }
        if (available)
            assert(total > selling[d.item]);
    }
}

static void revenue(void) {
    Game t = {0};
    Save p = {.hp = 100, .partnership = 1, .sunrises = 99999, .clock = DAY_TICKS - 1, .z = -27};
    stops(&p);
    resume(&t, p);
    step(&t, (Cmd){0});
    assert(!t.p.till && !t.p.clock && !t.p.sunrises);
    for (int i = 0; i < 100002; i++)
        passTime(&t.p, DAY_TICKS);
    assert(!t.p.till && t.p.sunrises == 2);
    for (int i = 0; i < DAY_TICKS; i++)
        serveCustomers(&t, true);
    assert(t.p.till == 3 * DAY_TICKS);
    for (int i = 0; i < DAY_TICKS; i++)
        serveCustomers(&t, false);
    assert(t.p.till == 3 * (DAY_TICKS + 600));
    int before = t.p.till;
    resume(&t, t.p);
    for (int i = 0; i < 1800; i++)
        step(&t, (Cmd){0});
    assert(t.p.till == before);
    openFreight(&t);
    for (int i = 0; i < 1800; i++)
        step(&t, (Cmd){0});
    assert(t.p.till == before);
    t.p.gold = 9998;
    freightInput(&t, A);
    assert(t.p.gold == 9999 && t.p.till == before - DAY_TICKS);
    t.save = 0;
    freightInput(&t, A);
    assert(!t.save && t.p.till == before - DAY_TICKS && t.p.gold == 9999);
    freightInput(&t, X);
    freightInput(&t, RIGHT);
    freightInput(&t, A);
    assert(t.p.partnership == 2 && t.p.gold == 9975 && t.p.till == before - DAY_TICKS);
    freightInput(&t, A);
    assert(t.p.gold == 9977 && t.p.till == 1800);
    // 180 active days. Alternate eight-day gaps and partial collections.
    t.p.partnership = 5;
    t.p.dispatch = ((1u << RUNS) - 1) << RUNS;
    t.p.gold = 0;
    int rate = freightRate(&t.p, 5);
    assert(rate == 29);
    long long earned = 1800;
    for (int day = 1; day <= 180; day++) {
        for (int tick = 0; tick < DAY_TICKS; tick++) {
            passTime(&t.p, 1);
            serveCustomers(&t, true);
        }
        earned += rate * DAY_TICKS;
        long long limit = (long long)(t.p.gold + 8 * 29) * DAY_TICKS;
        if (earned > limit)
            earned = limit;
        if (day % 9 == 0) {
            assert(t.p.till == tillLimit(&t.p) * DAY_TICKS);
            freightInput(&t, A);
            freightInput(&t, A);
        }
        if (day % 29 == 0) {
            Game y = {0};
            resume(&y, t.p);
            openFreight(&y);
            t = y;
        }
        assert(valid(&t.p) && t.p.till >= 0 && t.p.till <= DAY_TICKS * tillLimit(&t.p));
        assert((long long)t.p.gold * DAY_TICKS + t.p.till == earned);
    }
    assert(t.p.gold == 4640 && !t.p.till);
    puts(
        "PASS 180 trading days, 100002 skips, rollover, grace, upgrade, cap and full-purse change");
}

// Penny's round. Refused early, refused a coin short, paid for once, and
// never a coin more or less than the walk would have brought in.
static void jarRound(void) {
    Save p = {.hp = 100, .z = -27, .gold = ROUND_PRICE - 1, .partnership = RUNS, .amber = amberHousehold()};
    p.homes = 1u << SWEET_HOUSE;
    p.calls = 1u << SECOND_BOWL;
    static Game t;
    for (int owned = 0; owned <= ROUND_JARS; owned++) {
        if (owned)
            buyShare(&p, owned == 1 ? SWEET_TRADE : BOWL_TRADE);
        assert(valid(&p) && otherJars(&p, NULL) == owned && roundOffered(&p) == (owned == ROUND_JARS));
        Save early = p;
        early.partnership = RUNS - 1;
        assert(!roundOffered(&early));
        early.dispatch |= PENNY_ROUND;
        assert(!valid(&early));
        resume(&t, p);
        openFreight(&t);
        freightInput(&t, X);
        assert(t.deskBook.review == (owned == ROUND_JARS ? HIRE_ROUND : BROWSING));
    }
    freightInput(&t, RIGHT);
    freightInput(&t, A);
    assert(t.p.gold == ROUND_PRICE - 1 && !(t.p.dispatch & PENNY_ROUND) && t.notice);
    t.p.gold = ROUND_PRICE;
    freightInput(&t, A);
    assert(!t.p.gold && t.p.dispatch == PENNY_ROUND && t.save && valid(&t.p) && !roundOffered(&t.p));
    freightInput(&t, X);
    assert(!t.deskBook.review);
    t.p.till = 9 * DAY_TICKS + 5;
    *tradeTill(&t.p, SWEET_TRADE) = 4 * DAY_TICKS + 7;
    *tradeTill(&t.p, BOWL_TRADE) = 3 * DAY_TICKS + 11;
    Save full = t.p;
    for (int room = 0; room <= 17; room++) { // From no room at all to one coin too many
        resume(&t, full);
        t.p.gold = MAX_COINS - room;
        openFreight(&t);
        t.save = 0;
        freightInput(&t, A);
        int got = room < 16 ? room : 16, left;
        otherJars(&t.p, &left);
        assert(t.p.gold == MAX_COINS - room + got && t.save == (room > 0) && valid(&t.p));
        assert(left + business(&t.p, WAGON_TRADE).waiting == 16 - got);
        assert(t.p.till % DAY_TICKS == 5 && *tradeTill(&t.p, SWEET_TRADE) % DAY_TICKS == 7 && *tradeTill(&t.p, BOWL_TRADE) % DAY_TICKS == 11);
    }
    // Away from the desk nothing's paid and nothing's collected.
    resume(&t, full);
    readFreight(&t);
    freightInput(&t, A);
    assert(t.p.till == full.till && t.p.gold == full.gold);
    puts("PASS Penny refused early and a coin short, hired once, and eighteen purses filled to the last coin");
}

static void trunk(void) {
    Save p = {.hp = 100, .partnership = 5, .gold = 500, .z = -27};
    stops(&p);
    assert(valid(&p));
    Game t = {0};
    for (int row = 0; row < RUNS; row++) {
        Save full = p;
        assert(changeStock(&full, runs[row].offer.item, 99));
        Save keep = full;
        assert(buyCargo(&full, row) && !memcmp(&keep, &full, sizeof full));
        for (int hh = 0; hh < 24; hh++) {
            p.clock = hh * 60 * MINUTE_TICKS;
            resume(&t, p);
            openFreight(&t);
            t.deskBook.tab = COACHES;
            t.row = row;
            freightInput(&t, A);
            assert(t.deskBook.review == OUTBOUND);
            freightInput(&t, RIGHT);
            t.fight.conflict = 1;
            freightInput(&t, A);
            assert(t.page == WAYBILL && t.notice && t.p.x == p.x);
            t.fight.conflict = 0;
            freightInput(&t, A);
            assert(t.page == PLAY && nearbySign(&t) == coachStop(row) && t.save && valid(&t.p));
            assert(t.p.clock == (p.clock + runs[row].minutes * MINUTE_TICKS) % DAY_TICKS &&
                   !t.p.till);
            t.inspected = nearbySign(&t);
            assert(offerPassage(&t));
            freightInput(&t, RIGHT);
            freightInput(&t, A);
            assert(t.page == PLAY && nearest(&t) == AMBER_WAGON && valid(&t.p) && !t.p.till);
        }
    }
}

void companyChecks(void) {
    checkTradeMargins();
    revenue();
    trunk();
    jarRound();
    Save p = {.z = -27, .hp = 100};
    stops(&p);
    int combinations = 0;
    for (int k = 0; k <= RUNS; k++) {
        p.partnership = k;
        int legal = 0;
        for (int mask = 0; mask < 1 << (2 * RUNS); mask++) {
            p.dispatch = mask;
            int food = mask & 31, team = mask >> 5;
            bool okay = !(food & team) && (food | team) < (1 << k);
            assert(validFreight(&p) == okay);
            if (!okay)
                continue;
            legal++;
            assert(valid(&p));
            Save bad = p;
            bad.till = tillLimit(&p) * DAY_TICKS;
            assert(valid(&bad));
            bad.till++;
            assert(!valid(&bad));
            bad.till = -1;
            assert(!valid(&bad));
            for (int i = 0; i < k; i++) {
                if (!delivered(&p, i))
                    continue;
                bad = p;
                if (i == 0)
                    bad.amber &= ~BOOT_MARK;
                else {
                    int id = runs[i].destination;
                    bad.visited[id / 32] &= ~(1u << (id % 32));
                }
                assert(!valid(&bad));
            }
        }
        int expected = 1;
        for (int j = 0; j < k; j++)
            expected *= 3;
        assert(legal == expected);
        combinations += legal;
    }
    assert(combinations == 364 && spendToDate(5) == 250);
    printf("PASS %d honest company layouts, margins, inventory, 120 hourly return trips and fight "
           "locks\n",
           combinations);
}
