#include "dungeon.h"

// Jemima sells nesting buckets. A ribbon on the last handle unrolls
// a little way behind her. The empty striped canopy marks her pitch.
enum {
    STAVE = 0x965432, SPOKE = 0xf2bb5d, ROPE = 0xffebba, WAX = 0xe34c30,
    RIM = 0x403647, MAIL_BLUE = 0x226e83, HANDLED = 0xe9a62e
};
static const Guest jemima = {2, 3, 5, 1, 2, PATCHWORK};
typedef struct {
    V foot;
    float s, c, slope, bank;
} Axle;
static V carriage(const Axle *a, float x, float y, float z) {
    return (V){a->foot.x + x * a->c + z * a->s, a->foot.y + y + z * a->slope + x * a->bank,
               a->foot.z - x * a->s + z * a->c};
}
static void timber(const Axle *a, float x, float y, float z, float breadth, float length,
                   float radius, Color col) {
    linkBeam(carriage(a, x - breadth, y, z - length), carriage(a, x + breadth, y, z + length),
             radius, radius, 4, col);
}

static void pail(V foot, float r, Color hue, bool near) {
    taper(foot.x, foot.y, foot.z, r * .7f, r, r * 1.5f, near ? 7 : 5, hue);
    float y = foot.y + r * 1.5f;
    taper(foot.x, y, foot.z, r * 1.05f, r * 1.05f, .04f, near ? 7 : 5, RIM);
    if (!near)
        return;
    taper(foot.x, y + .04f, foot.z, r * .87f, r * .87f, .012f, 6, shade(hue, .45f));
    V a = {foot.x - r, y, foot.z}, b = {foot.x + r, y, foot.z};
    V high = {foot.x, y + 1.04f * r, foot.z};
    linkBeam(a, high, .021f, .02f, 3, ROPE);
    linkBeam(b, high, .021f, .02f, 3, ROPE);
}

static void roundel(const Axle *a, V hub, float phase, bool close, Color paint) {
    V end = hub;
    end.x += a->c * .09f;
    end.z -= a->s * .09f;
    if (!close) {
        limb(hub, end, .38f, .38f, 7, STAVE);
        return;
    }
    V last = {0};
    for (int i = 0; i <= 10; ++i) {
        float angle = phase + 2 * PI * i / 10;
        float t = .348f * sinf(angle);
        V v = {hub.x + a->s * t, hub.y + .348f * cosf(angle), hub.z + a->c * t};
        if (i)
            linkBeam(last, v, .058f, .058f, 4, i == 1 ? ROPE : RIM);
        if (!(i & 1) && i < 10)
            linkBeam(hub, v, .049f, .029f, 3, i ? paint : WAX);
        last = v;
    }
    limb((V){hub.x - a->c * .09f, hub.y, hub.z + a->s * .09f}, end, .083f, .083f, 5, HANDLED);
}

static float bedHeight(const Axle *a, int area, float x, float z) {
    V foot = carriage(a, x, 0, z);
    return surface(area, foot.x, foot.z);
}
static void cart(const Game *g, CartPose pos, bool close, bool stopped) {
    unsigned k = g->p.wheel;
    Axle a = {{pos.x, surface(pos.area, pos.x, pos.z), pos.z}, sinf(pos.yaw), cosf(pos.yaw), 0, 0};
    if (pos.area == WINDMERE || pos.x < -12) {
        a.slope = (bedHeight(&a, pos.area, 0, .67f) - bedHeight(&a, pos.area, 0, -.67f)) / 1.34f;
        a.bank = bedHeight(&a, pos.area, .5f, 0) - bedHeight(&a, pos.area, -.5f, 0);
    }
    int age = cartAge(k);
    float roll = (age < CART_PARKED ? age : CART_PARKED) * .09f;
    bool broken = !(k & ON_AXLE);
    if (broken)
        a.bank += .13f;
    for (int end = -1; end <= 1; end += 2) {
        timber(&a, 0, .396f, end * .65f, .71f, 0, .079f, RIM);
        for (int side = -1; side <= 1; side += 2) {
            V at = carriage(&a, side * .55f, .4f, end * .65f);
            if (side == -1 && end == -1 && broken) {
                V lower = {at.x, surface(pos.area, at.x, at.z), at.z};
                limb(lower, at, .18f, .15f, 4, WAX);
            } else {
                at.y = surface(pos.area, at.x, at.z) + .385f;
                roundel(&a, at, roll, close, rimFrom(k) == CRATE_RIM && end == -1 && side == -1 ? ROPE : SPOKE);
            }
        }
        timber(&a, end * .35f, .69f, 0, 0, .92f, .12f, MAIL_BLUE);
        timber(&a, end * .37f, .56f, 0, 0, .92f, .105f, STAVE);
    }
    timber(&a, 0, .56f, 0, 0, .92f, .34f, STAVE);
    if (k & GOODS_IN)
        return;
    // With the cart end-on the traveler's coat can hide every wheel.
    // Put the cooper's sample out to the orchard side, high on a spar.
    V top = carriage(&a, -.39f, 2.58f, -.62f);
    V hook = {top.x - .98f * a.c, top.y, top.z + .98f * a.s};
    linkBeam(carriage(&a, -.39f, .66f, -.62f), top, .069f, .045f, 4, STAVE);
    linkBeam(top, hook, .055f, .04f, 4, STAVE);
    float swing = .09f * sinf(g->poseTime * .046f);
    V sample = {hook.x + swing, hook.y - .57f, hook.z};
    pail(sample, .216f, SPOKE, close);
    if (!close)
        linkBeam(hook, (V){sample.x, sample.y + .3f, sample.z}, .039f, .035f, 3, ROPE);
    else
        linkBeam(hook, (V){sample.x, sample.y + .54f, sample.z}, .025f, .025f, 3, ROPE);
    if (!stopped && age < CART_PARKED)
        for (int side = -1; side <= 1; side += 2)
            linkBeam(carriage(&a, side * .32f, .62f, .74f), carriage(&a, side * .31f, .84f, 1.52f),
                     .046f, .035f, 4, STAVE);
    V load = carriage(&a, 0, .77f, 0);
    pail(load, .365f, WAX, false);
    for (int i = 0; i < 6; i++) {
        float h = load.y + .42f + .092f * i;
        taper(load.x, h, load.z, .34f, .384f, .095f, 7, i % 2 ? ROPE : MAIL_BLUE);
    }
    V knot = carriage(&a, 0, 1.84f, 0);
    for (int side = -1; side <= 1; side += 2)
        linkBeam(carriage(&a, side * .28f, 1.61f, 0), knot, .03f, .026f, 3, RIM);
    float wave = sinf(g->poseTime * .066f) * .11f;
    linkBeam(knot, carriage(&a, wave, 1.75f + wave, -.66f), .066f, .085f, 3, WAX);
    if (close && stopped && broken)
        pail(carriage(&a, 0, .78f, -.61f), .22f, SPOKE, true);
}

static void stall(const Game *g, bool close) {
    unsigned k = g->p.wheel;
    const Site *s = &sites[BUCKET_STALL];
    float x = s->x, z = s->z - .69f;
    for (int j = -1; j < 2; j += 2)
        box3(x + j * 1.17f, 0, z, .05f, 2.42f, .05f, STAVE);
    for (int i = -3; i <= 3; ++i) {
        Color c = i & 1 ? MAIL_BLUE : ROPE;
        box3(x + i * .38f, 2.36f, z, .19f, .13f, .92f, c);
        box3(x + i * .38f, 2.14f + (i & 1) * .05f, z + .87f, .18f, .24f, .04f, c);
    }
    box3(x, .62f, z + .66f, .91f, .095f, .28f, STAVE);
    box3(x, 0, z + .66f, .85f, .62f, .21f, MAIL_BLUE);
    if (k & GOODS_IN) {
        float t = g->poseTime * DT;
        bool bells = k & WATER_MUSIC;
        for (int i = 0; i < 3; ++i) {
            float top = bells ? 1.42f - i * .18f + .04f * sinf(t * 3 + i) : .716f;
            V foot = {x - .66f + i * .615f, top, z + .78f};
            pail(foot, .3f - i * .048f, i == 1 ? ROPE : i ? WAX : HANDLED, close);
            if (bells)
                box3(foot.x, foot.y + .28f, foot.z, .012f, 2.1f - foot.y, .012f, SPOKE);
        }
    }
}

static void pageMark(const Game *g, int id, float t) {
    const Site *s = &sites[id];
    if (!inView(s->x, s->z, 1.6f) || !wheelStands(g, id))
        return;
    float x = s->x, z = s->z, y = surface(s->area, x, z);
    if (id == HOOP_SIGN) {
        box3(x, y, z, .06f, 1.74f, .06f, STAVE);
        box3(x, y + .86f, z, .52f, .73f, .065f, WAX);
        box3(x, y + 1.16f, z, .061f, .32f, .084f, ROPE);
        box3(x, y + .97f, z, .074f, .116f, .084f, ROPE);
        for (int i = -1; i <= 1; i += 2) {
            float px = x + i * 1.23f, h = surface(s->area, px, z - .56f);
            box3(px, h, z - .56f, .089f, 1.21f, .089f, STAVE);
            box3(px, h + .91f, z - .56f, .107f, .26f, .107f, WAX);
        }
        // The practice hoop is on the left post. Once quiet it stays
        // still on every visit, even when the cart has left Windmere.
        float east = x - 1.23f, south = z - .56f;
        float height = surface(s->area, east, south);
        Axle iron = {.s = 1};
        roundel(&iron, (V){east, height + 1.19f, south + .15f},
                (g->p.wheel & HOOP_QUIET) ? 0 : t * 2, dist(x - g->p.x, z - g->p.z) < 12, STAVE);
    } else if (id == MILL_RIM) {
        for (int j = 0; j < 7; j++) {
            float u = x + .38f * sinf(2.6f * j), h = .5f + .27f * cosf(3.1f * j);
            linkBeam((V){u,y,z-.1f}, (V){u + .13f,y+h,z-.45f}, .057f, .012f, 3, 0x74902e);
        }
        Axle rim = {.s = 1};
        roundel(&rim, (V){x, y + .46f, z}, t * 2.62f, true, SPOKE);
        limb((V){x,y,z+.087f}, (V){x,y+.46f,z+.087f}, .071f,.052f,4, STAVE);
    } else if (id == RAIN_CUPS) {
        bool wet = weatherAt(&g->p).rain >= .2f;
        for (int j = -1; j <= 1; j++) {
            float u = x + j * .43f;
            float h = surface(s->area, u, z);
            pail((V){u,h,z}, .192f - j * .031f, j ? HANDLED : MAIL_BLUE, true);
            float drop = fmodf(t * 1.27f + j + 2, 1.59f);
            if (drop < 1 && wet)
                taper(u, h + 1.36f - drop, z, .032f, .017f, .087f, 4, 0xc2fcff);
        }
    }
}

// On a bright road one broad groove is easier to follow than a trail of
// floating icons. Each piece follows the ground on both sides of the hill.
static void ruts(void) {
    if (!inView(28.5f, 12.5f, 7))
        return;
    for (int i = 0; i < 15; ++i) {
        float x = 34.6f - .858f * i, z = 14.4f - .31f * i + .34f * sinf(.43f * i);
        float h = surface(WINDMERE, x, z);
        float u = x - .64f, v = z - .23f;
        linkBeam((V){x,h+.038f,z}, (V){u,surface(WINDMERE,u,v)+.038f,v}, .06f, .049f, 3, 0x774031);
        if (i % 3 == 1)
            box3(x, h, z + .08f, .1f, .085f, .094f, SPOKE);
    }
}

void roadside(const Game *g) {
    const Save *p = &g->p;
    unsigned k = p->wheel;
    bool still = !(k & ON_AXLE), arrived = cartAge(k) == CART_TICKS;
    if (p->area == WINDMERE) {
        if (still && !rimFrom(k))
            ruts();
        float t = g->poseTime * DT;
        for (int i = MILL_RIM; i <= RAIN_CUPS; ++i)
            pageMark(g, i, t);
    } else if (p->area == FIELD && !still) {
        if (inView(1.8f, -7.8f, 2.3f) &&
            !blocksView(g, (V){1.8f, 2.46f, -8.49f}, 1.21f))
            stall(g, dist(p->x - 1.8f, p->z + 7.8f) < 11);
    } else
        return;
    CartPose pos = cartOnRoad(k);
    if (pos.area != p->area || !inView(pos.x, pos.z, 3.2f))
        return;
    CartPose person = pullingCart(pos, k);
    V feet = {person.x, surface(person.area, person.x, person.z), person.z};
    float d = dist(pos.x - eye.x, pos.z - eye.z);
    if (d < 33 && d > .55f &&
        !blocksView(g, (V){pos.x, surface(pos.area, pos.x, pos.z) + (k & GOODS_IN ? .82f : 2.4f), pos.z}, .92f)) {
        contact(pos.area, pos.x, pos.z, .94f, .9f, 157);
        cart(g, pos, d < 10, still || arrived);
    }
    if (g->page == PLAY && blocksView(g, (V){feet.x, feet.y + 2.05f, feet.z}, .45f))
        return;
    if (still || arrived)
        figure(g, jemima, feet, person.yaw, 4, JEMIMA_CART);
    else
        keepingUp(g, jemima, feet, person.yaw, cartAge(k) * .033f, .78f, JEMIMA_CART);
}
