#include "dungeon.h"

// An astronomical instrument built around a marsh bird. Her feet and
// knuckles are hinges, her breast a timepiece. Author in dial space,
// then swivel the whole carriage above its buried bearing.
enum {
    ENAMEL = 0x184268,
    SEA = 0x1f91a0,
    INLAY = 0x86f2de,
    PLUME_RIB = 0xffefb7,
    SAFFRON = 0xffae33,
    PATINA = 0xbe6535,
    INK_BLUE = 0x252445
};
static V offset(V p, float x, float y, float z) {
    return (V){p.x + x, p.y + y, p.z + z};
}
static V part(V a, V b, float q) {
    return (V){a.x + (b.x - a.x) * q, a.y + (b.y - a.y) * q, a.z + (b.z - a.z) * q};
}

static void shell(V p, float w, float h, float d, Color c) {
    V bottom = offset(p, 0, -h, 0), up = offset(p, 0, h, 0), lo = offset(p, 0, -.41f * h, d * .87f),
      hi = offset(p, 0, .34f * h, d * .94f);
    for (int i = 1; i <= 9; i++) {
        float a = 2 * PI * i / 9, s = sinf(a), u = cosf(a);
        V low = offset(p, w * .87f * s, -.41f * h, .87f * d * u),
          high = offset(p, w * .94f * s, .34f * h, d * .94f * u);
        tri(lo, low, bottom, shade(c, .62f + .097f * s));
        quad(lo, low, high, hi, shade(c, .961f + .13f * s + .068f * u));
        tri(hi, high, up, shade(c, 1.16f + .16f * s));
        lo = low;
        hi = high;
    }
}
static void hinge(V p, float r, int j) {
    V cap = offset(p, j * r * .53f, 0, 0);
    limb(offset(p, -j * r * .59f, 0, 0), cap, r, r, 9, PATINA);
    limb(cap, offset(cap, j * .071f, 0, 0), r * .71f, r * .71f, 8, SUNLIT);
    limb(offset(cap, j * .073f, 0, 0), offset(cap, j * .112f, 0, 0), r * .347f, r * .347f, 6,
         ENAMEL);
}
// A folded kite feather. Brass tip, lacquered blade, thin raised quill.
static void quill(V root, V tip, float wide, int side, Color c, Color gild) {
    V ridge = part(root, tip, .52f);
    float x = tip.y - root.y, y = root.x - tip.x;
    float scale = wide * side / fmaxf(.05f, dist(x, y));
    V a = offset(part(root, tip, .32f), x * scale, y * scale, -.076f);
    V b = offset(part(root, tip, .48f), -x * scale, -y * scale, -.095f);
    V end = part(root, tip, .77f);
    V t1 = part(a, tip, .7f), t2 = part(b, tip, .67f);
    ridge.z += .148f;
    tri(root, a, ridge, shade(c, .96f));
    tri(root, ridge, b, shade(c, .76f));
    quad(a, ridge, end, t1, c);
    quad(ridge, b, t2, end, shade(c, .82f));
    tri(t1, end, tip, gild);
    tri(end, t2, tip, shade(gild, .77f));
    tri(ridge, offset(ridge, .054f * side, .031f, .012f), tip, PEARL);
}

static void wing(int j, V scapula, float span, float lift, float kick, float time) {
    float f = .14f * sinf(time * .97f + .071f * j);
    V elbow = offset(scapula, j * (1.23f + .39f * span), .21f + .49f * span + f, -.81f);
    V wrist = offset(elbow, j * (.69f + 1.64f * span), .76f + lift, -.26f);
    V hook = offset(wrist, j * (.53f + .69f * span), 1.28f + .43f * lift, .41f);
    limb(scapula, elbow, .59f, .36f, 7, ENAMEL);
    limb(elbow, wrist, .394f, .305f, 7, SAFFRON);
    limb(wrist, hook, .261f, .024f, 6, PLUME_RIB);
    hinge(elbow, .39f, j);
    hinge(wrist, .36f, j);
    for (int i = 0; i < 10; i++) {
        float u = i / 9.f, arc = sinf(u * PI);
        V a = part(elbow, wrist, u);
        V tip = offset(a, j * (.22f + u * (1.9f + span * .91f)),
                       -2.32f + u * (1.13f + span * 2.66f) - arc * .51f +
                           .17f * sinf(time * 1.61f + u * 3) + lift * u * .62f,
                       -.92f - .98f * arc - u * .46f - kick * arc);
        quill(a, tip, .383f + arc * .087f, j, i % 2 ? 0x4284a5 : 0x295382,
              i % 2 ? PLUME_RIB : 0xff9d3e);
        V b = offset(a, 0, .073f, .16f);
        quill(b, offset(part(a, tip, .63f), .08f * j, -.093f, .39f), .32f, j, i % 2 ? INLAY : SEA,
              0xffd162);
    }
    for (int i = 0; i < 6; i++) {
        float n = i / 5.f;
        V p = part(scapula, elbow, n);
        quill(offset(p, 0, .15f, .38f), offset(p, j * (.41f + .44f * n), -1.42f - .18f * n, -.38f),
              .383f, j, i % 2 ? 0x328694 : ENAMEL, SAFFRON);
    }
    V shoulder = offset(scapula, 0, .05f, 0);
    shell(shoulder, .79f, .79f, .9f, SAFFRON);
    quill(offset(shoulder, -.08f * j, .15f, .83f), offset(elbow, .61f * j, .61f, .89f), .45f, j,
          PLUME_RIB, SAFFRON);
    quill(offset(shoulder, .06f * j, -.09f, .83f), offset(elbow, .51f * j, .14f, .8f), .35f, j,
          INLAY, PLUME_RIB);
    limb(offset(elbow, 0, .084f, .365f), offset(wrist, 0, .11f, .316f), .089f, .135f, 5, PEARL);
    shell(offset(wrist, 0, 0, .338f), .239f, .309f, .17f, INLAY);
}

static void legs(int j, float dip) {
    V heel = {j * .69f, .214f, .08f + j * .16f};
    V hock = {.762f * j, .96f - .25f * dip, -.66f - .56f * dip};
    V hip = {j * .623f, 2.63f - dip, .1f};
    for (int i = -1; i <= 1; i++) {
        V toe = offset(heel, i * .438f, -.079f, .836f - (i == 0 ? 0 : .25f));
        limb(heel, toe, .127f, .082f, 5, SAFFRON);
        limb(toe, offset(toe, i * .2f, -.071f, .31f), .108f, 0, 5, PLUME_RIB);
    }
    limb(heel, hock, .11f, .149f, 6, SAFFRON);
    hinge(hock, .224f, j);
    limb(hock, hip, .132f, .33f, 7, ENAMEL);
    limb(hip, part(hip, hock, .71f), .38f, .21f, 7, SEA);
    limb(part(hip, hock, .66f), part(hip, hock, .74f), .231f, .237f, 7, PEARL);
    shell(heel, .23f, .18f, .26f, PATINA);
}

static void head(V at, float lean, float glance, float blink, float open, Color eyeColor) {
    V bend = offset(at, glance * .31f, .73f - .53f * lean, -.505f + lean * .45f);
    V skull = offset(bend, glance, 1.32f - lean * 1.05f, .78f + lean * .48f);
    limb(at, bend, .59f, .439f, 9, PLUME_RIB);
    limb(bend, skull, .382f, .357f, 9, PLUME_RIB);
    shell(bend, .439f, .41f, .53f, PLUME_RIB);
    for (int i = 1; i <= 4; i++) {
        float u = i * .18f;
        V a = part(bend, skull, u), b = part(bend, skull, u + .053f);
        limb(a, b, .427f, .438f, 9, i % 2 ? SEA : SAFFRON);
    }
    // Narrow long spear of a bill. A dark lower blade opens in the call.
    V tip = offset(skull, glance * 1.92f, -.94f - lean * .35f, 2.12f - lean * .18f);
    V bill = offset(skull, 0, .02f, .49f);
    limb(bill, tip, .298f, .013f, 5, SAFFRON);
    limb(offset(bill, 0, -.217f, 0), offset(tip, 0, -.029f - open * .43f, 0), .172f, .003f, 5,
         PATINA);
    shell(skull, .698f, .595f, .832f, PLUME_RIB);
    shell(offset(skull, 0, .292f, -.129f), .67f, .409f, .975f, ENAMEL);
    for (int j = -1; j <= 1; j += 2) {
        V eye = offset(skull, j * .467f, .082f, .41f);
        shell(eye, .282f, .252f, .264f, INK_BLUE);
        V pupil = offset(eye, j * .091f, 0, .189f);
        shell(pupil, .134f, .166f * blink, .109f, eyeColor);
        limb(offset(eye, -j * .186f, .162f, .19f), offset(skull, j * .88f, .411f, -.485f), .09f, 0,
             6, SUNLIT);
        // Back-swept scarlet plumes and the surveyor's twin dividers.
        V root = offset(skull, j * .25f, .51f, -.1f);
        quill(root, offset(root, j * 1.42f, .64f + lean * .25f, -1.42f), .212f, j, 0xff5535,
              SUNLIT);
        quill(root, offset(root, j * 1.14f, .14f, -1.78f), .162f, j, 0xb93443, PEARL);
        limb(root, offset(root, j * .61f, 1.07f, -.344f), .097f, 0, 5, SAFFRON);
    }
    shell(offset(skull, 0, .58f, .351f), .174f, .27f, .193f, 0xee4031);
}
static void breast(V p, int n, bool open, bool flash, float spin) {
    V center = offset(p, 0, -.31f, 1.39f);
    limb(offset(center, 0, 0, -.51f), center, 1.051f, .877f, 14, SAFFRON);
    wheel(offset(center, 0, 0, .019f), .79f, .74f, 24, INK_BLUE);
    wheel(offset(center, 0, 0, .027f), .74f, .043f, 24, open ? INLAY : PLUME_RIB);
    if (n < FREE_WINGS) {
        if (open) {
            rune(n, offset(center, 0, 0, .12f), .56f, true, flash ? 0xffffff : INLAY);
        } else {
            for (int i = 0; i < 5; i++) {
                float a = 2 * PI * i / 5 + spin, b = a + .89f;
                tri(offset(center, .68f * sinf(a), .68f * cosf(a), .035f),
                    offset(center, .68f * sinf(b), .68f * cosf(b), .035f),
                    offset(center, 0, 0, .24f), i % 2 ? PATINA : 0xe96935);
            }
            limb(offset(center, 0, 0, .23f), offset(center, 0, 0, .27f), .19f, .203f, 8, PEARL);
        }
    } else
        rune(RUNE_SUN, offset(center, 0, 0, .04f), .56f, true, PEARL);
}

void vesperModel(const Game *g) {
    const Enemy *e = g->enemy + VESPER;
    int start = nv, n = unbound(&g->p);
    bool free = n == FREE_WINGS, active = seekingDawn(&g->p);
    float time = g->poseTime * DT;
    float loose = g->heron.loose / (float)IDLE_WINGS;
    float spread = clamp(1 - loose, 0, 1), crouch = free ? spread * spread * (3 - 2 * spread) : 0;
    float breathe = sinf(time * 1.86f), wind = e->wind ? 1 - e->wind / (float)e->windLength : 0;
    float recoil = g->heron.ray / 16.f;
    float open = e->state == RECOVER ? clamp(e->wait * .077f, 0, 1) : 0;
    float lift = (e->move == TIDE_ATTACK ? 1.5f : 1) * wind + .81f * loose - .45f * open;
    float span = clamp(.58f + .42f * open + .32f * wind - .46f * crouch + .073f * breathe, 0, 1);
    float dip = .039f * breathe + .48f * open + .86f * crouch - .144f * wind;
    V body = {0, 3.064f - dip, -.112f};
    for (int j = -1; j <= 1; j += 2)
        legs(j, dip);
    shell(body, 1.27f, 1.38f, 1.45f, ENAMEL);
    for (int i = -3; i <= 3; ++i)
        quill(offset(body, i * .156f, .23f, -.69f),
              offset(body, i * .52f, -1.26f + .081f * sinf(time + i),
                     -3.56f + fabsf((float)i) * .389f),
              .482f, i >= 0 ? 1 : -1, i % 2 ? PLUME_RIB : SEA, SUNLIT);
    for (int j = -1; j <= 1; j += 2) {
        wing(j, offset(body, j * 1.01f, .36f, -.089f), span, lift, wind, time);
        for (int k = 0; k < 3; k++)
            quill(offset(body, j * .67f, .92f, .74f - k * .29f),
                  offset(body, j * (1.21f + .28f * k), -1.17f, .77f - k * .45f), .317f, j, PLUME_RIB,
                  SAFFRON);
    }
    float blink = clamp(fabsf(fmodf(time + .4f, 4.1f) - .3f) * 11, .1f, 1);
    head(offset(body, 0, 1.09f, .58f), .09f + recoil * .67f + .64f * crouch + .27f * open,
         active ? .56f + .147f * sinf(time * 2) : .24f * sinf(time * .73f) + .536f, blink,
         wind * .44f + recoil, free || open ? INLAY : 0xff9330);
    breast(body, n, open > .05f, e->flash, time * .52f);
    // Local +z faces the long south aisle when the bird rests.
    float s = sinf(e->yaw), c = cosf(e->yaw);
    for (int i = start; i < nv; i++) {
        Vertex *p = verts + i;
        float x = p->x, z = p->z;
        p->x = e->x + x * c + z * s;
        p->z = e->z + z * c - x * s;
        if (e->flash && p->y < 4.32f) {
            p->r += (255 - p->r) / 2;
            p->g += (255 - p->g) / 2;
            p->b += (255 - p->b) / 2;
        }
    }
}
