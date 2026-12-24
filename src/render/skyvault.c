#include "dungeon.h"

// The vault has a constant cross slope. The endpoints of every horizontal
// course include the exact breaks in the slope used by feet and camera.
void skyStrip(int a, float x, float w, float z0, float z1, float lift, Color c) {
    float h0 = surface(a, x, z0) + lift, h1 = surface(a, x, z1) + lift;
    quad((V){x - w, h0, z0}, (V){x + w, h0, z0}, (V){x + w, h1, z1}, (V){x - w, h1, z1}, c);
}
static void blocks(int a, float start, float end, int courses, Color floor) {
    float r = places[a].width / 16;
    for (int iz = 0; iz < courses; iz++) {
        float z = start + (end - start) * iz / courses,
              z1 = start + (end - start) * (iz + 1) / courses;
        for (int ix = -8; ix < 8; ix++) {
            float x = (2 * ix + 1) * r;
            float tone = 1 + .038f * ((ix * ix + 3 * iz + 49) % 7) -
                         .33f * powf(fabsf(x) / places[a].width, 2);
            if (a == EMBER_RISE && iz % 3 == 2)
                tone *= .89f;
            skyStrip(a, x, r - .019f, z + .02f, z1 - .02f, 0, shade(floor, tone));
        }
        skyStrip(a, 0, places[a].width, z, z1, -.028f, BASALT);
        if (surface(a, 0, z1) != surface(a, 0, z)) {
            // Lead nosings describe the rise without a second stair collider.
            skyStrip(a, 0, places[a].width, z, z + .058f, .012f, 0xb88263);
            for (int j = -1; j <= 1; j += 2) {
                float x = j * (a == ORRERY ? 3.05f : 9.4f);
                skyStrip(a, x, .134f, z, z1, .018f, BRONZE);
                skyStrip(a, x, .042f, z, z1, .032f, SUNLIT);
            }
        }
    }
}

static void hallShell(int a) {
    Place p = places[a];
    float w = p.width, d = p.depth;
    bool sky = a == ORRERY, fire = a == EMBER_RISE, post = a == POST_LOFT;
    Color floor = a == NIGHT_ROOM ? 0x424276
                  : a == MERIDIAN ? 0x394168
                  : a == HOURWELL ? 0x355a66
                  : sky           ? 0x414971
                  : fire          ? 0x79525a
                  : post          ? 0x544362
                                  : 0x2a566b;
    Color high = a == NIGHT_ROOM ? 0x28204d
                 : a == MERIDIAN ? 0x282447
                 : a == HOURWELL ? 0x263f50
                 : sky           ? 0x342f57
                 : fire          ? 0x573447
                 : post          ? 0x362b4a
                                 : 0x243d59;
    Color lamp = a == NIGHT_ROOM ? 0xffaf73
                 : a == MERIDIAN ? 0xff886e
                 : a == HOURWELL ? 0xffcd77
                 : fire          ? 0xff9f62
                 : post          ? 0xf8ca8e
                                 : 0x89f6e3;
    float top = vaultRoof(a);
    if (a == NIGHT_ROOM) {
        blocks(a, -d, 0, 8, floor);
        blocks(a, 0, 4, 8, floor);
        blocks(a, 4, d, 5, floor);
    } else if (sky || fire) {
        float low = sky ? 3.5f : -5, highZ = sky ? 11.5f : 10;
        blocks(a, -d, low, sky ? 10 : 6, floor);
        blocks(a, low, highZ, sky ? 12 : 18, floor);
        blocks(a, highZ, d, sky ? 3 : 4, floor);
    } else
        blocks(a, -d, d, 16, floor);

    // Vaulted dark ceiling, crossing ribs and a brass horizon.
    for (int j = -1; j <= 1; j += 2) {
        float x = w * j, z = d * j;
        if (a == NIGHT_ROOM) {
            box3(x + j * .18f, -.12f, 0, .18f, top + .25f, d + .15f, high);
            box3(0, -.12f, z + j * .18f, w, top + .25f, .18f, shade(high, 1.1f));
        } else
            vaultWall(a, j, w, d, top, high);
        quad((V){x, top, -d}, (V){x, top, d}, (V){0, top + 3, d}, (V){0, top + 3, -d}, 0x161934);
        tri((V){-w, top, z + .01f * j}, (V){w, top, z + .01f * j}, (V){0, top + 3, z + .01f * j}, BASALT);
        for (int i = 0; i < 3; i++) {
            float y = top - .38f - i * .447f;
            box3(x - .077f * j, y, 0, .127f, .1f, d, i == 1 ? SUNLIT : BRONZE);
            box3(0, y, z - .061f * j, w, .1f, .127f, i == 1 ? SUNLIT : BRONZE);
        }
        for (int i = -2; i <= 2; i++) {
            float u = i * .443f * w;
            if (i) {
                float h = surface(a, 0, z);
                box3(u, h, z, .184f, top - h, .243f, shade(high, 1.54f));
                box3(u, h, z - j * .23f, .061f, top - h, .041f, 0xb37559);
                box3(u, h, z, .31f, .57f, .36f, SLATE);
            }
            float t = i * .436f * d;
            // Keep the ribs shallow at eye level. Some are just an inlay.
            float base = surface(a, x, t);
            box3(x, base - .14f, t, .18f, top - base, .228f, shade(high, 1.75f));
            box3(x - .17f * j, base, t, .044f, top - base - .34f, .059f, BRONZE);
            box3(x, base + .25f, t, .26f, .15f, .278f, 0xce9164);
            box3(x, top - 2.1f, t, .45f, .35f, .414f, COPPER);
            limb((V){x, top - 3.7f, t}, (V){j * (w * .74f), top + .3f, t}, .38f, .27f, 6, 0x585177);
            limb((V){j * (w * .74f), top + .3f, t}, (V){0, top + 2.89f, t}, .27f, .206f, 5, BRONZE);
            if (i < 2) {
                float gap = t + .218f * d, b = surface(a, x, gap);
                float head = post ? 2.87f : fminf(top - 6.48f, b + 4.26f);
                skySlot(j > 0 ? 1 : 3, x, head, gap, lamp);
            }
        }
        for (int k = -1; k <= 1; k += 2) {
            float u = k * (w * .679f);
            skySlot(j > 0 ? 0 : 2, u,
                    surface(a, 0, z) + (post  ? 1.15f
                                        : sky ? 3.92f
                                              : 2.21f),
                    z, lamp);
        }
    }
    for (int i = 0; i < (post ? 32 : 105); i++) {
        float x = .944f * w * sinf(i * 39.123f), z = .935f * d * cosf(i * 1.5739f + .45f);
        float y = top + 2.79f - 3 * fabsf(x) / w;
        taper(x, y - .059f, z, .0f, i % 7 ? .052f : .115f, .152f, 4, i % 3 ? PEARL : MOONLIT);
    }
    for (int j = -1; j <= 1; j += 2) {
        float x = j * (w - 1.32f);
        int cuts = 32;
        for (int i = 0; i < cuts; i++) {
            float lo = -d + 2 * d * i / cuts, hi = -d + 2 * d * (i + 1) / cuts;
            if (sky && ((lo < 3.5f && hi > 3.5f) || (lo < 11.5f && hi > 11.5f)))
                continue;
            if (fire && ((lo < -5 && hi > -5) || (lo < 10 && hi > 10)))
                continue;
            skyStrip(a, x, .09f, lo, hi, .01f, BRONZE);
        }
    }
}
void skyDesk(int id) {
    Site s = sites[id];
    float x = s.x, z = s.z, base = surface(s.area, x, z);
    for (int j = -1; j <= 1; j += 2) {
        box3(x + j * .78f, base, z, .113f, .88f, .421f, BRONZE);
        box3(x + j * .78f, base, z, .16f, .081f, .48f, SUNLIT);
    }
    box3(x, base + .85f, z, 1.03f, .116f, .55f, 0x7c3a37);
    box3(x, base + .899f, z, 1.041f, .031f, .56f, SUNLIT);
    // A chart held open by two brass rollers. Each drawing is also the
    // actual solution inscribed below the preserved glass.
    float y = base + .991f;
    box3(x, y - .02f, z, .741f, .019f, .424f, 0xc59668);
    for (int j = -1; j <= 1; j += 2) {
        float u = x + j * .74f;
        limb((V){u, y, z - .482f}, (V){u, y, z + .482f}, .05f, .05f, 8, 0xcf8954);
        for (int m = -1; m <= 1; m += 2)
            taper(u, y - .046f, z + m * .476f, .062f, .044f, .106f, 6, SUNLIT);
    }
    if (id == WING_TRACT) {
        for (int i = 0; i < 3; i++) {
            V q = {x + .43f * (i - 1), y + .015f, z};
            dais(q.x, q.y, q.z, .206f, .021f, 16, 0x774552);
            q.y += .016f;
            rune(i, q, .156f, false, i == 1 ? PEARL : 0x293751);
        }
    } else if (id == SKY_LOG) {
        dais(x, y + .005f, z, .37f, .016f, 24, 0x824740);
        for (int k = 0; k < 8; k++) {
            float u = k * PI / 4;
            float ax = x + .314f * sinf(u), az = z + .314f * cosf(u);
            if (k == 2)
                rune(RUNE_SUN, (V){ax, y + .018f, az}, .104f, false, 0xffed80);
            else if (k == 7) {
                box3(ax, y + .016f, az - .046f, .016f, .005f, .075f, BASALT);
                box3(ax, y + .016f, az + .023f, .079f, .005f, .034f, BASALT);
            } else
                dais(ax, y + .016f, az, .034f, .029f, 6, 0x664558);
        }
        // A forked tail, two swept horns and a golden eye distinguish
        // the post dragon from the hand of the real dial.
        V wing = {x - .028f, y + .023f, z};
        limb(wing, (V){x - .175f, y + .023f, z - .029f}, .042f, .026f, 6, BASALT);
        limb((V){x - .175f, y + .023f, z - .029f}, (V){x - .239f, y + .023f, z + .063f}, .026f,
             .012f, 6, BASALT);
        tri((V){x - .265f, y + .023f, z + .105f}, (V){x - .242f, y + .023f, z + .019f},
            (V){x - .201f, y + .023f, z + .046f}, BASALT);
        V head = {x + .132f, y + .026f, z + .03f};
        limb(wing, head, .052f, .032f, 6, BASALT);
        limb(head, (V){x + .226f, y + .026f, z + .011f}, .054f, .026f, 6, BASALT);
        tri((V){x + .075f, y + .039f, z + .121f}, (V){x + .166f, y + .039f, z + .048f},
            (V){x + .108f, y + .039f, z + .037f}, BASALT);
        tri((V){x + .098f, y + .039f, z + .125f}, (V){x + .194f, y + .039f, z + .045f},
            (V){x + .154f, y + .039f, z + .037f}, BASALT);
        dais(x + .15f, y + .084f, z + .033f, .018f, .018f, 7, PEARL);
        // Dragon wing, inked with an open tip.
        for (int j = -1; j <= 1; j += 2)
            for (int k = 0; k < 3; k++)
                tri((V){x + .035f, y + .019f, z},
                    (V){x - .151f, y + .019f, z + j * (.225f - .045f * k)},
                    (V){x + .039f - .057f * k, y + .019f, z + j * (.175f - .022f * k)}, 0x52445e);
    } else {
        for (int j = -2; j <= 2; j++) {
            box3(x + j * .147f, y + .01f, z, .008f, .008f, .316f, 0x634459);
            box3(x, y + .01f, z + j * .147f, .313f, .008f, .008f, 0x634459);
        }
        for (int i = 0; i < 2; i++) {
            StarWell t = starWells[i];
            waterSign((V){x + (t.x - 2) * .147f, y + .026f, z + (t.z - 2) * .147f}, .077f, i != 0,
                      i ? 0x136681 : 0xfff29d);
        }
    }
}
void skyRoom(int a) {
    hallShell(a);
    if (a == NIGHT_ROOM) {
        skyDoor(NIGHT_EXIT, false);
        nightPress();
    } else if (a == MERIDIAN)
        meridianRoom();
    else if (a == HOURWELL)
        wellRoom();
    else if (a == ORRERY) {
        skyDoor(SKY_STAIRS, false);
        skyDoor(SKY_WEST, true);
        skyDoor(SKY_EAST, true);
        hangingSky();
    } else if (a == TIDE_GLASS) {
        skyDoor(TIDE_OUT, false);
        skyDoor(TIDE_HATCH, true);
        cisternVault();
    } else if (a == EMBER_RISE) {
        skyDoor(RISE_OUT, false);
        skyDoor(RISE_HATCH, true);
        lampHouse();
    } else {
        skyDoor(LOFT_LEFT, true);
        skyDoor(LOFT_RIGHT, true);
        postLoft();
    }
}
