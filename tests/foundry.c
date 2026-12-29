#include "pilot.h"
#include "platform.h"
#include "fieldcraft.h"

static void waitTicks(int n) {
    while (n-- > 0)
        cmd((Cmd){0});
}

static void smithing(void) {
    init(&g);
    press(A);
    press(RIGHT);
    press(DOWN);
    press(LEFT);
    press(DOWN);
    press(RIGHT);
    press(RIGHT);
    press(A);
    // The lamp pays for every ingredient, without drawing a weapon.
    go(4, -18);
    use(HERB1);
    go(0, -6);
    go(-6, -4);
    use(HERB2);
    go(0, -4);
    go(0, 19);
    go(-2.2f, 19);
    use(SHEPHERD);
    go(-7.93f, 20.812f);
    use(BURROW);
    go(-10, 21);
    go(-14, 17);
    use(HERB3);
    go(-19.63f, 19);
    use(LANTERN);
    assert(g.p.gold == 28 && !g.p.weapon);
    mark("reward");
    go(-14, 17);
    go(-10, 21);
    go(0, 20);
    go(0, -8);
    go(3.7f, -8);
    use(TRADER);
    press(DOWN);
    press(DOWN);
    press(A);
    press(DOWN);
    press(A);
    press(A);
    mark("purchase");
    assert(g.p.honey == 1 && g.p.glass == 2 && g.p.gold == 1);
    press(B);
    go(0, -5);
    go(6, .2f);
    use(SMITH);
    press(LEFT);
    assert(g.p.weapon == STAFF);
    press(RIGHT);
    assert(g.p.weapon == SWORD);
    use(SMITH);
    press(UP);
    assert(g.page == SHOP && g.row == 3);
    mark("ingredients");
    press(X);
    assert(g.shopNeeds && g.p.glass == 2 && g.p.honey);
    mark("beforeCasting");
    press(B);
    assert(g.page == SHOP && !g.p.maul && g.row == 3);
    waitTicks(37);
    press(A);
    assert(g.p.maul && g.p.weapon == MAUL && !g.p.glass && !g.p.honey);
    mark("cast");
    waitTicks(40);
    press(B);
    press(RIGHT);
    assert(g.p.weapon == SWORD);
    press(SELECT);
    press(RIGHT);
    press(UP);
    assert(g.page == BOOK && g.bookTab == PACK && g.row == 3);
    mark("compare");
    press(A);
    mark("maul");
    waitTicks(35);
    for (int t = 0; t < 32; t++)
        cmd((Cmd){.turn = 1});
    mark("inlay");
    float energy = g.energy;
    press(X);
    assert(g.lesson.form == SWING_BELL);
    waitTicks(15);
    mark("arc");
    waitTicks(28);
    press(RIGHT);
    assert(g.lesson.form == GREAT_TOLL);
    waitTicks(23);
    mark("head");
    waitTicks(8);
    mark("drop");
    waitTicks(5);
    mark("peal");
    waitTicks(34);
    press(B);
    assert(g.p.weapon == MAUL && !g.attack && g.energy == energy);
    press(SELECT);
    press(START);
    press(UP);
    press(A);
    assert(g.page == TITLE);
    init(&g);
    press(A);
    assert(g.page == PLAY && g.p.maul && g.p.weapon == MAUL && g.p.gold == 1);
}
static void heavy(bool visor) {
    cmd((Cmd){.hit = X, .held = X});
    assert(g.attack && g.attackId == MAUL);
    for (int n = 0; g.attack && n < forms[GREAT_TOLL].duration; n++) {
        // The camera may need an extra tick to finish a captured frame.
        int now = forms[g.fight.action.form].duration - g.attack + 1;
        Cmd c = {.held = now <= 23 ? X : 0};
        cmd(c);
        assert(forms[g.fight.action.form].duration - g.attack == now);
        if (now == 19)
            markHeld(visor ? "nearLift" : "lift", c);
        if (now == 27)
            mark(visor ? "nearTop" : "top");
        if (now == 32)
            mark(visor ? "nearFall" : "fall");
        if (now == 34)
            mark(visor ? "nearClang" : "clang");
        if (now == 39)
            mark(visor ? "nearRing" : "ring");
    }
    assert(!g.attack && g.fight.action.clearNote);
    waitTicks(28);
}
// From the first maul, no supplied ranks, spell lessons or spare fittings.
// Work up to a steady brace on the next road and read the page as it changes.
static void takeTheWeight(void) {
    go(0, 33);
    go(-6, 34);
    go(-11.5f, 39);
    look(-15, 49, .26f);
    go(-12.4f, 44.7f);
    Enemy *e = g.enemy + CACHE_STONE;
    const Cmd hold = {.held = L};
    for (int tick = 0; tick < 2000 && rank(&g.p, DEFENSE) < FIELD_RANK; tick++)
        cmd((Cmd){.held = L, .hit = tick ? 0 : L});
    assert(g.page == PLAY && rank(&g.p, DEFENSE) == FIELD_RANK && !g.fight.action.counter);
    press(SELECT);
    press(RIGHT);
    press(RIGHT);
    assert(g.bookTab == SKILLS);
    for (int i = 0; i < DEFENSE; i++)
        press(DOWN);
    press(A);
    assert(g.page == SUNMARKS && g.row == DEFENSE && !g.markSlot);
    mark("stillInTheBox");
    press(Y);
    assert(g.markLesson && !styleReady(&g.p, HEARTH_GUARD));
    mark("missingWard");
    // Read every other lesson without putting anything on. The imp
    // still has its blow in hand when we get back.
    static const char *const names[SKILL_COUNT] = {
        [EXPLORING] = "overTheHedge", [CRAFT] = "atTheNursery", [BLADES] = "askJoss",
        [ARCHERY] = "looseTheString", [SORCERY] = "pansToPolish",
    };
    for (int i = 1; i <= SKILL_COUNT; i++) {
        press(RIGHT);
        assert(g.markLesson && g.row == (DEFENSE + i) % SKILL_COUNT && !g.p.sunMark && !g.p.moonMark);
        if (g.row != DEFENSE)
            mark(names[g.row]);
    }
    press(B);
    press(A);
    press(Y);
    assert(g.markLesson && styleReady(&g.p, HEARTH_GUARD));
    mark("oneEarlyBlock");
    press(Y);
    press(B);
    press(B);
    assert(g.page == PLAY && styleReady(&g.p, HEARTH_GUARD));
    press(START);
    press(SPRINT);
    press(R);
    press(SPRINT);
    mark("theMaulNow");
    press(RIGHT);
    mark("takeTheWeight");
    press(B);
    press(B);
    press(B);
    int hp = g.p.hp;
    for (int tick = 0; tick < 360 && !g.fight.action.counter; tick++)
        cmd((Cmd){.held = L, .hit = tick ? 0 : L});
    assert(g.fight.action.counter == BRACE_REPLY && g.p.hp < hp && !e->stun);
    markHeld("myTurn", hold);
    cmd((Cmd){.hit = X, .held = X});
    assert(g.fight.action.form == RIPOSTE && g.attack);
    markHeld("replySpent", (Cmd){.held = X});
    for (int tick = 0; tick < 200 && e->hp; tick++)
        cmd((Cmd){.held = X});
    assert((g.p.cleared & 1) && g.p.gold == 16 && g.p.xp == 128);
    waitTicks(88);
    resumeTrip();
    assert(styleReady(&g.p, HEARTH_GUARD));
    mark("guardRemembered");
}

void foundryWalk(void) {
    smithing();
    go(4, 3.6f);
    go(6.6f, 7.6f); // Round the bandstand
    go(6.6f, 11.8f);
    go(11.7f, 11.8f);
    go(17, 11.8f);
    use(WATCH_DOOR);
    assert(g.p.area == TRAINING);
    look(0, 1.5f, .147f);
    waitTicks(134);
    mark("ready");
    press(X);
    waitTicks(14);
    mark("light");
    waitTicks(32);
    heavy(false);
    viewSwitch();
    mark("near");
    press(X);
    waitTicks(16);
    mark("nearCut");
    waitTicks(32);
    heavy(true);
    viewSwitch();
    go(0, -8.5f);
    use(WATCH_EXIT);
    go(4, 11.8f);
    go(0, 20);
    go(0, 32.5f);
    look(4, 46, .19f);
    // Stop at the river before the sprint into the woods.
    waitTicks(83);
    mark("wood");
    go(3, 41.9f);
    cmd((Cmd){.held = X, .hit = X});
    for (int i = 0; i < 23; i++)
        cmd((Cmd){.held = X});
    markHeld("hunt", (Cmd){.held = X});
    waitTicks(10);
    mark("hound");
    assert(g.fight.action.clearNote);
    assert((g.p.flags & WOOD) && g.enemy[ROAD_HOUND].fading && !hostile(&g, ROAD_HOUND));
    waitTicks(10);
    mark("bowed");
    waitTicks(8);
    mark("stilled");
    waitTicks(12);
    mark("fireflies");
    waitTicks(22);
    assert(!g.enemy[ROAD_HOUND].fading && g.p.gold == 9);
    mark("silence");
    press(START);
    press(UP);
    press(A);
    init(&g);
    press(A);
    assert(g.p.flags & WOOD && g.p.maul && g.p.weapon == MAUL);
    mark("again");
    assert(verifyRun(&g, "beforeGuard"));
    takeTheWeight();
}
