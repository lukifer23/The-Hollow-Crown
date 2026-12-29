#include "pilot.h"
#include "fieldcraft.h"

static void rest(int n) {
    while (n-- > 0)
        cmd((Cmd){0});
}

static void wear(int skill, int socket) {
    for (int i = 0; i < SKILL_COUNT && g.row != skill; i++)
        press(RIGHT);
    assert(g.row == skill && rank(&g.p, skill));
    if (g.markSlot != socket)
        press(DOWN);
    if ((socket ? g.p.moonMark : g.p.sunMark) != marks[skill].id)
        press(A);
    assert((socket ? g.p.moonMark : g.p.sunMark) == marks[skill].id);
}

static void pair(int a, int b, const char *snap) {
    press(SELECT);
    press(RIGHT);
    press(RIGHT);
    assert(g.bookTab == SKILLS);
    for (int i = 0; i < a; i++)
        press(DOWN);
    press(A);
    assert(g.page == SUNMARKS);
    wear(a, 0);
    if (a == BLADES)
        mark("sunset");
    wear(b, 1);
    rest(20);
    mark(snap);
    press(B);
    assert(g.page == BOOK && g.row == b);
    if (a == BLADES)
        mark("ranks");
    press(B);
}
static void reopen(void) {
    press(START);
    press(UP);
    press(A);
    assert(g.page == TITLE);
    press(A);
    assert(g.page == PLAY && valid(&g.p));
}

static void exercises(void) {
    earnFeathers(false);
    pair(BLADES, ARCHERY, "amber");
    reopen();
    assert(g.p.sunMark == SLIP_EDGE && g.p.moonMark == AMBER_EYE);
    go(0, .39f);
    look(0, 1.5f, .14f);
    press(B);
    rest(7);
    mark("retreat");
    press(X);
    rest(13);
    mark("rising");
    rest(19);
    assert(g.fight.lastForm == SLIPCUT && g.fight.amount >= 29);
    go(0, -5.6f);
    look(0, 1.5f, .112f);
    press(SHOT);
    rest(16);
    mark("gilt");
    rest(13);
    assert(g.fight.farShot);
    mark("distance");
    pair(SORCERY, DEFENSE, "ward");
    go(0, -1);
    Enemy *captain = g.enemy + CAPTAIN;
    for (int i = 0; i < 260 && captain->wind != 5; i++)
        cmd((Cmd){0});
    assert(captain->wind == 5);
    for (int i = 0; i < 13; i++)
        cmd((Cmd){.hit = i ? 0 : L, .held = L});
    assert(g.fight.ward);
    markHeld("resound", (Cmd){.held = L});
    go(0, -8.5f);
    use(WATCH_EXIT);
}
static void onTheRoad(void) {
    go(6.6f, 11.8f);
    go(6.6f, 7.6f); // Round the bandstand
    go(4, 3.6f);
    go(0, 4);
    go(0, -8);
    go(3.7f, -8);
    use(TRADER);
    assert(g.page == SHOP && g.shop == BUY);
    press(DOWN);
    for (int i = 0; i < 4; i++)
        press(A);
    assert(!g.p.gold && g.p.herbs == 4);
    press(B);
    go(0, -5);
    go(-6, -3);
    go(-11, 0);
    use(DOOR);
    go(0, 1.6f);
    use(HEARTH);
    press(A);
    assert(g.p.herbs == 2 && g.p.crafting >= 5);
    press(B);
    go(0, -3.5f);
    use(RETURN);
    go(-6, -3);
    go(0, -6);
    pair(EXPLORING, CRAFT, "stove");
    look(0, 15, .17f);
    // Turn along the street, then jump again at the top of the arc.
    for (int i = 0; i < 13; i++)
        cmd((Cmd){.z = .22f});
    press(Y);
    rest(18);
    press(Y);
    rest(9);
    assert(g.gait.updraft && g.y > 1.47f);
    mark("leap");
    rest(49);
    press(SELECT);
    press(RIGHT);
    press(Y);
    mark("bag");
    press(Y);
    assert(g.campKitchen && g.page == SHOP);
    mark("recipe");
    press(A);
    assert(g.p.tea == 4 && !g.p.herbs);
    mark("brew");
    press(B);
    press(SELECT);
    reopen();
    assert(g.p.tea == 4 && !g.p.herbs && g.p.sunMark == UPDRAFT && g.p.moonMark == POCKET_STOVE);
}
static void inTheWoods(void) {
    pair(SORCERY, DEFENSE, "kindness");
    go(0, 33);
    look(4, 46, .23f);
    go(2, 40);
    for (int i = 0; i < 270 && g.p.hp == 100; i++)
        cmd((Cmd){0});
    assert(g.p.hp < 100);
    mark("wounded");
    for (int i = 0; i < 6; i++)
        cmd((Cmd){.hit = i ? 0 : L, .held = L});
    cmd((Cmd){.held = L | R, .hit = R});
    rest(14);
    assert(g.attack && g.fight.action.form == MEND && g.p.hp < 100);
    mark("drawn");
    rest(18);
    assert(g.p.hp == 100 && g.fight.healing);
    mark("restored");
    for (int i = 0; i < 196 && g.enemy[ROAD_HOUND].hp > 0; i++)
        cmd((Cmd){.held = X});
    assert(g.p.flags & WOOD);
    // The hound can still land a second hit as we recover from the cast.
    if (g.p.hp < 100) {
        for (int j = 0; j < 92 && (g.attack || g.cool); j++)
            cmd((Cmd){0});
        cmd((Cmd){.hit = R, .held = L | R});
        rest(45);
    }
    assert(g.p.hp == 100);
    reopen();
    assert(g.p.sunMark == HEARTHFIRE && g.p.moonMark == BELL_WARD && g.p.tea == 4 && g.p.gold == 8);
    mark("road");
}

// Two old marks together, after the last letter. Test a quiet
// demonstration at home; the opening in a fight has its own checks.
void twoOldMarks(void) {
    assert(g.p.area == FIELD && g.p.weapon == SWORD && !g.p.riding);
    int gold = g.p.gold, xp = g.p.xp;
    pair(CRAFT, SORCERY, "twoOldMarks");
    assert(styleReady(&g.p, GREENWRIGHT));
    press(START);
    press(SPRINT);
    press(R);
    press(DOWN);
    press(DOWN);
    press(A);
    press(A);
    assert(g.p.weapon == STAFF && styleReady(&g.p, LANTERN_KEEPER));
    press(SPRINT);
    press(LEFT);
    mark("rootLesson");
    press(LEFT);
    mark("lightLesson");
    press(B);
    press(B);
    press(B);
    assert(g.page == PLAY);
    cmd((Cmd){.held = L | Y, .hit = Y});
    rest(55);
    assert(keepLight(&g));
    mark("glassPetals");
    cmd((Cmd){.held = L | WONDER, .hit = WONDER});
    rest(32);
    assert(keepRoots(&g) && keepLight(&g));
    mark("rootsAndGlass");
    press(START);
    press(SPRINT);
    press(R);
    press(UP);
    press(UP);
    press(A);
    press(A);
    press(B);
    press(B);
    assert(g.page == PLAY && g.p.weapon == SWORD && !keepLight(&g));
    resumeTrip();
    assert(styleReady(&g.p, GREENWRIGHT) && !keepLight(&g) && !keepRoots(&g));
    assert(g.p.xp == xp && g.p.gold == gold);
}

void inscribeWalk(void) {
    exercises();
    onTheRoad();
    inTheWoods();
    puts("PASS all six sunmarks from a new arrival through three reloads");
}
