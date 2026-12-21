#include "dungeon.h"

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

void amberCart(const Game *g) {
    const Save *p = &g->p;
    float x = -10, z = -19.4f, y = ground(x, z);
    float d = dist(eye.x - x, eye.z - z);
    if (d > 53.f || !inView(x, z, 3.38f))
        return;
    bool far = d > 23.5f;
    bool signedUp = (p->amber & AMBER_RETURN) != 0;
    if (!far)
        contact(FIELD, x, z, 2.63f, 1.45f, 151);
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
    for (int s = -1; s <= 1; s += 2) {
        float u = x + 2.05f * s;
        box3(u, y + 1.28f, z, .081f, 1.15f, 1.02f, PLUM);
        box3(u, y + 1.43f, z, .101f, .061f, 1.078f, OCHRE);
        box3(x, top - .11f, z + 1.17f * s, 2.36f, .161f, .054f, HEART);
        for (int k = -1; k <= 1; k += 2) {
            float a = x + (k > 0 ? 1.13f : -1.35f), v = z + 1.162f * s;
            V hub = {a, ground(a, v) + .767f, v};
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
