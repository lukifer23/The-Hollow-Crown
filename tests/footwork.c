#ifdef NDEBUG
#undef NDEBUG
#endif
#include "humanoid.h"
#include "animal.h"
#include "hoofbeat.h"
#include <assert.h>

static const Look walker = {.height = 1, .breadth = 1};
static V ankle(const Rig *r, int index) {
    return transform(r->pose + BOOT_L + index, (V){index ? .12f : -.12f, .111f, 0});
}

static void reversalCheck(void) {
    float jump = 0, y = 0, angle = 0, spacing = 1;
    for (int j = 0; j < 16; j++)
        for (int start = 12; start < 40; start++) {
            float dir = j * PI / 8;
            Game g = {.opt.mode = 1};
            resume(&g, (Save){.hp = 100, .z = -26, .weapon = SWORD, .flags = ARMED});
            V prev[2];
            float turns[2];
            for (int i = 0; i < start + 20; i++) {
                int s = i < start ? 1 : i < start + 10 ? -1 : 0;
                step(&g,
                     (Cmd){.x = s * sinf(dir), .z = s * cosf(dir), .held = L, .hit = i ? 0 : L});
                Rig r;
                Pose p = {.role = -1,
                          .speed = g.gait.speed,
                          .steps = g.gait.steps ? g.gait.shoe : NULL,
                          .direction = g.gait.heading - g.face,
                          .stride = g.stride,
                          .phase = g.walk};
                carryWeapon(&p, &g);
                wield(&p);
                skeleton(&r, &walker, (V){g.p.x, 0, g.p.z}, g.face, p);
                spacing = fminf(spacing, ankle(&r, 1).x - ankle(&r, 0).x);
                for (int k = 0; k < 2; k++) {
                    V at = ankle(&r, k), v = r.pose[BOOT_L + k].z;
                    float yaw = atan2f(v.x, v.z);
                    if (i > start - 3) {
                        jump = fmaxf(jump, dist(at.x - prev[k].x, at.z - prev[k].z));
                        y = fmaxf(y, fabsf(at.y - prev[k].y));
                        angle = fmaxf(angle, fabsf(yaw - turns[k]));
                    }
                    prev[k] = at;
                    turns[k] = yaw;
                }
            }
        }
    printf("Guarded reversal ankle travel %.4f, rise %.4f, yaw %.4f, spacing %.4f\n", jump, y,
           angle, spacing);
    fflush(stdout);
    assert(jump < .16f && y < .109f && angle < .133f && spacing > .223f);
}
static void turningEdge(void) {
    float error = 0, drift = 0;
    const Technique *m = forms + SUNWHEEL;
    for (int k = 0; k < 12; ++k) {
        float face = k * PI / 6;
        for (int t = 0; t <= m->duration; ++t) {
            Pose p = {.role = -1, .form = SUNWHEEL, .attacking = true, .weapon = SWORD, .age = t};
            wield(&p);
            Rig r;
            skeleton(&r, &walker, (V){0}, face, p);
            if (t < m->contact || t > m->through)
                continue;
            const Joint *root = r.pose + WAIST;
            V tip = addV(grip(&r, 1), scaleV(vector(root, shaft(p.arms)), 1.27f));
            float err = remainderf(atan2f(tip.x, tip.z) - face - wheelSpin(t) - WHEEL_EDGE, 2 * PI);
            error = fmaxf(error, fabsf(err));
            V toe = transform(r.pose + BOOT_L, (V){-.12f, .111f, .135f});
            drift = fmaxf(drift, dist(toe.x, toe.z));
            assert(tip.y > .41f && tip.y < 1.96f);
        }
    }
    printf("Sunwheel tip angle error %.4f, pivot radius %.4f\n", error, drift);
    fflush(stdout);
    assert(error < .064f && drift < .009f);
}
// Use the daily clock and actual schedule distances. Include children
// and adults, where a step measured in world metres used to run long or
// short. Measure paired support ticks on straight sections only.
static void residentsOnFoot(void) {
    const int walkers[] = {SMITH, SHEPHERD, PIP, GUARD, EDA, JORY, BESS, KIT};
    int tests = 0;
    float drift = 0;
    for (int i = 0; i < COUNT(walkers); i++) {
        int id = walkers[i];
        Game g = {.page = PLAY};
        Neighbor *n = g.folk + actorIndex(id);
        Look body = residentLook(id);
        g.p.x = sites[id].x + 12;
        g.p.z = sites[id].z;
        V before[2] = {0};
        int count = 0;
        for (int t = 0; t < DAY_TICKS; t++) {
            g.p.clock = g.poseTime = g.tick = t;
            Neighbor last = *n;
            routine(&g, id, n, !t, 0);
            g.p.x = n->at.x + 12;
            g.p.z = n->at.z;
            if (!n->moving)
                continue;
            n->facing = n->heading;
            Pose p = {.role = id};
            occupation(&g, &p);
            assert(p.offDuty && p.role == id);
            Rig r;
            skeleton(&r, &body, (V){n->at.x, 0, n->at.z}, n->heading, p);
            if (id == SHEPHERD) {
                V hand = grip(&r, 1), handle = r.pose[CROOK].pos;
                assert(dist(hand.x - handle.x, hand.z - handle.z) + fabsf(hand.y - handle.y) <
                       .001f);
                assert(transform(r.pose + CROOK, (V){0, -.953f, 0}).y >= -.0001f);
            }
            WalkCycle c = walkCycle(p.speed, p.stride, 0, 1);
            for (int k = 0; k < 2; k++) {
                V foot = ankle(&r, k);
                float f = fmodf(p.phase / (2 * PI) + (k ? 0 : .5f), 1);
                if (last.moving && last.heading == n->heading && f > .055f && f < c.support &&
                    fabsf(last.stride - n->stride) < .001f) {
                    drift = fmaxf(drift, dist(foot.x - before[k].x, foot.z - before[k].z));
                    ++count;
                }
                before[k] = foot;
            }
        }
        assert(count > 85);
        tests += count;
    }
    printf("Residents %d straight support steps %d worst slip %.6f m\n", COUNT(walkers), tests,
           drift);
    fflush(stdout);
    assert(drift < .002f);
}

// During the drive, the free hand and the sword hand counterbalance the
// opposite knee. Check both directions of the stroke and the low point of
// the edge, not just a vertex count or a single well-chosen pose.
static void counterbalance(void) {
    const float pace[] = {1.6f, 4.4f, 7.3f};
    for (int i = 0; i < COUNT(pace); ++i) {
        float speed = pace[i], toe = 4, near = 4;
        float swing[2] = {0}, knee = 0, arm[2] = {0};
        float lift = 0;
        for (int tick = 0; tick < 120; ++tick) {
            Pose p = {.role = -1,
                      .phase = 2 * PI * tick / 120,
                      .weapon = SWORD,
                      .speed = speed,
                      .stride = clamp(speed * .176f, 0, 1.19f)};
            p.lean = .212f * p.stride;
            wield(&p);
            Rig r;
            skeleton(&r, &walker, (V){0}, 0, p);
            V hand = grip(&r, 1);
            V tip = addV(hand, scaleV(shaft(p.arms), 1.27f));
            toe = fminf(toe, tip.y);
            near = fminf(near, hand.x);
            float span = ankle(&r, 1).z - ankle(&r, 0).z;
            knee += span * span;
            lift = fmaxf(lift, r.pose[WAIST].pos.x);
            for (int k = 0; k < 2; k++) {
                float delta = grip(&r, k).z;
                swing[k] += (k ? -1 : 1) * span * delta;
                arm[k] += delta * delta;
            }
        }
        for (int k = 0; k < 2; k++)
            swing[k] /= sqrtf(knee * arm[k]);
        printf("Gait %.1f m/s arm opposition %.3f %.3f tip %.3f hand %.3f hip shift %.3f\n", speed,
               swing[0], swing[1], toe, near, lift);
        fflush(stdout);
        assert(swing[0] > .61f && swing[1] > .18f && toe > .284f && near > .365f);
        assert(lift > .012f && lift < .036f);
    }
}

static float spatialError(V a, V b) {
    return dist(dist(a.x - b.x, a.z - b.z), a.y - b.y);
}

static void fourBeats(void) {
    static const float metres[] = {.37f, 1.67f, 2.512f, 4.17f, 7.8f, 10.42f, GALLOP_SPEED};
    float slip = 0, gap = 0, hovering = 0, shortest = 1, longest = 0;
    int samples = 0, flight = 0;
    for (int speed = 0; speed < COUNT(metres); speed++)
        for (int hill = 0; hill < 12; hill++) {
            float scale = hill % 2 ? .68f : 1;
            float yaw = hill * PI / 6;
            Point grade = {.23f * sinf(yaw), .37f * cosf(yaw)};
            float effort = metres[speed] / GALLOP_SPEED;
            Hoofbeat gait = hoofbeat(effort);
            float d = 0, phase = 0;
            V plant[4] = {0};
            bool contact[4] = {0};
            for (int tick = 0; tick < 310; tick++) {
                Joint j[MAX_JOINTS];
                V at = {sinf(yaw) * d, d * grade.z, cosf(yaw) * d};
                hartPose(j, at, yaw, tick * DT, phase, effort, scale, 0, grade, (HartSpring){0});
                int grounded = 0;
                for (int i = 0; i < 4; i++) {
                    float x = (i < 2 ? .227f : .248f) * (i % 2 ? 1 : -1);
                    float z = i < 2 ? .491f : -.559f;
                    V toe = transform(j + HOOF0 + i, (V){x, 0, z});
                    V knee = {x, .57f, z}, ankle = {x, .184f, z};
                    V upper = transform(j + LEG0 + i, knee),
                      lower = transform(j + FOOT0 + i, ankle);
                    gap = fmaxf(gap, spatialError(upper, transform(j + FOOT0 + i, knee)));
                    gap = fmaxf(gap, spatialError(lower, transform(j + HOOF0 + i, ankle)));
                    float hock = spatialError(lower, upper) / scale;
                    shortest = fminf(shortest, hock);
                    longest = fmaxf(longest, hock);
                    bool firm = hoofprint(gait, phase, i).grounded;
                    if (firm) {
                        float y = grade.z * (toe.x * sinf(yaw) + toe.z * cosf(yaw)) +
                                  grade.x * (toe.x * cosf(yaw) - toe.z * sinf(yaw));
                        hovering = fmaxf(hovering, fabsf(y - toe.y));
                        if (contact[i]) {
                            slip = fmaxf(slip, spatialError(plant[i], toe));
                            samples++;
                        } else
                            plant[i] = toe;
                        grounded++;
                    }
                    contact[i] = firm;
                }
                if (speed == 1)
                    assert(grounded >= 2);
                if (!grounded && speed == COUNT(metres) - 1)
                    flight++;
                d += metres[speed] * DT * scale;
                phase = nextStride(phase, metres[speed] * DT * scale, scale, effort);
            }
        }
    printf("Rowan %d contacts, drift %.6f m, grade error %.6f m, joint gap %.6f m, shins "
           "%.3f..%.3f, flight %d\n",
           samples, slip, hovering, gap, shortest, longest, flight);
    fflush(stdout);
    assert(samples > 23000 && slip < .0001f && gap < .00005f && hovering < .00008f);
    assert(shortest > .38f && longest < .49f && flight > 500);
    puts("PASS walk, paired trot and airborne gallop over twelve grades and headings");
}

// Follow a bend, turn across ourselves, take off and settle. Heights
// come from the field that supports the player and the shadow pass.
static void onTheRoad(void) {
    int samples = 0, held = 0, changes = 0, air = 0, land = 0;
    float low = 9, high = -9, path = 0, pin = 0;
    Save start = {.hp = 100,
                  .z = -27,
                  .area = FIELD,
                  .riding = 1,
                  .apples = 7,
                  .sunhart = MET_AMA | FED_ROWAN | COURIER};
    assert(valid(&start));
    for (int lap = 0; lap < 8; lap++) {
        Game g = {.opt.mode = 1};
        resume(&g, start);
        for (int i = 0; i < 188; i++) {
            float dir = i * (lap % 2 ? .021f : -.021f) + lap * .78f + (i > 66 ? PI : 0);
            float m = i < 29 ? .27f : i < 158 ? 1 : 0;
            bool jump = i == 95;
            unsigned keys = (i >= 41 && i < 138 ? SPRINT : 0) | (jump ? Y : 0);
            HoofTracks before = g.gait.tracks;
            step(&g,
                 (Cmd){.z = m * cosf(dir), .x = m * sinf(dir), .held = keys, .hit = jump ? Y : 0});
            assert(g.page == PLAY && g.p.riding);
            V origin = {g.p.x, surface(FIELD, g.p.x, g.p.z) + g.y, g.p.z};
            Joint p[MAX_JOINTS];
            Point grade = footing(FIELD, origin.x, origin.z, g.face, 1);
            hartPose(p, origin, g.face, i * DT, g.walk, g.stride, 1, 0, grade, hartSpring(&g));
            HoofTracks next = g.gait.tracks;
            if (g.y > 0) {
                air++;
                assert(!next.held);
            }
            if (i > 157 && !g.y && next.held == 15)
                land++;
            for (int k = 0; k < 4; k++) {
                Point foot = hartFoot(k);
                V sole = transform(p + HOOF0 + k, (V){foot.x, 0, foot.z});
                float h = surface(FIELD, sole.x, sole.z);
                low = fminf(low, sole.y - h);
                if (!(next.held & (1u << k)))
                    continue;
                high = fmaxf(high, sole.y - h);
                float err = spatialError(sole, (V){next.spot[k].x, next.height[k], next.spot[k].z});
                pin = fmaxf(pin, err);
                samples++;
                if (!(before.held & (1u << k)))
                    continue;
                float diff =
                    dist(next.spot[k].x - before.spot[k].x, next.spot[k].z - before.spot[k].z);
                if (diff == 0 && g.moving) {
                    held++;
                    path += g.gait.speed * DT;
                } else if (diff != 0)
                    changes++;
            }
        }
    }
    printf("Post road %d supports, %d planted hoof-ticks over %.2f summed m, %d resets, %d air, %d "
           "settled, clearance %.4f..%.4f, anchor error %.6f\n",
           samples, held, path, changes, air, land, low, high, pin);
    fflush(stdout);
    assert(samples > 1000 && held > 630 && air > 96 && land > 120 && changes > 0);
    assert(low > -.075f && high < .01f && pin < .001f);
    puts("PASS mounted bends, reversals, jumping and settling on actual FIELD ground");
}

void footworkChecks(void) {
    fourBeats();
    onTheRoad();
    counterbalance();
    world();
    residentsOnFoot();
    reversalCheck();
    turningEdge();
    const float speeds[] = {.33f, .81f, 1.22f, 1.628f, 2.288f, 2.816f, 4.4f, 7.3f};
    float worst = 0, narrow = 9, drop = 0;
    int crosses = 0, sampled = 0;
    for (int i = 0; i < COUNT(speeds); i++)
        for (int j = 0; j < 32; j++) {
            float speed = speeds[i], dir = j * PI / 16;
            Pose p = {.role = -1,
                      .speed = speed,
                      .direction = dir,
                      .stride = clamp(speed * .176f, 0, 1.19f)};
            WalkCycle cycle = walkCycle(speed, p.stride, sinf(dir), cosf(dir));
            float stride = cycle.distance, support = cycle.support;
            Rig r;
            for (int leg = 0; leg < 2; leg++) {
                V plant = {0};
                for (int k = 0; k < 96; k++) {
                    float t = k / 96.f;
                    p.phase = (2 * t + 1 - leg) * PI;
                    V root = {sinf(dir) * stride * t, 0, cosf(dir) * stride * t};
                    skeleton(&r, &walker, root, 0, p);
                    V foot = ankle(&r, leg);
                    if (!k)
                        plant = foot;
                    if (t < support)
                        worst = fmaxf(worst, dist(plant.x - foot.x, plant.z - foot.z));
                    V a = ankle(&r, 0), b = ankle(&r, 1);
                    if (b.x < a.x)
                        crosses++;
                    narrow = fminf(narrow, b.x - a.x);
                    drop = fminf(drop, r.pose[WAIST].pos.y);
                    sampled++;
                }
            }
        }
    printf("Footwork samples %d, crossings %d, narrowest %.4f, support slip %.5f, low hip %.4f\n",
           sampled, crosses, narrow, worst, drop);
    fflush(stdout);
    assert(!crosses && worst < .00001f && narrow > .218f && drop > -.21f);
}
