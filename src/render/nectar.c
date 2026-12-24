#include "rig.h"

// Small enough to share one actor submission. A stand has three stems
// with individual landing points. No articulated model or per-bug AI.
static void lightTips(int first) {
    for (int i = first; i < nv; i++)
        verts[i].a = 0;
}

static void stalk(V base, V tip, int host, float n, float d) {
    Color stem = host == HUMMING_FERN ? 0x439798 : 0x67863e;
    float c = cosf(n), s = sinf(n);
    V root = addV(base, (V){.031f, 0, -.021f});
    V mid = addV(base, scaleV(addV(tip, scaleV(base, -1)), .54f));
    tri(base, root, tip, stem);
    tri(base, addV(base, (V){-.019f, 0, -.03f}), tip, stem);
    for (int a = -1; a <= 1; a += 2) {
        V out = {a * .18f * c, .18f, a * .18f * s};
        tri(base, addV(mid, out), mid, stem);
        if (host == SILVER_REED) {
            V turn = {-.03f * s, 0, .03f * c}; // In front of the leaf below, not in it
            tri(base, addV(mid, turn), addV(addV(tip, scaleV(out, 1.31f)), turn), 0x7caa72);
        } else if (host == HUMMING_FERN) {
            for (int j = 0; j < 3; j++) {
                V b = addV(mid, (V){0, .086f * j, 0});
                V e = addV(b, scaleV(out, 1.14f - .16f * j));
                tri(b, e, addV(b, (V){0, .08f, 0}), j == 2 ? 0x6be8cc : 0x279597);
                if (d < 10)
                    tri(b, e, addV(b, (V){.034f * s, .049f, -.034f * c}), 0x5996dd);
            }
        }
    }
    int start = nv;
    Color crown = host == HUMMING_FERN ? 0x91ffef : host == SILVER_REED ? 0xabdedf : 0xff7f78;
    int points = host == SILVER_REED ? 3 : 5;
    for (int j = 0; j < points; j++) {
        float turn = j * (2 * PI / points) + n;
        float rad = host == SILVER_REED ? .035f : .09f;
        float y = host == SILVER_REED ? .16f : .062f;
        V edge = {rad * sinf(turn), y, rad * cosf(turn)};
        V a = addV(tip, edge);
        V b = addV(a, (V){edge.z * .79f, -.023f, -edge.x * .79f});
        V f = addV(a, (V){-edge.z * .79f, -.023f, edge.x * .79f});
        tri(tip, b, f, j % 2 ? crown : shade(crown, 1.24f));
        if (d < 10)
            tri(b, addV(a, (V){0, .018f, 0}), f, crown);
    }
    if (host == HUMMING_FERN)
        lightTips(start);
}

static void insect(V at, float course, float size, int kind, float stroke, float glow, bool close) {
    Joint frame;
    rootJoint(&frame, at, course, size);
    int start = nv;
    float lift = sinf(stroke), reach = cosf(stroke);
    bool fly = kind == DARNER, moth = kind == HUSH_MOTH;
    Color ink = moth ? 0x304985 : 0x392139, edge = fly ? 0x72cbd3 : moth ? 0x72dbe0 : 0xff812d;
    Color face = fly ? 0xdcfffb : moth ? 0xfff7c9 : 0xffd44e;
    for (int side = -1; side <= 1; side += 2) {
        Joint j = frame;
        j.x = addV(scaleV(frame.x, side * reach), scaleV(frame.y, lift));
#define W(x, y, z) transform(&j, (V){x, y, z})
        V leading = W(.195f, 0, .094f), root = W(0, 0, .048f);
        if (fly) {
            for (int i = 0; i < 2; i++) {
                float z = .054f - .09f * i;
                V tip = W(.205f, 0, z + .012f);
                tri(W(0, 0, .03f - .025f * i), tip, W(.18f, .002f, z - .046f), face);
                if (close)
                    tri(W(0, 0, .03f - .025f * i), tip, W(.165f, .012f, z + .012f), edge);
            }
            if (close)
                tri(W(0, 0, .016f), W(.024f, .006f, .082f), W(.007f, .029f, .073f), 0x194882);
        } else {
            V trailing = W(.144f, .012f, -.045f);
            tri(root, leading, trailing, ink);
            tri(root, trailing, W(0, .004f, -.028f), edge);
            tri(W(.01f, 0, -.018f), trailing, W(.072f, 0, -.138f), edge);
            if (close) {
                tri(W(.019f, .007f, .041f), W(.164f, .009f, .08f), W(.141f, .022f, -.006f), edge);
                tri(W(.026f, .011f, .036f), W(.144f, .013f, .057f), W(.083f, .02f, .002f), face);
                quad(W(.077f, .014f, -.048f), W(.103f, .014f, -.073f), W(.08f, .012f, -.107f),
                     W(.054f, .01f, -.076f), ink);
                tri(W(.057f, .016f, -.074f), W(.08f, .017f, -.095f), W(.079f, .017f, -.069f), face);
            }
            if (moth)
                tri(trailing, W(.056f, .009f, -.116f), W(.063f, .006f, -.19f), edge);
        }
#undef W
    }
#define P(x, y, z) transform(&frame, (V){x, y, z})
    Color body = fly ? 0x23738f : moth ? 0xffdd70 : ink;
    V tail = P(0, 0, fly ? -.215f : -.11f), head = P(0, 0, .086f);
    tri(head, P(-.024f, .015f, .035f), tail, body);
    tri(head, P(.024f, .019f, .035f), tail, body);
    if (fly) {
        tri(tail, P(-.014f, .01f, -.182f), P(.014f, .01f, -.182f), 0xf64c4f);
        tri(tail, P(0, -.008f, -.174f), P(0, .018f, -.174f), 0xff675b);
    }
    if (moth) {
        float r = .028f + .056f * glow;
        V v = P(0, .021f, .012f);
        quad(addV(v, (V){0, r, 0}), addV(v, (V){r, 0, r}), addV(v, (V){0, -r, 0}),
             addV(v, (V){-r, 0, -r}), 0xfff0a0);
        tri(addV(v, (V){0, r, 0}), addV(v, (V){r, 0, -r}), addV(v, (V){-r, 0, r}), 0xfffdd8);
        lightTips(start);
    }
#undef P
}

static void colony(const Game *g, const Bloom *b, int kind, float t, float wet, float d) {
    bool moth = kind == HUSH_MOTH, darner = kind == DARNER;
    int hold = g->wild.spray == b->key * 4 + kind ? g->wild.still : 0;
    float attention = clamp((hold - 18) / 48.f, 0, 1);
    float x = b->at.x, z = b->at.z;
    float scale = clamp((18 - d) * .42f, 0, 1);
    float shy = clamp(1.46f - dist(g->p.x - x, g->p.z - z), 0, 1);
    float height = b->host == SILVER_REED ? .784f : .59f;
    for (int i = 0; i < 3; i++) {
        float a = b->key * 2.471f + 2.17f * i;
        float u = x + .286f * sinf(a), v = z + .286f * cosf(a);
        V foot = {u, surface(b->area, u, v) - .072f, v};
        V head = addV(foot, (V){.084f * sinf(a), height + .083f * i, .076f * cosf(a)});
        stalk(foot, head, b->host, a, d);
        if (d > 13 && i == 2)
            continue;
        float phase = t * (1.36f + .21f * i) + a;
        float floatY = .27f + .185f * sinf(phase * 2.1f) + shy * .524f;
        float pull = 1 - .71f * wet;
        float span = .41f + .125f * i, radial = span * pull;
        float course = phase + PI * .5f;
        float flap = sinf(t * (darner ? 43.f : 22.f) + a);
        float rise = (moth ? .27f : .61f) + (darner ? .21f : .56f) * flap;
        V at = addV(head, (V){sinf(phase) * radial, .11f + floatY * pull, cosf(phase) * radial});
        float spark = 0;
        if (darner) {
            // A hunting stop, followed by an unmistakable backwards dart.
            float back = clamp((hold - 58) / 22.f, 0, 1) * clamp((134 - hold) / 27.f, 0, 1);
            float heading = a + .7f * sinf(t * .74f);
            float slide = .39f * sinf(phase * 1.63f) * pull * (1 - attention) - back * .46f;
            at.x = u + sinf(heading) * slide;
            at.z = v + cosf(heading) * slide;
            at.y += .136f + attention * .075f;
            course = heading;
        } else if (moth) {
            spark = fmaxf(.19f * (1 + sinf(phase)),
                          clamp(1 - fabsf(hold - 59.f - i * 23) / 11.f, 0, 1));
            at.y += spark * .207f;
            rise += spark * .43f;
        } else {
            // Rain folds the wings. Stillness gives the eyespots away.
            float settle = fmaxf(wet, attention);
            at = addV(head, scaleV(addV(at, scaleV(head, -1)), 1 - .95f * settle));
            at.y += .089f * settle;
            rise += settle * (1.26f - rise) + attention * (.19f - 1.26f);
            course = a + .64f * sinf(phase) * (1 - settle);
        }
        if (stats.census && faunaFramed(at.x, at.y, at.z))
            stats.wingsInFrame++;
        ++stats.insects;
        insect(at, course, scale * (1.04f - .118f * i), kind, rise, spark, d < 8);
    }
}

void showWings(const Game *g) {
    FlowerBed bed = localFlowers(&g->p);
    if (!bed.count)
        return;
    int first = nv;
    int minute = localMinute(&g->p);
    float rain = weatherAt(&g->p).rain;
    for (int i = 0; i < bed.count; i++) {
        const Bloom *b = nectarBeds + bed.ids[i];
        float x = b->at.x, z = b->at.z;
        float d = dist(x - eye.x, z - eye.z);
        if (d >= 18 || d < .52f || !inView(x, z, 1.33f))
            continue;
        colony(g, b, insectAt(b, minute), g->tick * DT, rain, d);
    }
    stats.nectarTris += (nv - first) / 3;
}

// The stag carries three members of the colony. Local offsets keep a
// landing attached to the moving rack through a turn or a listening bow.
void roostOnTines(const Joint *head, float t, float speed) {
    int first = nv;
    for (int k = 0; k < 3; k++) {
        float phase = t * 1.595f + k * 2.0944f;
        float rise = fmaxf(clamp(3.2f * speed, 0, 1), clamp(1.85f * sinf(phase), 0, 1));
        V perch = k == 0   ? (V){-.92f, 2.64f, .632f}
                  : k == 1 ? (V){.729f, 2.98f, .531f}
                           : (V){-.31f, 2.835f, .937f};
        V offset = {.21f * rise * cosf(phase * 2),
                    .036f + rise * (.24f + .15f * sinf(t * 5.4f + k)),
                    .23f * rise * sinf(phase * 2)};
        V at = transform(head, addV(perch, offset));
        if (stats.census && faunaFramed(at.x, at.y, at.z))
            stats.wingsInFrame++;
        ++stats.insects;
        insect(at, phase * .45f, .814f, HUSH_MOTH, .63f + .49f * sinf(t * 23.2f + k) * rise,
               .57f + .34f * rise, true);
    }
    stats.nectarTris += (nv - first) / 3;
}
