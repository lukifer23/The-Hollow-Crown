#if defined(__APPLE__)
#include "DFInterior.h"
#endif
#include <stdlib.h>
#include "dungeon.h"
#include "joinery.h"
#include "pelt.h"

// Cress's winter garden. The leaded windows are pictures of the old
// lakeshore, made when nobody expected to see it in daylight again.
enum {
    PATINA = 0x27716a,
    PINE = 0x174d4b,
    BRASS_RAIL = 0xd7934b,
    MORNING_GLASS = 0xffdc80,
    REDWOOD = 0x793e36,
    TILE = 0x9d5942,
    ROSEWOOD = 0x582f36,
    RICH_EARTH = 0x53353a,
    GREEN_SHADE = 0x366b52,
    GREEN_LIGHT = 0xb6cf5b,
    ESTUARY = 0x347f86
};

static V glassPoint(bool end, int side, float u, float y, float gap) {
    return end ? (V){u, y, side * (16.12f - gap)} : (V){side * (13.14f - gap), y, u};
}
static void glassPanel(bool end, int s, float u, float w, int i) {
    // Each piece has its own sky gradient, edged by the ribs.
    float v = u + w;
    Color deep = i % 2 ? 0x46859c : 0x438c97, lit = i % 3 ? 0xa1dfcc : 0xc5e9bc;
#if defined(__APPLE__)
    // Project through the broad side panes over the nursery beds. Use the glass
    // plane behind the veins so the actual framework shapes the light.
    if (!end && (i==2 || i==5 || i==8 || i==10)) {
        V center=glassPoint(false,s,u+.5f*w,1.03f,.02f);
        dfInteriorWindow(center.x,center.y,center.z,-s,0,w*.47f,6.72f,DFRectangular,lit);
    }
#endif
    quad3(glassPoint(end, s, u, .9f, 0), glassPoint(end, s, v, .9f, 0),
          glassPoint(end, s, v, 7.85f, 0), glassPoint(end, s, u, 7.85f, 0), deep, deep, lit, lit);
    for (int j = 0; j < 3; j++) {
        float a = u + w * j / 3.f, b = u + w * (j + 1) / 3.f;
        float peak = 2.23f + .84f * sinf(i * 1.74f + j * .62f) + .31f * ((i + j) % 3);
        Color c = j % 2 ? 0x317c79 : 0x408577;
        tri3(glassPoint(end, s, a, 1.06f, .032f), glassPoint(end, s, b, 1.06f, .032f),
             glassPoint(end, s, a + .117f, peak, .032f), PINE, PINE, c);
    }
    // Sloping leaf veins and a little amber bud in each upper pane.
    V bud = glassPoint(end, s, u + .5f * w, 6.28f, .129f);
    for (int k = 0; k < 2; k++) {
        float a = u + k * w;
        V mid = glassPoint(end, s, a + (.5f - k) * w * .29f, 5.47f, .135f);
        limb(glassPoint(end, s, a, 4.13f, .13f), mid, .054f, .036f, 4, PATINA);
        limb(mid, bud, .044f, .032f, 4, PATINA);
    }
    taper(bud.x, bud.y - .33f, bud.z, .016f, .186f, .36f, 5, BRASS_RAIL);
    taper(bud.x, bud.y + .03f, bud.z, .186f, .01f, .37f, 5, MORNING_GLASS);
}
static void glassWall(bool end, int s) {
    int n = end ? 10 : 12;
    float length = end ? 13.16f : 16.14f;
    float w = 2 * length / n;
    for (int i = 0; i <= n; i++) {
        float a = -length + i * w;
        if (i < n)
            glassPanel(end, s, a, w, i);
        V o = glassPoint(end, s, a, 0, .071f);
        box3(o.x, 0, o.z, .083f, 7.91f, .083f, PINE);
        box3(o.x, .01f, o.z, .143f, 1.53f, .143f, REDWOOD);
        box3(o.x, 1.53f, o.z, .149f, .11f, .149f, BRASS_RAIL);
        if (end) {
            float y = 14.6f - fabsf(a) * .52f;
            if (i < n) {
                float b = a + w, t = 14.6f - fabsf(b) * .52f;
                quad3((V){a, 7.79f, o.z}, (V){b, 7.79f, o.z}, (V){b, t, o.z}, (V){a, y, o.z},
                      0xffedb0, 0xffedb0, 0x78c6be, 0x78c6be);
            }
            if (i && i < n)
                box3(a, 7.762f, o.z - s * .064f, .063f, y - 7.72f, .062f, PATINA);
        }
    }
    for (int j = 0; j < 5; j++) {
        const float heights[] = {-.16f, 1.19f, 4.09f, 6.71f, 7.71f},
                    widths[] = {1.36f, .15f, .095f, .065f, .23f};
        V p = glassPoint(end, s, 0, heights[j], .063f + j * .016f);
        box3(p.x, p.y, p.z, end ? length : .115f, widths[j], end ? .115f : length,
             !j       ? REDWOOD
             : j == 1 ? BRASS_RAIL
                      : PINE);
    }
}
static void winterRoof(void) {
    for (int s = -1; s <= 1; s += 2) {
        glassWall(true, s);
        glassWall(false, s);
        for (int j = -6; j <= 6; j++) {
            float z = j * 2.69f;
            if (j < 6) {
                Color c = (j + 6) % 3 ? 0x80c9bd : 0x5aabb1;
                quad3((V){s * 13.2f, 7.76f, z}, (V){s * 13.2f, 7.76f, z + 2.69f},
                      (V){0, 14.61f, z + 2.69f}, (V){0, 14.61f, z}, c, c, 0xe8f7c1, 0xe8f7c1);
            }
            limb((V){s * 13.08f, 7.67f, z}, (V){0, 14.49f, z}, .171f, .135f, 5, PINE);
            if (!(j & 1)) {
                limb((V){s * 12.96f, 4.83f, z}, (V){s * 9.52f, 9.47f, z}, .144f, .092f, 6, PATINA);
                limb((V){s * 7.419f, 10.81f, z}, (V){s * 7.419f, 8.021f, z}, .047f, .052f, 5,
                     REDWOOD);
                taper(s * 7.419f, 7.529f, z, .122f, .383f, .55f, 7, 0xfaaa51);
                taper(s * 7.419f, 8.079f, z, .393f, .107f, .263f, 7, BRASS_RAIL);
            }
        }
        for (int j = 1; j < 3; j++)
            box3(s * 4.38f * j, 14.381f - 2.28f * j, 0, .084f, .24f, 16.14f, PATINA);
    }
    box3(0, 14.23f, 0, .214f, .41f, 16.22f, PINE);
}
static void woodenStand(float x, float z, float w, float d, float h) {
    legs(x, z, w - .196f, d - .192f, h - .09f, ROSEWOOD);
    box3(x, h - .254f, z, w - .081f, .158f, d - .071f, REDWOOD);
    box3(x, h - .124f, z, w, .124f, d, BRASS_RAIL);
    box3(x, h + .004f, z, w - .086f, .021f, d - .084f, PINE);
}
static void workTables(void) {
    woodenStand(-8.45f, -5.47f, 1.66f, .83f, .722f);
    box3(-8.45f, .747f, -5.47f, 1.537f, .125f, .707f, RICH_EARTH);
    for (int i = 0; i < 5; i++) {
        float x = -9.546f + i * .533f;
        taper(x, .861f, -5.578f, .172f, .117f, .081f, 6, 0x976342);
        limb((V){x, .891f, -5.578f}, (V){x - .026f, .986f, -5.517f}, .052f, .041f, 5, GREEN_LIGHT);
    }
    woodenStand(6.43f, -6.37f, 1.652f, .68f, .921f);
    jar((V){7.65f, .946f, -6.18f}, .153f, .272f, 0xf2bca0);
    for (int j = 0; j < 3; j++) {
        float x = 5.441f + j * .748f;
        taper(x, .947f, -6.42f, .27f, .224f, .078f, 10, BRASS_RAIL);
        taper(x, 1.025f, -6.42f, .111f, .162f, .109f, 6,
              (Color[]){0x91f2f8, 0xffda64, 0x9ddc64}[j]);
    }
    woodenStand(-8.56f, 4, 1.64f, .91f, .87f);
    box3(-8.56f, .902f, 4, 1.438f, .074f, .57f, ESTUARY);
    for (int j = -1; j <= 1; j++) {
        float x = -8.56f + .912f * j;
        box3(x, .979f, 4.479f, .239f, .413f, .076f, REDWOOD);
        cogwheel((V){x, 1.23f, 4.284f}, .248f, 10, .41f * j, BRASS_RAIL);
        for (int i = -1; i <= 1; i += 2)
            box3(x + i * .283f, .961f, 3.86f, .048f, .123f, .378f, MORNING_GLASS);
    }
}
void nurseryRoom(void) {
    winterRoof();
    box3(0, -.174f, 0, 13.214f, .131f, 16.2f, ROSEWOOD);
    // A red tile walk with a shallow, walkable runnel. Every rib casts
    // its own narrow shadow right across the floor.
    for (int j = -12; j < 12; j++) {
        float z = (j + .5f) * 1.345f;
        for (int i = -10; i < 10; i++) {
            float x = (i + .5f) * 1.312f;
            Color c = abs(i * 2 + 1) < 7 ? 0xdb9960 : TILE;
            int shadeIndex = ((i + 20) * 13 + (j + 14) * 31) % 11;
            float f = .91f + .014f * shadeIndex - .122f * (abs(i * 2 + 1) > 15);
            float a = x - .649f, b = x + .649f, y = z - .664f, h = z + .664f;
            quad((V){a, 0, y}, (V){b, 0, y}, (V){b, 0, h}, (V){a, 0, h}, shade(c, f));
        }
        if (!(j & 1))
            box3(0, .009f, z - .587f, 13, .008f, .073f, 0x93563f);
    }
    for (int s = -1; s <= 1; s += 2) {
        float x = s * 2.76f;
        box3(x, .019f, .64f, .369f, .009f, 14.268f, PINE);
        box3(x, .028f, .64f, .261f, .012f, 14.26f, ESTUARY);
        for (int i = -1; i <= 1; i += 2)
            box3(x + i * .323f, .029f, .64f, .029f, .017f, 14.252f, BRASS_RAIL);
        box3(s * 1.357f, .013f, -15.891f, .163f, 3.89f, .196f, PATINA);
        limb((V){s * 1.354f, 3.819f, -15.873f}, (V){0, 4.78f, -15.873f}, .173f, .169f, 6,
             BRASS_RAIL);
        box3(s * .596f, 0, -15.899f, .584f, 3.74f, .114f, PINE);
        for (int i = 0; i < 4; i++)
            box3(s * .594f, .231f + i * .786f, -15.76f, .48f, .642f, .045f, PATINA);
        ball((V){s * .209f, 1.548f, -15.629f}, .105f, MORNING_GLASS);
        box3(s * 3.323f, .022f, 15.743f, .219f, 6.713f, .164f, REDWOOD);
        limb((V){s * 3.331f, 6.639f, 15.662f}, (V){0, 8.825f, 15.672f}, .29f, .283f, 6, BRASS_RAIL);
    }
    // Seats for cuttings; the water wheel is behind the bed and never
    // reaches the aisle. Its teeth and their status are drawn live.
    box3(0, .021f, 12.82f, 4.4f, .469f, 1.33f, REDWOOD);
    box3(0, .49f, 12.82f, 4.42f, .118f, 1.376f, BRASS_RAIL);
    box3(0, .61f, 12.82f, 4.298f, .064f, 1.241f, RICH_EARTH);
    for (int i = -7; i <= 7; i++) {
        float x = .543f * i;
        box3(x, .68f, 12.82f, .029f, .052f, 1.101f, 0x965637);
        limb((V){x, .68f, 12.53f}, (V){x - .09f, 1.032f, 12.61f}, .042f, .017f, 5, 0xa78060);
    }
    workTables();
}
