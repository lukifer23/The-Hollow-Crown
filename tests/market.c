#include "pilot.h"
#include <stdlib.h>
#include <string.h>

static int price(int shop, int id) {
    const Stall *s = stalls + shop;
    for (int i = 0; i < s->count; i++)
        if (s->deals[i].item == id)
            return abs(s->deals[i].coins);
    return 0;
}

static void catalog(void) {
    for (int i = 0; i < ngoods; i++) {
        const Item *it = goods + i;
        assert(it->id > 0 && item(it->id) == it && it->name && it->detail);
        Save p = {0};
        assert(changeStock(&p, it->id, 99) && !changeStock(&p, it->id, 1));
        assert(stock(&p, it->id) == 99 && changeStock(&p, it->id, -99));
        assert(!changeStock(&p, it->id, -1) && !stock(&p, it->id));
        int cost = price(BUY, it->id);
        if (cost)
            assert(price(SELL, it->id) < cost);
    }
    for (int shop = 0; shop < SHOP_COUNT; shop++) {
        const Stall *s = stalls + shop;
        assert(s->deals && s->count && s->title && s->verb);
        for (int i = 0; i < s->count; i++) {
            const Deal *d = s->deals + i;
            assert(!!d->make + !!d->improve + !!d->item == 1);
            assert(d->make      ? weapon(d->make) != NULL
                   : d->improve ? weapon(d->improve) != NULL
                                : item(d->item) != NULL);
            int total = 0;
            bool purchasable = true;
            for (int j = 0; j < COUNT(d->needs); j++) {
                Cost c = d->needs[j];
                if (!c.item)
                    continue;
                assert(c.count > 0 && item(c.item));
                if (!price(BUY, c.item))
                    purchasable = false;
                total += price(BUY, c.item) * c.count;
            }
            // No positive coin loop using inventory bought from the stall.
            if (shop == KITCHEN && purchasable)
                assert(price(SELL, d->item) < total);
        }
    }
    for (int i = 0; i < nforage; i++) {
        Forage f = forage[i];
        assert(item(f.item) && f.site >= 0 && f.site < SITES && f.bit && !(f.bit & (f.bit - 1)));
        for (int j = 0; j < i; j++)
            assert(forage[j].site != f.site && forage[j].bit != f.bit);
    }
}

static void shouldFail(Game *shop) {
    Save before = shop->p;
    shop->save = 0;
    step(shop, (Cmd){.hit = A, .held = A});
    assert(!memcmp(&before, &shop->p, sizeof before) && !shop->save && shop->notice);
}

static void medicine(void) {
    static Game visitor;
    visitor = (Game){0};
    visitor.p.hp = 46;
    consume(&visitor, BELL_SOUP);
    assert(visitor.notice && strstr(visitor.msg, "Pollard") && !strstr(visitor.msg, "inn kitchen"));
    visitor.p.storedSoup = 2;
    consume(&visitor, BELL_SOUP);
    assert(strstr(visitor.msg, "pantry") && visitor.p.storedSoup == 2);
    visitor.p.soup = visitor.p.cordial = visitor.p.tea = 2;
    visitor.energy = visitor.mana = 0;
    consume(&visitor, BELL_SOUP);
    assert(visitor.p.hp == 100 && visitor.p.soup == 1 && visitor.energy == 100 && visitor.mana == 50 &&
           strstr(visitor.msg, "+50 mana") && strstr(visitor.msg, "Stamina full"));
    consume(&visitor, BELL_SOUP);
    assert(!visitor.p.soup && visitor.mana == 100 && strstr(visitor.msg, "Mana full") &&
           !strstr(visitor.msg, "+0 health"));
    visitor.energy = 8;
    consume(&visitor, NECTAR);
    assert(visitor.p.cordial == 1 && visitor.energy == 38 && strstr(visitor.msg, "+30 stamina") &&
           !strstr(visitor.msg, "Mana full"));
    consume(&visitor, SUN_TEA);
    assert(visitor.p.tea == 2 && !strcmp(visitor.msg, "Already full"));
    visitor.p.outfit = PATCHWORK;
    consume(&visitor, SUN_TEA);
    assert(visitor.p.tea == 1 && visitor.energy == 100 && strstr(visitor.msg, "Stamina full"));
    consume(&visitor, SUN_TEA);
    assert(visitor.p.tea == 1);
    puts("PASS Bell soup, honey cordial and a patchwork coat, actual gains and a bowl at home");
}
static void orderNotes(void) {
    static Game t;
    t = (Game){0};
    for (int mask = 0; mask < 16; mask++) {
        t.p.picked = mask;
        int flower = recipeSource(&t, STARBLOOM);
        assert(flower == TRADER ? mask == 15 :
               flower >= HERB1 && flower <= HERB4 && !(mask & (1 << (flower - HERB1))));
    }
    for (int mask = 0; mask < 128; mask++) {
        t.p.harvest = mask;
        assert(recipeSource(&t, COMB) == (!(mask & 1) ? HIVE1 : !(mask & 2) ? HIVE2 : TRADER));
        assert(recipeSource(&t, SKY_GLASS) == (!(mask & 4) ? GLASS1 : !(mask & 8) ? GLASS2 : TRADER));
    }
    assert(recipeSource(&t, TROUT) == FISH && recipeSource(&t, HUSHFIN_FISH) == -1 &&
           recipeSource(&t, STAIR_EEL) == -1);
    // A pin and the ordinary A prompt must agree about the same landing.
    assert(!siteStands(&t, QUAY_LINE) && !siteStands(&t, STEP_LINE));
    t.p.march = ROW_SET;
    assert(siteStands(&t, QUAY_LINE) && !siteStands(&t, STEP_LINE));
    assert(recipeSource(&t, HUSHFIN_FISH) == QUAY_LINE && recipeSource(&t, STAIR_EEL) == -1);
    t.p.march |= MARKET_SET;
    assert(siteStands(&t, QUAY_LINE) && siteStands(&t, STEP_LINE));
    assert(recipeSource(&t, STAIR_EEL) == STEP_LINE);
    t = (Game){0};
    t.p = (Save){.flags = ARMED | HATCH | PAID | BOSS | DEED, .weapon = SWORD, .hp = 100,
                 .xp = 900, .puzzle = 3, .storedHerbs = 2, .storedHoney = 1, .storedGlass = 1};
    assert(valid(&t.p));
    for (int shop = KITCHEN; shop <= SOUP_BOAT; shop++)
        for (int row = 0; row < stallRows(&t.p, shop); row++) {
            const Deal *deal = stalls[shop].deals + row;
            if (!deal->needs[0].count)
                continue;
            openShop(&t, shop);
            t.row = row;
            followSpot(&t, TRADER);
            int pin = t.pin;
            Save old = t.p;
            trading(&t, (Cmd){.hit = X | A});
            assert(t.shopNeeds == 1 && t.page == SHOP);
            trading(&t, (Cmd){.hit = DOWN});
            assert(t.shopNeeds == 1 + !!deal->needs[1].count);
            trading(&t, (Cmd){.hit = B | A});
            assert(!t.shopNeeds && t.page == SHOP && t.row == row && t.pin == pin &&
                   !memcmp(&t.p, &old, sizeof old));
            trading(&t, (Cmd){.hit = X});
            trading(&t, (Cmd){.hit = A});
            if (shop == SOUP_BOAT) {
                assert(t.shopNeeds && t.pin == pin);
                trading(&t, (Cmd){.hit = X});
            } else {
                int want = deal->needs[0].item == TROUT ? FISH : STORE;
                assert(t.page == PLAY && !t.shopNeeds && spotPin(&t) == want);
            }
        }
    t.p.gold = 50;
    openShop(&t, ANVIL);
    assert(!showIngredients(&t.p, stalls[ANVIL].deals));
    Save old = t.p;
    trading(&t, (Cmd){.hit = X | A});
    assert(!t.shopNeeds && !memcmp(&old, &t.p, sizeof old));
    trading(&t, (Cmd){.hit = A});
    assert(t.p.gold == 35 && improved(&t.p, SWORD));
    puts("PASS 16 flower and 128 gathering states, March crossings, pantry, cancel and no payment on a pin");
}
void marketChecks(void) {
    medicine();
    orderNotes();
    catalog();
    Game shop = {0};
    resume(&shop,
           (Save){.hp = 100, .flags = ARMED, .weapon = SWORD, .tea = 99, .gold = 50, .herbs = 2});
    assert(!changeStock(&shop.p, 847, 1));
    openShop(&shop, BUY);
    shouldFail(&shop);
    shop.p.tea = 0;
    shop.p.gold = 0;
    shouldFail(&shop);
    openShop(&shop, SELL);
    shouldFail(&shop);
    shop.p.fish = 1;
    shop.p.gold = 9999;
    shouldFail(&shop);
    shop.p.gold = 50;
    openShop(&shop, KITCHEN);
    shop.row = 1;
    shouldFail(&shop); // first ingredient available, second missing
    assert(shop.p.herbs == 2);
    shop.p.honey = 99;
    shop.p.cordial = 99;
    shouldFail(&shop);
    openShop(&shop, ANVIL);
    shop.row = 2;
    shouldFail(&shop); // price affordable without required sky glass
    shop.p.glass = 2;
    for (int i = 0; i < 3; i++) {
        int id = gear[i].id;
        int base = damage(&shop, id);
        shop.row = i;
        step(&shop, (Cmd){.hit = A});
        assert(improved(&shop.p, id) && damage(&shop, id) > base);
        shouldFail(&shop);
    }
    assert(spellCost(&shop.p) == 15 && weaponDelay(&shop.p, BOW) == 30);
    assert(!shop.p.glass && shop.p.gold == 6 && shop.p.crafting == 15);
    Game smith = shop;
    smith.row = 3;
    smith.p.glass = 2;
    smith.p.honey = 0;
    smith.p.gold = 0;
    shouldFail(&smith);
    smith.p.honey = 1;
    step(&smith, (Cmd){.hit = A});
    assert(!smith.p.glass && !smith.p.honey && smith.p.maul && smith.p.weapon == MAUL);
    assert(smith.save && smith.p.crafting == 20 && valid(&smith.p));
    smith.p.glass = 2;
    smith.p.honey = 1;
    shouldFail(&smith);
    smith.p.maul = 0;
    assert(!valid(&smith.p));
    smith.p.weapon = 0;
    smith.p.flags = 0;
    smith.p.upgrades = 0;
    shouldFail(&smith);
    shop.p.quick = COMB;
    assert(!valid(&shop.p));
    shop.p.quick = NECTAR;
    shop.p.honey = 0;
    collect(&shop, forage);
    collect(&shop, forage);
    assert(shop.p.honey == 1);
    shop.page = PLAY;
    shop.p.clock = 51839;
    step(&shop, (Cmd){0});
    assert(!shop.p.harvest);
    collect(&shop, forage);
    assert(shop.p.honey == 2);
    shop.mana = 100;
    shop.energy = 100;
    consume(&shop, NECTAR);
    assert(shop.p.cordial == 99);
    shop.mana = 8;
    consume(&shop, NECTAR);
    assert(shop.p.cordial == 98 && shop.mana == 100);
    assert(writeSave(0, &shop.p));
    Save saved;
    assert(load(0, &saved) == SLOT_READY && saved.cordial == 98 && saved.upgrades == 3 &&
           saved.quick == NECTAR && saved.glass == 0);
    puts("PASS stock, economy, recipes, equipment, harvest and supply limits");
}

// Use a fresh character and normal interactions from the southern approach.
void marketWalk(void) {
    init(&g);
    press(A);
    press(A);
    go(4, -18);
    use(HERB1);
    go(0, -8);
    go(0, 19);
    go(-2, 19);
    use(SHEPHERD);
    assert(g.p.gold == 10 && !g.p.herbs && !g.p.weapon);
    go(-6, 22.9f);
    landFish();
    assert(g.p.fish == 1);
    Save river;
    assert(load(g.slot, &river) == SLOT_READY && river.catches == 1 &&
           river.longest == g.p.longest && river.fish == 1);
    go(0, 20);
    go(0, -8);
    go(3.7, -8);
    use(TRADER);
    assert(g.shop == SELL && g.page == SHOP);
    mark("troutSale");
    press(A);
    assert(g.p.gold == 14 && !g.p.fish);
    press(LEFT);
    press(DOWN);
    press(A);
    press(DOWN);
    press(A);
    assert(g.p.gold == 6 && g.p.herbs == 1 && g.p.honey == 1);
    press(B);
    go(0, -5);
    go(-6, -3);
    go(-11, 0);
    use(DOOR);
    go(0, 1.6);
    use(HEARTH);
    press(DOWN);
    press(A);
    assert(g.p.cordial == 1 && !g.p.herbs && !g.p.honey);
    mark("cooking");
    press(X);
    assert(g.shopNeeds == 1);
    mark("whereItGrows");
    press(DOWN);
    assert(g.shopNeeds == 2);
    mark("wildComb");
    press(B);
    assert(g.page == SHOP && !g.shopNeeds && g.row == 1 && g.p.cordial == 1);
    press(B);
    press(SELECT);
    press(RIGHT);
    press(Y);
    press(DOWN);
    press(X);
    press(SELECT);
    assert(g.p.quick == NECTAR && g.page == PLAY);
    mark("packed");
    press(START);
    press(UP);
    press(A);
    assert(g.page == TITLE);
    press(A);
    assert(g.page == PLAY && g.p.quick == NECTAR && g.p.gold == 6 && g.p.cordial == 1 &&
           g.p.area == INN);
    use(HEARTH);
    press(DOWN), press(X), press(DOWN), press(A);
    assert(g.page == PLAY && spotPin(&g) == HIVE1);
    go(0, -3.6f);
    use(RETURN);
    assert(spotPin(&g) == HIVE1);
    strollTo(spotPin(&g));
    assert(nearest(&g) == HIVE1);
    mark("onTheHive");
    press(A);
    assert(g.p.honey == 1 && g.p.cordial == 1 && g.p.gold == 6);
    // A second bottle with gathered ingredients. The first load above
    // already verified the paid path before we chose another pin.
    strollTo(HERB2);
    use(HERB2);
    assert(g.p.herbs == 1);
    strollTo(DOOR);
    use(DOOR);
    go(0, 1.6f);
    use(HEARTH);
    press(DOWN);
    press(X);
    mark("anotherBottle");
    press(B);
    press(A);
    assert(g.p.cordial == 2 && !g.p.herbs && !g.p.honey && g.p.gold == 6);
    press(B);
}

void fishingChecks(void) {
    // Same minute and cast count on different days use the same roll.
    Game wet = {.p = {.area = FIELD, .clock = 435 * MINUTE_TICKS}}, dry = wet;
    dry.p.sunrises = 3;
    assert(weatherAt(&wet.p).rain == 1 && weatherAt(&dry.p).rain == 0);
    for (int i = 0; i < 128; i++) {
        wet.p.catches = dry.p.catches = i;
        cast(&wet);
        cast(&dry);
        assert(wet.rod.delay < dry.rod.delay && wet.rod.delay >= 45);
        assert(wet.rod.size >= dry.rod.size && wet.rod.size <= 58);
    }
    wet.p.area = SPINE;
    assert(weatherAt(&wet.p).snow == 1 && !weatherAt(&wet.p).rain);
    wet.p.area = FIELD;
    for (int day = 0; day <= 5; day++) {
        wet.p.sunrises = day;
        for (int i = 0; i < DAY_TICKS; i += MINUTE_TICKS) {
            wet.p.clock = i;
            Weather a = weatherAt(&wet.p);
            passTime(&wet.p, 1);
            Weather b = weatherAt(&wet.p);
            assert(a.rain >= 0 && a.rain <= a.cloud && a.cloud <= 1 && a.wind >= 0 && a.wind <= 1);
            assert(a.sun >= 0 && a.sun <= 1 && fabsf(b.sun - a.sun) < .003f);
        }
    }
    // A rainbow wants a shower that has gone and a sun that hasn't. The day with
    // no shower has none, and neither does the one where it rains into the dark.
    for (int day = 0; day < 5; day++) {
        wet.p.sunrises = day;
        int minutes = 0, afterRain = 0;
        for (int i = 0; i < DAY_TICKS; i += MINUTE_TICKS) {
            wet.p.clock = i;
            Weather w = weatherAt(&wet.p);
            assert(w.bow >= 0 && w.bow <= 1 && (!w.bow || (w.sun > .45f && afterRain)));
            afterRain |= w.rain > .8f;
            minutes += w.bow > .5f;
        }
        assert(day < 3 ? minutes > 45 && minutes < 120 : !minutes);
    }
    wet.p.area = SPINE;
    wet.p.sunrises = 0;
    for (wet.p.clock = 0; wet.p.clock < DAY_TICKS; wet.p.clock += MINUTE_TICKS)
        assert(!weatherAt(&wet.p).bow);
    wet.p.area = FIELD;
    puts("PASS three rainbows in five days, each after its own rain");
    puts("PASS six forecasts, snow on the pass and 128 pairs of dry and rainy casts");
    for (int difficulty = 0; difficulty < 3; difficulty++) {
        Game f = {0};
        f.opt.mode = difficulty;
        resume(&f, (Save){.hp = 100, .x = -6, .z = 23});
        step(&f, (Cmd){.hit = A});
        assert(f.page == ANGLING);
        step(&f, (Cmd){.hit = A});
        assert(f.rod.mode == CASTING);
        for (int i = 0; i < 460; i++)
            step(&f, (Cmd){0});
        assert(f.rod.mode == SLIPPED && f.p.fish == 0);
        step(&f, (Cmd){.hit = A});
        assert(f.rod.mode == CASTING);
        step(&f, (Cmd){.hit = B});
        assert(f.page == PLAY && !f.p.fish && !f.p.catchWait);
        step(&f, (Cmd){.hit = A});
        for (int i = 0; i < 250 && f.rod.mode != BITE; i++)
            step(&f, (Cmd){0});
        assert(f.rod.mode == BITE);
        step(&f, (Cmd){.hit = A, .held = A});
        for (int k = 0; k < 560 && f.rod.mode == REEL; k++) {
            float d = f.rod.trout - f.rod.cursor;
            step(&f, (Cmd){.held = A, .x = clamp(8 * d, -1, 1)});
        }
        assert(f.rod.mode == LANDED && f.p.fish == 1 && f.p.catches == 1 && f.p.longest >= 18 &&
               f.p.longest <= 58 && f.save);
        step(&f, (Cmd){.hit = B});
        step(&f, (Cmd){.hit = A});
        assert(f.page == PLAY && f.p.fish == 1);
        f.p.fish = 99;
        f.p.catchWait = 0;
        step(&f, (Cmd){.hit = A});
        assert(f.page == PLAY && f.p.fish == 99);
        f.p.fish = 0;
        step(&f, (Cmd){.hit = A});
        for (int i = 0; i < 260 && f.rod.mode != REEL; i++)
            step(&f, (Cmd){.held = A, .hit = difficulty && f.rod.mode == BITE ? A : 0});
        assert(f.rod.mode == REEL);
        for (int i = 0; i < 1540; i++)
            step(&f, (Cmd){0});
        assert(f.rod.mode == (difficulty ? SLIPPED : REEL) && !f.p.fish);
    }
}
