#include "conversations.h"
#include "pilot.h"
#include "room.h"
#include <string.h>

// Talla's plans. Somebody with a new cottage and sixty-one coins buys the paint,
// earns breakfast, and comes back for the window boxes. Then the rules.
static void turnTo(float yaw) {
    for (int i = 0; i < 300 && fabsf(remainderf(yaw - g.p.yaw, 2 * PI)) > .1f; i++)
        cmd((Cmd){.turn = remainderf(yaw - g.p.yaw, 2 * PI) > 0 ? 1 : -1});
}
static void glance(float x, float z, float pitch) {
    float yaw = atan2f(x - g.p.x, z - g.p.z);
    if (fabsf(remainderf(yaw - g.p.yaw, 2 * PI)) > 1.5f) // Halfway round first
        turnTo(yaw);
    look(x, z, pitch);
}
static void face(float x, float z, int site) {
    go(x, z);
    glance(sites[site].x, sites[site].z, .1f);
    if (nearest(&g) != site)
        fprintf(stderr, "Wanted %s, nearest is %d at %.1f %.1f in %d\n", sites[site].name, nearest(&g), g.p.x, g.p.z, g.p.area);
    assert(nearest(&g) == site);
}
static void hear(int site, const char *word) {
    assert(nearest(&g) == site);
    press(A);
    if (g.page != TALK || !strstr(g.msg, word))
        fprintf(stderr, "%s says: %s\n", sites[site].name, g.msg);
    assert(g.page == TALK && g.dialog == site && strstr(g.msg, word) && strlen(g.msg) <= 157 && valid(&g.p));
    pauseSteps(20);
    sayGoodbye();
}
static void readPlans(void) {
    face(2.4f, -1.9f, COTTAGE_PLANS);
    press(A);
    assert(g.page == COTTAGE_BOOK && !g.drawing.row);
    pauseSteps(12);
}
static void chooseWork(int work) {
    while (g.drawing.row != work)
        press(DOWN);
}
static void buy(int work) {
    int gold = g.p.gold;
    chooseWork(work);
    press(A);
    assert(g.drawing.sure && g.p.gold == gold && !built(&g.p, work)); // Asked once
    press(B);
    assert(g.page == COTTAGE_BOOK && !g.drawing.sure);
    press(A);
    press(A);
    assert(built(&g.p, work) && g.p.gold == gold - cottageWorks[work].price && valid(&g.p));
    press(A);
    assert(g.p.gold == gold - cottageWorks[work].price); // Only once
}
// Use the money from the actual journey home with Nan. Keep Bluebell's
// room upstairs at the roost while building two rooms at the cottage.
void cottageRooms(void) {
    int gold = g.p.gold;
    unsigned rooms = g.p.roostRoom;
    int cost = cottageWorks[WORK_LOFT].price + cottageWorks[WORK_SUNROOM].price;
    assert(g.page == PLAY && g.p.area == FIELD && (g.p.flags & DEED) && gold >= cost);
    assert(!built(&g.p, WORK_LOFT) && !built(&g.p, WORK_SUNROOM));
    strollTo(COTTAGE);
    use(COTTAGE);
    assert(g.p.area == HOME);
    readPlans();
    buy(WORK_LOFT);
    buy(WORK_SUNROOM);
    press(B);
    assert(g.p.gold == gold - cost && siteStands(&g, ATTIC_LADDER));
    go(0, -1.5f);
    face(1.75f, 2.3f, ATTIC_LADDER);
    mark("upByTheLoom");
    press(A);
    assert(g.p.area == COTTAGE_LOFT);
    resumeTrip();
    assert(g.p.area == COTTAGE_LOFT && built(&g.p, WORK_LOFT));
    face(0, 2.4f, ATTIC_GLASS);
    mark("nearTheStars");
    press(A);
    assert(g.page == TALK && g.dialog == ATTIC_GLASS);
    sayGoodbye();
    face(-1.2f, .7f, ATTIC_BED);
    press(A);
    assert(g.page == PLAY && g.vy > 0);
    pauseSteps(90);
    assert(g.y == 0 && !g.vy);
    face(-3, -2.2f, ATTIC_WEB);
    hear(ATTIC_WEB, "PRIVATE");
    go(0, -1.5f);
    face(0, -2.6f, ATTIC_DOWN);
    press(A);
    assert(g.p.area == HOME);
    go(0, -2.4f);
    use(LEAVE);
    assert(g.p.area == FIELD);
    trailTo(10, -19.5f);
    trailTo(14.45f, -15);
    glance(14.45f, -13, .1f);
    assert(nearest(&g) == SUN_DOOR);
    mark("roundTheCorner");
    press(A);
    assert(g.p.area == SUNROOM);
    go(0, .2f);
    face(-2.9f, .2f, SUN_POT);
    assert(!strcmp(liveSite(&g, SUN_POT).name, "Water the first pot"));
    mark("firstWater");
    press(A);
    assert(g.page == TALK && potStage(&g.p, 0) == 1);
    sayGoodbye();
    resumeTrip();
    assert(g.p.area == SUNROOM && potStage(&g.p, 0) == 1);
    face(-2.9f, .2f, SUN_POT);
    unsigned state = g.p.cottage;
    assert(!strcmp(liveSite(&g, SUN_POT).name, "Check pot  /  Watered today"));
    mark("alreadyWatered");
    hear(SUN_POT, "tomorrow");
    assert(g.p.cottage == state);
    go(0, -2.2f);
    face(0, -3, SUN_OUT);
    press(A);
    assert(g.p.area == FIELD && !cottageBlocks(&g.p, g.p.x, g.p.z, .3f));
    resumeTrip();
    assert(g.p.cottage == state && g.p.roostRoom == rooms && g.p.gold == gold - cost);
    assert(roostGuest(&g.p) == KIND_BLUEBELL && completed(&g.p, Q_ROOST));
    puts("PASS two rooms paid for once, loft and sunroom reloads, one watering, Bluebell still here");
}

void hillsideWalk(void) {
    assert(g.p.area == HOME && (g.p.flags & DEED) && g.p.gold == 61 && !g.p.cottage);
    readPlans();
    mark("firstPlans");
    chooseWork(WORK_SUNROOM);
    press(A);
    assert(!g.drawing.sure && g.notice && g.p.gold == 61); // Not today
    buy(WORK_PAINT);
    chooseWork(COTTAGE_WORKS); // Sky walls
    press(RIGHT);
    chooseWork(COTTAGE_WORKS + 1); // And a roof the color of plums
    press(LEFT);
    press(LEFT);
    press(LEFT);
    assert(wallColor(&g.p) == 1 && roofColor(&g.p) == 3 && g.p.gold == 21);
    pauseSteps(20);
    mark("skyAndPlum");
    press(B);
    assert(g.page == PLAY);
    go(0, -2.4f);
    use(LEAVE);
    assert(g.p.area == FIELD);
    trailTo(10, -22);
    glance(10, -15, .06f);
    pauseSteps(30);
    mark("newPaint");
    // Ten coins for whoever can work the breakfast machine
    trailTo(sites[HOUSE_DOOR + TALLA_HOUSE].x, sites[HOUSE_DOOR + TALLA_HOUSE].z - .4f);
    glance(sites[HOUSE_DOOR + TALLA_HOUSE].x, sites[HOUSE_DOOR + TALLA_HOUSE].z + 1.6f, .06f);
    press(A);
    assert(g.p.area == TALLA_KITCHEN);
    face(0, 1.7f, EGG_LEVER);
    hear(EGG_LEVER, "So far, so good");
    face(2, 1.7f, EGG_LEVER + 1);
    hear(EGG_LEVER + 1, "Boing");
    face(-2, 1.7f, EGG_LEVER + 2);
    hear(EGG_LEVER + 2, "Perfect");
    assert(g.p.gold == 31);
    go(0, -2.9f);
    use(HOUSE_OUT + TALLA_HOUSE);
    trailTo(11, -3); // Round Talla
    trailTo(sites[COTTAGE].x, sites[COTTAGE].z - 1);
    use(COTTAGE);
    assert(g.p.area == HOME);
    readPlans();
    buy(WORK_BOXES);
    press(B);
    go(0, -2.4f);
    use(LEAVE);
    trailTo(10, -21);
    glance(10, -15, .06f);
    pauseSteps(30);
    mark("windowBoxes");
    assert(g.p.gold == 6 && g.p.cottage == (1u << WORK_PAINT | 1u << WORK_BOXES | WALL_COLOR | 3u * ROOF_COLOR));
}

// Somebody who has met all ten of the big ones, and lives by the forge.
static const Save settled = {.z = -27, .hp = 100, .area = FIELD, .gold = 2000, .xp = 900, .flags = PRINTS | BOSS | HATCH | PAID | DEED, .puzzle = 3};
static void refuse(unsigned bits, int area, bool deed) {
    Save p = settled;
    p.cottage = bits;
    p.area = area;
    p.z = area == FIELD ? -27 : -1.9f;
    if (!deed)
        p.flags &= ~DEED;
    if (validCottage(&p))
        fprintf(stderr, "%x in %d should not be possible\n", bits, area);
    assert(!validCottage(&p));
}
static void harvestAgain(void) {
    static Game t;
    Save p = settled, disk;
    p.x = sites[GARDEN].x;
    p.z = sites[GARDEN].z;
    p.storedHerbs = 1;
    resume(&t, p);
    interact(&t, GARDEN);
    assert(!t.p.crop && t.p.storedHerbs == 1 && strstr(t.msg, "pantry"));
    p.herbs = 1;
    resume(&t, p);
    interact(&t, GARDEN);
    assert(t.p.crop == 1 && !t.p.herbs && t.save && strstr(t.msg, "Planted"));
    p = t.p;
    resume(&t, p);
    interact(&t, GARDEN);
    assert(strstr(t.msg, "Still growing"));
    p.area = HOME;
    p.x = p.z = 0;
    for (int planted = 0; planted <= 1; planted++) {
        p.crop = planted;
        assert(valid(&p));
        resume(&t, p);
        interact(&t, BED);
        assert(t.p.crop == planted * 3601 && !!strstr(t.msg, "starblooms") == planted);
    }
    p = t.p;
    p.area = FIELD;
    p.x = sites[GARDEN].x;
    p.z = sites[GARDEN].z;
    for (int n = 99; n >= 96; --n) {
        p.herbs = n;
        resume(&t, p);
        t.save = 0;
        interact(&t, GARDEN);
        if (n > 96)
            assert(!t.save && t.p.crop == 3601 && t.p.herbs == n && strstr(t.msg, "Make room"));
        else
            assert(t.save && !t.p.crop && t.p.herbs == 99 && strstr(t.msg, "Three fresh"));
        assert(writeSave(2, &t.p) && load(2, &disk) == SLOT_READY);
        assert(disk.herbs == t.p.herbs && disk.crop == t.p.crop && disk.storedHerbs == 1);
    }
    puts("PASS empty and planted mornings, full harvest held and all three flowers together");
}

// Isolate the display from campaign dependencies. Only the ten
// completion facts should select a hook. Never serialize these masks.
static void loftHooks(void) {
    static Game t;
    const char *words[] = {"cog", "anchor", "twig", "thorn", "Copper",
                           "rivet", "bead", "mirror", "strap", "icicle"};
    assert(COUNT(words) == KEEPSAKES_UP);
    for (int mask = 0; mask < (1 << KEEPSAKES_UP); mask++) {
        t.drawing = (Drawing){0};
        t.p = (Save){.area = COTTAGE_LOFT, .cottage = 1u << WORK_LOFT,
                     .flags = mask & 1 ? BOSS : 0, .crypt = mask & 2 ? BEAT_UNDERTOW : 0,
                     .briar = mask & 4 ? BEAT_OLD_HEDGE : 0, .court = mask & 8 ? BEAT_KING : 0,
                     .inn = mask & 16 ? BEAT_COPPER : 0, .ember = mask & 32 ? BEAT_COLOSSUS : 0,
                     .deep = mask & 64 ? BEAT_BIG_DIM : 0, .coast = mask & 128 ? BEAT_LOOKING : 0,
                     .city = mask & 256 ? BEAT_ARMOR : 0, .table = mask & 512 ? BEAT_WINTER : 0};
        assert(!onLoftShelf(&t.p, -1) && !onLoftShelf(&t.p, KEEPSAKES_UP));
        if (!mask)
            assert(strstr(cottageVisit(&t, ATTIC_SHELF), "nothing"));
        for (int lap = 0; lap < 2; ++lap)
            for (int k = 0; k < KEEPSAKES_UP; k++) {
                bool earned = mask & (1 << k);
                assert(onLoftShelf(&t.p, k) == earned);
                if (earned) {
                    const char *line = cottageVisit(&t, ATTIC_SHELF);
                    assert(t.drawing.shown == k + 1 && strstr(line, words[k]) && strlen(line) <= 157);
                }
            }
        assert(!t.save);
    }
    puts("PASS ten loft keepsakes, 1024 display combinations, two turns and no missing hooks");
}

static void fullPots(void) {
    static Game t;
    for (int k = 0; k < POTS; k++) {
        Save p = settled, back;
        p.area = SUNROOM;
        p.z = -1.9f;
        p.cottage = (1u << WORK_SUNROOM) | ((3u * POT_STAGE) << (2 * k));
        p.herbs = p.honey = p.storedHerbs = p.storedHoney = 99;
        p.gold = MAX_COINS;
        unsigned bit = (unsigned)TENDED << k;
        assert(valid(&p));
        t = (Game){0};
        resume(&t, p);
        t.save = 0;
        const char *first = cottageVisit(&t, SUN_POT + k);
        assert(!(t.p.cottage & bit) && !t.save && strstr(first, "room"));
        assert(writeSave(2, &t.p) && load(2, &back) == SLOT_READY && back.cottage == p.cottage);
        if (k == 3)
            back.gold--;
        else
            assert(changeStock(&back, k == 1 ? COMB : STARBLOOM, -1));
        resume(&t, back);
        assert(cottageVisit(&t, SUN_POT + k) && t.save && (t.p.cottage & bit));
        assert(t.p.herbs == 99 && t.p.honey == 99 && t.p.gold == MAX_COINS);
        assert(writeSave(2, &t.p) && load(2, &back) == SLOT_READY && (back.cottage & bit));
        resume(&t, back);
        assert(strstr(cottageVisit(&t, SUN_POT + k), "tomorrow"));
        passTime(&t.p, DAY_TICKS);
        assert(!(t.p.cottage & bit) && potStage(&t.p, k) == 3);
    }
    puts("PASS four mature plants, full pack and purse, retry, reload and a new morning");
}
// Iris's basket, away from a good day. Whose pantry it is, a full shelf, the
// last coin, a change of mind, a closed ledger and nothing to sell on.
static Save funded(void) {
    Save p = settled;
    p.area = HOME;
    p.z = -1.5f;
    p.amber = amberHousehold();
    p.partnership = RUNS;
    p.gold = 40;
    p.till = 40 * DAY_TICKS + 17; // Seventeen ticks into the next coin
    assert(valid(&p));
    return p;
}
static void order(Game *t, const Save *p, int run, int count, bool wagon) {
    resume(t, *p);
    openPantry(t);
    pantryInput(t, (Cmd){.hit = SHOT});
    assert(t->hamper.count == 1 && !t->hamper.confirm && !t->hamper.wagon);
    while (t->hamper.run != run)
        pantryInput(t, (Cmd){.hit = DOWN});
    while (t->hamper.count != count)
        pantryInput(t, (Cmd){.hit = LEFT});
    if (wagon)
        pantryInput(t, (Cmd){.hit = X});
    assert(t->hamper.wagon == wagon);
}
static void sameGoods(const Save *a, const Save *b) {
    assert(a->gold == b->gold && a->till == b->till && a->stored == b->stored && a->storedHoney == b->storedHoney &&
           a->storedCordial == b->storedCordial && a->storedFish == b->storedFish && a->storedHerbs == b->storedHerbs &&
           a->storedGlass == b->storedGlass && a->travels[LEDGER_EARNED] == b->travels[LEDGER_EARNED] &&
           a->travels[LEDGER_SPENT] == b->travels[LEDGER_SPENT]);
}
static void groceries(void) {
    static Game t;
    const Save home = funded();
    init(&t);
    for (int k = 0; k < 4; k++) { // No deed, no route, the wrong house, no wagon at all
        Save p = home;
        if (k == 0)
            p.flags &= ~DEED;
        else if (k == 1)
            p.partnership = p.till = 0;
        else if (k == 2)
            p.area = BIG_ROOM;
        else
            p.amber = p.partnership = p.till = 0;
        assert(!servesCottage(&p));
        resume(&t, p);
        openPantry(&t);
        pantryInput(&t, (Cmd){.hit = SHOT});
        assert(!t.hamper.count);
    }
    for (int run = 0; run < RUNS; run++)
        for (int wagon = 0; wagon < 2; wagon++)
            for (int count = 1; count <= HAMPER_LIMIT; count++) {
                Save p = home;
                order(&t, &p, run, count, wagon);
                HamperPrice b = basketPrice(&t);
                assert(b.item == runs[run].offer.item && b.cost == count * unitCost(&p, run) + DROP_FEE);
                // One coin short, then exactly enough. The other account is never asked.
                for (int spare = -1; spare <= 0; spare++) {
                    p.gold = wagon ? 0 : b.cost + spare;
                    p.till = wagon ? (b.cost + spare) * DAY_TICKS + 17 : 0;
                    if (p.till > tillLimit(&p) * DAY_TICKS)
                        continue;
                    order(&t, &p, run, count, wagon);
                    pantryInput(&t, (Cmd){.hit = A});
                    assert(t.hamper.confirm == !spare && !t.save);
                    pantryInput(&t, (Cmd){.hit = B}); // Not today
                    assert(!t.hamper.confirm && !t.save);
                    sameGoods(&t.p, &p);
                    if (spare)
                        continue;
                    order(&t, &p, run, count, wagon);
                    pantryInput(&t, (Cmd){.hit = A});
                    pantryInput(&t, (Cmd){.hit = A});
                    assert(t.save == 1 && !t.hamper.count && inPantry(&t.p, b.item) == inPantry(&p, b.item) + count);
                    assert(!t.p.gold && t.p.till == (wagon ? 17 : 0) && stock(&t.p, b.item) == stock(&p, b.item) && valid(&t.p));
                    Save back;
                    assert(writeSave(2, &t.p) && load(2, &back) == SLOT_READY);
                    sameGoods(&t.p, &back);
                }
                // No stall gives you back what the basket cost
                for (int k = 0; k < stalls[SELL].count; k++)
                    if (stalls[SELL].deals[k].item == b.item)
                        assert(count * stalls[SELL].deals[k].coins < b.cost);
            }
    // Ninety-nine to a shelf, and nothing's charged for the hundredth
    for (int count = 1; count <= HAMPER_LIMIT; count++) {
        Save p = home;
        p.gold = 500;
        p.storedHoney = 99 - count;
        order(&t, &p, 1, count, false);
        assert(basketPrice(&t).item == COMB && !basketPrice(&t).problem);
        p.storedHoney++;
        order(&t, &p, 1, count, false);
        pantryInput(&t, (Cmd){.hit = A});
        assert(strstr(basketPrice(&t).problem, "room") && !t.hamper.confirm && !t.save && t.notice);
        sameGoods(&t.p, &p);
    }
    // The bill's read again at the last moment
    Save p = home;
    order(&t, &p, 0, 1, false);
    pantryInput(&t, (Cmd){.hit = A});
    t.p.gold = 0;
    pantryInput(&t, (Cmd){.hit = A});
    assert(!t.hamper.confirm && !t.save && t.p.stored == p.stored && !t.p.gold);
    // Nothing's written in a ledger that isn't open, and both sides if it is
    for (int open = 0; open < 2; open++) {
        p = home;
        if (open)
            p.travels[LEDGER_SINCE] = 1;
        order(&t, &p, 0, 1, true);
        int cost = basketPrice(&t).cost;
        pantryInput(&t, (Cmd){.hit = A});
        pantryInput(&t, (Cmd){.hit = A});
        assert(t.save && t.p.gold == p.gold && t.p.till == p.till - cost * DAY_TICKS);
        assert(t.p.travels[LEDGER_EARNED] == (open ? cost : 0) && t.p.travels[LEDGER_SPENT] == (open ? cost : 0));
    }
    puts("PASS five lines, both accounts, the last coin, a full shelf, a change of mind and both sides of the ledger");
}
void hillsideChecks(void) {
    groceries();
    harvestAgain();
    loftHooks();
    fullPots();
    enum { ALL = ((1 << FIRST_WORKS) - 1) | POND_DUG };
    refuse(1, FIELD, false); // Somebody else's house
    refuse(COTTAGE_BITS + 1, FIELD, true);
    refuse(WALL_COLOR, FIELD, true); // Color without paint
    refuse(2 * ROOF_COLOR, FIELD, true);
    refuse(ALL | 6u * WALL_COLOR, FIELD, true);
    refuse(ALL | 7u * ROOF_COLOR, FIELD, true);
    refuse((ALL & ~(1u << WORK_SUNROOM)) | POT_STAGE, FIELD, true);
    refuse(ALL | TENDED, FIELD, true); // Watered, but nothing there
    refuse(ALL & ~(1u << WORK_LOFT), COTTAGE_LOFT, true);
    refuse(ALL & ~(1u << WORK_SUNROOM), SUNROOM, true);
    // The whole list, with real buttons, from inside the cottage.
    int cost = 0;
    Save p = settled;
    p.area = HOME;
    p.x = 0;
    p.z = -1.5f;
    p.tracked = Q_BELL;
    resume(&g, p);
    assert(valid(&g.p) && !siteStands(&g, ATTIC_LADDER) && siteStands(&g, COTTAGE_PLANS));
    for (int k = 0; k < COTTAGE_WORKS; k++) {
        readPlans();
        buy(k);
        cost += cottageWorks[k].price;
        press(B);
        go(0, -1.5f);
        Save back;
        assert(writeSave(0, &g.p) && load(0, &back) > 0 && back.cottage == g.p.cottage);
        assert(strlen(cottageWorks[k].words) < 110 && strlen(cottageWorks[k].done) < 110);
        assert(worksDone(&g.p) == k + 1);
        assert(sideDone(&g.p, SIDE_COTTAGE) == (k + 1 >= FIRST_WORKS)); // Seven still close the notice
        assert(siteStands(&g, POND_LINE) == (k >= WORK_POND));
    }
    assert(g.p.cottage == ALL && g.p.gold == 2000 - cost && sideDone(&g.p, SIDE_COTTAGE));
    // The pond by itself, without a sunroom or a single pot of paint
    Save wet = g.p;
    wet.cottage = POND_DUG;
    assert(valid(&wet) && built(&wet, WORK_POND) && worksDone(&wet) == 1 && !firstWorks(&wet) && !wallColor(&wet));
    wet.cottage = POND_DUG | POT_STAGE;
    assert(!valid(&wet));
    wet.cottage = 1u << 26;
    assert(!valid(&wet));
    wet.cottage = POND_DUG;
    assert(cottageBlocks(&wet, POND_X, POND_Z, .3f) && cottageBlocks(&wet, POND_X + POND_WIDE, POND_Z, .3f));
    assert(!cottageBlocks(&wet, sites[POND_LINE].x, sites[POND_LINE].z, .3f) && !solid(FIELD, sites[POND_LINE].x, sites[POND_LINE].z, .3f));
    wet.cottage = 0;
    assert(!cottageBlocks(&wet, POND_X, POND_Z, .3f));
    // The lens stays out of the glass once there's glass, and has the garden to itself before
    Game out = g;
    out.p.area = FIELD;
    out.p.x = SUNROOM_X + SUNROOM_WIDE + 1.1f;
    out.p.z = SUNROOM_Z;
    out.p.yaw = out.face = PI / 2;
    updateCamera(&out, true);
    float near = out.view.arm;
    assert(near > .3f); // Really in the yard, with some room behind
    assert(out.view.x > SUNROOM_X + SUNROOM_WIDE && !sunroomBlocks(&out.p, out.view.x, out.view.z, .2f));
    out.p.cottage = 0;
    updateCamera(&out, true);
    assert(out.view.arm > near + .3f);
    // Up the ladder, along the hooks, and down again
    face(1.75f, 2.3f, ATTIC_LADDER);
    press(A);
    assert(g.p.area == COTTAGE_LOFT && valid(&g.p) && !solid(g.p.area, g.p.x, g.p.z, .32f));
    face(0, 2.4f, ATTIC_GLASS);
    for (int day = 0; day < 8; day++) {
        g.p.sunrises = day;
        press(A);
        assert(g.page == TALK && strlen(g.msg) <= 157);
        sayGoodbye();
    }
    g.p.sunrises = 0;
    face(3, .4f, ATTIC_SHELF);
    hear(ATTIC_SHELF, "brass cog"); // Only one so far, again and again
    hear(ATTIC_SHELF, "brass cog");
    Save flat = g.p;
    flat.flags &= ~BOSS;
    assert(!onLoftShelf(&flat, 0));
    face(-1.2f, .7f, ATTIC_BED);
    float highest = 0;
    for (int k = 0; k < 7; k++) {
        press(A);
        assert(g.page == PLAY && g.vy > 0);
        for (int i = 0; i < 90; i++) {
            step(&g, (Cmd){0});
            highest = fmaxf(highest, g.y);
        }
        assert(g.y == 0 && !g.vy);
    }
    assert(highest > .8f && highest < 3.1f); // Not through the roof
    face(-3, -2.2f, ATTIC_WEB);
    hear(ATTIC_WEB, "PRIVATE");
    go(0, -1.5f);
    face(0, -2.6f, ATTIC_DOWN);
    press(A);
    assert(g.p.area == HOME && !solid(HOME, g.p.x, g.p.z, .32f) && valid(&g.p));
    // Out of the front door, and sit down
    go(0, -2.4f);
    use(LEAVE);
    assert(g.p.area == FIELD && !(solid(FIELD, g.p.x, g.p.z, .3f) || cottageBlocks(&g.p, g.p.x, g.p.z, .3f)));
    g.p.hp = 40;
    trailTo(7.9f, -17);
    glance(7.9f, -15.7f, .1f);
    hear(PORCH_SWING, "swing");
    assert(g.p.hp == 100);
    trailTo(10, -19.5f);
    trailTo(14.45f, -15);
    glance(14.45f, -13, .1f);
    assert(nearest(&g) == SUN_DOOR);
    press(A);
    assert(g.p.area == SUNROOM && valid(&g.p) && !solid(SUNROOM, g.p.x, g.p.z, .32f));
    // Four mornings, four pots
    static const float beside[POTS][2] = {{-2.9f, .2f}, {-1.2f, 2.4f}, {1.2f, 2.4f}, {2.9f, .2f}};
    int herbs = g.p.herbs, comb = g.p.honey, gold = g.p.gold;
    for (int day = 0; day < 4; day++) {
        for (int k = 0; k < POTS; k++) {
            go(0, .2f);
            face(beside[k][0], beside[k][1], SUN_POT + k);
            assert(!strcmp(liveSite(&g, SUN_POT + k).name, sites[SUN_POT + k].name));
            press(A);
            assert(g.page == TALK && strlen(g.msg) <= 157 && potStage(&g.p, k) == (day < 3 ? day + 1 : 3) && valid(&g.p));
            sayGoodbye();
            unsigned before = g.p.cottage;
            assert(strstr(liveSite(&g, SUN_POT + k).name, "Watered today"));
            hear(SUN_POT + k, "tomorrow");
            assert(g.p.cottage == before);
        }
        cottageMorning(&g.p);
    }
    assert(g.p.herbs == herbs + 2 && g.p.honey == comb + 1 && g.p.gold == gold + 1);
    go(0, -1);
    face(2.2f, -2.2f, SUN_NOTE);
    hear(SUN_NOTE, "FERN");
    go(0, -2.2f);
    face(0, -3, SUN_OUT);
    press(A);
    assert(g.p.area == FIELD && !(solid(FIELD, g.p.x, g.p.z, .3f) || cottageBlocks(&g.p, g.p.x, g.p.z, .3f)) && valid(&g.p));
    // The needle, from everywhere
    static const int inside[] = {HOME, COTTAGE_LOFT, SUNROOM};
    for (int i = 0; i < 2; i++) {
        const Task *t = areaWay(inside[i + 1], WINDMERE);
        assert(t && sites[t->site].area == inside[i + 1]);
        t = areaWay(WINDMERE, inside[i + 1]);
        assert(t && sites[t->site].area == WINDMERE);
        t = areaWay(FIELD, inside[i + 1]);
        assert(t && t->site == (i ? SUN_DOOR : COTTAGE));
    }
    p = settled;
    p.cottage = 0;
    assert(sideOpen(&p, SIDE_COTTAGE) && !sideDone(&p, SIDE_COTTAGE) && sideArea(&p, SIDE_COTTAGE) == HOME &&
           areaWay(FIELD, sideArea(&p, SIDE_COTTAGE))->site == COTTAGE && sideSite(&p, SIDE_COTTAGE) == COTTAGE_PLANS);
    p.flags &= ~DEED;
    assert(!sideOpen(&p, SIDE_COTTAGE));
    printf("PASS seven things to build for %d coins, a loft, a swing and four pots grown up\n", cost);
}
