#include "wall.h"
#include "rig.h"
#include "dungeon.h"
#include "millfront.h"

enum { SLATE_ROOF = 0x2d5361, WALNUT = 0x54323b, OAK_PLANK = 0xb86b38, LINEN = 0xffda91 };
static V up(V p, float h) {
    p.y += h;
    return p;
}
static void windmill(float h) {
    float x = -16, z = 21;
    taper(x, h - 2, z, 4.87, 4.01, 4.3, 12, 0x706372);
    taper(x, h + 2.29, z, 4.05, 2.66, 9.32, 12, 0xf1ce97);
    for (int i = 0; i < 4; i++)
        taper(x, h + 1.92f + i * 3.13f, z, 4.25f - i * .439f, 4.24f - i * .439f, .33f, 12, WALNUT);
    for (int i = 0; i < 10; ++i) {
        float a = i * PI / 5, u = sinf(a), v = cosf(a);
        limb((V){x + u * 4.23f, h + 1.36f, z + v * 4.23f},
             (V){x + u * 2.68f, h + 11.58f, z + v * 2.68f}, .14f, .112f, 5, OAK_PLANK);
        if (i % 2 == 1) {
            taper(x + u * 3.48f, h + 5.6f, z + v * 3.48f, .482f, .48f, 1.59f, 6, 0x4a3942);
            taper(x + u * 3.59f, h + 5.754f, z + v * 3.59f, .406f, .38f, 1.13f, 6, 0xffb847);
        }
    }
    // A gallery to mend the sails from, and bunting for the harvest
    const float rail = 5.15f, floor = h + 4.62f;
    for (int i = 0; i < 12; i++) {
        float a = i * PI / 6, b = a + PI / 6;
        V p = {x + rail * sinf(a), floor, z + rail * cosf(a)}, q = {x + rail * sinf(b), floor, z + rail * cosf(b)};
        V u = {x + 3.4f * sinf(a), floor, z + 3.4f * cosf(a)}, v = {x + 3.4f * sinf(b), floor, z + 3.4f * cosf(b)};
        quad(u, p, q, v, i & 1 ? OAK_PLANK : 0xa65e33);
        V drop = {0, -.17f, 0};
        quad(p, q, addV(q, drop), addV(p, drop), WALNUT);
        quad(addV(u, drop), addV(p, drop), addV(q, drop), addV(v, drop), 0x3d2630);
        linkBeam(p, up(p, .95f), .06f, .05f, 4, WALNUT);
        linkBeam(up(p, .92f), up(q, .92f), .05f, .05f, 4, OAK_PLANK);
        linkBeam(up(p, .5f), up(q, .5f), .03f, .03f, 3, OAK_PLANK);
        linkBeam((V){x + 3.7f * sinf(a), floor - 1.5f, z + 3.7f * cosf(a)}, (V){x + 4.95f * sinf(a), floor - .1f, z + 4.95f * cosf(a)}, .08f, .08f, 4, WALNUT);
        for (int k = 0; k < 2; k++) {
            V m = up(addV(scaleV(p, .72f - .5f * k), scaleV(q, .28f + .5f * k)), .84f);
            V side = scaleV(addV(q, scaleV(p, -1)), .09f);
            tri(addV(m, side), addV(m, scaleV(side, -1)), up(m, -.34f), (Color[]){0xc94737, 0xffdb8c, 0x3f8f8a}[(i * 2 + k) % 3]);
        }
    }
    Wall front = {x, h - .1f, z - 4.3f, 0, -1, 2};
    for (int k = -1; k <= 1; k += 2)
        barrel(front, 1.75f * k, k < 0 ? 0x8a5a34 : 0xa06b3a);
    box3(x, h - .58, z - 4.08, 1.01, 3.51, .31, WALNUT);
    box3(x, h + .06, z - 4.35, .834, 2.616, .119, OAK_PLANK);
    for (int i = 0; i < 2; i++)
        box3(x, h + .61 + i * 1.46f, z - 4.52, .934, .177, .09, 0x533b48);
    taper(x, h + 11.53f, z, 3.86, 3.72, .39, 12, WALNUT);
    taper(x, h + 11.91f, z, 3.71, 1.81, 2.466, 12, 0xb13733);
    taper(x, h + 14.37f, z, 1.87, .23, 2.438, 12, 0xec6431);
    taper(x, h + 16.8f, z, .172, .071, 1.781, 5, WALNUT);
    tri((V){x, h + 18.42f, z}, (V){x, h + 17.68f, z}, (V){x, h + 18.1f, z + 2.11f}, 0xffc340);
    limb((V){x + 2, h + 9.5f, z}, (V){x + 5.6f, h + 9.5f, z}, .466, .44, 8, WALNUT);
}
static V blade(float h, float a, float dist, float across) {
    return (V){-10.47f, h + 9.5f + dist * sinf(a) + across * cosf(a),
               21 + dist * cosf(a) - across * sinf(a)};
}
static void sails(float turn, float h) {
    for (int i = 0; i < 4; ++i) {
        float a = turn + PI * .5f * i;
        limb(blade(h, a, 0, 0), blade(h, a, 8.43f, 0), .194f, .11f, 5, WALNUT);
        limb(blade(h, a, 2, 1.16f), blade(h, a, 8.33f, 1.58f), .09f, .077f, 4, 0x714040);
        for (int k = 0; k < 6; ++k) {
            float r = 2 + k * 1.052f, m = 1.16f + k * .07f;
            V p = blade(h, a, r, 0), q = blade(h, a, r, m);
            quad(p, q, blade(h, a, r + 1.044f, m + .07f), blade(h, a, r + 1.044f, 0),
                 k == 5 || k == 0 ? 0xc94737
                 : k % 2          ? 0xffdb8c
                                  : 0xffeabd);
            limb(p, q, .062, .054, 4, OAK_PLANK);
        }
    }
    limb((V){-10.62f, h + 9.5f, 21}, (V){-10.11f, h + 9.5f, 21}, .733f, .529f, 10, 0xe49737);
}

static void millHouse(void) {
    const float x = 9, z = 28;
    box3(x, -1, z, 4.05, 2.79, 4.48, 0x606574);
    box3(x, 1.77, z, 4.03, 5.26, 4.381, 0xe4ba83);
    for (int j = -1; j <= 1; j += 2) {
        float X = x + 3.997f * j;
        for (int i = -2; i <= 2; ++i) {
            box3(X, 1.31, z + 2.143f * i, .226f, 6.16f, .184f, WALNUT);
            box3(x + 1.97f * i, 1.67, z + j * 4.34f, .178f, 5.433f, .203f, WALNUT);
        }
        for (int k = 0; k < 2; k++) {
            box3(x + 2.76f * j, 2.38f + k * 2.806f, z - 4.397f, .68, .975, .197, 0x503041);
            box3(x + 2.76f * j, 2.476f + k * 2.806f, z - 4.52f, .526, .742, .182, 0xffce80);
        }
        for (int i = 0; i < 3; i++)
            box3(x, 1.65f + i * 2.57f, z, 4.25f, .384f, 4.53f, WALNUT);
        for (int k = 0; k < 6; k++) {
            float lo = 4.92f - k * .82f, hi = lo - .842f, y = 6.97f + k * .652f;
            V a = {x + lo * j, y, z - 5.1f}, b = {x + lo * j, y, z + 5.1f},
              c = {x + hi * j, y + .709f, z + 5.1f}, d = {x + hi * j, y + .709f, z - 5.1f};
            quad(a, b, c, d, shade(SLATE_ROOF, 1 + k * .109f));
            limb(a, d, .14f, .12f, 5, WALNUT);
            limb(b, c, .14f, .12f, 5, WALNUT);
        }
        float wallZ = z + j * 4.429f;
        tri((V){x - 4, 6.96f, wallZ}, (V){x, 10.88f, wallZ}, (V){x + 4, 6.96f, wallZ}, 0xc28555);
        box3(x, 7.02f, wallZ, .182f, 3.72f, .16f, WALNUT);
    }
    box3(x, 10.85f, z, .263, .134, 5.29, 0xeab452);
    box3(x, 0, z - 4.52f, 1.073, 3.322, .244, WALNUT);
    box3(x, 0, z - 4.79f, .817, 2.93, .15, 0x416775);
    box3(x, 3.33f, z - 5.09f, 1.468, .264, 1.024, SLATE_ROOF);
    for (int i = 0; i < 4; ++i)
        box3(x, -.19f, z - 6.487f + i * .35f, 1.35, .32f + i * .133f, .184, 0xb19a87);
    limb((V){6, 3, 28}, (V){1.336, 3, 28}, .413, .426, 10, WALNUT);
    // Flowers, sacks, and a beam to haul them up by
    static const Color asters[2] = {0x7fa8f0, 0xfff0d4};
    Wall front = {x, 0, z - 4.5f, 0, -1, 4}, back = {x, 0, z + 4.38f, 0, 1, 4}, bank = {x + 4.05f, 0, z, 1, 0, 4.4f};
    for (int k = 0; k < 4; k++)
        windowBox(front, (k & 1 ? 2.76f : -2.76f), k < 2 ? 2.4f : 5.2f, .6f, 0x416775, asters, 9 + k);
    for (int i = 0; i < 2; i++)
        for (int j = -1; j <= 1; j += 2) {
            farPane(back, 1.97f * j * 1.5f, 2.5f + 2.6f * i, .42f, 0x416775, false);
            farPane(bank, 1.07f + 2.143f * (j > 0 ? 0 : -1), 2.4f + 2.6f * i, .46f, 0x416775, false);
        }
    vine(bank, 3.3f, 5.6f, -.4f, 0x7fa8f0, 31);
    plinth((Wall){x, 1.2f, z - 4.44f, 0, -1, 4.05f}, 11);
    plinth((Wall){x, .7f, z + 4.42f, 0, 1, 4.05f}, 17);
    limb((V){x, 9.1f, z - 4.3f}, (V){x, 9.1f, z - 6.1f}, .13f, .1f, 5, WALNUT);
    limb((V){x, 9.05f, z - 5.8f}, (V){x, 6.3f, z - 5.8f}, .025f, .025f, 3, 0xd8b98a);
    taper(x, 5.5f, z - 5.8f, .36f, .3f, .7f, 6, 0xd9c08d);
    taper(x, 6.2f, z - 5.8f, .3f, .08f, .22f, 6, 0xc7ab76);
    for (int i = 0; i < 3; i++) {
        V p = pt(bank, -1.3f + .55f * i, .02f, .36f);
        p.y = countryGround(BELLWATER, p.x, p.z) - .05f;
        linkBeam(p, up(p, .5f), .27f, .24f, 5, 0xd9c08d);
        linkBeam(up(p, .5f), up(p, .7f), .24f, 0, 5, 0xc7ab76);
    }
}
static V spoke(float x, float a, float r) {
    return (V){x, 3.012f + r * sinf(a), 28 + r * cosf(a)};
}
static void paddles(float angle) {
    for (int k = 0; k < 14; k++) {
        float a = k * PI / 7 + angle, b = a + PI / 7;
        for (int j = 0; j < 2; ++j) {
            float x = 1.87f + j * 2.34f;
            limb(spoke(x, a, .2f), spoke(x, a, 3.52f), .126f, .108f, 4, WALNUT);
            limb(spoke(x, a, 3.51f), spoke(x, b, 3.51f), .213f, .208f, 5, OAK_PLANK);
        }
        quad(spoke(1.66f, a, 3.84f), spoke(4.43f, a, 3.84f), spoke(4.43f, a, 3.04f),
             spoke(1.66f, a, 3.04f), k % 2 ? 0x985242 : 0x7c4735);
    }
}
#if defined(DF_IOS_PORT)
static V deckAt(float x,float z,float h) {
    return (V){x,bellwaterDeck(x)+h,z};
}
// Cross planks with worn arrises, a pair of iron fasteners and a
// continuous dark stringer visible through the gaps. The last four
// planks on either end fall away into the road.
static void deckBoard(int i) {
    static const Color oak[]={0xa96944,0xb7784f,0xb16f46,0xa56846,0xaa7048,0xb6744b,0xad704b};
    Color wood=oak[(i*5+i/7)%COUNT(oak)];
    float x=(i-15.5f)*.47f;
    V rim[4],top[4],bottom[4];
    for (int k=0;k<4;k++) {
        int s=k==1 || k==2 ? 1 : -1, t=k>=2 ? 1 : -1;
        top[k]=deckAt(x+.216f*s,12+2.14f*t,0);
        rim[k]=deckAt(x+.229f*s,12+2.16f*t,-.016f);
        bottom[k]=up(rim[k],-.278f);
    }
    quad(top[0],top[1],top[2],top[3],shade(wood,1.19f));
    for (int k=0;k<4;k++) {
        int j=(k+1)&3;
        quad(rim[k],rim[j],top[j],top[k],shade(wood,k==1 ? 1.11f : .9f));
        quad(bottom[k],bottom[j],rim[j],rim[k],shade(wood,k%2 ? .65f : .84f));
    }
    quad(bottom[3],bottom[2],bottom[1],bottom[0],shade(wood,.55f));
    for (int s=-1;s<=1;s+=2) {
        float z=12+s*1.797f;
        quad(deckAt(x-.043f,z,.006f),deckAt(x,z-.053f,.006f),
             deckAt(x+.043f,z,.006f),deckAt(x,z+.053f,.006f),0x755349);
    }
}
#endif
static void riverBridge(void) {
#if defined(DF_IOS_PORT)
    for (int i=0;i<32;i++) deckBoard(i);
    for (int j=-1;j<=1;j+=2)
        box3(0,-.203f,12+j*1.797f,6.26f,.257f,.156f,WALNUT);
#else
    for (int i = 0; i < 24; i++) {
        float x = -5.405f + .47f * i;
        box3(x, -.058f, 12, .226f, .328f, 2.16f, i % 2 ? 0xa36640 : 0xb06f49);
    }
#endif
    for (int j = -1; j <= 1; j += 2) {
        for (int i = -3; i <= 3; i++) {
            if (!i)
                continue;
            box3(i * 1.674f, -1, 12 + j * 2.081f, .132, 2.398, .137, WALNUT);
            taper(i * 1.674f, 1.394f, 12 + j * 2.081f, .21, .013, .453, 5, 0xffbf54);
        }
        for (int k = 0; k < 2; k++)
            box3(0, .692f + k * .487f, 12 + j * 2.081f, 5.36, .094f, .105f, WALNUT);
    }
}
void watercourse(const Game *g);
void gorge(void);
static void heron(void) {
    float h = countryGround(WINDMERE, 0, 62);
    taper(0, h - .46f, 62, 1.02f, .72f, 1.14f, 8, 0x6a6471);
    taper(0, h + .67f, 62, .86f, .831f, .185f, 8, 0xffc969);
    for (int i = -1; i <= 1; i += 2) {
        float x = .19f * i;
        limb((V){x, h + .84f, 62}, (V){x, h + 1.68f, 62.31f}, .067, .082, 5, 0x8c6454);
        limb((V){x, h + 1.68f, 62.31f}, (V){x, h + 2.07f, 62}, .091, .084, 5, 0xaf8062);
        limb((V){x * 1.31f, h + 2.339f, 61.95f}, (V){x * 1.28f, h + 2.124f, 63.41f}, .341, .042, 6,
             0x57778e);
    }
    limb((V){0, h + 2.145f, 61.61f}, (V){0, h + 2.182f, 62.739f}, .379, .319, 7, 0xd9e0cf);
    limb((V){0, h + 2.118f, 61.716f}, (V){0, h + 2.942f, 61.938f}, .296, .161, 6, 0xffeccc);
    limb((V){0, h + 2.941f, 61.938f}, (V){0, h + 3.768f, 61.36f}, .167, .134, 6, 0xffeccc);
    limb((V){0, h + 3.667f, 61.66f}, (V){.109f, h + 3.744f, 61.139f}, .166, .184, 7, 0xecce8f);
    limb((V){.108f, h + 3.733f, 61.152f}, (V){.811f, h + 3.36f, 60.31f}, .141, .01, 5, 0xd8873f);
}
void countryBuildings(int area) {
    if (area == WINDMERE) {
        heron();
        windmill(countryGround(area, -16, 21));
        callFront(WIND_MILL);
        // Water is below the bank. The sloping terrain masks the outline.
        box3(-10, -.58f, -10, 12, .51, 8, 0x3b9091);
    } else {
        millHouse();
        riverBridge();
        gorge();
        innHouse();
        callFront(SOCK_MILL);
    }
}
void countryMotion(const Game *g) {
    float t = g->poseTime * DT;
    if (g->p.area == WINDMERE) {
        if (inView(-16, 21, 13)) {
            float h = countryGround(WINDMERE, -16, 21);
            sails(sailTurn(g->poseTime), h);
            flourHoist(g, h);
        }
        for (int i = 0; i < 38; ++i) {
            float a = i * 2.4f, r = 3 + .193f * i;
            float x = -10 + cosf(a) * r, z = -10 + sinf(a) * r * .61f;
            float w = .24f + .144f * sinf(t * 2 + i);
            quad((V){x - w, -.045f, z}, (V){x, -.04f, z - .04f}, (V){x + w, -.045f, z},
                 (V){x, -.043f, z + .045f}, 0x9bd7bb);
        }
    } else {
        if (inView(4, 28, 6))
            paddles(g->paddle);
        washingLine(g);
        watercourse(g);
        innYard(g);
    }
}
