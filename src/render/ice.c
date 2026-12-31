#include "dungeon.h"
#include "interface.h"

static void tile(Point p, int i) {
    float x = p.x, z = p.z;
    Color ice = i % 2 ? 0x5ed0e7 : 0x51bedb;
    // Fine bands of pale quartz catch at different depths.
    box3(x, 4.712f, z, 1.459f, .168f, 1.459f, shade(ice, .789f));
    float f = .32f + .63f * sinf(.772f * i), t = .36f * cosf(i * 1.51f);
    tri((V){x - 1.36f, 4.891f, z + f - .33f}, (V){x + .47f, 4.891f, z + f + t + .21f},
        (V){x + .13f, 4.891f, z + f + t + .016f}, 0x73d2e7);
    if (i % 3 == 1)
        tri((V){x + .97f, 4.895f, z - .97f}, (V){x - .17f, 4.895f, z - .65f},
            (V){x - .21f, 4.895f, z - .55f}, 0x94e4fa);
    if (!icePillar(i))
        return;
    taper(x, 4.83f, z, 1.523f, 1.197f, .36f, 7, 0x405876);
    taper(x, 5.14f, z, 1.17f, .92f, 1.381f, 6, 0x324063);
    taper(x, 6.49f, z, 1.017f, .866f, .279f, 6, 0x652e42);
    taper(x, 6.76f, z, .789f, .634f, .13f, 6, 0x394570);
    rune(RUNE_FOG, (V){x, 6.926f, z}, .48f, false, 0x85a6d5);
}
void iceSheet(void) {
    for (int i = 0; i < ICE_CELLS; i++)
        tile(iceCenter(i), i);
    for (int j = -1; j <= 1; j += 2) {
        float x = j * 1.17f;
        box3(x, 5.095f, 11.15f, .131f, .053f, .43f, 0xb0c7d1);
        taper(x, 5.107f, 11.02f, .266f, .251f, .538f, 6, 0x852d36);
        limb((V){x, 5.218f, 11.06f}, (V){x, 5.19f, 11.62f}, .248f, .164f, 6, 0x3d4e75);
        taper(x, 5.59f, 11.02f, .284f, .265f, .154f, 6, 0xfcc879);
    }
}
static void littleSun(Point p, float t, bool close) {
    float r = close ? 1.16f : .61f;
    float y = 5.73f + .181f * sinf(t * 2.91f + p.x);
    if (close) {
        taper(p.x, y - .41f, p.z, 1.214f, 1.14f, .145f, 10, 0xa74232);
        rune(RUNE_SUN, (V){p.x, y, p.z}, r * .79f, false, 0xffec78);
        dais(p.x, y - .163f, p.z, r, .108f, 12, SUNLIT);
    } else {
        for (int i = 0; i < 5; i++) {
            float a = t * .511f + 2 * PI * i / 5;
            taper(p.x + sinf(a) * .861f, y - .471f + .27f * sinf(3 * t + i), p.z + cosf(a) * .859f,
                  .059f, .024f, .261f, 4, SUNLIT);
        }
    }
    taper(p.x, y - .34f, p.z, .071f, .467f, .472f, 7, 0xff773b);
    taper(p.x, y + .132f, p.z, .467f, .161f, .531f, 7, 0xffdf57);
}
void iceMotion(const Game *g) {
    const Skater *s = &g->skater;
    bool playing = g->page == SKATING;
    int bits = g->p.suns | (playing ? s->lit : 0);
    float t = renderPose(g) * DT;
    for (int i = 0; i < ICE_CELLS; i++) {
        if (!(sunAt(i) & ~bits))
            continue;
        Point p = iceCenter(i);
        if (playing || inView(p.x, p.z, 2))
            littleSun(p, t, playing);
    }
    if (!playing)
        return;
    float x = g->p.x, z = g->p.z;
    // An overhead halo and a small tail keep the skater legible on all coats.
    dais(x, 4.951f, z, 1.216f, .247f, 14, 0x2a3d66);
    dais(x, 4.955f, z, 1.014f, .106f, 14, PEARL);
    if (s->duration) {
        Point a = iceCenter(s->from);
        for (int i = 1; i < 6; i++) {
            float u = i * .092f;
            taper(x + (a.x - x) * u, 4.93f, z + (a.z - z) * u, .263f - .031f * i, 0, .166f, 6,
                  0xe6ffff);
        }
    }
    if (!s->help || s->help == X)
        return;
    int ignored = 0, goal = iceMove(s->from, s->help, &ignored);
    Point end = iceCenter(goal);
    float length = dist(end.x - x, end.z - z);
    if (length < .1f)
        return;
    float dx = (end.x - x) / length, dz = (end.z - z) / length;
    for (float d = 1.67f; d < length - .51f; d += .685f) {
        float y = 5.113f + .061f * sinf(t * 3 + d);
        taper(x + dx * d, y, z + dz * d, .19f, .19f, .058f, 5, 0x125372);
    }
    tri((V){end.x + dx * .47f, 5.34f, end.z + dz * .47f},
        (V){end.x - dx * .89f - dz * .491f, 5.34f, end.z - dz * .89f + dx * .491f},
        (V){end.x - dx * .89f + dz * .491f, 5.34f, end.z - dz * .89f - dx * .491f}, 0x123553);
}
void icePanel(const Game *g) {
    const Skater *s = &g->skater;
    int bits = g->p.suns | s->lit;
    panel(18, 12, 604, 47);
    label(38, 21, 1, GOLD, "Mirror Lake");
    if (!TOUCH_UI) label(303, 25, 0, CREAM, "Little suns");
    for (int j = 0; j < 3; j++)
        icon(472 + j * 43, 19, 31, I_SUN, bits & (1 << j) ? GOLD : 0x697896);
    const char *next = s->help == UP      ? "Glide up"
                       : s->help == DOWN  ? "Glide down"
                       : s->help == LEFT  ? "Glide left"
                       : s->help == RIGHT ? "Glide right"
                                          : "X returns to the pier";
#if defined(__APPLE__)
    if (TOUCH_UI) {
        const char *tip=s->duration ? "Gliding" : s->help==X ? "Return to the pier" : s->help ? next : "Swipe to collect suns";
        drawText(-345,24,0,s->help ? GOLD : CREAM,tip,248);
        static const int moves[]={LEFT,UP,DOWN,RIGHT};
        static const char *names[]={"Left","Up","Down","Right"};
        for (int i=0;i<4;++i) {
            int x=14+i*82;
            if (s->help==moves[i]) touchBox(x-2,407,80,64,10,GOLD,252);
            if (s->duration) {
                touchBox(x,409,76,60,9,INK,202);
                label(-x-38,427,0,s->turn==moves[i]?GOLD:MUTED,"%s",names[i]);
            } else touchButton(x,409,76,60,names[i],moves[i]);
        }
        if (!s->duration) {
            touchButton(356,409,86,60,s->help?"Hide":"Hint",Y);
            touchButton(448,409,86,60,"Pier",X);
        } else {
            touchBox(356,409,178,60,9,INK,202);
            label(-445,427,0,CREAM,"Stones stop you");
        }
        touchButton(540,409,86,60,"Leave",B);
        return;
    }
#endif
    panel(18, 398, 604, 72);
    label(-320, 406, 0, s->help ? GOLD : CREAM, "%s",
          s->help ? next : "Glide over all three suns. Dark stones stop you.");
    label(-320, 436, 0, TEAL, "Arrows   Glide     Y   Hint     X   Pier     B   Leave");
}
