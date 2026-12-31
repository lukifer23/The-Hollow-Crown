#include "dungeon.h"

// The sheltered face of each building carries the same pair of ring handles
// as the court. North and south are the two ends of the long council table.
enum {
    FLINT = 0x292944,
    ASH = 0x574962,
    GILT = 0xe7a84c,
    WINE = 0x842e43,
    INLAY = 0x399393,
    FROST = 0x94ebdc,
    BEAM = 0x523342,
    OAK = 0xa25a3d
};
enum { NORTH, EAST, SOUTH, WEST };
typedef struct {
    V center;
    int side;
} Face;

static V on(Face f, float t, float h, float d) {
    return (V){f.center.x + (f.side == EAST   ? -d
                             : f.side == WEST ? d
                                              : t),
               f.center.y + h,
               f.center.z + (f.side == NORTH   ? -d
                             : f.side == SOUTH ? d
                                               : t)};
}
static void band(Face f, float t, float h, float off, float w, float rise, float d, Color c) {
    V q = on(f, t, h, off);
    bool along = f.side % 2;
    box3(q.x, q.y, q.z, along ? d : w, rise, along ? w : d, c);
}
// A flat stone reveal. The two halves of the arch grow from separate centers.
static void arch(Face f, float w, float sill, float rise, float point, float relief, Color c) {
    V a = on(f, -w, sill, relief), b = on(f, w, sill, relief);
    V top = on(f, 0, sill + rise + point, relief);
    for (int side = -1; side <= 1; side += 2) {
        V foot = on(f, side * w, sill + rise, relief);
        V shoulder = on(f, side * .73f * w, sill + rise + point * .56f, relief);
        V middle = on(f, 0, sill + rise * .66f, relief);
        tri(foot, shoulder, middle, c);
        tri(shoulder, top, middle, c);
        tri(foot, middle, side > 0 ? b : a, c);
    }
    tri(a, b, on(f, 0, sill + rise * .66f, relief), c);
}
static void hoop(Face f, float t, float h, float d, float r, float thick, int n, Color c) {
    for (int j = 0; j < n; ++j) {
        float u = 2 * PI * j / n, v = 2 * PI * (j + 1) / n;
        quad(on(f, t + r * cosf(u), h + r * sinf(u), d), on(f, t + r * cosf(v), h + r * sinf(v), d),
             on(f, t + (r - thick) * cosf(v), h + (r - thick) * sinf(v), d),
             on(f, t + (r - thick) * cosf(u), h + (r - thick) * sinf(u), d),
             j < n / 2 ? c : shade(c, .77f));
    }
}
static void way(Face f, Color c, bool great, bool inner) {
    float w = great ? 1.96f : 1.19f, h = great ? 4.66f : 2.45f;
    arch(f, w + .53f, 0, h + .2f, 1.38f * w, .035f, FLINT);
    arch(f, w + .38f, 0, h + .15f, 1.29f * w, .057f, 0xad7760);
    arch(f, w + .26f, 0, h + .11f, 1.19f * w, .088f, 0xe0b579);
    arch(f, w + .17f, 0, h, 1.18f * w, .112f, 0x241d33);
    arch(f, w, 0, h, 1.15f * w, .143f, inner ? 0x225564 : 0x833a3c);
    band(f, 0, 0, .179f, .038f, h + .48f * w, .013f, FLINT);
    for (int j = 0; j < 3; j++) {
        band(f, 0, h * (.14f + .36f * j), .184f, w, .114f, .031f, 0x412938);
        band(f, 0, h * (.14f + .36f * j) + .038f, .212f, w, .045f, .018f, c);
    }
    for (int j = -1; j <= 1; j += 2) {
        band(f, j * (w + .27f), 0, .185f, .14f, h, .125f, 0x867083);
        band(f, j * (w + .27f), h - .23f, .189f, .248f, .26f, .153f, c);
        band(f, j * (w + .27f), 0, .16f, .233f, .47f, .162f, 0x4e445f);
        hoop(f, .33f * j, 1.43f, .25f, .215f, .063f, 12, c);
    }
    hoop(f, 0, h + .24f * w, .218f, w * .34f, .126f, 16, c);
    if (inner)
        for (int j = -1; j <= 1; j++)
            band(f, j * .151f, h + .037f, .24f, .04f, j ? .35f : .5f, .04f, c);
}
#if defined(__APPLE__)
static void watchGlass(Face f,float width,float height,float relief,Color light) {
    V sill=on(f,0,.64f,relief);
    dfInteriorWindow(sill.x,sill.y,sill.z,(f.side==WEST)-(f.side==EAST),
                     (f.side==SOUTH)-(f.side==NORTH),width,height,1,light);
}
#endif
static void lancet(Face f, float w, float h, Color light) {
#if defined(__APPLE__)
    watchGlass(f,w,h-.37f,.197f,light);
#endif
    arch(f, w + .32f, .27f, h, 1.8f * w, .03f, 0x302843);
    arch(f, w + .2f, .46f, h - .22f, 1.59f * w, .064f, 0xa77354);
    arch(f, w + .12f, .51f, h - .26f, 1.51f * w, .098f, 0x28203f);
    arch(f, w, .64f, h - .37f, 1.39f * w, .13f, light);
    for (int j = -1; j <= 1; j += 2) {
        Face small = {on(f, j * w * .49f, .52f, .147f), f.side};
        arch(small, w * .373f, .12f, .65f * h, .79f * w, .03f, shade(light, .69f));
        arch(small, w * .29f, .12f, .61f * h, .65f * w, .046f, light == FROST ? 0xe4fff1 : PEARL);
    }
    band(f, 0, .63f, .233f, .039f, h - .31f, .035f, FLINT);
    band(f, 0, .3f * h + .38f, .21f, w, .079f, .027f, ASH);
    band(f, 0, .4f, .163f, w + .31f, .17f, .11f, 0xc98f69);
    hoop(f, 0, h + .48f * w, .24f, w * .44f, .09f, 12, ASH);
}
// The sun doors and leaded lights in the instrument rooms are by the
// same masons as the four buildings in the courtyard above.
void skyDoor(int id, bool inner) {
    const Site *s = sites + id;
    const Place p = places[s->area];
    int side = fabsf(s->x) > p.width - 1 ? (s->x > 0 ? EAST : WEST) : (s->z > 0 ? NORTH : SOUTH);
    float x = side % 2 ? copysignf(p.width, s->x) : s->x;
    float z = side % 2 ? s->z : copysignf(p.depth, s->z);
    way((Face){{x, surface(s->area, x, z), z}, side}, s->color, false, inner);
}
void skySlot(int side, float x, float y, float z, Color light) {
    // At the far end of a 36 m hall the D16 buffer merges the thin
    // overlapping panes used in the smaller buildings. Give the Vault
    // its own deeper reveals and recess the leading into the glass.
    Face f = {{x, y, z}, side};
    arch(f, 1.18f, .27f, 3.78f, 1.548f, .086f, 0x302843);
    arch(f, 1.06f, .46f, 3.56f, 1.368f, .173f, 0xa77354);
    arch(f, .98f, .51f, 3.52f, 1.299f, .257f, 0x28203f);
    arch(f, .86f, .64f, 3.41f, 1.195f, .346f, light);
#if defined(__APPLE__)
    watchGlass(f,.86f,3.41f,.515f,light);
#endif
    for (int k = -1; k <= 1; k += 2) {
        Face pane = {on(f, k * .421f, .52f, .346f), side};
        arch(pane, .321f, .12f, 2.457f, .679f, .084f, shade(light, .69f));
        arch(pane, .249f, .12f, 2.306f, .559f, .167f, light == FROST ? 0xe4fff1 : PEARL);
    }
    band(f, 0, .63f, .511f, .041f, 3.47f, .094f, FLINT);
    band(f, 0, 1.514f, .548f, .86f, .079f, .053f, ASH);
    band(f, 0, .4f, .291f, 1.17f, .17f, .306f, 0xc98f69);
    hoop(f, 0, 4.193f, .47f, .378f, .09f, 12, ASH);
}
static void keepWalls(int a) {
    Place room = places[a];
    float w = room.width, d = room.depth;
    bool hall = a == GREAT_HALL;
    float height = hall ? 14 : a == WATCH_MESS ? 6.6f : 7.9f;
    Color stone = hall ? 0x77728a : a == SCRIPTORIUM ? 0x4c6973 : 0x805968;
    for (int side = 0; side < 4; side++) {
        Face f = {{side == EAST   ? w
                   : side == WEST ? -w
                                  : 0,
                   0,
                   side == NORTH   ? d
                   : side == SOUTH ? -d
                                   : 0},
                  side};
        float span = side % 2 ? d : w;
        band(f, 0, -1, -.36f, span, 1 + height, .36f, stone);
        band(f, 0, 0, -.04f, span, 1.16f, .069f, ASH);
        band(f, 0, height - .68f, .18f, span, .61f, .38f, FLINT);
        band(f, 0, height - .78f, .168f, span, .124f, .389f, GILT);
        if (hall) {
            for (int j = -3; j <= 3; j++) {
                if (j == 0 || (side == NORTH && (j == -1 || j == -2)))
                    continue;
                float pos = j * (side % 2 ? 3.66f : 2.49f);
                Face sub = {on(f, pos, 2.05f, 0), side};
                lancet(sub, side % 2 ? 1.01f : .839f, 6.11f, (side + j) % 3 ? FROST : 0xffbd60);
                if (side % 2 == 1) {
                    band(f, pos, 1.26f, .166f, 1.27f, 1.27f, .188f, 0x463858);
                    band(f, pos, 2.13f, .289f, 1.37f, .15f, .17f, GILT);
                }
            }
            if (side == WEST)
                way(f, GILT, true, false);
            if (side == NORTH)
                way((Face){on(f, -3.7f, 0, 0), side}, FROST, false, true);
        } else {
            if ((side == SOUTH && a != SHIELD_FORGE) || (side == NORTH && a == SHIELD_FORGE))
                way(f, GILT, false, false);
            if ((side == EAST && (a == SCRIPTORIUM || a == WATCH_MESS)) ||
                (side == WEST && a == SCRIPTORIUM))
                way(f, side == EAST && a == SCRIPTORIUM ? SUNLIT : FROST, false, true);
            if (side % 2 == 0)
                for (int j = -1; j <= 1; j += 2) {
                    Face sub = {on(f, j * span * .662f, 1.44f, 0), side};
                    lancet(sub, .7f, 2.36f, a == SCRIPTORIUM ? FROST : 0xffb762);
                }
        }
    }
    box3(0, height, 0, w, .72f, d, 0x463454);
    for (int k = -2; k <= 2; k++) {
        float z = k * .418f * d;
        box3(0, height - .51f, z, w, .52f, .186f, BEAM);
        for (int j = -1; j <= 1; j += 2)
            limb((V){j * (w - .18f), height - 2.96f, z}, (V){j * (w - 2.9f), height - .286f, z},
                 .23f, .21f, 5, 0x784347);
    }
}

static void floorBand(int a, float x, float z, float w, float d, float lift, Color color) {
    float l = surface(a, x - w, z) + lift, r = surface(a, x + w, z) + lift;
    quad((V){x - w, l, z - d}, (V){x + w, r, z - d}, (V){x + w, r, z + d}, (V){x - w, l, z + d},
         color);
}
static void facingTiles(int a, float left, float right, int n, int m) {
    float depth = places[a].depth;
    float half = (right - left) / (2 * n), row = depth / m;
    bool wood = a == SCRIPTORIUM || a == WATCH_MESS;
    for (int i = 0; i < n; i++) {
        float x = left + half * (i * 2 + 1);
        for (int j = 0; j < m; j++) {
            float z = -depth + row * (j * 2 + 1);
            float gleam = (j * 3 + i * 17 + j * i * 7 + i * i) % 13 * .011f + .79f;
            if (j == 0 || j == m - 1)
                gleam *= .7f;
            float halo = clamp(1 - .2f * fabsf(z), 0, 1);
            Color c = a == GREAT_HALL     ? (right < 3 ? 0x877a87 : 0xcc9366)
                      : a == SHIELD_FORGE ? 0x725462
                      : a == WATCH_MESS   ? 0x996045
                                          : 0x815749;
            floorBand(a, x, z, half - .012f, row - .015f, 0, shade(c, gleam + .25f * halo));
            if (!wood && (i + j) % 3 == 0)
                floorBand(a, x, z, .054f, .052f, .013f, GILT);
        }
    }
}
static void mosaic(int a) {
    float w = places[a].width, d = places[a].depth;
    if (a == GREAT_HALL) {
        const float edges[] = {-8.5f, 1.6f, 4.6f, 8.5f};
        for (int n = 0; n < 3; n++) {
            float x = (edges[n] + edges[n + 1]) * .5f, span = (edges[n + 1] - edges[n]) * .5f;
            floorBand(a, x, 0, span, d, -.02f, FLINT);
            facingTiles(a, edges[n], edges[n + 1], n == 0 ? 7 : n == 1 ? 9 : 3, 16);
            floorBand(a, x, 0, span, 1.85f, .024f, WINE);
            floorBand(a, x, 0, span, 1.32f, .03f, 0x9f3943);
            for (int h = -1; h <= 1; h += 2) {
                floorBand(a, x, h * 1.61f, span, .071f, .04f, GILT);
                floorBand(a, x, h * 1.32f, span, .024f, .04f, 0xffd975);
            }
        }
        for (int i = 0; i <= 9; i++)
            floorBand(a, 1.61f + i * .33f, 0, .031f, d, .047f, 0xe2af67);
        for (int j = -1; j <= 1; j += 2) {
            for (int k = 0; k < 17; k++) {
                float x = k * .89f - 7.5f;
                floorBand(a, x, j * 1.468f, .066f, .047f, .055f, 0xf8dda6);
            }
        }
        for (int k = 0; k < 4; k++) {
            float x = -1.98f + k * .88f;
            dais(x, .04f, 0, .29f, .06f, 8, BRONZE);
        }
    } else {
        floorBand(a, 0, 0, w, d, -.022f, BEAM);
        facingTiles(a, -w, w, a == SHIELD_FORGE ? 9 : 22, a == SHIELD_FORGE ? 8 : 3);
        if (a == SHIELD_FORGE) {
            for (int j = -1; j <= 1; j += 2)
                floorBand(a, 0, .93f * j, 5, .074f, .021f, 0xeca262);
        } else {
            floorBand(a, 0, 0, w, 1.29f, .013f, a == WATCH_MESS ? WINE : 0x225363);
            for (int j = -1; j <= 1; j += 2) {
                floorBand(a, 0, j * 1.15f, w, .054f, .023f, 0xd29a68);
                floorBand(a, 0, j * .92f, w, .034f, .023f, 0xc5734b);
            }
        }
    }
}
static void hangingLamp(float x, float z, float h, Color c) {
    // Jewel-like oil lamp, with a long point below the light.
#if defined(__APPLE__)
    dfInteriorFixture(x,h-.21f,z,h+3.22f,c,1.13f,.91f);
#endif
    taper(x, h - 1.1f, z, .017f, .31f, .65f, 5, BRONZE);
    taper(x, h - .48f, z, .33f, .24f, .84f, 5, c);
    taper(x, h + .36f, z, .41f, .039f, .54f, 5, 0xae6b34);
    for (int j = -1; j <= 1; j += 2) {
        limb((V){x + .3f * j, h - .53f, z}, (V){x + .23f * j, h + .45f, z}, .042f, .026f, 5,
             0x463047);
        limb((V){x, h - .53f, z + .3f * j}, (V){x, h + .45f, z + .23f * j}, .042f, .026f, 5,
             0x463047);
    }
}
static void pew(float x, float z, int side, bool small) {
    float h = small ? .82f : 1.57f;
    for (int u = -1; u <= 1; u += 2)
        for (int v = -1; v <= 1; v += 2) {
            float height = (u == side ? h : .36f);
            box3(x + .35f * u, 0, z + .34f * v, .049f, height + .16f, .055f, BEAM);
            if (u == side)
                taper(x + .35f * u, h + .14f, z + .34f * v, .098f, .008f, .21f, 5, GILT);
        }
    box3(x, .448f, z, .419f, .113f, .41f, OAK);
    box3(x, .556f, z, .366f, .106f, .376f, small ? 0xb79659 : 0x227d82);
    box3(x + .35f * side, .62f, z, .071f, h - .49f, .34f, small ? 0x864434 : 0x683a3d);
    box3(x + .35f * side, h + .025f, z, .085f, .119f, .41f, GILT);
}
static void council(void) {
    Face sun = {{8.5f, 0, 0}, EAST};
    arch(sun, 3.39f, 1.3f, 6.45f, 4.91f, .073f, FLINT);
    arch(sun, 3.18f, 1.41f, 6.43f, 4.69f, .118f, 0xb48d79);
    arch(sun, 2.94f, 1.56f, 6.09f, 4.48f, .152f, 0x182443);
    for (int j = 0; j < 24; j++) {
        float a = PI * j / 12;
        float extent = j % 2 == 0 ? 3.15f : 2.72f;
        if (fabsf(cosf(a)) > .81f)
            extent = 2.96f;
        tri(on(sun, 2.21f * cosf(a - .091f), 6.81f + 2.21f * sinf(a - .091f), .23f),
            on(sun, extent * cosf(a), 6.81f + extent * sinf(a), .24f),
            on(sun, 2.21f * cosf(a + .091f), 6.81f + 2.21f * sinf(a + .091f), .23f),
            j % 2 ? COPPER : GILT);
    }
    hoop(sun, 0, 6.81f, .31f, 2.43f, .22f, 32, SUNLIT);
    hoop(sun, 0, 6.81f, .34f, 2.23f, .37f, 32, 0xc86637);
    hoop(sun, 0, 6.81f, .37f, 1.86f, .09f, 32, PEARL);
    hoop(sun, 0, 6.81f, .41f, 1.62f, .12f, 32, INLAY);
    // Two sides of a broken imperial seal. They slide apart after the vote.
    for (int j = -1; j <= 1; j += 2) {
        for (int k = -1; k <= 1; k += 2) {
            float x = k == 1 ? 6.92f : -6.97f, rise = surface(GREAT_HALL, x, 0);
            float z = j * 9.81f;
            taper(x, rise, z, .82f, .64f, .72f, 8, 0x43435a);
            taper(x, rise + .71f, z, .6f, .49f, 10.63f - rise, 8, 0x928093);
            for (int i = 0; i < 3; ++i)
                taper(x, rise + 1 + i * .23f, z, .66f, .67f, .11f, 8, i == 1 ? BRONZE : GILT);
            taper(x, 11.34f, z, .52f, 1.23f, 1.29f, 8, 0xb28c72);
        }
        float z = 5.91f * j;
        // A long table with five places. A visitor's chair stands by the mat.
        box3(.51f, .93f, z, .66f, .18f, 2.63f, OAK);
        box3(.52f, 1.118f, z, .51f, .011f, 2.36f, 0x49374d);
        for (int k = -1; k <= 1; k += 2) {
            box3(.49f, 0, z + k * 1.84f, .42f, .94f, .14f, BEAM);
            box3(.49f, .04f, z + k * 1.84f, .61f, .13f, .29f, BRONZE);
        }
        int n = j > 0 ? 3 : 2;
        for (int k = 0; k < n; ++k) {
            float seat = z + (k - (n - 1) * .5f) * 1.68f;
            pew(-.92f, seat, -1, false);
            dais(.35f, 1.14f, seat, .307f, .073f, 10, GILT);
            taper(.74f, 1.13f, seat + .32f, .053f, .089f, .24f, 6, 0xffe198);
        }
        box3(7.99f, 1.38f, j * 2.39f, .55f, 3.34f, .37f, 0x78445a);
        hangingLamp(7.26f, j * 2.27f, 3.93f, 0xffde7c);
        for (int k = -1; k <= 1; k += 2) {
            limb((V){k * 3.25f, 14, j * 5.87f}, (V){k * 3.25f, 6.36f, j * 5.87f}, .037f, .037f, 4,
                 GILT);
            hangingLamp(k * 3.25f, j * 5.87f, 5.56f, k == 1 ? PEARL : FROST);
        }
    }
    pew(-4.68f, 1.93f, -1, true);
}

static void writingHouse(void) {
    // A double screw press. The last sheet lies under the carriage.
    box3(0, 0, 3.9f, 2.14f, .31f, .85f, BEAM);
    box3(0, .28f, 3.94f, 1.88f, .83f, .69f, 0x814439);
    box3(0, 1.12f, 3.93f, 1.94f, .14f, .96f, 0xb47444);
    for (int j = -1; j <= 1; j += 2) {
        float x = 1.63f * j;
        box3(x, .29f, 3.57f, .19f, 3.97f, .33f, BEAM);
        taper(x * .69f, 1.72f, 3.53f, .108f, .108f, 3.16f, 7, 0x4e3855);
        for (int i = 0; i < 9; i++)
            taper(x * .69f, 2.1f + i * .32f, 3.53f, .152f, .13f, .123f, 7, 0xba7e45);
        taper(x * .69f, 4.63f, 3.53f, .74f, .76f, .16f, 9, GILT);
        for (int k = -1; k <= 1; k += 2) {
            float xx = 4.54f * j, z = 4.52f * k;
            box3(xx, 0, z, 1.97f, 4.82f, .28f, 0x322138);
            for (int row = 0; row <= 5; row++) {
                float y = row * .754f + .14f;
                box3(xx, y, z, 2.03f, .12f, .41f, OAK);
                for (int book = 0; book < 14; book++) {
                    Color cloth[] = {0x94424a, 0xdd8b48, 0x473d58, 0x3b827b, 0x604869, 0xcaa76d};
                    float at = xx - 1.81f + .27f * book;
                    int seed = book * 3 + book * row + row * 11 + (int)xx + 45;
                    float h = .41f + (seed % 4) * .055f;
                    Color tone = cloth[seed % COUNT(cloth)];
                    float t = z - .328f * k;
                    // Only the binding and the head see the light.
                    quad((V){at - .11f, y + .121f, t}, (V){at + .11f, y + .121f, t},
                         (V){at + .11f, y + h + .121f, t}, (V){at - .11f, y + h + .121f, t}, tone);
                    if (seed % 3 != 0) {
                        float top = y + h - .03f;
                        t -= .017f * k;
                        quad((V){at - .11f, top, t}, (V){at + .11f, top, t},
                             (V){at + .11f, top + .061f, t}, (V){at - .11f, top + .061f, t}, GILT);
                    }
                }
            }
            for (int t = -1; t <= 1; t += 2)
                box3(xx + 2 * t, 0, z, .109f, 4.89f, .399f, BEAM);
        }
        limb((V){2.5f * j, 7.88f, .74f}, (V){2.5f * j, 4.41f, .74f}, .034f, .034f, 4, GILT);
        hangingLamp(2.5f * j, .74f, 3.74f, 0xffdc84);
    }
    box3(0, 3.89f, 3.53f, 2.09f, .38f, .39f, OAK);
    box3(0, 3.95f, 3.13f, 2.15f, .098f, .047f, GILT);
    arch((Face){{0, 0, 4.79f}, NORTH}, 1.74f, 0, 4.83f, 1.85f, .154f, FLINT);
    wheel((V){0, 5.41f, 4.58f}, .91f, .133f, 13, GILT);
    rune(RUNE_STAR, (V){0, 5.41f, 4.51f}, .724f, true, MOONLIT);
}
static void smithy(void) {
    Face hearth = {{0, 0, -5}, SOUTH};
    band(hearth, 0, 0, .26f, 2.09f, 3.83f, .42f, 0x32263d);
    band(hearth, 0, 3.81f, .17f, 1.2f, 4.19f, .32f, BEAM);
    arch(hearth, 1.62f, .34f, 1.96f, 1.22f, .736f, 0xb55338);
    arch(hearth, 1.41f, .48f, 1.74f, .91f, .776f, 0xff9328);
    arch(hearth, 1.13f, .49f, .94f, 1.12f, .82f, 0xffdd59);
    band(hearth, 0, 0, 1, 1.91f, .72f, .36f, 0x473046);
    for (int i = -3; i <= 3; ++i)
        band(hearth, i * .326f, .69f, .97f, .043f, .73f, .08f, 0x51313a);
    for (int k = -1; k <= 1; k += 2) {
        Face f = {{k * 6, 0, 0}, k == 1 ? EAST : WEST};
        band(f, 0, 0, .09f, 4.89f, 3.68f, .132f, 0x34253d);
        band(f, 0, .96f, .16f, 4.88f, .17f, .18f, OAK);
        band(f, 0, 3.53f, .16f, 4.88f, .27f, .21f, OAK);
        for (int j = -2; j <= 2; ++j) {
            float z = j * 1.82f;
            // A row of hanging kite shields between the copper-shod pikes.
            for (int v = -1; v <= 1; v += 2) {
                Color steel = j % 2 ? 0x919ab4 : 0xab7758;
                V a = on(f, z + v * .71f, 2.94f, .41f), b = on(f, z + v * .6f, 1.94f, .49f);
                V crown = on(f, z, 3.35f, .55f), tip = on(f, z, .97f, .54f);
                tri(a, crown, tip, v == k ? steel : shade(steel, .64f));
                tri(a, b, tip, shade(steel, .59f));
                limb(b, tip, .054f, .023f, 4, GILT);
            }
            hoop(f, z, 2.43f, .69f, .33f, .084f, 12, GILT);
            if (j < 2) {
                limb(on(f, z + .91f, 0, .41f), on(f, z + .91f, 3.98f, .41f), .046f, .054f, 5, OAK);
                limb(on(f, z + .91f, 3.98f, .41f), on(f, z + .91f, 4.78f, .41f), .17f, 0, 4,
                     0x94b3be);
            }
        }
        box3(1.55f * k, .46f, -4.15f, .19f, 2.21f, .21f, 0x824541);
        limb((V){1.55f * k, 2.46f, -4.15f}, (V){1.14f * k, 1.48f, -3.56f}, .116f, .125f, 5, GILT);
    }
    limb((V){-1.28f, 1.46f, -3.56f}, (V){1.28f, 1.46f, -3.56f}, .146f, .146f, 7, 0x6a3844);
    box3(0, 5.58f, .27f, 6, .38f, .37f, 0x44293a);
}

static void mess(void) {
    for (int i = 0; i < 6; i++) {
        float x = (i - 2.5f) * 1.97f;
        for (int v = 0; v <= 1; v++) {
            float y = .39f + v * 1.21f;
            box3(x, y, 3.45f, .87f, .11f, .99f, BEAM);
            box3(x, y + .118f, 3.45f, .78f, .14f, .94f, 0xce9963);
            Color blanket = (v + i) % 3 == 0 ? 0x3a8387 : i % 2 ? 0xa44236 : 0x525576;
            box3(x + .08f, y + .17f, 3.19f, .675f, .168f, .64f, blanket);
            box3(x + .08f, y + .343f, 2.83f, .686f, .013f, .079f, 0xf9bb79);
            box3(x - .18f, y + .25f, 4.02f, .37f, .195f, .25f, 0xe0b284);
        }
        for (int v = -1; v <= 1; v += 2)
            box3(x + .847f * v, 0, 2.53f, .065f, 2.36f, .07f, OAK);
    }
    for (int j = -1; j <= 1; j += 2) {
        float x = 3.61f + j * .178f;
        box3(x, .03f, 2.4f, .115f, .132f, .235f, 0x4d2f3a);
        taper(x, .12f, 2.48f, .139f, .16f, .17f, 7, 0x834039);
        taper(x, .29f, 2.48f, .151f, .153f, .073f, 7, j > 0 ? 0xeca453 : 0x3ba796);
    }
    // The youngest guest kept a corner of this blanket in one boot.
    tri((V){3.75f, .351f, 2.47f}, (V){3.89f, .376f, 2.49f}, (V){3.98f, .12f, 2.14f}, 0xffd376);
    Face f = {{-6.7f, 0, -.18f}, WEST};
    arch(f, 1.76f, 0, 2.98f, 1.27f, .42f, 0x35243c);
    arch(f, 1.42f, 0, 1.44f, 1.31f, .56f, 0x973c35);
    arch(f, .97f, 0, .78f, 1.51f, .71f, 0xff973d);
    taper(-5.92f, .16f, -.18f, .74f, .47f, .84f, 11, 0x373254);
    taper(-5.92f, 1, -.18f, .54f, .54f, .04f, 11, GILT);
    // The kitchen left out the best crockery.
    box3(-3.89f, .79f, -1.74f, 1.57f, .16f, .867f, OAK);
    for (int i = -1; i <= 1; i += 2) {
        box3(-3.89f + i * 1.28f, 0, -1.74f, .094f, .79f, .71f, BEAM);
        for (int j = -1; j <= 1; j++) {
            float x = -3.89f + j * .941f, z = -1.74f + i * .436f;
            taper(x, .96f, z, .137f, .324f, .215f, 10, 0xca733e);
            taper(x, 1.17f, z, .32f, .324f, .041f, 10, 0xf9d382);
            taper(x, 1.212f, z, .261f, .261f, .011f, 10, 0x803f29);
            limb((V){x, 1.231f, z}, (V){x + .36f, 1.354f, z + .057f}, .039f, .024f, 5, 0xe19f52);
        }
    }
    box3(3.93f, .013f, -3.84f, 2.21f, .48f, .52f, BEAM);
    for (int i = 0; i < 5; i++) {
        float x = 2.52f + i * .736f;
        box3(x, 1.973f, -4.33f, .301f, .18f, .121f, BRONZE);
        taper(x, 1.04f, -4.17f, .334f, .19f, .99f, 6, i % 2 ? 0x2c7c80 : 0x635170);
        taper(x, 1.881f, -4.17f, .347f, .17f, .307f, 6, 0xb68553);
    }
    hangingLamp(0, .6f, 4.11f, 0xffde85);
    taper(0, 4.96f, .6f, .024f, .026f, 1.67f, 4, GILT);
}
void watchStone(int a) {
    mosaic(a);
    keepWalls(a);
    switch (a) {
    case GREAT_HALL:
        council();
        break;
    case SHIELD_FORGE:
        smithy();
        break;
    case WATCH_MESS:
        mess();
        break;
    case SCRIPTORIUM:
        writingHouse();
        break;
    }
}
