#include "interface.h"

// Boat local frame. Paper is double sided and each crease gets its own tone.
typedef struct {
    V root;
    float dx, dz, size;
} Fold;

static V crease(Fold f, float x, float y, float z) {
    return (V){f.root.x + x * f.dx - z * f.dz, f.root.y + y * f.size,
               f.root.z + x * f.dz + z * f.dx};
}
static Color paperInk(int kind) {
    return kind == SUN_SAIL ? 0xff863c : kind == SWAN ? 0x53dce2 : 0xfb7cb5;
}
static void boat(V root, float size, float angle, int kind) {
    Fold f = {root, cosf(angle) * size, sinf(angle) * size, size};
    Color ink = paperInk(kind), ivory = 0xffedb7;
    V bow = crease(f, .58, .33, 0), tail = crease(f, -.58, .33, 0);
    for (int side = -1; side < 2; side += 2) {
        float z = side * .14f;
        V a = crease(f, -.296, 0, z * .5f), b = crease(f, .296, 0, z * .5f),
          c = crease(f, 0, .20, z);
        tri(a, b, c, shade(ink, .81f));
        tri(a, c, tail, ivory);
        tri(c, b, bow, 0xffcd82);
        tri(tail, c, crease(f, -.195, .263, z * .67f), shade(ink, .69f));
        tri(c, bow, crease(f, .195, .263, z * .67f), ink);
    }
    V base = crease(f, 0, .225, 0);
    if (kind == SUN_SAIL) {
        V mast = crease(f, .026, .96, 0), bottom = crease(f, .026, .23, 0);
        limb(bottom, mast, .023f * size, .016f * size, 4, 0x8f4a34);
        tri(crease(f, -.37, .272, 0), crease(f, .001, .31, -.022), crease(f, 0, .832, 0), ink);
        tri(crease(f, .07, .77, 0), crease(f, .357, .321, 0), crease(f, .07, .277, -.018),
            0xffd651);
        tri(mast, crease(f, .27, .91, 0), crease(f, .026, .818, 0), 0xf85e49);
        for (int j = 0; j < 8; j++) {
            float u = PI * j / 4, v = u + PI / 4;
            tri(crease(f, -.126, .451, -.047),
                crease(f, -.126 + .083 * sinf(u), .451 + .083 * cosf(u), -.046),
                crease(f, -.126 + .083 * sinf(v), .451 + .083 * cosf(v), -.046), 0xfff4ab);
        }
    } else if (kind == SWAN) {
        V n = crease(f, .26, .245, -.04);
        quad(n, crease(f, .13, .24, -.04), crease(f, .31, .798, 0), crease(f, .36, .762, 0), ivory);
        tri(crease(f, .31, .798, 0), crease(f, .475, .70, 0), crease(f, .315, .624, 0), 0xfff9e6);
        tri(crease(f, .401, .72, -.018), crease(f, .55, .602, 0), crease(f, .391, .644, -.013),
            0xff8c2f);
        tri(crease(f, .344, .73, -.026), crease(f, .379, .698, -.026), crease(f, .338, .68, -.026),
            0x442339);
        for (int i = 0; i < 3; i++) {
            float w = .215f - i * .06f;
            tri(crease(f, .215, .236, -.035 - i * .035),
                crease(f, -.157 - i * .111, .886 - i * .164, -.072 - i * .035),
                crease(f, -.176, .263, -.038 - i * .036), i == 1 ? 0xc6fff2 : shade(ink, 1 + w));
        }
    } else {
        for (int i = -1; i <= 1; i += 2) {
            V point = crease(f, i * .445, .941, -.16);
            V seam = crease(f, i * .298, .558, -.115);
            tri(base, crease(f, 0, .608, 0), point, 0xcf4782);
            tri(base, point, seam, ink);
            tri(base, seam, crease(f, i * .395, .33, -.05), 0x8869df);
            tri(crease(f, i * .23, .57, -.166), crease(f, i * .34, .78, -.181),
                crease(f, i * .29, .571, -.158), 0xffefa7);
            tri(crease(f, 0, .582, 0), crease(f, i * .146, .814, .014),
                crease(f, i * .052, .603, 0), 0xffc574);
        }
    }
    V light = crease(f, 0, .245, -.149);
    taper(light.x, light.y - .065f * size, light.z, 0, .071f * size, .082f * size, 4, 0xffb62b);
    taper(light.x, light.y + .017f * size, light.z, .071f * size, 0, .141f * size, 4, 0xfffbcb);
}

// A low folding surface on a pair of piles in the existing non-walkable
// strip. No new solid object can trap a character loading an older save.
static void bench(const Game *g) {
    float x = sites[FOLDING_BENCH].x, z = 24.72f;
    for (int j = -1; j <= 1; j += 2) {
        taper(x + j * 1.165, -.92, z, .135, .11, 1.46, 7, 0x71372b);
        taper(x + j * 1.165, .414, z, .129, .129, .082, 7, 0xffbb54);
        taper(x + j * 1.165, .54, z, .118, 0, .202, 7, 0x288179);
    }
    for (int i = 0; i < 4; i++)
        box3(x, .295, z + .177 * (i - 1.5), 1.12, .106, .083, i % 2 ? 0xa66340 : 0x995237);
    bool near = dist(eye.x - x, eye.z - z) < 20; // Seven little pots, each as big as a thumb
    for (int j = 0; j < BOATS && near; j++) {
        float xx = x + .257 * (j - 3);
        taper(xx, .40, z + .206, .048, .041, .119, 5, 0x364857);
        taper(xx, .519, z + .206, .065, .059, .031, 5, 0xe7a64a);
    }
    box3(x + .426, .405, z - .048, .271, .035, .182, 0xf1da8d);
    box3(x + .377, .443, z - .066, .174, .003, .025, 0xd98042);
    boat((V){x - .28, .41, z - .088}, .549, .217, g->p.fleet & NELL_PLAN ? SUN_SAIL : SWAN);
}

static void wake(V origin, float size, Color c, float t) {
    for (int i = 0; i < 6; i++) {
        float w = (.21f + .075f * sinf(t * 3 + i * 4)) * (1 - i * .095f) * size;
        float x = origin.x + .083f * sinf(t * 2 + i * 4.1f);
        float z = origin.z - (.152f + .118f * i) * size;
        V a = {x - w, -.329f, z}, b = {x + w, -.329f, z};
        quad(a, b, (V){x + w * .54f, -.329f, z - .042f * size},
             (V){x - w * 1.03f, -.329f, z - .042f * size},
             i == 0 ? 0xffef8d : shade(c, 1.03f - .072f * i));
    }
}

void boatCamera(const Game *g) {
    bool parade = g->folds.launch;
    yaw = 0;
    if (g->p.area == HOME) {
        eye = (V){0, 1.76f, .82f};
        pitch = -.293f;
        return;
    }
    pitch = parade ? .409f : .383f;
    eye = parade ? (V){sites[FOLDING_BENCH].x, 2.54, 22.78}
                 : (V){sites[FOLDING_BENCH].x, 1.023, 23.94};
}

void paperBoats(const Game *g) {
    const Launch *l = &g->folds;
    bool editing = g->page == PAPER_FLEET;
    bool compact = !editing && dist(eye.x - sites[FOLDING_BENCH].x, eye.z - 27) > 25;
    if (!editing && (!inView(sites[FOLDING_BENCH].x, 27, 5) ||
                     dist(eye.x - sites[FOLDING_BENCH].x, eye.z - 27) > 51))
        return;
    if (!editing || l->launch)
        bench(g);
    if (!editing && !afloat(&g->p))
        return;
    float t = g->poseTime * DT;
    for (int i = 0; i < BOATS; i++) {
        int kind = sailFor(editing ? l->design : g->p.fleet, i);
        float move = t * 1.92f + i * 2.87f;
        float size = .761f;
        V hull = {sites[FOLDING_BENCH].x + (i - 3) * 1.036f, -.367f + .024f * sinf(move),
                  28 + .319f * cosf(move * .51f)};
        if (editing && !l->launch) {
            if (i == l->pupil) {
                hull.x = sites[FOLDING_BENCH].x;
                hull.z = 26.42;
                size = 1.29f;
            } else {
                // The chosen boat is at the front. Its six companions are
                // always visible in a shallow arc on the far side.
                float k = i - (i > l->pupil) - 2.5f;
                hull.x = sites[FOLDING_BENCH].x + k * .967f + copysignf(.459f, k);
                hull.z = 29.54f - k * k * .052f + .052f * cosf(move);
            }
        } else if (editing) {
            float phase =
                clamp((LAUNCH_TICKS - l->launch - i * SAIL_BEAT) / (SAIL_BEAT * 2.61f), 0, 1);
            float d = phase * phase * (3 - 2 * phase);
            hull.x += (1 - d) * .252f * sinf(move * .7f);
            hull.z = 25.90f + (hull.z - 25.90f) * d;
            if (phase > 0 && phase < 1) {
                float sparkle = 1 - fabsf(phase * 2 - 1);
                for (int j = 0; j < 6; j++) {
                    float u = j * PI / 3 + phase * 1.49f;
                    V p = {hull.x + .44f * sinf(u) * sparkle,
                           hull.y + .18f + phase * (.92f + .24f * cosf(u)),
                           hull.z + .32f * cosf(u)};
                    taper(p.x, p.y, p.z, .035f * sparkle, 0, .115f * sparkle, 4, 0xffeb92);
                }
            }
        }
        if (compact) {
            V a = {hull.x - .311f, hull.y + .214f, hull.z},
              b = {hull.x + .311f, hull.y + .214f, hull.z};
            tri(hull, a, b, 0xffd69c);
            tri(a, b, (V){hull.x, hull.y + .763f, hull.z}, paperInk(kind));
        } else {
            wake(hull, size, paperInk(kind), move);
            boat(hull, size, .123f * sinf(move * .769f), kind);
        }
    }
}

void cottageBoats(const Game *g) {
    if (!(g->p.fleet & SHARED_LIGHT))
        return;
    float t = g->poseTime * DT;
    box3(0, 3.390f, 4.018f, 2.17f, .055f, .062f, 0xbd6f49);
    for (int i = 0; i < BOATS; i++) {
        float h = 2.204f + (i % 2) * .207f;
        float x = (i - 3) * .613f;
        V bottom = {x + .038f * sinf(t * 1.8f + i), h, 4 + .041f * sinf(t * 1.11f + i * 2)};
        if (g->page == PAPER_FLEET) {
            float beat = (LAUNCH_TICKS - g->folds.launch) / (float)SAIL_BEAT - i;
            float arc = sinf(PI * clamp(beat, 0, 1));
            bottom.y += .248f * arc;
            bottom.z -= .331f * arc;
            if (beat > 0 && beat < 1)
                taper(bottom.x, bottom.y - .133f, bottom.z, .052f, 0, .131f, 4, GOLD);
        }
        limb((V){x, 3.394f, 4.018f}, (V){bottom.x, bottom.y + .18f, bottom.z}, .009, .009, 3,
             0xf0b360);
        boat(bottom, .484f, .43f * sinf(t + i), sailFor(g->p.fleet, i));
    }
}

static void headline(const char *s, int y, int font, Color c) {
    label(320 - textWidth(s, font) / 2, y, font, c, "%s", s);
}

void sailPanel(const Game *g) {
    const Launch *l = &g->folds;
    char buf[90];
    if (l->launch) {
        int i = (LAUNCH_TICKS - l->launch) / SAIL_BEAT;
        panel(155, 18, 330, 47);
        headline(i < BOATS                         ? classRoll[i].name
                 : i == BOATS || g->p.area == HOME ? "Seven sails for Nell"
                                                   : "An answering note",
                 24, 1, GOLD);
        rect(231, 415, 178, 36, INK, 200);
        headline(g->p.area == HOME ? "B  To loom" : "B  Step away", 422, 0, CREAM);
        return;
    }
    panel(69, 14, 502, 54);
    icon(90, 25, 31, I_LAMP, GOLD);
    headline("Seven Sails for Nell", 22, 1, GOLD);
    if (l->confirm) {
        panel(40, 327, 560, 132);
        headline(afloat(&g->p) ? "Change the sails?" : "Launch the boats?", 338, 1, CREAM);
        headline(afloat(&g->p) ? "Fold again for free" : "Use 1 sky glass and 1 honeycomb", 382, 0,
                 GOLD);
        headline("A   Launch       B   Keep folding", 418, 0, TEAL);
        return;
    }
    panel(19, 317, 602, 149);
    const Pupil *row = &classRoll[l->pupil];
    int kind = sailFor(l->design, l->pupil);
    snprintf(buf, sizeof buf, "%d / %d    %s", l->pupil + 1, BOATS, row->name);
    label(46, 327, 1, CREAM, "%s", buf);
    snprintf(buf, sizeof buf, "<  %s  >", paperShape(kind));
    label(574 - textWidth(buf, 1), 327, 1, paperInk(kind), "%s", buf);
    headline(row->wish, 368, 0, GOLD);
    rect(36, 401, 568, 1, TEAL, 100);
    headline("Up / Down   Pupil      Left / Right   Sail", 409, 0, TEAL);
    headline("A   Ready       B   Leave", 434, 0, MUTED);
}
