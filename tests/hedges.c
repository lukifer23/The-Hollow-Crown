#include "pilot.h"

static Cmd across(float direction, bool run) {
    return (Cmd){
        .x = -direction * sinf(g.p.yaw), .z = direction * cosf(g.p.yaw), .held = run ? SPRINT : 0};
}

void hedgesWalk(void) {
    init(&g);
    press(A);
    press(RIGHT);
    press(A);
    learnPostRoad();
    stroll(0, -36, 0);
    stroll(8, -42, 0);
    stroll(23, -48, 0);
    stroll(49, -55.68f, 0);
    look(g.p.x + 9, g.p.z + 1.14f, .185f);
    Cmd ride = across(1, true);
    int walked = 0;
    for (; walked < 60 && !g.gait.over; ++walked) {
        cmd(ride);
        if (g.y > .145f && g.vy > 7)
            markHeld("takeRail", ride);
    }
    assert(g.p.riding == 1 && g.y > 1.25f && g.gait.over);
    markHeld("aboveRail", ride);
    Save safe = safeProfile(&g);
    resumeTrip();
    assert(safe.z == g.p.z && !solid(FIELD, g.p.x, g.p.z, .49f));
    // Back up for a full approach after resuming at the last clear hoofprint.
    stroll(49, -55.68f, 0);
    look(g.p.x - 8, g.p.z + 3.1f, .193f);
    ride = across(1, true);
    bool jumped = false;
    for (int i = 0; i < 87; i++) {
        cmd(ride);
        if (!jumped && g.gait.over) {
            jumped = true;
            markHeld("roseRail", ride);
        }
        if (jumped && g.vy < -3 && g.y > .35f) {
            markHeld("reachRail", ride);
            break;
        }
    }
    assert(jumped);
    for (int i = 0; i < 30 && g.y; i++)
        cmd(ride);
    assert(!g.gait.over && !g.y && g.p.z > -48);
    markHeld("clearRail", ride);
    press(B);
    assert(!g.p.riding);
    look(g.p.x, g.p.z - 7, .16f);
    for (int i = 0; i < 132; i++)
        cmd(across(-1, false));
    assert(!g.y && railBlocks(g.p.x, g.p.z, .405f, 0));
    mark("woodGate");
    look(g.p.x - 9, g.p.z - 3, .143f);
    Cmd walk = across(-1, false);
    Cmd jump = walk;
    jump.held = jump.hit = Y;
    cmd(jump);
    for (int i = 0; i < 89 && !g.gait.over; ++i)
        cmd(walk);
    assert(g.gait.over);
    markHeld("bootsRail", walk);
    for (int i = 0; i < 85 && g.y; i++)
        cmd(walk);
    assert(!g.y);
    assert(g.p.z < -53 && !g.gait.over);
    stroll(54, -57, 0);
    for (int i = 0; i < 32; i++)
        cmd((Cmd){.hit = i ? 0 : UP, .held = UP});
    assert(g.p.riding == 1);
    stroll(69, -63, 0);
    stroll(80, -68, 0);
    stroll(80, -63.7f, 0);
    look(80, -58, -.185f);
    inspectMark(GOLDEN_MILL, "firstDelivery");
    resumeTrip();
    assert(g.p.riding && g.p.xp == 58 && (g.p.placesRead & (1 << GOLDEN_MILL)));
}

static void testLeap(void);
static void testReplay(void);
void hedgeChecks(void) {
    testLeap();
    testReplay();
    int count = 0;
    for (int i = 0; i < nRails; i++) {
        const SplitRail *r = rails + i;
        for (int s = 0; s < r->count; s++) {
            float x = r->x + r->dx * (s + .5f), z = r->z + r->dz * (s + .5f);
            float a = ground(x, z);
            assert(solid(FIELD, x, z, .31f));
            assert(!railBlocks(x, z, .1f, 1.9f) && railBlocks(x, z, .1f, .69f));
            assert(cameraBlocked(FIELD, x, z, .7f));
            assert(
                !sweptShot(FIELD, (Point){x, z - .64f}, a + .61f, (Point){x, z + .64f}, a + .61f));
            assert(
                sweptShot(FIELD, (Point){x, z - .64f}, a + 2.65f, (Point){x, z + .64f}, a + 2.65f));
            Save old = {.area = FIELD, .hp = 100, .x = x, .z = z};
            assert(recoverPosition(&old) && valid(&old));
            assert(dist(x - old.x, z - old.z) < 1.7f);
            count++;
        }
    }
    printf("PASS %d split rails, camera, bolts and pre-fence save recovery\n", count);
}

static void testReplay(void) {
    Game h;
    Save p = {.area = WINDMERE,
              .hp = 100,
              .x = -1.25f,
              .z = 24,
              .apples = 7,
              .tracked = Q_LAMP,
              .sunhart = MET_AMA | FED_ROWAN | COURIER};
    assert(valid(&p));
    for (int pin = 0; pin < 2; pin++) {
        init(&h);
        resume(&h, p);
        h.pin = pin;
        step(&h, (Cmd){.hit = A, .held = A});
        assert(runningCourse(h.p.riding) && goal(&h)->site == -11 && h.p.tracked == Q_LAMP &&
               h.pin == pin);
        step(&h, (Cmd){.hit = B, .held = B});
        assert(!h.p.riding && h.p.tracked == Q_LAMP && h.pin == pin);
    }
    puts("PASS repeat post ride keeps the old errand and map pin through cancellation");
}

static void testLeap(void) {
    int count = 0;
    const SplitRail *r = NULL;
    for (int i = 0; i < nRails; ++i)
        if (fabsf(rails[i].x - 42.8f) < .01f && fabsf(rails[i].z + 49.84f) < .01f)
            r = &rails[i];
    assert(r && r->count >= 4);
    for (int mode = 0; mode < 4; mode++)
        for (int dir = -1; dir <= 1; dir += 2)
            for (int post = 0; post <= 1; post++)
                for (int stop = 0; stop <= 1; stop++) {
                    float t = post ? 3 : 3.5f;
                    float x = r->x + t * r->dx, z = r->z + t * r->dz;
                    Game h = {0};
                    Save p = {.area = FIELD,
                              .hp = 100,
                              .x = x,
                              .z = z - dir * 4.65f,
                              .apples = 7,
                              .sunhart = MET_AMA | FED_ROWAN | COURIER,
                              .riding = mode >= 2,
                              .yaw = dir < 0 ? PI : 0};
                    assert(valid(&p));
                    resume(&h, p);
                    bool over = false;
                    for (int i = 0; i < 194; i++) {
                        int hit = !mode && i == 82 ? Y : 0;
                        bool release = stop && over;
                        step(&h, (Cmd){.z = release ? 0 : 1,
                                       .held = (mode % 2 && !release ? SPRINT : 0) | hit,
                                       .hit = hit});
                        Save s = safeProfile(&h);
                        assert(valid(&s));
                        assert(!railBlocks(s.x, s.z, s.riding ? .49f : .32f, 0));
                        if (h.gait.over) {
                            assert(!railBlocks(h.p.x, h.p.z, h.p.riding ? .49f : .32f, h.y));
                            over = true;
                        } else if (over && !h.y)
                            break;
                    }
                    assert(over && !h.y && !h.gait.over && valid(&h.p));
                    assert((h.p.z - z) * dir * (stop ? -1 : 1) > .33f);
                    count++;
                }
    printf("PASS %d crossings and stops above rails and posts, walking, sprinting and on Rowan\n",
           count);
}
