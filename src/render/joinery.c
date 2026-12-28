#include "room.h"
#include "rig.h"
#include "conversations.h"
#include <stdlib.h>

// Build in a common right-handed frame, facing the carpenter at -Z.
// All corners of the big pieces stay inside their bays, behind the old
// wall line. A pre-existing save standing against the wall stays valid.
enum {
    WALNUT = 0x622f30,
    SHADE = 0x41253a,
    COPPER = 0xd37037,
    BEECH = 0xf4a555,
    LIME = 0xffe8a0,
    LAKE = 0x20676d,
    EMBER = 0xd64234,
    GLASS = 0x67f4d5,
    SEA = 0x193a53,
    IRIS_INK = 0x383466,
    PLUM = 0x91304e,
    MAIZE = 0xffc047,
    LEAF = 0x338273
};
static void place(int start, V at, float yaw) {
    float s = sinf(yaw), c = cosf(yaw);
    for (int k = start; k < nv; k++) {
        Vertex *v = verts + k;
        float x = v->x, z = v->z;
        v->x = at.x + x * c + z * s;
        v->z = at.z - x * s + z * c;
        v->y += at.y;
    }
}
static float bayYaw(int slot) {
    return slot < BAY_FIRST + 2 ? -PI * .5f : PI * .5f;
}
static V bayPos(int spot) {
    Point p = roomBay(spot);
    return (V){p.x, .068f, p.z};
}

static void cabinet(int side) {
    // Slotted saffron cornice. Leave the original posts visible as dividers.
    float x = side * 2.88f;
    box3(x, 1.302f, -5.419f, 1.91f, .133f, .496f, COPPER);
    box3(x, 1.349f, -4.932f, 1.91f, .066f, .046f, MAIZE);
    box3(x, 2.548f, -5.419f, 1.91f, .184f, .496f, WALNUT);
    box3(x, 2.573f, -4.938f, 1.91f, .027f, .046f, BEECH);
    box3(x, 1.314f, -5.857f, 2.19f, 1.378f, .148f, SHADE);
    for (int k = 0; k < 12; k++) {
        float px = side * (1.144f + k * .309f);
        box3(px, 1.435f, -5.703f, .149f, 1.143f, .026f, k % 2 ? SEA : 0x263053);
        tri((V){px - .152f, 2.556f, -4.977f}, (V){px, 2.419f, -4.977f},
            (V){px + .152f, 2.556f, -4.977f}, k % 2 ? MAIZE : COPPER);
    }
    const float frame[] = {1.051f, 2.415f, 3.599f, 4.827f};
    for (int j = 0; j < COUNT(frame); j++) {
        float a = side * frame[j];
        box3(a, 1.332f, -5.38f, .088f, 1.36f, .429f, WALNUT);
        box3(a, 1.435f, -5.32f, .098f, .082f, .372f, COPPER);
    }
}

// The old east wall plane is still the edge of the room. No change
// to floor space, furniture sockets, camera collision or saved positions.
static void mirrorDoor(void) {
    int start = nv;
    box3(0, 0, .68f, 1.22f, 3.36f, .067f, SHADE);
    box3(0, 0, .34f, 1.217f, .64f, .34f, WALNUT);
    for (int j = -1; j <= 1; j += 2) {
        float x = .522f * j;
        box3(x, .081f, .068f, .509f, .48f, .061f, COPPER);
        box3(x, .139f, .024f, .44f, .369f, .026f, PLUM);
        box3(x, .254f, -.041f, .096f, .127f, .062f, MAIZE);
        box3(j * 1.055f, .563f, .337f, .098f, 2.719f, .348f, WALNUT);
        box3(j * 1.006f, .641f, .002f, .035f, 2.415f, .034f, BEECH);
        for (int k = 0; k < 3; k++)
            box3(j * 1.016f, .698f + k * 1.02f, -.018f, .041f, .083f, .035f, MAIZE);
    }
    box3(0, .582f, .309f, 1.104f, .097f, .369f, BEECH);
    box3(0, 2.886f, .298f, 1.107f, .387f, .331f, LAKE);
    box3(0, 3.254f, .32f, 1.169f, .108f, .395f, COPPER);
    box3(0, 2.835f, .32f, 1.118f, .102f, .361f, MAIZE);
    for (int j = -3; j <= 3; j++) {
        float x = .259f * j;
        tri((V){x - .12f, 3.21f, -.04f}, (V){x, 2.986f, -.043f}, (V){x + .12f, 3.21f, -.04f},
            j % 2 ? BEECH : LIME);
    }
    // Bevelled sky glass with diagonal highlights and a little leaf-shaped latch.
    const Color rim[] = {WALNUT, MAIZE, SEA, 0x70c4c5};
    for (int n = 0; n < 4; ++n) {
        float x = -.561f, z = .108f - .026f * n, w = .418f - n * .035f, h = 1.085f - .048f * n;
        V center = {x, 1.753f, z};
        for (int j = 0; j < 8; ++j) {
            float a = (j + .5f) * PI / 4, b = a + PI / 4;
            tri(center, (V){x + w * sinf(a), center.y + h * cosf(a), z},
                (V){x + w * sinf(b), center.y + h * cosf(b), z}, rim[n]);
        }
    }
    quad((V){-.81f, 1.769f, .02f}, (V){-.306f, 2.19f, .02f}, (V){-.306f, 2.404f, .02f},
         (V){-.81f, 1.983f, .02f}, 0xb4efe4);
    quad((V){-.812f, 1.608f, .02f}, (V){-.306f, 2.03f, .02f}, (V){-.306f, 2.097f, .02f},
         (V){-.812f, 1.674f, .02f}, LIME);
    taper(-.182f, 1.393f, .03f, .044f, .091f, .113f, 6, MAIZE);
    taper(-.182f, 1.506f, .03f, .091f, .003f, .137f, 6, LIME);
    // Dowel, clothes hanger and the teeth of a horn comb.
    limb((V){-.31f, 2.712f, .329f}, (V){1.03f, 2.712f, .329f}, .039f, .039f, 6, MAIZE);
    limb((V){.42f, 2.742f, .329f}, (V){.42f, 2.472f, .329f}, .024f, .023f, 5, BEECH);
    for (int s = -1; s <= 1; s += 2)
        limb((V){.42f, 2.524f, .329f}, (V){.42f + .475f * s, 2.298f, .329f}, .026f, .03f, 5,
             COPPER);
    box3(-.461f, .735f, .04f, .211f, .052f, .042f, LIME);
    for (int k = 0; k < 7; k++)
        box3(-.647f + .062f * k, .782f, .04f, .014f, .107f, .021f, LIME);
    place(start, (V){5, 0, 1.2075f}, PI * .5f);
}

static void hangingCoat(const Save *p) {
    int start = nv;
    Color cloth = coats[p->coat], hem = threads[p->stitching.trim];
    for (int s = -1; s <= 1; s += 2) {
        V pin = {.42f + .134f * s, 2.485f, .36f};
        V high = {.42f + .462f * s, 2.297f, .34f};
        V end = {.42f + .498f * s, 1.023f, .323f};
        V fold = {.42f + .263f * s, .932f, .104f};
        V bottom = {.42f, .986f, .197f};
        V neck = {.42f, 2.276f, .212f};
        tri(pin, high, neck, hem);
        quad(high, end, fold, pin, shade(cloth, s < 0 ? .64f : .87f));
        quad(neck, pin, fold, bottom, shade(cloth, s < 0 ? .94f : 1.13f));
        tri((V){.42f, 2.203f, .147f}, pin, (V){.42f, 2.493f, .347f}, hem);
        V a = fold, b = bottom, c = end;
        a.y += .091f;
        b.y += .088f;
        c.y += .112f;
        a.z -= .017f;
        b.z -= .017f;
        c.z -= .017f;
        quad(end, c, a, fold, hem);
        quad(fold, a, b, bottom, hem);
    }
    place(start, (V){5, 0, 1.2075f}, PI * .5f);
}

void buildBays(void) {
    mirrorDoor();
    box3(0, 1.26f, -5.245f, 1.052f, 1.481f, .24f, SHADE);
    cabinet(-1);
    cabinet(1);
    for (int slot = BAY_FIRST; slot <= BAY_LAST; slot++) {
        int head = nv;
        box3(0, -.15f, .05f, 1.22f, .15f, .78f, WALNUT);
        box3(0, 0, .799f, 1.222f, 3.4f, .099f, SEA);
        for (int i = -3; i <= 3; ++i)
            box3(i * .335f, 0, .72f, .158f, 2.857f, .053f, i % 2 ? 0x296572 : 0x23616f);
        box3(0, 2.925f, 0, 1.21f, .27f, .773f, WALNUT);
        box3(0, 2.793f, -.642f, 1.18f, .19f, .132f, COPPER);
        box3(0, 2.779f, -.79f, 1.15f, .06f, .044f, BEECH);
        for (int k = -1; k <= 1; k += 2) {
            box3(k * 1.156f, 0, 0, .07f, 3.185f, .742f, WALNUT);
            box3(k * 1.079f, 0, -.594f, .042f, 2.926f, .079f, COPPER);
            limb((V){k * 1.091f, 2.27f, -.629f}, (V){k * .603f, 2.833f, -.646f}, .121f, .107f, 5,
                 WALNUT);
            for (int i = 0; i < 2; i++)
                box3(k * 1.069f, .14f + 2.11f * i, -.67f, .063f, .144f, .04f, MAIZE);
        }
        // The milk glass above the seat throws a warm pool onto the boards.
        for (int i = -4; i <= 4; i++) {
            float r = (5 - abs(i)) * .038f + .16f, x = i * .191f;
            box3(x, 2.59f - r, .621f, .085f, r, .075f, i % 2 ? MAIZE : LIME);
            tri((V){x - .085f, 2.59f - r, .546f}, (V){x + .085f, 2.59f - r, .546f},
                (V){x, 2.484f - r, .546f}, BEECH);
        }
        box3(0, 2.589f, .554f, 1.1f, .095f, .137f, COPPER);
        for (int k = -3; k <= 3; k++)
            box3(k * .291f, -.03f, 0, .142f, .035f, .679f, k % 2 ? 0xa8593c : 0x93402e);
        place(head, bayPos(slot), bayYaw(slot));
    }
}

static void legs(float w, float h, float d) {
    for (int x = -1; x <= 1; x += 2)
        for (int z = -1; z <= 1; z += 2) {
            float a = w * x, b = d * z;
            taper(a, 0, b, .078, .058, h, 5, WALNUT);
            taper(a, .024f, b, .088, .084, .082f, 6, MAIZE);
        }
}
static void chest(void) {
    legs(.796f, .241f, .395f);
    box3(0, .137f, 0, .872f, .641f, .473f, 0xc46636);
    box3(0, .184f, -.473f, .698f, .493f, .027f, WALNUT);
    box3(0, .241f, -.503f, .617f, .359f, .026f, LAKE);
    for (int j = -1; j <= 1; j += 2) {
        box3(j * .749f, .148f, 0, .063f, .654f, .502f, SHADE);
        for (int i = 0; i < 4; i++)
            box3(j * .745f, .191f + i * .147f, -.503f, .024f, .05f, .032f, BEECH);
        for (int i = 0; i < 3; i++) {
            float x = j * (.263f + .134f * i);
            limb((V){x, .282f, -.535f}, (V){x - j * .149f, .543f, -.533f}, .068f, .012f, 5, MAIZE);
        }
    }
    for (int i = 0; i < 5; ++i) {
        float r = .567f - .063f * i;
        box3(0, .777f + .064f * i, 0, .895f, .065f, r, i % 2 ? 0xd3743a : 0xf0904b);
        for (int j = -1; j <= 1; j += 2)
            box3(j * .745f, .777f + .064f * i, 0, .068f, .086f, r + .024f, SHADE);
    }
    box3(0, .4f, -.533f, .105f, .41f, .057f, MAIZE);
    box3(0, .454f, -.59f, .043f, .142f, .025f, SHADE);
}
static void chair(bool reading) {
    legs(.553f, .531f, .435f);
    box3(0, .435f, 0, .66f, .167f, .509f, WALNUT);
    box3(0, .544f, -.044f, .574f, .218f, .493f, PLUM);
    box3(0, .58f, -.048f, .588f, .035f, .497f, MAIZE);
    box3(0, .556f, .425f, .631f, 1.107f, .115f, PLUM);
    taper(0, 1.561f, .412f, .569f, .221f, .326f, 6, PLUM);
    for (int i = -1; i <= 1; i += 2) {
        taper(i * .661f, .43f, .427f, .081, .069, 1.343f, 7, WALNUT);
        taper(i * .661f, 1.714f, .427f, .097f, .043f, .168f, 6, MAIZE);
        taper(i * .6f, .503f, -.409f, .069f, .05f, .586f, 6, COPPER);
        box3(i * .611f, .994f, 0, .117f, .091f, .591f, BEECH);
        limb((V){0, 1.596f, .296f}, (V){i * .349f, 1.318f, .295f}, .076f, .081f, 5, MAIZE);
        limb((V){i * .349f, 1.318f, .295f}, (V){0, 1.01f, .296f}, .081f, .043f, 5, MAIZE);
    }
    box3(0, .806f, .158f, .391f, .201f, .208f, LAKE);
    box3(0, .883f, .15f, .393f, .062f, .224f, LIME);
    if (reading)
        return;
    // A book set aside face down on the right arm.
    box3(.633f, 1.081f, -.281f, .159f, .052f, .176f, LIME);
    box3(.633f, 1.13f, -.281f, .166f, .027f, .193f, SEA);
}
static void petBed(bool dragon) {
    Color c = dragon ? 0x257485 : 0xc0433c;
    taper(0, .009f, 0, .493f, .621f, .21f, 10, WALNUT);
    for (int j = 0; j < 3; j++)
        taper(0, .05f + j * .067f, 0, .588f + j * .021f, .599f + j * .021f, .054f, 10,
              j % 2 ? COPPER : BEECH);
    taper(0, .211f, 0, .626f, .543f, .112f, 10, c);
    taper(0, .316f, 0, .557f, .501f, .037f, 10, dragon ? GLASS : LIME);
    for (int k = -3; k <= 3; k++) {
        float a = k * .447f;
        V pos = {.568f * sinf(a), .237f, .568f * cosf(a)};
        V v = {pos.x * 1.12f, .572f + .23f * cosf(a), pos.z};
        limb(pos, v, .194f, .159f, 6, c);
        taper(v.x, v.y, v.z, .156f, .08f, .069f, 6, k % 2 ? BEECH : MAIZE);
    }
    if (dragon) {
        for (int k = -1; k <= 1; k += 2) {
            limb((V){k * .272f, .51f, .518f}, (V){k * .344f, 1.343f, .528f}, .113f, .078f, 6,
                 COPPER);
            taper(k * .344f, 1.247f, .528f, .111f, .106f, .088f, 6, MAIZE);
        }
        for (int k = -1; k <= 1; k += 2)
            for (int j = 0; j < 3; j++) {
                V a = {k * .344f, 1.326f, .528f};
                limb(a, (V){k * (.696f + .119f * j), 1.959f - .23f * j, .476f}, .135f, .032f, 5,
                     j == 1 ? MAIZE : GLASS);
            }
    } else {
        for (int k = -1; k <= 1; k += 2) {
            V v = {k * .845f, .034f, -.282f};
            limb(v, (V){v.x - .1f * k, .109f, .016f}, .018f, .099f, 5, 0xff842c);
            limb((V){v.x - .1f * k, .109f, .016f}, (V){v.x, .272f, .19f}, .066f, .021f, 5, LEAF);
        }
    }
}
static void desk(void) {
    legs(.811f, .981f, .442f);
    box3(0, .89f, 0, .918f, .112f, .544f, 0x9a4a32);
    box3(0, .982f, 0, .93f, .054f, .555f, BEECH);
    for (int i = 0; i < 2; i++) {
        float y = 1.134f + .455f * i;
        box3(0, y, .423f, .913f, .074f, .182f, WALNUT);
        for (int k = -4; k <= 4; k++) {
            float x = k * .179f;
            float h = .211f + .048f * ((k + 5 * i + 8) % 4);
            box3(x, y + .074f, .402f, .079f, h, .146f,
                 ((Color[]){PLUM, LEAF, MAIZE, SEA, EMBER})[(i + k + 5) % 5]);
            box3(x, y + .159f, .252f, .074f, .031f, .007f, LIME);
        }
    }
    box3(0, 1.039f, -.219f, .303f, .015f, .239f, LIME);
    for (int i = 0; i < 4; i++)
        box3(-.051f, 1.054f, -.299f + .078f * i, .184f - .067f * (i == 3), .006f, .018f, COPPER);
    taper(.565f, 1.036f, -.182f, .14f, .087f, .162f, 6, IRIS_INK);
    limb((V){.567f, 1.144f, -.182f}, (V){.757f, 1.626f, -.166f}, .01f, .073f, 4, LIME);
}
static void saddle(void) {
    legs(.54f, .806f, .328f);
    box3(0, .791f, 0, .827f, .082f, .396f, BEECH);
    box3(0, .873f, 0, .606f, .135f, .466f, PLUM);
    box3(0, .871f, -.324f, .541f, .178f, .161f, MAIZE);
    for (int k = -1; k <= 1; k += 2) {
        limb((V){k * .392f, 1.068f, 0}, (V){k * .527f, 1.302f, 0}, .225f, .157f, 7, WALNUT);
        taper(k * .541f, 1.288f, 0, .161f, .131f, .083f, 6, BEECH);
        V a = {.183f * k, .492f, -.489f}, b = {.548f * k, .492f, -.489f};
        limb(a, b, .037f, .037f, 4, MAIZE);
        limb(a, (V){.369f * k, 1, -.491f}, .029f, .032f, 4, MAIZE);
        limb(b, (V){.369f * k, 1, -.491f}, .029f, .032f, 4, MAIZE);
    }
    box3(0, 1.002f, 0, .513f, .14f, .421f, COPPER);
}

// One brass leg used to be a tooth. The sixth cushion is plain.
// Una's stand: three turned feet, a sloping desk, and the big book lying open.
// On the slope, x goes across, u goes up it, and h stands off it.
static V onSlope(float x, float u, float h) {
    return (V){x * -1.2f, 1 + u * .62f + h * 1.03f, u * 1.03f - h * .62f};
}
static void slab(float x0, float x1, float u0, float u1, float h0, float h1, Color top, Color side) {
    quad(onSlope(x0, u0, h1), onSlope(x1, u0, h1), onSlope(x1, u1, h1), onSlope(x0, u1, h1), top);
    for (int k = 0; k < 2; k++) {
        float u = k ? u1 : u0, x = k ? x1 : x0;
        quad(onSlope(x0, u, h0), onSlope(x1, u, h0), onSlope(x1, u, h1), onSlope(x0, u, h1), side);
        quad(onSlope(x, u0, h0), onSlope(x, u1, h0), onSlope(x, u1, h1), onSlope(x, u0, h1), side);
    }
}
static void bookStand(void) {
    for (int k = 0; k < 3; k++) {
        float a = k * PI * 2 / 3 + .5f;
        limb((V){.05f * sinf(a), .16f, .05f * cosf(a)}, (V){.36f * sinf(a), .02f, .36f * cosf(a)}, .05f, .035f, 5, WALNUT);
    }
    taper(0, .1f, 0, .07f, .045f, .86f, 8, BEECH);
    taper(0, .5f, 0, .085f, .085f, .07f, 8, COPPER);
    slab(-.46f, .46f, -.3f, .33f, -.03f, .02f, BEECH, WALNUT);
    slab(-.46f, .46f, -.34f, -.3f, -.03f, .1f, WALNUT, WALNUT); // Stops it sliding off
    slab(-.41f, .41f, -.27f, .28f, .03f, .05f, 0xb8455a, 0x8c3048);
    slab(-.38f, -.015f, -.24f, .25f, .055f, .1f, 0xf6e4bd, 0xd9c08f);
    slab(.015f, .38f, -.24f, .25f, .055f, .1f, 0xf6e4bd, 0xd9c08f);
    slab(-.31f, -.09f, -.09f, .2f, .105f, .114f, 0x8fc4b8, 0x8fc4b8); // Somebody's portrait
    slab(-.25f, -.15f, -.07f, .05f, .12f, .13f, 0xc46636, 0xc46636);
    slab(-.235f, -.165f, .06f, .15f, .12f, .13f, 0xf0c39a, 0xf0c39a);
    for (int k = 0; k < 5; k++)
        slab(.07f, k == 4 ? .2f : .32f, .17f - .075f * k, .19f - .075f * k, .105f, .114f, 0x6d5a78, 0x6d5a78);
    slab(-.03f, .03f, -.36f, .2f, .115f, .125f, MAIZE, COPPER); // The ribbon
}
static void extraStool(void) {
    for (int k = 0; k < 3; k++) {
        float a = k * PI * 2 / 3 + 3.5f;
        V top = {.27f * sinf(a), .56f, .27f * cosf(a)}, foot = {.42f * sinf(a), 0, .42f * cosf(a)};
        limb(top, foot, .07f, .052f, 6, k ? BEECH : MAIZE);
        limb((V){.33f * sinf(a), .24f, .33f * cosf(a)}, (V){.33f * sinf(a + PI * 2 / 3), .24f, .33f * cosf(a + PI * 2 / 3)}, .026f, .026f, 5, WALNUT);
    }
    taper(0, .54f, 0, .42f, .46f, .09f, 10, COPPER);
    taper(0, .63f, 0, .42f, .4f, .12f, 10, 0xf2e6cc);
    taper(0, .75f, 0, .06f, .04f, .03f, 6, MAIZE);
}

// A lake crystal in a knitted cosy, on a very small table. It never goes out.
static void nightLight(float t) {
    for (int k = 0; k < 3; k++) {
        float a = k * PI * 2 / 3 + 3.5f;
        limb((V){.2f * sinf(a), .42f, .2f * cosf(a)}, (V){.3f * sinf(a), 0, .3f * cosf(a)}, .05f, .04f, 6, WALNUT);
    }
    taper(0, .4f, 0, .38f, .38f, .07f, 12, BEECH);
    taper(0, .47f, 0, .24f, .28f, .16f, 10, 0x6f64ae);
    taper(0, .6f, 0, .29f, .27f, .05f, 10, 0xf2e6da);
    int first = nv;
    for (int i = 0; i < 5; i++) {
        float a = i * 1.257f, r = i ? .13f : 0, h = i ? .26f : .46f;
        taper(r * sinf(a), .6f, r * cosf(a), .07f, .075f, h * .6f, 6, i ? 0x6fd6ea : 0xa8f4f0);
        taper(r * sinf(a), .6f + h * .6f, r * cosf(a), .075f, 0, h * .4f + .01f * sinf(t + i), 6, 0xdffff6);
    }
    for (int i = first; i < nv; i++)
        verts[i].a = 0;
}

void visitorsChair(void); // chairs.c
void berryRocker(float t); // And these three are in snowfair.c
void hiveLamp(float t);
void wingScreen(void);
void nookFurniture(const Game *g) {
    for (int spot = BAY_FIRST; spot <= BAY_LAST; spot++) {
        V at = bayPos(spot);
        if (!inView(at.x, at.z, 2.04f))
            continue;
        int id = previewPiece(g, spot);
        int first = nv;
        float face = bayYaw(spot);
        switch (id) {
        case EXTRA_STOOL:
            extraStool();
            break;
        case VISITORS_CHAIR:
            visitorsChair();
            break;
        case BOOK_STAND:
            bookStand();
            break;
        case BERRY_ROCKER:
            berryRocker(g->poseTime * DT);
            break;
        case WING_SCREEN:
            wingScreen();
            break;
        case NIGHT_LIGHT:
            nightLight(g->poseTime * DT);
            break;
        case SEED_CHEST:
            chest();
            break;
        case READING_CHAIR:
            chair(g->page == READING);
            break;
        case HARE_BASKET:
        case WING_NEST:
            petBed(id == WING_NEST);
            break;
        case WRITING_DESK:
            desk();
            break;
        case SADDLERY:
            saddle();
            break;
        default:
            continue;
        }
        place(first, at, face);
        if (id == READING_CHAIR && g->page == READING) {
            at.x -= .243f * sinf(face);
            traveler(g, at, face + PI);
            stats.actors++;
        }
        if ((id != HARE_BASKET && id != WING_NEST) || g->p.area != HOME)
            continue;
        int kind = id == HARE_BASKET ? HARE : BELLWING;
        if (!adopted(&g->p, kind) || visiting(g) || (kind == BELLWING && watchesTown(&g->p)))
            continue;
        float t = g->poseTime * DT;
        at.x -= .041f * sinf(face);
        at.y += .353f;
        float size = kind == HARE ? .864f : (cinderGrown(&g->p) ? .73f : .572f) + .011f * g->p.drakeBond;
        restingFriend(at, face + PI, t, size, kind, finerOn(&g->p, kind == HARE ? RABBIT_PLACE : BELLWING_PLACE));
        stats.actors++;
    }
}

V shelfCenter(int spot) {
    if (spot >= WEST_GLASS)
        return (V){spot == WEST_GLASS ? -3.57f : 3.57f, 1.897f, 4.377f};
    if (spot >= LEFT_LEDGE)
        return (V){spot == LEFT_LEDGE ? -1.486f : 1.486f, 1.709f, 4.474f};
    const float bay[] = {1.728f, 3.015f, 4.205f};
    return (V){spot <= 3 ? -bay[3 - spot] : bay[spot - 4], 1.435f, -5.324f};
}

void readerCamera(const Game *g) {
    int spot = placedAt(&g->p, READING_CHAIR);
    V p = bayPos(spot);
    float aim = bayYaw(spot);
    float skew = (spot == BAY_FIRST || spot == BAY_LAST ? -.291f : .291f);
    eye = (V){p.x - 2.782f * sinf(aim), 1.871f, p.z - 2.522f * sinf(skew)};
    yaw = aim - sinf(aim) * skew;
    pitch = .321f;
}

void roomCamera(const Game *g) {
    int spot = g->room.spot;
    if (spot >= BAY_FIRST) {
        V p = bayPos(spot);
        yaw = bayYaw(spot);
        eye = (V){p.x - 4.476f * sinf(yaw), 1.868f, p.z};
        pitch = .333f;
    } else {
        V p = shelfCenter(spot);
        bool south = spot <= SILL_LAST;
        eye = (V){p.x, p.y + .66f, p.z + (south ? 1.589f : -1.589f)};
        yaw = south ? PI : 0;
        pitch = .38f;
    }
}
static void shelfHook(V at) {
    float x = at.x, y = at.y, z = at.z;
    box3(x, y - .072f, z + .125f, .417f, .072f, .325f, 0xb85d38);
    box3(x, y - .068f, z - .201f, .416f, .06f, .024f, MAIZE);
    for (int s = -1; s <= 1; s += 2) {
        float a = x + s * .293f;
        limb((V){a, y - .237f, z + .34f}, (V){a, y - .074f, z - .063f}, .035f, .03f, 5, WALNUT);
    }
}

static void teaCups(int design) {
    for (int s = -1; s <= 1; s += 2) {
        float x = .168f * s;
        taper(x, 0, 0, .143f, .138f, .038f, 8, LAKE);
        taper(x, .027f, 0, .107f, .151f, .243f, 9, 0x246682);
        taper(x, .26f, 0, .151f, .146f, .027f, 9, BEECH);
        taper(x, .282f, 0, .13f, .111f, .009f, 9, WALNUT);
        for (int j = 0; j < 6; j++) {
            float a = (j - 1) * .711f, b = a + .711f;
            limb((V){x + s * (.124f + .083f * sinf(a)), .145f + .086f * cosf(a), 0},
                 (V){x + s * (.124f + .083f * sinf(b)), .145f + .086f * cosf(b), 0}, .019f, .018f,
                 5, MAIZE);
        }
        if (design == CUP_SUN) {
            limb((V){x, .15f, -.094f}, (V){x, .15f, -.158f}, .063f, .069f, 8, MAIZE);
            for (int k = 0; k < 6; ++k) {
                float u = k * PI / 3;
                limb((V){x + .072f * cosf(u), .15f + .072f * sinf(u), -.13f},
                     (V){x + .101f * cosf(u), .15f + .101f * sinf(u), -.13f}, .017f, .004f, 4,
                     LIME);
            }
        } else {
            for (int k = 0; k < 2; ++k) {
                float u = x + (k ? .053f : -.033f), y = k ? .096f : .181f;
                float r = k ? .036f : .052f;
                int n = k || s < 0 ? 5 : 6;
                for (int j = 0; j < n; ++j) {
                    float t = j * 2 * PI / n;
                    tri((V){u + r * sinf(t - 1.03f) * .51f, y + r * cosf(t - 1.03f) * .51f, -.151f},
                        (V){u + r * 1.23f * sinf(t), y + r * 1.23f * cosf(t), -.153f},
                        (V){u + r * sinf(t + 1.03f) * .51f, y + r * cosf(t + 1.03f) * .51f, -.151f},
                        LIME);
                }
                limb((V){u, y, -.12f}, (V){u, y, -.153f}, r * .46f, r * .46f, n, MAIZE);
            }
        }
    }
}
static void paintedSky(const Save *p) {
    box3(0, 0, 0, .334f, .046f, .128f, WALNUT);
    box3(0, .039f, 0, .309f, .412f, .054f, BEECH);
    box3(0, .072f, -.054f, .271f, .347f, .018f, IRIS_INK);
    // Keep the color Fox received even if the player later dyes the Leafwing.
    Color c = p->skyInk == 2 ? 0x73df7b : 0xfb6887;
    limb((V){-.148f, .333f, -.071f}, (V){-.148f, .333f, -.079f}, .064f, .064f, 9, LIME);
    for (int s = -1; s <= 1; s += 2) {
        tri((V){0, .178f, -.094f}, (V){s * .253f, .32f, -.094f}, (V){s * .124f, .144f, -.094f}, c);
        tri((V){0, .182f, -.095f}, (V){s * .194f, .289f, -.095f}, (V){s * .123f, .233f, -.095f},
            LIME);
        for (int i = 0; i < 3; i++) {
            float x = s * (.06f + .082f * i);
            tri((V){x, .12f + .05f * i, -.078f}, (V){x - .062f, .074f, -.078f},
                (V){x + .062f, .074f, -.078f}, SEA);
        }
    }
    box3(0, .132f, -.104f, .017f, .13f, .01f, BEECH);
}
static void moth(float time) {
    taper(0, 0, 0, .236f, .209f, .066f, 8, LAKE);
    taper(0, .059f, 0, .209f, .159f, .037f, 8, MAIZE);
    taper(0, .094f, 0, .059f, .031f, .22f, 6, COPPER);
    taper(0, .223f, 0, .038f, .062f, .224f, 7, SHADE);
    taper(0, .428f, 0, .068f, .043f, .088f, 7, BEECH);
    float a = .61f + .60f * sinf(time * 5.781f);
    for (int s = -1; s <= 1; s += 2) {
        float w = cosf(a) * s, d = sinf(a);
        V joint = {s * .028f, .331f, -.024f};
        V end = {.336f * w, .479f, .318f * d};
        V tip = {.316f * w, .335f, .298f * d};
        V tail = {.209f * w, .134f, .194f * d};
        tri(joint, end, tip, GLASS);
        tri(joint, tip, tail, 0x55a7ee);
        limb(joint, end, .021f, .011f, 4, MAIZE);
        limb(end, tip, .017f, .011f, 4, MAIZE);
        limb(tip, tail, .011f, .019f, 4, MAIZE);
        limb(joint, tip, .014f, .013f, 4, BEECH);
        limb(tail, joint, .014f, .011f, 4, MAIZE);
        limb((V){0, .463f, 0}, (V){s * .138f, .552f, -.031f}, .017f, .011f, 4, SHADE);
        taper(s * .138f, .542f, -.031f, .027f, .024f, .041f, 5, LIME);
    }
}
// A crank under the plinth drives two little wings. The copper patch
// on the left is the repair Len remembers. Face the shelf at -Z.
static void ninthGoat(float t) {
    taper(0, 0, 0, .224f, .205f, .082f, 8, WALNUT);
    taper(0, .079f, 0, .199f, .174f, .031f, 8, MAIZE);
    limb((V){0, .09f, .029f}, (V){0, .299f, .04f}, .018f, .018f, 5, SHADE);
    float bob = .283f + .017f * sinf(t * 3.79f);
    limb((V){0, bob, .201f}, (V){0, bob, -.091f}, .041f, .086f, 6, COPPER);
    limb((V){0, bob, -.08f}, (V){0, bob + .122f, -.136f}, .083f, .056f, 5, MAIZE);
    limb((V){0, bob + .128f, -.137f}, (V){0, bob + .101f, -.246f}, .077f, .043f, 6, LIME);
    for (int k = -1; k <= 1; k += 2) {
        limb((V){k * .047f, bob + .159f, -.14f}, (V){k * .095f, bob + .26f, -.054f}, .024f, 0, 4,
             PLUM);
        limb((V){k * .044f, bob + .13f, -.187f}, (V){k * .061f, bob + .135f, -.192f}, .024f, .017f,
             4, SEA);
        float a = .51f + .476f * sinf(t * (k > 0 ? 3.65f : 3.79f));
        V hinge = {k * .063f, bob + .016f, -.041f};
        V wrist = {k * (.086f + .113f * cosf(a)), bob + .135f * sinf(a) + .103f, -.098f};
        V tip = {k * (.087f + .236f * cosf(a)), bob + .249f * sinf(a) + .05f, -.046f};
        V elbow = {k * .091f, bob - .061f, .113f};
        tri(hinge, wrist, elbow, k > 0 ? MAIZE : LIME);
        tri(wrist, tip, elbow, k > 0 ? BEECH : COPPER);
        V spur = {tip.x * .789f, tip.y - .102f, .085f};
        tri(tip, spur, elbow, PLUM);
        limb(wrist, spur, .015f, .007f, 4, MAIZE);
        limb((V){k * .053f, bob + .115f, -.211f}, (V){k * .041f, bob + .106f, -.226f}, .011f, .009f,
             5, SHADE);
        limb(hinge, wrist, .018f, .012f, 4, PLUM);
        limb(wrist, tip, .014f, 0, 4, PLUM);
        if (k < 0)
            limb(wrist, elbow, .012f, .013f, 4, GLASS);
    }
}

// Folded paper in a wooden slot. Three fruit hang from the same twigs as
// the cut leaves, so the whole tree still turns as a single shelf object.
static void torTree(float t) {
    box3(0, 0, 0, .302f, .043f, .135f, WALNUT);
    box3(0, .035f, 0, .269f, .034f, .119f, BEECH);
    for (int s = -1; s <= 1; s += 2) {
        tri((V){s * .159f, .07f, 0}, (V){0, .24f, .002f}, (V){0, .07f, -.069f},
            s < 0 ? PLUM : COPPER);
        tri((V){s * .159f, .07f, 0}, (V){0, .24f, .002f}, (V){0, .07f, .069f}, WALNUT);
    }
    limb((V){0, .116f, 0}, (V){.023f, .518f, .014f}, .049f, .017f, 5, PLUM);
    for (int i = 0; i < 3; i++) {
        float s = i - 1, x = .193f * s,
              y = i == 1   ? .497f
                  : i == 0 ? .36f
                           : .302f,
              z = i == 1 ? -.052f : -.009f;
        V twig = {x, y, z};
        limb((V){.014f, y - .105f, .003f}, twig, .026f, .011f, 5, COPPER);
        for (int j = -1; j <= 1; ++j) {
            float tilt = sinf(.72f * j);
            float u = x + .148f * tilt, v = y + .15f * cosf(.72f * j), w = z + .037f * j;
            V tip = {u, v, w}, crease = {.5f * (u + x), .5f * (v + y), z - .033f};
            for (int k = -1; k <= 1; k += 2) {
                V edge = {crease.x + k * .061f, crease.y - tilt * k * .061f, z + .018f};
                Color c = k < 0 ? (i == 2 ? LAKE : LEAF) : j == 1 ? GLASS : 0x89ca74;
                tri(twig, edge, crease, c);
                tri(crease, edge, tip, c);
            }
        }
        float sway = .25f * sinf(1.9f * t + 1.5f * i);
        V knot = {x + .089f * sinf(sway), y - .089f * cosf(sway), z - .055f};
        limb(twig, knot, .006f, .004f, 4, LIME);
        for (int k = -1; k <= 1; k += 2) {
            V l = {knot.x + k * .049f, knot.y - .065f, knot.z},
              mid = {knot.x, knot.y - .071f, knot.z - .038f};
            V foot = {knot.x, knot.y - .108f, knot.z};
            Color c = k < 0 ? MAIZE : i == 2 ? EMBER : 0xff8026;
            tri(knot, l, mid, c);
            tri(l, mid, foot, c);
            tri(foot, knot, l, COPPER);
        }
    }
}
// Iris's bent handle arches above a ribbed glass body. The wooden feet
// can rest on narrow window sills even with the lantern turned around.
static void wickerLight(float t) {
    float glow = .96f + .095f * cosf(t * 1.64f);
    taper(0, .007f, 0, .166f, .198f, .061f, 8, WALNUT);
    taper(0, .068f, 0, .193f, .165f, .039f, 8, MAIZE);
    taper(0, .107f, 0, .166f, .148f, .153f, 8, shade(0xffbb3f, glow));
    taper(0, .26f, 0, .148f, .108f, .05f, 8, shade(LIME, glow));
    taper(0, .31f, 0, .133f, .072f, .055f, 8, LAKE);
    for (int s = -1; s <= 1; s += 2) {
        for (int j = -1; j <= 1; j++) {
            V foot = {s * (.243f - .032f * abs(j)), .014f, j * .121f};
            limb((V){s * .129f, .119f, j * .077f}, foot, .023f, .015f, 4, COPPER);
        }
        limb((V){s * .066f, .198f, -.177f}, (V){s * .084f, .216f, -.208f}, .034f, .022f, 5, LIME);
        limb((V){s * .037f, .217f, -.161f}, (V){s * .127f, .376f, -.184f}, .016f, .009f, 4, LIME);
        limb((V){s * .171f, .097f, 0}, (V){s * .125f, .327f, 0}, .016f, .011f, 4, LAKE);
    }
    limb((V){0, .178f, -.196f}, (V){0, .187f, -.079f}, .084f, .119f, 7, LAKE);
    for (int j = 0; j < 6; j++) {
        float a = PI * j / 6, b = PI * (j + 1) / 6;
        limb((V){.086f * cosf(a), .339f + .116f * sinf(a), 0},
             (V){.086f * cosf(b), .339f + .116f * sinf(b), 0}, .015f, .015f, 4, BEECH);
    }
}

static void barleyBox(float t) {
    // A half-open red case with a turning brass comb. The six teeth
    // follow the intervals of the two brake shoes.
    box3(0, 0, 0, .242f, .04f, .146f, MAIZE);
    box3(0, .04f, 0, .227f, .157f, .137f, EMBER);
    box3(0, .058f, -.142f, .038f, .089f, .012f, MAIZE);
    box3(0, .197f, 0, .241f, .026f, .147f, MAIZE);
    box3(0, .221f, 0, .216f, .009f, .12f, SHADE);
    limb((V){-.222f, .236f, .131f}, (V){.222f, .236f, .131f}, .024f, .024f, 6, WALNUT);
    quad((V){-.224f, .23f, .146f}, (V){.224f, .23f, .146f}, (V){.224f, .449f, .26f},
         (V){-.224f, .449f, .26f}, PLUM);
    for (int sign = -1; sign <= 1; sign += 2) {
        limb((V){sign * .225f, .232f, .146f}, (V){sign * .225f, .453f, .26f}, .017f, .017f, 5,
             BEECH);
        limb((V){sign * .103f, .41f, .218f}, (V){0, .278f, .156f}, .015f, .01f, 5, LIME);
    }
    limb((V){-.231f, .45f, .26f}, (V){.231f, .45f, .26f}, .019f, .017f, 6, BEECH);
    static const int keys[] = {0, 2, 1, 0, 3, 2};
    for (int i = 0; i < 6; i++) {
        float x = (i - 2.5f) * .065f, lift = .022f * fmaxf(0, sinf(t * 5 - i * 1.61f));
        limb((V){x, .236f, -.109f}, (V){x, .252f + lift, .092f - .027f * keys[i]}, .018f, .019f, 4,
             i % 2 ? LIME : MAIZE);
    }
    V axle = {.293f, .122f, 0}, end = {axle.x, .122f + .055f * cosf(t), .055f * sinf(t)};
    limb((V){.227f, .12f, 0}, axle, .014f, .013f, 5, COPPER);
    limb(axle, end, .014f, .013f, 5, MAIZE);
    limb(end, addV(end, (V){.054f, 0, 0}), .021f, .021f, 5, LAKE);
}

// Ivi's drawing, framed. One big otter, three small ones and a borrowed lamp.
static void fourOtters(float t) {
    box3(0, 0, .03f, .285f, .035f, .07f, WALNUT);
    box3(0, .03f, .02f, .3f, .47f, .026f, WALNUT);
    box3(0, .055f, .005f, .268f, .42f, .026f, MAIZE);
    box3(0, .077f, -.006f, .244f, .376f, .026f, 0x23305a);
    box3(0, .077f, -.012f, .244f, .09f, .027f, 0x2f6a78);
    for (int i = 0; i < 4; i++) {
        float s = i ? .58f : 1, x = i ? -.13f + .105f * (i - 1) : .145f, y = .13f - (i ? .012f * (i % 2) : 0);
        Color fur = i ? 0xa56b48 : 0x7d4b38;
        taper(x, y, -.046f, .062f * s, .04f * s, .15f * s, 7, fur);
        limb((V){x, y + .165f * s, -.05f}, (V){x - .02f * s, y + .176f * s, -.062f}, .049f * s, .04f * s, 7, fur);
        limb((V){x, y + .045f * s, -.09f}, (V){x, y + .12f * s, -.078f}, .032f * s, .023f * s, 6, 0xf0d2a2);
        for (int j = -1; j <= 1; j += 2) {
            taper(x + .036f * s * j, y + .2f * s, -.045f, .016f * s, .009f * s, .022f * s, 5, fur);
            limb((V){x + (.017f * j - .015f) * s, y + .185f * s, -.099f}, (V){x + (.017f * j - .015f) * s, y + .185f * s, -.106f}, .007f * s, .005f, 4, 0x261e35);
        }
        limb((V){x + .05f * s, y + .02f * s, -.05f}, (V){x + .1f * s, y + .05f * s, -.045f}, .022f * s, .008f * s, 5, fur);
    }
    taper(-.19f, .31f, -.045f, .024f, .02f, .055f, 6, shade(0xffd66e, .95f + .05f * sinf(t * 2)));
    taper(-.19f, .365f, -.045f, .03f, .004f, .025f, 6, MAIZE);
    limb((V){-.19f, .39f, -.045f}, (V){-.19f, .45f, -.045f}, .004f, .004f, 4, MAIZE);
}

// One arch from the drowned choir, spare since the pane fish left. A candle
// stands behind it, so it shines on whatever is next to it.
static void smallWindow(float t) {
    static const Color glass[] = {0x5fb8c9, 0xf2c56a, 0xe08a62, 0xa98ad6, 0x76c7a0};
    float glow = .95f + .06f * sinf(t * 2.3f) + .03f * sinf(t * 5.1f);
    box3(0, 0, .03f, .25f, .045f, .11f, 0xb3a596);
    taper(0, .045f, .1f, .045f, .04f, .16f, 7, 0xfff3d0);
    taper(0, .205f, .1f, .022f, .003f, .07f, 6, MAIZE);
    for (int s = -1; s <= 1; s += 2) {
        limb((V){.2f * s, .04f, 0}, (V){.2f * s, .34f, 0}, .026f, .025f, 6, 0xb3a596);
        limb((V){.2f * s, .34f, 0}, (V){0, .56f, 0}, .025f, .022f, 6, 0xb3a596);
    }
    for (int r = 0; r < 4; r++)
        for (int c = 0; c < 3; c++)
            box3((c - 1) * .122f, .055f + .073f * r, 0, .056f, .065f, .011f,
                 shade(glass[(2 * r + c + r * c) % COUNT(glass)], glow));
    for (int side = -1; side <= 1; side += 2)
        tri((V){-.172f * side, .347f, -.011f * side}, (V){0, .53f, -.011f * side}, (V){.172f * side, .347f, -.011f * side}, shade(0x8fdcc8, glow));
    // A bell in clear glass, where a thumb print would be.
    taper(0, .17f, -.016f, .068f, .03f, .1f, 7, 0xfff3cd);
    taper(0, .152f, -.016f, .076f, .068f, .02f, 7, 0xfff3cd);
    limb((V){0, .27f, -.016f}, (V){0, .3f, -.016f}, .014f, .012f, 5, 0xfff3cd);
}

// A window out of King's Rest, with the shutters open. It lights itself at dusk.
static void litWindow(float t) {
    box3(0, 0, 0, .27f, .05f, .12f, 0x343258);
    box3(0, .05f, .02f, .24f, .56f, .05f, 0x6a5a82);
    box3(0, .1f, -.035f, .17f, .42f, .02f, shade(0xffe9a8, .97f + .03f * sinf(t * 5)));
    box3(0, .1f, -.06f, .012f, .42f, .012f, 0x343258);
    box3(0, .3f, -.06f, .17f, .014f, .012f, 0x343258);
    for (int s = -1; s <= 1; s += 2)
        box3(.27f * s, .09f, -.07f, .08f, .44f, .016f, 0x3d3a5e);
    for (int s = -1; s <= 1; s += 2)
        quad((V){.3f * s, .58f, -.1f}, (V){0, .84f, -.1f}, (V){0, .84f, .12f}, (V){.3f * s, .58f, .12f}, 0x2f4f66);
    tri((V){-.24f, .6f, -.05f}, (V){.24f, .6f, -.05f}, (V){0, .8f, -.05f}, 0x7a6a94);
    taper(.1f, .1f, -.09f, .025f, .022f, .1f, 6, 0xf2e6cc);
    taper(.1f, .2f, -.09f, .018f, .002f, .05f + .008f * sinf(t * 9), 5, 0xffb45c);
}
// Six hooks along a board in Emberfall. This is what the sixth one was for.
static void coatHook(float t) {
    box3(0, .3f, .03f, .3f, .2f, .03f, 0xb98452);
    box3(0, .33f, 0, .27f, .14f, .012f, 0xd09a60);
    limb((V){0, .44f, 0}, (V){0, .44f, -.13f}, .025f, .02f, 6, 0x4a4858);
    limb((V){0, .44f, -.13f}, (V){0, .52f, -.17f}, .022f, .03f, 6, 0x4a4858);
    float s = .01f * sinf(t * 1.2f); // Somebody has been, and is staying for tea
    limb((V){0, .44f, -.12f}, (V){s, .3f, -.11f}, .04f, .12f, 7, 0xe88a78);
    limb((V){s, .3f, -.11f}, (V){2 * s, .06f, -.1f}, .12f, .16f, 7, 0x5a5f9c);
    limb((V){2 * s, .07f, -.1f}, (V){2 * s, .04f, -.1f}, .165f, .165f, 7, 0xffd98a);
}
// One thing you brought along. It has been here before, even if you haven't.
static void souvenir(int id, float t) {
    box3(0, 0, 0, .23f, .05f, .14f, 0x8a5a3a);
    box3(0, .05f, 0, .2f, .02f, .12f, 0xd2a05c);
    if (id == WOODEN_SPOON) {
        limb((V){-.12f, .1f, 0}, (V){.06f, .46f, 0}, .022f, .028f, 6, 0xc98a52);
        limb((V){.06f, .45f, 0}, (V){.11f, .56f, 0}, .05f, .085f, 8, 0xc98a52);
        limb((V){.11f, .56f, 0}, (V){.14f, .62f, 0}, .085f, .03f, 8, 0xd9a468);
    } else if (id == PAPER_BOAT) {
        float r = .01f * sinf(t * 1.3f);
        for (int s = -1; s <= 1; s += 2) {
            quad((V){-.13f, .1f + r, .015f * s}, (V){.13f, .1f - r, .015f * s}, (V){.24f, .27f - r, .1f * s}, (V){-.24f, .27f + r, .1f * s}, s > 0 ? 0xf2e6cc : 0xffffff);
            tri((V){-.11f, .2f, .02f * s}, (V){.11f, .2f, .02f * s}, (V){0, .47f, 0}, s > 0 ? 0xe2d4b4 : 0xf8f0dc);
        }
        box3(-.02f, .3f, -.014f, .04f, .006f, .003f, 0x5f8fae);
        box3(.02f, .26f, -.018f, .05f, .006f, .003f, 0x5f8fae);
    } else if (id == GLASS_BUTTON) {
        limb((V){0, .3f, .02f}, (V){.01f, .3f, -.05f}, .19f, .165f, 11, 0x74d8a2);
        limb((V){.01f, .3f, -.05f}, (V){.01f, .3f, -.06f}, .12f, .12f, 9, 0xa6f0c4);
        for (int s = -1; s <= 1; s += 2)
            limb((V){.045f * s, .3f + .02f * s, -.055f}, (V){.045f * s, .3f + .02f * s, -.07f}, .024f, .024f, 5, 0x2c4a5a);
        limb((V){0, .07f, .06f}, (V){0, .2f, .04f}, .03f, .02f, 5, 0xd9a03f);
    } else {
        for (int s = -1; s <= 1; s += 2) {
            box3(.09f * s, .07f, -.08f, .014f, .16f, .014f, 0xc98a52);
            box3(.09f * s, .07f, .08f, .014f, .42f, .014f, 0xc98a52);
        }
        box3(0, .22f, 0, .115f, .025f, .1f, 0xd9a468);
        box3(0, .245f, 0, .09f, .02f, .08f, 0xa6e6cc);
        for (int i = 0; i < 2; i++)
            box3(0, .34f + .08f * i, .08f, .09f, .035f, .01f, 0xd9a468);
    }
}
// Blown by two people laughing. There's a bubble in it the shape of a bean.
static void greenPane(float t) {
    box3(0, 0, .02f, .24f, .05f, .12f, 0xa98d74);
    for (int s = -1; s <= 1; s += 2)
        limb((V){.19f * s, .05f, 0}, (V){.21f * s, .36f, 0}, .026f, .02f, 6, 0xd9a03f);
    for (int i = 0; i < 12; i++) {
        float a = i * PI / 6, b = a + PI / 6, r = .2f + .016f * sinf(i * 2.f), q = .2f + .016f * sinf((i + 1) % 12 * 2.f);
        V p = {r * sinf(a), .33f + r * cosf(a), 0}, u = {q * sinf(b), .33f + q * cosf(b), 0};
        for (int s = -1; s <= 1; s += 2)
            tri((V){.02f, .34f, .02f * s}, s > 0 ? p : u, s > 0 ? u : p, shade(i % 3 ? 0x74d8a2 : 0xa6f0c4, .96f + .05f * sinf(t * 1.6f + i)));
        limb(p, u, .022f, .022f, 5, 0xd9a03f);
    }
    limb((V){-.07f, .4f, -.02f}, (V){-.03f, .42f, -.02f}, .03f, .024f, 6, 0xf2fff8);
    taper(.14f, .05f, -.05f, .03f, .02f, .03f, 5, 0xff8f6a);
}
// Shelf versions of the three working tools. They draw in the same
// little frame as the other gifts, so turning or stowing one never
// changes the ability to use it in the field.
static void ridgeGift(int id, float t) {
    taper(0, 0, 0, .275f, .261f, .067f, 8, SHADE);
    taper(0, .066f, 0, .265f, .245f, .025f, 8, BEECH);
    if (id == CRACKED_BELL) {
        taper(0,.092f,0,.226f,.191f,.075f,12,MAIZE);
        taper(0,.167f,0,.191f,.112f,.252f,12,COPPER);
        taper(0,.419f,0,.11f,.059f,.064f,10,MAIZE);
        limb((V){-.044f,.458f,0},(V){0,.556f,0},.026f,.022f,5,COPPER);
        limb((V){.044f,.458f,0},(V){0,.556f,0},.026f,.022f,5,COPPER);
        limb((V){-.045f,.09f,-.226f},(V){.04f,.241f,-.17f},.018f,.013f,4,SHADE);
        limb((V){.04f,.241f,-.17f},(V){-.015f,.314f,-.157f},.013f,.005f,4,SHADE);
    } else if (id == LIGHT_NEEDLE) {
        V a = {-.186f,.083f,0}, b = {.098f,.484f,0}, c = {.172f,.594f,0};
        limb(a,b,.017f,.036f,6,0xebfafd);
        for(int s=-1;s<=1;s+=2) {
            V wing = {.135f + .05f*s,.54f-.034f*s,0};
            limb(b,wing,.019f,.015f,5,0x9fcde1);
            limb(wing,c,.015f,.018f,5,0xf8fffc);
        }
        for(int i=0;i<7;i++) {
            float y=.525f-i*.062f;
            float d=.054f*sinf(t*1.2f+i*.88f);
            limb((V){.14f+d,y,-.039f},(V){.14f+.054f*sinf(t*1.2f+(i+1)*.88f),y-.062f,-.039f},.014f,.014f,4,MAIZE);
        }
    } else {
        for(int s=-1;s<=1;s+=2) {
            V foot={.187f*s,.08f,0}, knee={s*.218f,.338f,0}, fork={s*.123f,.49f,0};
            limb(foot,knee,.038f,.028f,6,COPPER);
            limb(knee,fork,.03f,.026f,6,MAIZE);
            limb(fork,(V){0,.54f,0},.028f,.021f,6,COPPER);
            limb(knee,(V){.093f*s,.34f,0},.022f,.055f,5,0x99c959);
            taper(.11f*s,.216f,0,.035f,.054f,.104f,7,0xe95a44);
        }
        taper(0,.502f,0,.036f,.011f,.112f,5,0xecf292);
    }
}

static void smallPiece(const Save *p, int id, float t) {
    // These gifts record a decision. An unopened parcel keeps the
    // choice private until breakfast, a letter or the visit to Saltwake.
    if ((id == NIGHT_GLASS || id == PENNY_LAMP || id == BARLEY_BOX || id == TOR_TREE ||
         id == SHEPHERD_TOY || id == POT_LAMP || id == FOX_FRAME || id == LOFT_CUPS ||
         id == BRASS_WORK || id == SALT_LIGHT || id == OTTER_PRINT ||
         id == CHOIR_GLASS || id == GREEN_PANE || id == LIT_WINDOW || id == COAT_HOOK || id == SOUVENIR ||
         id == CRACKED_BELL || id == LIGHT_NEEDLE || id == ORCHARD_MODEL) &&
        !knownDesign(p, id)) {
        box3(0, 0, 0, .244f, .267f, .163f, PLUM);
        box3(0, .245f, 0, .261f, .077f, .184f, IRIS_INK);
        box3(0, 0, 0, .041f, .329f, .189f, MAIZE);
        box3(0, .096f, 0, .248f, .047f, .168f, BEECH);
        for (int s = -1; s <= 1; s += 2) {
            V a = {s * .121f, .43f, 0}, b = {s * .169f, .363f, 0}, c = {0, .325f, -.043f};
            limb(a, b, .026, .031, 4, MAIZE);
            limb(b, c, .032, .028, 4, BEECH);
            limb(c, a, .024, .029, 4, MAIZE);
            limb(c, (V){s * .195f, .305f, -.226f}, .034, .045, 4, MAIZE);
        }
        return;
    }
    switch (id) {
    case CRACKED_BELL:
    case LIGHT_NEEDLE:
    case ORCHARD_MODEL:
        ridgeGift(id, t);
        break;
    case OCHRE_JUG:
        taper(0, 0, 0, .125f, .208f, .217f, 8, COPPER);
        taper(0, .208f, 0, .208f, .086f, .145f, 8, 0xe68931);
        taper(0, .346f, 0, .086f, .132f, .114f, 8, MAIZE);
        for (int k = 0; k < 6; k++) {
            float a = k * PI / 6, b = a + PI / 6;
            limb((V){.139f + .136f * sinf(a), .254f + .138f * cosf(a), 0},
                 (V){.139f + .136f * sinf(b), .254f + .138f * cosf(b), 0}, .036f, .027f, 5, BEECH);
        }
        for (int i = 0; i < 3; i++)
            taper(0, .116f + i * .061f, 0, .177f + i * .019f, .182f + i * .015f, .031f, 8,
                  i == 1 ? LIME : LAKE);
        break;
    case BRASS_WORK:
        brassGift((V){0}, .512f, p->breakfast);
        break;
    case NIGHT_GLASS: {
        taper(0, 0, 0, .196f, .156f, .074f, 10, MAIZE);
        taper(0, .074f, 0, .132f, .162f, .212f, 10, IRIS_INK);
        taper(0, .279f, 0, .167f, .151f, .045f, 10, MAIZE);
        for (int k = 0; k < 7; k++) {
            float a = k * PI * 2 / 7 + t * .43f;
            V p = {.155f * sinf(a), .168f + .028f * sinf(3 * a), .155f * cosf(a)};
            limb(p, (V){p.x, p.y + .042f, p.z}, .041f, .009f, 4, LIME);
        }
        V foot = {-.135f, .328f, .07f}, head = {.128f, .475f, -.053f};
        limb(foot, head, .047f, .078f, 8, COPPER);
        limb(head, (V){.175f, .502f, -.075f}, .101f, .093f, 8, MAIZE);
        limb((V){.175f, .502f, -.075f}, (V){.195f, .513f, -.084f}, .079f, .064f, 8, GLASS);
        for (int k = 0; k < 5; k++) {
            float a = k * PI * 2 / 5 + t;
            taper(.207f + .032f * cosf(a), .556f + .043f * sinf(a), -.085f + .036f * sinf(a), .013f,
                  0, .041f, 4, LIME);
        }
        break;
    }
    case CHOIR_GLASS:
        smallWindow(t);
        break;
    case GREEN_PANE:
        greenPane(t);
        break;
    case COAT_HOOK:
        coatHook(t);
        break;
    case SOUVENIR:
        souvenir(souvenirOf(p), t);
        break;
    case LIT_WINDOW:
        litWindow(t);
        break;
    case OTTER_PRINT:
        fourOtters(t);
        break;
    case PENNY_LAMP:
        wickerLight(t);
        break;
    case BARLEY_BOX:
        barleyBox(t);
        break;
    case TOR_TREE:
        torTree(t);
        break;
    case SHEPHERD_TOY:
        ninthGoat(t);
        break;
    case POT_LAMP:
        littlePot((V){0}, potGlaze(p), .546f, t);
        break;
    case SALT_LIGHT:
        loftGift((V){0}, t);
        break;
    case LOFT_CUPS:
        teaCups(p->teaSet);
        break;
    case FOX_FRAME:
        paintedSky(p);
        break;
    case MOTH_SPINNER:
        moth(t);
        break;
    case HIVE_LAMP:
        hiveLamp(t);
        break;
    case BEE_CANDLE:
        taper(0, 0, 0, .278f, .296f, .049f, 8, SHADE);
        for (int i = -1; i <= 1; i++) {
            float x = i * .162f, z = i * .063f, h = .34f - .099f * abs(i);
            taper(x, .046f, z, .078f, .078f, h, 7, MAIZE);
            taper(x, .041f + h, z, .078f, .072f, .017f, 7, 0xffe286);
            limb((V){x, .047f + h, z}, (V){x + .022f * sinf(6.4f * t + i), h + .181f, z}, .061f, 0,
                 6, 0xff8836);
            taper(x, h + .044f, z - .032f, .033f, .015f, .09f, 4, LIME);
        }
        break;
    case TIDE_SHIP:
        box3(0, 0, 0, .283f, .052f, .114f, LAKE);
        taper(0, .051f, 0, .186f, .306f, .113f, 6, COPPER);
        box3(0, .162f, 0, .017f, .366f, .018f, MAIZE);
        for (int i = -1; i <= 1; i += 2) {
            tri((V){i * .033f, .189f, 0}, (V){i * .033f, .483f, -.008f}, (V){i * .284f, .193f, 0},
                i > 0 ? GLASS : 0xff7f68);
            tri((V){i * .059f, .251f, -.012f}, (V){i * .061f, .339f, -.016f},
                (V){i * .167f, .251f, -.021f}, LIME);
        }
        break;
    }
}

void shelfPieces(const Game *g) {
    hangingCoat(&g->p);
    for (int spot = SILL_FIRST; spot <= EAST_GLASS; spot++) {
        int id = previewPiece(g, spot);
        V at = shelfCenter(spot);
        if (!inView(at.x, at.z, 1.069f))
            continue;
        if (spot >= LEFT_LEDGE)
            shelfHook(at);
        if (!id)
            continue;
        int start = nv;
        smallPiece(&g->p, id, g->poseTime * DT);
        int turn = previewTurn(g, id);
        place(start, at, (spot <= SILL_LAST ? PI : 0) + (turn == 1 ? .46f : turn == 2 ? -.46f : 0));
    }
}
