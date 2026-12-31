#include "boards.h"
#include "room.h"
#include "memories.h"
#include "conversations.h"
#if defined(__APPLE__)
#include "DFHearth.h"
#endif

// The Kettle and the cottage were built from the same dismantled mill.
// Shared joinery, but the Kettle has a pantry and an open stone chimney.
enum {
    POST = 0x5e3240,
    BEAM = 0x893f2b,
    PINE = 0xb4683a,
    BRASS = 0xf5b94c,
    CREAM_TILE = 0xffe3a0,
    IRON = 0x322539
};

static void lantern(int j, float z) {
    float x = 4.45f * j;
    limb((V){4.9f * j, 2.43f, z}, (V){x, 2.94f, z}, .08, .08, 5, IRON);
#if defined(__APPLE__)
    int glass = nv;
#endif
    taper(x, 2.59, z, .25, .195, .57, 6, 0xffbf48);
    taper(x, 2.73, z, .26, .21, .298, 6, 0xfff29a);
#if defined(__APPLE__)
    appleMaterial(glass,0);
#endif
    taper(x, 3.14, z, .33, .087, .235, 6, IRON);
    taper(x, 2.47, z, .143, .279, .147, 6, IRON);
#if defined(__APPLE__)
    int cage = nv;
    for (int i=0; i<6; ++i) {
        float a = i*1.04719755f;
        float c = cosf(a), s = sinf(a);
        limb((V){x+.248f*c,2.595f,z+.248f*s},(V){x+.196f*c,3.144f,z+.196f*s},
             .014f,.011f,5,0x9a542f);
    }
    taper(x,2.601f,z,.27f,.268f,.031f,12,BRASS);
    taper(x,3.115f,z,.219f,.224f,.031f,12,BRASS);
    taper(x,2.385f,z,.041f,.085f,.1f,8,BRASS);
    taper(x,3.342f,z,.119f,.099f,.061f,8,BRASS);
    appleMaterial(cage,DFBrass);
#endif
}

static void carpentry(bool home) {
    const Color seam = shade(0x55363b, 1.25f);
    float back = -5;
    for (int k = 0; k < 23; ++k) {
        float front = -5 + (k + 1) * 10.f / 23;
        float edge = front - .014f;
        float left = -5;
        for (int m = 0; m < 4; ++m) {
            float end = m == 3 ? 5 : -3.52f + m * 2.67f + ((k * 7 + m * 3) % 5) * .365f;
            float right = end - .007f;
            Color wood = shade(0xa85837, .76f + .045f * ((k * 19 + m * 23) % 7));
            floorStrip(left, right, back, edge, shade(wood, 1.25f));
            left = m == 3 ? 5 : end + .007f;
            floorStrip(right, left, back, edge, seam);
        }
        floorStrip(-5, 5, edge, front, seam);
        back = front;
    }
    box3(0, 5.7, 0, 5, .2, 5, 0x54313a);
    for (int j = -1; j <= 1; j += 2) {
#if defined(__APPLE__)
        int section = nv;
#endif
        if (home) {
            // Four fitted bays meet the original footprint at the posts.
            if (j > 0) {
                box3(5.2f, 0, 3.7075f, .2f, 5.8f, 1.2925f, 0xe7a267);
                box3(5.2f, 3.31f, 1.2075f, .2f, 2.49f, 1.2075f, 0xe7a267);
            } else
                box3(j * 5.2f, 0, 2.5f, .2, 5.8f, 2.5f, 0xe7a267);
            box3(j * 5.2f, 2.996f, -2.5f, .2, 2.804f, 2.5f, 0xe7a267);
        } else
            box3(j * 5.2f, 0, 0, .2, 5.8, 5, 0xe7a267);
        if (home && j < 0) {
            // The door cabinets are recessed like the resting bays. Their
            // faces are behind the old wall plane, above the wainscot.
            box3(0, 0, -5.2f, 5, 1.33, .2, 0xe7a267);
            box3(0, 2.67, -5.2f, 5, 3.13, .2, 0xe7a267);
        } else
            box3(0, 0, j * 5.2f, 5, 5.8, .2, 0xe7a267);
#if defined(__APPLE__)
        appleMaterial(section,DFPlaster);
        section = nv;
#endif
        for (int k = 0; k < 3; k++) {
            float y = k == 2 ? 4.48f : k * 1.15f;
            Color c = k == 1 ? BEAM : POST;
            bool shortBeam = home && k != 2;
            if (shortBeam && j > 0)
                box3(4.966f, y, 3.7075f, .066f, .18f, 1.2925f, c);
            else
                box3(j * 4.966f, y, shortBeam ? 2.5f : 0, .066, .18, shortBeam ? 2.5f : 5, c);
            box3(0, y, j * 4.966f, 5, .18, .066, c);
        }
#if defined(__APPLE__)
        appleMaterial(section,DFBeam);
        section = nv;
#endif
        for (int k = -5; k <= 5; k++) {
            // Keep the wardrobe open between the first pair of posts.
            if (home && j < 0 && !k)
                box3(j * 4.959f, .16, .246f, .035, .99, .246f, BEAM);
            else if (!home || k > (j > 0 ? 2 : 0))
                box3(j * 4.959f, .16, k, .035, .99, .494, k % 2 ? PINE : BEAM);
            box3(k, .16, j * 4.959f, .494, .99, .035, k % 2 ? PINE : BEAM);
        }
        for (int k = -2; k <= 2; k++) {
            float z = k * 2.415f;
            box3(4.88f * j, 0, z, .14, 5.66, .129, POST);
            box3(z, 0, 4.88f * j, .125, 5.66, .14, POST);
            limb((V){4.84f * j, 3.59f, z}, (V){3.32f * j, 5.42f, z}, .16, .16, 4, BEAM);
            if (j > 0)
                box3(0, 5.14, z, 5, .34, .138, POST);
        }
#if defined(__APPLE__)
        appleMaterial(section,DFPost);
#endif
        lantern(j, -2.414f);
        lantern(j, 2.414f);
    }
#if defined(__APPLE__)
    int door = nv;
#endif
    box3(0, 0, -4.892, 1.09, 3.28, .113, POST);
    for (int k = -3; k <= 3; k++)
        box3(.262f * k, 0, -4.761, .127, 3.06, .044, k % 2 ? PINE : 0x9c502d);
#if defined(__APPLE__)
    appleMaterial(door,DFPost);
#endif
    box3(0, 1.74, -4.65, .451, .81, .061, IRON);
#if defined(__APPLE__)
    int doorGlass = nv;
#endif
    for (int i = -1; i <= 1; i += 2)
        for (int k = 0; k < 2; k++)
            box3(i * .18, 1.80 + k * .355f, -4.565, .158, .313, .058, 0xffd979);
#if defined(__APPLE__)
    appleMaterial(doorGlass, DFLeadedGlass);
    int fittings = nv;
    for (int j=-1;j<=1;j+=2) {
        for (int k=0;k<2;k++) {
            for (int q=0;q<3;q++) {
                V pin = {j*(.865f-.295f*q),.405f+2.36f*k,-4.62f};
                limb(pin,(V){pin.x,pin.y,-4.587f},.036,.027,8,0xc8864a);
            }
        }
    }
    box3(.7,1.109f,-4.674f,.107f,.355f,.024f,0xa36131);
    limb((V){.7f,1.295f,-4.658f},(V){.7f,1.295f,-4.497f},.048,.064,10,BRASS);
    limb((V){.7f,1.295f,-4.499f},(V){.7f,1.295f,-4.403f},.088,.045,10,BRASS);
    appleMaterial(fittings,DFBrass);
#endif
    for (int k = 0; k < 2; k++)
        box3(0, .34 + k * 2.36, -4.684, .94, .13, .06, IRON);
#if !defined(__APPLE__)
    box3(.7, 1.21, -4.616, .084, .16, .064, BRASS);
#endif

    Color frame = home ? 0x35666a : 0x852837;
    for (int j = -1; j <= 1; j += 2) {
#if defined(__APPLE__)
        float x = j * DFWindowX;
#else
        float x = j * 3.57f;
#endif
        box3(x, 1.35, 4.871, .862, 2.55, .112, POST);
        for (int k = -1; k <= 1; k += 2) {
#if defined(__APPLE__)
            int panes = nv;
            for (int n=-1; n<=1; ++n)
                box3(x+k*DFPaneOffset,DFWindowY+n*DFPanePitch-DFPaneHalfY,DFWindowZ+.042f,
                     DFPaneHalfX,2*DFPaneHalfY,.032f,0xfff6c3);
            appleMaterial(panes,DFLeadedGlass);
            int edge = nv;
            box3(x+k*.733f,1.468f,4.708f,.025f,2.247f,.046f,BRASS);
            appleMaterial(edge,DFBrass);
#else
            for (int n = 0; n < 3; n++)
                box3(x + k * .376f, 1.49 + n * .759f, 4.738, .326, .681, .032,
                     n == 0   ? 0xffc46b
                     : n == 1 ? 0xffe397
                              : 0xfff6c3);
#endif
            box3(x + k * .891f, 1.43, 4.63, .137, 2.59, .121, frame);
            box3(x + k * .891f, 1.92, 4.627, .147, .115, .134, BRASS);
        }
#if defined(__APPLE__)
        int lattice = nv;
        box3(x,1.48f,4.716f,.04f,2.223f,.033f,POST);
        for (int n=-1;n<=1;n+=2)
            box3(x,DFWindowY+n*DFPanePitch*.5f-.03f,4.715f,.702f,.06f,.046f,POST);
        box3(x,1.408f,4.743f,1.1f,.055f,.33f,0xefac5a);
        box3(x,3.828f,4.698f,1.036f,.062f,.141f,0x9a522a);
        appleMaterial(lattice,DFBeam);
#endif
        box3(x, 1.29, 4.748, 1.061, .139, .286, PINE);
        box3(x, 3.92, 4.734, 1.09, .128, .217, POST);
        for (int k = -2; k <= 2; k++)
            tri((V){x + k * .38f - .19f, 3.92, 4.519}, (V){x + k * .38f + .19f, 3.92, 4.519},
                (V){x + k * .38f, 3.632, 4.519}, k % 2 ? frame : BRASS);
    }
}

static void jug(float x, float y, float z, float r, Color c) {
#if defined(__APPLE__)
    dfEarthenware(x,y,z,r,c);
#else
    taper(x, y, z, r * .63, r, r * .94, 7, c);
    taper(x, y + r * .94, z, r, r * .46, r * .73, 7, c);
    taper(x, y + r * 1.67, z, r * .46, r * .47, .59 * r, 7, c);
    taper(x, y + r * 2.26, z, r * .6, r * .62, .24 * r, 7, BRASS);
#endif
}
static void hearth(void) {
    // Recessed flue, iron rack, rope and suspended copper pot.
#if defined(__APPLE__)
    int chimney = nv;
#endif
    box3(0, 0, 4.43, 1.86, 5.72, .57, 0x70404a);
    box3(0, .06, 3.869, 1.43, 2.31, .11, 0x361c35);
    for (int i = 0; i < 8; i++)
        for (int j = -1; j <= 1; j += 2) {
            Color c = (i + j) % 3 ? 0x956056 : 0xc6875d;
            box3(j * 1.573f, .427f * i, 3.618, .302, .414, .268, c);
            if (i > 4)
                box3(j * .636f, .427f * i, 3.616, .622, .414, .264, shade(c, .81f));
        }
#if defined(__APPLE__)
    appleMaterial(chimney,DFStone);
#endif
    box3(0, 2.384, 3.51, 2.058, .276, .322, POST);
    box3(0, 2.642, 3.502, 2.16, .147, .374, PINE);
    for (int j = -1; j <= 1; j += 2) {
        jug(j * 1.58f, 2.79, 3.435, .246, 0x338796);
        jug(j * 1.172f, 2.79, 3.425, .156, 0xde5333);
    }
    box3(0, .03, 3.028, 1.76, .154, .87, 0x764551);
    box3(0, .137, 3.04, 1.227, .116, .622, 0xc0492e);
    for (int j = -1; j <= 1; j += 2) {
        limb((V){j * 1.11f, .29, 2.621f}, (V){j * 1.11f, .29, 3.68f}, .133, .142, 6, POST);
        limb((V){j * .87f, .351, 2.718f}, (V){-j * .68f, .41, 3.497f}, .16, .116, 6, IRON);
        limb((V){j * .477f, 1.184, 2.741f}, (V){0, 1.85, 2.741f}, .032, .032, 5, IRON);
        box3(j * .48f, 1.136, 2.741, .106, .103, .065, BRASS);
    }
    box3(0, 1.808, 2.741, .043, .5, .048, IRON);
    box3(0, 2.23, 3.193, .079, .122, .519, IRON);
#if defined(__APPLE__)
    dfCopperPot();
#else
    taper(0, .655, 2.741, .28, .51, .24, 10, 0x883324);
    taper(0, .895, 2.741, .51, .44, .341, 10, 0xcb6032);
    taper(0, 1.202, 2.741, .493, .497, .075, 10, BRASS);
    taper(0, 1.277, 2.741, .402, .402, .012, 10, 0x88281d);
#endif
    // Copper sunrise above the mantel
    limb((V){0, 3.586, 3.881}, (V){0, 3.586, 3.278}, .72, .72, 12, POST);
    limb((V){0, 3.586, 3.277}, (V){0, 3.586, 3.205}, .55, .48, 12, BRASS);
    for (int i = 0; i < 8; i++) {
        float s = sinf(i * PI / 4), c = cosf(i * PI / 4);
        limb((V){s * .57f, 3.586f + c * .57f, 3.23f}, (V){s * .77f, 3.586f + c * .77f, 3.23f}, .09,
             .01, 4, CREAM_TILE);
    }
}

static void table(float x, float z) {
#if defined(__APPLE__)
    int top = nv;
#endif
    box3(x, .887, z, .713, .126, 1.291, PINE);
#if defined(__APPLE__)
    dfSurfaceFinish(top,false);
#endif
    for (int j = -1; j <= 1; j += 2) {
        for (int k = -1; k <= 1; k += 2) {
            box3(x + j * .588f, 0, z + k * 1.169f, .062, .902, .074, BEAM);
            float u = x + j * 1.119f, v = z + k * .617f;
#if defined(__APPLE__)
            dfStool(u,v);
#else
            taper(u, 0, v, .159, .127, .533, 5, POST);
            taper(u, .51, v, .349, .34, .11, 8, PINE);
#endif
        }
    }
    box3(x, 1.016, z, .71, .014, .283, 0x984045);
}
static void flowers(float x, float z) {
    for (int j = -1; j <= 1; j += 2) {
        taper(x, 1.02, z + j * .679, .26, .286, .031, 9, 0xefe2af);
        taper(x, 1.051, z + j * .679, .194, .092, .148, 7, 0xcf7127);
        taper(x + .379, 1.02, z + j * .612, .099, .127, .24, 7, 0x359ba4);
    }
    jug(x, 1.032, z, .212, 0x26818a);
    for (int j = -2; j <= 2; j++) {
        float w = x + j * .147f;
        float h = 1.932f - fabsf(j * .078f);
        limb((V){x, 1.49, z}, (V){w, h, z}, .023, .021, 4, 0x649040);
        taper(w, h, z, .106, .052, .12, 5, j % 2 ? 0xff7444 : 0xffd957);
    }
}

static void cottage(void) {
    buildBays();
    for (int j = -1; j <= 1; j += 2) {
        for (int k = -1; k <= 1; k += 2) {
            float x = -3 + j * .929f, z = 2 + k * 1.523f;
            float h = k == 1 ? 1.45f : .772f;
            box3(x, 0, z, .077, h, .082, POST);
            taper(x, h, z, .126, .063, .168, 5, BRASS);
        }
    }
    box3(-3, .16, 2, 1, .418, 1.65, BEAM);
    box3(-3, .52, 2, .974, .272, 1.588, 0xf4d4a5);
    box3(-3, .37, 3.567, .935, .953, .084, BEAM);
#if defined(__APPLE__)
    dfBolster();
    int doors = nv;
#else
    box3(-3, .771, 3.142, .703, .193, .302, 0xffdfb3);
#endif
    // The cupboard has a lower door and a row of blue tea jars.
    box3(3, 0, 2.152, .774, 2.2, .307, POST);
    for (int j = -1; j <= 1; j += 2) {
        box3(3 + .331 * j, .129, 1.827, .313, 1.013, .133, 0xbe6238);
        box3(3 + .331 * j, .214, 1.669, .221, .807, .04, 0x9c4725);
#if !defined(__APPLE__)
        box3(3 + .107 * j, .812, 1.618, .044, .071, .044, BRASS);
#endif
    }
#if defined(__APPLE__)
    appleMaterial(doors,DFPost);
    for (int j=-1;j<=1;j+=2) dfPull(3+.132f*j,.845f,1.698f);
#endif
    for (int i = 0; i < 3; ++i) {
        box3(3, 1.176 + i * .492, 2, .819, .092, .503, PINE);
        if (i < 2)
            for (int k = -1; k <= 1; k++)
                jug(3 + k * .426, 1.268 + i * .492, 1.71, .149, i ? 0x2a7784 : 0xb94336);
    }
    // Wall-mounted loom. The hanging fabric changes with the active theme.
    for (int j = -1; j <= 1; j += 2)
        box3(j * .827, 0, 4.811, .086, 3.226, .123, BEAM);
    for (int j = 0; j < 2; j++)
        box3(0, .473 + j * 2.507, 4.755, 1.078, .139, .137, PINE);
    for (int k = -8; k <= 8; k++)
        box3(.085 * k, .528, 4.803, .014, 2.47, .024, CREAM_TILE);
    for (int j = -1; j <= 1; j += 2) {
        box3(j * 2.71, .423, 4.521, 1.606, .136, .321, BEAM);
        for (int k = -1; k <= 1; k += 2)
            box3(j * 2.71 + k * 1.409, 0, 4.521, .081, .473, .214, POST);
    }
}

static void woven(float x, float y, float z, float size, Color c) {
    quad((V){x - size, y, z}, (V){x, y, z + size}, (V){x + size, y, z}, (V){x, y, z - size}, c);
}

// At the loom the old nested patches stood only 1 mm apart. Farther
// diamonds lost their stripes in the 16-bit depth buffer. Tile one cloth
// edge to edge. Each successive band shares its inner edge with the next.
static void hem(V outer[4], V inner[4], Color c) {
    for (int i = 0; i < 4; i++) {
        int j = (i + 1) & 3;
        quad(outer[i], outer[j], inner[j], inner[i], c);
    }
}
static void thread(float x0, float x1, float z0, float z1, float w, Color cloth, Color edge,
                   bool center) {
    const float h = .024f;
    float x = .5f * (x0 + x1), z = .5f * (z0 + z1);
    V corners[] = {{x0, h, z0}, {x0, h, z1}, {x1, h, z1}, {x1, h, z0}};
    V diamond[] = {{x - w, h, z}, {x, h, z + w}, {x + w, h, z}, {x, h, z - w}};
    float r = w * (center ? .66f : .492f);
    V middle[] = {{x - r, h, z}, {x, h, z + r}, {x + r, h, z}, {x, h, z - r}};
    for (int i = 0; i < 4; i++) {
        int j = (i + 1) & 3;
        tri(corners[i], corners[j], diamond[i], cloth);
        tri(diamond[i], corners[j], diamond[j], cloth);
    }
    hem(diamond, middle, center ? shade(cloth, 1.137f) : edge);
    if (center) {
        r = w * .24f;
        V core[] = {{x - r, h, z}, {x, h, z + r}, {x + r, h, z}, {x, h, z - r}};
        hem(middle, core, edge);
        woven(x, h, z, r, cloth);
    } else
        woven(x, h, z, r, cloth);
}
static void carpet(bool home, Color c, Color edge) {
#if defined(__APPLE__)
    int first = nv;
#endif
    float r = home ? 1.508f : 1.573f;
    float z = home ? 0 : -.678f;
    float d = home ? 3.866f : 2.8f;
    Color cloth = shade(c, 1.25f);
    Color gold = shade(edge, 1.25f);
    V frame[4][4];
    for (int i = 0; i < 4; i++) {
        float h = i ? .024f : 0, inset = i < 2 ? 0 : i == 2 ? .09f : .243f;
        float x = r - inset, b = d - inset;
        frame[i][0] = (V){-x, h, z - b};
        frame[i][1] = (V){-x, h, z + b};
        frame[i][2] = (V){x, h, z + b};
        frame[i][3] = (V){x, h, z - b};
        if (i)
            hem(frame[i - 1], frame[i], i == 3 ? gold : i == 1 ? c : cloth);
    }
    float near = frame[3][0].z, far = frame[3][1].z;
    for (int side = -1; side <= 1; ++side) {
        float x0 = side < 0 ? frame[3][0].x : side ? .9f : -.9f;
        float x1 = side > 0 ? frame[3][2].x : side ? -.9f : .9f;
        int n = side ? 9 : 5;
        float a = near;
        for (int k = 1; k <= n; ++k) {
            float b = k == n ? far : near + (far - near) * k / n;
            thread(x0, x1, a, b, side ? .159f : home ? .449f : .357f, cloth, edge, !side);
            a = b;
        }
    }
#if defined(__APPLE__)
    appleMaterial(first,DFRug);
#endif
}

// Shade the static furniture once. Daylight falls away from the two
// windows. A second warm pool on the floor marks the open hearth.
static void bake(int start, bool home) {
    for (int i = start; i < nv; i++) {
        Vertex *v = verts + i;
        float x = fabsf(v->x), y = v->y, z = v->z;
        float skylight = fmaxf(0, 1 - dist(dist(x - 3.57f, y - 2.36f), z - 4.66f) / 3.5f);
        float fire = home ? 0 : fmaxf(0, 1 - dist(dist(x, y - .94f), z - 2.85f) / 4.27f);
        float wall = clamp((5 - fmaxf(x, fabsf(z))) * 1.12f, 0, 1);
        float high = clamp((y - 3) / 3, 0, 1);
        float m = .758f + .13f * wall + .345f * skylight - .216f * high;
        v->r = (unsigned char)clamp(v->r * (m + fire * .62f) + fire * 20, 0, 255);
        v->g = (unsigned char)clamp(v->g * (m + fire * .42f) + fire * 6, 0, 255);
        v->b = (unsigned char)clamp(v->b * (m + .05f + fire * .19f) + 9 * (1 - wall), 0, 255);
    }
}

void shelter(int area) {
    int start = nv;
    bool home = area == HOME;
    carpentry(home);
    if (home)
        cottage();
    else {
        hearth();
        table(-3.165f, -.37f);
        flowers(-3.165f, -.37f);
        table(3.165f, -.37f);
        carpet(false, 0x892c40, 0xe7a44f);
        for (int j = -1; j <= 1; j += 2) {
            float x = j * 3.615f;
#if defined(__APPLE__)
            int joinery = nv;
#endif
            box3(x, 0, 4.392, 1.118, .953, .476, BEAM);
            box3(x, .948, 4.392, 1.142, .142, .515, PINE);
#if defined(__APPLE__)
            dfSurfaceFinish(joinery,false);
            dfPress(x);
#endif
            for (int k = -2; k <= 2; k++)
                jug(x + .425 * k, 1.09, 4.281, .184 + (k % 2) * .044, k % 2 ? 0xb64e2c : 0x2b666d);
        }
    }
    bake(start, home);
}

static void flames(float t) {
    for (int k = -4; k <= 4; k++) {
        float x = k * .231f,
              h = .69f + .18f * sinf(t * 7 + k * 3.98f) + .115f * sinf(t * 10 + k * 3.01f);
        float z = 3.008f + .279f * cosf(k * 7.12f);
        limb((V){x, .306, z}, (V){x + .103f * sinf(t * 5 + k), .376f + h, z}, .212, .009, 5,
             0xff672a);
        taper(x, .343, z - .133f, .154, 0, .738 * h, 5, 0xffdd64);
        float q = fmodf(t * .749f + (k + 4) * .681f, 1);
        taper(x + .08 * sinf(t * 4 + k), .481 + q * 1.32, 2.848, .042, 0, .096, 4, 0xffbb47);
    }
    for (int k = 0; k < 4; k++) {
        float f = fmodf(t * .517f + k * .25f, 1);
        taper(.323f * sinf(5.1f * f + t), 1.245f + f * .899f, 2.655f + .18f * sinf(k * 2.f),
              .083f * (1 - f), .109f * (1 - f), .126f, 5, 0xffe098);
    }
}

void furnishings(const Game *g) {
#if defined(__APPLE__)
    for (int j = -1; j <= 1; j += 2)
        for (int k = -1; k <= 1; k += 2) {
            float x = 4.45f*j, z = 2.414f*k;
            dfFXLight(x,2.87f,z,3.56f,0xffb257,.79f);
            dfFXFlare(x,2.87f,z,1.32f,0xffc96d,.37f);
        }
#endif
    if (g->p.area == INN) {
        if (supperOpen(&g->p))
            pearDoor();
        if (g->page == TALK && g->stories.mode == AT_TABLE)
            serveBreakfast(g);
        else {
            flowers(3.165f, -.37f);
            if (g->p.breakfast)
                innLadle(g->p.breakfast);
        }
#if defined(__APPLE__)
        dfFXFlame(0,.72f,2.85f,1.15f,0xff7e31,renderPose(g)*DT);
#endif
#if defined(__APPLE__)
        if (appleDisplay.quality>=2) dfKindling(renderPose(g)*DT);
        else
#endif
            flames(renderPose(g) * DT);
        return;
    }
    nookFurniture(g);
    cottageCat(g);
    cottageKeys(&g->p);
    cottageFittings(&g->p);
    shelfPieces(g);
    starCeiling(g);
    cottageBoats(g);
    cottageWreath(&g->p);
    schoolLight(g, true);
    // On top of the tea cupboard. No new obstacles in the doorway or by the loom.
    if (g->page != KEEPSAKES && (g->p.ledger & KEYSTONE))
        goldenBand(&g->p, (V){3, 2.277f, 1.996f}, .392f, -.20f, false);
    Needlework n = (g->page == WEAVING || g->page == ARRANGE || g->page == PAPER_FLEET)
                       ? g->loom
                       : decor(&g->p);
    static const Color dyes[][2] = {
        {0x225a63, 0xffce85}, {0xb43845, 0xffb445}, {0x513e79, 0x9bf9ee}, {0x697932, 0xffbe9e}};
    Color cloth = dyes[n.fabric][0], edge = dyes[n.fabric][1];
    carpet(true, cloth, edge);
#if defined(__APPLE__)
    int linen = nv;
#endif
    box3(-3, .572, 1.626, .974, .285, 1.154, cloth);
    for (int k = -1; k <= 1; k += 2)
        box3(-3, .592, 1.626 + k * .853, .984, .279, .086, edge);
    for (int i = -2; i <= 2; i++)
        for (int k = -1; k <= 1; k++)
            woven(-3 + i * .346f, .866f, 1.62f + k * .49f, .139f, (i + k) % 2 ? edge : 0xff9260);
    if (threadsTied(&g->p)) // Mabel's blanket, folded over the end. Eight ends of wool.
        for (int i = 0; i < THREADS; i++)
            box3(-3, .862f, .54f + .1f * i, 1.01f, .05f + .008f * (i % 2), .05f, threadWool[i]);
#if defined(__APPLE__)
    if (appleDisplay.quality>=2) dfCoverlet(cloth,edge);
    dfSurfaceFinish(linen,true);
    int hanging = nv;
#endif
    box3(0, .641, 4.679, .72, 1.885, .042, cloth);
    for (int k = -1; k <= 1; k += 2) {
        box3(.612 * k, .642, 4.627, .036, 1.881, .02, edge);
        box3(0, 1.562 + .801 * k, 4.627, .668, .064, .02, edge);
    }
    if (n.emblem == 0)
        for (int i = 0; i < 2; i++) {
            float w = i ? .286f : .47f, z = 4.604f - i * .012f;
            quad((V){-w, 1.615f, z}, (V){0, 1.615f + w, z}, (V){w, 1.615f, z},
                 (V){0, 1.615f - w, z}, i ? cloth : edge);
        }
    else {
        int rays = n.emblem == 1 ? 8 : n.emblem == 2 ? 5 : 6;
        for (int j = 0; j < rays * 2; j++) {
            float a = j * PI / rays, b = (j + 1) * PI / rays;
            float r = n.emblem == 1 ? .34f : n.emblem == 2 ? .21f : .112f;
            float s = j % 2 ? r : .541f, t = j % 2 ? .541f : r;
            tri((V){0, 1.615, 4.607}, (V){s * sinf(a), 1.615f + s * cosf(a), 4.607},
                (V){t * sinf(b), 1.615f + t * cosf(b), 4.607}, edge);
        }
        limb((V){0, 1.615, 4.601}, (V){0, 1.615, 4.584}, .15, .15, 8,
             n.emblem == 3 ? 0xffffff : 0xde7143);
    }
#if defined(__APPLE__)
    appleMaterial(hanging,DFTapestry);
#endif
    for (int j = -1; j <= 1; j += 2) {
        for (int k = 0; k < 3; k++) {
            float x = j * (1.667f + k * .913f);
            if (n.shelf == 3) {
                taper(x, .559, 4.36, .288, .266, .064, 7, 0xc37640);
                for (int i = -1; i <= 1; i++) {
                    V tip = {x + i * .22f, 1.536f - fabsf(i * .427f), 4.36f + i * .082f};
                    limb((V){x, .613, 4.36}, tip, .138, .016, 5, i ? 0x3496aa : 0x79eeeb);
                }
            } else if (n.shelf == 2) {
                taper(x, .549, 4.36, .274, .254, .139, 6, IRON);
                taper(x, .688, 4.36, .194, .28, .231, 7, 0xe54431);
                taper(x, .919, 4.36, .28, .204, .34, 7, 0xffab2c);
                taper(x, 1.259, 4.36, .263, .14, .105, 7, IRON);
            } else {
                taper(x, .559, 4.36, .161, .242, .307, 6, 0xb65935);
                for (int n = -1; n <= 1; n++) {
                    V tip = {x + n * .227f, 1.425f - .172f * fabsf((float)n), 4.176f};
                    limb((V){x, .793, 4.33}, tip, .127, .042, 4, 0x728c37);
                    taper(tip.x, tip.y, tip.z, .111, .059, .133, 5, n ? 0xff9a6f : 0xffcf68);
                }
            }
        }
    }
}
