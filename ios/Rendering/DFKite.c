#include "DFKite.h"
#include "rig.h"

static V planar(V center, V x, V y, float u, float v) {
    return addV(center, addV(scaleV(x, u), scaleV(y, v)));
}

static V radial(V right, float t) {
    return addV(scaleV(right, cosf(t)), (V){0, sinf(t), 0});
}

// The night side, the bevel and the gold meet along shared edges. Overlaid
// decals would flicker against the pale floor, especially in a steep bank.
static void enamel(V center, V u, V v, float radius, float thickness, Color paint) {
    quad(addV(center, scaleV(u, radius)), addV(center, scaleV(v, radius)),
         addV(center, scaleV(v, radius - thickness)), addV(center, scaleV(u, radius - thickness)),
         paint);
}

// A curved quill with two uneven webs. The little gaps open only at
// the edge of a barb, leaving a continuous stem all the way to the tip.
static void bluePlume(V center, V right, float t, float k) {
    static const struct {
        float along, sweep, width, notch;
    } rows[] = {
        {-1.78f, .23f, 0, 0}, {-1.24f, .06f, .13f, 0}, {-.91f, -.04f, .50f, .23f},
        {-.56f, -.1f, .65f, 0}, {-.27f, -.13f, .70f, .32f}, {.08f, -.14f, .71f, 0},
        {.41f, -.11f, .65f, .17f}, {.78f, -.05f, .56f, 0}, {1.08f, .04f, .42f, .15f},
        {1.43f, .19f, .22f, 0}, {1.74f, .39f, 0, 0}
    };
    float a = .38f + .058f * sinf(1.46f * t);
    center.y += .183f * k * sinf(2.15f * t);
    V across = scaleV(radial(right, -a), k), up = scaleV(radial(right, .5f * PI - a), k);
    V shaft[2], edge[2];
    for (int i = 0; i < COUNT(rows); ++i) {
        float h = rows[i].along, x = rows[i].sweep, w = rows[i].width;
        float r = .066f * (1.78f - h) / 3.56f;
        V root[2];
        for (int j = 0; j < 2; j++) {
            int s = j * 2 - 1;
            root[j] = planar(center, across, up, x + s * r, h);
            float span = s * w * (j ? .87f : 1.04f);
            V outer = planar(center, across, up, x + span, h + w * (j ? .64f : .44f));
            if (i > 1) {
                V split = outer;
                if (rows[i].notch > 0)
                    split = addV(outer, scaleV(across, -s * rows[i].notch));
                Color vane = j ? (i % 2 ? 0x0b5b99 : 0x12417d) : (i % 2 ? 0x38e9fa : 0x18bedf);
                quad(shaft[j], edge[j], split, root[j], vane);
                if (rows[i].notch > 0)
                    tri(root[j], split, outer, j ? 0x072953 : 0xf5ffff);
            }
            edge[j] = outer;
        }
        if (i) quad(shaft[0], shaft[1], root[1], root[0], i < 3 ? 0x16416d : 0xe9fffc);
        shaft[0] = root[0];
        shaft[1] = root[1];
    }
}

void dfWindFeather(V center, V right, float time, float gain, float distance) {
    if (gain < .01f) return;
    // Keep a cool rim in front of the sun. Ease up to a wider edge when
    // the original dash is thinner than a pixel on the cover display.
    float far = clamp((distance - 27) / 60, 0, 1);
    float ink = (.075f + .321f * far) * gain;
    float bevel = .052f * (1 - far) * gain;
    const float radius = 5.925f;
    for (int i = 0; i < 24; i++) {
        float t = time * .372f + PI * i / 12;
        V u = radial(right, t), v = radial(right, t + .218f);
        bool key = i % 3 == 0;
        float width = gain * (key ? .341f : .191f);
        enamel(center, u, v, radius, ink, 0x225072);
        enamel(center, u, v, radius - ink, width, key ? 0xffbd3a : 0xfff2a2);
        if (bevel > .001f)
            enamel(center, u, v, radius - ink - width, bevel, key ? 0xa05034 : 0x366484);
        if (i % 6 == 0) {
            V mid = radial(right, t + .109f);
            V tip = addV(center, scaleV(mid, radius + .995f * gain));
            V a = addV(center, scaleV(u, radius)), b = addV(center, scaleV(v, radius));
            V foot = scaleV(addV(a, b), .5f);
            tri(a, tip, foot, 0x1f7797);
            tri(foot, tip, b, 0x64f7ee);
        }
    }
    if (gain >= .07f) bluePlume(center, right, time, gain);
}
