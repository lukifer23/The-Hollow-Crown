#ifdef NDEBUG
#undef NDEBUG
#endif
#include "humanoid.h"
#include "interface.h"
#include "roster.h"
#include "visibility.h"
#include "manners.h"
#include "memories.h"
#include "table.h"
#include "expression.h"
#include "animal.h"
#include "bestiary.h"
#include "frost.h"
#include "dungeon.h"
#include "furnace.h"
#include "country.h"
#include "room.h"
#include <string.h>
#include <assert.h>
#include <float.h>

static int peak, poseIndex;

static void flightBounds(void) {
    Game g = {.page = PLAY, .p = {.area = KITE_SEA, .outfit = STORMWEAVE}};
    float low = 8, high = -8;
    int most = 0;
    for (int i = 0; i < 420; i++) {
        g.poseTime = i;
        g.p.style = i % HAIRCUTS;
        float angle = i * .164f;
        g.flight = (Flight){.bank = .64f * sinf(angle * .25f),
                            .speed = 12 + 14 * cosf(angle * .33f),
                            .angle = .36f * sinf(angle * .241f),
                            .beat = angle,
                            .climb = 9.6f * cosf(angle * .313f)};
        nv = printCount = 0;
        windDragon(&g);
        assert(nv > 5000 && nv % 3 == 0 && nv < 16000);
        most = nv > most ? nv : most;
        for (int j = 0; j < nv; j++) {
            Vertex v = verts[j];
            assert(isfinite(v.y) && fabsf(v.x) < 8.2f && fabsf(v.z) < 7.58f);
            high = fmaxf(high, v.y);
            low = fminf(low, v.y);
        }
    }
    printf("Flight min %.3f max %.3f peak %d triangles\n", low, high, most / 3);
    assert(low > -6 && high < 8.2f);
    puts("PASS 420 rider and dragon poses across rise, bank and glide");
}

static void creatureBounds(void) {
    assert(nv > 600 && nv % 3 == 0 && nv < 6144);
    for (int j = 0; j < nv; j++) {
        Vertex v = verts[j];
        assert(isfinite(v.x) && isfinite(v.y) && isfinite(v.z));
        assert(fabsf(v.x) < 3 && fabsf(v.z) < 3 && v.y > -.07f && v.y < 3.33f);
    }
}
static void bounds(void) {
    int points = nv + printCount;
    assert(nv > 300 && nv % 3 == 0);
    assert(printCount == 0 || printCount == FIELD_FACE_POINTS);
    for (int i = 0; i < printCount; i++) {
        V p = prints[i].point;
        assert(fabsf(p.x) < 3 && fabsf(p.z) < 3 && p.y > .72f && p.y < 3.6f);
    }
    if (points > peak)
        peak = points;
    float low = FLT_MAX, high = -FLT_MAX;
    for (int i = 0; i < nv; i++) {
        Vertex v = verts[i];
        if (fabsf(v.x) >= 3 || fabsf(v.z) >= 3 || fabsf(v.y) >= 4)
            fprintf(stderr, "bad pose %d vertex %d %.3f %.3f %.3f\n", poseIndex, i, v.x, v.y, v.z);
        assert(fabsf(v.x) < 3 && fabsf(v.z) < 3 && fabsf(v.y) < 4);
        low = fminf(low, v.y);
        high = fmaxf(high, v.y);
    }
    if (low <= -.08f || low >= .42f || high <= 1.28f || high >= 3.6f)
        fprintf(stderr, "bad pose %d y %.3f .. %.3f\n", poseIndex, low, high);
    assert(low > -.08f && low < .42f && high > 1.28f && high < 3.6f);
    poseIndex++;
}
static void reachLimits(void) {
    Joint base, upper, lower;
    rootJoint(&base, (V){0}, 0, 1);
    V shoulder = {0, 1, 0}, elbow = {0, .75f, 0}, knuckle = {0, .45f, 0};
    const V aims[] = {{0, 1, 0}, {0, 1, 4}, {0, -3, 0}, {0, 1.2f, 0}, {0, 1, .09f}};
    for (int i = 0; i < COUNT(aims); i++) {
        V to = aims[i], pole = {to.x, to.y - 1, to.z};
        twoBones(&upper, &lower, &base, shoulder, elbow, to, pole, .30f);
        V a = transform(&upper, elbow), b = transform(&lower, elbow);
        assert(dist(a.x - b.x, a.y - b.y) + fabsf(a.z - b.z) < .001f);
        V tip = transform(&lower, knuckle);
        float reach = dist(dist(tip.x, tip.y - 1), tip.z);
        float d = dist(dist(pole.x, pole.y), pole.z);
        assert(fabsf(reach - clamp(d, .05f, .55f)) < .0005f);
        V axes[] = {upper.x, upper.y, upper.z, lower.x, lower.y, lower.z};
        for (int j = 0; j < COUNT(axes); ++j) {
            V v = axes[j];
            assert(fabsf(dist(v.x, dist(v.y, v.z)) - 1) < .0001f);
        }
    }
}
static void articulated(void) {
    reachLimits();
    Rig r;
    Look a = {.height = 1, .breadth = 1};
    for (int i = 0; i < 64; i++) {
        Pose p = {
            .role = -1, .display = true, .grade = {.31f * cosf(i * .1f), .395f * sinf(i * .1f)}};
        skeleton(&r, &a, (V){0}, 0, p);
        for (int k = 0; k < 2; k++) {
            float x = k ? .12f : -.12f;
            V knee = transform(r.pose + THIGH_L + k, (V){x, .437f, 0});
            V top = transform(r.pose + SHIN_L + k, (V){x, .437f, 0});
            V ankle = transform(r.pose + SHIN_L + k, (V){x, .111f, 0});
            V joint = transform(r.pose + BOOT_L + k, (V){x, .111f, 0});
            assert(dist(knee.x - top.x, knee.y - top.y) + fabsf(knee.z - top.z) < .001f);
            assert(dist(ankle.x - joint.x, ankle.y - joint.y) + fabsf(ankle.z - joint.z) < .001f);
            for (int j = 0; j < 2; j++) {
                V sole = transform(r.pose + BOOT_L + k, (V){x, .017f, j ? .178f : -.069f});
                assert(fabsf(sole.y - sole.x * p.grade.x - sole.z * p.grade.z) < .053f);
            }
        }
        V hand = grip(&r, 0);
        V hip = transform(r.pose + RIBS, (V){-.247f, .875f, .183f});
        assert(dist(hip.x - hand.x, hip.y - hand.y) + fabsf(hip.z - hand.z) < .002f);
    }
    for (int i = 0; i < 3; i++) {
        float speed = ((float[]){2.2f, 4.4f, 7.3f})[i];
        float step = strideDistance(speed);
        Pose p = {.role = -1, .speed = speed, .stride = fminf(1.19f, .176f * speed)};
        float anchor = 0;
        for (int j = 0; j <= 12; ++j) {
            float t = j / 64.f;
            p.phase = 2 * PI * t;
            skeleton(&r, &a, (V){0, 0, t * step}, 0, p);
            V planted = transform(r.pose + BOOT_R, (V){.12f, .111f, 0});
            if (!j)
                anchor = planted.z;
            assert(fabsf(planted.z - anchor) < .0001f);
        }
    }
    for (int turn = 0; turn < 16; turn++) {
        float heading = turn * PI / 8;
        for (int n = 0; n <= EVADE_TICKS; n++) {
            Pose p = {.role = -1};
            evadePose(&p, n, heading);
            float z = cosf(heading), x = sinf(heading), d = evadeDistance(n);
            skeleton(&r, &a, (V){x * d, 0, z * d}, 0, p);
            for (int k = 0; k < 2; k++) {
                int s = k ? 1 : -1;
                V foot = transform(r.pose + BOOT_L + k, (V){s * .12f, .111f, 0});
                if (n == 8)
                    assert(foot.y > .31f);
                if (n <= 2 || n >= EVADE_TICKS - 2) {
                    float ground = n <= 2 ? 0 : evadeDistance(EVADE_TICKS);
                    assert(fabsf(foot.x - (s * .163f + ground * x)) < .0003f);
                    assert(fabsf(foot.z - (-s * .049f + ground * z)) < .0003f);
                    assert(fabsf(foot.y - .105f) < .001f);
                }
            }
        }
    }
    puts("PASS hand at hip, steps on grades, planted soles and 16 dodge directions");
}
static float gap(V a, V b) {
    return dist(a.y - b.y, dist(a.x - b.x, a.z - b.z));
}

static void courierChecks(void) {
    Game g = {.p = {.area = KITE_SEA, .x = 29, .z = -56}};
    float worst = 0, fan[2] = {0}, span[2] = {0}, travel[2] = {0};
    int frames = 0, shut = 0;
    for (int m = 0; m < 4; m++) {
        float lo = 100, hi = -100;
        for (int n = 0; n < 480; n++) {
            g.poseTime = n;
            g.p.yaw = n * PI / 240;
            g.flight = (Flight){.altitude = 42,
                                .beat = 2 * PI * n / 48,
                                .speed = m == 0   ? 0
                                         : m == 1 ? 24
                                                  : 15,
                                .climb = m == 2 ? 9.6f : 0,
                                .bank = m == 3 ? .675f * cosf(n * .03f) : 0,
                                .angle = m == 2 ? -.343f : 0};
            Joint j[MAX_JOINTS];
            float open = courierPose(j, &g);
            assert(open >= 0 && open <= 1);
            if (open < .12f)
                shut++;
            for (int k = 0; k < 2; k++) {
                float s = k ? 1 : -1;
                const struct {
                    int parent, child;
                    V anchor;
                } pivots[] = {{DRAGON_CHEST, SAIL_L + k, {.769f * s, 1.236f, .344f}},
                              {SAIL_L + k, WRIST_L + k, {2.933f * s, 1.673f, 1.153f}},
                              {WRIST_L + k, PINION_L + k, {3.967f * s, 1.54f, .88f}},
                              {FORE_L + k, TALON_L + k, {.976f * s, .266f, .361f}},
                              {HIND_L + k, HOCK_L + k, {.811f * s, .166f, -1.113f}},
                              {TAIL_FIN, FAN_L + k, {0, .509f, -4.67f}},
                              {RIME_HEAD, RIME_LID, {s * .565f, 2.118f, 2.659f}}};
                for (int i = 0; i < COUNT(pivots); i++) {
                    V t = pivots[i].anchor;
                    float error =
                        gap(transform(j + pivots[i].parent, t), transform(j + pivots[i].child, t));
                    assert(isfinite(error));
                    worst = fmaxf(worst, error);
                    frames++;
                }
            }
            if (m >= 2)
                continue;
            V left = transform(j + PINION_L, (V){-7.13f, .83f, -1.11f});
            V right = transform(j + PINION_R, (V){7.13f, .83f, -1.11f});
            V a = transform(j + FAN_L, (V){-1.206f, .638f, -5.509f});
            V b = transform(j + FAN_R, (V){1.206f, .638f, -5.509f});
            lo = fminf(lo, left.y);
            hi = fmaxf(hi, left.y);
            span[m] = fmaxf(span[m], gap(left, right));
            fan[m] += gap(a, b) / 480;
        }
        if (m < 2)
            travel[m] = hi - lo;
    }
    printf(
        "Rime %d hinges, seam %.7f, span %.2f/%.2f, stroke %.2f/%.2f, fan %.2f/%.2f, closed %d\n",
        frames, worst, span[0], span[1], travel[0], travel[1], fan[0], fan[1], shut);
    fflush(stdout);
    assert(worst < .00003f && shut > 0 && shut < 70);
    assert(span[0] > 13 && span[1] > 11 && travel[0] > 2 * travel[1] && fan[0] > fan[1] + .5f);
    puts("PASS Rime shares pivots through hover, swift, climb, turn and blink");
}

// A visitor can wave while sitting. Len's right hand still owns the
// crook. An open hand needs a fresh transform even on the very first frame.
static void firesideHands(void) {
    for (int who = 0; who < SNUG_CALLERS; ++who) {
        int id = callerSite(who);
        Look look = residentLook(id);
        for (int chair = 0; chair < 2; ++chair)
            for (int i = 0; i <= 48; ++i) {
                float w = 1 - fabsf(i - 24.f) / 24;
                Pose p = {.role = id, .elapsed = 8 + i * DT, .habit = WAVING,
                          .habitWeight = w, .habitAge = i * DT, .atTable = chair,
                          .seated = chair, .lift = chair ? .713f / look.height - .806f : 0};
                Rig rig;
                rig.pose[SIGNING].pos = (V){NAN, NAN, NAN};
                skeleton(&rig, &look, (V){-1.8f, 0, 2}, 2.6f, p);
                int hand = helloHand(&p);
                if (id == SHEPHERD)
                    assert(gap(rig.pose[CROOK].pos, grip(&rig, 1)) < .0002f);
                if (w <= .25f)
                    assert(hand == -1);
                else {
                    assert(hand == 0 || hand == 1);
                    V palm = transform(rig.pose + SIGNING, (V){0, .051f, 0});
                    assert(gap(palm, grip(&rig, hand)) < .0002f);
                    assert(hand == (id != SHEPHERD));
                }
            }
    }
    puts("PASS six visitors wave standing and seated, one hand stays on the crook");
}

static void greetings(void) {
    float tipError = 0, reach = 0;
    int touched = 0, count = 0, most = 0;
    for (int i = 0; i < RESIDENTS; ++i) {
        int id = actorSite(i);
        Game g = {.page = TALK, .dialog = id, .p.area = sites[id].area};
        snprintf(g.msg, sizeof g.msg,
                 "Bring a bell, a cup of tea, a tune for the tower. Have you time for a story?");
        for (int mode = 0; mode < 3; mode++) {
            g.stories.mode = mode ? QUOTE : 0;
            g.stories.question = mode == 2;
            if (mode)
                snprintf(g.msg, sizeof g.msg, "%s", memories[memoryIndex(id)].story[mode - 1]);
            for (int wide = 0; wide < 2; ++wide) {
                Look look = {.height = actorHeight(id), .breadth = wide ? 1.22f : .94f};
                V prev = {0};
                float angle = i * .221f + wide;
                for (int t = 0; t < 198; ++t) {
                    g.speaking = t;
                    g.poseTime = 43 * i + 163 * wide + t;
                    Pose p = {.role = id, .breath = sinf(g.poseTime * DT * 1.98f)};
                    storytelling(&g, &p);
                    Rig rig;
                    skeleton(&rig, &look, (V){0}, angle, p);
                    if (id == SHEPHERD) {
                        const Joint *staff = rig.pose + CROOK;
                        V base = transform(staff, (V){0, -.953f, 0});
                        assert(p.hand == 0 && fabsf(base.y) < .0001f);
                        assert(gap(staff->pos, grip(&rig, 1)) < .0002f);
                    }
                    V tip = transform(rig.pose + SIGNING, (V){-.066f, .19f, .013f});
                    if (t)
                        reach = fmaxf(reach, gap(tip, prev));
                    prev = tip;
                    if (p.gesture == 1 && (p.cue == SPECTACLES || p.cue == SALUTE)) {
                        V mark =
                            id == GUARD ? (V){.183f, 1.746f, .271f} : (V){.132f, 1.554f, .273f};
                        tipError = fmaxf(tipError, gap(tip, transform(rig.pose + NECK, mark)));
                        ++touched;
                    }
                    ++count;
                    if (!wide && !(t % 6)) {
                        nv = printCount = 0;
                        villager(&g, id, (V){0}, angle, 2.19f);
                        assert(printCount == PORTRAIT_POINTS && nv > 500);
                        int total = nv + printCount;
                        if (total > most)
                            most = total;
                        for (int j = 0; j < nv; j++) {
                            Vertex v = verts[j];
                            assert(fabsf(v.x) < 2.3f && fabsf(v.z) < 2.3f && fabsf(v.y) < 3.29f);
                        }
                    }
                }
            }
        }
    }
    printf("Speakers %d gestures %d touches %d peak %d triangles finger error %.5f max step %.5f\n",
           RESIDENTS, count, touched, most / 3, tipError, reach);
    fflush(stdout);
    assert(touched == 324 && tipError < .0002f && reach < .121f && most <= 2400 * 3);
}
static void maulPoses(int cut) {
    const Look look = {.height = 1, .breadth = 1};
    for (int f = SWING_BELL; f <= GREAT_TOLL; ++f) {
        V before = {0};
        for (int i = 0; i <= forms[f].duration; i++) {
            Pose p = {
                .role = -1, .cut = cut, .weapon = MAUL, .attacking = true, .age = i, .form = f};
            wield(&p);
            Rig r;
            skeleton(&r, &look, (V){0}, 0, p);
            Joint tool;
            rotateJoint(&tool, r.pose + WAIST, (V){0}, p.arms.bend, p.arms.yaw, p.arms.roll);
            tool.pos = grip(&r, 1);
            V face = transform(&tool, (V){0, -.311f, .963f});
            V rear = transform(&tool, (V){0, 0, -MAUL_SPACING});
            V head = transform(r.pose + NECK, (V){0, 1.653f, 0});
            float miss = gap(rear, grip(&r, 0));
            float near = 100;
            for (int u = -9; u <= 20; u++)
                near = fminf(near, gap(head, transform(&tool, (V){0, 0, u * .05f})));
            V tip = transform(&tool, (V){0, 0, .963f});
            assert(miss < .002f);
            assert(near > .32f && gap(head, tip) > .63f);
            assert(face.y > -.015f && (!i || gap(before, tip) < .845f));
            if (f == SWING_BELL && i >= forms[f].contact && i <= forms[f].through)
                assert(fabsf(atan2f(tip.x, tip.z) - swingAngle(i)) < .177f);
            if (f == GREAT_TOLL && i == forms[f].contact) {
                assert(gap(face, (V){0, 0, 1.566f}) < .022f);
                for (int k = -1; k <= 1; k += 2) {
                    V edge = transform(&tool, (V){0, -.311f + k * .246f * sinf(.284f),
                                                  .963f + k * .246f * cosf(.284f)});
                    assert(fabsf(edge.y) < .015f);
                }
            }
            before = tip;
        }
    }
    puts("PASS both maul grips, head clearance, contact point and striking face");
}
static void staffPoses(int cut) {
    const Look look = {.height = 1, .breadth = 1};
    const int arts[] = {KINDLE, STARWEAVE, MEND};
    for (int n = 0; n < COUNT(arts); ++n) {
        int f = arts[n];
        float fastest = 0, wrist = 0, near = 100, low = 100, missed = 0;
        int t = 0;
        V last = {0}, palm = {0};
        for (int tick = 0; tick <= forms[f].duration; ++tick) {
            Pose p = {.role = -1,
                      .cut = cut,
                      .weapon = STAFF,
                      .attacking = true,
                      .age = tick,
                      .elapsed = tick * DT,
                      .form = f};
            wield(&p);
            Rig r;
            skeleton(&r, &look, (V){0}, 0, p);
            Joint tool;
            rotateJoint(&tool, r.pose + WAIST, (V){0}, p.arms.bend, p.arms.yaw, p.arms.roll);
            tool.pos = grip(&r, 1);
            V tip = glassPoint(&tool, &p);
            V head = transform(r.pose + NECK, (V){0, 1.653f, 0});
            float along =
                clamp((head.x - tool.pos.x) * tool.y.x + (head.y - tool.pos.y) * tool.y.y +
                          (head.z - tool.pos.z) * tool.y.z,
                      -.762f, 1.10f);
            near = fminf(near, gap(head, transform(&tool, (V){0, along, 0})));
            low = fminf(low, transform(&tool, (V){0, -.762f, 0}).y);
            if (tick && gap(tip, last) > fastest) {
                fastest = gap(tip, last);
                t = tick;
            }
            if (tick)
                wrist = fmaxf(wrist, gap(palm, tool.pos));
            if (tick == forms[f].contact && f == KINDLE) {
                missed = gap(tip, (V){0, weapon(STAFF)->height, weapon(STAFF)->release});
                assert(missed < .012f);
            }
            if (f == STARWEAVE && tick >= WEAVE_CAST && tick <= WEAVE_LAST &&
                (tick - WEAVE_CAST) % LINK_BEATS == 0)
                assert(tip.z > 1.36f && fabsf(tip.x) < .232f && p.arms.charge > .9f);
            palm = tool.pos;
            last = tip;
        }
        printf("staff form %d top step %.3f @%d hand %.3f clearance %.3f heel %.3f error %.3f\n", f,
               fastest, t, wrist, near, low, missed);
        fflush(stdout);
        assert(near > .335f && fastest < .69f && wrist < .25f && low > .015f);
    }
    puts("PASS three staff motions, crystal release and clearance");
}
// Use the same idle memory as the traveler, not just an isolated attack
// pose. The hands must open the string *before* the arrow is sent. Also
// sample at a lower presentation rate and twice at the same instant.
static void bowTiming(void) {
    const Look look = {.height = 1, .breadth = 1};
    int draws = 0;
    for (int held = 0; held < 2; held++)
        for (int ready = 0; ready < 2; ready++)
            for (int every = 1; every <= 4; every++)
                for (int phase = 0; phase < every; phase++) {
                    Game g = {0};
                    resume(&g, (Save){.area = TRAINING, .hp = 100, .flags = ARMED | BOSS | HATCH | PAID | DEED,
                                      .z = -7.5f, .weapon = ready ? BOW : SWORD, .xp = 900, .arms = 0xff,
                                      .march = MARCH_BITS});
                    g.page = PLAY;
                    float deep = 0;
                    int aimed = 0;
                    for (int tick = 0; tick < 120; ++tick) {
                        unsigned buttons = held ? SHOT | L : SHOT;
                        for (int i = 0; i < ENCOUNTERS; ++i)
                            g.enemy[i].hp = 0;
                        step(&g, (Cmd){.hit = tick == 40 ? buttons : 0,
                                       .held = tick >= 40 && tick < (held ? 94 : 43) ? buttons : 0});
                        if (tick % every != phase)
                            continue;
                        Pose p = {.role = -1};
                        carryWeapon(&p, &g);
                        wield(&p);
                        Manners m = idleManners(&g, (V){0}, 0);
                        withManners(&p, &m);
                        Rig a, b;
                        skeleton(&a, &look, (V){0}, 0, p);
                        skeleton(&b, &look, (V){0}, 0, p);
                        for (int k = 0; k < 2; k++)
                            assert(gap(grip(&a,k),grip(&b,k)) < .001f);
                        if (p.attacking && p.weapon == BOW && p.age >= 7 && p.age < forms[p.form].contact) {
                            assert(!p.fold);
                            V bow = grip(&a,0), hand = grip(&a,1);
                            deep = fmaxf(deep, bow.z - hand.z);
                            if (bow.z - hand.z > .38f && hand.y > 1.21f && bow.y > 1.13f)
                                aimed++;
                        }
                    }
                    assert(aimed && deep > (held ? .56f : .40f));
                    draws++;
                }
    printf("PASS %d quick, equipped and held draws with idle memory and repeated presentations\n", draws);
}

static void stanceContinuity(void) {
    const Look look = {.height = 1, .breadth = 1};
    for (int wait = 0; wait < CHAIN_TICKS; wait++) {
        Game g = {0};
        resume(&g,
               (Save){.area = TRAINING, .hp = 100, .flags = ARMED, .weapon = SWORD, .z = -5.63f});
        V hand = {0}, tip = {0}, anchor = {0};
        int seen = 0;
        for (int tick = 0; tick < 140; tick++) {
            bool cut =
                !tick || (seen < 3 && !g.cool && g.fight.action.window == CHAIN_TICKS + 1 - wait);
            if (!wait && seen < 3 && g.cool == 1)
                cut = true;
            step(&g, (Cmd){.hit = cut ? X : 0});
            Pose p = {.role = -1};
            carryWeapon(&p, &g);
            wield(&p);
            Rig r;
            skeleton(&r, &look, (V){0}, .31f, p);
            V boot = transform(r.pose + BOOT_R, (V){.12f, .111f, 0});
            V at = grip(&r, 1);
            Joint blade;
            rotateJoint(&blade, r.pose + WAIST, (V){0}, p.arms.bend, p.arms.yaw, p.arms.roll);
            V end = addV(at, scaleV(blade.z, 1.27f));
            if (cut) {
                assert(p.attacking && p.form == seen && !p.age);
                if (seen) {
                    assert(gap(hand, at) < .055f);
                    assert(gap(tip, end) < .145f);
                }
                seen++;
            }
            if (!wait) {
                if (tick == 6)
                    anchor = boot;
                if (tick >= 6 && tick <= 66)
                    assert(gap(boot, anchor) < .0001f);
            }
            hand = at;
            tip = end;
        }
        assert(seen == 3 && !g.attack && !g.fight.action.window);
    }
    puts("PASS feet through Sunfall, wrists and sword point at 25 follow-up timings");
}

static int visorPeak, visorCount;
static void closeBounds(const Game *g) {
    nv = 0;
    firstArms(g);
    assert(nv > 300 && nv % 3 == 0 && nv < 6300);
    for (int i = 0; i < nv; i++) {
        Vertex v = verts[i];
        assert(fabsf(v.x) < 3 && fabsf(v.y) < 3 && v.z > -.7f && v.z < 4);
    }
    if (nv > visorPeak)
        visorPeak = nv;
    visorCount++;
}

// Front-facing previews have separate fingers, plaits, cuffs and portrait.
// Measure their combined peak separately from the much tighter field budget.
static void mirrorBudget(void) {
    int count = 0, most = 0;
    for (int n = 0; n < noutfits; ++n)
        for (int cut = 0; cut < HAIRCUTS; ++cut)
            for (int face = 0; face < FEATURES; ++face)
                for (int item = -1; item < COUNT(gear); ++item) {
                    Game g = {.page = item < 0 ? CREATE : BOOK, .bookTab = PACK};
                    g.p.style = cut;
                    g.p.features = face;
                    g.p.stitching.cut = (n + face + cut) % BODY_CUTS;
                    g.p.stitching.sign = face % CLOAK_SIGNS;
                    g.p.outfit = outfits[n].id;
                    if (item >= 0) {
                        g.p.weapon = gear[item].id;
                        g.p.flags = FORGED;
                        g.p.upgrades = 3;
                        g.row = item;
                    }
                    nv = printCount = 0;
                    traveler(&g, (V){0}, .3f);
                    assert(nv > 2100 && printCount == PORTRAIT_POINTS);
                    for (int k = 0; k < nv; ++k)
                        assert(fabsf(verts[k].x) < 3 && fabsf(verts[k].y) < 4 &&
                               fabsf(verts[k].z) < 3);
                    if (nv + printCount > most)
                        most = nv + printCount;
                    ++count;
                }
    printf("Mirror %d poses, peak %d triangles\n", count, most / 3);
    fflush(stdout);
    assert(most <= 4600 * 3);
}
static void loadoutBudget(void) {
    int count = 0;
    for (int n = 0; n < noutfits; n++)
        for (int style = 0; style < HAIRCUTS; style++)
            for (int i = 0; i < COUNT(gear); i++)
                for (int level = 0; level < 2; level++) {
                    Game g = {.page = PLAY};
                    g.p.weapon = gear[i].id;
                    g.p.upgrades = level ? 3 : 0;
                    g.p.flags = level ? FORGED : 0;
                    g.p.style = style;
                    g.p.stitching.cut = style % BODY_CUTS;
                    g.p.stitching.sign = i % CLOAK_SIGNS;
                    g.p.outfit = outfits[n].id;
                    g.p.sunMark = SLIP_EDGE;
                    g.p.moonMark = BELL_WARD;
                    g.shield = 1;
                    g.fight.parry = 5;
                    g.fight.brace = BRACE_TICKS;
                    g.fight.focus = ROAD_HOUND;
                    g.enemy[ROAD_HOUND] = (Enemy){.hp = 10, .z = 2.88f};
                    for (int stage = 1; stage <= 2; stage++) {
                        g.fight.hand = (Handling){.id = g.p.weapon, .length = stage * UNFOLDED / 2};
                        closeBounds(&g);
                        nv = printCount = 0;
                        traveler(&g, (V){0}, 0);
                        bounds();
                        ++count;
                    }
                }
    printf("PASS %d outfits, haircuts, finishes and guard exchanges\n", count);
}
static void closePoses(void) {
    Game g = {.page = PLAY};
    for (int f = 0; f < FORMS; f++) {
        g.p.weapon = g.attackId = formWeapon(f);
        g.fight.action.form = f;
        for (int i = 0; i <= forms[f].duration; i++) {
            g.attack = forms[f].duration - i;
            g.poseTime = i;
            closeBounds(&g);
        }
    }
    nv = 0;
    g.p.riding = 1;
    firstArms(&g);
    assert(!nv);
    g.p.riding = 0;
    g.wild.subject = 0;
    g.wild.progress = 1;
    firstArms(&g);
    assert(!nv);
}

// Use the drawn mouth in the print sheet. Malka has a named face, while
// Quill borrows a traveler and Yara keeps her field face at the table.
static int speakerMouth(const Game *g, int who) {
    assert(!guestTalking);
    printCount = 0;
    guestTalking = true;
    expression(g, &(Joint){0}, 0xffbbaa, who, 2);
    guestTalking = false;
    assert(printCount == (who < 0 ? FIELD_FACE_POINTS : PORTRAIT_POINTS));
    int form = prints[0].u / (128 * 128) + 4 * ((prints[0].v / 128 - 420) / 30);
    printCount = 0;
    return form;
}
// Ordinary conversation at the model's position. Neither a nearby
// reader nor the controls on Malka's stove should answer for her.
static void whoHasTheFloor(void) {
    static Game t;
    t.page = TALK;
    t.p.area = FIRST_FURNACE;
    V malka = {-4.45f, 0, -10.2f};
    t.dialog = MALKA;
    assert(speakingFrom(&t, malka));
    strcpy(t.msg, "at");
    t.speaking = 7;
    assert(speakerMouth(&t, MALKA) == 4);
    t.speaking += 3;
    assert(speakerMouth(&t, MALKA) == 8);
    t.p.furnace = NEW_JAWS * WHEEL_STEP;
    t.speaking = 7;
    assert(speakerMouth(&t, MALKA) == 5);
    t.p.furnace = 0;
    assert(!speakingFrom(&t, (V){0, 0, -10.2f}));
    t.page = AUDIENCE_PAGE;
    assert(!speakingFrom(&t, malka));
    t.page = TALK;
    t.dialog = THREE_HOUSES;
    assert(!speakingFrom(&t, malka));

    t.p.area = ROUND_ROOM;
    t.p.table = TABLE_SET | ALL_GUESTS | SIXTH_SET | KING_WOKE;
    V clerk = {-7, 0, -5}, baker = {7, 0, -5};
    t.dialog = QUILL_STAND;
    assert(speakingFrom(&t, clerk) && !speakingFrom(&t, baker));
    t.dialog = BETTANY_STAND;
    assert(!speakingFrom(&t, clerk) && speakingFrom(&t, baker));
    for (int seat = 0; seat < FIRES; seat++) {
        t.dialog = PLACE_SEAT + seat;
        for (int other = 0; other < FIRES; other++) {
            const Site *here = sites + PLACE_SEAT + other;
            V at = {.7f * here->x, 0, 1 + .7f * (here->z - 1)};
            assert(speakingFrom(&t, at) == (seat == other));
        }
        assert(!speakingFrom(&t, clerk) && !speakingFrom(&t, baker));
    }
    t.dialog = PLACE_SEAT + LAMP_SEAT;
    const char *reply = tableVisit(&t, t.dialog);
    assert(t.roomVoice > 1 && !strncmp(reply + voiceLength(&t), " The light goes still.", 22));
    const char *direction = tableVisit(&t, t.dialog);
    assert(strstr(direction, "only points") && strstr(direction, "clerk in blue") && voiceLength(&t) == 0);
    t.speaking = 50;
    Pose point = {0};
    guestTalk(&t, &point, GUEST_POSE + LAMP_SEAT);
    assert(point.cue == FINGER_POINT && point.gesture > .8f);
    assert(mannersOf(&t, CLERK_POSE, clerk, 0, false, false).weight < .1f);
    t.speaking = 50 + 118;
    Manners shy = mannersOf(&t, CLERK_POSE, clerk, 0, false, false);
    assert(shy.habit == CHIN_REST && shy.weight == 1 && !shy.talking);
    point = (Pose){0};
    guestTalk(&t, &point, GUEST_POSE + LAMP_SEAT);
    assert(!point.gesture);
    t.dialog = QUILL_STAND;
    reply = tableVisit(&t, t.dialog);
    assert(quillTroubled(&t) && !strncmp(reply + voiceLength(&t), " The king shivers.", 18));
    assert(strlen(reply) < sizeof t.msg && strstr(reply, "ater did") && strstr(reply, "if I stop"));
    strcpy(t.msg, reply);
    t.speaking = 7 + 3 * (int)(strstr(reply, "ater did") - reply);
    assert(speakerMouth(&t, -1) == 4);
    t.speaking = 7 + 3 * (int)(strstr(reply, "if I stop") - reply);
    assert(speakerMouth(&t, -1) == 1);
    t.dialog = PLACE_SEAT + WING_SEAT;
    reply = tableVisit(&t, t.dialog);
    assert(t.roomVoice > 1 && !strncmp(reply + voiceLength(&t), " 'It... goes?'", 14));
    const int seats[] = {VISITOR_POSE + SEDGE, VISITOR_POSE + YARA, GUEST_POSE + GLASS_SEAT,
                         GUEST_POSE + LAMP_SEAT, GUEST_POSE + HAMMER_SEAT, BAKER_POSE, CLERK_POSE};
    assert(t.offerLeft == OFFER_TICKS);
    // Dismissing the reply straight away should still give Nod the first hand.
    Game fast = t;
    fast.page = PLAY;
    for (int tick = 1; tick <= 100; tick++) {
        fast.poseTime++;
        tableTick(&fast);
        Manners nod = mannersOf(&fast, seats[LAMP_SEAT], (V){3, 0, 3}, 0, false, false);
        Manners other = mannersOf(&fast, seats[6], clerk, 0, false, false);
        if (tick == 18) {
            assert(nod.habit == OFFER_HELP && nod.weight > 0 && nod.weight < 1);
            assert(other.habit != OFFER_HELP);
        }
        if (tick == 100)
            assert(nod.habit == OFFER_HELP && other.habit == OFFER_HELP && other.weight == 1);
    }
    for (int tick = 0; tick <= 600; tick++) {
        t.speaking = tick;
        t.poseTime++;
        tableTick(&t);
        for (int i = 0; i < COUNT(seats); i++) {
            V at = i == 6 ? clerk : i == 5 ? baker : (V){(float)i, 0, 2};
            Manners m = mannersOf(&t, seats[i], at, 0, false, false);
            if (tick <= 324)
                assert(m.habit != OFFER_HELP);
            if (tick == 348)
                assert((m.habit == OFFER_HELP) == (i == LAMP_SEAT));
            if (tick >= 410)
                assert(m.habit == OFFER_HELP && m.weight == 1);
        }
    }
    t.dialog = PLACE_SEAT + GLASS_SEAT;
    assert(strstr(tableVisit(&t, t.dialog), "hand up") && !voiceLength(&t));
    t.speaking = 50;
    Pose quiet = {0};
    guestTalk(&t, &quiet, seats[GLASS_SEAT]);
    assert(!quiet.gesture && !quiet.talking); // A description of the whole group.
    t.page = PLAY;
    tableTick(&t);
    assert(!t.roomVoice);
    assert(mannersOf(&t, CLERK_POSE, clerk, 0, false, false).habit == OFFER_HELP);
    assert(mannersOf(&t, 58, clerk, 0, false, false).habit != OFFER_HELP);
    t.page = TALK;
    t.p.table |= KING_UP;
    assert(mannersOf(&t, CLERK_POSE, clerk, 0, false, false).habit != OFFER_HELP);
    t.p.table |= DAWN_CAME;
    assert(!speakingFrom(&t, (V){0, 0, 4.5f}));
    puts("PASS a voice at the stove, two standing and five at the table");
}

// The address on the map is the place to stand, across the desk from
// the clerk. Check the actual speaker through the handoff of the letter.
static void aLetterForQuill(void) {
    static Game t;
    const Site *desk = sites + QUILL;
    t.p = (Save){.area = LONG_HALL, .x = desk->x, .z = desk->z, .city = ENTERED_HALL | MET_QUILL};
    t.dialog = QUILL;
    V clerk = {desk->x, 0, QUILL_DESK_Z};
    assert(behindCounter(QUILL, desk->z) == clerk.z && clerk.z - desk->z > 2.7f);
    bool hailed = false;
    for (int i = 0; i < 117; i++) {
        t.poseTime = 13200 + i;
        t.page = i < 30 ? PLAY : TALK;
        if (i == 30)
            t.p.city |= GAVE_LETTER;
        Manners m = mannersOf(&t, CLERK_POSE, clerk, PI, true, true);
        assert(m.talking == (i >= 30));
        if (m.habit == WAVING && m.weight > 0) {
            assert(!m.talking);
            hailed = true;
        }
        assert(!speakingFrom(&t, (V){desk->x, 0, desk->z}));
    }
    assert(hailed);
    strcpy(t.msg, "Forty-one of these I stamped. I thought he read them.");
    t.speaking = 47;
    Pose worried = {0}, relieved = {0};
    assert(quillTroubled(&t));
    guestTalk(&t, &worried, CLERK_POSE);
    assert(worried.talking && worried.cue == OPEN_HAND && worried.gesture > 0);
    t.p.city |= TOLD_QUILL;
    assert(!quillTroubled(&t));
    guestTalk(&t, &relieved, CLERK_POSE);
    assert(relieved.gesture > 2 * worried.gesture);
    puts("PASS Quill greets us on approach and reads the letter from behind the desk");
}

static void smithContact(void) {
    // Follow the end cap of the hammer through each stroke and rebound.
    Game g = {.page = PLAY, .p.area = FIELD};
    const Site *forge = sites + SMITH;
    float floor = ground(forge->x, forge->z);
    float apex = 0;
    int hits = 0;
    int when[] = {0, 66, 141};
    for (int i = 0; i < 288; i++) {
        g.poseTime = g.tick = i;
        nv = printCount = 0;
        villager(&g, SMITH, (V){0}, 0, 3.9f);
        V center = {0};
        int samples = 0;
        float low = 5;
        Color face = shade(0xc5dae4, 1.18f);
        for (int k = 0; k < nv; k++) {
            Vertex v = verts[k];
            if ((((Color)v.r << 16) | ((Color)v.g << 8) | v.b) == face) {
                low = fminf(low, v.y);
                center = addV(center, (V){v.x, v.y, v.z});
                ++samples;
            }
        }
        assert(samples == 18);
        center = scaleV(center, 1.f / samples);
        assert(low + floor > 1.15f);
        apex = fmaxf(apex, center.y);
        if (!hammerBeat(i)) {
            assert(hits < COUNT(when) && i == when[hits]);
            hits++;
            assert(fabsf(center.y + floor - 1.166f) < .012f);
            assert(fabsf(center.z - 1.327f) < .02f);
            assert(center.x > .21f && center.x < .73f);
        }
    }
    assert(apex > 2.29f && hits == 3);
    printf("PASS three strikes over 288 ticks, hot stock contact and rebound\n");
}
static void mealPoses(void) {
    Game table = {.page=TALK, .p={.area=INN}, .stories={.mode=AT_TABLE}};
    int peakVertices=0;
    const int lines[]={INNKEEPER,PIP,INNKEEPER,SMITH,SMITH,PIP,INNKEEPER};
    for(int i=0;i<COUNT(lines);i++){
        table.dialog=lines[i];
        table.stories.course=i;
        for (int t=0;t<180;t+=3) {
            table.poseTime=180*i+t;
            table.speaking=t;
            table.stories.stamp=1+(t%2);
            nv=printCount=0;
            serveBreakfast(&table);
            assert(printCount==PORTRAIT_POINTS+2*FIELD_FACE_POINTS);
            if(nv>peakVertices)peakVertices=nv;
            for(int j=0;j<nv;j++) {
                Vertex v=verts[j];
                assert(v.x>1 && v.x<5.1f && v.z>-1.7f && v.z<2.3f && v.y>-.08f && v.y<2.7f);
            }
        }
    }
    printf("PASS 420 breakfast poses with three faces, peak %d triangles\n",peakVertices/3);
}
static void packingChecks(void) {
    static Vertex packed[COUNT(verts)];
    static uint16_t indices[COUNT(verts)];
    int raw = 0, bytes = 0, rooms = 0;
    for (int a = 1; a < AREAS; a++) {
        if (outside(a))
            continue;
        nv = 0;
        room(a);
        int unique = packRoom(verts, nv, packed, indices);
        assert(unique > 0 && unique <= nv);
        for (int i = 0; i < nv; i++) {
            assert(indices[i] < unique);
            assert(!memcmp(verts + i, packed + indices[i], sizeof *verts));
        }
        int size = unique * sizeof *packed + nv * sizeof *indices;
        int original = nv * sizeof *verts;
        if (a == NIGHT_ROOM || inSkyworks(a) || inCitadel(a) || a == UNDERFAIR)
            printf("Packed %2d   %5d tris   %6d bytes   %s\n", a, nv / 3, size, places[a].name);
        if (a != KITE_SEA && (size > ROOM_LIMIT || a == TOOTH_GAP))
            fprintf(stderr, "%s   %d tris   %d of %d room bytes\n", places[a].name, nv / 3, size, (int)ROOM_LIMIT);
        assert(a == KITE_SEA || size <= ROOM_LIMIT);
        raw += original;
        bytes += size < original ? size : original;
        rooms++;
    }
    printf("PASS %d indexed interiors match corner by corner, %d -> %d bytes\n", rooms, raw, bytes);
    assert(bytes < raw);
    // Color is part of the vertex. More than 65,535 distinct entries
    // must fall back cleanly even when the last bucket is occupied.
    _Static_assert(COUNT(verts) > UINT16_MAX, "need 16-bit overflow fixture");
    for (int i = 0; i <= UINT16_MAX; i++)
        verts[i] = (Vertex){.x = (float)(i >> 1), .r = i & 1};
    assert(packRoom(verts, UINT16_MAX, packed, indices) == UINT16_MAX);
    for (int i = 0; i < UINT16_MAX; i++)
        assert(indices[i] == i);
    assert(!packRoom(verts, UINT16_MAX + 1, packed, indices));
    nv = 0;
}
void footworkChecks(void);
void meshChecks(void);
static void antlersAtRest(void) {
    float miss = 0;
    for (int stop = 0; stop < 2; stop++) {
        Point p = whiteTrail[stop ? LAST_STOP : BAND_STOP];
        V feet = {p.x, surface(BLACKROOT, p.x, p.z), p.z};
        TineRest socket = {listeningFork(stop ? BREAD_ROOT : COPPER_BAND), 1};
        float yaw = atan2f(socket.at.x - p.x, socket.at.z - p.z);
        Point grade = footing(BLACKROOT, p.x, p.z, yaw, WHITE_SCALE);
        for (int tick = 0; tick < 600; tick++) {
            Joint pose[MAX_JOINTS];
            hartPose(pose, feet, yaw, tick * DT, 3.25f, 0, WHITE_SCALE, 0, grade,
                     (HartSpring){.rest = &socket});
            for (int side = -1; side <= 1; side += 2) {
                float x = .176f * side;
                V tip = transform(pose + SKULL, (V){x, 3.036f, .993f});
                V ring = addV(socket.at,
                              (V){x * cosf(yaw) * WHITE_SCALE, 0, -x * sinf(yaw) * WHITE_SCALE});
                float d = hypotf(tip.y - ring.y, dist(tip.x - ring.x, tip.z - ring.z));
                assert(isfinite(d));
                miss = fmaxf(miss, d);
            }
        }
    }
    printf("Stag socket worst displacement %.5f m\n", miss);
    assert(miss < .004f);
}
// Whatever a child can put in the cottage, they must be able to see there.
static int furnish(Game *g, int id, int spot) {
    for (int i = 1; i < FURNITURE_IDS; i++)
        g->p.room.item[i] = PUT_AWAY;
    if (id)
        g->p.room.item[id] = spot;
    nv = printCount = 0;
    shelfPieces(g);
    nookFurniture(g);
    return nv;
}
static void furnished(void) {
    static Game g;
    g.page = PLAY;
    g.p.area = HOME;
    g.p.z = 30;
    g.p.ember = EMBER_BITS;
    g.p.deep = DEEP_BITS;
    g.p.coast = COAST_BITS;
    g.p.city = CITY_BITS;
    g.p.table = TABLE_BITS & ~RETURNED_HOURS;
    g.p.flags |= DEED;
    g.p.watchfire = BELL_KEPT | SLED_CLEAR | WINTER_FRAME;
    eye = (V){0, 1, -30}; // Outside, looking north, with every place in view
    int seen = 0, bare = furnish(&g, 0, 0);
    for (int id = 1; id < FURNITURE_IDS; id++)
        for (int spot = SILL_FIRST; spot <= BAY_LAST; spot++) {
            if (pieceInfo(id)->nook != (spot >= BAY_FIRST))
                continue;
            if (furnish(&g, id, spot) < bare + 60)
                fprintf(stderr, "%s cannot be seen in place %d\n", pieceInfo(id)->name, spot);
            assert(nv >= bare + 60);
            seen++;
        }
    printf("PASS every piece of furniture can be seen, in %d places\n", seen);
}
// Walking, the sword hangs low at your side. Running, it streams out behind.
// It never lies flat like a tray, drags on the road or gets there in a jump.
static void carriedSword(int cut) {
    const Look look = {.height = 1, .breadth = 1};
    float low = 9, fastest = 0;
    V last = {0};
    Game g = {.page = PLAY, .p = {.area = FIELD, .weapon = SWORD, .hp = 100}};
    // Off for a run, a jump, a roll, a stop, and straight from a run into a cut
    for (int t = 0; t < 400; t++) {
        const bool running = (t > 30 && t < 200) || t > 270;
        g.gait.speed = running ? 7.3f : t > 200 ? 0 : 4.4f;
        g.stride = running ? .9f : t > 200 ? 0 : .55f;
        g.walk += g.gait.speed * DT * 1.6f;
        g.y = t > 90 && t < 120 ? 1 : 0;
        g.dodge = t > 140 && t < 140 + EVADE_TICKS ? 140 + EVADE_TICKS - t : 0;
        g.attack = t > 330 && t < 352 ? 352 - t : 0;
        g.attackId = SWORD;
        g.poseTime = t;
        trailBlade(&g);
        Pose p = {.role = -1, .cut = cut, .stride = g.stride, .speed = g.gait.speed, .phase = g.walk};
        carryWeapon(&p, &g);
        if (g.y > 0)
            p.airborne = true, p.stride = 0;
        if (g.dodge)
            evadePose(&p, EVADE_TICKS - g.dodge, 0);
        wield(&p);
        Rig r;
        skeleton(&r, &look, (V){0}, 0, p);
        Joint blade;
        rotateJoint(&blade, r.pose + WAIST, (V){0}, p.arms.bend, p.arms.yaw, p.arms.roll);
        blade.pos = grip(&r, 1);
        const V tip = transform(&blade, (V){0, 0, 1.27f});
        if (!g.attack && !g.dodge && !g.y) {
            low = fminf(low, tip.y);
            assert(fabsf(blade.x.y) > .5f); // Edge down, more than flat
            if (p.trail == 1)
                assert(blade.z.z < -.7f && blade.z.y < -.05f && blade.pos.x > .3f);
            else if (!p.trail)
                assert(blade.z.z > .6f && blade.z.y < -.1f);
        }
        if (t && !g.attack)
            fastest = fmaxf(fastest, gap(blade.z, last));
        last = blade.z;
    }
    printf("Sword carried, coat %d: lowest %.3f m, at most %.3f a tick\n", cut, low, fastest);
    assert(low > .06f && fastest < .5f);
}

static void workingPose(int id, float range) {
    Bounds b = workingBounds(id, (V){0}, range);
    for (int i = 0; i < nv + printCount; ++i) {
        V p = i < nv ? (V){verts[i].x, verts[i].y, verts[i].z} : prints[i - nv].point;
        assert(p.x >= b.lo.x && p.x <= b.hi.x);
        assert(p.y >= b.lo.y && p.y <= b.hi.y);
        assert(p.z >= b.lo.z && p.z <= b.hi.z);
    }
}

static void snowOnTheRoof(void) {
    for (int roof = -1; roof < ROOF_COLORS; ++roof) {
        Save p = {.area = FIELD, .flags = DEED};
        if (roof >= 0)
            p.cottage = (WALL_COLOR - 1) | roof * ROOF_COLOR;
        nv = 0;
        cottageOutside(&p);
        int size = nv;
        assert(size > 30 && size % 3 == 0 && 2 * size + 15 < COUNT(verts));
        snowCaps(0);
        int white = 0;
        for (int j = 0; j < size; ++j)
            white += verts[j].a == 254;
        assert(white && white < size);
        for (int i = 0; i < 5; ++i) {
            int first = nv = size + 3 * i;
            cottageOutside(&p);
            assert(nv - first == size);
            snowCaps(first);
            for (int j = 0; j < size; ++j)
                assert(verts[j].a == verts[first + j].a);
        }
    }
    nv = 0;
    puts("PASS same snow on every roof after all five triangle offsets");
}

static void aroundTheLens(void) {
    V from = eye;
    float turn = yaw, slope = pitch, zoom = lensScale;
    Game g = {.page = PLAY, .p.area = TRAINING, .fight.focus = BOLT};
    yaw = pitch = 0;
    lensScale = 1;
    eye = (V){0, 1.25f, 0};
    g.enemy[BOLT] = (Enemy){.hp = 10, .wind = 12, .z = 4};
    assert(!threatEdges(&g));
    g.enemy[PEAL] = (Enemy){.hp = 10, .x = -3, .z = 1, .drive = 4};
    assert(threatEdges(&g) == RISK_LEFT);
    g.enemy[CHIME_KITE] = (Enemy){.hp = 10, .x = 3, .z = 1, .wave = 8};
    assert(threatEdges(&g) == (RISK_LEFT | RISK_RIGHT));
    g.enemy[BOLT].z = -3;
    g.enemy[BOLT].x = -.1f;
    assert(threatEdges(&g) == (RISK_LEFT | RISK_RIGHT | RISK_BELOW));
    g.enemy[BOLT].x = .1f;
    g.enemy[PEAL].under = 1;
    g.enemy[CHIME_KITE].hp = 0;
    assert(threatEdges(&g) == RISK_BELOW);
    g.enemy[BOLT].z = 4;
    pitch = .6f;
    assert(threatEdges(&g) == RISK_ABOVE);
    pitch = 0;
    g.enemy[BOLT].x = 2;
    assert(!threatEdges(&g));
    lensScale = 1.6f;
    assert(threatEdges(&g) == RISK_RIGHT);
    g.enemy[BOLT].wind = 0;
    assert(!threatEdges(&g));

    // Same crypt pillar and attacker as lastStep in tests/feel.c.
    int id = CRYPT_FOES + 3;
    g.p = (Save){.area = CRYPT, .x = -7.1f, .z = -8.46f};
    g.enemy[id] = (Enemy){.x = g.p.x, .z = g.p.z - 3.08f, .hp = 1, .wind = 25};
    eye = (V){g.p.x, 1, g.p.z};
    assert(!clear(CRYPT, g.p.x, g.p.z, g.enemy[id].x, g.enemy[id].z) && !threatEdges(&g));
    g.p.x = g.enemy[id].x = eye.x = 0;
    g.p.z = eye.z = CRYPT_LINE;
    g.enemy[id].z = g.p.z + 3;
    yaw = PI;
    assert(!threatEdges(&g));
    g.p.z += .1f;
    assert(threatEdges(&g) == RISK_BELOW);

    // The wisp can finish its wind-up, even fall, while the sparks
    // are traveling. The flying threat still needs a visible direction.
    g.enemy[id].wind = 0;
    assert(!threatEdges(&g));
    fire(&g, id, 0, g.p.x, g.p.z + 3, PI, 8, 9);
    Missile *bolt = g.fight.shots;
    assert(bolt->left > 0 && bolt->owner == id);
    assert(threatEdges(&g) == RISK_BELOW);
    g.enemy[id].hp = 0;
    assert(threatEdges(&g) == RISK_BELOW);
    g.p.z = CRYPT_LINE;
    assert(!threatEdges(&g));
    g.p.z += .1f;
    yaw = 0;
    assert(!threatEdges(&g)); // On-screen projectile.
    yaw = PI;
    bolt->owner = -1;
    assert(!threatEdges(&g)); // Including a returned enemy shot.
    bolt->owner = id;
    bolt->dz = 1;
    assert(!threatEdges(&g)); // Departing.
    bolt->dz = -1;
    bolt->left = 1;
    assert(!threatEdges(&g)); // Not enough reach.
    bolt->left = 8;
    bolt->x = g.p.x + 3;
    assert(!threatEdges(&g)); // Passing far to one side.
    bolt->x = g.p.x;
    // Keep the second spark inside the near pillars.
    fire(&g, id, 0, g.p.x + 1, g.p.z, -PI / 2, 8, 9);
    assert(missileLine(CRYPT, g.fight.shots[1].x, g.fight.shots[1].z, g.p.x, g.p.z));
    assert(threatEdges(&g) == (RISK_LEFT | RISK_BELOW));
    g.fight.shots[1].left = 0;
    bolt->x = eye.x = g.p.x = -7.1f;
    bolt->z = -11.54f;
    bolt->dz = 1;
    eye.z = g.p.z = -8.46f;
    yaw = 0;
    assert(!threatEdges(&g)); // Pillar.
    puts("PASS flying sparks after release, reflection, cover, expiry, two sides and the refuge");
    eye = from;
    yaw = turn;
    pitch = slope;
    lensScale = zoom;
    puts("PASS threats around the lens, group focus, zoom, cover, refuge, retreat and return");
}

// A mirrored hand changes the winding in camera space. Both cuffs still
// face the same way. Alternate joints in one model, including the last
// legal index, and compare exact packed vertices against ordinary triangles.
static void bothCuffs(void) {
    static const JointPoint points[] = {
        {0, -128, 0, 0}, {0, -128, 0, MAX_JOINTS - 1},
        {768, 0, 0, 0}, {768, 0, 0, MAX_JOINTS - 1},
        {0, 768, 0, 0}, {0, 768, 0, MAX_JOINTS - 1}};
    static const Facet faces[] = {
        {0, 2, 4, 0, BACK_HIDDEN}, {1, 3, 5, 1, BACK_HIDDEN | 15},
        {1, 5, 3, 0, 6}, {0, 4, 2, 1, BACK_HIDDEN | 7}};
    const Model model = {points, faces, COUNT(points), COUNT(faces)};
    Rig r = {0};
    const Color cloth[] = {0x33225a, 0xf45d19};
    paintRig(&r, cloth, COUNT(cloth));
    r.pose[0] = (Joint){{-1, 2, 3}, {1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    r.pose[MAX_JOINTS - 1] = r.pose[0];
    r.pose[MAX_JOINTS - 1].pos.x = 1;
    r.pose[MAX_JOINTS - 1].x.x = -1;
    V v[COUNT(points)], saved = eye;
    int at = nv;
    modelVertices(&r, &model, v);
    for (int side = -1; side <= 1; side++) {
        eye = (V){1, 1, 3 + side};
        nv = at;
        if (side >= 0) {
            tri(v[0], v[2], v[4], r.palette[0][0]);
            tri(v[1], v[3], v[5], r.palette[1][15]);
        }
        tri(v[1], v[5], v[3], r.palette[0][6]);
        if (side <= 0)
            tri(v[0], v[4], v[2], r.palette[1][7]);
        int end = nv;
        drawModel(&r, &model);
        assert(nv - end == end - at);
        assert(!memcmp(verts + at, verts + end, sizeof *verts * (nv - end)));
    }
    nv = at;
    eye = saved;
    puts("PASS two cuffs, alternating joints, mirror, edge-on and both sides");
}

int main(void) {
    bothCuffs();
    aroundTheLens();
    snowOnTheRoof();
    furnished();
    meshChecks();
    packingChecks();
    nv = 0;
    watchtower();
    float wall = 0;
    for (int i = 0; i < nv; i++)
        wall = fmaxf(wall, dist(verts[i].x - 8, verts[i].z - 69));
    printf("Watchtower %d triangles, maximum radius %.4f m\n", nv / 3, wall);
    assert(nv > 600 && nv < 1800 && wall <= 4.0f);
    nv = 0;
    footworkChecks();
    antlersAtRest();
    firesideHands();
    greetings();
    mealPoses();
    flightBounds();
    courierChecks();
    for (int cut = 0; cut < BODY_CUTS; ++cut) {
        maulPoses(cut);
        carriedSword(cut);
        staffPoses(cut);
    }
    smithContact();
    Game crowd = {.page = PLAY};
    int samples = 0;
    for (int i = 0; i < RESIDENTS; i++) {
        int id = actorSite(i);
        const Site *site = sites + id;
        crowd.p.area = site->area;
        for (int step = 0; step < 318; step++) {
            crowd.tick = crowd.poseTime = step;
            float angle = step * .029f, range = 4.9f + 3.34f * cosf(step * .04f);
            crowd.p.x = site->x + range * sinf(angle);
            crowd.p.z = site->z + range * cosf(angle);
            Neighbor before = crowd.folk[i];
            updateNeighbors(&crowd, !step);
            Neighbor now = crowd.folk[i];
            if (step) {
                assert(fabsf(remainderf(now.facing - before.facing, 2 * PI)) < .113f);
                assert(fabsf(now.glance - before.glance) < .088f);
            }
            if (step % 3 == 0) {
                nv = printCount = 0;
                villager(&crowd, id, (V){0}, now.facing, range);
                bounds();
                workingPose(id, range);
                samples++;
                if (!(step % 15)) {
                    nv = printCount = 0;
                    villager(&crowd, id, (V){0}, now.facing, 15.5f);
                    bounds();
                    workingPose(id, 15.5f);
                    nv = printCount = 0;
                    passingVillager(&crowd, id, (V){0}, now.facing, range, false);
                    assert(!nv && !printCount);
                }
            }
        }
    }
    printf("PASS %d working and greeting poses for %d people\n", samples, RESIDENTS);
    mirrorBudget();
    loadoutBudget();
    closePoses();
    aLetterForQuill();
    whoHasTheFloor();
    articulated();
    bowTiming();
    stanceContinuity();
    Joint base, elbow;
    V hinge = {.24f, .99f, .04f};
    rootJoint(&base, (V){6, 3, 4}, .85f, 1.05f);
    rotateJoint(&elbow, &base, hinge, .64f, .314f, 1.2f);
    V a = transform(&base, hinge), b = transform(&elbow, hinge);
    assert(dist(a.x - b.x, a.y - b.y) + fabsf(a.z - b.z) < .0001f);
    Game g = {.page = PLAY};
    for (int i = 0; i < RESIDENTS; i++)
        for (int n = 0; n < 2; n++) {
            nv = printCount = 0;
            villager(&g, actorSite(i), (V){0}, .36f, n ? 20 : 2);
            bounds();
        }
    for (int f = SLIPCUT; f <= MEND; f++) {
        g.p.weapon = g.attackId = f == SLIPCUT ? SWORD : STAFF;
        g.fight.action.form = f;
        for (int age = 0; age < forms[f].duration; age++) {
            g.attack = forms[f].duration - age;
            g.poseTime = age;
            nv = printCount = 0;
            traveler(&g, (V){0}, .22f * age);
            bounds();
        }
    }
    for (int n = 0; n < noutfits; n++) {
        g.p.outfit = outfits[n].id;
        for (int w = 0; w < COUNT(gear); w++)
            for (int i = 0; i < 144; i++) {
                g.p.coat = i % DYES_COAT;
                g.p.style = (i / 3) % HAIRCUTS;
                g.p.features = (i / 7) % FEATURES;
                g.p.hair = i % DYES_HAIR;
                g.p.skin = (i / 5) % SKIN_TONES;
                g.p.weapon = gear[w].id;
                g.attackId = g.p.weapon;
                g.fight.action.form = w == 1   ? DRAW_BOW
                                      : w == 2 ? KINDLE
                                      : w == 3 ? i < 36 ? SWING_BELL : GREAT_TOLL
                                               : i / 18;
                if (i >= 72)
                    g.fight.action.form = 0;
                g.attack =
                    i < 72 ? forms[g.fight.action.form].duration - (i % (w == 3 ? 36 : 18)) : 0;
                if (w == 1 && i >= 18 && i < 72) {
                    int t = i - 18;
                    g.fight.action.form = SUNSTRING;
                    g.attack = forms[SUNSTRING].duration - t;
                    g.fight.action.tension = (int)clamp(t - NOCKED, 0, STRING_POWER);
                }
                g.p.signals = i >= 18 ? KINGFISHER : 0;
                g.p.upgrades = i % 2 ? 3 : 0;
                g.p.flags = i % 2 ? FORGED : 0;
                g.dodge = i >= 72 && i < 88 ? i % 16 : 0;
                g.dashX = sinf((i + 7 * w) * .734f);
                g.dashZ = cosf((i + 7 * w) * .734f);
                g.shield = i > 115;
                g.fight.parry = g.shield ? 1 : 0;
                g.fight.brace = i > 115 ? 1 + (i - 116) % BRACE_TICKS : 0;
                g.stride = 1.19f;
                g.walk = i * PI / 24;
                nv = printCount = 0;
                closeBounds(&g);
                nv = 0;
                traveler(&g, (V){0}, i * .45f);
                bounds();
            }
    }
    printf("PASS %d first person poses, peak %d triangles\n", visorCount, visorPeak / 3);
    printf("PASS %d villager and %d traveler poses, peak %d triangles\n", 2 * RESIDENTS,
           144 * COUNT(gear) * noutfits, peak / 3);
    fflush(stdout);
    assert(peak <= 2400 * 3);
    for (int i = 0; i < 120; i++) {
        float t = i * .1123f;
        nv = printCount = 0;
        drake((V){0}, t, t, 1, i % 2, (i % 3) / 2.f, i % 3 ? BELLWING_BOW + i % 2 : -1);
        creatureBounds();
        nv = printCount = 0;
        hare((V){0}, t, t, 1, t, (i % 5) / 4.f, i % 3 ? RABBIT_SCARF + i % 2 : -1);
        creatureBounds();
    }
    puts("PASS 240 companion poses");
    float minTap = 4, maxTap = -4, step = 0;
    for (int facing = 0; facing < 8; facing++) {
        float before = 0;
        for (int i = 0; i < 244; ++i) {
            float level = i < 220 ? clamp(i / 43.f, 0, 1) : clamp(1 - (i - 220) / 15.f, 0, 1);
            Buddy b = {.yaw = facing * PI / 4, .settled = level, .bank = .51f * (1 - level)};
            nv = printCount = 0;
            trailDrake(&b, HOME, 0, (244 * facing + i) * DT, .649f, false, -1);
            creatureBounds();
            float y = 5;
            for (int n = 0; n < nv; n++)
                y = fminf(y, verts[n].y);
            if (i)
                step = fmaxf(step, fabsf(y - before));
            before = y;
            if (level == 1) {
                minTap = fminf(minTap, y);
                maxTap = fmaxf(maxTap, y);
            }
        }
    }
    printf("Trail bellwing soles %.5f to %.5f, fastest step %.5f m\n", minTap, maxTap, step);
    fflush(stdout);
    assert(minTap > -.015f && maxTap < .016f && step < .238f);
    puts("PASS 1952 landing, folded, takeoff and banking poses");
    for (int j = -1; j <= 1; j += 2) {
        const V seam[] = {{869.f * j / 1024, 1503.f / 1024, 126.f / 1024},
                          {734.f * j / 1024, 887.f / 1024, -591.f / 1024}};
        for (int i = 0; i < 256; i++) {
            Joint arm, tip;
            rootJoint(&arm, (V){0, .23f, .44f}, i * .083f, .641f);
            arm.y = scaleV(arm.y, .851f);
            bellwingFold(&tip, &arm, j, -.5f + i * .01f);
            for (int k = 0; k < 2; k++) {
                V a = transform(&arm, seam[k]), b = transform(&tip, seam[k]);
                assert(fabsf(a.x - b.x) + fabsf(a.y - b.y) + fabsf(a.z - b.z) < .00001f);
            }
        }
    }
    puts("PASS 512 wing folds with sealed spars");
    for (int k = 0; k < PETS; k++) {
        float low = 1, high = -1, side = 0, fore = 0, aft = 0;
        for (int i = 0; i < 540; i++) {
            nv = printCount = 0;
            restingFriend((V){0}, PI, i * .0333f, k == HARE ? .864f : .627f, k, -1);
            creatureBounds();
            float pad = 3;
            for (int n = 0; n < nv; n++) {
                Vertex v = verts[n];
                side = fmaxf(fabsf(v.x), side);
                fore = fmaxf(fore, -v.z);
                aft = fmaxf(aft, v.z);
                if (fabsf(v.x) < .51f && fabsf(v.z) < .49f)
                    pad = fminf(pad, v.y);
            }
            low = fminf(low, pad);
            high = fmaxf(high, pad);
        }
        printf("Resting pet %d lowest contact %.3f to %.3f m\n", k, low, high);
        printf("Roost span %.3f m, front %.3f m, back %.3f m\n", side, fore, aft);
        assert(side < 1.042f && fore < .78f && aft - .041f < .667f);
        assert(high < .019f && low > -.067f);
    }
    puts("PASS 1080 sleeping poses, wings in the alcove and feet on the cushions");
    // A visitor is fully grown. Check both sides of the room and the
    // whole way from standing at attention to sound asleep. The tips
    // must stay off the rails, the paws in contact with the bed.
    {
        Game guest = {.page = TALK, .p = {.area = DRAGON_HOUSE, .roost = ROOST_READ}};
        float lowest = 8, highest = -8, widest = 0, longest = 0;
        int samples = 0;
        for (int i = 0; i < ROOST_GUESTS; ++i) {
            guest.dialog = ROOST_BED + i;
            for (int j = -1; j <= 1; ++j) {
                guest.p.z = j * 3;
                for (int tick = 0; tick < 360; ++tick) {
                    nv = printCount = 0;
                    guest.household.settling = clamp(120 + TUCK_IN_TICKS - tick, 0, TUCK_IN_TICKS);
                    roostVisitor(&guest, i, (V){0}, tick / 42.f + 3 * j);
                    creatureBounds();
                    float pad = 8;
                    for (int n = 0; n < nv; ++n) {
                        Vertex v = verts[n];
                        longest = fmaxf(longest, fabsf(v.x));
                        widest = fmaxf(widest, fabsf(v.z));
                        pad = fminf(pad, v.y);
                    }
                    lowest = fminf(lowest, pad);
                    highest = fmaxf(highest, pad);
                    ++samples;
                }
            }
        }
        printf("Visitors on quilts %.3f..%.3f m, sides %.3f, ends %.3f\n", lowest, highest, widest, longest);
        assert(lowest > -.02f && highest < .02f);
        assert(widest < 1.66f && longest < 1.88f);
        printf("PASS %d visiting dragon poses on the quilt\n", samples);
    }
    // Up close, whatever it is. The last test left the camera a field away.
    eye = (V){0, 1, -4};
    for (int k = 0; k < KINDS; k++) {
        for (int i = 0; i < 96; i++) {
            float t = i * .061f;
            nv = printCount = 0;
            wildModel(k, (V){0}, t, t, t, i / 95.f, 1, (Point){0}, .5f + .5f * cosf(1.37f * t));
            assert(nv > 390 && nv < 5800);
            for (int j = 0; j < nv; j++)
                assert(fabsf(verts[j].x) < 2.3f && fabsf(verts[j].z) < 2.3f &&
                       verts[j].y > (k == SKIMMER ? -1.12f : -.071f) && verts[j].y < 3.13f);
        }
    }
    printf("PASS %d field guide poses\n", KINDS * 96);
    // From a field away a hare is the same animal in far fewer corners.
    // It has to stand on the same ground and take up the same room.
    for (int i = 0; i < 96; i++) {
        float t = i * .061f, low[2], high[2];
        int corners[2];
        for (int far = 0; far < 2; far++) {
            eye = (V){0, 1, far ? -30 : -4};
            nv = printCount = 0;
            wildModel(MEADOW_HARE, (V){0}, t, t, t, i / 95.f, 1, (Point){0}, .5f);
            low[far] = 9, high[far] = -9, corners[far] = nv;
            for (int j = 0; j < nv; j++) {
                assert(fabsf(verts[j].x) < 1 && fabsf(verts[j].z) < 1);
                low[far] = fminf(low[far], verts[j].y), high[far] = fmaxf(high[far], verts[j].y);
            }
        }
        // Up close, faces turned away aren't drawn. So a fifth of the whole
        // model, and a third of what's left of it.
        assert(corners[1] * 5 < riverHare.triangles * 3 && corners[1] * 3 < corners[0] && corners[1] > 90);
        assert(low[1] > -.071f && fabsf(low[1] - low[0]) < .09f && fabsf(high[1] - high[0]) < .16f);
    }
    eye = (V){0, 1, -30};
    puts("PASS 96 hares across a field, the same size on the same ground");
    for (int k = IVI_PAGES; k < KINDS; k++) {
        for (int i = 0; i < 128; i++) {
            float t = .068f*i, f=(i%32)/31.f;
            nv = printCount = 0;
            valleyAnimal(k, (V){0}, t, t, 2*t, f, 1, (Point){0}, k==LOCKET_OWL?f:0, 1-f);
            assert(nv > 390 && nv < 5800);
            for (int j = 0; j < nv; j++)
                assert(fabsf(verts[j].x) < 2.3f && fabsf(verts[j].z) < 2.3f &&
                       verts[j].y > (k == LOCKET_OWL ? -.75f : -.19f) && verts[j].y < 3.13f);
        }
    }
    printf("PASS %d foraging and flying poses\n", (KINDS-IVI_PAGES) * 128);
    for (int i = 0; i < 180; i++) {
        float t = i * .104f;
        nv = printCount = 0;
        sunhart((V){0}, t, t, t, i / 179.f, 1, true, .6f, (Point){0}, (HartSpring){0});
        creatureBounds();
        g.p.riding = 1;
        g.walk = t;
        nv = printCount = 0;
        traveler(&g, (V){0}, t);
        for (int j = 0; j < nv; j++)
            assert(isfinite(verts[j].y) && verts[j].y > .48f && verts[j].y < 3.5f);
    }
    puts("PASS 180 post runs and seated poses");
    for (int i = 0; i < 48; i++) {
        float angle = i * .131f;
        Point grade = {.33f * cosf(angle), .41f * sinf(angle)};
        nv = printCount = 0;
        sunhart((V){0}, 0, .271f, .014f, 0, 1, false, 0, grade, (HartSpring){0});
        float feet[4] = {9, 9, 9, 9};
        for (int j = 0; j < nv; j++) {
            Vertex v = verts[j];
            int k = (v.x > 0) + 2 * (v.z > 0);
            feet[k] = fminf(feet[k], v.y - v.x * grade.x - v.z * grade.z);
        }
        for (int k = 0; k < 4; k++)
            assert(feet[k] > -.111f && feet[k] < .122f);
    }
    puts("PASS grade changes under all four hooves");
    for (int kind = 0; kind < SPECIES; ++kind) {
        float low = 10, high = -10;
        int most = 0;
        for (int i = 0; i < 180; ++i) {
            float t = i * .164f;
            const Species *s = species + kind;
            Enemy foe = {.state = i < 72    ? CHASE
                                  : i < 156 ? WARNING
                                            : RECOVER,
                         .walk = t,
                         .speed = i < 72 ? s->speed : 0,
                         .yaw = t * .35f,
                         .toy = kind == CROWN_ROOK                   ? ROOK
                                : i % 2 == 0 && kind == HOUND        ? BOLT
                                : i % 2 == 0 && kind == LANTERN_MOTH ? PEAL
                                                                     : 0,
                         .move = kind == CROWN_ROOK ? CLOCK_RUSH + i % 3 : 0,
                         .windLength = kind == CROWN_ROOK ? 84 : 0,
                         .drive = kind == CROWN_ROOK && i < 20 ? RUSH_LENGTH - i : 0,
                         .pulse = kind == WARDEN && i % 2,
                         .wind = (i >= 72 && i < 156) ? 156 - i : 0,
                         .stun = i > 172,
                         .flash = i % 32 < 9 ? i % 32 : 0,
                         .wait = i >= 156 ? s->rest + 156 - i : 0};
            nv = printCount = 0;
            if (kind == STAR_HERON) {
                // Vesper is built in room coordinates by the Noon Cage.
                // Test the same builder at all three locks and after release.
                Game bird = {.p = {.area = MERIDIAN, .keeper = SAW_HERON | (i % 4)},
                             .poseTime = i * 9};
                bird.enemy[VESPER] = foe;
                bird.enemy[VESPER].windLength = 84;
                bird.enemy[VESPER].move = i % 3;
                bird.heron.loose = i % 65;
                bird.heron.ray = i % 17;
                vesperModel(&bird);
            } else
                opponent(&foe, kind, (V){0}, t, (Point){0});
            assert(nv > 300 && nv % 3 == 0 && nv < 8400);
            if (nv > most)
                most = nv;
            for (int j = 0; j < nv; j++) {
                Vertex v = verts[j];
                if (kind == STAR_HERON)
                    assert(isfinite(v.y) && dist(v.x, v.z) < 9.61f);
                else
                    assert(isfinite(v.y) && fabsf(v.x) < 3 && fabsf(v.z) < 3);
                low = fminf(low, v.y);
                high = fmaxf(high, v.y);
            }
        }
        printf("Opponent %d height %.3f..%.3f peak %d triangles\n", kind, low, high, most / 3);
        fflush(stdout);
        if (kind == STAR_HERON)
            assert(low > -.08f && high > 5 && high < 9.61f);
        else
            assert(low > -.08f && high < 4.7f);
    }
    for (int kind = HOUND; kind < SPECIES; kind++) {
        if (kind >= BRASS_OWL && kind <= STAR_HERON) // Their own rooms see them off.
            continue;
        Enemy foe = {.yaw = 1.6f};
        for (int j = 0; j < STILL_TICKS; j++) {
            foe.fading = STILL_TICKS - j;
            foe.flash = j < 9 ? 9 - j : 0;
            nv = printCount = 0;
            opponent(&foe, kind, (V){0}, .167f, (Point){0});
            assert(nv % 3 == 0 && nv < 6400);
            if (j < 20)
                assert(nv > 90);
            if (j == STILL_TICKS - 1) // Dot's four don't go anywhere, and nor does the Plug or the Headwind. They never blink out on the way
                assert((kind >= HARROW && kind <= HARP) || kind == PLUG || kind == HEADWIND || kind == CHANDELIER || kind == DUST_BUNNY || kind == SHUSH ? nv > 300 : nv == 0);
            for (int v = 0; v < nv; v++)
                assert(isfinite(verts[v].y) && verts[v].y > -.16f && verts[v].y < 6.2f);
        }
    }
    printf("PASS %d ember poses and complete fade\n", (SPECIES - 3) * STILL_TICKS);
    printf("PASS %d opponent poses\n", SPECIES * 180);
}
