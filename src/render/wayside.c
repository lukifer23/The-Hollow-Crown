#include "dungeon.h"

static void cairn(float x, float y, float z, bool small) {
    taper(x, y - .6f, z, .72f, .53f, .92f, 6, 0x6a5d64);
    taper(x, y + .32f, z, .52f, .4f, 2.46f, 6, 0xc2a899);
    taper(x, y + 2.78f, z, .71f, 0, .76f, 6, 0x365268);
    if (small)
        return;
    taper(x, y + 2.52f, z, .54f, .53f, .26f, 6, 0xf3b554);
    for (int j = -1; j <= 1; j += 2) {
        box3(x, y + 1.22f, z + j * .43f, .33f, .89f, .054f, 0x424457);
        for (int k = -1; k <= 1; k += 2)
            limb((V){x, y + 1.42f, z + j * .52f}, (V){x + .24f * k, y + 1.96f, z + j * .52f}, .04f,
                 .066f, 4, 0xffd470);
    }
}

static void camp(float x, float y, float z, bool small) {
    for (int s = -1; s <= 1; s += 2) {
        quad((V){x + 1.3f * s, y - .24f, z - 1.58f}, (V){x + 1.3f * s, y - .24f, z + 1.56f},
             (V){x, y + 2.12f, z + 1.56f}, (V){x, y + 2.12f, z - 1.58f},
             s < 0 ? 0xc36532 : 0xffbd5e);
        tri((V){x + 1.3f * s, y - .24f, z + 1.56f}, (V){x, y + 2.12f, z + 1.56f},
            (V){x, y - .28f, z + 1.56f}, 0x874738);
        if (!small) {
            limb((V){x + 1.39f * s, y - .35f, z - 1.48f}, (V){x - .21f * s, y + 2.49f, z - 1.48f},
                 .064f, .069f, 4, 0x513b3c);
            tri((V){x + 1.32f * s, y - .16f, z - 1.58f}, (V){x, y + 2.13f, z - 1.58f},
                (V){x + .62f * s, y + 1.64f, z - 1.96f}, 0xcb5233);
        }
    }
    if (small)
        return;
    box3(x, y + .08f, z, .94f, .13f, .8f, 0x297287);
    box3(x, y + .23f, z + .37f, .82f, .22f, .31f, 0xffe1a7);
    box3(x + .62f, y + .08f, z - 1, .39f, .54f, .25f, 0x694132);
    box3(x + .67f, y + .641f, z - 1, .29f, .02f, .25f, PEARL);
    limb((V){x + .21f, y + .83f, z - 1.13f}, (V){x + .84f, y + .83f, z - 1.13f}, .078f, .13f, 6,
         SUNLIT);
    taper(x + .55f, y + .656f, z - 1.11f, .11f, .06f, .23f, 5, BRONZE);
}
static void osier(float x, float y, float z, bool small) {
    for (int j = -1; j <= 1; j += 2) {
        box3(x + j * 1.38f, y - 2, z, .33f, j > 0 ? 5.15f : 6.74f, 1.46f, 0xc9ad84);
        box3(x, y - .74f, z + j, .99f, 1.77f, .22f, 0xb8896a);
    }
    box3(x, y + 2.49f, z, 1.74f, .76f, 1.21f, 0x704356);
    if (!small) {
        // Broken lintel of the school. Seven brass tabs on the class slate
        // echo the bookmarks in the registry, even before visiting the mill.
        for(int s=-1;s<=1;s+=2) {
            box3(x,y+1.064f,z+s*1.07f,1.186f,.102f,.29f,0x6e4038);
            box3(x,y+2.61f,z+s*1.22f,1.24f,.49f,.088f,0x205566);
            for(int i=-3;i<=3;i++) {
                float u=x+i*.304f;
                box3(u,y+2.687f,z+s*1.33f,.062f,.258f,.061f,0xffc162);
                box3(u,y+1.14f,z+s*1.099f,.131f,.091f,.131f,0xf6dc9d);
            }
            box3(x+s*1.381f,y+2.42f,z,.43f,.136f,1.51f,0xa46340);
            for(int i=0;i<7;i++) {
                float z0=z+s*(.26f+.139f*i);
                box3(x+s*1.714f,y+1.15f+.124f*i,z0,.04f,.018f,.226f,0x79513c);
            }
        }
        for(int j=-2;j<=2;j++) {
            float u=x+.55f*j;
            taper(u,y+3.206f,z+.85f,.31f,.22f,.28f,5,0x5f903a);
            limb((V){u,y+3.44f,z+.84f},(V){u+.133f,y+3.39f,z+1.36f},.055f,.059f,4,0x365c45);
            limb((V){u+.133f,y+3.39f,z+1.36f},(V){u+.082f,y+3.31f-.069f*(j*j),z+1.43f},.056f,.017f,5,0x52863a);
        }
    }
    // Sunk rooms just offshore, well inside the deep water.
    for (int k = 0; k < 3; k++) {
        float u = x - 10 + k * 8, v = z - 14 - 3 * (k % 2);
        box3(u, -1, v, 2.41f, 2.81f, 2.34f, 0xb8917a);
        taper(u, 1.81f, v, 3.48f, 0, 2.89f, 5, 0x3d7178);
        box3(u + .9f, 2, v, .32f, 2.14f, .3f, 0x633644);
        if (!small)
            for (int a = -1; a <= 1; a += 2)
                for (int b = -1; b <= 1; b += 2) {
                    box3(u + a, 0, v + 2.34f * b, .47f, 1.33f, .128f, 0x333048);
                    box3(u + a, 0, v + 2.34f * b, .071f, 1.33f, .14f, 0xbe974b);
                }
    }
    if (!small) {
        float h = ground(x, 37);
        for (int i = 0; i < 7; i++)
            taper(x + .58f, h - .1f, 37.24f + i * .64f, .1f, .07f, .54f, 5, 0x477c93);
        limb((V){x + .58f, h + .44f, 37.24f}, (V){x + .58f, y + 1.4f, z - 1.2f}, .046f, .046f, 4,
             0x47bada);
    }
}
// The punt ran aground with its school shoes still under the benches.
// A shallow bow and a split stern leave room for the ferryman's lamp.
static void punt(float x, float y, float z, bool small) {
    box3(x, y + .214f, z, 1.33f, .205f, .768f, 0x815340);
    for (int s = -1; s <= 1; s += 2) {
        box3(x, y + .212f, z + .909f * s, 1.311f, .778f, .135f, 0x89453c);
        box3(x, y + .971f, z + .909f * s, 1.318f, .072f, .151f, 0xc78848);
        for (int end = -1; end <= 1; end += 2) {
            V a = {x + 1.31f * end, y + .218f, z + .763f * s};
            V b = {x + 1.31f * end, y + 1.006f, z + 1.045f * s};
            V c = {x + 2.12f * end, y + 1.301f, z};
            V d = {x + 1.86f * end, y + .257f, z};
            quad(a, b, c, d, 0x993b34);
            tri(a, d, (V){x + 1.31f * end, y + .21f, z}, 0x75413e);
            limb(b, c, .073f, .121f, 5, 0xd59c57);
        }
        if (small)
            continue;
        for (int j = 0; j < 3; j++) {
            float v = y + .292f + .238f * j;
            box3(x, v, z + 1.045f * s, 1.29f, .053f, .013f, j == 0 ? 0x522d3a : 0xb46140);
        }
        for (int j = -1; j <= 1; j += 2)
            box3(x + j * .975f, y + .312f, z + 1.064f * s, .061f, .653f, .036f, 0x5e5553);
        box3(x, y + .354f, z + 1.072f * s, .526f, .571f, .026f, 0xd88c3f);
        box3(x, y + .406f, z + 1.099f * s, .481f, .469f, .017f, 0x174356);
        box3(x + s * .904f, y + .812f, z, .178f, .074f, .776f, 0x905239);
        limb((V){x - 1.306f, y + .77f, z + .562f * s}, (V){x + 1.53f, y + 1.214f, z - .59f * s},
             .064f, .092f, 5, 0xd3a357);
        box3(x + 1.636f, y + 1.183f, z - .59f * s, .36f, .092f, .13f, 0xbb7c44);
    }
    taper(x - 1.61f, y + .221f, z, .102f, .051f, 1.81f, 6, 0x533e41);
    taper(x - 1.61f, y + 2.014f, z, .171f, .173f, .118f, 6, 0xb77538);
    taper(x - 1.61f, y + 2.119f, z, .141f, .095f, .287f, 6, 0x28606b);
    taper(x - 1.61f, y + 2.387f, z, .189f, .017f, .208f, 6, 0xb86136);
    if (!small)
        for (int n = 0; n < 7; ++n) {
            float u = x + (n - 3) * .422f;
            for (int foot = -1; foot <= 1; foot += 2)
                box3(u + foot * .075f, y + .416f, z + .11f, .064f, .138f, .155f,
                     n % 2 ? 0xf5a24a : 0x55a9ae);
        }
}
static void wreck(float x, float y, float z, bool small) {
    float w = .92f, d = 1.93f;
    box3(x, y + .27f, z, w, .19f, d, 0x815340);
    for (int s = -1; s <= 1; s += 2) {
        box3(x + s * w, y + .45f, z, .17f, .58f, d, 0x346788);
        box3(x, y + .45f, z + s * d, w, .57f, .156f, 0x79504a);
        if (small)
            continue;
        for (int a = -1; a <= 1; a += 2)
            limb((V){x + .82f * s, y + .34f, z + 1.34f * a},
                 (V){x + 1.27f * s, y + .34f, z + 1.34f * a}, .57f, .57f, 7, 0x493543);
        limb((V){x + s * .88f, y + .91f, z - 1.9f}, (V){x - .45f, y + 1.87f, z + 1.96f}, .12f, .17f,
             5, 0x276584);
        box3(x + s * .43f, y + .46f, z, .418f, .7f, .47f, 0xd0984c);
    }
}
static void canopyMark(float x, float y, float z, bool small, bool root) {
    taper(x, y - .76f, z, 2.43f, .87f, 11.47f, 8, root ? 0x443749 : 0x714238);
    for (int j = 0; j < 6; j++) {
        float s = sinf(j * 2.4f), c = cosf(j * 2.4f);
        V u = {x + 4.25f * s, y + 10 + j * .69f, z + 4.25f * c};
        limb((V){x, y + 3.84f, z}, u, 1.1f, .49f, 5, 0x624047);
        if (root) {
            limb(u, (V){u.x + 1.82f * s, y + 14.35f, u.z + c * 2.64f}, .69f, 0, 5, 0x483c59);
            if (!small)
                taper(u.x, u.y - .14f, u.z, .76f, .17f, .43f, 6, 0x49d6c3);
        } else {
            taper(u.x, u.y - 2, u.z, 1.72f, 4.34f, 2.23f, 6, j % 2 ? 0xaf6039 : 0xd65d36);
            taper(u.x, u.y + .23f, u.z, 4.34f, .71f, 3.07f, 6, j % 2 ? 0xd85a36 : 0xffad3b);
        }
        if (!small)
            limb((V){x, y + .85f, z}, (V){x + 2.66f * s, y - .21f, z + c * 2.66f}, .51f, .17f, 5,
                 0x704839);
    }
    if (!small) {
        for (int i = 0; i < 11; i++)
            taper(x, y + .76f + .27f * i, z, 2.242f - .037f * i, 2.236f - .037f * i, .058f, 8,
                  root ? 0x37909a : 0xaf8051);
        if (root)
            taper(x, y + 1.63f, z - 2.07f, .28f, .26f, .56f, 5, MOONLIT);
    }
}
static void relic(int kind, float x, float y, float z, bool small) {
    if (kind == SITE_KILN || kind == SITE_BEES) {
        float s = kind == SITE_KILN ? 2.26f : 1.17f;
        Color c = kind == SITE_KILN ? 0x75555a : 0xd0912d;
        taper(x, y - .37f, z, s * 1.19f, .57f * s, 2 * s, 8, c);
        taper(x, y - .37f + 2 * s, z, .57f * s, .31f * s, .63f * s, 8, shade(c, 1.25f));
        if (!small) {
            for (int k = 1; k < 7; k++)
                taper(x, y + (.246f * k - .21f) * s, z, (1.26f - k * .082f) * s,
                      (1.23f - k * .082f) * s, .066f * s, 8, shade(c, .63f));
            box3(x, y + .06f, z - .91f * s, .42f * s, .78f * s, .18f * s, 0x302437);
            if (kind == SITE_KILN)
                taper(x, y + .11f, z - 1.09f * s, .54f, 0, .36f, 5, 0xff692b);
            else {
                // Low earthen mouth to the east and five hollow reeds.
                limb((V){x+.83f,y+.57f,z+.48f}, (V){x+1.1f,y+.57f,z+.68f}, .31f,.28f,7,0x372843);
                for (int k=-2; k<=2; ++k) {
                    float u=x+.98f+.134f*k, v=z+.72f-.155f*k;
                    float h=1.5f+.199f*k;
                    taper(u,y-.12f,v,.104f,.092f,h,7,k%2 ? 0x62a37f:0xfac65d);
                    taper(u,y+h-.136f,v,.121f,.118f,.075f,7,0x882e38);
                    taper(u,y+h-.052f,v,.083f,.08f,.011f,7,0x312739);
                    taper(u,y+.94f,v,.114f,.118f,.097f,7,0x28647a);
                }
            }
        }
        return;
    }
    if (kind == SITE_ARCH) {
        taper(x, y - .61f, z, 1.21f, .81f, 6.39f, 6, 0x958084);
        box3(x, y + 5.21f, z, 2.41f, .84f, .94f, 0xcbaf8b);
        wheel((V){x + 3.16f, y + 3.52f, z}, 3.21f, .5f, 16, 0x86cee1);
        return;
    }
    for (int s = -1; s <= 1; s += 2) {
        float u = x + .68f * s;
        taper(u, y - .46f, z, .79f, .56f, 4.1f, 7, 0x8f7c83);
        taper(u, y + 3.61f, z, .86f, .35f, 1.17f, 6, 0x467488);
        box3(u, y + 3.71f, z - .57f, .29f, .47f, .24f, 0x292338);
        taper(u, y + 4.78f, z, .39f, 0, 1.17f, 6, 0xffc658);
    }
}

void wayside(int i, int j, bool small) {
    amberPage(i, j, small);
    fingerposts(i, j, small);
    watchPage(i, j, small);
    tidePage(i, j, small);
    bellWire(i, j, small);
    if (!small)
        cartLine(i, j);
    for (int n = 0; n < NMARKS; ++n) {
        const Waymark *m = waymarks + n;
        float x = m->x, z = m->z;
        if (blockX(x) != i || blockZ(z) != j)
            continue;
        float y = ground(x, z);
        if (n >= LAUREL_POST) {
            watchMark(n, y, small);
            continue;
        }
        if (n >= PASS_BOWL) {
            shoreSite(n,y,small);
            continue;
        }
        if (n >= BELL_CUT) {
            bellcutSite(n, y, small);
            continue;
        }
        switch (m->kind) {
        case SITE_DRYBRIDGE:
        case SITE_FALLS:
            break;
        case SITE_MARKER:
            cairn(x, y, z, small);
            break;
        case SITE_CAMP:
            camp(x, y, z, small);
            break;
        case SITE_RUIN:
            osier(x, y, z, small);
            break;
        case SITE_WAGON:
            wreck(x, y, z, small);
            break;
        case SITE_SKIFF:
            punt(x, y, z, small);
            break;
        case SITE_BEECH:
        case SITE_ROOT:
            canopyMark(x, y, z, small, m->kind == SITE_ROOT);
            break;
        case SITE_KILN:
        case SITE_BEES:
        case SITE_ARCH:
        case SITE_STATUE:
            relic(m->kind, x, y, z, small);
            break;
        default:
            roadworks(m, y, small);
            break;
        }
    }
}

void countryLife(const Game *g) {
    spray(g);
    windMachines(g);
    towpathLights(g);
    tippet(g);
    schoolLight(g, false);
    schoolyard(g);
    procession(g);
    gannetFlock(g);
    workScene(g);
}
