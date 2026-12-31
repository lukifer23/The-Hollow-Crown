#include "fieldmesh.h"

static unsigned advanceSeed(unsigned *seed) {
    *seed = *seed * 1664525u + 1013904223u;
    return *seed >> 8;
}

static void stile(float x, float z, float dx, float dz, int count) {
    V last = {0};
    for (int j = 0; j <= count; ++j) {
        float u = x + j * dx, v = z + j * dz, h = ground(u, v);
        taper(u, h - .28f, v, .126f, .117f, 1.35f, 4, 0x774334);
        taper(u, h + 1.07f, v, .164f, 0, .19f, 4, j == 0 || j == count ? 0xffdf91 : 0xd28c51);
        if (j == 0 || j == count)
            taper(u, h + .9f, v, .142f, .145f, .105f, 4, 0xe55b3f);
        if (j) {
            for (int k = 0; k < 2; k++) {
                float rise = .43f + k * .38f;
                V a = {last.x, last.y + rise, last.z}, b = {u, h + rise, v};
                limb(a, b, .076f, .086f, 4, k ? 0xbd7547 : 0x90593d);
            }
        }
        last = (V){u, h, v};
    }
}

static void sheaf(float x, float y, float z) {
    taper(x, y - .18f, z, .49f, .34f, .97f, 7, 0xc5902e);
    taper(x, y + .79f, z, .34f, .52f, .78f, 7, 0xf5b52f);
    taper(x, y + .68f, z, .38f, .37f, .19f, 7, 0x934331);
    taper(x, y + 1.57f, z, .51f, 0, .38f, 7, 0xffe271);
}

static void farmland(FieldMesh *p, int i, int j) {
    const Relief *page = reliefAt(i, j);
    for (int k = page->rails; railRefs[k]; ++k) {
        int start = nv;
        SplitRail b = rails[railRefs[k] - 1];
        if (i == blockX(b.x + .5f * b.count * b.dx) && j == blockZ(b.z + .5f * b.count * b.dz))
            stile(b.x, b.z, b.dx, b.dz, b.count);
        endPlot(p, start);
    }
    int stacks = nv;
    // Stack the tied sheaves against the threshing shed and mill wall.
    if (i == 2 && j == -3) {
        sheaf(76, ground(76, -59), -59);
        sheaf(75.91f, ground(75.91f, -57.84f), -57.84f);
        sheaf(79.6f, ground(79.6f, -53.9f), -53.9f);
    }
    if (i == 2 && j == -4)
        for (int n = 0; n < 4; n++)
            sheaf(63.51f, ground(63.51f, -80 + n * 1.2f), -80 + n * 1.2f);
    endPlot(p, stacks);
}
// Five petals round a cup, each catching the light its own way, and a raised heart
static void wildflower(V at, float size, float turn, Color petal) {
    static const float light[] = {1, .84f, .93f, .78f, .9f};
    for (int i = 0; i < 5; i++) {
        float a = turn + i * 2 * PI / 5;
        tri((V){at.x, at.y - .035f, at.z}, (V){at.x + size * cosf(a - .5f), at.y + .062f, at.z + size * sinf(a - .5f)},
            (V){at.x + size * cosf(a + .5f), at.y + .062f, at.z + size * sinf(a + .5f)}, shade(petal, light[i]));
    }
    const V tip = {at.x, at.y + .066f, at.z};
    for (int i = 0; i < 3; i++) {
        float a = turn + i * 2 * PI / 3, b = a + 2 * PI / 3;
        tri((V){at.x + .3f * size * cosf(a), at.y + .008f, at.z + .3f * size * sinf(a)},
            (V){at.x + .3f * size * cosf(b), at.y + .008f, at.z + .3f * size * sinf(b)}, tip, petal == 0xffd73d ? 0xd97a2b : i ? 0xf2a93b : 0xffc861);
    }
}

static void tufts(FieldMesh *p, int i, int j) {
    int X = FIELD_CELL * i, Z = HEART_Z + FIELD_CELL * j;
    unsigned seed = 872911u + (unsigned)i * 71581u + (unsigned)j * 765791u;
    const Relief *r = reliefAt(i, j);
    // Keep the original seed order when batching stalks by plot.
    unsigned noise[16][16];
    for (int row = 0; row < 16; row++)
        for (int col = 0; col < 16; col++)
            if (r->verge[row] & (1 << col))
                noise[row][col] = advanceSeed(&seed);
    int side = X < 93 && X + FIELD_CELL > 34 && Z < -47 && Z + FIELD_CELL > -91 ? 4 : 8;
    for (int firstX = 0; firstX < 16; firstX += side)
        for (int firstZ = 0; firstZ < 16; firstZ += side) {
            int start = nv;
            for (int row = firstZ; row < firstZ + side; row++)
                for (int col = firstX; col < firstX + side; col++) {
                    if (!(r->verge[row] & (1 << col)))
                        continue;
                    unsigned n = noise[row][col];
                    float x = X + col * 2 + .18f + (n & 63) * .026f;
                    float z = Z + row * 2 + .18f + ((n >> 6) & 63) * .026f;
                    int district = districtAt(x, z);
                    bool crop = district == 1 && x > 34 && x < 93 && z > -91 && z < -47;
                    if (crop && x > 57 && x < 75 && z < -71.3f)
                        crop = false; // Keep the yard and brush path clear.
                    if (crop) {
                        if (dist(x - 80, z + 58) < 5.21f ||
                            (fabsf(x - 68) < 6.5f && fabsf(z + 78) < 4.66f))
                            continue;
                        x = X + col * 2 + .66f;
                    } else if (n & 1)
                        continue;
                    float y = ground(x, z) - .1f;
                    float h = .2f + .311f * ((n >> 12) & 31) / 32.f;
                    bool river = greyDepth(x, z) > -2.18f;
                    bool wood = district == 2 || district == 7 || district == 10;
                    Color hue = crop             ? 0xe7a83c
                                : district == 8  ? 0xc56739
                                : district == 9  ? 0xcaa16c
                                : district == 10 ? 0x489984
                                : district == 11 ? 0x977d49
                                : district == 12 ? y < 2.02f ? 0x318677 : 0xa7ac79
                                : district == 13 ? 0x65986d
                                : district == 14 ? 0x6d956e
                                : district == 15 ? 0xc88732
                                : district == 16 ? 0x80725a
                                : river          ? 0x43856a
                                : wood           ? 0x428255
                                : district == 1  ? 0xb59336
                                                 : 0x62983e;
                    if (river || crop)
                        h = h * 1.71f + .26f;
                    int count = crop ? 6 : 3;
                    for (int k = 0; k < count; k++) {
                        float u = x + k * (crop ? .178f : .09f);
                        float lean = .13f * k - .13f;
                        V head = {u + lean, y + h * (1.1f - .12f * (k % 3)), z + .086f * k};
#if defined(__APPLE__)
                        float a = (n & 255) * (2.f*PI/256.f) + k*2.4f;
                        float dx = cosf(a), dz = sinf(a);
                        float width = crop ? .035f : .052f;
                        float v = z + .05f * sinf(k*1.91f+a);
                        head.x = u + lean*.48f + .093f*dz;
                        head.z = v + .113f*dx;
                        head.y = y + (head.y-y) * (.88f+.117f*dx);
                        meadowBlade((V){u,y,v},head,dx*width,dz*width,shade(hue,.85f+.127f*(k%3)));
                        if (crop) {
                            // Each seed head has its own profile and follows the stem.
                            Color seed = k % 2 ? 0xffdb7a : 0xf5b64c;
                            V tip = {head.x+.046f,head.y+.17f,head.z+.023f};
                            V a = {head.x-.027f,head.y+.061f,head.z-.019f};
                            V b = {head.x+.067f,head.y+.061f,head.z+.041f};
                            quad(head,a,tip,b,seed);
                            for (int j=nv-6;j<nv;++j) verts[j].a = 253;
                        }
#else
                        tri((V){u - .14f, y, z - .13f}, (V){u + .122f, y, z + .14f}, head,
                            shade(hue, .85f + .21f * (k % 3)));
                        if (crop) {
                            tri(head, (V){head.x + .11f, head.y - .08f, head.z + .05f},
                                (V){head.x + .08f, head.y + .28f, head.z},
                                k % 2 ? 0xffdc71 : 0xffc135);
                        }
#endif
                    }
                    if (!crop && (n >> 18) < 13) {
                        Color petal = river             ? 0xe693b4
                                      : wood            ? 0x82e7cb
                                      : ((n >> 15) & 1) ? 0xffd73d
                                                        : 0xffead5;
                        for (int k = 0; k < 2; k++) {
                            float u = x + .21f * k - .03f, v = z + (k ? .17f : -.08f), a = y + h * (1.13f - .15f * k);
                            tri((V){x + .1f * k - .02f, y, z}, (V){x + .1f * k + .02f, y, z + .02f}, (V){u, a - .03f, v}, shade(hue, .8f)); // Its stem
                            wildflower((V){u, a, v}, .158f - .024f * k, (n >> 4 & 7) + 2.1f * k, petal);
                        }
                    }
                }
            endPlot(p, start);
        }
}

void verge(FieldMesh *p, int i, int j) {
    tufts(p, i, j);
    farmland(p, i, j);
}
