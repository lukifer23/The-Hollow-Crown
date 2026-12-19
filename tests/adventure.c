#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game.h"
#include <assert.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>
static Game g;
static FILE *trace, *points;
static int tick;
static bool rewarded;
static void cmd(Cmd);
static void mark(const char *name) {
    // Each rendered replay frame consumes two real simulation ticks.
    if (tick & 1)
        cmd((Cmd){0});
    if (points) {
        assert(tick > 0);
        fprintf(points, "%s %d %.3f %.3f %d %d\n", name, (tick - 1) / 2, g.p.x, g.p.z, g.p.area,
                g.page);
    }
}
static void cmd(Cmd c) {
    tick++;
    if (trace)
        fprintf(trace, "%.9g %.9g %u %u %.9g %.9g\n", c.x, c.z, c.held, c.hit, c.turn, c.tilt);
    step(&g, c);
    finishSave(&g);
    assert(g.save == 0);
}
static void press(int b) {
    cmd((Cmd){.held = b, .hit = b});
    cmd((Cmd){0});
}
static void go(float x, float z) {
    assert(g.page == PLAY);
    for (int n = 0; n < 1200; n++) {
        float dx = x - g.p.x, dz = z - g.p.z, d = dist(dx, dz);
        if (d < .18f)
            return;
        float s = sinf(g.p.yaw), c = cosf(g.p.yaw);
        cmd((Cmd){.x = (dx * c - dz * s) / d, .z = (dx * s + dz * c) / d, .held = SPRINT});
    }
    fprintf(stderr, "Blocked %.2f %.2f -> %.2f %.2f area %d page %d\n", g.p.x, g.p.z, x, z,
            g.p.area, g.page);
    abort();
}
static void use(int i) {
    if (nearest(&g) != i) {
        fprintf(stderr, "Expected %d got %d at %.2f %.2f\n", i, nearest(&g), g.p.x, g.p.z);
        abort();
    }
    press(A);
    if (g.page == TALK) {
        if (i == KEEPER) {
            mark(g.p.flags & PAID ? rewarded ? "afterword" : "reward" : "orrin");
            rewarded |= (g.p.flags & PAID) != 0;
        }
        if (i == SMITH)
            mark("talla");
        if (i == TRACK)
            mark("tracks");
        for (int n = 0; n < 20; n++)
            cmd((Cmd){0});
        press(A);
    }
}
static void fight(int a) {
    for (int i = 0; i < 650 && g.enemy[a].hp > 0; i++) {
        cmd((Cmd){.held = R});
        if (i == 10)
            mark(a ? "guardian" : "hound");
    }
    assert(g.enemy[a].hp <= 0 && g.p.hp > 0);
}
static void start(void) {
    init(&g);
    cmd((Cmd){0});
    cmd((Cmd){0});
    mark("title");
    press(A);
    assert(g.page == CREATE);
    mark("cloak");
    press(RIGHT);
    press(DOWN);
    press(DOWN);
    press(LEFT);
    press(DOWN);
    press(RIGHT);
    press(Y);
    mark("mantle");
    press(A);
    assert(g.page == PLAY && g.p.coat == 1);
    mark("arrival");
    press(SELECT);
    press(A);
    assert(g.page == MAP);
    press(B);
    press(B);
    go(0, -9);
    mark("lane");
    go(0, -2);
    use(KEEPER);
    assert(g.p.flags & HEARD);
    go(6, 0);
    use(SMITH);
    assert(g.p.weapon == SWORD);
    press(RIGHT);
    assert(g.p.weapon == BOW);
    press(LEFT);
    assert(g.p.weapon == SWORD);
    press(SELECT);
    press(RIGHT);
    mark("equipment");
    press(RIGHT);
    mark("ranks");
    press(RIGHT);
    press(A);
    mark("atlas");
    press(SELECT);
    go(0, 4);
    mark("square");
    go(0, 20);
    mark("river");
    go(0, 27);
    mark("bridge");
    go(0, 33);
    use(TRACK);
    go(2, 40);
    fight(0);
    assert(g.p.gold == 8);
    press(START);
    press(DOWN);
    press(DOWN);
    press(A);
    assert(g.page == PAUSE);
    press(UP);
    press(A);
    assert(g.page == TITLE);
}
static void finish(void) {
    init(&g);
    press(A);
    assert(g.page == PLAY && g.p.flags & WOOD);
    assert(g.p.coat == 1 && g.p.hair == 4 && g.p.skin == 1 && g.p.style == 0);
    go(4, 47);
    go(7, 56);
    mark("tower");
    go(8, 63);
    mark("gate");
    use(TOWER);
    mark("vault");
    assert(g.p.area == VAULT);
    go(4, -4.3);
    use(SUN);
    assert(!g.p.puzzle);
    go(-4, -4.3);
    use(MOON);
    go(0, -1.38);
    use(STAR);
    mark("clock");
    go(4, -4.3);
    use(SUN);
    assert(g.p.puzzle == 3);
    go(2.15, -4.34);
    go(2, 1);
    fight(1);
    go(0, 8.65);
    use(NEST);
    assert(g.page == CHOICE);
    mark("nest");
    press(A);
    mark("cinder");
    assert(g.p.flags & COMPANION);
    go(-2, 2);
    go(-2, -3);
    go(0, -12);
    use(EXIT);
    mark("hill");
    go(7, 56);
    go(4, 47);
    go(2, 40);
    go(0, 33);
    go(0, -2);
    use(KEEPER);
    assert(g.p.flags & PAID);
    int coins = g.p.gold;
    use(KEEPER);
    assert(coins == g.p.gold);
    go(4, -4);
    go(4, -17);
    go(10, -17);
    use(COTTAGE);
    mark("home");
    assert(g.p.area == HOME);
    go(1.53, 1.68);
    use(STORE);
    press(A);
    assert(g.p.stored == 1);
    go(-1.49, 1.68);
    use(BED);
    assert(g.p.clock < 6);
    go(0, -4);
    use(LEAVE);
    assert(g.p.flags & DEED);
    assert(writeSave(g.slot, &g.p));
}
static void more(void) {
    // Walk Len's route without a weapon, then return to the village bell.
    resume(&g, (Save){.hp = 80, .x = 4, .z = -18});
    use(HERB1);
    go(0, -6);
    go(-6, -4);
    use(HERB2);
    go(0, -4);
    go(0, 19);
    go(-2.2, 19);
    use(SHEPHERD);
    assert(g.p.flags & FAVOR);
    go(-10, 21);
    use(BURROW);
    assert(g.p.flags & REED);
    go(-14, 17);
    use(HERB3);
    assert(g.p.herbs == 2);
    go(-19.8, 19);
    use(LANTERN);
    use(LANTERN);
    assert(g.p.gold == 28 && g.p.flags & BEACON);
    go(-14, 17);
    go(-10, 21);
    go(0, 20);
    go(0, 0);
    for (int j = 0; j < 60; j++)
        cmd((Cmd){0});
    assert(g.p.hp > 80);
    // Visit the vault before Orrin and choose the second ending.
    resume(&g,
           (Save){.hp = 100, .area = VAULT, .x = 0, .z = 8.68, .puzzle = 3, .flags = BOSS | OPEN});
    use(NEST);
    press(DOWN);
    press(A);
    assert((g.p.flags & HATCH) && !(g.p.flags & COMPANION));
    go(-2, 2);
    go(-2, -3);
    go(0, -12);
    use(EXIT);
    assert(goal(&g)->site == KEEPER);
    // Blocked sightlines and a timed jump protect from the keeper.
    resume(&g, (Save){.hp = 100, .area = VAULT, .x = 0, .z = 3, .puzzle = 3});
    g.invul = 0;
    g.enemy[1].hp = 70;
    cmd((Cmd){0});
    assert(g.enemy[1].pulse && g.enemy[1].wind);
    while (g.enemy[1].wind > 18)
        cmd((Cmd){0});
    press(Y);
    for (int j = 0; j < 20; j++)
        cmd((Cmd){0});
    assert(g.p.hp == 100);
    assert(!clear(VAULT, 6, 3, 6, 7));
    resume(
        &g,
        (Save){.hp = 100, .area = HOME, .flags = DEED | PAID | HATCH | BOSS, .puzzle = 3, .z = 4});
    use(LOOM);
    press(A);
    assert(g.p.flags & DECOR);
    use(LOOM);
    press(DOWN);
    press(A);
    assert(!(g.p.flags & DECOR));
}
void journalChecks(void);
void reachChecks(void);
static void unit(void) {
    double acc = 0;
    assert(ticks(&acc, 1) == 6);
    acc = 0;
    assert(ticks(&acc, 1. / 30) == 2);
    assert(!shapeStick(.1, .1, .18f).x && fabsf(shapeStick(.92, .92, .18f).x - .707f) < .01);
    assert(solid(0, 10, -12, .3) && !solid(0, 0, 28, .3) && solid(0, -5, 28, .3));
    assert(!clear(FIELD, 10, -18, 10, -7));
    for (int i = 0; i < SITES; i++) {
        Site s = sites[i];
        bool accessible = false;
        for (int j = 0; j < 32; j++) {
            float x = s.x + 2.25f * sinf(j * PI / 16), z = s.z + 2.25f * cosf(j * PI / 16);
            if (!solid(s.area, x, z, .32f) && visibleSite(x, z, i))
                accessible = true;
        }
        if (!s.name || !accessible) {
            fprintf(stderr, "Invalid site %d\n", i);
            abort();
        }
    }
    for (int i = 0; arc[i].flag; i++)
        assert((arc[i].site == -2 || arc[i].site >= 0) && arc[i].site < SITES && arc[i].goal);
    init(&g);
    assert(load(2, &g.p) == 0);
    Save s = g.p;
    s.x = NAN;
    assert(!valid(&s));
    s = g.p;
    s.weapon = 45;
    assert(!valid(&s));
    s = g.p;
    s.fish = -1;
    assert(!valid(&s));
    s = g.p;
    assert(writeSave(2, &s));
    s.gold = 2;
    assert(writeSave(2, &s));
    FILE *f = fopen("dawn-2-0.save", "wb");
    assert(f);
    fputs("DA", f);
    fclose(f);
    assert(load(2, &s) == 2 && s.gold == 0);
    assert(writeSave(2, &s) && !access("dawn-2-0.save.bad0", F_OK));
    f = fopen("dawn-2-0.save.pending", "wb");
    assert(f);
    fclose(f);
    assert(load(2, &s) == 1);
    f = fopen("dawn-1-1.save", "wb");
    assert(f);
    fputs("broken", f);
    fclose(f);
    assert(load(1, &s) < 0 && !writeSave(1, &s));
    assert(options(&g.opt, true));
    g.opt.speed = 0;
    assert(options(&g.opt, false) && g.opt.speed == 4);
    resume(&g, (Save){.hp = 100, .flags = ARMED, .weapon = SWORD, .x = 4, .z = 44});
    for (int j = 0; j < 160; j++)
        cmd((Cmd){.held = X});
    assert(g.p.flags & WOOD);
    resume(&g, (Save){.hp = 1, .x = 4, .z = 44});
    for (int j = 0; j < 420; j++)
        cmd((Cmd){0});
    assert(g.p.hp == 100 && g.p.z < 0);
    resume(&g, (Save){.hp = 100, .x = -6, .z = 23.6});
    use(FISH);
    use(FISH);
    assert(g.p.fish == 1);
    go(0, 20);
    go(0, -8);
    go(4, -8);
    use(TRADER);
    use(TRADER);
    assert(!g.p.fish && g.p.gold == 4);
    resume(&g, (Save){.hp = 100, .x = -15, .z = 46.6});
    use(CHEST);
    assert(g.p.flags & FOUND && nearest(&g) != CHEST);
    more();
    journalChecks();
    reachChecks();
    resume(&g, (Save){.hp = 100, .x = -12, .z = .5, .herbs = 2});
    use(DOOR);
    go(0, 1.7);
    use(HEARTH);
    assert(!g.p.herbs && g.p.tea == 1);
    for (int j = 0; j < 110000; j++) {
        cmd((Cmd){.turn = .7, .z = .9, .hit = j % 254 ? 0 : Y});
        assert(valid(&g.p));
    }
}
static void migrate(void) {
    Save old, updated;
    Settings opt = {0};
    assert(load(0, &old) == SLOT_READY);
    assert(old.gold == 61 && old.xp == 180 && old.flags == 0x12ff && old.stored == 1);
    assert(!old.blades && !old.exploration && !old.crafting);
    assert(options(&opt, false) && opt.volume == 7 && opt.res == 1 && !opt.deadzone);
    opt.deadzone = 3;
    assert(options(&opt, true));
    opt.deadzone = 0;
    assert(options(&opt, false) && opt.deadzone == 3);
    old.blades = 22;
    old.exploration = 10;
    old.crafting = 6;
    assert(writeSave(0, &old) && load(0, &updated) == SLOT_READY);
    assert(updated.blades == 22 && updated.exploration == 10 && updated.crafting == 6);
    assert(updated.flags == old.flags && updated.gold == 61 && updated.xp == 180);
}
int main(int argc, char **argv) {
    if (argc < 3 || chdir(argv[1]) || !storage("."))
        return 2;
    world();
    if (argc == 4) {
        trace = fopen(argv[3], "a+");
        points = fopen("points.txt", "a");
        assert(trace && points);
        rewind(trace);
        int c;
        while ((c = fgetc(trace)) != EOF)
            tick += c == '\n';
        assert(!ferror(trace));
    }
    if (!strcmp(argv[2], "start"))
        start();
    else if (!strcmp(argv[2], "finish"))
        finish();
    else if (!strcmp(argv[2], "migrate"))
        migrate();
    else if (!strcmp(argv[2], "relocate")) {
        assert(load(0, &g.p) == SLOT_MOVED && valid(&g.p));
        assert(dist(g.p.x - 10, g.p.z + 12) < 5 && g.p.gold == 61 && g.p.stored == 1);
    } else if (!strcmp(argv[2], "reject")) {
        assert(load(0, &g.p) == SLOT_PROTECTED);
        init(&g);
        press(A);
        assert(g.page == TITLE && !writeSave(0, &g.p));
        return 0;
    } else if (!strcmp(argv[2], "unit"))
        unit();
    else
        return 2;
    if (trace) {
        if (tick & 1)
            cmd((Cmd){0});
        assert(!fclose(trace) && !fclose(points));
    }
    printf("PASS %s flags=%x coins=%d XP=%d\n", argv[2], g.p.flags, g.p.gold, g.p.xp);
}
