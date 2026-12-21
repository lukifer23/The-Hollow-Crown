#include "rig.h"

// The red lacquer, folded blanket and forked barley flag distinguish the
// passenger cart from Tippet's blue market wagon, even in the rain.
static const Color red = 0xbf4233, yellow = 0xffbb44, wood = 0x814334;

static V pt(const Joint *j, float x, float y, float z) {
    return transform(j, (V){x, y, z});
}
static void board(const Joint *j, float x, float y, float z, float w, float h, float d, Color c) {
    V l = pt(j, x - w, y + h, z - d), r = pt(j, x + w, y + h, z - d),
      u = pt(j, x + w, y + h, z + d), v = pt(j, x - w, y + h, z + d);
    V drop = scaleV(j->y, -2 * h);
    V a = addV(l, drop), b = addV(r, drop), e = addV(u, drop), f = addV(v, drop);
    quad(l, v, u, r, c);
    quad(l, r, b, a, shade(c, .81f));
    quad(r, u, e, b, shade(c, .64f));
    quad(u, v, f, e, shade(c, .77f));
    quad(v, l, a, f, shade(c, .72f));
    quad(a, b, e, f, shade(c, .59f));
}

static void tire(const Joint *j, int side, float z, float spin, bool far) {
    float x = side * .651f;
    V hub = pt(j, x, .381f, z), pin = pt(j, side * .782f, .381f, z);
    if (far) {
        limb(hub, pin, .376f, .359f, 8, 0x452a36);
        return;
    }
    V a = pt(j, x, .762f, z), b = pt(j, side * .743f, .762f, z), c = pt(j, side * .743f, .695f, z);
    for (int k = 1; k <= 12; k++) {
        float t = k * PI / 6, cy = cosf(t), sy = sinf(t);
        V d = pt(j, x, .381f + .381f * cy, z + .381f * sy);
        V e = pt(j, side * .743f, .381f + .381f * cy, z + .381f * sy);
        V f = pt(j, side * .743f, .381f + .314f * cy, z + .314f * sy);
        quad(a, d, e, b, shade(0x38263a, .84f + .33f * cy));
        quad(b, e, f, c, shade(0xb8622d, .93f + .23f * cy));
        quad(c, f, d, a, shade(wood, .72f));
        a = d;
        b = e;
        c = f;
        if (k % 2 == 0) {
            float angle = t + spin;
            V l = pt(j, side * .709f, .381f + .345f * cosf(angle - .062f),
                     z + .345f * sinf(angle - .062f));
            V r = pt(j, side * .709f, .381f + .345f * cosf(angle + .062f),
                     z + .345f * sinf(angle + .062f));
            V base = pt(j, side * .709f, .381f, z);
            V dir = vector(j, (V){0, -.023f * sinf(angle), .023f * cosf(angle)});
            quad(addV(base, scaleV(dir, -1)), l, r, addV(base, dir), 0xea9442);
        }
    }
    limb(hub, pin, .102f, .075f, 7, yellow);
}

static void cart(const Game *g, const Joint *j, bool riding, bool far) {
    float spin = riding ? g->cart.distance / .381f : .6f;
    board(j, 0, .456f, 0, .559f, .071f, 1.02f, wood);
    board(j, 0, .71f, -.231f, .487f, .179f, .224f, 0x72323a);
    board(j, 0, .864f, -.233f, .526f, .056f, .258f, 0x3f9992);
    for (int side = -1; side <= 1; side += 2) {
        board(j, .525f * side, .648f, 0, .056f, .16f, 1.081f, red);
        board(j, .53f * side, .802f, 0, .062f, .032f, 1.101f, yellow);
        board(j, 0, .6f, side, .524f, .137f, .061f, red);
        board(j, 0, .751f, side, .551f, .032f, .081f, yellow);
        if (!far) {
            limb(pt(j, -.65f, .381f, side * .62f), pt(j, .65f, .381f, side * .62f), .041f, .041f, 5,
                 wood);
            board(j, side * .48f, .697f, -1.066f, .047f, .212f, .035f, 0x662e31);
            if (!riding) {
                V end = pt(j, .356f * side, 1.274f, .183f);
                limb(pt(j, .413f * side, .57f, .29f), end, .046f, .033f, 6, wood);
                limb(end, pt(j, .512f * side, 1.274f, .183f), .065f, .052f, 6, yellow);
            }
        }
        for (int axle = -1; axle <= 1; axle += 2)
            tire(j, side, .62f * axle, spin, far);
    }
    if (far)
        return;
    // The return spring sits inside a small drum under the footboard.
    for (int side = -1; side <= 1; side += 2) {
        float x = side * .598f;
        limb(pt(j, x, .649f, 0), pt(j, x + .029f * side, .649f, 0), .16f, .16f, 10, 0x48273a);
        V prev = pt(j, x + .038f * side, .649f, 0);
        for (int k = 1; k <= 14; k++) {
            float a = k * .76f;
            V next = pt(j, x + .038f * side, .649f + .009f * k * sinf(a), .009f * k * cosf(a));
            limb(prev, next, .014f, .013f, 4, yellow);
            prev = next;
        }
    }
    // The child's initials on a folded roll tied over the tailboard.
    limb(pt(j, -.473f, .889f, -.824f), pt(j, .473f, .889f, -.824f), .168f, .168f, 9, 0xffd59b);
    for (int sign = -1; sign <= 1; sign += 2) {
        float x = sign * .345f;
        limb(pt(j, x - .039f, .889f, -.824f), pt(j, x + .039f, .889f, -.824f), .174f, .174f, 9,
             0x258883);
        limb(pt(j, sign * .098f, .86f, -1.09f), pt(j, 0, .654f, -1.09f), .022f, .024f, 4, 0xffedab);
        limb(pt(j, sign * .303f, .76f, -1.08f), pt(j, sign * .215f, .564f, -1.08f), .027f, .027f, 4,
             wood);
    }
    for (int k = 0; k < 6; ++k) {
        bool got = (g->p.chimes | (riding ? g->cart.ringing : 0)) & (1 << k);
        float x = .12f * (k < 3 ? k - 3 : k - 2);
        limb(pt(j, x, .623f, -1.069f), pt(j, x, .545f + .036f * (k % 3), -1.076f), .021f, .042f, 5,
             got ? 0xffffa5 : 0xd57c31);
    }
}

static void flag(const Game *g, float x, float y, float z, bool far) {
    taper(x, y - .21f, z, .065f, .049f, 2.94f, 5, wood);
    taper(x, y + 2.73f, z, .102f, .035f, .16f, 6, yellow);
    float gust = .091f * sinf(.065f * g->poseTime + x * .47f);
    V l = {x, y + 2.587f, z}, r = {x + .806f, y + 2.5f, z + gust};
    V u = {x, y + 2.076f, z}, k = {r.x, y + 2.015f, r.z},
      m = {x + .543f, y + 2.248f, z + gust * .69f};
    tri(l, r, m, red);
    tri(l, m, u, red);
    tri(u, m, k, red);
    if (!far) {
        V a = {x + .231f, y + 2.312f, z + .03f};
        limb(addV(a, (V){0, -.174f, 0}), addV(a, (V){0, .183f, 0}), .023f, .012f, 4, yellow);
        for (int i = 0; i < 2; i++)
            for (int s = -1; s <= 1; s += 2)
                limb(addV(a, (V){0, i * .093f - .064f, 0}),
                     addV(a, (V){s * .084f, i * .093f + .051f, 0}), .026f, .01f, 4, yellow);
    }
}

void brakeCart(const Game *g, int site) {
    bool drive = site < 0;
    float x = drive ? g->p.x : sites[site].x, z = drive ? g->p.z : sites[site].z;
    bool far = !drive && dist(eye.x - x, eye.z - z) > 16;
    float y = ground(x, z);
    Joint j;
    rootJoint(&j, (V){x, y, z}, drive ? g->face : PI, 1);
    if (!drive) {
        flag(g, x + .625f, y, z + .997f, far);
        // A stop without a cart has fixed chocks and a bell.
        if ((site == CART_MID && g->p.carriage < CART_BIRCHES) ||
            (site == CART_LOW && g->p.carriage < CART_DELIVERED) ||
            (g->cart.active && site == g->inspected)) {
            board(&j, 0, .297f, 0, .668f, .144f, 1.143f, wood);
            board(&j, 0, .463f, 0, .679f, .037f, 1.152f, red);
            taper(x, y + .493f, z, .17f, .11f, .693f, 5, wood);
            taper(x, y + 1.186f, z, .24f, .107f, .295f, 8, yellow);
            return;
        }
    }
    // Plane of the two axles. Follow both the full grade and the crossfall.
    float front = ground(x + j.z.x * .66f, z + j.z.z * .66f),
          rear = ground(x - j.z.x * .66f, z - j.z.z * .66f);
    float right = ground(x + j.x.x * .61f, z + j.x.z * .61f),
          left = ground(x - j.x.x * .61f, z - j.x.z * .61f);
    float tilt = atanf((right - left) / 1.22f), slope = atanf((front - rear) / 1.32f);
    j.pos.y = (front + rear + left + right) * .25f + .381f * (1.f / (cosf(slope) * cosf(tilt)) - 1);
    rotateJoint(&j, &j, (V){0}, -slope, 0, tilt);
    contact(FIELD, x, z, .8f, 1.062f, 186);
    cart(g, &j, drive, far);
    if (drive)
        postRider(g, &j);
}
void cartCamera(const Game *g) {
    const Site *s = sites + g->inspected;
    yaw = .859f;
    pitch = .639f;
    eye = (V){s->x - 3.72f * sinf(yaw), ground(s->x, s->z) + 1.96f, s->z - 3.72f * cosf(yaw)};
    if (g->inspected == CART_MID && g->p.carriage >= CART_BIRCHES)
        yaw -= .202f;
}
