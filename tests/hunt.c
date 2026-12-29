#include "pilot.h"

static Game chamber(float x) {
    Game room = {.opt = {.mode = 1, .assist = 1}};
    resume(&room, (Save){.hp = 100,
                         .flags = ARMED | OPEN,
                         .puzzle = 3,
                         .weapon = BOW,
                         .area = VAULT,
                         .x = x,
                         .z = 3.5f});
    room.invul = 0;
    Enemy *e = &room.enemy[BRASS_KEEPER];
    e->x = x;
    e->z = 6.5f;
    e->aim = PI;
    e->wind = 1;
    return room;
}

void combatChecks(void) {
    keeperChecks();
    for (int i = 0; i < ENCOUNTERS; ++i) {
        const Encounter *d = &encounters[i];
        assert((unsigned)d->kind < SPECIES && d->name && d->hp > 0);
        assert(!solid(d->area, d->x, d->z, species[d->kind].radius));
        assert((d->kind == BRASS_HARE) == hareFoe(i));
        if (i >= ASH_WOLVES)
            assert(d->area == (hareFoe(i) ? HARES_TURN : slateFoe(i) ? TOLL_CUT : watchFoe(i) ? TOOTH_GAP : i >= HUSH_FOES ? DARK_BIT : i >= DUST_FOES ? BACK_CUPBOARD : i >= BALL_FOES ? TOPSIDE : i >= HALL_FOES ? LONG_HALLWAY : i >= SEA_FOES ? HIGH_TIDE : i >= HOLLOW_FOES ? CROOKED_FIELD + i - HOLLOW_FOES : i >= GULLY_FOES ? GULLY : i >= WINTER_FOES ? BAD_WINTER : i >= ARMOR_FOES ? ARMORY : i >= LOOK_FOES ? LOOKING_ROOMS : i >= DEEP_FOES ? UNLIT_ROOMS : i >= WORK_FOES ? OLD_WORKINGS : i >= CELLAR_FOES ? INN_CELLAR : i >= KING_FOE ? THORN_COURT : i >= WILD_FOES ? THORNWILD : i >= BRIAR_FOES ? BRIAR : i >= CRYPT_FOES ? CRYPT : i < ASH_WOLVES + 3 * WOLVES ? FIELD : BELLBOUGH) && (d->kind == HOUND) == ashWolf(i) && !d->flag && !d->bit && !d->xp &&
                   !d->coins);
        else if (i == VESPER)
            assert(d->area == MERIDIAN && d->kind == STAR_HERON && !d->flag && !d->bit && !d->xp &&
                   !d->coins);
        else if (d->area == TRAINING)
            assert(!d->bit && !d->flag && !d->xp && !d->coins);
        else
            assert(!!d->bit != !!d->flag);
        for (int j = 0; j < i; ++j)
            assert(!(d->flag & encounters[j].flag) && !(d->bit & encounters[j].bit));
    }
    Game r = chamber(6);
    Enemy *e = &r.enemy[BRASS_KEEPER];
    assert(!clear(VAULT, 6, 3.5f, 6, 6.5f) && !missileLine(VAULT, 6, 3.5f, 6, 6.5f));
    fire(&r, BRASS_KEEPER, 0, 6, 6.5f, PI, 10, 21);
    for (int j = 0; j < 32; ++j)
        step(&r, (Cmd){.held = X});
    assert(e->hp == encounters[BRASS_KEEPER].hp && e->attacks == 1 && r.p.hp == 100);
    for (int i = 0; i < PROJECTILES; ++i)
        assert(r.fight.shots[i].left <= 0);
    r = chamber(6);
    e->pulse = 1;
    for (int j = 0; j < 30; ++j)
        step(&r, (Cmd){0});
    assert(!e->hitWave && !e->wave && r.p.hp == 100);

    // Last seen across a column. The warden must take a real, collision-free
    // path before it can start its next swing.
    r = chamber(6);
    e->wind = 0;
    e->last = (Point){r.p.x, r.p.z};
    e->memory = 168;
    int searches = 0;
    for (int j = 0; j < 160 && !e->wind; ++j) {
        step(&r, (Cmd){0});
        assert(r.fight.searches <= 1);
        searches += r.fight.searches;
        assert(!solid(VAULT, e->x, e->z, species[WARDEN].radius));
    }
    assert(searches > 0 && e->wind && r.p.hp == 100 && clear(VAULT, e->x, e->z, r.p.x, r.p.z));
    Point pt;
    assert(waypoint(&r, &pt) && pt.x == e->x && pt.z == e->z);

    r = chamber(2);
    step(&r, (Cmd){0});
    assert(r.p.hp == 79 && r.invul && r.p.z < 3.5f);
    hurt(&r, BRASS_KEEPER, false);
    assert(r.p.hp == 79);
    r = chamber(2);
    step(&r, (Cmd){.held = L, .hit = L});
    assert(r.p.hp == 100 && e->stun && r.p.defense == 6 && r.energy == 100);
    r = chamber(2);
    e->wind = 15;
    for (int j = 0; j < 15; ++j)
        step(&r, (Cmd){.held = L, .hit = !j ? L : 0});
    assert(r.p.hp == 95 && !e->stun && r.p.defense == 4 && r.energy < 90);
    r = chamber(2);
    step(&r, (Cmd){.hit = B, .held = B, .x = 1});
    assert(r.p.hp == 100 && r.dodge && r.p.defense == 5);
    r = chamber(2);
    e->pulse = 1;
    for (int j = 0; j < 38; ++j)
        step(&r, (Cmd){0});
    assert(e->hitWave && !e->wave && r.p.hp == 79);
    for (int assist = 0; assist <= 1; ++assist) {
        r = chamber(2);
        e->wind = 0;
        e->wait = 80;
        e->z = 10;
        r.p.yaw = .55f;
        r.opt.assist = assist;
        step(&r, (Cmd){.held = X});
        for (int j = 0; j < 11; ++j)
            step(&r, (Cmd){0});
        assert(e->hp == encounters[BRASS_KEEPER].hp);
        for (int j = 0; j < 18; ++j)
            step(&r, (Cmd){0});
        assert((e->hp < encounters[BRASS_KEEPER].hp) == assist);
    }
    puts("PASS melee, ward, missiles, cover, pursuit, guard, dodge and aim");
}

void huntWalk(void) {
    init(&g);
    press(A);
    press(A);
    go(0, -3.6f);
    go(6, 0);
    use(SMITH);
    go(0, 4);
    go(0, 33);
    go(-6, 34);
    go(-11.5f, 39);
    look(-15, 49, .26f);
    go(-12.4f, 44.7f);
    Enemy *e = &g.enemy[CACHE_STONE];
    for (int i = 0; i < 300 && !e->wind; i++)
        cmd((Cmd){0});
    assert(e->wind > 9);
    while (e->wind > 16)
        cmd((Cmd){0});
    mark("millstone");
    while (e->wind > 4)
        cmd((Cmd){0});
    for (int i = 0; i < 6; i++)
        cmd((Cmd){.hit = i == 0 ? L : 0, .held = L});
    assert(e->stun && g.p.hp == 100);
    mark("parry");
    for (int i = 0; i < 200 && e->hp > 0; i++)
        cmd((Cmd){.held = X});
    assert((g.p.cleared & 1) && g.p.gold == 7);
    go(-15, 46.6f);
    use(CHEST);
    mark("hoard");
    go(-12.4f, 44.7f);
    go(-11.5f, 39);
    go(-6, 34);
    go(0, 33);
    look(4, 46, .26f);
    go(2, 40);
    e = &g.enemy[ROAD_HOUND];
    for (int i = 0; i < 200 && !e->wind; ++i)
        cmd((Cmd){0});
    assert(e->wind);
    while (e->wind > 7)
        cmd((Cmd){0});
    mark("lunge");
    for (int i = 0; i < 9; ++i)
        cmd((Cmd){.hit = i == 0 ? B : 0, .x = 1});
    mark("dodge");
    for (int i = 0; i < 240 && e->hp > 0; i++)
        cmd((Cmd){.held = SHOT});
    assert(g.p.flags & WOOD);
    if (g.p.hp < 100)
        press(DOWN);
    assert(g.p.hp == 100);
    press(RIGHT);
    assert(g.p.weapon == BOW);
    go(6, 35.5f);
    go(11.6f, 39);
    look(16, 51, .216f);
    go(12.5f, 47.6f);
    look(16, 51, .32f);
    e = &g.enemy[WOOD_MOTH];
    for (int i = 0; i < 150 && !e->wind; i++)
        cmd((Cmd){0});
    assert(e->wind);
    mark("glasswing");
    while (e->wind)
        cmd((Cmd){0});
    for (int i = 0; i < 16; ++i)
        cmd((Cmd){.x = 1});
    mark("spitfire");
    for (int i = 0; i < 22; ++i)
        cmd((Cmd){.x = 1});
    assert(g.p.hp == 100);
    for (int i = 0; i < 280 && e->hp > 0; ++i) {
        cmd((Cmd){.held = X});
        if (i == 8)
            mark("arrow");
    }
    assert(g.p.cleared == 3 && g.p.gold == 36 && g.p.archery > 0);
    press(START);
    press(UP);
    press(A);
    assert(g.page == TITLE);
    press(A);
    assert(g.page == PLAY && !hostile(&g, CACHE_STONE) && !hostile(&g, WOOD_MOTH));
    assert(g.p.cleared == 3 && g.p.gold == 36 && (g.p.flags & FOUND));
    mark("still");
    press(SELECT);
    for (int n = 0; n < QUEST_COUNT && g.row != Q_ROAD; n++)
        press(DOWN);
    assert(g.row == Q_ROAD);
    press(Y);
    mark("thread");
    press(X);
    assert(goal(&g)->site == STRANGER);
    go(12.5f, 47.6f);
    go(11.6f, 39);
    go(6, 35.5f);
    go(0, 33);
    go(-6, 34);
    go(-11.5f, 39);
    go(-10, 42);
    press(A);
    assert(g.page == TALK && g.dialog == STRANGER);
    assert(strstr(g.msg, "Count the knots"));
    mark("veil");
    press(A);
    assert(goal(&g)->site == GUARD);
    go(-11.5f, 39);
    go(-6, 34);
    go(0, 33);
    go(0, 22);
    Point aim;
    assert(waypoint(&g, &aim) && aim.x > 9);
    go(aim.x - 1.9f, aim.z);
    press(A);
    assert(g.page == TALK && g.dialog == GUARD);
    mark("patrol");
    press(A);
    use(GUARD);
    assert(completed(&g.p, Q_ROAD) && g.p.gold == 52 && g.p.xp == 129);
    press(START);
    press(UP);
    press(A);
    press(A);
    assert(g.p.tracked == Q_ROAD && completed(&g.p, Q_ROAD) && g.p.gold == 52);
}
