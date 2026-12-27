#include "tin.h"

// Each town has just a light cord to pull. The actual fair floats
// overhead, out of the path of feet and carts, on washing day.
static void fishBalloon(V center, float t, float d, float turn) {
    Frame base = stood(center, turn + .13f * sinf(t), 1);
    Frame f = joint(&base, (V){0}, 0, 0, .067f * sinf(1.6f * t));
    const Color stripe[] = {0xec5145, 0xffc64a, 0x228291, 0xffe6a5, 0xd33843};
    const float ribs[] = {-.92, -.54, -.255, .18, .44, 1.08};
    const float radii[] = {.144, .463, .559, .594, .516, .2};
    for (int i = 0; i < COUNT(stripe); i++)
        rod(&f, (V){ribs[i], 0, 0}, (V){ribs[i + 1], 0, 0}, radii[i], radii[i + 1], d < 16 ? 10 : 6,
            stripe[i]);
    for (int side = -1; side <= 1; side += 2) {
        // A two-lobed tail on its own pivot, two eyes and both fins.
        V tail = to(&f, (V){-1.49f, .454f * side, .162f * sinf(t * 3)});
        tri(to(&f, (V){-.86, 0, 0}), tail, to(&f, (V){-1.335f, 0, .111f * sinf(t * 3)}),
            side == 1 ? HONEY : PIPING);
        if (d < 22) {
            linkBeam(to(&f, (V){-.835, 0, 0}), tail, .046, .07, 5, HONEY);
            rod(&f, (V){.662, .109, .334f * side}, (V){.662, .109, .441f * side}, .151, .119, 8,
                COTTON);
            rod(&f, (V){.683, .11, .436f * side}, (V){.683, .11, .452f * side}, .069, .078, 6,
                BUTTON);
            V fin = to(&f, (V){-.275, -.269, .92f * side});
            tri(to(&f, (V){.33, -.156, .482f * side}), fin, to(&f, (V){-.17, -.065, .482f * side}),
                HONEY);
        }
    }
    for (int i = 0; i < 3; i++) {
        float x = -.395f + i * .185f;
        tri(to(&f, (V){x, .465, 0}), to(&f, (V){x - .147f, .78f - .039f * i, 0}),
            to(&f, (V){x + .263f, .525, 0}), HONEY);
    }
    rod(&f, (V){1.056, 0, 0}, (V){1.113, 0, 0}, .173, .211, 7, HONEY);
    rod(&f, (V){1.099, 0, 0}, (V){1.14, 0, 0}, .134, .146, 7, BELT);
}

static void pullRing(V b, float t, float turn) {
    // A little yoke that stays in sight over either shoulder. Turn it
    // side-on to the evening pot, where the road runs the other way.
    Frame f = stood(b, turn + .198f * sinf(t * 2), 1);
    int first = nv;
    for (int i = 0; i < 12; i++) {
        float a = i * (2 * PI / 12), c = (i + 1) * (2 * PI / 12);
        linkBeam(to(&f, (V){.268f * cosf(a), .268f * sinf(a), 0}),
                 to(&f, (V){.268f * cosf(c), .268f * sinf(c), 0}), .043, .043, 6,
                 i < 6 ? 0xffef9a : 0xffb438);
    }
    // The brass pull is a continuous light, including after supper at Twill's.
    for (int k = first; k < nv; k++)
        verts[k].a = 0;
    rod(&f, (V){-.55, .294, 0}, (V){.55, .294, 0}, .054, .054, 7, PIPING);
    for (int i = -1; i <= 1; i += 2) {
        rod(&f, (V){.454f * i, .352, 0}, (V){.457f * i, .207, 0}, .09, .089, 6, HONEY);
        rod(&f, (V){.453f * i, .215, 0}, (V){.48f * i, .127, 0}, .057, .052, 5, BELT);
        V tassel = {.495f * i + .073f * sinf(t * 3 + i), -.192f, .06f * i};
        rod(&f, (V){.472f * i, .144, 0}, tassel, .056, .119, 7, i > 0 ? COTTON : PIPING);
    }
}
void midwayCord(const Game *g, int site, V at) {
    float t = g->poseTime * DT, d = dist(at.x - eye.x, at.z - eye.z);
    bool here = midwayTown(&g->p) == site - TIN_SALT;
    if (d > (here ? 38 : 17) || d < .32f || !inView(at.x, at.z, 1.75f))
        return;
    V b = {at.x + .078f * sinf(t), at.y + 1.884f + .05f * cosf(2 * t), at.z};
    V c = {at.x + .18f * sinf(.88f * t), at.y + 3.01f + .11f * sinf(1.28f * t),
           at.z + .14f * cosf(.78f * t)};
    if (blocksView(g, (V){at.x, at.y + 1.6f, at.z}, .16f))
        return;
    float turn = site == TIN_ECHO ? 1.15f : -.247f;
    if (d < 16)
        pullRing(b, t, turn);
    limb((V){b.x, b.y + (d < 16 ? .313f : 0), b.z}, c, .033, .041, 5, COTTON);
    if (!here) {
        // The fisherman's float keeps the pull in the air between visits.
        taper(c.x, c.y - .134f, c.z, .142, .226, .27, 7, PIPING);
        taper(c.x, c.y + .136f, c.z, .226, .058, .216, 7, COTTON);
        for (int j = 0; j < 3; j++) {
            float h = c.y - .286f - .22f * j;
            tri((V){c.x, h, c.z}, (V){c.x, h - .198f, c.z},
                (V){c.x + .382f - .052f * j, h - .134f, c.z + .087f * sinf(t * 4 + j)},
                j == 1 ? COTTON : ENAMEL);
        }
        return;
    }
    V balloon = {c.x, c.y + 1.918f, c.z};
    if (d < 2.1f && eye.y > c.y - .48f && eye.y < balloon.y + 1.12f)
        return;
    fishBalloon(balloon, t, d, turn);
    for (int i = -1; i <= 1; i += 2)
        for (int j = -1; j <= 1; j += 2) {
            V q = {c.x + .677f * i, c.y + .287f, c.z + .311f * j};
            linkBeam(q, (V){c.x + .554f * i, balloon.y - .255f, c.z + .172f * j}, .018, .022, 4,
                     0xffd475);
            if (d < 17) {
                V r = {q.x, c.y + .023f, q.z};
                limb(r, (V){r.x, c.y - .173f, q.z}, .031, .091, 5, HONEY);
            }
        }
    box3(c.x, c.y, c.z, .689, .343, .331, ENAMEL);
    box3(c.x, c.y + .271f, c.z, .741, .087, .36, HONEY);
    if (d > 20)
        return;
    box3(c.x, c.y - .051f, c.z, .711, .088, .34, BELT);
    int first = nv;
    for (int k = -3; k <= 3; k++) {
        float x = c.x + .188f * k;
        for (int i = -1; i <= 1; i += 2) {
            float z = c.z + .339f * i;
            tri((V){x - .09f, c.y + .28f, z}, (V){x + .09f, c.y + .28f, z}, (V){x, c.y + .053f, z},
                k % 2 ? COTTON : PIPING);
        }
    }
    for (int k = first; k < nv; k++)
        verts[k].a = 0;
    if (d < 12) {
        float old = detail;
        detail = .58f;
        floatToy((V){c.x, c.y + .358f, c.z}, site - TIN_SALT, .826f, t);
        detail = old;
    }
}

// On the very top of the blue tea jars' cupboard. No furniture slot
// required, and no competition with a child's collection on the sill.
void littleParade(const Save *p) {
    V at = {3, 2.256, 1.819};
    if (!inView(at.x, at.z, 1.04f))
        return;
    float old = detail;
    detail = .62f;
    box3(at.x, at.y, at.z, .748, .069, .193, 0x953f47);
    box3(at.x, at.y + .062f, at.z, .752, .038, .17, HONEY);
    for (int i = 0; i < 3; i++)
        floatToy((V){at.x + (i - 1) * .483f, at.y + .1f, at.z}, (midwayFirst(p) + i) % 3, .415, 0);
    detail = old;
}
