#include "rig.h"

// A sailback's long outer fingers fold back over the haunch, leaving the
// chest and both eyes clear. The secondaries lag the wrist on each stroke.
enum {
    PLUM = 0x553059,
    PLUME_RIB = 0x853450,
    TERRACOTTA = 0xc34f43,
    MARIGOLD = 0xfa9c34,
    HONEY = 0xffcd55,
    SILK = 0xffe9a4,
    OPAL = 0x80ffff,
    JET = 0x201934
};

static V pt(const Joint *j, float x, float y, float z) {
    return transform(j, (V){x, y, z});
}
static V between(V a, V b, float t) {
    return addV(scaleV(a, 1 - t), scaleV(b, t));
}
static void plume(V root, V point, V edge, Color front, Color back) {
    V tip = between(root, point, .56f);
    tri(root, addV(tip, edge), point, front);
    tri(root, addV(tip, scaleV(edge, -1)), point, back);
}
static void wing(const Joint *j, const SkyPose *p, int s, bool far) {
    float fly = 1 - p->fold;
    float upper = fly * (.24f + .61f * sinf(p->beat)),
          outer = fly * (.17f + .86f * sinf(p->beat - .78f));
    V pivot = pt(j, s * .4f, .15f, .53f);
    V elbow = pt(j, s * (.86f + fly * (1.15f * cosf(upper) - .32f)), .39f + .968f * sinf(upper),
                 -.59f + .41f * fly);
    V wrist = pt(j, s * (.92f + fly * (2.27f * cosf(upper) - .14f)),
                 1.32f + 1.88f * sinf(upper) - 1.11f * fly, .18f + 1.25f * fly);
    V last = pt(j, s * .42f, -.12f, -1.56f);
    tri(pivot, elbow, wrist, MARIGOLD);
    tri(pivot, elbow, last, TERRACOTTA);
    limb(pivot, elbow, .212f, .128f, 4, PLUM);
    limb(elbow, wrist, .14f, .104f, 4, PLUME_RIB);
    V nail = pt(j, s * (1.22f + 1.98f * fly * cosf(upper)),
                1.72f - .98f * fly + 1.88f * sinf(upper), .37f + 1.41f * fly);
    limb(wrist, nail, .107f, 0, 5, SILK);
    static const float arc[][3] = {{3.58f, .04f, -.78f},   {3.09f, .213f, -2.27f},
                                   {2.18f, .24f, -3.39f},  {1.09f, .02f, -3.95f},
                                   {-.17f, -.21f, -3.86f}, {-1.04f, -.37f, -3.39f}};
    V prev = wrist, heel = elbow;
    for (int k = 0; k < COUNT(arc); k++) {
        const float *beam = arc[k];
        V open = addV(
            wrist, vector(j, (V){s * beam[0] * cosf(outer),
                                 beam[1] + beam[0] * sinf(outer) + .21f * sinf(p->beat - k * .31f),
                                 beam[2]}));
        V shut = pt(j, s * (.593f + .074f * k), .52f - .18f * k, -3.51f + .33f * k);
        V tip = between(shut, open, fly);
#if defined(__APPLE__) && defined(DF_REPLAY_AUDIT)
        if (!k) appleDisplay.flight.wing[s>0]=tip;
#endif
        V root = k < 3 ? wrist : between(wrist, elbow, (k - 2) * .333f);
        if (k) {
            V prevRoot = k <= 3 ? wrist : between(wrist, elbow, (k - 3) * .333f);
            V notch = between(between(prev, tip, .5f), root, .134f);
            V left = between(prevRoot, prev, .78f), right = between(root, tip, .78f);
            V stripe = between(root, notch, .795f);
            Color gold = k % 2 ? HONEY : MARIGOLD;
            if (k >= 3)
                tri(prevRoot, root, left, gold);
            tri(root, left, stripe, gold);
            tri(root, stripe, right, k % 2 ? MARIGOLD : 0xffb942);
            quad(left, prev, notch, stripe, k % 2 ? TERRACOTTA : 0xb7444d);
            quad(stripe, notch, tip, right, k % 2 ? PLUME_RIB : TERRACOTTA);
            if (!far) {
                V seed = between(root, notch, .59f),
                  side = scaleV(addV(tip, scaleV(prev, -1)), .115f);
                V shift = scaleV(j->y, fly * .019f);
                plume(addV(between(root, notch, .4f), shift),
                      addV(between(root, notch, .74f), shift), side, k % 2 ? SILK : 0xffda67,
                      k % 2 ? HONEY : SILK);
                if (k == 2)
                    limb(seed, addV(seed, scaleV(j->y, .033f)), .103f, .081f, 5, PLUME_RIB);
            }
        }
        if (!far || !k)
            limb(root, tip, k ? .049f : .113f, 0, k ? 3 : 5, k ? TERRACOTTA : PLUM);
        if (!k) {
            heel = tip;
            V streamer = addV(heel, vector(j, (V){s * .57f, .14f * sinf(p->beat), -.737f}));
            plume(between(wrist, heel, .68f), streamer, scaleV(j->z, .242f), SILK, HONEY);
        }
        prev = tip;
    }
    tri(last, prev, elbow, 0xdb663b);
}

static void crown(const Joint *j, float t, bool far, float rest) {
    float h = .11f * sinf(t * 1.9f);
    V start = pt(j, 0, .074f, .69f), bend = pt(j, 0, .51f + .166f * rest, 1.396f);
    V brow = pt(j, 0, .67f + h + .21f * rest, 2.04f - .164f * rest);
    limb(start, bend, .526f, .416f, 6, TERRACOTTA);
    limb(bend, brow, .445f, .303f, 6, MARIGOLD);
    limb(pt(j, 0, -.114f, .91f), addV(brow, scaleV(j->y, -.156f)), .309f, .264f, 5, SILK);
    Joint face;
    rotateJoint(&face, j, (V){0}, .153f + .085f * sinf(t * 2.6f) + .32f * rest,
                (.087f + .31f * rest) * sinf(t * 1.17f), .134f * rest * sinf(t * 2.1f));
    face.pos = brow;
    V cheek = pt(&face, 0, .081f, .431f), snout = pt(&face, 0, -.036f, .89f);
    limb(pt(&face, 0, 0, -.074f), cheek, .39f, .47f, 7, MARIGOLD);
    limb(cheek, snout, .471f, .253f, 7, HONEY);
    limb(pt(&face, 0, -.22f, .27f), pt(&face, 0, -.174f, .956f), .269f, .191f, 6, SILK);
    limb(snout, pt(&face, 0, -.095f, 1.095f), .247f, .118f, 6, PLUME_RIB);
    for (int s = -1; s <= 1; s += 2) {
        V horn = pt(&face, .476f * s, .65f, -.24f);
        limb(pt(&face, .245f * s, .254f, .26f), horn, .186f, .094f, 5, PLUM);
        limb(horn, pt(&face, .299f * s, .91f, -1), .108f, 0, 5, SILK);
        for (int k = 0; k < (far ? 1 : 4); k++) {
            V barb = pt(&face, s * (.937f - .065f * k), .37f - .25f * k, -.673f + .092f * k);
            plume(pt(&face, .189f * s, .14f - .065f * k, .63f), barb, scaleV(face.y, .181f),
                  k % 2 ? SILK : HONEY, k % 2 ? MARIGOLD : TERRACOTTA);
        }
        if (far)
            continue;
        limb(pt(&face, .381f * s, .1f, .525f), pt(&face, .416f * s, .135f, .666f), .174f, .121f, 6,
             PLUM);
        if (fmodf(t, 4.621f) > .147f) {
            limb(pt(&face, .41f * s, .122f, .567f), pt(&face, .455f * s, .151f, .665f), .122f,
                 .089f, 7, OPAL);
            limb(pt(&face, .442f * s, .143f, .616f), pt(&face, .466f * s, .153f, .687f), .064f,
                 .05f, 6, JET);
            limb(pt(&face, .474f * s, .177f, .677f), pt(&face, .478f * s, .19f, .69f), .021f, .022f,
                 4, 0xffffff);
        }
        limb(pt(&face, .376f * s, .291f, .644f), pt(&face, .63f * s, .429f, .02f), .07f, 0, 5,
             SILK);
        limb(pt(&face, .113f * s, .063f, .97f), pt(&face, .128f * s, .116f, 1), .046f, .022f, 5,
             JET);
    }
}

static void tail(const Joint *j, float t, float fold, bool far) {
    V prev = pt(j, 0, 0, -.916f);
    int n = far ? 4 : 8;
    for (int i = 1; i <= n; i++) {
        float u = i / (float)n;
        V tip = pt(j, u * (.986f * sinf(t * 1.691f - 4 * u) + fold),
                   -.54f * sinf(PI * u) - .762f * fold * u, -.916f - 4.19f * u);
        float r = .421f - .37f * u;
        limb(prev, tip, r + .37f / n, r, far ? 4 : 6, i % 2 ? TERRACOTTA : PLUME_RIB);
        if (!far || i == 2)
            plume(prev, addV(tip, scaleV(j->y, .17f + 1.21f * r)), scaleV(j->z, .39f - u * .23f),
                  HONEY, MARIGOLD);
        prev = tip;
    }
    for (int k = -1; k <= 1; k++)
        plume(addV(prev, scaleV(j->z, .27f)),
              addV(prev, vector(j, (V){k * .721f, .191f + .133f * k, k ? -1.07f : -1.71f})),
              scaleV(j->x, .366f), k ? MARIGOLD : SILK, k ? TERRACOTTA : HONEY);
}

Joint sailback(SkyPose p, float t, bool far) {
    Joint root, j;
    rootJoint(&root, (V){p.x, p.y, p.z}, p.yaw, 1);
    rotateJoint(&j, &root, (V){0}, -p.pitch, 0, p.roll);
    V rump = pt(&j, 0, 0, -.89f);
    limb(pt(&j, 0, .031f, -1.59f), rump, .343f, .583f, 6, PLUME_RIB);
    limb(rump, pt(&j, 0, .048f, .512f), .589f, .681f, 8, TERRACOTTA);
    limb(pt(&j, 0, .048f, .501f), pt(&j, 0, .083f, .99f), .68f, .423f, 7, MARIGOLD);
    limb(pt(&j, 0, -.324f, -.82f), pt(&j, 0, -.196f, .92f), .281f, .45f, 6, SILK);
    tail(&j, t, p.fold, far);
    crown(&j, t, far, p.fold);
    for (int s = -1; s <= 1; s += 2) {
        wing(&j, &p, s, far);
        for (int k = -1; k <= 1; k += 2) {
            V hip = pt(&j, s * .41f, -.14f, .756f * k - .213f);
            V knee = pt(&j, s * .531f, -.503f, .556f * k - .451f);
            V heel = pt(&j, s * .48f, -.60f - .538f * p.fold, .764f * k - 1.07f + .83f * p.fold);
            if (p.fold > .97f)
                heel.y = ground(heel.x, heel.z) + .132f;
            limb(hip, knee, .24f, .185f, 4, PLUME_RIB);
            limb(knee, heel, .164f, .095f, 4, PLUM);
            limb(heel, addV(heel, vector(&j, (V){0, -.022f, .41f * p.fold - .18f})), .144f, .107f,
                 4, MARIGOLD);
            if (!far)
                for (int m = -1; m <= 1; m++)
                    limb(addV(heel, scaleV(j.x, .093f * m)),
                         addV(heel, vector(&j, (V){.122f * m, -.098f, .85f * p.fold - .434f})),
                         .059f, 0, 4, SILK);
        }
    }
    stats.actors++;
    return j;
}
