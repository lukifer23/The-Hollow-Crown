#include "dungeon.h"
#include "visibility.h"

// A rounded, two-tone wagon. Decorations stay on the cloth and the
// pulley that came loose on the road is still caught in the near wheel.
enum {
    PLUM = 0x552d3b,
    HEART = 0xc25123,
    ROSE = 0xc97441,
    LACQUER = 0x157177,
    OCHRE = 0xf69226,
    TAFFY = 0xffe394
};
static void spokes(V p, bool cracked) {
    float x = p.x, y = p.y, z = p.z;
    int side = z < -19.4f ? -1 : 1;
    for (int k = 0; k < 12; k++) {
        float a = k * PI / 6, b = a + PI / 6;
        if (cracked && k < 4)
            continue;
        V q = {x + .706f * sinf(a), y + .706f * cosf(a), z},
          t = {x + .706f * sinf(b), y + .706f * cosf(b), z};
        limb(q, t, .085f, .085f, 4, k % 2 ? 0x773c2e : 0xa15230);
        if (k % 2 || k == 4)
            limb(p, q, .047f, .062f, 4, 0xaf6945);
    }
    if (cracked) {
        limb(p, (V){x + .23f, y + .31f, z + .19f}, .068f, .031f, 5, 0xbe8258);
        box3(x + .33f, y + .24f, z + .034f, .076f, .31f, .051f, TAFFY);
        // Chalk beetle. Its long feeler runs off the rim to the left.
        V dot = {x - .398f, y - .39f, z - .093f};
        wheel(dot, .116f, .116f, 7, TAFFY);
        for (int s = -1; s <= 1; s += 2) {
            float u = dot.x + .133f * s;
            limb(dot, (V){u, dot.y + .117f, dot.z}, .038f, .027f, 4, TAFFY);
            limb(dot, (V){u, dot.y - .106f, dot.z}, .038f, .034f, 4, TAFFY);
        }
        limb(dot, (V){dot.x - .426f, dot.y - .11f, dot.z}, .031f, .019f, 4, TAFFY);
        V gear = {x + .263f, y + .162f, z - .16f};
        wheel(gear, .286f, .122f, 10, 0xffad48);
        for (int j = 0; j < 7; j++) {
            float t = j * 2 * PI / 7;
            box3(gear.x + .283f * cosf(t), gear.y + .284f * sinf(t) - .051f, gear.z, .052f, .091f,
                 .053f, 0xf9ae56);
        }
    }
    limb(p, (V){x, y, z + side * .125f}, .187f, .144f, 6, 0x4e3541);
    limb((V){x, y, z + side * .125f}, (V){x, y, z + side * .161f}, .093f, .093f, 6, 0xffbb48);
}

static V roof(float x, float y, float z, float a) {
    return (V){x, y + 1.04f * sinf(a), z + 1.209f * cosf(a)};
}

// Stitched roofs have a shallow fall toward the customer. Keep all uprights
// inside the old footprint. A traveler parked by the cart in 0.70a is safe.
static void canvas(float x, float y, float z, bool far, int level) {
    int n = far ? 1 : 9;
    for (int i = 0; i < n; i++) {
        Color cloth = far || i % 2 == 0 ? LACQUER : level == 2 ? TAFFY : 0x248c89;
        float u = x - 2.35f + 4.7f * i / n, v = x - 2.35f + 4.7f * (i + 1) / n;
        V a = {u, y + 2.337f, z - 1.79f}, b = {v, a.y, a.z};
        quad(a, b, (V){v, y + 2.899f, z - .89f}, (V){u, y + 2.899f, z - .89f}, cloth);
        if (!far) {
            V c = {v, a.y - .176f, a.z}, d = {u, c.y, a.z};
            quad(a, b, c, d, shade(cloth, .81f));
            tri(d, c, (V){(u + v) * .5f, c.y - .085f, c.z}, i % 2 ? OCHRE : TAFFY);
        }
    }
    box3(x, y + 2.32f, z - 1.8f, 2.39f, .049f, .049f, PLUM);
    for (int s = -1; s <= 1; s += 2) {
        float u = x + 2.204f * s;
        limb((V){u, y + 1.7f, z - 1.02f}, (V){u, y + 2.32f, z - 1.78f}, .052f, .052f, 4, ROSE);
        if (level >= 3) {
            box3(u, y - .12f, z - .984f, .116f, 2.59f, .113f, PLUM);
            if (!far) {
                box3(u, y + .137f, z - .984f, .153f, .53f, .152f, 0x967570);
                box3(u, y + .661f, z - .984f, .16f, .077f, .157f, TAFFY);
            }
        }
    }
}

// A commission leaves a different parcel on the rack. The two capstans
// by the end walls carry Iris's loops for the uphill and downhill teams.
static void workshop(const Save *p, float x, float y, float z, bool far) {
    int k = p->partnership;
    box3(x, y + 1.4f, z - 1.138f, 1.964f, .107f, .251f, 0x9f5038);
    box3(x, y + 1.455f, z - 1.398f, 1.986f, .061f, .031f, TAFFY); // A lip. Level with the top, they flickered
    if (k >= 2)
        canvas(x, y, z, far, k);
    if (k >= 3) {
        box3(x, y + .182f, z, 2.289f, 1.108f, 1.059f, 0x663743);
        box3(x, y + 3.223f, z, 2.395f, .167f, .262f, PLUM);
        for (int side = -1; side <= 1; side += 2) {
            box3(x + side * 2.236f, y + 2.35f, z, .075f, .811f, .147f, 0x964838);
            if (!far) {
                float u = x + side * 1.25f;
                for (int j = 0; j < 3; j++) {
                    float dx = u + side * (j - 1) * .322f;
                    taper(dx, y + 1.512f, z - 1.17f, .12f, .143f, .162f + .061f * j, 6,
                          j == 0 ? TAFFY : ROSE);
                    taper(dx, y + 1.674f + .061f * j, z - 1.17f, .145f, .096f, .063f, 6,
                          j == 2 ? LACQUER : OCHRE);
                }
            }
        }
    }
    if (!far) {
        // The shelf is readable from both sides of the desk.
        for (int j = 0; j < k; j++) {
            int order = delivered(p, j);
            float a = x + (j - 2) * .329f;
            if (order == 1) {
                taper(a, y + 1.509f, z - 1.218f, .13f, .101f, .166f, 5, 0xd5a465);
                taper(a, y + 1.675f, z - 1.218f, .13f, .043f, .088f, 5, TAFFY);
            } else {
                box3(a, y + 1.509f, z - 1.201f, .143f, .22f, .136f, order ? 0x278484 : PLUM);
                box3(a, y + 1.509f, z - 1.201f, .037f, .225f, .147f, order ? TAFFY : ROSE);
            }
        }
    }
    if (k >= 4)
        for (int s = -1; s <= 1; s += 2) {
            float a = x + s * 1.376f;
            V axis = {a, y + .778f, z - 1.133f};
            wheel(axis, .586f, .39f, 10, ROSE);
            if (!far) {
                wheel((V){a, axis.y, axis.z - .017f}, .523f, .111f, 10, TAFFY);
                wheel((V){a, axis.y, axis.z - .025f}, .369f, .069f, 10, OCHRE);
                limb(axis, (V){a, axis.y, axis.z - .182f}, .176f, .146f, 6, LACQUER);
            }
        }
    if (k < 5)
        return;
    // Penny's winged shop sign. Broad folded wings read from the gate.
    float v = z - .373f, h = y + 3.84f;
    box3(x, h - .63f, v + .052f, .128f, .523f, .069f, PLUM);
    for (int s = -1; s <= 1; s += 2) {
        float back = v + .008f; // Behind the painted sun
        V root = {x + s * .36f, h + .12f, back};
        for (int j = 0; j < 3; j++) {
            float extent = s * (1.705f - .242f * j);
            float rise = .639f - .28f * j;
            quad(root, (V){x + extent, h + rise, back}, (V){x + extent * .89f, h + rise - .166f, back},
                 (V){root.x, root.y - .173f, back}, j == 0 ? TAFFY : OCHRE);
            root.y -= .173f;
        }
    }
    wheel((V){x, h, v}, .601f, .601f, 12, LACQUER);
    wheel((V){x, h, v - .012f}, .564f, .049f, 12, TAFFY);
    if (!far) {
        wheel((V){x, h, v - .028f}, .254f, .254f, 8, OCHRE);
        wheel((V){x, h + .217f, v - .044f}, .116f, .116f, 6, PLUM);
        for (int s = -1; s <= 1; s += 2)
            for (int j = -1; j <= 1; j++)
                box3(x + .288f * s, h + .16f * j - .052f, v - .046f, .093f, .049f, .02f, TAFFY);
    }
}

static void stopColours(const Save *p) {
    for (int i = 0; i < p->partnership; i++) {
        int id = coachStop(i);
        if (id < 0)
            continue;
        const Sign *stop = signs + id;
        float x = stop->x, z = stop->z;
        if (fabsf(eye.x - x) > 32 || fabsf(eye.z - z) > 32 || !inView(x, z, 2.21f) ||
            !lineVisited(p, i))
            continue;
        float y = ground(x, z);
        int filled = delivered(p, i);
        taper(x, y + .485f, z, .193f, .193f, .354f, 6, LACQUER);
        taper(x, y + .831f, z, .217f, .207f, .08f, 6, filled ? TAFFY : OCHRE);
        for (int s = -1; s <= 1; s += 2) {
            float a = z + s * .19f;
            wheel((V){x, y + .659f, a}, .129f, .129f, 6, OCHRE);
        }
    }
}

// Nothing on it moves. It changes when Penny's luck does.
static void cart(const Save *p, float x, float y, float z, bool far) {
    if (p->partnership)
        workshop(p, x, y, z, far);
    bool signedUp = (p->amber & AMBER_RETURN) != 0;
    box3(x, y + .651f, z, 2.18f, .224f, 1.017f, PLUM);
    box3(x, y + .875f, z, 2.266f, .47f, 1.021f, HEART);
    box3(x, y + 1.33f, z, 2.31f, .11f, 1.061f, 0xfcb154);
    float top = y + 2.28f;
    for (int i = 0; i < 8; i++) {
        float a = PI * i / 8, b = a + PI / 8;
        int rows = far ? 1 : 9;
        for (int j = 0; j < rows; j++) {
            float u = x - 2.312f + j * 4.624f / rows, v = x - 2.312f + (j + 1) * 4.624f / rows;
            Color c = j % 2 ? (j % 4 == 3 ? TAFFY : 0xffb237) : 0xdb6024;
            quad(roof(u, top, z, a), roof(v, top, z, a), roof(v, top, z, b), roof(u, top, z, b),
                 shade(c, .76f + .39f * sinf((a + b) * .5f)));
        }
        for (int s = -1; s <= 1; s += 2) {
            float u = x + 2.312f * s;
            tri(roof(u, top, z, a), roof(u, top, z, b), (V){u, top, z},
                s > 0 ? 0x5e373d : 0xa84829);
        }
    }
    // A cloth down the middle, so the goods stand out against something. It
    // hides the wood on the far side too. See visibility.c.
    box3(x, y + 1.4f, z, 1.99f, 1.3f, .012f, 0x3d2433);
    for (int i = 0; !far && i < 7; i++) { // Two rows of stitched diamonds
        float u = x + .56f * (i - 3), v = y + 1.98f + (i & 1 ? .07f : 0);
        for (int s = -1; s <= 1; s += 2) {
            V a = {u - .085f, v, z + .015f * s}, b = {u, v + .115f, a.z}, c = {u + .085f, v, a.z}, d = {u, v - .115f, a.z};
            quad(a, b, c, d, i & 1 ? OCHRE : TAFFY);
        }
    }
    for (int s = -1; s <= 1; s += 2) {
        float u = x + 2.05f * s;
        box3(u, y + 1.28f, z, .081f, 1.15f, 1.02f, PLUM);
        box3(u, y + 1.43f, z, .101f, .061f, 1.078f, OCHRE);
        box3(x, top - .11f, z + 1.17f * s, 2.36f, .161f, .054f, HEART);
        for (int k = -1; k <= 1; k += 2) {
            float a = x + (k > 0 ? 1.13f : -1.35f), v = z + 1.162f * s;
            V hub = {a, ground(a, v) + .767f, v};
            if (p->partnership >= 3 && s < 0)
                continue;
            if (p->partnership && !far)
                wheel((V){a, hub.y, v + s * .045f}, .793f, .105f, 12, 0x647182);
            if (far)
                wheel(hub, .78f, .43f, 8, PLUM);
            else
                spokes(hub, k > 0 && s < 0 && !(p->amber & IN_YARD));
        }
        if (far)
            continue;
        for (int i = 0; i < 9; i++) {
            float h = x + .514f * (i - 4);
            tri((V){h - .258f, top - .094f, z + 1.208f * s},
                (V){h + .258f, top - .094f, z + 1.208f * s}, (V){h, top - .368f, z + 1.171f * s},
                i % 2 ? TAFFY : OCHRE);
        }
        for (int j = 0; j < 4; j++) {
            float a = -1.69f + 1.123f * j;
            Color c = j == 0 ? 0x1e6e67 : j == 1 ? 0xda862e : j == 2 ? PLUM : 0x286269;
            box3(x + a, y + 1.434f, z + s * .54f, .418f, .406f, .344f, c);
            box3(x + a, y + 1.527f, z + s * .54f, .071f, .34f, .353f, TAFFY);
        }
        box3(u, top - .115f, z, .081f, .163f, 1.109f, PLUM);
        taper(u, y + 1.694f, z + .88f, .106f, .18f, .242f, 5, 0xffb44e);
        taper(u, y + 1.93f, z + .88f, .18f, .075f, .25f, 5, TAFFY);
    }
    if (signedUp && !far) {
        box3(x, y + .865f, z - 1.051f, .749f, .611f, .1f, LACQUER);
        wheel((V){x, y + 1.17f, z - 1.159f}, .235f, .074f, 6, 0xffc343);
        for (int s = -1; s <= 1; s += 2) {
            for (int j = 0; j < 3; j++)
                wheel((V){x + s * (.36f + .077f * (j % 2)), y + 1.013f + .165f * j, z - 1.164f},
                      .067f, .067f, 5, TAFFY);
        }
    }
}

void amberCart(const Game *g) {
    const Save *p = &g->p;
    if (p->partnership)
        stopColours(p);
    float x = WAGON_X, z = WAGON_Z, y = ground(x, z);
    float d = dist(eye.x - x, eye.z - z);
    if (d > 53.f || !inView(x, z, 3.38f))
        return;
    bool far = d > 23.5f;
    if (!far)
        contact(FIELD, x, z, 2.63f, 1.45f, 151);
    static Still still[2]; // Near and far
    unsigned look = p->partnership * 2 + ((p->amber & AMBER_RETURN) != 0);
    look = look * 2 + ((p->amber & IN_YARD) != 0);
    for (int i = 0; i < p->partnership; i++)
        look = look * 4 + (delivered(p, i) & 3);
    if (stillAgain(still + far, look))
        return;
    cart(p, x, y, z, far);
    stillKeep(still + far);
}
