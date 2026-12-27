#include "trestle.h"
#include "manners.h"
#include "pelt.h"

static float rising(const Game *g) {
    float k = 1;
    if (g->page == QUAY_PAGE && g->quay.mode == QUAY_CHANGE) {
        k = clamp((g->quay.age - 11) * .011f, 0, 1);
        k = k * k * (3 - 2 * k);
    }
    return g->p.quay & FLOOD_UP ? k : 1 - k;
}
void townFlag(const Game *g) {
    float t = g->poseTime * DT;
    V foot = {-4.56f, .11f, -10.68f}, up = {foot.x, 2.786f, foot.z};
    limb(foot, up, .064f, .049f, 6, PILE_BEAM);
    // On deck the finial and knot each cover only a few pixels. The
    // letter view brings the traveler up close to the braided loops.
    bool close = g->page == QUAY_PAGE && g->quay.mode == QUAY_OUT;
    if (close)
        ball(up, .106f, LATE_LIGHT);
    else {
        V mid = {up.x, up.y + .018f, up.z};
        linkBeam((V){up.x, up.y - .102f, up.z}, mid, .032f, .107f, 6, LATE_LIGHT);
        linkBeam(mid, (V){up.x, up.y + .11f, up.z}, .107f, .001f, 6, LATE_LIGHT);
    }
    for (int i = 0; i < 5; i++) {
        float a = i * .2f, b = a + .2f;
        V p = {up.x + 1.81f * a, up.y - .16f - a * .33f, up.z + a * .24f * sinf(t * 4 - i)};
        V q = {up.x + 1.81f * b, up.y - .16f - b * .33f, up.z + b * .24f * sinf(t * 4 - i - 1)};
        quad(p, q, (V){q.x, q.y - .864f + b * .798f, q.z}, (V){p.x, p.y - .864f + a * .798f, p.z},
             i == 1 ? PILE_CREAM : PILOT_BLUE);
    }
    V knot = {foot.x, 1.59f, foot.z};
    if (close) {
        tiedStrand(knot, .43f, t);
        return;
    }
    // Keep both holes and the free ends of the ribbon in silhouette.
    box3(knot.x, knot.y, knot.z, .065f, .06f, .067f, 0xff835e);
    for (int side = -1; side <= 1; side += 2) {
        V a = {foot.x + side * .228f, 1.771f, foot.z - .069f};
        V b = {foot.x + side * .267f, 1.607f, foot.z - .049f};
        V tail = {foot.x + .168f * side + .053f * sinf(t * 4), 1.362f, foot.z - .052f};
        V hem = tail;
        hem.x += side * .078f;
        linkBeam(knot, a, .037f, .04f, 3, RAG_RED);
        linkBeam(a, b, .042f, .045f, 3, RAG_RED);
        linkBeam(b, knot, .048f, .035f, 3, RAG_RED);
        quad((V){foot.x + side * .056f, 1.59f, foot.z}, knot, tail, hem, RAG_RED);
    }
}
// A broad surface, then narrow broken reflections of the bright fronts.
// Never weld either into the reusable deck.
static void estuary(float y, float t) {
    quad((V){-74, y, -70}, (V){74, y, -70}, (V){74, y, 67}, (V){-74, y, 67}, DEEP_ESTUARY);
    for (int j = 0; j < 66; j++) {
        float a = t * .75f + j * 1.84f;
        float x = -9.7f + (j * 37 % 66) * .293f + .21f * cosf(a), z = -4.8f + j * .144f;
        float w = .263f + .22f * sinf(j * 2.535f + t);
        quad((V){x - w, y + .014f, z}, (V){x + w, y + .014f, z + .012f},
             (V){x + w + .1f, y + .014f, z + .059f}, (V){x - w + .084f, y + .014f, z + .062f},
             j % 7 ? 0x30959f : 0xa6dfd6);
    }
    for (int i = 0; i < 15; i++) {
        float x = -32 + i * 4.6f, z = -30 - (i * 23 % 20);
        float b = .155f * cosf(t * 1.7f + i * .75f), rise = 2.26f + (i * 7 % 5);
        linkBeam((V){x, y + b, z}, (V){x + .37f, y + rise + b, z}, .059f, .051f, 4, TARRED);
        tri((V){x + .489f, y + rise + b, z}, (V){x + .151f, y + .537f + b, z},
            (V){x + rise * .54f, y + .45f + b, z + .28f}, i % 4 ? PILE_CREAM : TILE_RED);
        limb((V){x - 1.66f, y + .23f + b, z}, (V){x + 2.033f, y + .37f + b, z}, .358f, .173f, 5,
             PILE_SHADE);
    }
}
static void smallSkiff(const Game *g, float y, float t) {
    const Quaybook *s = &g->quay;
    // Stay in the open lane between the near quay and the two rails.
    float x = rowlock(s, 0) / (float)PLANK_SPAN, z = -2.93f;
    V center = {x, y + .264f + .06f * sinf(t * 2), z};
    // A flared gunwale, two benches and a bright hook to aim for.
    for (int end = -1; end <= 1; end += 2) {
        V prow = {x + end * 1.318f, center.y + .235f, z};
        for (int side = -1; side <= 1; side += 2) {
            V last = prow;
            for (int i = 1; i <= 5; i++) {
                float angle = (5 - i) * .31415927f;
                V p = {x + end * 1.318f * sinf(angle), center.y + .149f + .072f * sinf(angle),
                       z + side * .462f * cosf(angle)};
                V keel = {p.x, center.y - .34f, z}, back = {last.x, center.y - .34f, z};
                quad(back, last, p, keel, side == 1 ? PILOT_BLUE : RAIL_GREEN);
                linkBeam(last, p, .054f, .054f, 4, PILE_CREAM);
                last = p;
            }
        }
        box3(x + end * .541f, center.y + .1f, z, .113f, .054f, .384f, PIER_HONEY);
        V dip = {x + end * .547f, y + .041f, z + end * .692f};
        limb((V){x + end * .234f, center.y + .261f, z}, dip, .035f, .047f, 5, PILE_BEAM);
        limb(dip, (V){x + end * .663f, y + .026f, z + end * .867f}, .092f, .109f, 5, TILE_RED);
    }
    taper(x, center.y, z, .117f, .096f, 1.212f, 7, TARRED);
    taper(x, center.y + .954f, z, .154f, .194f, .257f, 7, LATE_LIGHT);
    float wind = sideWind(s, g->p.quay & FLOOD_UP) / (float)PLANK_SPAN;
    float u = s->flight                           ? 1.f - (float)s->flight / ROPE_FLIGHT
              : s->text || s->mode == QUAY_LANDED ? 1
                                                  : 0;
    V from = {0, .951f, -6.76f};
    V end = {s->aim + wind, center.y + .798f, z};
    V ring = between3(from, end, u);
    ring.y += 7.96f * u * (1 - u);
    if (s->text == 1 || s->mode == QUAY_LANDED)
        ring.x = x;
    if (u > 0) {
        V at = from;
        for (int i = 1; i <= 8; i++) {
            float f = i * .125f;
            V next = between3(from, ring, f);
            next.y -= .92f * f * (1 - f);
            linkBeam(at, next, .037f, .032f, 4, PILE_CREAM);
            at = next;
        }
    }
    for (int i = 0; i < 12; i++) {
        float a = i * PI / 6, b = (i + 1) * PI / 6;
        float r = g->p.tallrain & FAST_KNOT ? .965f : .7f;
        linkBeam((V){ring.x + r * cosf(a), ring.y, ring.z + r * sinf(a)},
                 (V){ring.x + r * cosf(b), ring.y, ring.z + r * sinf(b)}, .054f, .053f, 5,
                 i % 3 == 0 ? RAG_RED : PILE_CREAM);
    }
    if ((g->p.quay & PENNANT_ON) && wind != 0) {
        float d = wind * .61f, x0 = -.28f;
        tri((V){x0, 1.28f, -4.77f}, (V){x0, 1, -4.77f},
            (V){x0 + d, 1.016f, -4.77f + .086f * sinf(4 * t)}, RAG_RED);
    }
}
void trestleLife(const Game *g) {
    float flood = rising(g), t = g->poseTime * DT, x = (flood - .5f) * 15.51f;
    float water = -2.172f + 1.428f * flood;
    unsigned k = g->p.quay;
    estuary(water, t);
    paintShop(x, water + .576f + .031f * sinf(t * 1.75f), k & MARK_DOOR, t);
    if (k & MARK_RING)
        tiedStrand((V){k & MARKED_EAST ? 10.61f : -10.61f, .9f, -2.68f}, .957f, t);
    namedBoat(k, t);
    if (g->page == QUAY_PAGE && (g->quay.mode == QUAY_CAST || g->quay.mode == QUAY_LANDED))
        smallSkiff(g, water, t);
    figure(g, (Guest){3, 3, 2, 1, 4, POST_RIDER}, (V){-6.6f, 0, -11.82f}, PI - .54f,
           g->page == TALK && g->dialog == NETTY ? 0 : 4, NETTY);
    bool talk = g->page == QUAY_PAGE &&
                (g->quay.mode == QUAY_PAY || g->quay.mode == QUAY_SHOP || g->quay.mode == QUAY_SEW);
    figure(g, (Guest){5, 1, 3, 3, 3, SMITH_APRON}, (V){6.6f, 0, -11.82f}, -PI + .39f, talk ? 0 : 4,
           VENN);
}
static void angleTo(V at, V aim) {
    eye = at;
    yaw = atan2f(aim.x - eye.x, aim.z - eye.z);
    pitch = atan2f(eye.y - aim.y, dist(aim.x - eye.x, aim.z - eye.z));
    setSightline();
}
bool trestleCamera(const Game *g) {
    if (g->page == TALK && g->dialog == NETTY) {
        angleTo((V){-5.47f, 1.315f, -14.04f}, (V){-6.66f, 1.043f, -11.82f});
        trestleLife(g);
        return true;
    }
    if (g->page != QUAY_PAGE)
        return false;
    switch (g->quay.mode) {
    case QUAY_OUT:
        angleTo((V){-3.17f, 2.265f, -7.88f}, (V){-3.9f, 1.62f, -10.71f});
        break;
    case QUAY_SHOP:
    case QUAY_SEW:
    case QUAY_PAY:
        angleTo((V){5.63f, 1.427f, -14.13f}, (V){6.62f, 1.017f, -11.82f});
        break;
    case QUAY_CHANGE:
    case QUAY_WATCH:
        angleTo((V){0, 5.4f, -17.69f}, (V){0, -.68f, 0});
        break;
    case QUAY_TIE:
    case QUAY_ROLL:
    case QUAY_KNOT: {
        int side = g->quay.mode == QUAY_KNOT ? ribbonSlip(&g->p) : loadedSlip(&g->p);
        float j = side == EBB_SLIP ? -1 : 1;
        // Leave the bow above the choice tabs. The iron ring is fixed,
        // the brass fish on the door rides up with the shop.
        bool ring = g->quay.mode == QUAY_KNOT && (g->p.quay & MARK_RING);
        float water = rising(g);
        angleTo((V){j * (ring ? 10.12f : 8.942f), 2.537f, -9.78f},
                (V){j * (ring ? 10.61f : 9.1f), ring ? -.572f : -1.746f + water * .899f, -2.19f});
        break;
    }
    case QUAY_CHOOSE:
    case QUAY_CHECK:
    case QUAY_LAUNCH:
        angleTo((V){-3.171f, 3.67f, 12.31f}, (V){0, 1.031f, 20.41f});
        break;
    case QUAY_CAST:
    case QUAY_LANDED:
        angleTo((V){0, 8.42f + 1.428f * rising(g), -9.14f},
                (V){0, -3.82f + 1.428f * rising(g), -2.93f});
        break;
    case QUAY_LOFT:
        angleTo((V){-15.16f, 2.09f, 10.33f}, (V){-16.55f, .815f, 13.18f});
        break;
    default:
        return false;
    }
    // A selected camera owns the moving scene as well as the view.
    if (g->quay.mode == QUAY_OUT)
        townFlag(g);
    else
        trestleLife(g);
    return true;
}
