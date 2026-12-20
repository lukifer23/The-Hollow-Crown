#include "pilot.h"

static Game fresh(void) {
    Game game = {.opt.mode = 1};
    resume(&game, (Save){.hp = 100, .z = -27});
    return game;
}

// Coming back down Eda's blue cord, two boulders fill the corners of
// the bend. Exercise the exact catch and approaches from either side.
static void cartBend(void) {
    Game probe = fresh();
    for (int pass = 0; pass < 2; pass++) {
        for (int rev = 0; rev < 2; rev++) {
            float x = rev ? -124 : -122, z = rev ? 101 : 96;
            probe.p.x = rev ? -122 : -124;
            probe.p.z = rev ? 96 : 101;
            probe.p.riding = pass;
            for (int i = 0; i < 180; i++) {
                float u = probe.p.x, v = probe.p.z, dx = x - u, dz = z - v, d = dist(dx, dz);
                if (d < .12f)
                    break;
                float stride = pass ? .146f : .079f;
                moveTraveler(&probe, dx * stride / d, dz * stride / d);
                assert(dist(probe.p.x - u, probe.p.z - v) <= stride + .00002f);
                assert(!solid(FIELD, probe.p.x, probe.p.z, pass ? .49f : .32f));
            }
            assert(dist(x - probe.p.x, z - probe.p.z) < .12f);
        }
    }
    probe.p.riding = 0;
    probe.p.x = -122.669891f;
    probe.p.z = 97.588348f;
    moveTraveler(&probe, .030f, -.074f);
    assert(probe.p.z < 97.53f && !solid(FIELD, probe.p.x, probe.p.z, .32f));
    // Push squarely into the rock's west flank without gliding through.
    probe.p.x = -122.673f;
    probe.p.z = 97.5f;
    for (int i = 0; i < 80; i++)
        moveTraveler(&probe, .121f, 0);
    assert(probe.p.x <= -122.67f && probe.p.z == 97.5f);
    puts("PASS blue cord boulders in both directions, on foot and mounted, and head-on stop");
}

void movementChecks(void) {
    cartBend();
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

    // All five original creation controls still wrap in both directions.
    Game loom = fresh();
    loom.page = CREATE;
    for (int k = 0; k < 5; k++) {
        step(&loom, (Cmd){.hit = LEFT});
        step(&loom, (Cmd){.hit = DOWN});
    }
    assert(loom.p.style == HAIRCUTS - 1 && loom.p.features == FEATURES - 1 &&
           loom.p.hair == DYES_HAIR - 1 && loom.p.skin == SKIN_TONES - 1 &&
           loom.p.coat == DYES_COAT - 1 && valid(&loom.p));
    step(&loom, (Cmd){.hit = SELECT});
    step(&loom, (Cmd){.hit = LEFT});
    step(&loom, (Cmd){.hit = A});
    assert(loom.page == PLAY && loom.p.stitching.cut == BROAD && loom.save);
    loom.slot = 2;
    finishSave(&loom);

    loom.page = WEAVING;
    step(&loom, (Cmd){.hit = Y});
    assert(loom.page == DRESSING);
    step(&loom, (Cmd){.hit = X});
    step(&loom, (Cmd){.hit = R, .held = R});
    assert(loom.closeUp && loom.spin > 0);
    for (int tab = 0; tab < 2; tab++) {
        int rows = lookRows(&loom);
        assert(rows == 4 - tab);
        for (int i = 0; i < rows; ++i) {
            int part = lookRow(&loom, i);
            assert(part != FACE_SHAPE && part != SKIN_TONE && part != FRAME_CUT);
            step(&loom, (Cmd){.hit = RIGHT});
            step(&loom, (Cmd){.hit = DOWN});
        }
        step(&loom, (Cmd){.hit = SELECT});
    }
    assert(!loom.p.style && !loom.p.coat && !loom.p.hair && loom.p.stitching.trim == 1 &&
           loom.p.stitching.streak == 1 && loom.p.stitching.sign == SIGN_PINE &&
           loom.p.features == FEATURES - 1 && loom.p.skin == SKIN_TONES - 1 &&
           loom.p.stitching.cut == BROAD && loom.p.outfit == WAYFARER && valid(&loom.p));
    step(&loom, (Cmd){.hit = B});
    assert(loom.page == WEAVING && !loom.spin && !loom.closeUp && !loom.trims &&
           loom.p.features == FEATURES - 1 && loom.p.skin == SKIN_TONES - 1 &&
           loom.p.coat == DYES_COAT - 1 && loom.p.hair == DYES_HAIR - 1 &&
           loom.p.style == HAIRCUTS - 1 && !loom.p.stitching.trim && !loom.p.stitching.streak &&
           !loom.p.stitching.sign);
    step(&loom, (Cmd){.hit = Y});
    step(&loom, (Cmd){.hit = DOWN});
    step(&loom, (Cmd){.hit = RIGHT});
    step(&loom, (Cmd){.hit = A});
    assert(loom.page == WEAVING && loom.p.features == FEATURES - 1 && !loom.p.style && loom.save);
    finishSave(&loom);
    Save copy = {0};
    assert(load(2, &copy) == SLOT_READY && copy.features == FEATURES - 1 && !copy.style);
    assert(!copy.stitching.sign && copy.stitching.cut == BROAD && !copy.stitching.streak);
    Game created = {.page = CREATE, .p = {.z = -27, .hp = 100}};
    step(&created, (Cmd){.hit = SELECT});
    assert(created.trims && !created.row);
    step(&created, (Cmd){.hit = RIGHT});
    step(&created, (Cmd){.hit = UP});
    step(&created, (Cmd){.hit = LEFT});
    assert(created.p.stitching.sign == SIGN_SWALLOW && created.p.stitching.cut == SLIGHT &&
           created.spin == PI && !created.closeUp);
    step(&created, (Cmd){.hit = A});
    assert(created.page == PLAY && !created.trims && created.save && valid(&created.p));
    // Slot 1 contains the earlier deliberately damaged bank.
    assert(!writeSave(1, &created.p));
    assert(writeSave(0, &created.p));
    assert(load(0, &copy) > 0 && copy.stitching.sign == SIGN_SWALLOW &&
           copy.stitching.cut == SLIGHT);
    assert(load(2, &copy) > 0 && !copy.stitching.sign && copy.features == FEATURES - 1);
    copy.stitching.sign = SIGN_HARE;
    assert(!valid(&copy) && !writeSave(2, &copy));
    assert(load(2, &copy) > 0 && !copy.stitching.sign);
    puts("PASS traveler creation, separate cloak signs and protected unearned patterns");
    puts("PASS acceleration, braking, dodge, buffered jump, restyling and persistence");
}
