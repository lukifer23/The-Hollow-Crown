#include "dungeon.h"
#include "rig.h"

// The great trees stand all the way through the haze. Each layer turns
// around the one below so the bark reads in long creases at 320 wide.
enum { BARK = 0x482944, BURL = 0x76414d, SHADOW = 0x271f40, SAP = 0xffc469, VEIN = 0x77fee7 };
static V about(V c, float r, float a, float rise) {
    return (V){c.x + sinf(a) * r, c.y + rise, c.z + cosf(a) * r};
}
static void parasol(V c, float r, Color col) {
    V center = addV(c, (V){0, .56f * r, 0}), low = addV(c, (V){0, -.42f * r, 0});
    V prev = about(c, r, 0, -.08f * r);
    for (int i = 1; i <= 8; i++) {
        V next = about(c, i % 2 ? .87f * r : r, i * PI / 4, i % 2 ? .09f * r : -.08f * r);
        tri(center, prev, next, shade(col, .93f + .16f * cosf(i)));
        tri(low, prev, next, shade(col, .54f + .073f * sinf(i)));
        prev = next;
    }
}
static void pendant(V c, float s, Color glass) {
    float x = c.x, y = c.y, z = c.z;
    taper(x, y - .58f * s, z, .019f * s, .27f * s, .51f * s, 5, glass);
    taper(x, y - .07f * s, z, .27f * s, .174f * s, .42f * s, 5, shade(glass, 1.19f));
    taper(x, y + .35f * s, z, .324f * s, .088f * s, .21f * s, 5, 0xd37f47);
    taper(x, y - .44f * s, z, .141f * s, 0, -.34f * s, 4, 0xffca76);
}
static void cap(V center,float r,Color col,bool middle) {
    if(!middle) {
#if defined(__APPLE__)
        int first = nv;
#endif
        parasol(center,r,col);
#if defined(__APPLE__)
        appleMaterial(first,DFLeaves);
#endif
        return;
    }
    taper(center.x,center.y,center.z,r,0,.56f*r,6,col);
    taper(center.x,center.y,center.z,r,0,-.42f*r,6,shade(col,.59f));
}

void woodTree(Tree t, float y, bool middle) {
    float h = t.size;
    V base = {t.x, y - .64f, t.z};
    if (t.kind == TREE_FAN) {
        V head = about(base, .24f * h, 3, 1.78f * h + .41f);
        linkBeam(base, head, .277f * h, .109f * h, 5, 0x746378); // The cap hides the end
        cap(head, 1.61f * h, t.z > 35 ? 0x5abbd2 : 0xd26e9a,middle);
        float a = t.x + t.z;
        for (int j = 0; j < 3; j++) {
            V b = about(base, .611f * h, a + j * 2, .837f * h + .5f);
            if(middle) {
                taper(b.x,b.y,b.z,.62f*h,0,.36f*h,4,j ? 0x76eddc:0xdb92fc);
                continue;
            }
            linkBeam(base, b, .094f, .052f, 4, 0x989cbd);
            parasol(b, .62f * h, j ? 0x76eddc : 0xdb92fc);
        }
        return;
    }
    float a = t.x * .417f + t.z * .021f;
    V top = about(base, .24f * h, a, 4.58f * h);
    limb(base, top, .323f * h, .167f * h, 5, BARK);
    Color c = t.x > 3 ? 0x1b8784 : 0x237690;
    for (int i = 0; i < 3; i++) {
        V tip = about(top, h * 2.38f, a + i * 2 * PI / 3, h * (1.51f + i * .45f));
        linkBeam(top, tip, .189f*h, middle ? 0 : .07f*h, 4, BARK);
        cap(tip,h*2.182f,shade(c,.79f+i*.224f),middle);
        if (!i && !middle) {
            V end = addV(tip, (V){.3f, -2.06f * h, 0});
            linkBeam(tip, end, .036f, .057f, 3, 0x278178);
            taper(end.x, end.y, end.z, .189f, 0, -.44f, 4, 0x83f5ff);
        }
    }
}
static void elder(const GreatTree *e, int index) {
    const bool old = e->door == OLD_TREE;
    float x = e->at.x, z = e->at.z, r = e->radius;
    V base = {x, countryGround(BLACKROOT, x, z), z};
    enum { FLUTES = 16 };
    V ring[FLUTES], prior[FLUTES];
    const float rows[] = {-3, 1.1, 5.19, 10.61, 15.4, 24};
    const float width[] = {1.12, .975, .902, .827, .748, .533};
    for (int k = 0; k < COUNT(rows); k++) {
        for (int j = 0; j < FLUTES; j++) {
            float a = j * 2 * PI / FLUTES + .028f * k;
            float h = rows[k] * (old ? 1.57f : 1) + .21f * sinf(j * 1.7f);
            float s = width[k] * r * (j % 2 ? 1.008f : .957f);
            ring[j] = about(base, s, a, h);
        }
        if (k) {
            for (int j = 0; j < FLUTES; j++) {
                int i = (j + 1) % FLUTES;
                Color c = (j % 2) ? BARK : BURL;
                quad(prior[j], prior[i], ring[i], ring[j],
                     shade(c, .944f + .174f * sinf(j + .732f * k)));
                if (k < 4 && j % 3 == 1) {
                    V notch = addV(about(prior[i], .1f, j * 2 * PI / FLUTES, 0),
                                   scaleV(addV(prior[j], scaleV(prior[i], -1)), .156f));
                    tri(prior[i], notch, ring[i], SHADOW);
                }
            }
        }
        memcpy(prior, ring, sizeof ring);
    }
    for (int j = 0; j < 8; j++) {
        float a = (j + .5f) * PI / 4;
        // Shallow root skirts follow the slope. Draw the knee within
        // the old collar so people rounding the tree stay in view.
        V foot = about(base, r + 1.29f, a, 0);
        foot.y = countryGround(BLACKROOT, foot.x, foot.z) - .37f;
        V knee = about(base, r - .389f, a + .14f, 1.213f);
        V shoulder = about(base, r * .81f, a + .21f, 5.18f);
        if (e->door < 0 || (fabsf(cosf(a)) < .879f)) {
            linkBeam(foot, knee, .5f, .569f, 5, BARK);
            linkBeam(knee, shoulder, .569f, .384f, 5, BURL);
            limb(about(knee, .548f, a, 0), about(shoulder, .41f, a, .08f), .072f, .015f, 3,
                 0x9b6652);
        }
        float h = old ? 23 : 12;
        V at = about(base, r * .41f, a, h + j % 3 * 1.74f);
        V elbow = about(base, r * .91f + 3, a + .31f, h + 4.14f + j % 3 * 2.35f);
        V end = about(base, r * .92f + 8, a, h + 5.65f + j % 3 * 2.41f);
        linkBeam(at, elbow, 1.137f, .86f, 5, BARK);
        linkBeam(elbow, end, .858f, .25f, 5, BARK);
        Color shadeLeaf = j % 3 == 1 ? 0x356783 : 0x267b73;
        parasol(end, 4.37f + r * .48f, shadeLeaf);
        parasol(about(end, 2.1f, a, 2.18f), 4.24f, shade(shadeLeaf, 1.46f));
        if ((index + j) % 2 == 0) {
            V down = addV(end, (V){-.22f, -7.6f - j % 4, 0});
            linkBeam(end, down, .046f, .032f, 3, 0x367a6a);
            pendant(down, .832f, VEIN);
        }
    }
    parasol(about(base, 0, 0, old ? 37.86f : 24), r * 2.53f, old ? 0x35969a : 0x2c8d74);
}

// A pointed horseshoe entry and tiers of hanging window bays. Windows
// stay out of the static batch so each house can wake independently.
static void threshold(const GreatTree *e) {
    int sign = e->door == OLD_TREE ? -1 : 1;
    bool old = sign < 0;
    float x = e->at.x, z = e->at.z + sign * e->radius;
    float y = countryGround(BLACKROOT, x, z);
    float scale = old ? 1.44f : 1;
    Color roof = sites[e->door].color;
    box3(x, y - .34f, z, 1.66f * scale, .442f, .727f, BURL);
    V front = {x, y + .07f, z + .21f * sign};
    float cap = 2.61f * scale;
    for (int i = -1; i <= 1; i += 2) {
        V base = {x + i * 1.06f * scale, y - .21f, front.z};
        V high = addV(base, (V){0, 2.52f * scale, 0});
        V turn = {x + i * .71f * scale, y + 3.01f * scale, front.z};
        V crest = {x, y + 3.463f * scale, front.z};
        limb(base, high, .273f, .187f, 6, 0xd47a48);
        limb(high, turn, .188f, .17f, 5, SAP);
        limb(turn, crest, .183f, .041f, 5, SAP);
        for (int j = 0; j < 3; j++)
            taper(base.x, y + .34f + j * .77f * scale, base.z, .273f, .274f, .097f, 6, 0xe8ad58);
        for (int j = 0; j < 4; j++) {
            float dx = i * scale * (.126f + j * .248f);
            float h = (3.43f - .89f * dx * dx / (scale * scale)) * scale;
            box3(x + dx, y - .086f, front.z - sign * .071f, .12f * scale, h, .104f,
                 j % 2 ? 0x4e2844 : 0x683649);
        }
        V knob = {x + .202f * scale * i, y + 1.061f * scale, front.z + .096f * sign};
        limb(knob, addV(knob, (V){0, 0, .118f * sign}), .141f, .086f, 6, SAP);
        V stake = {x + 1.835f * scale * i, y + cap + .46f, z};
        V hang = {stake.x, y + cap - .147f, z + .334f * sign};
        limb(stake, hang, .066f, .061f, 4, BURL);
        pendant(hang, old ? 1.2f : .84f, shade(roof, 1.24f));
    }
    // Swept canopy over the stoop. Separate amber lining underneath.
    for (int tier = 0; tier < (old ? 3 : 1); tier++) {
        float at = y + (3.146f + 3.54f * tier) * scale;
        float offset = (tier % 2) * .4f;
        for (int i = -5; i < 5; i++) {
            V a[2], b[2], tip[2];
            for (int k = 0; k < 2; k++) {
                float d = (i + k) / 5.f;
                a[k] = (V){x + (d * 1.191f + offset) * scale, at + scale * (1.68f - d * d * .342f),
                           z - 1.94f * sign};
                b[k] = (V){x + (d * 2.19f + offset) * scale, at + scale * (.463f + d * d * .244f),
                           z + .626f * sign};
                tip[k] = (V){x + (d * 2.674f + offset) * scale, at + scale * (.132f + d * d * .52f),
                             z + sign * (1.354f - .49f * d * d)};
            }
            quad(a[0], b[0], b[1], a[1], shade(roof, i % 2 ? .53f : .61f));
            quad(b[0], tip[0], tip[1], b[1], shade(roof, i % 2 ? .84f : .97f));
            limb(tip[0], tip[1], .107f, .103f, 4, SAP);
            if (i % 2 == 0) {
                V point = addV(tip[0], (V){0, -.43f, 0});
                tri(tip[0], point, tip[1], 0xae583e);
            }
        }
    }
}
static void bay(const GreatTree *tree, int i, bool glass, bool lit) {
    int sign = tree->door == OLD_TREE ? -1 : 1;
    float radius = tree->radius;
    float gap = (i % 2 ? 1 : -1) * (i < 2 ? .643f : i < 4 ? .47f : .841f);
    float a = gap + (sign < 0 ? PI : 0);
    float base = countryGround(BLACKROOT, tree->at.x, tree->at.z);
    float h = (i < 2 ? 2.78f : i < 4 ? 6.18f : 9.29f) * (sign < 0 ? 1.37f : 1);
    V c = about((V){tree->at.x, base, tree->at.z}, radius * (.974f - .012f * h) + .336f, a, h);
    Color col = sites[tree->door].color;
    if (glass) {
        Color pane = lit ? 0xffee99 : 0x152340;
        V end = about(c, .165f, a, 0);
        limb(c, end, .874f, .859f, 10, pane);
        V side = {.743f * cosf(a), 0, -.743f * sinf(a)};
        V bar = about(end, .044f, a, 0);
        limb(addV(bar, scaleV(side, -1)), addV(bar, side), .071f, .066f, 4, BARK);
        limb(addV(bar, (V){0, -.83f, 0}), addV(bar, (V){0, .811f, 0}), .06f, .06f, 4, BARK);
        return;
    }
    limb(about(c, -1.27f, a, 0), c, 1.21f, 1.01f, 10, BURL);
    limb(c, about(c, .123f, a, 0), 1.057f, .978f, 10, shade(col, .84f));
    taper(c.x, c.y - 1.217f, c.z, .476f, 1.231f, .412f, 8, BARK);
    taper(c.x, c.y - .854f, c.z, 1.25f, 1.21f, .095f, 8, SAP);
    taper(c.x, c.y + .741f, c.z, 1.369f, 1.047f, .211f, 8, shade(col, .9f));
    taper(c.x, c.y + .936f, c.z, 1.061f, .08f, .96f, 8, shade(col, .61f));
}
static void well(void) {
    float y = countryGround(BLACKROOT, 29, 39);
    taper(29, y - .41f, 39, 1.16f, .96f, 1.13f, 10, 0x4a4c72);
    taper(29, y + .72f, 39, 1.01f, 1.06f, .162f, 10, 0xdb884c);
    taper(29, y + .882f, 39, .864f, .864f, .056f, 10, 0x58ecd2);
    for (int i = 0; i < 8; i++)
        pendant(about((V){29, y, 39}, .91f, i * PI * .25f, .66f), .41f, SAP);
}
static V letterPoint(float x, float h, float d) {
    return (V){-29 + x, countryGround(BLACKROOT, -29, 44) + h, 44 - d};
}
static void letterbox(void) {
    float y = countryGround(BLACKROOT, -29, 44);
    taper(-29, y - .17f, 44, .171f, .139f, 1.63f, 7, BURL);
    box3(-29, y + 1.13f, 44, .535f, .72f, .423f, 0xbc4832);
    // A carved fox. The mouth is the letter slot.
    box3(-29, y + 1.14f, 44, .551f, .074f, .438f, 0xff883e);
    box3(-29, y + 1.799f, 44, .572f, .081f, .461f, 0xff883e);
    box3(-29, y + 1.298f, 44, .272f, .109f, .457f, SHADOW);
    limb(letterPoint(0, 1.506f, .413f), letterPoint(0, 1.487f, .521f), .102f, .079f, 5, SHADOW);
    for (int k = -1; k <= 1; k += 2) {
        taper(-29 + .337f * k, y + 1.84f, 44, .219f, .02f, .473f, 5, 0xff892c);
        V cheek = letterPoint(k * .54f, 1.622f, .432f);
        V lower = letterPoint(k * .29f, 1.197f, .441f);
        V muzzle = letterPoint(0, 1.469f, .49f);
        tri(lower, cheek, muzzle, 0xffe8b1);
        tri(cheek, lower, letterPoint(.534f * k, 1.19f, .435f), 0xf99c52);
        tri(cheek, lower, letterPoint(.676f * k, 1.469f, .401f), 0xffcd7b);
        tri(letterPoint(k * .14f, 1.851f, .21f), letterPoint(k * .553f, 1.851f, .21f),
            letterPoint(k * .394f, 2.34f, .149f), 0xe55535);
        tri(letterPoint(k * .24f, 1.877f, .218f), letterPoint(k * .461f, 1.877f, .218f),
            letterPoint(k * .384f, 2.2f, .165f), 0xffec96);
        limb(letterPoint(k * .16f, 1.753f, .434f), letterPoint(k * .307f, 1.793f, .434f), .025f,
             .042f, 4, SAP);
    }
    V p = letterPoint(.501f, 1.37f, -.088f), q = letterPoint(.816f, 1.29f, -.044f),
      r = letterPoint(.946f, 1.573f, -.044f);
    limb(p, q, .094f, .167f, 6, 0xf77129);
    limb(q, r, .181f, .16f, 6, 0xff9134);
    limb(r, letterPoint(.903f, 1.891f, -.01f), .18f, .009f, 6, 0xffeed1);
}
// A low copper pipe runs along the edge of the path in the road directions.
// Use the same bends as the survey and break it into short, ground-hugging
// sections. Each section belongs to exactly one terrain cell.
static void boughPipe(int x, int z) {
    const Trail *way = trails + copperSpur;
    for (int i = 1; i < way->n; i++) {
        Point a = way->points[i - 1], b = way->points[i];
        float dx = b.x - a.x, dz = b.z - a.z;
        int n = (int)ceilf(dist(dx, dz));
        for (int j = 0; j < n; j++) {
            float u = (float)j / n, v = (float)(j + 1) / n;
            float m = a.x + dx * u + .34f, h = a.z + dz * u - 1.22f;
            float r = a.x + dx * v + .34f, t = a.z + dz * v - 1.22f;
            if (m < x || h < z || m >= x + 16 || h >= z + 16)
                continue;
            V p = {m, countryGround(BLACKROOT, m, h) + .092f, h};
            V q = {r, countryGround(BLACKROOT, r, t) + .092f, t};
            linkBeam(p, q, .151f, .151f, 7, 0xee824a);
            V along = addV(p, scaleV((V){q.x - p.x, q.y - p.y, q.z - p.z}, .21f));
            if (!(j % 3)) {
                limb(p, along, .194f, .194f, 7, SAP);
                taper(m, p.y + .107f, h, .088f, .086f, .328f, 5, BURL);
                taper(m, p.y + .435f, h, .193f, .047f, .261f, 6, VEIN);
            }
        }
    }
}
void forestCell(int x, int z) {
    if (x + 16 >= 25 && z <= 29 && z + 16 >= 17)
        boughPipe(x, z);
    for (int n = 0; n < nelders; n++) {
        const GreatTree *e = elders + n;
        if (e->at.x < x || e->at.x >= x + 16 || e->at.z < z || e->at.z >= z + 16)
            continue;
        elder(e, n);
        if (e->door >= 0) {
            threshold(e);
            for (int i = 0; i < 6; i++)
                bay(e, i, false, false);
        }
    }
    if (x <= 29 && x + 16 > 29 && z <= 39 && z + 16 > 39)
        well();
    if (x <= -29 && x + 16 > -29 && z <= 44 && z + 16 > 44)
        letterbox();
}

static void crownlight(V p, float radius, Color color) {
    V up = {0, radius * 1.3f, 0}, right = {cosf(yaw) * radius, 0, -sinf(yaw) * radius};
    V a = addV(p, scaleV(right, -.244f)), b = addV(p, scaleV(right, .244f));
    quad(a, addV(p, up), b, addV(p, scaleV(up, -1)), color);
    V c = addV(p, scaleV(up, -.17f)), d = addV(p, scaleV(up, .17f));
    quad(c, addV(p, right), d, addV(p, scaleV(right, -1)), color);
}
static void foxMail(const Game *g, float t) {
    if (dist(eye.x + 29, eye.z - 44) > 29 || !inView(-29, 44, 1.8f))
        return;
    bool reading = g->page == TALK && g->dialog == FOX_PERCH;
    float blink = clamp((cosf(t * 1.73f) - .984f) * 72, 0, 1);
    for (int k = -1; k <= 1; k += 2) {
        V eyelet = letterPoint(k * .269f, 1.666f, .432f);
        if (!reading && blink < .83f) {
            limb(eyelet, addV(eyelet, (V){0, 0, -.04f}), .068f, .061f, 8, SHADOW);
            V glint = addV(eyelet, (V){.014f, .022f, -.041f});
            limb(glint, addV(glint, (V){0, 0, -.008f}), .024f, .02f, 5, 0xffffff);
        } else
            for (int j = -1; j <= 1; j += 2)
                limb(addV(eyelet, (V){0, .024f, 0}), addV(eyelet, (V){j * .086f, -.024f, 0}), .024f,
                     .014f, 4, SHADOW);
    }
    if (!reading && !g->p.skyInk && !g->p.secondFire)
        return;
    float reach = .352f + .178f * sinf(2.96f * t);
    V a = letterPoint(-.216f, 1.346f, .456f), b = letterPoint(.216f, 1.346f, .456f),
      c = letterPoint(.216f, 1.346f - .38f * reach, .456f + reach),
      d = letterPoint(-.216f, 1.346f - .38f * reach, .456f + reach);
    quad(a, b, c, d, 0xfff3be);
    V tip = letterPoint(0, 1.348f - .22f * reach, .455f + .571f * reach);
    tri(addV(a, (V){0, .011f, 0}), addV(b, (V){0, .011f, 0}), addV(tip, (V){0, .011f, 0}),
        0xffc770);
    Color seal = g->p.skyInk == 2 ? 0x43d6b8 : 0xe7516e;
    taper(tip.x, tip.y, tip.z, .045f, .051f, .022f, 7, seal);
    if (reading)
        for (int j = 0; j < 9; j++) {
            float v = fmodf(j / 9.f + .317f * t, 1);
            V p = letterPoint(.856f * cosf(j * 2.36f + t), 1.06f + 1.24f * v,
                              .643f + .246f * sinf(j * 1.97f + t));
            crownlight(p, .058f * sinf(v * PI), j % 2 ? seal : 0xffedad);
        }
}
static void streetLights(const Game *g, float t) {
    if (!g->p.windows)
        return;
    // Amber and teal step lights sit just above the coarse height grid.
    // One pair of glints walks each block, always in the same direction.
    for (int j = 0; j < ntrails; ++j) {
        const Trail *path = trails + j;
        if (path->area != BLACKROOT)
            continue;
        for (int i = 1; i < path->n; i++) {
            Point a = path->points[i - 1], b = path->points[i];
            if (!streetLit(&g->p, a, b))
                continue;
            float dx = b.x - a.x, dz = b.z - a.z, l = dist(dx, dz);
            int steps = (int)(l * .73f);
            for (int k = 0; k < steps; k++) {
                float u = (k + .5f) / steps;
                float x = a.x + dx * u, z = a.z + dz * u;
                float r = dist(x - eye.x, z - eye.z);
                if (r > 39 || !inView(x, z, 1))
                    continue;
                float shine = .5f + .5f * cosf(2 * PI * (u - .428f * t));
                float y = surface(BLACKROOT, x, z) + .093f;
                float w = (.08f + .045f * shine) / l;
                V p = {x + dz * w, y, z - dx * w}, q = {x - dz * w, y, z + dx * w};
                V start = {x - dx * w * 2, y, z - dz * w * 2},
                  end = {x + dx * w * 2, y, z + dz * w * 2};
                tri(start, p, q, 0xffab2b);
                tri(end, p, q, shine > .75f ? 0xfffda9 : 0xffe772);
                if (shine > .8f)
                    crownlight((V){x, y + .28f * shine, z}, .118f * (shine - .8f) * 5, 0xfff6af);
            }
        }
    }
}
void livingWood(const Game *g) {
    float t = g->poseTime * DT;
    for (int n = 0; n < nelders; n++) {
        const GreatTree *e = elders + n;
        if (e->door < 0 || dist(e->at.x - eye.x, e->at.z - eye.z) > 67)
            continue;
        bool old = e->door == OLD_TREE;
        int bit = old ? 0 : 1 << (e->door - BAKER);
        if (!old && dist(sites[e->door].x - g->p.x, sites[e->door].z - g->p.z) < 24 && inView(sites[e->door].x, sites[e->door].z, 3))
            callFront(FIRST_PARLOR + parlorAt(e->door));
        for (int i = 0; i < 6; i++)
            bay(e, i, true, old ? g->p.secondFire || i < 2 : (g->p.windows & bit) != 0);
        if (g->p.lanterns & bit) {
            const Site *s = sites + e->door;
            V star = {s->x, countryGround(BLACKROOT, s->x, s->z) + 2.9f + .135f * sinf(2 * t),
                      s->z + .325f};
            crownlight(star, .553f, 0xffeb91);
        }
    }
    if (g->page == ROOT_RUN)
        return;
    if (g->p.secondFire)
        lilies(g);
    foxMail(g, t);
    streetLights(g, t);
    float high = countryGround(BLACKROOT, 29, 39);
    for (int i = 0; i < 19; i++) {
        float f = fmodf(.43f * t + .528f * i, 1);
        V drop =
            about((V){29, high, 39}, .61f + .17f * sinf(i), .402f * t + .822f * i, .94f + 5.8f * f);
        taper(drop.x, drop.y, drop.z, .086f * (1 - f), 0, .293f, 4, VEIN);
    }
    // Sample the same small grid around the eye as it crosses a cell.
    // Motes are anchored to the ground, independent of the camera.
    int west = (int)floorf(eye.x * .25f) - 5, south = (int)floorf(eye.z * .25f) - 5;
    for (int i = west; i <= west + 10; i++)
        for (int j = south; j <= south + 10; j++) {
            float k = ((i * 97 + j * 543 + i * j * 7) & 255) * .035f;
            V p = {(i + .5f) * 4 + 1.48f * cosf(k * 11.94f + t * .29f), 0,
                   (j + .5f) * 4 + 1.4f * sinf(.167f * t + k * 8.71f)};
            if (!inView(p.x, p.z, .32f))
                continue;
            float fade = clamp(.21f * (18.84f - dist(eye.x - p.x, eye.z - p.z)), 0, 1);
            if (fade <= 0)
                continue;
            float pulse = .5f + .5f * sinf(k * 5.47f + t * 2.8f);
            p.y = countryGround(BLACKROOT, p.x, p.z) + .37f + fmodf(k, 3.7f) + .167f * sinf(t + k);
            crownlight(p, (.022f + .073f * pulse) * fade, k < 3 ? 0xffed9f : 0x79ffec);
        }
    wick(g);
}
