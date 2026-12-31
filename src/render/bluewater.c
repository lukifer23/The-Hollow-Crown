#include "longtable.h"

// Partly reefed at the dock. The same three lengths of striped cloth
// make up the sail viewed from the deck and from high over the stern.
static V clothPoint(const Frame *f, float w, float drop, float tick, int i, int j) {
    float u = i / 12.f, v = j / 5.f;
    float pressure = (.16f + .027f * sinf(tick * 1.8f + v * 4)) * w;
    float edge = sinf(u * PI), tube = sinf(v * PI);
    float across = (u - .5f) * w * (1 - .093f * v);
    return to(f, (V){across, -drop * v * (1 + .056f * edge + .022f * sinf(tick + u * 7)),
                     pressure * (edge * .52f + tube * .48f) * v +
                         .037f * w * sinf(5 * PI * u + tick) * v});
}
void cutSail(const Frame *f, float w, float drop, float t, bool full) {
    const Color strips[] = {0xf4ce8a, 0xfbdfa5, LIFE_RING, 0xffcd83,    VANILLA,  0xffbf56,
                            0xf6ae50, VANILLA,  0xffcd83,  GREEN_PAINT, 0xffe6a5, 0xfdcb8a};
    V row[13], next[13];
    if (!full)
        drop *= .22f;
    for (int i = 0; i < 13; i++)
        row[i] = clothPoint(f, w, drop, t, i, 0);
    for (int j = 1; j <= 5; j++) {
        for (int i = 0; i < 13; i++)
            next[i] = clothPoint(f, w, drop, t, i, j);
        for (int i = 0; i < 12; i++) {
            Color c = shade(strips[i], j == 5 ? .84f : 1.f);
            if (i >= 5 && i <= 6 && j == 3)
                c = NAVY_PAINT;
            quad(row[i], row[i + 1], next[i + 1], next[i], c);
        }
        memcpy(row, next, sizeof row);
    }
    for (int i = 0; i <= 12; i += 12)
        linkBeam(row[i], to(f, (V){(.5f - i / 12.f) * -w * .498f, -drop - .27f * w, .088f * w}),
                 w * .0028f, w * .0024f, 4, END_GRAIN);
}
// Lamps, like the Fair lanterns, keep their own light after sunset.
// Mark just the panes. Roofs, frames and shutters still darken.
static void lamplight(int first) {
    for (int i = first; i < nv; ++i)
        verts[i].a = 0;
}
static void lanternTower(float z, float h, float t) {
    taper(0, -1.91f, z, 3.3f, 1.33f, 1.94f, 7, 0x465972);
    taper(0, 0, z, 1.06f, .84f, h * .7f, 8, VANILLA);
    taper(0, h * .7f, z, .849f, .75f, h * .3f, 8, LIFE_RING);
    taper(0, h, z, 1.26f, 1.1f, .34f, 9, NAVY_PAINT);
    int glass = nv;
    taper(0, h + .34f, z, .71f, .68f, 1.27f, 8, 0xffea7d);
    lamplight(glass);
    taper(0, h + 1.61f, z, 1.26f, .23f, .76f, 8, COPPER);
    sparkle((V){0, h + .88f, z - .79f}, t, .46f, 0xfff4ac);
}
void leadingLights(float t) {
    lanternTower(33, 3.12f, t);
    lanternTower(49, 10.47f, t + .8f);
}
void seaCliffs(float t, bool clear) {
    for (int s = -1; s <= 1; s += 2) {
        for (int j = 0; j < 6; j++) {
            float x = (27 + 9 * sinf(j * 5 + s) + (clear ? 13 : 0)) * s, z = (j - 2) * 13;
            float h = 3.23f + 4.53f * (1 + sinf(j * 7.349f + s));
            taper(x, -2, z, 6.f, 3.436f, h, 6, 0x485471);
            taper(x, h - 2, z, 3.48f, 2.83f, .796f, 6, 0x568778);
        }
    }
    for (int j = 0; j < 63; j++) {
        int s = (j & 1) ? -1 : 1;
        float x = (8 + (j * 7 % 38)) * s, z = (j * 17 % 70) - 34.f;
        float w = .84f + .686f * cosf(1.8f * t + j);
        float y = -1.67f + .048f * sinf(t * 1.2f + j);
        tri((V){x - w, y, z}, (V){x, y + .088f, z + .146f}, (V){x + w, y, z + .083f},
            j % 5 ? 0x63bbc2 : WHITE_CAP);
    }
}
// The roofs above the salt pans. A line of lit windows first visible
// from the homeward channel. At the bow, the whole street comes into view.
void shoreLights(float t, float sea, float offset) {
    for (int i = -5; i <= 5; i++) {
        float x = i * 4.76f, z = offset + 2.54f * fabsf(sinf(4 * i)) + 2.f * cosf(i * .61f);
        float h = 2.41f + .71f * ((i + 5) % 3);
        float y = sea + 1.24f;
        Color wool = (Color[]){0xf5cb8b, 0xcb9a72, 0x989b9e, 0xc27c57}[(i + 5) % 4];
        Color tile = (i % 3) ? 0x493950 : 0x983a32;
        taper(x, sea - .28f, z, 5.11f, 3.34f, 1.526f, 7, 0x4e4355);
        box3(x, y, z, 1.914f, h, 1.225f, wool);
        for (int s = -1; s <= 1; s += 2) {
            V a = {x + s * 2.22f, y + h - .083f, z - 1.514f}, b = {x, y + h + 1.55f, z - 1.514f};
            quad(a, b, (V){b.x, b.y, z + 1.514f}, (V){a.x, a.y, z + 1.514f}, tile);
        }
        tri((V){x - 2.02f, y + h, z - 1.225f}, (V){x, y + h + 1.48f, z - 1.225f},
            (V){x + 2.02f, y + h, z - 1.225f}, wool);
        box3(x + 1.02f, y + h + .5f, z + .16f, .247f, 1.343f, .28f, tile);
        for (int w = -1; w <= 1; w++) {
            float u = x + w * 1.18f;
            // These shutters lie flush against a wall at least 30 m
            // away. Only the face looking out to sea can be seen.
            quad((V){u - .33f, y + .426f, z - 1.316f}, (V){u + .33f, y + .426f, z - 1.316f},
                 (V){u + .33f, y + 1.6f, z - 1.316f}, (V){u - .33f, y + 1.6f, z - 1.316f},
                 END_GRAIN);
            int glass = nv;
            quad((V){u - .24f, y + .524f, z - 1.326f}, (V){u + .24f, y + .524f, z - 1.326f},
                 (V){u + .24f, y + 1.482f, z - 1.326f}, (V){u - .24f, y + 1.482f, z - 1.326f},
                 w ? 0xffda65 : 0xfff0a7);
            lamplight(glass);
            float phase = t * 2.12f + x * .59f + w;
            float at = sea + .077f + .042f * sinf(phase);
            for (int j = 0; j < 3; j++) {
                float v = u + .22f * cosf(phase + j),
                      k = z - 5.64f - j * 1.28f + .304f * cosf(phase);
                tri((V){v - .42f, at, k}, (V){v + .27f, at, k - .31f}, (V){v + .057f, at, k + .59f},
                    0xffb350);
            }
        }
    }
    float x = 10.51f, z = offset + 5, y = sea + 1.28f;
    linkBeam((V){x, y, z}, (V){x, y + 4.3f, z}, 2.292f, 1.914f, 10, 0x27355a);
    for (int i = 0; i < 4; i++)
        linkBeam((V){x, y + 4.3f + i * 1.71f, z}, (V){x, y + 4.3f + (i + 1) * 1.71f, z},
                 1.914f - i * .13f, 1.784f - i * .13f, 10, i % 2 ? LIFE_RING : VANILLA);
    taper(x, y + 11.14f, z, 1.76f, 1.92f, .61f, 10, NAVY_PAINT);
    int glass = nv;
    taper(x, y + 11.75f, z, 1.19f, 1.19f, 1.81f, 10, 0xffed93);
    lamplight(glass);
    taper(x, y + 13.55f, z, 1.84f, .11f, 1.69f, 10, END_GRAIN);
    sparkle((V){x, y + 12.59f, z - 1.292f}, t, .858f, 0xfff7ac);
}

static void buoy(float x, float z, int side, float t, bool far) {
    float y = .152f * sinf(t * 2 + z * .31f + side);
    Color c = side < 0 ? LIFE_RING : 0x38c793;
    linkBeam((V){x, y - .37f, z}, (V){x, y + .22f, z}, .417f, .511f, 8, TAR_LINE);
    linkBeam((V){x, y + .22f, z}, (V){x, y + .5f, z}, .511f, .357f, 8, VANILLA);
    linkBeam((V){x, y + .5f, z}, (V){x, y + 1.079f, z}, .357f, .18f, 8, c);
    linkBeam((V){x, y + 1.079f, z}, (V){x, y + 1.68f, z}, .18f, .15f, 6, TAR_LINE);
    int glass = nv;
    linkBeam((V){x, y + 1.68f, z}, (V){x, y + 2.211f, z}, .316f, .341f, 7, 0xffea73);
    lamplight(glass);
    // A cone to port and a flat cap to starboard.
    taper(x, y + 2.211f, z, .45f, side < 0 ? .085f : .427f, side < 0 ? .44f : .213f, 7, c);
    if (!far) {
        float dx = (.898f + .123f * cosf(t * 3)) * side;
        tri((V){x, y + 1.57f, z}, (V){x + dx, y + 1.38f, z + .12f * sinf(t * 4)},
            (V){x, y + 1.f, z}, VANILLA);
        sparkle((V){x, y + 2, z - .344f}, t, .268f, 0xffed88);
    }
}
static void overBar(const ShipWatch *h, float t) {
    int n = h->mark;
    float frac = h->step / (float)SEA_PACE;
    float run = (n + frac) * 13;
    // The channels line up in one stretch of water. The boat stays at
    // the same depth. The current streaks are anchored to the coast.
    for (int i = n - 1; i < n + 3 && i < BUOY_COUNT; i++) {
        if (i < 0)
            continue;
        float center = 2.39f * buoyCenter(h->leg, i);
        float z = (i + 1) * 13 - run;
        for (int j = -1; j <= 1; j += 2) {
            buoy(center + 1.849f * j, z, j, t, i != n);
            if (i == n && h->leg) {
                float dx = center + 4.692f * j;
                taper(dx, -.6f, z + .54f, 1.43f, .482f, 1.622f, 5, SLATE);
                taper(dx + j * .949f, -.69f, z - .106f, 1.15f, .43f, 1.091f, 5, SLAB);
            }
        }
    }
    for (int i = 0; i < 94; i++) {
        float z = fmodf(i * 19.63f + 145 - run, 56.f) - 7;
        float x = fmodf(i * 29.841f, 35.f) - 17.5f;
        float w = (.332f + .199f * cosf(t * 3 + i * .47f));
        float y = .058f + .033f * sinf(t * 1.57f + i);
        tri((V){x - w, y, z}, (V){x, y + .097f, z + .114f}, (V){x + w, y, z + .102f},
            i % 8 ? 0x53a6bb : WHITE_CAP);
    }
}
static void coaster(const ShipWatch *h, float t) {
    float x = 2.39f * keelX(h);
    float helm = h->trim * sinf(PI * h->step / SEA_PACE);
    Frame support = stood((V){x, .104f + .086f * sinf(2.21f * t), 0}, helm * .094f, 1);
    Frame hull =
        joint(&support, (V){0}, 0, .046f * cosf(2.21f * t), .066f * sinf(t * 2.7f) - helm * .046f);
    float station[] = {-1.88f, -.66f, .46f, 1.48f, 2.32f},
          width[] = {.72f, .932f, .932f, .57f, .053f};
    float rail[] = {.842f, .613f, .614f, .71f, .899f};
    V last[2][3];
    for (int i = 0; i < 5; i++) {
        V rib[2][3];
        for (int j = 0; j < 2; j++) {
            float u = (j ? 1 : -1) * width[i];
            rib[j][0] = to(&hull, (V){u * .56f, -.337f, station[i] * .9f});
            rib[j][1] = to(&hull, (V){u * .96f, rail[i] * .72f, station[i] * .975f});
            rib[j][2] = to(&hull, (V){u, rail[i], station[i]});
            if (i) {
                for (int k = 0; k < 2; k++)
                    quad(last[j][k], last[j][k + 1], rib[j][k + 1], rib[j][k],
                         k ? GREEN_PAINT : NAVY_PAINT);
                linkBeam(last[j][2], rib[j][2], .051f, .058f, 4, OCHRE);
            }
        }
        if (i)
            quad(last[0][2], last[1][2], rib[1][2], rib[0][2], ELM);
        else {
            quad(rib[0][0], rib[0][2], rib[1][2], rib[1][0], NAVY_PAINT);
            linkBeam(rib[0][2], rib[1][2], .057f, .057f, 5, OCHRE);
        }
        memcpy(last, rib, sizeof last);
    }
    for (int s = -1; s <= 1; s += 2) {
        rod(&hull, (V){s * .876f, .589f, .19f}, (V){s * .867f, 3.3f, .19f}, .049f, .03f, 6,
            END_GRAIN);
        rod(&hull, (V){s * .714f, .81f, -1.727f}, (V){s * .867f, 3.124f, .19f}, .016f, .016f, 4,
            ELM);
        bead(&hull, (V){s * .634f, .997f, -1.727f}, (V){.098f, .179f, .098f}, 6, 0xffe775);
        for (int j = 0; j < 14; j++) {
            float d = fmodf(j * .43f + 4 * t, 6), w = .78f + d * .35f;
            float z = -.81f - d;
            V a = {x + s * w, .105f, z};
            tri(a, (V){a.x + s * .27f, .157f, z - .7f}, (V){a.x - s * .1f, .129f, z - .553f},
                j % 3 ? 0x80d6d3 : WHITE_CAP);
        }
    }
    rod(&hull, (V){-1.01f, 3.097f, .19f}, (V){1.01f, 3.097f, .19f}, .048f, .048f, 6, END_GRAIN);
    Frame f = joint(&hull, (V){0, 3.1f, .188f}, 0, 0, 0);
    cutSail(&f, 1.72f, 1.344f, t, true);
    rod(&hull, (V){0, .738f, -.88f}, (V){0, 1.44f, -.88f}, .192f, .183f, 8, TAR_LINE);
    rod(&hull, (V){0, 1.44f, -.88f}, (V){0, 1.64f, -.88f}, .231f, .212f, 8, LIFE_RING);
}
void helmScene(const Game *g) {
    const ShipWatch *h = &g->helm;
    float t = g->poseTime * DT;
    float x = 2.39f * keelX(h);
    eye = (V){x * .68f, 6.96f, -12.6f};
    pitch = .424f;
    yaw = x * .018f;
    day = (float[]){.94f, .72f, .62f, .263f}[h->leg];
    setSightline();
#if defined(__APPLE__)
    int waterStart = nv;
#endif
    box3(0, -.56f, 13, 77, .544f, 59, 0x1e6988);
#if defined(__APPLE__)
    appleWaterLevel(waterStart, -.016f);
#endif
    seaCliffs(t, h->leg == 2);
    if (h->leg != 2)
        leadingLights(t);
    if (h->leg == 2) {
        float travel = (h->mark - 2) + h->step / (float)SEA_PACE;
        shoreLights(t, 0, 63.f - 15.f * travel);
    }
    overBar(h, t);
    coaster(h, t);
}
