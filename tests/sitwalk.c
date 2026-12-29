#include "charge.h"
#include "fieldcraft.h"

static void page(int tab) {
    assert(g.page == PORTRAIT_PAGE && g.portrait.tab == tab);
}

static void sit(void) {
    assert(g.page == PLAY);
    press(START);
    assert(g.page == PAUSE);
    press(SPRINT);
    page(PORTRAIT_SELF);
}

static void leave(void) {
    press(B);
    assert(g.page == PAUSE);
    press(B);
    assert(g.page == PLAY);
}

// A short trip to Talla. The portrait works before the first sword.
void fittingWalk(void) {
    init(&g);
    press(A);
    press(A);
    press(START);
    mark("littlestFrame");
    press(SPRINT);
    page(PORTRAIT_SELF);
    mark("newCoat");
    press(R);
    press(A);
    page(PORTRAIT_GEAR);
    assert(!g.portrait.confirm && !g.p.weapon);
    mark("twoEmptyHands");
    press(SPRINT);
    assert(g.portrait.study == 1);
    mark("beforeTheForge");
    press(B);
    page(PORTRAIT_GEAR);
    assert(!g.portrait.study && !g.p.weapon);
    leave();
    go(0, -9);
    go(0, -2);
    use(KEEPER);
    go(6, 0);
    use(SMITH);
    assert(g.p.weapon == SWORD);
    sit();
    press(R);
    page(PORTRAIT_GEAR);
    mark("oakHandle");
    press(SPRINT);
    mark("firstBalance");
    press(RIGHT);
    mark("braced");
    press(DOWN);
    mark("onGlass");
    press(DOWN);
    mark("inThePool");
    press(DOWN);
    mark("stayInReach");
    assert(g.portrait.study == 5);
    press(RIGHT);
    assert(g.portrait.study == 1);
    press(LEFT);
    assert(g.portrait.study == 5);
    press(SPRINT);
    assert(!g.portrait.study);
    press(DOWN);
    cmd((Cmd){.turn = -.61f});
    mark("bowPlease");
    int trial = g.portrait.row;
    press(SPRINT);
    mark("firstBowHit");
    press(A);
    press(X);
    press(Y);
    press(R);
    page(PORTRAIT_GEAR);
    assert(!g.portrait.confirm && g.portrait.study == 1 && g.portrait.row == trial);
    press(B);
    assert(!g.portrait.study && g.portrait.row == trial);
    assert(g.p.weapon == SWORD);
    press(A);
    assert(g.portrait.confirm);
    mark("keepBoth");
    press(SPRINT);
    assert(g.portrait.confirm && !g.portrait.study);
    press(B);
    page(PORTRAIT_GEAR);
    assert(!g.portrait.confirm && g.p.weapon == SWORD);
    press(DOWN);
    mark("staffPlease");
    press(UP);
    press(A);
    press(A);
    assert(!g.portrait.confirm && g.p.weapon == BOW);
    mark("bowInHand");
    press(R);
    page(PORTRAIT_SKILLS);
    press(DOWN);
    mark("keepPracticing");
    press(A);
    mark("readEye");
    press(B);
    press(R);
    page(PORTRAIT_MAGIC);
    mark("aFirstHand");
    for (int hand = 0; hand < HANDS; ++hand) {
        press(A);
        assert(g.portrait.row == hand && !g.portrait.detail);
        press(DOWN);
    }
    press(R);
    page(PORTRAIT_ROAD);
    mark("oneMorning");
    press(R);
    press(A);
    mark("closerPlease");
    for (int j = 0; j < 32; ++j)
        cmd((Cmd){.turn = -.51f});
    mark("aProfile");
    press(B);
    press(X);
    assert(g.page == WORKSHOP && g.bench.mode == BENCH_ROLL && rollTrouble(&g));
    press(A);
    assert(!g.p.spare);
    press(B);
    page(PORTRAIT_SELF);
    leave();
    resumeTrip();
    assert(g.p.weapon == BOW && !g.p.spare);
    go(0, 12);
    go(-19, 12);
    strollTo(DROVE_SIGN);
    use(DROVE_SIGN);
    use(DROVE_SIGN);
    assert(g.p.area == TOOTH_GAP && g.p.drove == DROVE_HEARD && g.p.tracked == Q_BELL);
    go(0, -11.72f);
    look(0, 5, .15f);
    go(0, -8.2f);
    assert(inDanger(&g.p) && screened(&g, WATTLE_FOE));
    // The portrait must not make changing weapons safer than the pack.
    int hp = g.enemy[WATTLE_FOE].hp;
    sit();
    press(R);
    press(UP);
    assert(gearTrouble(&g));
    mark("noChanging");
    press(A);
    assert(!g.portrait.confirm && g.p.weapon == BOW);
    leave();
    assert(g.enemy[WATTLE_FOE].hp == hp);
    for (int j = 0; j < 42; ++j)
        cmd((Cmd){.held = L | SHOT, .hit = j ? 0 : L | SHOT});
    assert(drawing(&g) && g.fight.action.tension == STRING_POWER);
    markHeld("tryTheString", (Cmd){.held = L | SHOT});
    for (int j = 0; j < 40 && g.enemy[WATTLE_FOE].hp == hp; ++j)
        cmd((Cmd){0});
    if (g.enemy[WATTLE_FOE].hp >= hp || !g.enemy[WATTLE_FOE].stun)
        fprintf(stderr, "Wattle after shot %d from %d. Stun %d. %s\n",
                g.enemy[WATTLE_FOE].hp, hp, g.enemy[WATTLE_FOE].stun, g.msg);
    assert(g.enemy[WATTLE_FOE].hp <= hp - damage(&g, BOW) && g.enemy[WATTLE_FOE].stun &&
           !screened(&g, SOWER_FOE));
    mark("shieldTurns");
    go(0, -12);
    assert(!inDanger(&g.p) && g.p.hp == 100);
    for (int j = 0; j < 100; ++j)
        cmd((Cmd){0});
    assert(!gearTrouble(&g));
    sit();
    press(R);
    press(UP);
    press(A);
    press(A);
    assert(g.p.weapon == SWORD);
    leave();
    resumeTrip();
    assert(g.p.weapon == SWORD && g.p.flags == (HEARD | ARMED) && !inDanger(&g.p));
    go(0, -5.95f);
    winAgainst(WATTLE_FOE, NULL, "throughWithSteel");
    assert(g.p.hp > 0 && g.p.xp == 10 && !hostile(&g, WATTLE_FOE));
    go(0, -12);
    strollTo(DROVE_OUT);
    use(DROVE_OUT);
    assert(g.p.area == FIELD && g.p.tracked == Q_BELL && g.p.drove == DROVE_HEARD);
    resumeTrip();
    press(START);
    press(UP);
    press(A);
    assert(g.page == TITLE && !g.row);
    Save saved;
    assert(load(0, &saved) == SLOT_READY);
    press(DOWN);
    press(A);
    assert(g.page == CREATE && g.slot == 1);
    press(A);
    sit();
    assert(g.slot == 1 && !g.p.weapon && !g.p.xp && !g.p.spare && !g.p.drove &&
           !g.portrait.detail && !g.portrait.spare && !g.portrait.confirm &&
           g.portrait.turn == 0);
    mark("myOwnCoat");
    leave();
    press(START);
    press(UP);
    press(A);
    assert(g.page == TITLE && g.row == 1);
    Save check;
    assert(load(0, &check) == SLOT_READY && !memcmp(&check, &saved, sizeof saved));
    press(UP);
    press(A);
    assert(g.page == PLAY && !g.slot && g.p.weapon == SWORD && g.p.drove == DROVE_HEARD);
    sit();
    assert(!g.portrait.detail && !g.portrait.spare && !g.portrait.confirm);
    mark("stillMine");
    leave();
    printf("PASS Talla, an empty pack, two weapons against Wattle and keeping both\n");
}

// The same controls with a crowded pack. No new story flag, reward,
// travel target, spell, discovery, pin or ownership follows a preview.
void oldPortrait(void) {
    sit();
    int started = routeTicks(), carried = g.travels.ticks;
    Save before = g.p;
    assert(g.p.xp == 12082 && !g.p.spare && (g.p.school & SCHOOL_LESSONS) == SCHOOL_LESSONS);
    mark("lateCoat");
    int n = sittingCount(&g.p);
    for (int i = 0; i < n; ++i) {
        static const char *const with[] = {"", "nextToSasha", "nextToReed", "nextToCinder", "nextToStellum"};
        if (i)
            mark(with[sittingWith(&g.p, i)]);
        press(DOWN);
    }
    press(L);
    mark("lookingBackHome");
    press(L);
    mark("coldHere");
    press(DOWN);
    mark("lightHere");
    press(A);
    mark("lightAndSeed");
    press(B);
    press(DOWN);
    mark("springHere");
    press(L);
    mark("sixFingers");
    press(L);
    page(PORTRAIT_GEAR);
    press(X);
    assert(g.page == WORKSHOP && g.bench.mode == BENCH_ROLL && !rollTrouble(&g));
    press(A);
    assert(g.bench.mode == BENCH_WRITE);
    press(A);
    assert(g.p.spare && g.p.spare == tieRoll(&before));
    press(B);
    page(PORTRAIT_GEAR);
    // Hang up the sword, try the bow, then look back at the actual
    // sword from the roll before restoring it through the workshop.
    assert(g.p.weapon == SWORD);
    press(DOWN);
    press(A);
    press(A);
    assert(g.p.weapon == BOW && g.p.spare == tieRoll(&before));
    press(Y);
    Save peek;
    assert(g.portrait.spare && !g.portrait.other && portraitKit(&g, &peek) == &peek &&
           peek.weapon == SWORD && g.p.weapon == BOW);
    mark("takeALook");
    press(SPRINT);
    assert(g.portrait.study && g.portrait.spare);
    mark("lateBalance");
    press(LEFT);
    mark("lateCraft");
    press(A);
    press(Y);
    press(B);
    assert(g.portrait.spare && !g.portrait.study && g.p.weapon == BOW &&
           g.p.spare == tieRoll(&before));
    press(B);
    assert(!g.portrait.spare && g.p.weapon == BOW);
    press(X);
    assert(g.page == WORKSHOP && g.bench.mode == BENCH_ROLL);
    press(A);
    assert(g.bench.mode == BENCH_SWAP);
    press(A);
    assert(g.p.weapon == SWORD && g.p.spare);
    press(UP);
    press(A);
    assert(g.bench.mode == BENCH_UNDO);
    press(A);
    assert(!g.p.spare);
    press(B);
    page(PORTRAIT_GEAR);
    // Reading another page can add a second on a scripted
    // trip. Predict that independently from submitted commands, and still
    // check every byte including the travel ledger.
    int ticks = carried + routeTicks() - started;
    assert(!g.visit.measuring && !before.here && g.travels.ticks == ticks % 60);
    before.travels[LEDGER_SECONDS] += ticks / 60;
    assert(!memcmp(&before, &g.p, sizeof before));
    leave();
    resumeTrip();
    assert(g.p.weapon == before.weapon && g.p.spare == before.spare && g.p.xp == before.xp);
}

// Include every found partner in the four weapon pairs. Verify
// the preview is what actually gets equipped and can be undone.
void portraitChoices(Save p) {
    assert(valid(&p) && p.spare && weaponCount(&p) == 4);
    Game a = {0};
    resume(&a, p);
    a.page = PAUSE;
    openPortrait(&a);
    portraitInput(&a, (Cmd){.hit = R});
    assert(a.page == PORTRAIT_PAGE && a.portrait.tab == PORTRAIT_GEAR && !gearTrouble(&a));
    const Cmd yes = {.hit = A};
    const Cmd no = {.hit = B};
    Save first = a.p;
    for (int j = 0; j < weaponCount(&p); ++j) {
        for (int other = 0; other < 2; ++other) {
            a.p = first;
            foldPortrait(&a);
            a.portrait.row = j;
            for (int k = 0; k < other; k++)
                portraitInput(&a, (Cmd){.hit = LEFT});
            Save preview;
            const Save *next = portraitKit(&a, &preview);
            portraitInput(&a, (Cmd){.hit = SPRINT});
            for (int z = 1; z <= FIELD_STYLES + 1; ++z) {
                assert(a.portrait.study == z && !a.portrait.confirm);
                portraitInput(&a, yes);
                portraitInput(&a, (Cmd){.hit = DOWN});
            }
            portraitInput(&a, no);
            assert(!a.portrait.study && !a.portrait.confirm && !memcmp(&a.p, &first, sizeof first));
            assert(next->weapon == gear[j].id);
            assert(holds(next, next->weapon) == (holds(&first, next->weapon) != other));
            portraitInput(&a, yes);
            assert(!memcmp(&first, &a.p, sizeof first));
            if (next == &a.p) {
                assert(!a.portrait.confirm);
                continue;
            }
            assert(a.portrait.confirm);
            portraitInput(&a, (Cmd){.held = A});
            portraitInput(&a, (Cmd){.hit = A | B});
            assert(!a.portrait.confirm && !memcmp(&first, &a.p, sizeof first));
            portraitInput(&a, yes);
            a.fight.conflict = 1;
            portraitInput(&a, yes);
            a.fight.conflict = 0;
            assert(!a.portrait.confirm && !memcmp(&first, &a.p, sizeof first));
            portraitInput(&a, yes);
            portraitInput(&a, yes);
            assert(a.save == 1 && valid(&a.p));
            assert(!memcmp(next, &a.p, sizeof preview));
            assert(armDamage(next, next->weapon) == damage(&a, a.p.weapon));
            assert(a.p.spare == first.spare);
        }
    }
    a.p = first;
    foldPortrait(&a);
    portraitInput(&a, (Cmd){.hit = Y});
    Save spare;
    assert(portraitKit(&a, &spare) == &spare && a.portrait.spare);
    portraitInput(&a, yes);
    portraitInput(&a, no);
    assert(!memcmp(&first, &a.p, sizeof first));
    portraitInput(&a, (Cmd){.hit = X});
    assert(a.page == WORKSHOP && a.bench.prev == PORTRAIT_PAGE && a.bench.mode == BENCH_ROLL);
    for (int i = 0; i < 2; ++i) {
        workInput(&a, yes);
        assert(a.bench.mode == BENCH_SWAP);
        workInput(&a, yes);
        assert(!memcmp(i ? &first : &spare, &a.p, sizeof first));
    }
    workInput(&a, no);
    assert(a.page == PORTRAIT_PAGE && gear[a.portrait.row].id == first.weapon);
    portraitInput(&a, (Cmd){.hit = START});
    assert(a.page == PAUSE && !memcmp(&first, &a.p, sizeof first));
}
