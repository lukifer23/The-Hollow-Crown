#include "pilot.h"
#include "fieldcraft.h"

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
void markChecks(void) {
    readLessons();
    healing();
    battle();
    puts("PASS Hearthfire, Bell Ward, Amber Eye distance, buffered Slipcut and cover");
    socketChecks();
    fieldChecks();
}
