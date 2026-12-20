#include "dungeon.h"

// The three mechanisms remain in the landscape. A close view only changes
// the camera and the moving pieces. Nothing here enters the page cache.
void cableCamera(const Game *g) {
    const Waymark *m = waymarks + g->inspected;
    float y = ground(m->x, m->z);
    yaw = PI;
    if (g->inspected == HUSH_CAVE) {
        eye = (V){m->x, y + 4.69f, m->z + 10.1f};
        pitch = .536f;
    } else if (g->inspected == HIGH_WINCH) {
        eye = (V){m->x, y + 5.21f, m->z + 9.53f};
        pitch = .279f;
    } else {
        eye = (V){m->x - 8.43f, y + 2.66f, m->z};
        yaw = PI * .5f;
        pitch = .328f;
    }
}

static const Color colors[] = {0x62f4e6, 0xffc552, 0xff9970};
static void reeds(const Game *g, float x, float y, float z) {
    bool choosing = g->page == CABLE && g->inspected == HUSH_CAVE;
    for (int i = 0; i < REEDS; i++) {
        float u = x + i - 3, a = y + 1.41f + .17f * (i % 3);
        int v = reedGlass[i];
        bool lit = v >= 0 && (g->p.line & (GLASS_RAIN << v));
        bool select = choosing && i == g->line.reed;
        if (v >= 0) {
            limb((V){u, a, z + 1.91f}, (V){u, a, z + 2.19f}, .446f, .439f, 8, colors[v]);
            float az = z - 1.3f + .118f * (i - 3) * (i - 3);
            taper(u, y + 2.45f, az, .594f, .59f, .442f, 8, lit ? PEARL : colors[v]);
        }
        if (lit || select)
            plaque(u, a, z + 2.344f, lit ? .24f : .112f, lit ? colors[v] : PEARL);
        if (!select)
            continue;
        V o = {u, a, z + 2.42f};
        wheel(o, .423f, .074f, 12, PEARL);
        taper(u, a + .69f + .051f * sinf(g->poseTime * .1f), o.z, .015f, .24f, .325f, 4, SUNLIT);
        if (g->line.soundTime) {
            float r = 1 - g->line.soundTime / 112.f;
            o.z += r * .84f;
            wheel(o, .39f + r * .57f, .075f - .065f * r, 16, v < 0 ? SLAB : colors[v]);
        }
    }
}
static void glassSymbol(float x, float y, float z, int symbol, Color ink) {
    // All three shapes have a different outline, independent of the dye.
    if (symbol == 0) {
        taper(x, y - .38f, z, .066f, .279f, .225f, 7, ink);
        taper(x, y - .155f, z, .279f, .01f, .587f, 7, ink);
    } else if (symbol == 1) {
        for (int k = 0; k < 8; k++) {
            float d = k % 2 ? .267f : .441f, a = k * PI * .25f;
            limb((V){x, y, z}, (V){x, y + d * cosf(a), z + d * sinf(a)}, .145f, .012f, 4, ink);
        }
    } else {
        box3(x, y - .325f, z, .066f, .411f, .279f, ink);
        for (int sign = -1; sign <= 1; sign += 2)
            limb((V){x, y + .341f, z}, (V){x, y, z + .391f * sign}, .096f, .097f, 5, ink);
        box3(x - .08f, y - .329f, z, .021f, .24f, .092f, PEARL);
    }
}
static void glass(const Game *g, float x, float y, float z) {
    bool lit = (g->p.line & WIRE_LIGHT) != 0;
    bool choosing = g->page == CABLE && g->inspected == LAMP_HOUSE && !lit;
    if (!lit && !choosing)
        return;
    for (int i = 0; i < 3; i++) {
        float u = x - 4.226f, v = z + (1 - i) * 1.41f;
        int signal = lit ? i : g->line.glass[i];
        box3(u, y + 1.101f, v, .042f, 1.51f, .659f, BASALT);
        box3(u - .045f, y + 1.169f, v, .044f, 1.35f, .552f, colors[signal]);
        glassSymbol(u - .14f, y + 1.871f, v, signal, BASALT);
        if (choosing && i == g->line.pane) {
            box3(u - .067f, y + 1.071f, v, .082f, .127f, .667f, PEARL);
            taper(u - .11f, y + 2.781f + .037f * sin(g->poseTime * .085f), v, .012f, .233f, .287f,
                  4, SUNLIT);
        }
    }
}

static void lever(const Game *g, float x, float y, float z) {
    const Cable *l = &g->line;
    bool fixed = g->p.line & WIRE_BRAKE;
    bool adjusting = !fixed && g->page == CABLE && g->inspected == HIGH_WINCH;
    float angle = adjusting ? l->angle : fixed ? 0 : -.24f;
    z += 2.849f;
    y += 4.291f;
    // The heavy pair and the single weight slide independently above
    // and below the same beam. A collar marks each of the three stops.
    limb((V){x, y - 1.21f, z - .197f}, (V){x, y + .18f, z - .197f}, .528f, .22f, 6, BRONZE);
    limb((V){x + 2.45f, y + angle * 2.45f, z}, (V){x - 2.71f, y - angle * 2.71f, z}, .192f, .164f,
         6, BASALT);
    plaque(x, y, z + .226f, .34f, SUNLIT);
    plaque(x, y, z + .274f, .165f, BASALT);
    float left = x + 2.169f, top = y + angle * 2.169f;
    box3(left, top - .711f, z, .089f, .732f, .088f, COPPER);
    taper(left, top - 1.061f, z, .47f, .453f, .53f, 7, MOONLIT);
    taper(left, top - .61f, z, .457f, .27f, .191f, 7, SLATE);
    for (int i = 1; i <= 3; i++) {
        float d = i * .806f;
        plaque(x - d, y - d * angle, z + .182f, .114f, PEARL);
        for (int j = 0; j < 2; j++) {
            int peg = adjusting ? l->peg[j] : fixed ? 3 - j : 1;
            if (i != peg)
                continue;
            float h = y - d * angle, s = j ? -1 : 1;
            Color ink = adjusting && l->block == j ? MOONLIT : SUNLIT;
            box3(x - d, h - (j ? .492f : 0), z, .075f, .502f, .069f, COPPER);
            for (int k = 0; k <= j; k++) {
                float a = h + s * (.403f + k * .339f);
                taper(x - d, a - .169f, z, .329f, .347f, .326f, 7, ink);
                taper(x - d, a + .074f, z, .354f, .36f, .073f, 7, BRONZE);
            }
            if (adjusting && l->block == j)
                wheel((V){x - d, h + s * (j ? .568f : .411f), z + .41f}, j ? .582f : .404f, .058f,
                      12, PEARL);
        }
    }
}
static void cradle(const Game *g) {
    float x = g->p.x, z = g->p.z, y = surface(FIELD, x, z) + g->y;
    float top = wireHeight(g->line.distance);
    // The narrow rail sits under both palms. Leave the front open for a jump.
    box3(x, y - .169f, z, .872f, .172f, .681f, BRONZE);
    for (int i = -2; i <= 2; i++)
        box3(x + i * .318f, y - .02f, z, .153f, .029f, .657f, 0xc88951);
    for (int sign = -1; sign <= 1; sign += 2) {
        float u = x + .806f * sign;
        box3(u, y - .109f, z, .071f, .552f, .653f, 0x197974);
        box3(u, y + .354f, z, .094f, .12f, .686f, SUNLIT);
        float v = z + sign * .619f;
        for (int j = -1; j <= 1; j += 2) {
            float q = x + j * .808f;
            box3(q, y, v, .061f, .979f, .061f, SLATE);
            limb((V){q, y + .93f, v}, (V){x + j * .29f, top - .258f, z}, .043f, .036f, 5, BRONZE);
            taper(q, y + .918f, v, .129f, .078f, .19f, 5, SUNLIT);
        }
        box3(x, y + .021f, v, .85f, .29f, .062f, 0x226266);
        box3(x, y + .271f, v, .874f, .092f, .078f, SUNLIT);
        float h = top + .117f;
        wheel((V){x + .312f * sign, h, z + .129f}, .199f, .116f, 8, SUNLIT);
        box3(x + .312f * sign, h - .369f, z, .091f, .44f, .23f, SLATE);
    }
    box3(x, top - .312f, z, .536f, .133f, .248f, COPPER);
    box3(x, y + .99f, z - .435f, .722f, .091f, .061f, g->line.braking ? 0xff7745 : SUNLIT);
    for (int s = -1; s <= 1; s += 2)
        limb((V){x + s * .798f, y + .69f, z - .619f}, (V){x + s * .671f, y + 1.043f, z - .439f},
             .062f, .061f, 5, BRONZE);
    plaque(x, y + .17f, z + .696f, .169f, SUNLIT);
    plaque(x, y + .17f, z + .718f, .108f, BRONZE);
    for (int s = -1; s <= 1; s += 2) {
        limb((V){x + s * .16f, y + .19f, z + .725f}, (V){x + s * .57f, y + .238f, z + .725f}, .071f,
             .021f, 4, PEARL);
        limb((V){x + s * .14f, y + .127f, z + .725f}, (V){x + s * .389f, y + .114f, z + .725f},
             .042f, .016f, 4, SUNLIT);
    }
    taper(x, y - .612f, z, .176f, .218f, .411f, 6, MOONLIT);
    taper(x, y - .68f, z, .114f, .219f, .095f, 6, COPPER);
}

void copperLine(const Game *g) {
    if (eye.z > -257 || g->page == TITLE)
        return;
    const int sites[] = {HUSH_CAVE, HIGH_WINCH, LAMP_HOUSE};
    for (int i = 0; i < COUNT(sites); i++) {
        const Waymark *m = waymarks + sites[i];
        float x = m->x, z = m->z;
        if (dist(eye.x - x, eye.z - z) > 42 || !inView(x, z, 6))
            continue;
        float y = ground(x, z);
        if (sites[i] == HUSH_CAVE)
            reeds(g, x, y, z);
        else if (sites[i] == HIGH_WINCH)
            lever(g, x, y, z);
        else
            glass(g, x, y, z);
    }
    if (g->p.line & WIRE_LIGHT) {
        for (int i = 1; i <= WIRE_SPANS; i += 3) {
            float t = i / (float)WIRE_SPANS;
            Point q = wirePoint(t);
            if (!inView(q.x, q.z, 2) || dist(q.x - eye.x, q.z - eye.z) > 95)
                continue;
            float y = wireHeight(t);
            taper(q.x, y - .998f, q.z - 1.28f, .151f, .294f, .728f, 6, colors[i / 3 % 3]);
        }
    }
    if (g->line.active)
        cradle(g);
}
