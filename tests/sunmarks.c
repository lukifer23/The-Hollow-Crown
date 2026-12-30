#include "pilot.h"
#include "fieldcraft.h"
#include "level.h"
#include <limits.h>
#include <string.h>

static void key(Game *r, unsigned h) {
    step(r, (Cmd){.hit = h, .held = h});
    step(r, (Cmd){0});
}
static void inspect(Game *r, int skill) {
    key(r, SELECT);
    key(r, RIGHT);
    key(r, RIGHT);
    assert(r->bookTab == SKILLS);
    for (int i = 0; i < skill; i++)
        key(r, DOWN);
    key(r, A);
    assert(r->page == SUNMARKS && r->row == skill);
}

static void readLessons(void) {
    Game g = {0};
    resume(&g, (Save){.hp = 100, .z = -27});
    for (int k = 0; k < SKILL_COUNT; k++) {
        int style = fieldStyleFor(k);
        if (k == ARCHERY || k == EXPLORING)
            assert(style == -1);
        else
            assert(style >= 0 && style < FIELD_STYLES && fieldStyles[style].skill == k);
        train(&g, k, nextRank(FIELD_RANK - 1) - 1);
    }
    g.p.sunMark = SLIP_EDGE;
    g.p.moonMark = BELL_WARD;
    assert(g.save); // Ranking up requested a checkpoint before opening the book.
    finishSave(&g);
    assert(!g.save);
    inspect(&g, DEFENSE);
    assert(!g.markLesson && g.markSlot);
    key(&g, Y);
    for (int i = 0; i < SKILL_COUNT; i++) {
        assert(g.page == SUNMARKS && g.markLesson && g.row == (i + DEFENSE) % SKILL_COUNT);
        int slot = g.markSlot;
        key(&g, DOWN);
        key(&g, X);
        key(&g, A);
        assert(g.markSlot == slot && g.p.sunMark == SLIP_EDGE && g.p.moonMark == BELL_WARD);
        assert(!g.save);
        key(&g, RIGHT);
    }
    key(&g, B | A);
    assert(g.page == SUNMARKS && !g.markLesson && g.row == DEFENSE && g.markSlot);
    assert(g.p.moonMark == BELL_WARD && !styleReady(&g.p, HEARTH_GUARD));
    key(&g, Y);
    key(&g, SELECT);
    assert(g.page == PLAY && !g.markLesson);
    inspect(&g, BLADES);
    assert(!g.markLesson && !g.markSlot);
    key(&g, Y);
    key(&g, LEFT);
    key(&g, Y);
    assert(g.page == SUNMARKS && !g.markLesson && g.row == CRAFT);
    key(&g, B);
    assert(g.page == BOOK && g.row == CRAFT);
}

static void socketChecks(void) {
    Game r = {0};
    resume(&r, (Save){.hp = 100, .z = -27});
    for (int i = 0; i < SKILL_COUNT; i++) {
        assert(markSkill(marks[i].id) == i);
        assert(marks[i].id && marks[i].name && marks[i].action && marks[i].tip);
        inspect(&r, i);
        key(&r, A);
        assert(!r.p.sunMark && !r.p.moonMark && r.notice);
        key(&r, B);
        assert(r.page == BOOK && r.row == i);
        key(&r, B);
    }
    assert(!r.attack && !r.dodge && !r.p.sunMark && !r.p.moonMark);
    r.p.sunMark = SLIP_EDGE;
    assert(!valid(&r.p));
    r.p.sunMark = 0;
    for (int i = 0; i < SKILL_COUNT; i++)
        train(&r, i, 5);
    inspect(&r, BLADES);
    key(&r, A);
    assert(r.p.sunMark == SLIP_EDGE && !r.p.moonMark);
    key(&r, RIGHT);
    key(&r, A);
    assert(r.p.sunMark == SLIP_EDGE && r.p.moonMark == AMBER_EYE);
    key(&r, UP);
    key(&r, A);
    assert(r.p.sunMark == AMBER_EYE && r.p.moonMark == SLIP_EDGE);
    key(&r, A);
    assert(!r.p.sunMark && r.p.moonMark == SLIP_EDGE);
    key(&r, RIGHT);
    key(&r, A);
    assert(r.p.sunMark == HEARTHFIRE && r.p.moonMark == SLIP_EDGE && r.save);
    assert(writeSave(0, &r.p));
    Save s = {0};
    assert(load(0, &s) == SLOT_READY && s.sunMark == HEARTHFIRE && s.moonMark == SLIP_EDGE);
    s.moonMark = HEARTHFIRE;
    assert(!valid(&s) && !writeSave(0, &s));
    s.moonMark = 245;
    assert(!valid(&s));
    key(&r, SELECT);
    assert(r.page == PLAY && !r.attack && !r.dodge);
    puts("PASS locked marks, free slot swaps, rejection and reload");
}

static void fieldChecks(void) {
    Game r = {0};
    resume(&r,
           (Save){.hp = 100, .z = -27, .herbs = 3, .honey = 1, .crafting = 5, .exploration = 5});
    inspect(&r, EXPLORING);
    key(&r, A);
    key(&r, RIGHT);
    key(&r, A);
    key(&r, SELECT);
    key(&r, Y);
    for (int t = 0; t < 18; t++)
        step(&r, (Cmd){0});
    key(&r, Y);
    assert(r.y > 1 && r.gait.secondJump && r.gait.updraft);
    float peak = 0, vy = r.vy;
    for (int t = 0; t < 24; t++) {
        step(&r, (Cmd){.hit = Y});
        peak = fmaxf(peak, r.y);
        assert(r.vy < vy);
        vy = r.vy;
    }
    assert(peak > 1.77f && peak < 2);
    key(&r, SELECT);
    key(&r, RIGHT);
    key(&r, Y);
    key(&r, Y);
    assert(r.page == SUPPLIES && r.notice && !r.campKitchen);
    key(&r, SELECT);
    for (int t = 0; t < 45; t++)
        step(&r, (Cmd){0});
    assert(!r.y && !r.gait.secondJump);
    r.fight.conflict = 4;
    key(&r, SELECT);
    key(&r, RIGHT);
    key(&r, Y);
    key(&r, Y);
    assert(r.page == SUPPLIES && !r.campKitchen);
    key(&r, SELECT);
    for (int t = 0; t < 4; t++)
        step(&r, (Cmd){0});
    key(&r, SELECT);
    key(&r, RIGHT);
    key(&r, Y);
    key(&r, DOWN);
    key(&r, Y);
    assert(r.page == SHOP && r.shop == KITCHEN && r.campKitchen);
    key(&r, A);
    key(&r, A);
    assert(r.p.herbs == 1 && r.p.tea == 1 && r.p.honey == 1 && r.p.crafting == 10);
    key(&r, DOWN);
    key(&r, A);
    assert(r.p.cordial == 1 && !r.p.honey && !r.p.herbs);
    key(&r, B);
    assert(r.page == SUPPLIES && !r.campKitchen && r.row == 1);
    puts("PASS second leap, air and combat restrictions, camp recipes and return");
}

static void rest(Game *r, int n) {
    for (int i = 0; i < n; i++)
        step(r, (Cmd){0});
}
static void healing(void) {
    Game r = {0};
    Save p = {
        .hp = 100, .z = -27, .flags = ARMED, .weapon = BOW, .sunMark = HEARTHFIRE, .magic = 5};
    resume(&r, p);
    step(&r, (Cmd){.held = L | R, .hit = R});
    assert(r.shield && !r.attack && r.mana == 100);
    r.p.hp = 54;
    r.mana = 4;
    step(&r, (Cmd){.held = L | R, .hit = R});
    assert(!r.attack && r.mana < 5);
    r.mana = 100;
    step(&r, (Cmd){.held = L | R, .hit = R});
    assert(r.mana == 68 && !r.shield && r.attack && r.fight.action.form == MEND);
    rest(&r, 16);
    assert(r.p.hp == 54 && r.attack);
    step(&r, (Cmd){0});
    assert(r.p.hp == 84 && r.sound == CHIME && r.fight.healing && r.save);
    rest(&r, 40);
    assert(!r.fight.healing && r.p.hp == 84 && r.p.weapon == BOW);
    for (int n = 0; n < PROJECTILES; n++)
        assert(!r.fight.shots[n].left);
    step(&r, (Cmd){.held = L | R, .hit = R});
    rest(&r, 60);
    assert(r.p.hp == 100 && r.p.magic == 5 && r.mana < 60);
}
static void battle(void) {
    Game r = {.opt = {.mode = 1, .assist = 1}};
    Save p = {.hp = 100,
              .z = -5.63f,
              .area = TRAINING,
              .flags = ARMED,
              .weapon = SWORD,
              .sunMark = SLIP_EDGE,
              .blades = 5,
              .moonMark = AMBER_EYE,
              .archery = 5};
    resume(&r, p);
    key(&r, SHOT);
    rest(&r, 14);
    // Distance and technique were fixed on release.
    assert(r.fight.shots[0].amber);
    r.p.moonMark = 0;
    rest(&r, 15);
    assert(r.fight.amount == 28 && r.fight.farShot);
    p.z = -1;
    resume(&r, p);
    key(&r, SHOT);
    rest(&r, 36);
    assert(!r.fight.farShot && r.fight.amount == 16);
    // First retreat. Attack while landing, reaching an opponent beyond 3 m.
    p.z = .09f;
    resume(&r, p);
    key(&r, B);
    rest(&r, 9);
    key(&r, X);
    rest(&r, 3);
    assert(r.fight.action.form == SLIPCUT && r.attack && r.p.z < -2.55f);
    rest(&r, 13);
    assert(r.fight.amount == 29 && r.fight.lastForm == SLIPCUT && r.p.z > -1.5f);
    rest(&r, 31);
    key(&r, X);
    assert(r.fight.action.form == SWEEP_OUT);
    p.area = VAULT;
    p.flags |= OPEN;
    p.puzzle = 3;
    p.x = 6;
    p.z = 3.89f;
    resume(&r, p);
    r.fight.action.slip = 8;
    key(&r, X);
    rest(&r, 19);
    assert(!solid(VAULT, r.p.x, r.p.z, .31f) && r.p.z < 4.8f);
    p.sunMark = BELL_WARD;
    p.defense = 5;
    p.x = 2;
    p.z = 3.5f;
    resume(&r, p);
    r.invul = 0;
    r.mana = 53;
    Enemy *boss = r.enemy + BRASS_KEEPER;
    boss->x = p.x;
    boss->z = p.z + 2;
    boss->aim = PI;
    boss->wind = 1;
    step(&r, (Cmd){.held = L, .hit = L});
    assert(r.fight.ward && r.p.hp == 100 && r.mana > 73 && r.mana < 74);
    fire(&r, BRASS_KEEPER, 0, p.x, p.z + 3.1f, PI, 9, 18);
    rest(&r, 11);
    assert(r.fight.shots[0].left <= 0 && r.fight.ward && r.p.hp == 100);
    rest(&r, 34);
    assert(!r.fight.ward);
}


// Compare the same action at a fixed rank. XP damage has stopped
// increasing before the first test. No opponent grows with the hero.
static void advancedMarks(void) {
    Game t;
    const int xp[] = {400, 550, 1700, 4950};
    for (int k = 0; k <= 3; ++k) {
        Save p = {.hp = 50, .z = -27, .xp = xp[k], .magic = 60, .archery = 60,
                  .exploration = 60, .defense = 60, .flags = ARMED, .weapon = STAFF,
                  .sunMark = HEARTHFIRE, .moonMark = AMBER_EYE};
        int cost = 32 - 4 * k;
        t = (Game){0};
        resume(&t, p);
        t.mana = cost - 1;
        step(&t, (Cmd){.held = L | R, .hit = R});
        char expected[48];
        snprintf(expected, sizeof expected, "Hearthfire needs %d mana", cost);
        assert(!t.attack && !strcmp(t.msg, expected));
        t.mana = cost;
        step(&t, (Cmd){.held = L | R, .hit = R});
        // Travel recovers .16 mana on this tick before the cast.
        assert(t.attack && fabsf(t.mana - .16f) < .0001f && t.fight.action.form == MEND);
        rest(&t, 17);
        assert(t.p.hp == 80 && t.p.xp == xp[k]);

        // The change in reach must affect real shots on both sides
        // of the boundary. Change marks while the arrow is in flight.
        p.area = TRAINING;
        p.weapon = BOW;
        int near = 0;
        for (int far = 0; far <= 1; ++far) {
            p.z = 1.5f - (5 - .5f * k) + (far ? -.05f : .05f);
            resume(&t, p);
            key(&t, SHOT);
            rest(&t, 14);
            assert(t.fight.shots[0].amber && t.fight.shots[0].eye == k);
            t.p.moonMark = 0;
            rest(&t, 20);
            assert(t.fight.amount > 0 && !!t.fight.farShot == far);
            if (far)
                assert(t.fight.amount == near + 12);
            else
                near = t.fight.amount;
        }

        // A perfect guard protects for longer, even if the mark is
        // subsequently taken off. The timed shield still expires.
        p.area = VAULT;
        p.flags |= OPEN;
        p.puzzle = 3;
        p.x = 2;
        p.z = 3.5f;
        p.sunMark = BELL_WARD;
        resume(&t, p);
        t.invul = 0;
        Enemy *boss = t.enemy + BRASS_KEEPER;
        boss->x = p.x;
        boss->z = p.z + 2;
        boss->aim = PI;
        boss->wind = 1;
        step(&t, (Cmd){.held = L, .hit = L});
        int time = 42 + k * 15;
        assert(t.fight.ward == time && t.fight.wardStart == time);
        t.p.sunMark = 0;
        rest(&t, time - 8);
        fire(&t, BRASS_KEEPER, 0, p.x, p.z + 2.27f, PI, 9, 18);
        rest(&t, 7);
        assert(t.fight.ward == 1 && t.fight.shots[0].left <= 0 && t.p.hp == 50);
        rest(&t, 1);
        assert(!t.fight.ward);

        float costs[3];
        for (int i = 0; i < 3; ++i) {
            Save walker = {.hp = 100, .z = -27, .xp = xp[k], .exploration = 60,
                           .sunMark = i ? UPDRAFT : 0};
            resume(&t, walker);
            if (i == 2) {
                key(&t, Y);
                rest(&t, 15);
                key(&t, Y);
                assert(t.gait.secondJump);
            }
            t.energy = 60;
            for (int j = 0; j < 12; ++j)
                step(&t, (Cmd){.z = 1, .held = SPRINT});
            costs[i] = 60 - t.energy;
            assert(costs[i] > 0 && t.p.z > walker.z);
        }
        assert(fabsf(costs[1] / costs[0] - (1 - .08f * k)) < .001f);
        assert(fabsf(costs[2] / costs[0] - (1 - .16f * k)) < .001f);
        printf("Level %d, rank four, mend %d, bow %.1f, ward %d ticks, sprint %.2f / %.2f / %.2f\n",
               travelerLevel(&p), cost, amberRange(k), time, costs[0], costs[1], costs[2]);
    }
    puts("PASS mana at the threshold, landing range, ward expiry and paid sprint on both leaps");
}

static void laterPractice(void) {
    const int xp[] = {0, 449, 549, 550, 1699, 1700, 4949, 4950, MAX_XP};
    for (int i = 0; i < COUNT(xp); ++i)
        for (int skill = 0; skill < SKILL_COUNT; ++skill)
            for (int n = 0; n <= 100; ++n) {
                static Game t;
                t.p = (Save){.hp = 100, .z = -27, .xp = xp[i]};
                train(&t, skill, n);
                int top = (n >= 100 && xp[i] >= 1700) || (n >= 60 && xp[i] >= 4950);
                int expect = top && skill != CRAFT ? 3 : n >= 35 && xp[i] >= 1700 ? 2 :
                             n >= 15 && xp[i] >= 550;
                assert(markDepth(&t.p, skill) == expect && !wornDepth(&t.p, skill));
                if (n >= 5) {
                    t.p.moonMark = marks[skill].id;
                    assert(validMarks(&t.p) && wornDepth(&t.p, skill) == expect);
                    assert(!wornDepth(&t.p, (skill + 1) % SKILL_COUNT));
                }
                assert(experienceBonus(&t.p) == (i ? 16 : 0));
            }
    Game t = {0};
    resume(&t, (Save){.hp = 100, .z = -27, .xp = 1699, .crafting = 60, .magic = 35,
                     .moonMark = POCKET_STOVE});
    gainExperience(&t.p, 1);
    growthFromXP(&t, 1699);
    assert(t.skillTimer && t.growthNotice && t.skillUp == CRAFT);
    t.skillTimer = 0;
    growthFromXP(&t, 1700);
    assert(!t.skillTimer);
    gainExperience(&t.p, INT_MAX);
    train(&t, EXPLORING, INT_MAX);
    assert(t.p.xp == MAX_XP && travelerLevel(&t.p) == 2000 && t.p.exploration == 100);
    gainExperience(&t.p, -1);
    train(&t, EXPLORING, -1);
    assert(t.p.xp == MAX_XP && valid(&t.p) && t.p.exploration == 100 && !t.p.blades);
    assert(writeSave(1, &t.p));
    Save old;
    assert(load(1, &old) == SLOT_READY && markDepth(&old, EXPLORING) == 3);
    resume(&t, old);
    assert(!t.skillTimer && !wornDepth(&t.p, EXPLORING));
    inspect(&t, EXPLORING);
    key(&t, SHOT | A);
    for (int i = 0; i < SKILL_COUNT; ++i) {
        assert(t.page == SUNMARKS && t.markGrowth && t.row == (EXPLORING + i) % SKILL_COUNT);
        key(&t, X);
        key(&t, UP);
        key(&t, A);
        key(&t, Y);
        assert(!t.p.sunMark && t.p.moonMark == POCKET_STOVE && !t.markLesson && !t.save);
        key(&t, RIGHT);
    }
    key(&t, B | A);
    assert(t.page == SUNMARKS && !t.markGrowth && !t.p.sunMark);
    key(&t, A);
    assert(wornDepth(&t.p, EXPLORING) == 3 && wornDepth(&t.p, CRAFT) == 2);
    key(&t, Y);
    key(&t, SHOT);
    key(&t, B);
    assert(t.markLesson && !t.markGrowth);
    key(&t, SHOT);
    key(&t, SELECT);
    assert(t.page == PLAY && !t.markLesson && !t.markGrowth);
    puts("PASS 5454 rank and XP boundaries, peaceful maximum, two slots and a return from lessons");
}

// These are the actual offers. A full pack is a refusal, even if the
// player could afford the ingredients several times over.
static void oldPot(void) {
    Save east = {.hp = 100, .area = OWLHOLD, .z = -6, .knock = ENTERED_BOUGH, .hold = HOLD_BITS,
                 .march = ENTERED_MARCH | ROW_SET | ANSWERED_BLUE | MARKET_SET | MET_POLLARD,
                 .xp = 4950, .crafting = 60, .moonMark = POCKET_STOVE, .fish = 2, .herbs = 3,
                 .marchCatch = {1, 1}, .marchBest = {waters[QUAY_WATER].low, waters[STEP_WATER].low},
                 .hushfins = 1, .eels = 1};
    assert(valid(&east) && learnedSoup(&east) && stallRows(&east, KITCHEN) == 6);
    Game t = {0};
    t.p = east;
    t.p.march &= ~MET_POLLARD;
    assert(stallRows(&t.p, KITCHEN) == 5 && markDepth(&t.p, CRAFT) == 2);
    assert(tradeProblem(&t.p, KITCHEN, 5));
    t.p = east;
    t.p.eels = t.p.marchCatch[1] = t.p.marchBest[1] = 0;
    assert(valid(&t.p) && stallRows(&t.p, KITCHEN) == 5);
    assert(stalls[SOUP_BOAT].deals == stalls[KITCHEN].deals + 5);
    for (int row = 3; row <= 5; ++row) {
        const Deal *d = stalls[KITCHEN].deals + row;
        openShop(&t, KITCHEN);
        t.p = east;
        t.p.moonMark = 0;
        t.row = row;
        trading(&t, (Cmd){.hit = A | X});
        assert(!t.shopNeeds && !t.row && !t.p.tea && t.p.herbs == 3);
        t.p = east;
        t.row = row;
        t.save = 0;
        assert(changeStock(&t.p, d->item, 99));
        Save before = t.p;
        trading(&t, (Cmd){.hit = A});
        assert(!t.save && !memcmp(&before, &t.p, sizeof before));
        assert(changeStock(&t.p, d->item, -1));
        for (int j = 0; j < COUNT(d->needs) && d->needs[j].count; ++j) {
            assert(changeStock(&t.p, d->needs[j].item, -1));
            before = t.p;
            trading(&t, (Cmd){.hit = A});
            assert(!t.save && !memcmp(&before, &t.p, sizeof before));
            trading(&t, (Cmd){.hit = X | A});
            assert(t.shopNeeds == j + 1);
            trading(&t, (Cmd){.hit = B | A});
            assert(!t.shopNeeds && !memcmp(&before, &t.p, sizeof before));
            assert(changeStock(&t.p, d->needs[j].item, 1));
        }
        trading(&t, (Cmd){.hit = A});
        assert(t.save && stock(&t.p, d->item) == 99 && t.p.crafting == 65 && valid(&t.p));
        t.save = 0;
        for (int j = 0; j < COUNT(d->needs) && d->needs[j].count; ++j)
            assert(!stock(&t.p, d->needs[j].item));
        trading(&t, (Cmd){.hit = A});
        assert(!t.save && stock(&t.p, d->item) == 99 && t.p.crafting == 65);
        Save after;
        assert(writeSave(2, &t.p) && load(2, &after) == SLOT_READY);
        assert(stock(&after, d->item) == 99 && learnedSoup(&after) && wornDepth(&after, CRAFT) == 3);
    }
    puts("PASS three stove alternatives, Pollard, stale row, supplies, short, full, exact, retry and reload");
}

void markChecks(void) {
    readLessons();
    healing();
    battle();
    puts("PASS Hearthfire, Bell Ward, Amber Eye distance, buffered Slipcut and cover");
    socketChecks();
    fieldChecks();
    laterPractice();
    oldPot();
    advancedMarks();
}
