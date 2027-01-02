#include "animal.h"
#include "dungeon.h"
#if defined(DF_IOS_PORT)
#include "DFKettles.h"
#endif

// The shelf, the kiln wheel and the little lamps share the same profile.
// Shorten the band above the foot when the pot is still on the wheel.
enum {
    CLAY = 0xb55735,
    BLUSH = 0xe87d46,
    MORTAR = 0xfac584,
    WALL = 0xd96a40,
    FIRED = 0x8d3b35,
    FOG_BLUE = 0x1e5d6d,
    CEDAR = 0x622e30,
    SOOT = 0x322439,
    PAINTED = 0xffebbc
};
static const Color bowls[] = {CLAY, 0x1495ad, 0xf79022, 0xb251a2};

static V polarAt(V origin, float s, float a, float x, float y) {
    return (V){origin.x + s * x * cosf(a), origin.y + s * y, origin.z + s * x * sinf(a)};
}
static void pot(V at, float s, float a, const int form[3], Color color, bool detail, bool lit,
                float pulse) {
    float f = s * (.195f + form[0] * .064f), b = s * (.21f + form[1] * .075f),
          l = s * (.128f + form[2] * .076f);
    float x = at.x, y = at.y, z = at.z;
    int n = detail ? 12 : 7;
    taper(x, y, z, f * .83f, f, s * .099f, n, shade(color, .61f));
    taper(x, y + s * .097f, z, f, b, s * .242f, n, color);
    taper(x, y + s * .339f, z, b, b, s * .11f, n, lit ? 0xffea72 : PAINTED);
    taper(x, y + s * .449f, z, b, l, s * .273f, n, color);
    taper(x, y + s * .72f, z, l, l * 1.06f, s * .056f, n, shade(color, .68f));
    if (!detail) {
        taper(x, y + s * .77f, z, l * 1.17f, 0, s * .21f, n, MORTAR);
        return;
    }
    for (int k = 0; k < 9; k++) {
        float u = a + 2 * PI * k / 9;
        V top = polarAt(at, s, u, b / s - .045f, .562f),
          low = polarAt(at, s, u, b / s - .012f, .241f);
        V left = polarAt(at, s, u + .188f, b / s + .026f, .394f),
          right = polarAt(at, s, u - .188f, b / s + .026f, .394f);
        quad(left, top, right, low, k % 3 == 0 && lit ? 0xffff97 : k % 2 ? 0x833442 : 0xffbc48);
    }
    float lift = lit ? .03f + .046f * pulse : 0;
    if (lit)
        taper(x, y + s * .75f, z, l * .82f, l * .79f, s * (.045f + lift), n, 0xffe566);
    taper(x, y + s * (.775f + lift), z, l * 1.16f, l * .98f, s * .078f, n, 0xf8a738);
    taper(x, y + s * (.853f + lift), z, l * .98f, s * .092f, s * .111f, n, color);
    taper(x, y + s * (.964f + lift), z, s * .1f, s * .072f, s * .104f, 8, 0xffbe55);
    // High square handle and a thin, upturned spout.
    float width = b / s;
    V u[] = {polarAt(at, s, a, -width + .065f, .29f),
             polarAt(at, s, a, -width - .135f, .225f),
             polarAt(at, s, a, -width - .242f, .385f),
             polarAt(at, s, a, -width - .239f, .617f),
             polarAt(at, s, a, -width - .125f, .759f),
             polarAt(at, s, a, -.5f * (width + l / s) + .043f, .646f)};
    for (int j = 1; j < COUNT(u); j++)
        limb(u[j - 1], u[j], s * .056f, s * .054f, 6, 0xe59b38);
    V v = polarAt(at, s, a, width + .096f, .48f), w = polarAt(at, s, a, width + .194f, .714f);
    limb(polarAt(at, s, a, width - .111f, .345f), v, s * .184f, s * .113f, 7, color);
    limb(v, w, s * .114f, s * .074f, 7, color);
    V rim = polarAt(at, s, a, width + .313f, .771f);
    limb(w, rim, s * .073f, s * .115f, 7, 0xffca50);
    limb(rim, polarAt(at, s, a, width + .318f, .772f), s * .081f, s * .083f, 7, SOOT);
}
void littlePot(V at, int glaze, float size, float time) {
    pot(at, size, .053f, clayForm, bowls[glaze], true, true, .5f + .5f * sinf(time * 4));
}
void potHouse(float x, float y, float z, bool small) {
    // A smoke-blackened beehive kiln and the great blue pot on its cap.
    float cx = x - .52f;
    taper(cx, y - 1.45f, z, 1.85f, 1.62f, 1.87f, 10, FIRED);
    taper(cx, y + .42f, z, 1.62f, 1.37f, 2.26f, 10, WALL);
    taper(cx, y + 2.66f, z, 1.38f, 1.035f, .86f, 10, BLUSH);
    taper(cx, y + 3.48f, z, 1.046f, .631f, .52f, 10, FIRED);
    taper(cx, y + 3.96f, z, .636f, .49f, 2.56f, 8, CLAY);
    for (int j = 0; j < 4; j++)
        taper(cx, y + 4.09f + j * .596f, z, .732f - j * .034f, .691f - j * .034f, .112f, 8,
              j % 2 ? MORTAR : FIRED);
    taper(cx, y + 6.33f, z, .53f, .83f, .287f, 9, SOOT);
    pot((V){cx, y + 6.61f, z}, 1.35f, 1.25f, clayForm, 0x177d8b, true, false, 0);
    // Seamed canopy with alternating half scallops. The wheel always faces
    // the track so the controls can be read from the path at midday.
    for (int j = 0; j < 7; j++) {
        float a = z - 1.96f + .56f * j, b = a + .56f;
        V u = {x + .12f, y + 3.53f, a}, v = {x + 2.31f, y + 2.84f, a};
        Color c = j % 2 ? PAINTED : FOG_BLUE;
        quad(u, v, (V){v.x, v.y, b}, (V){u.x, u.y, b}, c);
        tri(v, (V){v.x + .048f, y + 2.551f, a + .28f}, (V){v.x, v.y, b}, shade(c, .78f));
    }
    for (int sign = -1; sign <= 1; sign += 2) {
        float d = z + sign * 1.886f;
        taper(x + 1.94f, y - .92f, d, .099f, .087f, 3.92f, 6, CEDAR);
        limb((V){x + .18f, y + 3.4f, d}, (V){x + 2.32f, y + 2.79f, d}, .087f, .076f, 5, CEDAR);
        taper(x + 1.94f, y + 2.954f, d, .119f, 0, .31f, 6, SUNLIT);
    }
    if (small)
        return;
    for (int j = 0; j < 6; j++)
        taper(cx, y + .537f + j * .361f, z, 1.642f - .039f * j, 1.626f - .039f * j, .061f, 10,
              j == 3 ? MORTAR : FIRED);
    // Iron mouth, pot rack and a low kick wheel.
    box3(x + .916f, y + .341f, z + .21f, .18f, 1.85f, .474f, SOOT);
    for (int i = -1; i <= 1; i += 2)
        box3(x + 1.003f, y + .275f, z + .21f + i * .508f, .176f, 1.958f, .089f, MORTAR);
    box3(x + 1.08f, y + 2.135f, z + .21f, .159f, .144f, .647f, BLUSH);
    for (int i = 0; i < 2; i++) {
        box3(x + 1.29f, y + .74f + .79f * i, z + 1.23f, .594f, .087f, .532f, CEDAR);
        for (int j = 0; j < 2; j++)
            pot((V){x + 1.55f, y + .827f + .79f * i, z + .967f + j * .5f}, .405f, .14f, clayForm,
                i == j ? FOG_BLUE : BLUSH, false, false, 0);
        taper(x + 1.26f, y - .29f, z + .781f + .916f * i, .07f, .062f, 2.58f, 5, CEDAR);
    }
    float wx = x + 1.64f, wz = z - .81f;
    taper(wx, y - .85f, wz, .457f, .278f, 1.817f, 9, CEDAR);
    taper(wx, y + .162f, wz, .522f, .56f, .117f, 10, FIRED);
    taper(wx, y + .927f, wz, .537f, .598f, .153f, 12, SOOT);
    taper(wx, y + 1.072f, wz, .598f, .582f, .065f, 12, MORTAR);
    dais(wx, y + 1.14f, wz, .513f, .052f, 12, FIRED);
}

static V where(int mark) {
    const Waymark *m = waymarks + mark;
    return (V){m->x, ground(m->x, m->z), m->z};
}

void potCamera(const Game *g) {
    const Pottery *c = &g->clay;
    bool shaping = g->clay.mode == THROW_POT;
    bool knock = g->clay.mode == KNOCK_TWICE && g->clay.step < 2;
    V center = where(shaping ? SHELL_KILN : HALF_HULL);
    V perch = shaping                  ? (V){3.967f, 2.18f, -.091f}
              : knock                  ? (V){3.48f, 3.51f, .01f}
              : c->mode == LIGHT_FEAST ? (V){5.93f, 3.95f, .84f}
                                       : (V){5.98f, 3.83f, 1.068f};
    eye = addV(center, perch);
    yaw = -PI * .5f;
    pitch = shaping ? .366f : knock ? .505f : c->mode == LIGHT_FEAST ? .315f : .332f;
}

static void furnace(const Game *g, float t, V center) {
    float x = center.x, y = center.y, z = center.z;
    bool making = g->page == POTTERY && g->clay.mode == THROW_POT;
    float d = dist(eye.x - x, eye.z - z);
    int color = potGlaze(&g->p);
    if (d < 24 && (making || !color)) {
        const int *form = making ? g->clay.size : clayForm;
        V at = {x + 1.64f, y + 1.137f, z - .81f};
        float angle = making ? PI * .5f + .8f * sinf(t * 1.139f) : 1.18f;
        if (making && !g->clay.step)
            angle = t * 1.846f;
        pot(at, .816f, angle, form, making ? bowls[g->clay.glaze] : BLUSH, d < 11, false, 0);
    }
    if (!color)
        return;
    if (d < 24) {
        for (int i = 0; i < 3; i++) {
            float u = x + 1.109f + i * .005f;
            float flame = .075f * sinf(6 * t + i * 1.65f);
            box3(u, y + .38f + i * .162f, z + .21f, .063f, .177f, .393f - i * .086f,
                 i == 0   ? 0xf54e26
                 : i == 1 ? 0xffad29
                          : 0xffed6e);
            taper(u + .111f, y + .6f, z + .21f + .224f * (i - 1), .148f, 0,
                  .549f + flame + i * .14f, 5, i % 2 ? 0xffec73 : 0xff9a22);
        }
    }
    for (int i = 0; i < 6; i++) {
        float u = fmodf(t * .257f + (float)i / 6, 1), r = .5f * sinf(PI * u);
        taper(x - .72f - u * 2.23f, y + 6.76f + 5.43f * u, z + .101f * sinf(i + t), r * .744f, r,
              .427f, 6, 0xe8baa0);
    }
}

static Color houseColor(const Save *p, int n) {
    static const Color old[] = {0x356382, 0x26878b, 0x943a50, 0x56439b};
    return n == 4 ? bowls[potGlaze(p)] : old[n];
}

#if !defined(DF_IOS_PORT)
static void lampOnMast(V center, int glaze, float t, bool detail) {
    V top = addV(center, (V){2.521f, 4.815f, 1.544f});
    limb(addV(center, (V){1.603f, 5.314f, -1.036f}), top, .064f, .033f, 6, 0xd59c55);
    limb(top, addV(top, (V){0, -.416f, 0}), .022f, .021f, 5, FOG_BLUE);
    V base = addV(top, (V){0, -.919f, 0});
    pot(base, .504f, 1.23f, clayForm, bowls[glaze], detail, true, .5f + .5f * sinf(t * 4));
}
#endif

static void onBoard(const Game *g, float t, V center) {
    const Pottery *c = &g->clay;
    const Save *p = &g->p;
    float d = dist(eye.x - center.x, eye.z - center.z);
    bool close = g->page == POTTERY && c->mode != THROW_POT;
    if (p->borrowers & HULL_LIT) {
#if defined(DF_IOS_PORT)
        dfKettleLamp(g, t, center, houseColor(p, 1), d);
#else
        lampOnMast(center, potGlaze(p), t, d < 14);
#endif
    }
    if (d >= 16)
        return;
    if (close && c->mode == KNOCK_TWICE && c->step < 2) {
        float r = .195f + .186f * (1 - c->flash / 30.f);
        if (c->flash)
            dais(center.x + 1.83f, center.y + 3.017f, center.z - .4f, r, .021f, 16, SUNLIT);
        return;
    }
    if (!(p->borrowers & POT_TAPPED))
        return;
#if defined(DF_IOS_PORT)
    Color colors[5] = {0};
    for (int k = 1; k <= 4; ++k)
        colors[k] = houseColor(p, k);
    dfKettleTable(g, t, center, colors);
#else
    const float size[] = {.643f, .462f, .81f};
    const float turn[] = {-.364f, -.109f, .361f};
    int n = tradedPots(p);
    bool trading = close && c->mode == SHARE_POTS;
    V bench = addV(center, (V){2.79f, 2.651f, 2.641f});
    bool offering = trading && c->step && c->flash;
    float delivery = offering ? 1 - c->flash / 66.f : 1;
    for (int i = 0; i < 3; i++) {
        int shell = roomFor(p, i);
        V at = addV(center, (V){2.656f, 2.648f, .84f + 1.024f * (i - 1)});
        bool selected = trading && i == c->row;
        bool exchanging = selected && offering;
        float a = t + 2.046f * i, call = .09f + .061f * sinf(a * 3);
        float tuck = 0, lift = 0;
        if (exchanging) {
            lift = .555f * sinf(delivery * PI);
            tuck = lift;
            if (delivery < .5f)
                shell--;
            else
                call = 1;
        } else if (selected && c->message) {
            tuck = .6f;
        } else if (selected) {
            call = .72f;
        } else if (!close && (p->borrowers & HULL_LIT) && localMinute(p) < 420) {
            tuck = .94f;
        }
        bool roomy = shell > 4 - n && !(exchanging && delivery < .5f);
        float r = size[i];
        taper(at.x, at.y - .006f, at.z, r * .428f, r * .455f, .008f, 8, SOOT);
        if (selected)
            dais(at.x, at.y + .004f, at.z, r * .706f, .038f, 14, SUNLIT);
        float transfer = exchanging ? 1 - fabsf(delivery * 2 - 1) : 0;
        V shift = scaleV(addV(bench, scaleV(at, -1)), transfer);
        shift.y += lift * r;
        suppingCrab(at, r, PI * .5f + turn[i] + .087f * sinf(a), a, houseColor(p, shell),
                    roomy ? 1.08f : .84f, shift, call, tuck);
        stats.actors++;
    }
    if (close && potGlaze(p) && (trading || !(p->borrowers & HULL_LIT))) {
        // The single spare, waiting at the front edge of the bench.
        int free = 4 - n + (delivery < .5f);
        float s = (.242f + free * .043f) * fabsf(delivery * 2 - 1);
        if (s > .069f)
            pot(bench, s, 1.744f, clayForm, houseColor(p, free), true, false, 0);
    }
#endif
}
void firedClay(const Game *g) {
    float t = g->poseTime * DT;
    const Waymark *kiln = waymarks + SHELL_KILN, *ship = waymarks + HALF_HULL;
    if (dist(eye.x - kiln->x, eye.z - kiln->z) < 78 && inView(kiln->x, kiln->z, 4))
        furnace(g, t, where(SHELL_KILN));
    if ((g->p.borrowers || g->page == POTTERY) && dist(eye.x - ship->x, eye.z - ship->z) < 65 &&
        inView(ship->x, ship->z, 6))
        onBoard(g, renderPose(g) * DT, where(HALF_HULL));
}
