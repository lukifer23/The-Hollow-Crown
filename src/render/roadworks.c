#include "dungeon.h"

// Paired close and far silhouettes use the same foundations, ridge lines
// and apertures. Small joinery and ornaments live only on the close mesh.
static void meridian(float x, float y, float z, bool small) {
    int n = small ? 6 : 10;
    taper(x, y - .74f, z, 2.71f, 2.55f, 2.25f, n, 0x696282);
    taper(x, y + 1.51f, z, 2.23f, 1.61f, 12.67f, n, 0xe6c8a2);
    taper(x, y + 13.95f, z, 1.68f, 2.85f, 1.73f, n, 0x344861);
    taper(x, y + 15.68f, z, 2.92f, 2.55f, .58f, n, 0xf8b04e);
    // A horizon-wide golden eye cut through by a blue gnomon.
    for (int s = -1; s <= 1; s += 2) {
        V at = {x + 1.27f * s, y + 16, z}, end = {x + 4.39f * s, y + 21.74f, z};
        limb(at, end, .87f, .38f, 5, 0x2f5366);
        taper(end.x, end.y - .33f, z, .85f, 0, 2.94f, 5, 0xffb143);
        if (!small) {
            for (int k = 0; k < 5; k++) {
                float h = 2.56f + k * 2.13f;
                box3(x + 1.47f * s, y + h, z - .72f, .22f, 1.24f, .77f, 0x614f69);
                box3(x + 1.47f * s, y + h + .23f, z - 1.52f, .113f, .89f, .076f, 0x85ead4);
            }
        }
    }
    V o = {x, y + 21.86f, z};
    wheel(o, 5.17f, .79f, 24, 0xffbb44);
    wheel((V){x, o.y, z - .03f}, 4.37f, .22f, 24, 0x27516a);
    taper(x, y + 16.13f, z, 1.31f, 0, 13.69f, 6, 0x136a83);
    taper(x, y + 26.21f, z, .67f, 0, 4.67f, 6, 0xffce36);
    if (small)
        return;
    for (int k = 0; k < 10; k++) {
        float a = 2 * PI * k / 10, u = x + 2.04f * sinf(a), v = z + 2.04f * cosf(a);
        taper(u, y + 1.34f, v, .37f, .19f, 6.75f, 4, 0xb49183);
        taper(u, y + 7.89f, v, .33f, 0, 1.49f, 4, 0xffc04c);
    }
    for (int k = 0; k < 6; k++)
        taper(x, y + 1.24f + 2.23f * k, z, 2.56f - .11f * k, 2.39f - .11f * k, .33f, 10, 0x926b51);
    box3(x, y, z - 2.49f, .92f, 2.56f, .17f, 0x313351);
    wheel((V){x, y + 1.78f, z - 2.68f}, .72f, .14f, 20, SUNLIT);
    for (int k = 0; k < 24; k++) {
        float a = PI * k / 12;
        limb((V){x + sinf(a) * 4.83f, o.y + cosf(a) * 4.83f, z - .12f},
             (V){x + sinf(a) * 5.68f, o.y + cosf(a) * 5.68f, z - .12f}, .21f, 0, 4, PEARL);
    }
}
static void gannet(float x, float y, float z, bool small) {
    int n = small ? 7 : 11;
    taper(x, y - .81f, z, 4.12f, 3.87f, 3.29f, n, 0x776077);
    taper(x, y + 2.48f, z, 3.87f, 2.73f, 10.13f, n, 0xf6dda0);
    taper(x, y + 12.61f, z, 3.27f, .33f, 4.41f, n, 0xac4234);
    taper(x, y + 17, z, .27f, 0, 2.3f, 5, 0xf5c043);
    tri((V){x, y + 19.25f, z}, (V){x + 3.87f, y + 18.39f, z + .77f}, (V){x, y + 17.97f, z},
        0x47a5a2);
    if (small)
        return;
    for (int k = 0; k < 3; ++k) {
        float h = 2.3f + k * 4.64f;
        taper(x, y + h, z, 4.12f - .51f * k, 4.03f - .51f * k, .43f, 11, 0x955135);
        for (int j = 0; j < 9; j++) {
            float a = j * 2 * PI / 9;
            float r = 3.63f - k * .51f;
            float u = x + r * sinf(a), v = z + r * cosf(a);
            taper(u, y + h + 1.21f, v, .47f, .41f, 1.37f, 6, 0x523b48);
            taper(u, y + h + 1.41f, v, .491f, .43f, .87f, 6, 0xffb43e);
            taper(u, y + h + 2.59f, v, .63f, 0, .5f, 6, 0x99433a);
        }
    }
    for (int s = -1; s <= 1; s += 2) {
        box3(x, y, z + s * 3.91f, 1.05f, 2.86f, .24f, 0x593a37);
        for (int j = -1; j <= 1; j += 2)
            box3(x + j * 1.05f, y, z + s * 3.95f, .13f, 3.11f, .34f, 0xa56741);
        box3(x, y + 2.88f, z + s * 3.95f, 1.55f, .37f, .52f, 0xaa4230);
    }
}

// Cream canvas and a contrasting stitched border on each working sail.
static void sails(float x, float y, float z, float angle, bool close) {
    V p = {x, y + 10.32f, z - 4.26f};
    limb((V){x, p.y, z - 2.73f}, p, .67f, .41f, 6, 0x834633);
    for (int k = 0; k < 4; k++) {
        float a = angle + k * PI * .5f, s = sinf(a), c = cosf(a);
        V u = {p.x + 8.69f * s, p.y + 8.69f * c, p.z};
        limb(p, u, .182f, .093f, 4, 0x773b2e);
        V foot = {p.x + s * 1.47f, p.y + c * 1.47f, p.z};
        V outer = {u.x + c * 1.89f, u.y - s * 1.89f, u.z + .28f};
        V inner = {foot.x + c * .76f, foot.y - s * .76f, foot.z + .28f};
        quad(foot, inner, outer, u, 0xffefb3);
        V band = {u.x - 1.05f * s, u.y - 1.05f * c, u.z - .03f};
        quad(band, (V){band.x + c * 1.71f, band.y - s * 1.71f, band.z + .27f},
             (V){outer.x, outer.y, outer.z - .03f}, (V){u.x, u.y, u.z - .03f}, 0xc94a32);
        if (close) {
            limb(inner, outer, .09f, .052f, 4, 0x974932);
            for (int j = 0; j < 5; j++) {
                V a = {foot.x + s * 1.27f * j, foot.y + c * 1.27f * j, foot.z - .05f};
                V b = {a.x + c * (.76f + .2f * j), a.y - s * (.76f + .2f * j), a.z + .28f};
                limb(a, b, .046f, .036f, 3, 0xb58555);
            }
        }
    }
    plaque(p.x, p.y, p.z - .44f, .61f, SUNLIT);
}
static void waterDoor(float x,float y,float z,int side) {
    // Paired hatches carry the wave and brass studs of the locks below.
    float u=x+.141f*side;
    box3(x,y-.2f,z,.136f,2.76f,1.18f,0x202a44);
    for(int j=-3;j<=3;j++)
        box3(u,y+.214f,z+j*.296f,.044f,2.14f,.133f,j%2?0x275368:0x346879);
    for(int j=-1;j<=1;j+=2) {
        box3(u,y-.178f,z+1.167f*j,.096f,2.95f,.116f,0x773537);
        box3(u,y+.21f,z+1.157f*j,.151f,.224f,.152f,0xffab44);
        box3(u,y+1.77f,z+1.162f*j,.157f,.311f,.126f,0xffdf76);
    }
    box3(u,y+2.464f,z,.141f,.214f,1.373f,0x794334);
    float b=u+.075f*side;
    for(int k=0;k<12;k++) {
        float a=k*PI/6,t=a+PI/6;
        limb((V){b,y+1.43f+.684f*sinf(a),z+.684f*cosf(a)},
             (V){b,y+1.43f+.684f*sinf(t),z+.684f*cosf(t)},.08f,.08f,4,SUNLIT);
    }
    for(int j=-1;j<=1;j++)
        for(int k=-1;k<=1;k+=2)
            limb((V){b,y+1.38f+j*.209f,z+.373f*k},(V){b,y+1.574f+j*.209f,z},.047f,.047f,5,MOONLIT);
}

// The gables face the farm lanes. Three clay pendants match the bells
// under the flags. The high hay fork remains visible across the pasture.
static void hayloft(const Waymark *m, float y, bool small) {
    float x = m->x, z = m->z, w = m->w, d = m->d;
    Color trim = 0xffcf87, board = 0x6c3632;
    float a = x - w + .92f;
    taper(a, y + 7.35f, z, .065f, .059f, 1.44f, 5, board);
    taper(a, y + 8.77f, z, .146f, 0, .285f, 5, trim);
    tri((V){a, y + 8.55f, z}, (V){a, y + 8.02f, z}, (V){a, y + 8.27f, z + 1.45f}, 0xffb529);
    if (small)
        return;
    for (int s = -1; s <= 1; s += 2) {
        float u = x + w * s, v = z + s * d;
        // The loft throws a sliver of shade over the cluster of bells.
        box3(u, y + 4.18f, z, .156f, .224f, d + .14f, board);
        box3(u, y + 4.43f, z, .112f, 1.58f, .71f, 0x4b2f3e);
        box3(u + s * .16f, y + 4.32f, z, .167f, .127f, .933f, trim);
        for (int k = -1; k <= 1; k += 2) {
            float side = z + k * (d - .33f);
            limb((V){u, y + .48f, side}, (V){u, y + 4.22f, side}, .113f, .123f, 4, board);
            limb((V){u, y + 4.2f, side}, (V){u, y + 6.67f, z}, .113f, .113f, 4, trim);
            box3(u, y + 4.45f, z + k * .73f, .155f, 1.62f, .074f, trim);
            box3(u, y + .32f, z + k * 1.58f, .136f, 3.91f, .086f, board);
            limb((V){u, y + 1.16f, side}, (V){u, y + 2.67f, z + k * 1.61f}, .107f, .107f, 4, board);
            box3(x + 2.14f * k, y + .33f, v, .094f, 3.93f, .093f, board);
        }
        box3(u, y + .68f, z, .106f, .171f, d, board);
        for (int j = -1; j <= 1; j++) {
            float pitch = 2.61f - .24f * fabsf((float)j);
            taper(u + .11f * s, y + pitch - .061f, z + j * .75f, .347f, .314f, .102f, 7, trim);
            taper(u + .125f * s, y + pitch + .84f, z + j * .75f, .087f, .052f, .11f, 6, trim);
            limb((V){u + .125f * s, y + pitch + .91f, z + j * .75f},
                 (V){u + .125f * s, y + 4.23f, z + j * .75f}, .036f, .036f, 4, board);
            limb((V){u + .12f * s, y + pitch, z + j * .75f},
                 (V){u + .14f * s, y + pitch + .86f, z + j * .75f}, .32f, .133f, 7,
                 j < 0    ? 0xffbc43
                 : j == 0 ? 0x67cec5
                          : 0x80aeeb);
            limb((V){u + .14f * s, y + pitch - .194f, z + j * .75f},
                 (V){u + .14f * s, y + pitch + .1f, z + j * .75f}, .108f, .096f, 5, trim);
        }
        for (int i = 0; i < 5; i++) {
            float t = i * .20f, b = t + .215f;
            float height = y + 7.63f;
            float start = z + (d + .61f) * s * t, end = z + (d + .61f) * s * b;
            float top = height - 3.35f * t, bottom = height - 3.35f * b;
            quad((V){x - w - .56f, top, start}, (V){x + w + .56f, top, start},
                 (V){x + w + .56f, bottom, end}, (V){x - w - .56f, bottom, end},
                 shade(s < 0 ? 0x77404a : 0x582e49, .88f + .057f * i));
            limb((V){x - w - .56f, bottom, end}, (V){x + w + .56f, bottom, end}, .044f, .044f, 4,
                 0x492844);
        }
    }
}

// Both meshes contain a solid box from the foundation to this height.
// Visibility also uses it when a wall hides the valley beyond.
float eaveHeight(int kind) {
    switch (kind) {
    case SITE_MILL: return 6.5f;
    case SITE_BARN: return 4.46f;
    case SITE_SHELTER: return 2.91f;
    case SITE_CABIN: return 3.32f;
    default: return 0;
    }
}

static void eaves(const Waymark *m, float y, bool small) {
    float x = m->x, z = m->z, w = m->w, d = m->d;
    bool barn = m->kind == SITE_BARN, mill = m->kind == SITE_MILL,
         shelter = m->kind == SITE_SHELTER;
    Color wall = barn ? 0xb44832 : mill ? 0xc3a181 : shelter ? 0x874b3f : 0xd49152;
    Color roof = barn ? 0x734348 : mill ? 0x455775 : shelter ? 0x387880 : 0x245858;
    if (m == waymarks+LAMP_HOUSE) {
        roof=0x296493;
        wall=0xca8663;
    }
    float h = eaveHeight(m->kind);
    float top = y + h, peak = top + (mill ? 3.57f : shelter ? 2.11f : 3.1f);
    box3(x, y - 1.85f, z, w, h + 1.85f, d, wall);
    for (int s = -1; s <= 1; s += 2) {
        float side = x + s * w;
        tri((V){side, top, z - d}, (V){side, top, z + d}, (V){side, peak, z}, wall);
        float v = z + s * (d + .61f), q = z + s * d;
        quad((V){x - w - .56f, top - .25f, v}, (V){x + w + .56f, top - .25f, v},
             (V){x + w + .56f, peak, z}, (V){x - w - .56f, peak, z},
             s == 1 ? shade(roof, .78f) : roof);
        box3(x, top - .4f, v, w + .61f, .24f, .13f, 0x512e35);
        if (small)
            continue;
        limb((V){side + s * .52f, peak, z}, (V){side + s * .52f, top - .24f, v}, .19f, .16f, 4,
             0x7a3f33);
        box3(side + s * .14f, top - .12f, z, .16f, .27f, d + .29f, 0x744133);
        box3(x, y, q, 1.22f, barn ? 3.54f : 2.58f, .148f, 0x573337);
        for (int a = -1; a <= 1; a += 2) {
            float u = x + a * (w - .89f);
            box3(u, y + 1.14f, q, .56f, 1.3f, .18f, 0x482f46);
            box3(u, y + 1.27f, q, .43f, 1.02f, .209f, mill ? 0x293044 : 0xffcf5a);
            box3(u, y + 1.27f, q, .051f, 1.08f, .239f, 0x6f3635);
            box3(side, y - .34f, z + a * d, .18f, h + .53f, .18f, 0x703736);
            box3(x + a * 1.22f, y, q, .137f, barn ? 3.89f : 2.78f, .24f, 0xe8bc81);
        }
        if (barn) {
            for (int k = -1; k <= 1; k += 2)
                limb((V){x - 1.21f * k, y + .11f, q + s * .21f},
                     (V){x + 1.21f * k, y + 3.39f, q + s * .21f}, .126f, .138f, 4, 0xf1c898);
        }
        if (!shelter) {
            box3(side, top + .11f, z, .17f, 1.61f, .52f, 0x482f46);
            box3(side, top + .22f, z, .21f, 1.37f, .4f, 0xffb541);
        }
        if (mill) {
            waterDoor(side,y,z,s);
            box3(side, y + 3.43f, z, .18f, .34f, d, 0x6e3733);
            for (int k = -1; k <= 1; k++) {
                float u=side + s*.12f, b=z+k*2.34f;
                box3(u, y + 4.06f, b, .096f, 1.76f, .54f, 0x412e49);
                box3(u, y + 4.27f, b, .124f, 1.41f, .38f, 0x63738a);
                box3(u, y + 4.21f, b, .151f, 1.64f, .071f, 0x57333b);
                box3(u, y + 5.14f, b, .157f, .12f, .495f, 0x57333b);
            }
            for (int k = -1; k <= 1; k+=2)
                limb((V){side, y+.36f, z+k*d}, (V){side, y+3.5f, z+k*.92f},
                       .201f, .139f, 4, 0x824a3b);
            box3(x, y + 3.45f, q, w, .34f, .19f, 0x6e3733);
            for (int j = -2; j <= 2; j++) {
                box3(x + 1.59f * j, y + 4.21f, q, .46f, 1.61f, .23f, 0x3b3745);
                box3(x + 1.59f * j, y + 4.32f, q, .084f, 1.26f, .25f, 0xb3886b);
            }
        }
    }
    box3(x, y - .81f, z, w + .14f, 1.24f, d + .14f, 0x6c5763);
    if (!barn) {
        box3(x - w * .68f, top, z - .63f, .47f, peak - top + 1.12f, .44f, 0x94554b);
        box3(x - w * .68f, peak + .77f, z - .63f, .58f, .42f, .58f, 0x573d51);
    }
}
static void tollHouse(float x, float y, float z, bool small) {
    taper(x, y - 1, z, 1.28f, 1.02f, 5.79f, 7, 0x9f887c);
    taper(x, y + 4.79f, z, 1.55f, .52f, 2.14f, 7, 0x3c5869);
    if (!small) {
        box3(x, y + .77f, z - 1.04f, .82f, 1.52f, .21f, 0x30384c);
        for (int j = 0; j < 5; j++)
            box3(x, y + 1.08f + j * .18f, z - 1.28f, .39f + .046f * j, .031f, .042f, 0xe9cd81);
        box3(x, y + 2.91f, z, 1.63f, .16f, 1.36f, 0x715256);
        taper(x, y + 5.7f, z, .17f, .14f, 3.43f, 5, 0x78643f);
        tri((V){x, y + 9, z}, (V){x, y + 7.43f, z}, (V){x + 3.2f, y + 7.61f, z}, 0xd45436);
    }
}
static void relay(float x, float y, float z, bool small) {
    taper(x, y - .9f, z, 3.59f, 2.98f, 11.39f, 9, 0x866b6f);
    taper(x, y + 10.49f, z, 2.99f, 3.57f, 1.56f, 9, 0xcc9e77);
    taper(x, y + 12.04f, z, 3.69f, 2.12f, 2.93f, 9, 0xa44239);
    taper(x, y + 14.97f, z, 2.13f, 0, 2.81f, 9, 0x33546e);
    for (int s = -1; s <= 1; s += 2) {
        tri((V){x, y + 17, z}, (V){x + 6.12f * s, y + 21, z - .49f}, (V){x + 4.33f * s, y + 17, z},
            0xffc04c);
        tri((V){x, y + 17, z}, (V){x + 4.33f * s, y + 17, z}, (V){x, y + 14.99f, z}, 0x903b2d);
        if (!small) {
            box3(x, y, z + s * 3.37f, .89f, 3.71f, .14f, 0x35334b);
            plaque(x, y + 1.43f, z + s * 3.58f, .32f, SUNLIT);
        }
    }
    if (!small)
        for (int k = 0; k < 7; k++) {
            float a = PI * 2 * k / 7;
            taper(x + 3.04f * cosf(a), y + 7.79f, z + 3.04f * sinf(a), .37f, .33f, 1.86f, 5,
                  0x323146);
        }
}

void roadworks(const Waymark *m, float y, bool small) {
    float x = m->x, z = m->z;
    switch (m->kind) {
    case SITE_ORRERY:
        meridian(x, y, z, small);
        break;
    case SITE_WINDMILL:
        gannet(x, y, z, small);
        break;
    case SITE_MILL:
    case SITE_SHELTER:
    case SITE_CABIN:
    case SITE_BARN:
        eaves(m, y, small);
        if (m->kind==SITE_BARN) hayloft(m,y,small);
        if (m == waymarks + SHAREHOUSE)
            schoolJoinery(m, y, small);
        break;
    case SITE_TOWER:
        relay(x, y, z, small);
        break;
    case SITE_CHECKPOINT:
        tollHouse(x, y, z, small);
        break;
    }
}

static void tailWheel(V p, float angle, bool close) {
    wheel(p, 3.43f, .41f, 20, 0x6f4634);
    for (int j = 0; j < 12; j++) {
        float a = angle + j * PI / 6;
        V v = {p.x + 3.21f * sinf(a), p.y + 3.21f * cosf(a), p.z};
        if (j % 2 == 0)
            limb(p, v, .127f, .163f, 4, 0x794139);
        if (close)
            limb((V){v.x, v.y, v.z - .73f}, (V){v.x, v.y, v.z + .71f}, .33f, .33f, 4, 0x985939);
    }
    if (close)
        limb((V){p.x, p.y, p.z - 1.12f}, (V){p.x, p.y, p.z + 1.21f}, .41f, .461f, 7, COPPER);
}

void windMachines(const Game *g) {
    float t = g->poseTime * DT;
    if (g->p.works)
        irrigation(g,t);
    if (inView(waymarks[OSIER].x, waymarks[OSIER].z, 5) &&
        dist(eye.x - waymarks[OSIER].x, eye.z - waymarks[OSIER].z) < 110)
        osierLanding(g, t);
    osierSteps(g, t);
    if (inView(80, -58, 13))
        sails(80, ground(80, -58), -58, t * .457f, dist(80 - eye.x, -58 - eye.z) < 67);
    if (inView(146, 46, 10))
        tailWheel((V){146, ground(146, 46) + 3.38f, 40.86f}, g->p.works & MILL_FLOW ? .18f + .473f*t : .18f,
                  g->page == SURVEY_GLASS || dist(146 - eye.x, 46 - eye.z) < 67);
    if (inView(48, 177, 8)) {
        V m = {48, ground(48, 177) + 21.86f, 176.77f};
        float a = .55f * sinf(t * .36f);
        for (int j = 0; j < 4; j++) {
            float b = a + j * PI * .5f;
            V at = {48 + 4.88f * sinf(b), m.y + 4.88f * cosf(b), m.z};
            limb(m, at, .22f, .078f, 4, SUNLIT);
        }
        plaque(m.x, m.y, m.z - .83f, 1.72f, 0xf6932e);
        plaque(m.x, m.y, m.z - 1, 1.1f, 0xfff7ab);
    }
}
