#include "glasswork.h"

enum {
    BLUISH_LEAD = 0x383751,
    VIOLET_SLATE = 0x504975,
    DEEP_WATER = 0x2b667d,
    MELT_WATER = 0x59cbdd,
    MILK_GLASS = 0xc7f3ec,
    ROSE_LIGHT = 0xf3736e,
    MARIGOLD = 0xffc654,
    LAMP_GLOW = 0xfff2ad
};
static void arch(float x, float z, int normal, Color colour) {
    Face f = {x, z, 0, normal};
    lancet(&f, 0, 0, .452f, .988f, 1.818f, true, 0x1e1a32);
    archBand(&f, 0, 1.817f, .487f, .99f, .217f, true, colour);
    for (int j = 0; j < 3; ++j)
        slab(&f, 0, .005f + .057f * j, .523f, .92f, .051f, .519f - .131f * j,
             j == 2 ? colour : 0x877895);
    for (int s = -1; s <= 1; s += 2) {
        slab(&f, s * 1.103f, 0, .425f, .116f, 1.806f, .145f, colour);
        for (int j = 0; j < 3; ++j)
            plate(&f, s * 1.099f, .148f + .638f * j, .577f, .117f, .083f, BLUISH_LEAD);
    }
}
static V ray(V hub, float r, float a) {
    return add(hub, (V){sinf(a), cosf(a), 0}, r);
}
// A leaded rosette, the iron wheel and its reflection share a profile.
static void roseWheel(V centre, float size, float a, Color rim, Color pane, int n) {
    for (int i = 0; i < n; ++i) {
        float b = a + i * 2 * PI / n, c = a + (i + 1) * 2 * PI / n;
        linkBeam(ray(centre, size, b), ray(centre, size, c), size * .059f, size * .059f, 5, rim);
        if (i % 2 == 0)
            linkBeam(centre, ray(centre, size, b), size * .039f, size * .032f, 5, rim);
        else {
            V u = ray(centre, size * .85f, b);
            linkBeam(u, ray(centre, size * .328f, b - .28f), .105f * size, .042f * size, 5, pane);
            linkBeam(u, ray(centre, size * .328f, b + .28f), .105f * size, .042f * size, 5, pane);
        }
    }
    ball(centre, size * .179f, pane);
}
static void gallery(int area) {
    const float w = places[area].width, d = places[area].depth;
    bool upper = area == CHOIR_LOFT, low = area == SOUNDING_WELL;
    Color ground = upper ? 0x806374 : low ? 0x395368 : 0x716784;
    box3(0, -.41f, 0, w, .387f, d, BLUISH_LEAD);
    flagstones(w, d, 1.547f, ground, 672, 99, 99);
    const Lining shell = {upper ? 0x816070 : 0x57567a, low ? 0x364363 : VIOLET_SLATE, 0xa899a8,
                          0xdb986a};
    float h = low ? 4.622f : 6.828f;
    barrelVault(w, d, h - .073f, 3.15f, 5, 0x303457, 0x9294b6, !upper);
    for (int k = 0; k < 4; k++) {
        Face f = inside(k, w, d);
        int skip = k < 2 ? 0 : 31;
        linedWall(&f, k < 2 ? d : w, h, 5, skip, &shell);
        if (k < 2) {
            for (int i = -2; i <= 2; i++) {
                float x = d * i * .395f;
                Color c = low ? i % 2 ? MELT_WATER : BANK_TEAL : i % 2 ? 0x9dccf0 : 0xf0ae74;
                lancet(&f, x, 1.251f, .36f, .721f, 1.551f, true, c);
#if defined(__APPLE__)
                V pane=upon(&f,x,1.251f,.369f);
                dfInteriorWindow(pane.x,pane.y,pane.z,f.nx,f.nz,.721f,1.551f,DFPointed,c);
#endif
                archBand(&f, x, 2.794f, .393f, .758f, .085f, true, MILK_GLASS);
                slab(&f, x, 1.221f, .388f, .059f, 2.265f, .041f, BLUISH_LEAD);
                plate(&f, x, 1.996f, .446f, .719f, .089f, BLUISH_LEAD);
            }
        } else {
            for (int s = -1; s <= 1; s += 2)
                slab(&f, s * 7.913f, .05f, .251f, .187f, h, .218f, MILK_GLASS);
        }
    }
}
static void noblePipe(V a, V b) {
    linkBeam(a, b, .157f, .163f, 7, TARNISH);
    for (int j = 0; j < 3; j++) {
        float t = .124f + .39f * j;
        linkBeam(between3(a, b, t), between3(a, b, t + .032f), .187f, .189f, 7, COPPER_JAW);
    }
}
static void nave(void) {
    arch(0, -12, 1, MARIGOLD);
    arch(5.19f, 12, -1, VERDIGRIS);
    Face f = {-1.17f, 11.487f, 0, -1};
    lancet(&f, 0, .209f, .048f, 3.36f, 3.484f, true, BLUISH_LEAD);
    archBand(&f, 0, 3.693f, .122f, 3.352f, .186f, true, CHALK_ASH);
    for (int s = -1; s <= 1; s += 2) {
        slab(&f, s * 3.441f, 0, .06f, .152f, 3.77f, .27f, CHALK_ASH);
        slab(&f, s * 3.431f, 3.42f, .012f, .31f, .327f, .334f, WARM_COPPER);
    }
    // The warm bath is a gravity feed from the loft.
    taper(-4.96f, 0, 7.8f, .626f, .511f, 1.051f, 9, BANK_TEAL);
    taper(-4.96f, 1.046f, 7.8f, .61f, .654f, .139f, 9, WARM_COPPER);
    taper(-4.96f, 1.186f, 7.8f, .571f, .551f, .009f, 9, 0x99c7d5);
    noblePipe((V){-4.96f, 1.211f, 8.14f}, (V){-4.96f, 6.241f, 8.14f});
    noblePipe((V){-4.96f, 6.241f, 8.14f}, (V){-1.17f, 6.31f, 11.216f});
    roseWheel((V){-4.96f, 1.61f, 7.926f}, .391f, 0, COPPER_JAW, ROSE_LIGHT, 12);
    taper(5.46f, 0, -4.48f, .466f, .236f, 1.18f, 7, BLUISH_LEAD);
    taper(5.46f, .647f, -4.48f, .404f, .352f, .112f, 7, MARIGOLD);
    Face gate = {9.87f, -.12f, -1, 0};
    doorway(&gate, 0, .822f, 1.98f, CHALK_ASH, 0x872a45, MARIGOLD);
    sunCrest(&gate, 0, 3.576f, .613f, .535f, ROSE_LIGHT);
}
static void choir(void) {
    arch(-5.33f, -10, 1, VERDIGRIS);
    arch(5.43f, -10, 1, MARIGOLD);
    Face f = {-.42f, 9.49f, 0, -1};
    for (int i = -2; i <= 2; i++) {
        float h = 4.829f - i * i * .528f;
        lancet(&f, i * 1.47f, .676f, .016f, .672f, h, true, i % 2 ? 0x6198bf : 0xfac8a8);
#if defined(__APPLE__)
        V at=upon(&f,i*1.47f,.676f,.032f);
        dfInteriorWindow(at.x,at.y,at.z,f.nx,f.nz,.672f,h,DFPointed,i%2 ? 0x6198bf : 0xfac8a8);
#endif
        archBand(&f, i * 1.47f, h + .676f, .041f, .657f, .096f, true, COPPER_JAW);
    }
    taper(-.42f, 0, 6.41f, .96f, .73f, .9f, 8, BLUISH_LEAD);
    taper(-.42f, .893f, 6.41f, .796f, .854f, .204f, 8, TARNISH);
    taper(-.42f, 1.095f, 6.41f, .651f, .646f, .091f, 8, MARIGOLD);
    for (int s = -1; s <= 1; s += 2) {
        V post = {s * 4.817f, .02f, 9.331f};
        noblePipe(post, add(post, (V){0, 5.48f, 0}, 1));
        for (int i = 0; i < 4; i++) {
            float z = -5 + i * 3.398f;
            V lip = {s * 7.823f, 2.86f, z};
            linkBeam(lip, add(lip, (V){0, 3.951f, 0}, 1), .031f, .028f, 5, FLAX);
            rainBell(lip, .676f, 0, true);
        }
    }
    roseWheel((V){-.42f, 3.659f, 9.136f}, 1.441f, 0, BLUISH_LEAD, MILK_GLASS, 14);
}
static void well(void) {
    arch(0, -11, 1, MARIGOLD);
    Face gate = {-8.863f, -6.97f, 1, 0};
    doorway(&gate, 0, .87f, 2.08f, CHALK_ASH, 0x872a45, MARIGOLD);
    sunCrest(&gate, 0, 3.589f, .528f, .537f, ROSE_LIGHT);
    for (int s = -1; s <= 1; s += 2) {
        float x = s * 5.914f;
        taper(x, 0, .24f, .714f, .468f, .962f, 8, BLUISH_LEAD);
        taper(x, .834f, .24f, .548f, .593f, .192f, 8, COPPER_JAW);
        noblePipe((V){x, 1.222f, .583f}, (V){x, 3.721f, .583f});
        noblePipe((V){x, 3.721f, .583f}, (V){x, 3.721f, 7.971f});
        noblePipe((V){x, 3.721f, 7.971f}, (V){0, 3.721f, 7.971f});
        noblePipe((V){s * 1.287f, .02f, 7.921f}, (V){s * 1.287f, 3.719f, 7.921f});
        box3(s * 2.861f, .01f, 7.93f, 1.489f, .016f, .492f, DEEP_WATER);
    }
    taper(0, 0, 7.91f, 1.183f, .976f, .363f, 10, BANK_TEAL);
    taper(0, .363f, 7.91f, .987f, 1.006f, .111f, 10, COPPER_JAW);
    taper(0, .472f, 7.91f, .928f, .917f, .039f, 10, MELT_WATER);
    linkBeam((V){0, 2.291f, 7.91f}, (V){0, 3.73f, 7.91f}, .058f, .046f, 5, FLAX);
}
void abbeyRoom(int a) {
    if (a == KILN_YARD)
        kilnSquare();
    else {
        gallery(a);
        if (a == GLASS_ABBEY)
            nave();
        else if (a == CHOIR_LOFT)
            choir();
        else
            well();
    }
}

// Both the floor and the glass are drawn from the live traveler's tap,
// never baked into the remote cache. Keep the fork and the three nicks
// readable even without blue or red.
static void pattern(unsigned k) {
    bool warm = k & PANE_CLEAR;
    Face f = {-1.17f, 11.277f, 0, -1};
    Color a = warm ? MARIGOLD : MELT_WATER, b = warm ? 0xf58256 : 0x979efa;
    for (int i = -3; i <= 3; i++) {
        float h = 3.44f - .15f * i * i;
        lancet(&f, i * .92f, .447f, .033f, .398f, h, true, i % 2 ? a : b);
        if (warm) {
            // Letters set in lead. Two uprights in the centre pane
            // echo the middle channel of the sluice below.
            float u = i * .92f;
            for (int j = 0; j < 3; ++j) {
                float v = .68f + j * .43f;
                for (int s = -1; s <= 1; s += 2)
                    facing(&f, u + s * .133f, v, .071f, .037f, .29f, BLUISH_LEAD);
                if (i)
                    facing(&f, u, v + .114f * ((i + j + 3) % 3), .073f, .231f, .062f, BLUISH_LEAD);
            }
            facing(&f, u, 2.096f, .067f, .256f, .069f, LAMP_GLOW);
        }
    }
    roseWheel((V){-1.17f, 4.468f, 10.864f}, 1.819f, 0, MILK_GLASS, a, 16);
    // A long pool of coloured light. A wing and two branches run up
    // through the centre to the black tower with its lit windows.
    V centre = {-2.38f, .049f, .67f};
#if defined(__APPLE__)
    dfFXLight(centre.x,.32f,centre.z,5.59f,a,.74f);
    dfFXLight(-1.17f,2.64f,10.73f,6.4f,b,1.18f);
#endif
    for (int j = 0; j < 14; j++) {
        float r = j * 2 * PI / 14, t = (j + 1) * 2 * PI / 14;
        V u = add(centre, (V){3.714f * sinf(r), 0, 5.683f * cosf(r)}, 1);
        V v = add(centre, (V){3.714f * sinf(t), 0, 5.683f * cosf(t)}, 1);
        Color c = j % 2 ? a : b;
        tri3(centre, u, v, shade(c, .91f), shade(c, .65f), shade(c, .71f));
        linkBeam(u, v, .052f, .049f, 4, MILK_GLASS);
    }
    if (warm) {
        for (int i = -3; i <= 3; i++) {
            float r = .495f * i;
            V o = {-2.38f, .082f, 1.715f}, e = add(o, (V){2.837f * sinf(r), 0, 3.39f * cosf(r)}, 1);
            linkBeam(o, e, .051f, .112f, 4, LAMP_GLOW);
        }
        roseWheel((V){-4.96f, 2.35f, 8.137f}, .169f, .41f, ROSE_LIGHT, LAMP_GLOW, 8);
    } else {
        box3(-2.38f, .069f, .132f, .071f, .017f, 3.618f, BLUISH_LEAD);
        for (int i = 0; i < 3; i++) {
            float x = -3.438f + i * 1.062f;
            box3(x, .081f, -2.737f, .342f, .026f, .412f, MILK_GLASS);
            box3(x, .108f, -2.737f, .237f, .019f, .324f, DEEP_WATER);
            // From the landing these read as rooftops and lit doors.
            tri((V){x - .309f, .119f, -3.21f}, (V){x - .309f, .119f, -2.264f},
                (V){x - .619f, .119f, -2.737f}, BLUISH_LEAD);
            box3(x + .126f, .13f, -2.737f, .141f, .009f, .077f, LAMP_GLOW);
            if (i != 1)
                box3(x, .085f, -2.066f, .038f, .019f, .401f, BLUISH_LEAD);
            box3(-.74f + i * .351f, .122f, -.05f, .077f, .034f, .291f, LAMP_GLOW);
        }
        box3(-2.38f, .087f, -1.66f, 1.091f, .018f, .043f, BLUISH_LEAD);
        for (int s = -1; s <= 1; s += 2) {
            for (int j = 0; j < 3; j++) {
                V e = {-2.38f + 1.344f * s, .108f, .293f * j + .911f};
                linkBeam((V){-2.38f, .111f, j * .322f + .165f}, e, .094f, .116f, 4, MILK_GLASS);
            }
            linkBeam((V){-2.38f, .115f, 1.783f}, (V){-2.38f + s * .918f, .115f, 2.394f}, .066f,
                     .072f, 4, BLUISH_LEAD);
            box3(-2.38f + s * .918f, .095f, 2.621f, .073f, .029f, .271f, BLUISH_LEAD);
            box3(-2.38f + s * .272f, .098f, 4.096f, .189f, .019f, .599f, BLUISH_LEAD);
        }
        box3(-2.38f, .118f, 2.44f, .056f, .012f, .714f, LAMP_GLOW);
        box3(-2.38f, .079f, 4.214f, .327f, .028f, .763f, BLUISH_LEAD);
        for (int j = 0; j < 3; ++j)
            box3(-2.38f, .111f, 3.782f + j * .378f, .102f, .02f, .074f, MARIGOLD);
        taper(-.391f, .066f, -.05f, .913f, .903f, .022f, 10, ROSE_LIGHT);
    }
    if (!(k & ROSE_UNLATCHED))
        box3(9.217f, 1.043f, -.12f, .053f, .136f, 1.118f, STEP_BARK);
}
void abbeyLife(const Game *g) {
    int area = g->p.area;
    float t = g->poseTime * DT;
    unsigned k = g->p.debt;
    bool page = g->page == ABBEY_PAGE;
    int mode = page ? g->abbey.mode : -1;
    int angle = mode == ABBEY_PRISM ? g->abbey.row : pipeSetting(k, PRISM_STEP);
    int flow = mode == ABBEY_GATE ? g->abbey.row : pipeSetting(k, GUTTER_STEP);
    int rose = mode == ABBEY_ROSE ? g->abbey.row : pipeSetting(k, ROSE_STEP);
    if (area == KILN_YARD)
        yardVoices(g);
    if (area == GLASS_ABBEY) {
        pattern(k);
        roseWheel((V){5.46f, 1.347f, -4.563f}, .764f, .278f * rose, BLUISH_LEAD, ROSE_LIGHT, 14);
        for (int j = 0; j < rose; j++)
            box3(5.46f + (j - (rose - 1) * .5f) * .187f, 1.366f, -4.758f, .051f, .179f, .024f,
                 LAMP_GLOW);
    } else if (area == CHOIR_LOFT) {
        V a = {-.42f, 1.997f, 6.41f},
          b = add(a, (V){sinf(angle * 1.571f), 0, cosf(angle * 1.571f)}, .734f);
        linkBeam((V){-.42f, 1.18f, 6.41f}, a, .391f, .769f, 4, MELT_WATER);
        linkBeam(a, (V){-.42f, 2.66f, 6.41f}, .769f, .023f, 4, MILK_GLASS);
        linkBeam(a, b, .218f, .112f, 6, MARIGOLD);
        if (angle == 1) {
#if defined(__APPLE__)
            dfFXLight(a.x,a.y,a.z,4.3f,LAMP_GLOW,1.36f);
            dfFXFlare(b.x,b.y,b.z,.89f,MARIGOLD,.46f);
            dfFXLight(4.79f,1.19f,9.17f,4.86f,MARIGOLD,1.14f);
#endif
            linkBeam(a, (V){-.42f, 3.664f, 9.181f}, .082f, .161f, 5, LAMP_GLOW);
            linkBeam(b, (V){4.817f, 1.186f, 9.33f}, .067f, .081f, 5, MARIGOLD);
        }
    } else if (area == SOUNDING_WELL) {
        roseWheel((V){-5.91f, 1.287f, .013f}, .791f, flow * .412f, COPPER_JAW,
                  flow == 2 ? MELT_WATER : VERDIGRIS, 14);
        roseWheel((V){5.92f, 1.457f, .081f}, .5f, 0, MARIGOLD, angle == 1 ? LAMP_GLOW : BLUISH_LEAD,
                  12);
        for (int s = -1; s <= 1; s += 2) {
            bool lit = s == 1 ? angle == 1 : flow == 2;
#if defined(__APPLE__)
            if (lit) dfFXLight(s*4.86f,2.95f,7.67f,5.13f,s>0 ? LAMP_GLOW : MELT_WATER,1.05f);
#endif
            if (lit)
                for (int i = 0; i < 6; i++) {
                    float p = fmodf(t * .38f + i / 6.f, 1);
                    ball((V){s * (5.31f * (1 - p) + .149f), 3.551f, 7.761f}, .097f,
                         s > 0 ? LAMP_GLOW : MELT_WATER);
                }
        }
        float phase = mode == ABBEY_PROOF && g->abbey.row ? clamp(g->abbey.age * .021f, 0, 1) : 0;
        rainBell((V){0, 2.052f, 7.91f}, .997f, sinf(phase * 4 * PI) * .238f, true);
        if (flow == 2) {
            V drop = {0, .762f + phase * 1.594f, 7.37f};
            ball(drop, .149f, angle == 1 ? LAMP_GLOW : MELT_WATER);
            if (phase > 0)
                linkBeam((V){0, .552f, 7.37f}, drop, .013f, .027f, 5, MILK_GLASS);
        }
        if (!(k & ROSE_UNLATCHED))
            box3(-8.231f, 1.071f, -6.97f, .061f, .098f, 1.141f, STEP_BARK);
    }
}
static void focusGlass(V from, V at) {
    eye = from;
    yaw = atan2f(at.x - eye.x, at.z - eye.z);
    pitch = atan2f(eye.y - at.y, dist(at.x - eye.x, at.z - eye.z));
    setSightline();
}
bool abbeyCamera(const Game *g) {
    if (g->page != TALK && g->page != ABBEY_PAGE)
        return false;
    int i = g->page == TALK ? g->dialog : g->abbey.site;
    switch (i) {
    case WASH_LINE:
        // The returning traveler can see the sign of the chosen shift
        // even when the room is closed or a companion is at the door.
        focusGlass((V){5.455f, 2.121f, -.668f}, (V){9.974f, 1.642f, -.39f});
        break;
    case SEALED_KILN:
        focusGlass((V){6.918f, 1.214f, 3.877f}, (V){6.72f, .787f, 4.736f});
        break;
    case ACCOUNT_BOOK:
        focusGlass((V){-6.81f, 2.596f, 4.597f}, (V){-6.81f, .982f, 5.038f});
        break;
    case FROSTED_MAP:
        focusGlass((V){1.52f, 8.41f, .67f}, (V){-.53f, 0, .67f});
        break;
    case BATH_TAP:
        focusGlass((V){-.71f, 2.049f, 3.28f}, (V){-1.17f, 1.631f, 10.91f});
        break;
    case SIVREN:
        if (g->p.debt & ALL_THE_NAMES)
            focusGlass((V){-5.174f, 1.35f, -8.172f}, (V){-4.757f, .931f, -5.55f});
        else
            focusGlass((V){-5.493f, 1.56f, -8.071f}, (V){-5.1f, 1.079f, -5.55f});
        break;
    case MINCE:
        focusGlass((V){5.735f, 1.613f, -6.087f}, (V){5.5f, 1.126f, -4.56f});
        break;
    case ROSE_LOCK:
        focusGlass((V){4.64f, 1.845f, -7.804f}, (V){5.46f, .83f, -4.48f});
        break;
    case LEAD_PRISM:
        focusGlass((V){-1.391f, 2.906f, 1.71f}, (V){-.42f, 1.256f, 6.41f});
        break;
    case FORK_SLUICE:
        focusGlass((V){-4.937f, 1.846f, -3.41f}, (V){-5.91f, .807f, .03f});
        break;
    case WEIGHING_BELL:
        focusGlass((V){-.421f, 1.47f, 1.316f}, (V){0, .711f, 7.91f});
        break;
    case DEBT_BENCH:
        focusGlass((V){1.031f, 2.223f, -1.123f}, (V){0, .54f, 2.93f});
        break;
    default:
        return false;
    }
    abbeyLife(g);
    return true;
}
