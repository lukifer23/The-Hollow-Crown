#include "interface.h"
#include "rig.h"

static V at(V center, float a, float reach, float h) {
    return (V){center.x + reach * sinf(a), center.y + h, center.z + reach * cosf(a)};
}

static void lily(const WindFlower *f, bool used, float t) {
    V root = {f->bud.x, surface(BLACKROOT, f->bud.x, f->bud.z) + .028f, f->bud.z};
    float a = atan2f(f->petal.x - f->bud.x, f->petal.z - f->bud.z);
    float len = dist(f->petal.x - f->bud.x, f->petal.z - f->bud.z);
    Color tint = used ? 0x419796 : f->ink;
    taper(root.x, root.y - .16f, root.z, .714f, .961f, .222f, 12, 0x217e66);
    taper(root.x, root.y + .063f, root.z, .636f, .521f, .097f, 12, tint);
    for (int j = 0; j < 12; j++) {
        float u = a + j * PI / 6;
        float h = .295f + .047f * sinf(t * 3.24f + 1.2f * j);
        float r = j % 2 ? 1.632f : 1.337f;
        V tip = at(root, u, r, h);
        V left = at(root, u - .324f, .91f, .174f), right = at(root, u + .324f, .91f, .174f);
        V near = at(root, u, .48f, .087f), mid = at(root, u, .91f, h);
        Color c = j % 2 ? tint : 0x29b78d;
        tri(near, left, mid, shade(c, .726f));
        tri(near, right, mid, c);
        tri(mid, left, tip, c);
        tri(mid, right, tip, shade(c, 1.174f));
        tri(left, tip, at(root, u - .167f, 1.17f, h), 0xffec95);
        if (j % 2) {
            V stem = at(root, u, .549f, .292f);
            limb(near, stem, .041f, .018f, 3, 0xb8475a);
            taper(stem.x, stem.y - .026f, stem.z, .056f, .036f, .103f, 4, 0xffee93);
        }
    }
    // Mark the downhill direction even when all the petals are home.
    V point = at(root, a, .621f, .225f);
    for (int sign = -1; sign <= 1; sign += 2)
        limb(point, at(root, a + sign * 2.37f, .397f, .225f), .114f, .032f, 4, 0xffedb0);
    for (int j = 0; j < 8; j++) {
        float v = fmodf(t * .419f + j * .125f, 1);
        V p = at(root, a + 2.117f * j + .731f * t, .852f + .341f * sinf(j + t), .34f + 1.13f * v);
        taper(p.x, p.y, p.z, (1 - v) * .049f, 0, .232f, 4, GOLD);
    }
    if (used)
        return;
    // Rising pollen follows a shallow arc ending at the floating petal.
    float height = petalHeight(f) - root.y;
    for (int j = 0; j < 8; j++) {
        float v = fmodf(t * .31f + j * .125f, 1);
        V p = at(root, a + .057f * sinf(12 * v + t), len * v,
                 .8f + (height - .8f) * v + .979f * sinf(PI * v));
        taper(p.x, p.y, p.z, .093f, 0, .216f, 4, j % 2 ? tint : CREAM);
    }
}

static void floating(const WindFlower *f, float t) {
    float x = f->petal.x, y = petalHeight(f) + .104f * sinf(3 * t + f->bit), z = f->petal.z;
    Joint pose;
    rootJoint(&pose, (V){x, y, z}, yaw + .47f * sinf(t * 3.2f), 1);
    rotateJoint(&pose, &pose, (V){0}, .134f * cosf(1.6f * t), 0, .23f * sinf(t * 2));
    V low = transform(&pose, (V){0, -.76f, 0}), mid = transform(&pose, (V){0, .142f, -.181f});
    V v = low;
    for (int i = -7; i <= 7; i++) {
        float u = i * PI / 7;
        float height = .74f * cosf(u);
        float x = sinf(u) * (.489f + .217f * cosf(u));
        V p = transform(&pose, (V){x, height, x * x * .32f});
        tri(v, p, mid, shade(f->ink, i % 3 ? .978f : 1.25f));
        limb(v, p, .053f, .036f, 4, 0xfffbcb);
        v = p;
    }
    V vein = transform(&pose, (V){0, -.281f, -.201f});
    limb(low, vein, .067f, .061f, 4, 0xffeda9);
    limb(vein, transform(&pose, (V){0, .481f, -.178f}), .067f, .006f, 5, 0xfff4be);
    for (int i = -1; i <= 1; i += 2) {
        V tip = transform(&pose, (V){.386f * i, .291f, .01f});
        limb(vein, tip, .061f, .021f, 5, 0xfff8b5);
    }
    for (int i = 0; i < 11; i++) {
        float a = 2 * PI * i / 11 + t * .693f;
        V q = transform(&pose, (V){.868f * sinf(a), .978f * cosf(a), -.041f});
        taper(q.x, q.y - .077f, q.z, .071f, 0, .211f, 4, i % 2 ? GOLD : CREAM);
    }
}

void lilies(const Game *g) {
    float t = g->poseTime * DT;
    for (int i = 0; i < PETALS; i++) {
        const WindFlower *f = windFlowers + i;
        bool used = g->p.petals & f->bit;
        if (inView(f->bud.x, f->bud.z, 3) && dist(eye.x - f->bud.x, eye.z - f->bud.z) < 44)
            lily(f, used, t);
        if (!used && inView(f->petal.x, f->petal.z, 2))
            floating(f, t);
    }
}

void letterPanel(const Game *g) {
    rect(0, 0, 640, 480, INK, 164);
    panel(18, 22, 604, 436);
    label(-320, 34, 1, GOLD, "A Letter to Yesterday");
    int ink = wingInk(&g->p);
    label(-320, 83, 0, ink ? TEAL : CREAM, "%s",
          ink ? "Delivered   /   Quest complete" : "Dear Fox, here's what I saw when the sun rose.");
    for (int j = 0; j < 2; j++) {
        int x = 47 + 290 * j;
        bool chosen = g->row == j;
        Color tint = j ? 0x74f0ca : 0xff9fbc;
        rect(x - 5, 123, 266, 193, chosen ? tint : 0x50495d, 255);
        rect(x - 5, 316, 266, 48, chosen ? SELECTED : 0x162339, 255);
        label(-(x + 128), 327, 0, chosen ? CREAM : MUTED, "%s",
              j ? "The greenwood" : "The rose mountains");
        if (ink == j + 1)
            icon(x + 5, 326, 22, I_CHECK, tint);
    }
    label(-320, 372, 0, TEAL, "%s",
          !ink ? "Send one picture. Unlock both wing colors."
          : g->p.skyInk == 1 ? "Fox kept the mountains. The check marks your wings."
                             : "Fox kept the greenwood. The check marks your wings.");
    label(-320, 413, 0, CREAM, "Left / Right   Choose      A   %s      B   Leave",
          !ink ? "Send" : ink == 1 + g->row ? "Read reply" : "Change color");
}
