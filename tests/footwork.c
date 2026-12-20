#ifdef NDEBUG
#undef NDEBUG
#endif
#include "humanoid.h"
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

void footworkChecks(void) {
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
