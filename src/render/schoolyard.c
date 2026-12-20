#include "render.h"

// The eight panes can be seen a few bends before the door. The lamps
// keep their own color through the valley's night lighting.
static void warmFrom(int first) {
    for (int i = first; i < nv; ++i)
        verts[i].a = 249;
}
static void roofLight(const Waymark *m, int sign, float time) {
    float x = m->x, y = ground(x, m->z), z = m->z + sign * (m->d + .22f);
    box3(x, y + 3.136f, z, 1.04f, 1.452f, .179f, 0x442e44);
    box3(x, y + 3.17f, z, .914f, 1.323f, .21f, 0x235976);
    box3(x, y + 3.136f, z, 1.21f, .184f, .34f, 0xce7847);
    for (int k = -1; k <= 1; k += 2) {
        V tip = {x, y + 5.123f, z}, foot = {x + k * 1.26f, y + 4.318f, z};
        tri((V){x, y + 4.284f, z}, foot, tip, 0x784140);
        limb(foot, tip, .129f, .143f, 5, 0x934849);
        quad(foot, tip, (V){x, y + 5.13f, z - sign * 1.979f},
             (V){foot.x, foot.y, z - sign * 1.395f}, 0x2c6d72);
    }
    int first = nv;
    larkEmblem((V){x, y + 3.883f, z + sign * .231f}, .86f, true);
    warmFrom(first);
    // The bird carries the eighth light. Seven little lamps hang below.
    for (int i = -3; i <= 3; ++i) {
        float u = x + i * .955f;
        float v = z + sign * .535f;
        float f = i ? y + 2.728f - .18f * cosf(i * 1.68f) : y + 3.23f;
        if (i == 0)
            v = z + .392f * sign;
        limb((V){u, f + .088f, v}, (V){u, i ? y + 3.074f : y + 3.33f, v}, .023f, .027f, 3,
             0x411f38);
        float wobble = sinf(2.1f * time + i) * .035f;
        taper(u + wobble, f + .077f, v, .13f, .059f, .093f, 5, 0xbe5438);
        first = nv;
        taper(u + wobble, f - .126f, v, .09f, .127f, .21f, 6, i % 2 ? 0xffdc5e : 0x64f4dc);
        taper(u + wobble, f - .238f, v, .033f, .09f, .116f, 6, 0xf97d46);
        warmFrom(first);
    }
}

void schoolyard(const Game *g) {
    const Waymark *house = waymarks + SHAREHOUSE, *boat = waymarks + BARGE;
    bool lit = g->p.lark & EIGHTH_LIGHT;
    if (lit && dist(eye.x - house->x, eye.z - house->z) < 61 && inView(house->x, house->z, 6))
        roofLight(house, eye.z > house->z ? 1 : -1, g->poseTime * DT);
    if (dist(eye.x - boat->x, eye.z - boat->z) < 38 && inView(boat->x, boat->z, 4)) {
        float x = boat->x, y = ground(x, boat->z), z = boat->z;
        for (int side = -1; side <= 1; side += 2) {
            int first = nv;
            larkEmblem((V){x, y + .614f, z + side * 1.157f}, .279f, lit);
            if (lit)
                warmFrom(first);
        }
        if (lit) {
            int first = nv;
            taper(x - 1.61f, y + 2.11f, z, .144f, .09f, .31f, 6, 0xffd163);
            warmFrom(first);
        }
    }
}
