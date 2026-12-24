#include "rig.h"

// Flat marks follow the real slope rather than an object's origin.
static V onSoil(int area, Point a, float s, float c, float side, float run) {
    float x = a.x + c * side + s * run, z = a.z - s * side + c * run;
    return (V){x, surface(area, x, z) + .022f, z};
}
void hoofMark(int area, Point a, float angle, float r, Color ink, int toes) {
    float s = sinf(angle) * r, c = cosf(angle) * r;
    int first = nv;
    for (int k = -1; k <= 1; k += 2) {
        V tip = onSoil(area, a, s, c, .25f * k, 1.24f);
        V out = onSoil(area, a, s, c, .88f * k, -.28f);
        V heel = onSoil(area, a, s, c, .56f * k, -1.f);
        V in = onSoil(area, a, s, c, .116f * k, -.65f);
        quad(tip, out, heel, in, ink);
        V top = onSoil(area, a, s, c, .39f * k, .5f);
        top.y += .006f, out.y += .006f, heel.y += .006f; // The deep half, on the shallow one
        tri(top, out, heel, shade(ink, .65f));
    }
    if (toes == 3)
        tri(onSoil(area, a, s, c, -.5f, -1.19f), onSoil(area, a, s, c, .5f, -1.19f),
            onSoil(area, a, s, c, 0, -1.81f), ink);
    for (int i = first; i < nv; i++)
        verts[i].a = 0;
}
// Rowan's way home, on the morning he met his shadow
void glassTrail(const Game *g) {
    enum { SHEET = 6 };
    static struct {
        Stride at[STRIDES];
        int area, count;
        Still sheets[STRIDES / SHEET];
    } trail[2] = {{.area = FIELD}, {.area = WINDMERE}};
    for (int w = 0; w < COUNT(trail); w++) {
        if (trail[w].area != g->p.area)
            continue;
        Stride *at = trail[w].at;
        if (!trail[w].count)
            trail[w].count = wayHome(trail[w].area, at);
        for (int i = 0; i < trail[w].count; i += SHEET) {
            int end = i + SHEET < trail[w].count ? i + SHEET : trail[w].count;
            Stride mid = at[(i + end) / 2];
            if (dist(eye.x - mid.x, eye.z - mid.z) > 34 || !inView(mid.x, mid.z, 8))
                continue;
            Still *still = trail[w].sheets + i / SHEET;
            if (stillAgain(still, 0))
                continue;
            for (int k = i; k < end; k++)
                for (int foot = -1; foot <= 1; foot += 2) { // One a little ahead of the other
                    float s = sinf(at[k].face), c = cosf(at[k].face), run = .24f * foot * (k % 2 ? 1 : -1);
                    Point print = {at[k].x + .21f * foot * c + run * s, at[k].z - .21f * foot * s + run * c};
                    hoofMark(g->p.area, print, at[k].face, .235f, foot > 0 ? 0x8fe9ff : 0x74d3f7, 2);
                }
            stillKeep(still);
        }
        // They're still warm. The ones you're beside light up, until you know whose they are.
        if (g->p.flags & PRINTS && !(g->p.sunhart & FED_ROWAN))
            for (int k = 0; k < trail[w].count; k++) {
                float near = dist(g->p.x - at[k].x, g->p.z - at[k].z);
                if (near < 5)
                    glowPool(g->p.area, at[k].x, at[k].z, .85f, 150 * (1 - near / 5), 0x8fe9ff);
            }
    }
}
static V landMark(float x, float z, float h) {
    return (V){x, surface(BLACKROOT, x, z) + h, z};
}
static void fanLeaf(V at, float turn, float length) {
    V side = {cosf(turn) * length, 0, -sinf(turn) * length};
    V end = addV(at, (V){side.z, .41f * length, -side.x});
    V top = addV(at, (V){side.z * .58f, length * .5f, -side.x * .58f});
    for (int j = -1; j <= 1; j += 2) {
        V tip = addV(top, scaleV(side, j * .24f));
        tri(at, top, tip, j == 1 ? 0x3c897a : 0x40755c);
        tri(tip, top, end, j == 1 ? 0x53ba9e : 0x73d781);
    }
}
static void drumRoot(const Game *g, int i) {
    float x = sites[i].x, z = sites[i].z, y = surface(BLACKROOT, x, z);
    bool low = i == BASS_ROOT;
    int beat = g->p.listener & CALL_PREFIX;
    bool flash = low ? g->stag.knock < 0 : g->stag.knock > 0;
    float r = low ? .82f : .566f;
    // A split root with resonating slices of amber in the cut end.
    for (int k = 0; k < 4; ++k) {
        float a = k * 1.67f;
        V base = landMark(x + .28f * sinf(a), z + .28f * cosf(a), 0);
        V elbow = landMark(x + 1.13f * sinf(a), z + 1.13f * cosf(a), .087f);
        limb(base, elbow, .32f, .154f, 6, k & 1 ? 0x644256 : 0x915756);
        limb(elbow, landMark(x + 2.15f * sinf(a + .21f), z + 2.15f * cosf(a + .21f), -.07f), .154f,
             .014f, 5, 0x4e3751);
        for (int b = 0; b < 3; b++)
            fanLeaf(elbow, a + 2 * b, .42f);
    }
    float h = low ? .16f : .22f;
    taper(x, y - .34f, z, r * 1.25f, r, h + .338f, 10, 0x72414c);
    taper(x, y + h - .01f, z, r, r * .93f, .052f, 10, 0xc77b52);
    taper(x, y + h + .04f, z, r * .83f, r * .69f, .023f, 10, 0x593757);
    int first = nv;
    Color c = low ? 0xffb75a : 0x65f2fc;
    taper(x, y + h + .061f, z, r * .65f, r * .5f, .02f, 10, flash ? 0xfffadd : c);
    for (int k = 0; k < (low ? 1 : 2); ++k) {
        float dx = low ? 0 : k ? .12f : -.12f;
        taper(x + dx, y + h + .081f, z, .118f, .088f, .007f, 6,
              (low ? beat > 0 : beat > k + 1) ? 0xfafffd : 0x582941);
    }
    if (flash) {
        float u = fabsf((float)g->stag.knock) / 33.f;
        for (int j = 0; j < 7; j++) {
            float a = j * .8976f;
            float dx = x + sinf(a) * r, dz = z + cosf(a) * r;
            taper(dx, y + .25f + (low ? .66f : 1.22f) * (1 - u), dz, .089f * u, .004f, .144f * u, 4,
                  c);
        }
    }
    for (int k = first; k < nv; k++)
        verts[k].a = 0;
}

// Two open ferrules at the same reach. The first one is carried
// forward on the branch of the return pipe, the second on the wood.
V listeningFork(int site) {
    if (site == BREAD_ROOT)
        return landMark(sites[site].x, sites[site].z, .535f);
    Point at = whiteTrail[BAND_STOP];
    float x = sites[site].x - at.x, z = sites[site].z - at.z;
    float k = 2.235f / dist(x, z);
    return landMark(at.x + k * x, at.z + k * z, .53f);
}

// Shallow, exposed wood on the far lip of each hollow. Keep flat walking
// space all around the survey point and under older travelers' feet.
static void speakingRoot(const Game *g, int i) {
    bool last = i == BREAD_ROOT;
    float x = sites[i].x, z = sites[i].z;
    V center = landMark(x, z, .095f);
    float dx = last ? .895f : -.497f, dz = last ? .446f : .868f;
    for (int j = -1; j <= 1; j += 2) {
        V b = landMark(x + dx * j * 1.31f, z + dz * j * 1.31f, .091f);
        V tail = landMark(x + dx * j * 2.19f + dz * .71f, z + dz * j * 2.19f - dx * .71f, -.09f);
        limb(center, b, .329f, .286f, 9, 0x85464f);
        limb(b, tail, .29f, .09f, 7, 0x503552);
        V u = addV(center, scaleV(addV(b, scaleV(center, -1)), .61f));
        limb(addV(u, (V){0, .172f, 0}), addV(b, (V){0, .172f, 0}), .099f, .134f, 8, 0x2f897c);
        for (int k = 0; k < 6; k++)
            fanLeaf(b, j + k, .69f);
        // The original ferrule still binds one cut.
        V metal = addV(center, scaleV(addV(b, scaleV(center, -1)), .31f));
        limb(metal, u, .365f, .339f, 10, last ? 0xcc804c : 0xdd683e);
        for (int k = 0; k < 3; k++) {
            V rib = addV(metal, scaleV(addV(u, scaleV(metal, -1)), k * .37f));
            limb(rib, addV(rib, (V){j * dx * .039f, 0, j * dz * .039f}), .372f - k * .01f,
                 .371f - k * .01f, 9, 0xffca67);
        }
    }
    float t = g->tick * DT;
    V fork = listeningFork(i);
    if (!last) {
        V stem = addV(fork, (V){0, -.32f, 0});
        limb(center, stem, .226f, .194f, 8, 0x73463f);
        for (int n = 1; n <= 3; n++) {
            V d = addV(stem, scaleV(center, -1));
            V ring = addV(center, scaleV(d, n * .257f));
            limb(ring, addV(ring, scaleV(d, .045f)), .235f, .235f, 8, 0xe98039);
        }
        taper(fork.x, fork.y - .388f, fork.z, .263f, .342f, .321f, 8, 0xc36c31);
    }
    int stop = last ? LAST_STOP : BAND_STOP;
    bool sing = stagBend(&g->p) == stop && g->stag.bow > .94f;
    taper(x, center.y + .223f, z, .411f, .358f, .165f, 10, 0xde8e50);
    taper(x, center.y + .383f, z, .3f, .27f, .023f, 10, 0x2b2438);
    int first = nv;
    float h = fork.y;
    Point base = whiteTrail[stop];
    float angle = atan2f(fork.x - base.x, fork.z - base.z);
    for (int j = -1; j <= 1; j += 2) {
        float u = fork.x + .176f * WHITE_SCALE * cosf(angle) * j;
        float v = fork.z - .176f * WHITE_SCALE * sinf(angle) * j;
        taper(u, h - .081f, v, .135f, .119f, .106f, 9, sing ? 0xffe382 : 0xda9359);
        taper(u, h + .025f, v, .088f, .086f, .004f, 9, sing ? 0xfffbd7 : 0x312436);
    }
    if (sing) {
        for (int j = 0; j < 11; j++) {
            float r = g->stag.echo ? .42f : .18f, a = 1.4f * t + 2.4f * j;
            float k = fmodf(.61f * t + j * .243f, 1);
            taper(fork.x + r * cosf(a), h + 1.56f * k, fork.z + r * sinf(a), .036f, .003f, .081f, 4,
                  j & 1 ? 0xfff681 : 0x93f6f3);
        }
    }
    for (int n = first; n < nv; ++n)
        verts[n].a = 0;
}
static void spoor(Point a, Point b, float gap, float scale) {
    float x = b.x - a.x, z = b.z - a.z, len = dist(x, z);
    if (len < .45f || dist(eye.x - a.x, eye.z - a.z) > len + 14 || !inView(a.x, a.z, len + .25f))
        return;
    float face = atan2f(x, z);
    int step = 0;
    for (float along = .22f; along < len; along += gap) {
        float side = (++step % 2 ? -.23f : .23f) / len;
        Point at = {a.x + x * along / len + side * z, a.z + z * along / len - side * x};
        if (dist(eye.x - at.x, eye.z - at.z) < 13 && inView(at.x, at.z, .5f))
            hoofMark(BLACKROOT, at, face, scale, 0x9ce8bb, 2);
    }
}
void listeningWood(const Game *g) {
    for (int i = BASS_ROOT; i <= BREAD_ROOT; ++i) {
        float x = sites[i].x, z = sites[i].z;
        if (dist(x - eye.x, z - eye.z) > 26 || !inView(x, z, 2.85f))
            continue;
        if (i <= TREBLE_ROOT)
            drumRoot(g, i);
        else
            speakingRoot(g, i);
    }
    spoor((Point){-24, 17.1f}, (Point){-24, 22.1f}, 1.03f, .206f);
    spoor((Point){-22.4f, 24.3f}, (Point){-23.85f, 27.69f}, .94f, .166f);
    const Listener *a = &g->stag;
    if (!a->active)
        return;
    int n = stagBend(&g->p);
    if (g->p.listener & WHITE_SKETCH) {
        for (int i = 0; i < n; i++)
            spoor(whiteTrail[i], whiteTrail[i + 1], 1.41f, .15f);
        spoor(whiteTrail[n], a->at, 1.41f, .15f);
    }
    float x = a->at.x, z = a->at.z;
    if (dist(x - eye.x, z - eye.z) > 44 || !inView(x, z, 2.46f))
        return;
    float d = dist(x - g->p.x, z - g->p.z);
    float glance = remainderf(atan2f(g->p.x - x, g->p.z - z) - a->yaw, 2 * PI);
    float t = g->tick * DT;
    TineRest rest = {0};
    if (a->bow > 0) {
        rest.at = listeningFork(n == LAST_STOP ? BREAD_ROOT : COPPER_BAND);
        rest.weight = a->bow * a->bow * (3 - 2 * a->bow);
    }
    float turn = a->look * clamp(glance, -1.05f, 1.05f);
    contact(BLACKROOT, x, z, .66f, 1.21f, 158);
    sunhart((V){x, surface(BLACKROOT, x, z), z}, a->yaw, t, a->phase,
            a->speed / (GALLOP_SPEED * WHITE_SCALE), WHITE_SCALE, LISTENING_STAG, 0,
            footing(BLACKROOT, x, z, a->yaw, WHITE_SCALE),
            (HartSpring){.turn = d < 20 ? turn : 0, .rest = &rest});
}
