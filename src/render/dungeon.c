#include "dungeon.h"

// Circular stonework in the floor or wall. Static arches and machinery
// use identical radii so that an unlit socket can accept a glowing ring.
static V polar(V p, float angle, float r, bool upright) {
    float s = sinf(angle) * r, c = cosf(angle) * r;
    return (V){p.x + s, p.y + (upright ? c : 0), p.z + (upright ? 0 : c)};
}
static void band(V p, float r, float w, int n, Color c, bool upright) {
    for (int i = 0; i < n; i++) {
        float a = i * 2 * PI / n, b = (i + 1) * 2 * PI / n;
        quad(polar(p, a, r, upright), polar(p, b, r, upright), polar(p, b, r - w, upright),
             polar(p, a, r - w, upright), i % 2 ? shade(c, .88) : c);
    }
}
void wheel(V p, float r, float w, int n, Color c) {
    band(p, r, w, n, c, true);
}
void dais(float x, float y, float z, float r, float w, int n, Color c) {
    band((V){x, y, z}, r, w, n, c, false);
}
void plaque(float x, float y, float z, float r, Color c) {
    limb((V){x, y, z + .115f}, (V){x, y, z}, r, r, 12, c);
}
void rune(int kind, V p, float r, bool up, Color c) {
    if (kind == RUNE_MOON) {
        for (int i = 0; i < 13; i++) {
            float a = i * PI / 8 + PI * .21f, b = a + PI / 8;
            V q = p;
            q.x += r * .379f;
            float u = (i / 13.f) * PI * 1.216f + PI * .392f, v = u + PI * 1.216f / 13;
            quad(polar(p, a, r, up), polar(p, b, r, up), polar(q, v, r * .843f, up),
                 polar(q, u, r * .843f, up), c);
        }
        return;
    }
    if (kind == RUNE_FOG) {
        band(p, r * .6f, .14f * r, 6, c, up);
        return;
    }
    int n = kind == RUNE_SUN ? 8 : 5;
    for (int i = 0; i < n * 2; i++) {
        float a = i * PI / n, b = (i + 1) * PI / n, k = kind == RUNE_SUN ? .623f : .44f;
        tri(p, polar(p, a, r * (i % 2 ? k : 1), up), polar(p, b, r * (i % 2 ? 1 : k), up), c);
    }
}

static void tile(float x, float z, float w, float d, float h, Color c) {
    quad((V){x - w, h, z - d}, (V){x + w, h, z - d}, (V){x + w, h, z + d}, (V){x - w, h, z + d}, c);
}
static void floorTiles(int area) {
    Place p = places[area];
    bool water = area == RILL;
    Color c = water ? 0x315967 : area == ARCHIVE ? 0x775063 : 0x454665;
#if defined(__APPLE__)
    int waterStart = nv;
#endif
    box3(0, -1.82, 0, p.width, water ? 1.74 : 1.79, p.depth, water ? 0x18677a : BASALT);
#if defined(__APPLE__)
    if (water) appleWaterLevel(waterStart, -.08f);
#endif
    for (int z = -p.depth; z < p.depth; z += 2) {
        float a = z, b = z + 2;
        if (water && b > -7.5 && a < 7.5) {
            if (a < -7.5)
                b = -7.5;
            else if (b > 7.5)
                a = 7.5;
            else
                continue;
        }
        for (int x = -p.width; x < p.width; x += 2) {
            float k = ((x * x + z * z + x * 13 + z * 31 + 1200) % 13) * .018f + .855f;
            k *= .71f + .29f * clamp((p.width - fabsf(x + 1.f)) * .241f, 0, 1);
            tile(x + 1, (a + b) / 2, .986, (b - a) / 2 - .017, 0, shade(c, k));
#if defined(__APPLE__)
            dfInteriorJoint(x+1,(a+b)*.5f,.986f,(b-a)*.5f-.017f,shade(c,k));
#endif
        }
    }
    if (water) {
        for (int j = -1; j <= 1; j += 2) {
            box3(j * 4.512, .013, 0, .052, .12, 7.5, COPPER);
            box3(j * 7.251, -.05, 0, 2.685, .021, 7.5, 0x137080);
            for (int i = 0; i < 45; i++)
                tile(j * (4.692f + fmodf(i * 2.119f, 4.94f)), (i % 18) * .80f - 6.8f,
                     .16f + .08f * (i % 5), .039f, -.011f, i % 3 ? 0x208895 : 0x71e5d9);
        }
    } else {
        for (int j = -1; j <= 1; j += 2)
            for (int i = 0; i < 2; i++)
                tile(j * (1.734f + i * .208f), 0, i ? .039f : .078f, p.depth, .01f,
                     i ? COPPER : BRONZE);
        for (int k = -p.depth + 1; k <= p.depth; k += 2)
            for (int j = -1; j <= 1; j += 2) {
                float x = j * 1.431f;
                quad((V){x - .157f, .019, k}, (V){x, .019, k + .313f}, (V){x + .157f, .019, k},
                     (V){x, .019, k - .31f}, k % 3 ? BRONZE : COPPER);
            }
        if (area == HUSH) {
            dais(0, .023, 0, 5.67, .25, 32, BRONZE);
            dais(0, .027, 0, 5.28, .088, 32, SUNLIT);
            for (int i = 0; i < 24; i++) {
                float a = PI * i / 12;
                V u = polar((V){0, .017, 0}, a, 5.041f, false);
                V v = polar((V){0, .017, 0}, a, 4.33f, false);
                limb(u, v, .086, .009, 4, i % 3 ? BRONZE : SUNLIT);
            }
            for (int j = -1; j <= 1; j += 2)
                tile(0, j * 1.222f, p.width, .071, .019, COPPER);
        }
    }
}
static void column(float x, float z, float r, Color color) {
    taper(x, .015, z, r, r, .42, 8, BASALT);
    taper(x, .431, z, r, r * .696, .38, 8, SLAB);
#if defined(__APPLE__)
    dfInteriorPier(x,z,r);
#else
    taper(x, .81, z, r * .696, r * .628, 6.36, 8, SLATE);
#endif
    taper(x, 7.15, z, r * .716, r * 1.58, .714, 8, SLAB);
    taper(x, 7.86, z, r * 1.54, r * 1.72, .286, 8, BASALT);
    for (int i = 0; i < 2; i++) {
        float y = i ? 6.74f : .889f;
        taper(x, y, z, r * .84, r * .84, .322, 8, BRONZE);
        taper(x, y + .102, z, r * .863, r * .863, .103, 8, color);
    }
    for (int j = -1; j <= 1; j += 2)
        box3(x, 1.67, z + j * r * .663, .028, 4.21, .027, color);
}
static void door(float x, float z, bool side, Color c) {
    // A pointed arch with a projecting keystone. Local u runs along the wall.
    float nx = side ? (x > 0 ? -1 : 1) : 0, nz = side ? 0 : (z > 0 ? -1 : 1);
#define P(u, y, w) (V){x + nz * (u) + nx * (w), y, z - nx * (u) + nz * (w)}
    quad(P(-1.94, 0, .065), P(1.94, 0, .065), P(1.94, 3.84, .065), P(-1.94, 3.84, .065), 0x121428);
    tri(P(-1.93, 3.84, .065), P(1.93, 3.84, .065), P(0, 5.85, .065), 0x17132b);
    for (int j = -1; j <= 1; j += 2) {
        limb(P(1.92 * j, 0, .21), P(1.92 * j, 3.87, .21), .357, .354, 6, SLAB);
        limb(P(1.92 * j, 3.87, .21), P(0, 5.871, .21), .357, .354, 6, SLAB);
        limb(P(1.62 * j, 0, .344), P(1.62 * j, 3.761, .344), .087, .087, 5, c);
        limb(P(1.62 * j, 3.761, .344), P(0, 5.417, .344), .087, .086, 5, c);
        limb(P(1.92 * j, 3.53, .21), P(1.92 * j, 3.849, .21), .453, .454, 6, BRONZE);
        for (int i = 0; i < 2; i++) {
            float w = .472f + .468f * i;
            limb(P(w * j, 0, .126), P(w * j, 2.567, .126), .041, .005, 4, shade(c, .43));
        }
    }
    limb(P(0, 4.168, .435), P(0, 4.804, .435), .01, .374, 5, c);
    limb(P(0, 4.804, .435), P(0, 5.343, .435), .374, .01, 5, c);
    for (int i = 0; i < 3; i++)
        quad(P(-1.53, .026, .38 + i * .391), P(1.53, .026, .38 + i * .391),
             P(1.53, .026, .492 + i * .391), P(-1.53, .026, .492 + i * .391), i == 0 ? c : BRONZE);
#undef P
}
static void hall(int a) {
    int w = places[a].width, d = places[a].depth;
    Color shadow = a == RILL ? 0x143346 : a == ARCHIVE ? 0x42253c : 0x222341;
    box3(0, 9.72, 0, w, .26, d, 0x16172d);
    for (int j = -1; j <= 1; j += 2) {
        box3(j * (w + .25f), -.18, 0, .254, 10, d, shadow);
        box3(0, -.18, j * (d + .25f), w, 10, .254, shadow);
        for (int k = 0; k < 3; k++) {
            float y = k == 0 ? 0 : k == 1 ? 5.36f : 7.88f;
            box3(j * (w - .036f), y, 0, .089, .354, d, SLATE);
            box3(0, y, j * (d - .036f), w, .354, .089, SLATE);
        }
        for (int i = -3; i <= 3; i++) {
            if (a == HUSH && !i)
                continue;
            float z = i * 4.28f;
            box3(j * (w - .159f), 0, z, .227, 9.88, .342, shade(SLATE, .76));
            for (int k = 0; k < 2; k++) {
                float y = k ? 5.279f : .38f;
                box3(j * (w - .211f), y, z, .381, .326, .491, SLATE);
                box3(j * (w - .223f), y + .204, z, .407, .091, .497, COPPER);
            }
            Color c = a == ARCHIVE ? SUNLIT : a == RILL ? MOONLIT : i % 2 ? 0x8ec5ff : 0xf7b757;
            box3(j * (w - .431f), 1.68, z, .036, 2.543, .072, shade(c, .84));
#if defined(__APPLE__)
            dfInteriorSconce(j*(w-.44f),2.41f,z,j,c);
#else
            limb((V){j * (w - .44f), 2.41, z}, (V){j * (w - .44f), 3.016, z}, .184, .03, 5, c);
#endif
        }
        for (int k = -1; k <= 1; k += 2) {
            if (a == HUSH || a == VAULT) {
                float x = j * (a == HUSH ? 6.48f : 6.f), z = k * (a == HUSH ? 7.682f : 5.f);
                column(x, z, a == HUSH ? .881f : .74f, j > 0 ? SUNLIT : MOONLIT);
                limb((V){x, 7.62, z}, (V){0, 9.684, z}, .37, .42, 5, SLATE);
            }
            for (int i = 0; i < 2; ++i) {
                float x = k * w * (i ? .817f : .509f);
                box3(x, 0, j * (d - .132f), .31, 8.31, .153, SLATE);
                box3(x, 1.27, j * (d - .269f), .037, 3.579, .039, BRONZE);
            }
        }
    }
    door(0, -d, false, SUNLIT);
    if (a == HUSH) {
        door(0, d, false, PEARL);
        door(-w, 0, true, MOONLIT);
        door(w, 0, true, SUNLIT);
    }
}
static void well(void) {
    taper(0, 0, 0, 3.45, 3.35, .361, 18, SLAB);
    taper(0, .361, 0, 3.16, 3.01, .86, 18, SLATE);
    taper(0, .751, 0, 3.17, 3.17, .113, 18, COPPER);
    taper(0, 1.221, 0, 3.19, 3.23, .198, 18, BRONZE);
    taper(0, 1.419, 0, 2.96, 2.96, .013, 18, 0x193554);
    for (int j = -1; j <= 1; j += 2) {
        // Blue and amber tines converge on an empty socket.
        limb((V){j * 2.943f, 1.34, 0}, (V){j * 2.941f, 5.232, 0}, .352, .232, 8, SLAB);
        limb((V){j * 2.941f, 5.232, 0}, (V){0, 8.27, 0}, .231, .118, 8, COPPER);
        taper(j * 2.941f, 4.89, 0, .481, .01, 1.36, 6, j == 1 ? SUNLIT : MOONLIT);
        plaque(j * 2.46, 2.21, 14.301, .459, BASALT);
    }
    taper(0, 6.66, 0, .14, .14, 3.1, 8, BRONZE);
    taper(0, 6.42, 0, .46, .15, .53, 8, COPPER);
    taper(0, 3.69, 0, 1.46, .913, 2.87, 12, BRONZE);
    taper(0, 3.29, 0, 1.97, 1.45, .433, 12, COPPER);
    taper(0, 3.22, 0, 1.98, 2, .162, 12, SUNLIT);
    taper(0, 3.184, 0, 1.79, 1.79, .033, 12, BASALT);
    for (int k = 0; k < 12; k++) {
        float u = k * PI / 6;
        limb((V){1.43f * sinf(u), 3.879f, 1.43f * cosf(u)},
             (V){.984f * sinf(u), 6.228f, .984f * cosf(u)}, .053, .025, 4, COPPER);
    }
}
static void rill(void) {
    for (int i = 0; i < 15; i++) {
        float x = 3 * (i % 3 - 1), z = 3 * (i / 3 - 2);
        box3(x, -.384, z, 1.449, .38, 1.449, 0x334563);
        tile(x, z, 1.351, 1.351, .003, stoneNumber(i) >= 0 ? 0x365770 : 0x2e455b);
        dais(x, .007, z, 1.175, .057, 12, 0x699496);
    }
    for (int j = -1; j <= 1; j += 2) {
        float x = j * 7.51f;
        for (int i = -1; i <= 1; i += 2) {
            taper(x, -.21, i * 6, 1.105, .962, 5.32, 7, 0x234656);
            taper(x, 5.11, i * 6, 1.24, 1.28, .61, 7, 0x35616a);
            for (int k = 0; k < 6; k++) {
                float u = k * PI / 3;
                limb((V){x + .67f * sinf(u), 5.72, i * 6 + .67f * cosf(u)},
                     (V){x + 1.081f * sinf(u), 6.34f + .39f * (k % 3), i * 6 + 1.086f * cosf(u)},
                     .212, .017, 5, k % 2 ? 0x4ca98c : 0x63786a);
            }
        }
        box3(x, 4.78, 0, 1.26, 1.17, 6, 0x235666);
        box3(x, 4.727, 0, 1.332, .183, 6, 0x567c70);
        for (int k = -6; k <= 6; k++) {
            float z = k * .65f;
            box3(x + .092 * sinf(k * 33), -.05, z, .673, 5.35, .339,
                 k % 3 == 0 ? 0x2cb3bd
                 : k % 2    ? 0x2997a1
                            : 0x62cebd);
            taper(x, -.025, z, 1.041, .632, .702, 7, 0x7de4d8);
        }
    }
    box3(0, .01, 12.56, 1.16, .676, .73, SLATE);
    box3(0, .63, 12.573, .359, 2.586, .527, BASALT);
    growthChart();
}
static void archive(void) {
    for (int j = -1; j <= 1; j += 2) {
        for (int i = -3; i < 3; i++) {
            if (j < 0 && i == -2)
                continue;
            float x = 10.697f * j, z = 4.28f * (i + .5f);
            for (int k = 0; k < 5; k++) {
                float y = k * 1.148f + .415f;
                box3(x, y, z, .25, .108, 1.97, BRONZE);
                for (int n = 0; n < 9; n++) {
                    Color palettes[] = {0x8f4749, 0x9b6558, 0x5e5677, 0x396574, 0x9c8041};
                    float h = .531f + ((n + 4 * k + i + 7) % 4) * .101f;
                    Color c = palettes[(n + k + 3 * i + 10) % 5];
                    float z0 = z + (n - 4) * .386f;
                    float u = x - j * .149f;
                    quad((V){u, y + .109f, z0 - .18f}, (V){u, y + .109f, z0 + .18f},
                         (V){u, y + h, z0 + .18f}, (V){u, y + h, z0 - .18f}, c);
                }
            }
        }
    }
    box3(-10.44, 2.276, -6, .368, .741, .491, BRONZE);
    box3(-10.09, 2.411, -6, .244, .44, .23, SUNLIT);
    for (int i = MIRROR_A; i <= MIRROR_E; i++) {
        float x = sites[i].x, z = sites[i].z;
        taper(x, .01, z, 1.026, .843, .293, 8, SLATE);
        taper(x, .303, z, .856, .736, .107, 8, COPPER);
        taper(x, .41, z, .41, .293, .33, 8, BRONZE);
        taper(x, .74, z, .231, .145, .992, 8, SLATE);
        taper(x, 1.717, z, .163, .369, .19, 8, COPPER);
        dais(x, .02, z, 1.45, .09, 8, COPPER);
    }
    box3(0, 0, 12.432, 1.14, 4.34, .556, SLATE);
    wheel((V){0, 2.62, 11.67}, 1.202, .164, 20, COPPER);
    wheel((V){0, 2.62, 11.653}, 1.38, .057, 20, SUNLIT);
    keepersLog();
}
static void sanctuary(void) {
    taper(0, 0, 11, 2, 1.156, .8, 10, SLATE);
    taper(0, .72, 11, 1.28, 1.42, .169, 10, COPPER);
    for (int j = -1; j <= 1; j += 2) {
        float x = j * 3.181f;
        limb((V){x, 0, 11.86}, (V){j * 3.471f, 5.671f, 11.85}, .69, .478, 6, SLATE);
        limb((V){j * 3.471f, 5.671f, 11.85}, (V){0, 8.235f, 11.85}, .479, .355, 6, SLATE);
    }
    for (int i = 0; i < 3; i++) {
        V p = {0, 4.25, 13.65f - i * .068f};
        wheel(p, 2.592f + i * .464f, i == 1 ? .235f : .086f, 32, i == 1 ? BRONZE : 0x62cddc);
    }
    for (int i = 0; i < 24; i++) {
        float a = i * PI / 12;
        V u = polar((V){0, 4.25, 13.36}, a, 3.217, true);
        V v = polar((V){0, 4.25, 13.36}, a, i % 3 ? 2.81f : 2.39f, true);
        limb(u, v, .113, .027, 4, SUNLIT);
    }
    dais(0, .016, 4, 5.086, .119, 30, COPPER);
    dais(0, .018, 4, 4.881, .04, 30, SLAB);
}

void depths(int area) {
    int first = nv;
    floorTiles(area);
    hall(area);
    switch (area) {
    case HUSH:
        well();
        break;
    case RILL:
        rill();
        break;
    case ARCHIVE:
        archive();
        break;
    case VAULT:
        sanctuary();
        break;
    }
    for (int i = first; i < nv; i++) {
        Vertex *v = &verts[i];
        float k = 1 - .324f * clamp((v->y - 4) * .2f, 0, 1);
        v->r = (unsigned char)(v->r * k);
        v->g = (unsigned char)(v->g * k);
        v->b = (unsigned char)(v->b * k);
    }
}
