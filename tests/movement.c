#include "pilot.h"

static Game fresh(void) {
    Game game = {.opt.mode = 1};
    resume(&game, (Save){.hp = 100, .z = -27});
    return game;
}

void movementChecks(void) {
    Game walk = fresh();
    float last = 0;
    for (int i = 0; i < 7; i++) {
        step(&walk, (Cmd){.z = 1, .held = SPRINT});
        assert(walk.gait.speed > 1 && walk.gait.speed >= last - .0005f);
        last = walk.gait.speed;
    }
    assert(last > 7 && last < 7.301f);
    float z = walk.p.z;
    for (int i = 0; i < 12; i++)
        step(&walk, (Cmd){0});
    assert(!walk.moving && !walk.stride && !walk.gait.speed && walk.p.z == z);

    // B is a discrete action, independent of the excursion of the stick.
    Game a = fresh(), b = fresh();
    step(&a, (Cmd){.x = .3f, .hit = B});
    step(&b, (Cmd){.x = 1, .hit = B});
    while (a.dodge) {
        step(&a, (Cmd){0});
        step(&b, (Cmd){0});
    }
    assert(fabsf(a.p.x - b.p.x) < .001f && a.p.x > 2.51f && a.p.x < 2.901f);

    Game jump = fresh();
    step(&jump, (Cmd){.hit = Y});
    int n = 0;
    float peak = 0;
    do {
        step(&jump, (Cmd){0});
        peak = fmaxf(peak, jump.y);
        assert(++n < 60);
    } while (jump.vy > 0 || jump.y > .23f);
    assert(peak > .93f && peak < 1.08f);
    step(&jump, (Cmd){.hit = Y});
    for (n = 0; n < 8 && jump.vy <= 0; n++)
        step(&jump, (Cmd){0});
    assert(jump.vy > 0 && !jump.gait.queueJump);
    for (n = 0; n < 50 && jump.y; n++)
        step(&jump, (Cmd){0});
    assert(!jump.y && jump.gait.landing && jump.sound == LAND);

    Game loom = fresh();
    loom.page = WEAVING;
    step(&loom, (Cmd){.hit = Y});
    assert(loom.page == DRESSING);
    step(&loom, (Cmd){.hit = X});
    step(&loom, (Cmd){.hit = R, .held = R});
    assert(loom.closeUp && loom.spin > 0);
    for (int k = 0; k < 5; k++) {
        step(&loom, (Cmd){.hit = LEFT});
        step(&loom, (Cmd){.hit = DOWN});
    }
    assert(loom.p.style == HAIRCUTS - 1 && loom.p.features == FEATURES - 1 &&
           loom.p.hair == DYES_HAIR - 1 && loom.p.skin == SKIN_TONES - 1 &&
           loom.p.coat == DYES_COAT - 1);
    assert(valid(&loom.p));
    step(&loom, (Cmd){.hit = B});
    assert(loom.page == WEAVING && !loom.p.features && !loom.p.coat && !loom.p.hair &&
           !loom.p.style && !loom.p.skin && !loom.spin && !loom.closeUp);
    step(&loom, (Cmd){.hit = Y});
    step(&loom, (Cmd){.hit = UP});
    step(&loom, (Cmd){.hit = LEFT});
    step(&loom, (Cmd){.hit = A});
    assert(loom.p.features == FEATURES - 1 && loom.save);
    loom.slot = 2;
    finishSave(&loom);
    Save copy = {0};
    assert(load(2, &copy) == SLOT_READY && copy.features == FEATURES - 1);
    puts("PASS acceleration, braking, dodge, buffered jump, restyling and persistence");
}
