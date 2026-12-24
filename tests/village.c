#include "pilot.h"

void viewSwitch(void) {
    press(START);
    for (int j = 0; j < 4; j++)
        press(DOWN);
    press(A);
    assert(g.page == OPTIONS);
    for (int j = 0; j < 3; j++) // Up past the two for small hands
        press(UP);
    press(A);
    press(B);
    press(B);
    assert(g.page == PLAY);
}
static void talk(int id, const char *name) {
    assert(nearest(&g) == id);
    press(A);
    assert(g.page == TALK && g.dialog == id);
    mark(name);
    press(B);
}

void runVillage(void) {
    init(&g);
    press(A);
    assert(g.page == CREATE);
    press(A);
    go(0, -22);
    look(10, -12, -.065f);
    mark("cottage");
    viewSwitch();
    assert(g.opt.firstPerson);
    go(-.28f, -15.31f);
    look(-4, -14, .138f);
    mark("apprentice");
    go(-2.5f, -15);
    talk(PIP, "pip");
    go(0, -10);
    look(5, -8, .14f);
    mark("market");
    go(1.1f, -8.7f);
    look(5, -8, .125f);
    for (int i = 0; i < 159 && (g.tick + 38) % 159 != 46; ++i)
        cmd((Cmd){0});
    mark("toss");
    go(3.7f, -8);
    for (int i = 0; i < 34; i++)
        cmd((Cmd){0});
    mark("welcome");
    talk(TRADER, "vico");
    use(TRADER);
    assert(g.page == SHOP);
    mark("stall");
    press(RIGHT);
    mark("selling");
    press(B);
    go(0, -6);
    look(-3, 1, -.164f);
    mark("bell");
    go(-4, -4);
    look(-12, 2, -.155f);
    mark("inn");
    look(-8, 0, .115f);
    mark("supper");
    viewSwitch();
    assert(!g.opt.firstPerson);
    go(-7, -1);
    talk(INNKEEPER, "marn");
    go(-11, .45f);
    use(DOOR);
    assert(g.p.area == INN);
    mark("kettle");
    go(0, 1.6);
    look(0, 3.5f, .042f);
    mark("hearth");
    use(HEARTH);
    press(DOWN);
    mark("recipes");
    press(B);
    go(0, -3.6);
    use(RETURN);
    go(-6, -2.3f);
    go(0, -3);
    talk(KEEPER, "bellkeeper");
    look(7, 1, -.026f);
    mark("forge");
    viewSwitch();
    go(2.92f, 1.95f);
    look(7.12f, 1.544f, .107f);
    for (int t = 0; t < 300 && g.tick % 288 != 50; t++)
        cmd((Cmd){0});
    assert(g.tick % 288 == 50);
    mark("lift");
    while (g.tick % 288 < 60)
        cmd((Cmd){0});
    mark("fall");
    while (g.tick % 288 < 66)
        cmd((Cmd){0});
    assert(g.sound == TONGS);
    mark("clang");
    for (int i = 0; i < 6; i++)
        cmd((Cmd){0});
    mark("embers");
    go(4.54f, 4.61f);
    look(7.09f, 1.36f, .126f);
    while (g.tick % 288 != 125)
        cmd((Cmd){0});
    mark("raised");
    for (int t = 0; t < 22; t++)
        cmd((Cmd){0});
    mark("strike");
    viewSwitch();
    go(6, 0);
    use(SMITH);
    use(SMITH);
    press(DOWN);
    mark("upgrades");
    press(B);
    press(SELECT);
    press(RIGHT);
    press(Y);
    mark("supplies");
    press(SELECT);
    go(0, 4);
    viewSwitch();
    go(-2.22f, 8.19f);
    look(-6, 10, .126f);
    mark("bouquet");
    go(-5, 9.5f);
    talk(HEALER, "ivi");
    go(0, 11);
    go(.01f, 14.89f);
    look(4, 16, .112f);
    mark("book");
    go(3, 15.8f);
    talk(SAGE, "una");
    go(-2, 19);
    talk(SHEPHERD, "len");
    go(-1.525f, 19.46f);
    look(2, 22, .09f);
    mark("watch");
    go(0, 22);
    // Fen passes on the way to the river. Let her reach the bank.
    for (int i = 0; i < 360 && g.folk[GUARD].at.x < 10; ++i)
        cmd((Cmd){0});
    assert(g.folk[GUARD].at.x >= 10);
    go(6.4f, 22.03f);
    look(10.1f, 22, .098f);
    for (int i = 0; i < 460 && sinf(.826f * (g.poseTime * DT + GUARD * 3.75f)) < .76f; ++i)
        cmd((Cmd){0});
    mark("glass");
    viewSwitch();
    go(8.72f, 22.1f);
    talk(GUARD, "fen");
    go(1, 22);
    look(-6, 24, .1f);
    mark("bank");
    go(-6, 23);
    landFish();
    go(0, 21);
    go(0, 32.5f);
    go(1.96f, 39);
    look(-9, 42, .125f);
    mark("wilds");
    resumeTrip();
    assert(g.page == PLAY && g.p.catches == 1 && g.p.fish == 1);
}
