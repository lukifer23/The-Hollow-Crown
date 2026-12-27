#include "desert.h"
#include "manners.h"

// The two sun clocks, and the much smaller one on Plum's chart.
static V radial(V p, float step, float r, float forward) {
    float a = step * PI / 6;
    return (V){p.x + r * sinf(a), p.y + r * cosf(a), p.z - forward};
}
void petalRosette(V center, float r, int n, Color col) {
    V a = radial(center, 0, r, 0);
    for (int i = 1; i <= 2 * n; i++) {
        V b = radial(center, i * 6.f / n, i % 2 ? .39f * r : r, 0);
        tri(center, a, b, col);
        a = b;
    }
}
void sunDial(V face, float r, int hour, Color c) {
    V a = radial(face, 0, r, .087f * r);
    for (int i = 1; i <= 24; i++) {
        V b = radial(face, i * .5f, r, .087f * r);
        tri(a, b, radial(face, 0, 0, .087f * r), c);
        V outer = radial(face, i * .5f, r * 1.117f, 0);
        V prev = radial(face, (i - 1) * .5f, r * 1.117f, 0);
        quad(a, b, outer, prev, i % 2 ? GOLD_LEAF : OCHRE);
        a = b;
        if (i % 2)
            continue;
        float j = i * .5f;
        if (i / 2 == hour) {
            petalRosette(radial(face, j, r * .838f, .103f * r), .171f * r, 6, MILK);
        } else {
            V l = radial(face, j - .072f, r * .9f, .101f * r),
              u = radial(face, j + .072f, r * .9f, .101f * r);
            tri(l, u, radial(face, j, r * (i % 6 ? .77f : .64f), .101f * r),
                i % 6 ? SUN_PLASTER : GOLD_LEAF);
        }
    }
}
void westChart(const Game *g) {
    float x = -3.23f, z = 10.31f;
    box3(x, .023f, z, .915f, .761f, .41f, 0x662c29);
    box3(x, .769f, z, .952f, .108f, .46f, TILE);
    if (!sandOpen(&g->p)) {
        // Before the ferry, the left desk still holds the spare leads.
        taper(x, .874f, z, .233f, .084f, .314f, 7, OLD_BRASS);
        taper(x, .874f, z, .254f, .237f, .062f, 7, CLOCK_BLUE);
        return;
    }
    box3(x, .882f, z, .688f, 1.016f, .062f, MILK);
    for (int i = -1; i <= 1; i += 2) {
        taper(x + i * .69f, .866f, z, .088f, .091f, 1.104f, 6, SUN_PLASTER);
        taper(x + i * .69f, 1.903f, z, .113f, .1f, .132f, 6, TILE);
    }
    V pin = {x, 1.396f, z - .081f};
    sunDial(pin, .408f, 10, CLOCK_BLUE);
    limb(radial(pin, 0, 0, .061f), radial(pin, 10, .28f, .061f), .033f, .01f, 4, OLD_RED);
    if (g->p.sundrift & GARDEN_FLOW)
        petalRosette((V){x + .504f, 1.081f, z - .085f}, .11f, 7, OLD_RED);
}
void brassClock(float x, float z, bool east) {
    float y = duneHeight(x, z);
    int n = east ? 3 : 5;
    // A pinched hourglass under each clock. Count the suspended weights.
    taper(x, y - .147f, z, 1.722f, 1.591f, .488f, 12, OCHRE);
    taper(x, y + .317f, z, 1.643f, 1.573f, .227f, 12, CLOCK_BLUE);
    taper(x, y + .501f, z, 1.391f, .442f, .993f, 12, TILE);
    taper(x, y + 1.485f, z, .469f, 1.294f, 1.184f, 12, 0x1b696f);
    taper(x, y + 1.366f, z, .633f, .607f, .231f, 12, GOLD_LEAF);
    for (int i = 0; i < n; i++) {
        float f = (i - (n - 1) * .5f) / n;
        V hang = {x + f * 2.91f, y + 2.562f, z - 1.213f},
          low = {hang.x, y + .977f + fabsf(f) * 1.29f, z - 1.213f};
        limb(hang, low, .021f, .021f, 4, MILK);
        taper(low.x, low.y - .18f, low.z, .148f, .08f, .253f, 6, SUN_PLASTER);
    }
    box3(x, y + 2.432f, z, 1.557f, .233f, 1.275f, OLD_RED);
    for (int side = -1; side <= 1; side += 2) {
        float u = x + side * 1.404f;
        taper(u, y + .428f, z, .154f, .123f, 2.067f, 7, DATEWOOD);
        taper(u, y + 2.675f, z, .226f, .235f, 2.377f, 7, DATEWOOD);
        taper(u, y + 4.9f, z, .264f, .016f, 1.446f, 7, GOLD_LEAF);
    }
    V center = {x, y + 4.636f, z}, front = {x, y + 4.636f, z - 1.085f};
    limb((V){x, center.y, z + .707f}, front, 1.944f, 2.156f, 24, 0xb65b35);
    linkBeam((V){x, center.y, z + .271f}, (V){x, center.y, z - .563f}, 2.143f, 2.231f, 24, TILE);
    for (int i = 0; i < 24; i++) {
        V a = radial(center, i * .5f, 2.051f, .269f),
          b = radial(center, i * .5f, i % 2 ? 2.36f : 2.508f, .269f);
        limb(a, b, .165f, .086f, 4, i % 2 ? OLD_RED : GOLD_LEAF);
    }
    sunDial(radial(front, 0, 0, .019f), 1.942f, east ? 2 : 10, CLOCK_BLUE);
    petalRosette((V){x, center.y, z + .751f}, 1.79f, n * 2, GOLD_LEAF);
    ball((V){x, center.y, z + .781f}, .35f, TILE);
}
static void sweep(const Game *g, bool east) {
    float x = east ? 19 : -20, z = east ? 8 : 2;
    float t = g->poseTime * DT;
    V face = {x, duneHeight(x, z) + 4.636f, z - 1.414f};
    const Sandbook *s = &g->sand;
    int goal = shadeMark(east);
    bool open = g->p.sundrift & (east ? EAST_SHADE : WEST_SHADE);
    bool held = g->page == SAND_PAGE && s->mode == SAND_DIAL && s->station == east;
    for (int i = 0; i < 2; i++) {
        float hour = held ? s->hand[i] : open ? goal : i ? (east ? 4 : 7) : (east ? 8 : 2);
        float depth = .123f * i;
        V end = radial(face, hour, i ? .954f : 1.438f, depth);
        limb(radial(face, hour, -.32f, depth), end, .091f, .048f, 5, i ? SUN_PLASTER : MILK);
        if (i)
            ball(end, .148f, OLD_RED);
        else
            limb(radial(face, hour, 1.206f, depth), end, .143f, .018f, 5, MILK);
    }
    ball((V){x, face.y, face.z - .128f}, .224f, open ? TOPAZ : GOLD_LEAF);
    V pin = {x, face.y - 2.042f, z - 1.404f};
    float phi = .314f * sinf(t * 2.66f + east * PI);
    V pendulum = {pin.x + 1.81f * sinf(phi), pin.y - 1.81f * cosf(phi), pin.z};
    limb(pin, pendulum, .035f, .061f, 6, OLD_BRASS);
    ball(pendulum, .222f, open ? TOPAZ : OLD_RED);
    if (open) {
        petalRosette(radial(face, goal, 1.627f, .029f), .312f, 6, TOPAZ);
        // Both paths meet at the well. Short flashes of blue tile instead
        // of a beam across the traveler's face.
        for (int j = 0; j < 11; j++) {
            float u = (j + 1) / 12.f, X = x * (1 - u), Z = z * (1 - u) + 28 * u;
            float h = duneHeight(X, Z);
            taper(X, h - .036f, Z, .243f, .18f, .083f, 5, j % 2 ? TILE : CLOCK_BLUE);
        }
    }
}
void movingClocks(const Game *g) {
    sweep(g, false);
    sweep(g, true);
    if ((g->p.sundrift & TWIN_SHADE) != TWIN_SHADE) {
        taper(0, 3.924f, 28, 2.215f, 2.165f, .156f, 20, OLD_BRASS);
        for (int i = -1; i <= 1; i += 2)
            limb((V){0, 4.087f, 28}, (V){1.287f * i, 4.087f, 26.643f}, .122f, .072f, 4, CLOCK_BLUE);
    } else {
        for (int j = -1; j <= 1; j += 2)
            taper(j * .496f, 3.947f, 26.445f, .07f, .069f, .738f, 6, DATEWOOD);
        for (int j = 0; j < 3; j++)
            box3(0, 4 + j * .248f, 26.445f, .501f, .085f, .063f, OLD_BRASS);
    }
}
