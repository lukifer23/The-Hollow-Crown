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
// One of the club, who has fished in the March, with a full basket of everything.
static Save cook(void) {
    Save p = {.hp = 100, .z = -5, .gold = 100, .herbs = 9, .honey = 9, .fish = 9};
    p.club = IN_CLUB | 100u << (CLUB_MARKS + 7 * GROWING);
    for (int c = 0; c < BARROW_CROPS; c++)
        p.barrow |= 9u << 5 * c;
    p.flags = PRINTS | BOSS | HATCH;
    p.puzzle = 3;
    p.xp = 900;
    assert(valid(&p));
    return p;
}
static void put(const int needs[]) {
    for (int i = 0; i < IN_THE_POT; i++)
        if (needs[i]) {
            while (t.row != needs[i] - 1)
                tap(DOWN);
            tap(A);
        }
}
static int everything(const Save *p) {
    int n = 0;
    for (int k = 1; k <= LARDER; k++)
        n += larderHas(p, k);
    return n;
}
// Every pair and every three, any way round
static void combinations(void) {
    int found[DISHES + 1] = {0}, silly = 0, plain = 0;
    for (int a = 1; a <= LARDER; a++)
        for (int b = 1; b <= LARDER; b++)
            for (int c = 0; c <= LARDER; c++) {
                int one[] = {a, b, c}, other[] = {b, a, c}, turned[] = {c, a, b}, n = c ? 3 : 2, which = -1, again = -1;
                int came = stirIt(one, n, &which);
                assert(came == stirIt(other, n, &again) && which == again);
                if (c)
                    assert(came == stirIt(turned, n, &again) && which == again);
                if (came == A_DISH) {
                    assert(which >= 1 && which <= DISHES);
                    found[which]++;
                } else if (came == AN_OLD_FRIEND) {
                    assert(edible(which));
                    plain++;
                } else {
                    assert(came == SLUDGE && which >= 0 && which < SLUDGES);
                    silly++;
                }
            }
    for (int d = 1; d <= DISHES; d++)
        assert(found[d] && strlen(dishes[d].eaten) + strlen(dishes[d].does) + strlen(dishes[d].name) < 150 && strlen(dishes[d].hint) < 60);
    assert(plain == 5 && silly > 900);
    puts("PASS ten dishes, three old friends and a great deal of sludge, any way round");
}
static void cookEach(void) {
    int spare = 0;
    for (int d = 1; d <= DISHES; d++) {
        Save p = cook();
        if (d == LONG_NOODLES || d == HUSH_PIE)
            continue; // These two want a fish from the March. See below.
        t = (Game){0};
        resume(&t, p);
        openPot(&t);
        int had = everything(&t.p), xp = t.p.xp;
        put(dishes[d].needs);
        tap(Y);
        assert(t.stew.came == A_DISH && t.stew.which == d && knowsDish(&t.p, d) && t.p.xp > xp && everything(&t.p) == had);
        tap(B); // Finding out costs nothing
        assert(!t.stew.count && everything(&t.p) == had && !mealToday(&t.p));
        tap(R);
        assert(t.stew.page);
        while (t.row != d - 1)
            tap(DOWN);
        tap(A); // The cookbook puts it all in again
        assert(!t.stew.page && t.stew.count >= 2);
        tap(Y);
        xp = t.p.xp;
        t.p.hp = 20;
        tap(A);
        assert(t.p.xp == xp && t.p.hp == 100 && mealToday(&t.p) == d && fedOn(&t.p, d) && everything(&t.p) == had - 2 - (dishes[d].needs[2] != 0) && valid(&t.p));
        potMorning(&t.p);
        assert(!mealToday(&t.p) && knowsDish(&t.p, d) && valid(&t.p));
        tap(B);
        assert(t.page == PLAY);
        spare++;
    }
    assert(spare == DISHES - 2);
    // A silly one. Nothing's lost, however many times it happens.
    Save p = cook();
    t = (Game){0};
    resume(&t, p);
    openPot(&t);
    int had = everything(&t.p);
    for (int i = 0; i < 5; i++) {
        put((int[]){2, 2, 0});
        tap(Y);
        assert(t.stew.came == SLUDGE && t.p.pot & MADE_SLUDGE);
        tap(A);
        assert(!t.stew.count && everything(&t.p) == had && !dishesKnown(&t.p));
    }
    // One thing by itself isn't a recipe, and there's room for three
    put((int[]){1, 0, 0});
    tap(Y);
    assert(!t.stew.came && t.notice);
    tap(A), tap(A), tap(A);
    assert(t.stew.count == IN_THE_POT);
    tap(X);
    assert(t.stew.count == IN_THE_POT - 1);
    tap(Y); // Two starblooms are only tea
    assert(t.stew.came == AN_OLD_FRIEND);
    int tea = t.p.tea;
    tap(A);
    assert(t.p.tea == tea + 1 && everything(&t.p) == had - 2 && valid(&t.p));
    tap(R);
    tap(A);
    assert(t.stew.page && t.notice); // The book won't tell
    puts("PASS every dish is cooked, looked up and eaten, and nothing's wasted by trying");
}
static void hungryPeople(void) {
    Save p = cook();
    int who, names = 0, wanted = 0;
    for (int day = 0; day < 400; day++) {
        p.sunrises = day;
        int d = orderToday(&p, &who);
        assert(dishPossible(&p, d) && who >= 0 && who < HUNGRY && d == orderToday(&p, NULL));
        names |= 1 << who, wanted |= 1 << d;
    }
    assert(names == (1 << HUNGRY) - 1 && __builtin_popcount(wanted) == DISHES - 2);
    Save new = {.hp = 100, .z = -5}; // Somebody on their first morning is only asked for what they can find
    for (int day = 0; day < 60; day++) {
        new.sunrises = day;
        int d = orderToday(&new, NULL);
        assert(d == STAR_JAM || d == BLUE_TROUT);
    }
    p.sunrises = 0;
    t = (Game){0};
    resume(&t, p);
    for (int day = 0; day < 40; day++) {
        int d = orderToday(&t.p, NULL), gold = t.p.gold;
        t.p.herbs = t.p.honey = t.p.fish = 9;
        for (int c = 0; c < BARROW_CROPS; c++)
            t.p.barrow |= 9u << 5 * c;
        openPot(&t);
        put(dishes[d].needs);
        tap(Y);
        assert(wantedNow(&t.p, d));
        tap(X);
        assert(t.p.gold == gold + dishes[d].coins && t.p.pot & ORDER_SENT && ordersSent(&t.p) == (day < 31 ? day + 1 : 31) && valid(&t.p));
        put(dishes[d].needs); // Once a day. They're full.
        tap(Y);
        tap(X);
        assert(t.p.gold == gold + dishes[d].coins && t.stew.came == A_DISH);
        tap(B), tap(B);
        assert(t.page == PLAY);
        passTime(&t.p, DAY_TICKS);
        assert(!(t.p.pot & ORDER_SENT));
    }
    puts("PASS somebody's hungry every day, only for something you could make, and pays once");
}
// Does it do what it says it does? Everything here goes through the ordinary rules.
static Save fed(int dish) {
    Save p = cook();
    if (dish)
        p.pot = (unsigned)KNOWS_DISH << dish | (unsigned)dish * MEAL;
    p.area = FIELD, p.x = 0, p.z = -30; // Away from the bell, which is good for people
    assert(valid(&p));
    return p;
}
typedef struct {
    float walked, ran, spent, rested, mana, rolled, top;
    int mended;
} Did;
static Did tryOut(int dish) {
    Did d = {0};
    Save p = fed(dish);
    t = (Game){0};
    resume(&t, p);
    float x = t.p.x, z = t.p.z;
    for (int i = 0; i < 60; i++)
        step(&t, (Cmd){.z = 1});
    d.walked = hypotf(t.p.x - x, t.p.z - z);
    resume(&t, p);
    t.energy = 100;
    x = t.p.x, z = t.p.z;
    for (int i = 0; i < 60; i++)
        step(&t, (Cmd){.z = 1, .held = SPRINT});
    d.ran = hypotf(t.p.x - x, t.p.z - z);
    d.spent = 100 - t.energy;
    resume(&t, p);
    t.energy = t.mana = 10;
    for (int i = 0; i < 100; i++)
        step(&t, (Cmd){0});
    d.rested = t.energy - 10;
    d.mana = t.mana - 10;
    resume(&t, p);
    t.energy = 100;
    step(&t, (Cmd){.hit = B, .held = B, .z = 1});
    d.rolled = 100 - t.energy;
    resume(&t, p);
    step(&t, (Cmd){.hit = Y, .held = Y});
    for (int i = 0; i < 90; i++) {
        d.top = fmaxf(d.top, t.y);
        step(&t, (Cmd){0});
    }
    assert(!t.y);
    p.hp = 50;
    resume(&t, p);
    for (int i = 0; i < 1800; i++)
        step(&t, (Cmd){0});
    d.mended = t.p.hp - 50;
    return d;
}
static void promises(void) {
    Did none = tryOut(0);
    assert(none.walked > 2 && none.ran > none.walked && none.rolled > 1 && none.top > .3f && !none.mended);
    for (int dish = 1; dish <= DISHES; dish++) {
        Did d = tryOut(dish);
        bool all = dish == RAINBOW_STEW;
        assert((d.walked > none.walked * 1.03f && d.ran > none.ran * 1.03f) == (all || dish == BLUSHING_CAKE));
        assert((d.spent < none.spent * .8f) == (all || dish == LONG_NOODLES));
        assert((d.rested > none.rested * 1.3f) == (all || dish == BEANS_ON_TROUT));
        assert((d.mana > none.mana * 1.3f) == (all || dish == STAR_JAM));
        assert((d.rolled < none.rolled * .8f) == (all || dish == HUSH_PIE));
        assert((d.top > none.top * 1.1f) == (all || dish == GIGGLE_PIE));
        assert((d.mended >= 9 && d.mended <= 11) == (all || dish == MARROW_BOAT) && (d.mended == 0) == !(all || dish == MARROW_BOAT));
        assert(fedOn(&t.p, BLUE_TROUT) == (all || dish == BLUE_TROUT) && fedOn(&t.p, MOON_SOUP) == (all || dish == MOON_SOUP));
    }
    puts("PASS every dish does what it says it does, and nothing else");
}
static void records(void) {
    Save p = cook(), back;
    p.pot = 3u << STAR_JAM | (unsigned)BLUE_TROUT * MEAL | ORDER_SENT | 4 * ORDERS | MADE_SLUDGE | BOOKS_RIGHT;
    assert(valid(&p) && writeSave(2, &p) && load(2, &back) == SLOT_READY && back.pot == p.pot);
    static const unsigned bad[] = {SUPPER_BITS + 1, (unsigned)STAR_JAM * MEAL, 1u << STAR_JAM | 11u * MEAL, 1u << STAR_JAM | ORDER_SENT, ORDERS};
    for (int i = 0; i < COUNT(bad); i++) {
        Save no = cook();
        no.pot = bad[i];
        assert(!valid(&no));
    }
    // The way in: from a kitchen, and back out to it
    t = (Game){0};
    resume(&t, cook());
    openShop(&t, KITCHEN);
    t.row = 2;
    tap(Y);
    assert(t.page == STEWPOT);
    tap(B);
    assert(t.page == SHOP && t.shop == KITCHEN && t.row == 2);
    openShop(&t, ANVIL);
    tap(Y);
    assert(t.page == SHOP);
    puts("PASS the cookbook is kept, and there's a pot in every kitchen");
}
// A new club member has seed money but an empty barrow. Exercise the
// real garden, reel and pot at their stations, with no ingredients added.
static void firstSupper(void) {
    const Dish *meal = dishes + BEANS_ON_TROUT;
    int tries = 0;
    for (int wet = 0; wet <= 1; wet++) {
        Save start = {.hp = 100, .z = -5, .club = IN_CLUB, .gold = crops[SUNBEAN].seed};
        // Choose two mornings with the same order. Use the actual weather
        // at the time of casting. Nothing in the rain guarantees a catch.
        for (; start.sunrises < 600; start.sunrises++) {
            if (orderToday(&start, NULL) != BEANS_ON_TROUT)
                continue;
            for (int h = 0; h < 20; ++h) {
                start.clock = h * DAY_TICKS / 24;
                if ((weatherAt(&start).rain > .1f) == wet)
                    goto ready;
            }
        }
        assert(0 && "missing a bean supper in one weather");
    ready:
        assert(start.sunrises && valid(&start));
        int morning = start.sunrises, clock = start.clock;
        start.sunrises--;
        start.clock = 0;
        resume(&t, start);
        assert(!clubVisit(&t, PLOT) && t.page == MUDDY_KNEES);
        tap(A);
        assert(!t.p.gold && t.page == PLAY && !bedReady(&t.p, 0));
        assert(!clubVisit(&t, PLOT));
        passTime(&t.p, DAY_TICKS);
        assert(t.p.sunrises == morning && bedReady(&t.p, 0));
        assert(clubVisit(&t, PLOT) && cropsHeld(&t.p, SUNBEAN) == 2);
        t.p.x = -6;
        t.p.z = 23;
        t.p.clock = clock;
        assert(valid(&t.p) && (weatherAt(&t.p).rain > .1f) == wet);
        castAt(&t, RIVER);
        for (int i = 0; i < 350 && t.rod.mode != BITE; i++)
            step(&t, (Cmd){0});
        assert(t.rod.mode == BITE);
        step(&t, (Cmd){.hit = A, .held = A});
        for (int k = 0; k < 560 && t.rod.mode == REEL; k++)
            step(&t, (Cmd){.held = A, .x = clamp(8 * (t.rod.trout - t.rod.cursor), -1, 1)});
        assert(t.rod.mode == LANDED && t.p.fish == 1 && t.p.catches == 1);
        tap(B);
        Save harvest = safeProfile(&t);
        assert(valid(&harvest) && orderToday(&harvest, NULL) == BEANS_ON_TROUT);
        for (int path = 0; path < 3; path++) {
            Save p = harvest;
            if (path == 2)
                p.gold = MAX_COINS - meal->coins + 1;
            resume(&t, p);
            openPot(&t);
            put(meal->needs);
            tap(Y);
            assert(t.stew.came == A_DISH && t.stew.which == BEANS_ON_TROUT && t.p.fish == 1);
            tap(path ? X : A);
            if (path == 2) {
                assert(t.p.gold == p.gold && t.p.fish == 1 && cropsHeld(&t.p, SUNBEAN) == 2);
                assert(!ordersSent(&t.p) && t.stew.came == A_DISH);
                --t.p.gold;
                tap(X);
            }
            assert(t.p.gold == (path == 2 ? MAX_COINS : path ? meal->coins : 0));
            assert(!t.p.fish && cropsHeld(&t.p, SUNBEAN) == 1 && valid(&t.p));
            resume(&t, safeProfile(&t));
            assert(ordersSent(&t.p) == !!path && fedOn(&t.p, BEANS_ON_TROUT) == !path);
            ++tries;
        }
    }
    printf("PASS %d seed to supper branches through rain and dry weather, first trout, order, purse and meal\n", tries);
}

static Save homeCook(void) {
    Save p = cook();
    p.flags |= DEED | PAID | ARMED;
    p.weapon = SWORD;
    p.area = BIG_ROOM;
    p.z = 1;
    p.pets = SAW_BIG_ROOM;
    p.knock = ENTERED_BOUGH;
    p.hold = HOLD_BITS;
    p.march = MARCH_BITS;
    p.marchSites = MARCH_SIGHTS;
    for (int i = 0; i < 2; i++) {
        p.marchCatch[i] = 8;
        p.marchBest[i] = fishes[i + 1].low;
    }
    p.herbs = p.honey = p.fish = 0;
    p.storedHerbs = p.storedHoney = p.storedFish = p.storedHush = p.storedEels = 4;
    assert(valid(&p));
    return p;
}
static void cookAtHome(void) {
    int shared = 0;
    Save back;
    for (int d = 1; d <= DISHES; d++) {
        Save p = homeCook();
        p.pot = KNOWS_DISH << d;
        t = (Game){0};
        resume(&t, p);
        openPot(&t);
        tap(R);
        for (int i = 1; i < d; ++i)
            tap(DOWN);
        int left[LARDER + 1];
        for (int k = 1; k <= LARDER; k++)
            left[k] = shelfHas(&p, k) + larderHas(&p, k);
        tap(SPRINT);
        int n = t.stew.count;
        assert(!t.stew.page && n >= 2);
        shared += !!t.stew.pantry;
        for (int i = 0; i < n; i++) {
            int k = dishes[d].needs[i];
            assert(t.stew.in[i] == k && !!(t.stew.pantry & (1u << i)) == !!shelfHas(&p, k));
            left[k]--;
        }
        tap(Y);
        assert(t.stew.came == A_DISH && t.stew.which == d);
        tap(B);
        assert(!t.stew.pantry && !t.stew.count && !mealToday(&t.p));
        for (int k = 1; k <= LARDER; k++)
            assert(shelfHas(&p, k) == shelfHas(&t.p, k) && larderHas(&p, k) == larderHas(&t.p, k));
        tap(R);
        for (int i = 1; i < d; ++i)
            tap(DOWN);
        tap(SPRINT);
        tap(Y);
        tap(A);
        assert(mealToday(&t.p) == d && !t.stew.pantry && valid(&t.p));
        assert(writeSave(2, &t.p) && load(2, &back) == SLOT_READY && mealToday(&back) == d);
        for (int k = 1; k <= LARDER; k++)
            assert(shelfHas(&back, k) + larderHas(&back, k) == left[k]);
    }
    Save p = homeCook();
    p.herbs = p.storedHerbs = 99;
    p.pot = KNOWS_DISH << STAR_JAM;
    p.tea = 99;
    t = (Game){0};
    resume(&t, p);
    openPot(&t);
    tap(SPRINT);
    tap(X);
    assert(!t.stew.pantry);
    tap(A);
    tap(SPRINT);
    tap(Y);
    tap(A);
    assert(t.stew.which == SUN_TEA && t.notice && t.p.herbs == 99 && t.p.storedHerbs == 99);
    tap(B);
    t.p.tea--;
    tap(A);
    tap(SPRINT);
    tap(Y);
    tap(A);
    assert(t.p.tea == 99 && t.p.herbs == 98 && t.p.storedHerbs == 98);
    tap(SPRINT);
    tap(R);
    tap(A);
    assert(t.stew.page && t.stew.count == 1 && t.stew.pantry == 1); // Missing honeycomb
    tap(SPRINT);
    assert(t.stew.pantry == 4 && t.stew.count == 3);
    tap(Y);
    assert(wantedNow(&t.p, STAR_JAM));
    t.p.gold = MAX_COINS;
    tap(X);
    assert(t.notice && t.stew.came == A_DISH && t.p.storedHoney == 4);
    t.p.gold -= dishes[STAR_JAM].coins;
    tap(X);
    assert(t.p.gold == MAX_COINS && t.p.herbs == 96 && t.p.storedHerbs == 98 &&
           t.p.storedHoney == 3 && ordersSent(&t.p) == 1 && !t.stew.pantry);
    p.area = INN;
    p.herbs = 0;
    t = (Game){0};
    resume(&t, p);
    openPot(&t);
    tap(SPRINT);
    tap(A);
    tap(R);
    tap(SPRINT);
    tap(A);
    assert(!t.stew.count && t.stew.page && !homePot(&p) && !spendFromShelf(&p, STARBLOOM));
    printf("PASS ten home dinners, %d with pantry supplies, pack limits, undo, order, away and reload\n", shared);
}
// The mark still opens the full kitchen. Gran Tottle's pan is for
// a known meal, out of the pack, even with two other marks on.
static Save campCook(void) {
    Save p = homeCook();
    p.area = FIELD;
    p.z = -5;
    p.weapon = MAUL;
    p.maul = 1;
    p.arms = (3u << (2 * NUMBER_NINE)) | (ARM_READY << NUMBER_NINE);
    p.fish = p.hushfins = p.eels = p.herbs = p.honey = 3;
    p.hp = 45;
    p.blades = p.archery = p.crafting = 60;
    p.sunMark = SLIP_EDGE;
    p.moonMark = POCKET_STOVE;
    assert(valid(&p) && panInHand(&p));
    return p;
}
static void packCook(Save p) {
    t = (Game){0};
    resume(&t, p);
    t.page = SUPPLIES;
    t.row = 2;
    tap(Y);
}
static void hotPan(void) {
    Save p = campCook(), disk;
    packCook(p);
    assert(t.page == SHOP && t.campKitchen);
    tap(Y);
    assert(t.page == STEWPOT && !panBook(&t) && !t.stew.page);
    tap(B);
    tap(B);
    assert(t.page == SUPPLIES && t.row == 2);
    p.moonMark = AMBER_EYE;
    p.weapon = SWORD;
    packCook(p);
    assert(!panInHand(&p) && t.page == BOOK);
    p.weapon = MAUL;
    swapArm(&p, MAUL);
    packCook(p);
    assert(!panInHand(&p) && t.page == BOOK);
    swapArm(&p, MAUL);
    p.area = BIG_ROOM;
    p.z = 1;
    packCook(p);
    assert(t.page == SUPPLIES && t.notice);
    p.area = FIELD;
    p.z = -5;
    t.p = p;
    t.fight.conflict = 30;
    tap(Y);
    assert(t.page == SUPPLIES && t.notice);
    packCook(p);
    assert(t.page == STEWPOT && panBook(&t));
    tap(L);
    tap(R);
    tap(Y);
    tap(SPRINT);
    tap(A);
    assert(!t.stew.count && !t.stew.came && t.stew.page && !t.p.pot && t.notice);
    p.herbs = 1;
    p.pot = KNOWS_DISH << STAR_JAM;
    packCook(p);
    tap(A);
    assert(t.notice && strstr(t.msg, "Starbloom") && !t.stew.came && !t.stew.count);
    assert(t.p.herbs == 1 && t.p.storedHerbs == 4 && t.p.honey == 3);
    p.herbs = 2;
    for (int d = 1; d <= DISHES; ++d) {
        int old = d == RAINBOW_STEW ? BLUE_TROUT : RAINBOW_STEW;
        p.pot = (KNOWS_DISH << d) | (KNOWS_DISH << old) | (unsigned)old * MEAL;
        assert(valid(&p));
        packCook(p);
        assert(t.stew.page && t.row == (d < old ? d : old) - 1);
        while (t.row != d - 1)
            tap(UP);
        int n = everything(&p);
        tap(A);
        assert(t.stew.came == A_DISH && t.stew.which == d && !t.stew.pantry);
        tap(X);
        tap(A | X);
        assert(t.stew.came == A_DISH && t.p.gold == p.gold && t.p.pot == p.pot && !t.save);
        tap(A | B);
        assert(!t.stew.count && !t.stew.came && everything(&t.p) == n && t.row == d - 1);
        tap(A);
        tap(SELECT);
        assert(t.page == PLAY && everything(&t.p) == n && t.p.pot == p.pot);
        packCook(p);
        while (t.row != d - 1)
            tap(DOWN);
        tap(A);
        t.energy = t.mana = 30;
        tap(A);
        assert(!t.stew.came && !t.stew.count && t.stew.page && t.row == d - 1);
        assert(t.p.hp == 100 && t.energy == 100 && t.mana == 100 && mealToday(&t.p) == d);
        assert(everything(&t.p) == n - 2 - !!dishes[d].needs[2]);
        assert(t.p.storedHerbs == 4 && t.p.storedHoney == 4 && t.p.storedFish == 4);
        assert(t.p.gold == p.gold && t.p.xp == p.xp && t.p.crafting == p.crafting && !ordersSent(&t.p));
        assert(t.p.sunMark == p.sunMark && t.p.moonMark == AMBER_EYE && t.p.arms == p.arms && valid(&t.p));
        tap(B);
        assert(t.page == SUPPLIES && t.row == 2);
        assert(writeSave(2, &t.p) && load(2, &disk) == SLOT_READY && mealToday(&disk) == d);
        assert(panInHand(&disk) && everything(&disk) == everything(&t.p));
        swapArm(&disk, MAUL);
        assert(!panInHand(&disk) && mealToday(&disk) == d);
        potMorning(&disk);
        assert(!mealToday(&disk) && knowsDish(&disk, d));
    }
    puts("PASS Number Nine, ten meals, swaps, conflicts, one short, no remote pantry or orders, cancel, reload and sunrise");
}

void cookingChecks(void) {
    hotPan();
    cookAtHome();
    firstSupper();
    combinations();
    cookEach();
    hungryPeople();
    promises();
    records();
}

// One afternoon. Three things from the market, dinner for somebody hungry, and
// a share in a sweet shop with what's left.
void potluckWalk(void) {
    assert(g.p.area == HOME && g.p.flags & DEED && !g.p.pot && sideOpen(&g.p, SIDE_POT) && sideOpen(&g.p, SIDE_MONEY) && sideSite(&g.p, SIDE_POT) == STIR_POT);
    go(0, -2.4f);
    use(LEAVE);
    strollTo(TRADER);
    press(A);
    for (int i = 0; i < 4 && g.page != SHOP; i++) // He's got news first
        press(A);
    assert(g.page == SHOP && g.shop == BUY);
    int gold = g.p.gold, blooms = g.p.herbs;
    press(DOWN), press(A), press(A), press(A), press(A);
    press(DOWN), press(A), press(A);
    assert(g.p.gold == gold - 22 && g.p.herbs == blooms + 4 && g.p.honey >= 2);
    press(B);
    strollTo(COTTAGE);
    use(COTTAGE);
    go(0, 0);
    go(1.53f, 1.68f);
    use(STORE);
    assert(g.page == PANTRY);
    press(DOWN), press(DOWN), press(DOWN);
    assert(goods[g.row].id == STARBLOOM);
    int atHome = g.p.storedHerbs;
    press(X);
    press(RIGHT);
    for (int i = 0; i < 3; i++)
        press(A);
    assert(g.p.herbs == 3 && g.p.storedHerbs == atHome + blooms + 1);
    pauseSteps(10);
    mark("saveOneBloom");
    press(B);
    go(0, 0);
    go(1.2f, 3);
    strollTo(BIG_DOOR);
    use(BIG_DOOR);
    assert(g.p.area == BIG_ROOM);
    strollTo(STIR_POT);
    look(sites[STIR_POT].x - 1, sites[STIR_POT].z, .1f);
    mark("copperRange");
    press(A);
    assert(g.page == STEWPOT);
    // A starblooming mess first. Nothing's lost.
    int herbs = g.p.herbs, honey = g.p.honey;
    press(DOWN), press(A), press(A);
    pauseSteps(20);
    press(Y);
    pauseSteps(30);
    mark("blorp");
    assert(g.stew.came == SLUDGE && g.p.honey == honey);
    press(A);
    press(A);
    press(UP), press(A), press(A);
    pauseSteps(20);
    mark("inThePot");
    press(Y);
    pauseSteps(30);
    mark("starJam");
    assert(g.stew.came == A_DISH && g.stew.which == STAR_JAM && knowsDish(&g.p, STAR_JAM) && wantedNow(&g.p, STAR_JAM));
    gold = g.p.gold;
    press(X);
    assert(g.p.gold == gold + dishes[STAR_JAM].coins && ordersSent(&g.p) == 1 && g.p.herbs == herbs - 2 && g.p.honey == honey - 1);
    press(R);
    pauseSteps(10);
    mark("cookbook");
    press(A); // Only one bloom in the pack. The second is in the pantry.
    assert(!g.stew.count && g.stew.page && g.notice);
    pauseSteps(10);
    mark("oneBloomShort");
    press(SPRINT);
    assert(g.stew.count == 3 && !g.stew.page);
    pauseSteps(10);
    mark("oneFromHome");
    press(Y);
    press(B); // Leave it all on the shelves, then change your mind.
    assert(g.p.herbs == 1 && g.p.storedHerbs == atHome + blooms + 1 && !mealToday(&g.p));
    press(R);
    press(SPRINT);
    press(Y);
    press(A);
    assert(mealToday(&g.p) == STAR_JAM && !g.p.herbs && g.p.storedHerbs == atHome + blooms &&
           g.p.honey == honey - 2 && valid(&g.p));
    press(B);
    assert(g.page == PLAY);
    // Coins that come back. The page says where, and the needle knows the way.
    press(SELECT);
    if (g.page != BOOK)
        press(SELECT);
    while (g.bookTab != PACK)
        press(R);
    press(SPRINT);
    assert(g.page == MONEY && !coinsEachDay(&g.p));
    press(DOWN), press(DOWN);
    assert(g.row == FIRST_SHOP);
    pauseSteps(10);
    mark("moneyPage");
    press(A);
    assert(g.page == PLAY && spotPin(&g) == HOUSE_DOOR + SWEET_HOUSE);
    go(0, .3f);
    go(-5.6f, -4.2f);
    use(BIG_OUT);
    go(1.2f, 3);
    go(0, 0);
    go(0, -2.4f);
    use(LEAVE);
    strollTo(HOUSE_DOOR + SWEET_HOUSE);
    press(A);
    assert(g.p.area == SWEET_SHOP);
    go(0, -.3f);
    look(0, 1, .1f);
    press(A);
    assert(g.page == SWEET_COUNTER && g.p.gold < shopParts[0].price);
    for (int i = 0; i < SWEETS; i++)
        press(DOWN);
    press(A);
    assert(g.notice && !shopShare(&g.p)); // Not quite, yet. It'll keep.
    press(B);
    readAccount(FIRST_SHOP, "saveForSweets");
    fprintf(stderr, "Day %d, %d coins, %d blooms, %d honeycomb\n", g.p.sunrises, g.p.gold, g.p.herbs, g.p.honey);
    puts("PASS one mess, one dinner sent out, one eaten, and a good look at the money");
}
