#include "rig.h"

enum { VANE_BODY, PORT, STARBOARD, VANE_PLATE };
enum { WALNUT, BRASS, NAVY, SILK, PULSE, GOLD, DARK, IVORY, OCEAN };
#include "vane.h"

// Paint the sun mosaic one wedge at a time. Sample the terrain at
// each corner so the line stays whole on the slope above the river.
static V stone(const Signal *s, float a, float r, float dy) {
    float x = s->disk.x + sinf(a) * r, z = s->disk.z + cosf(a) * r;
    return (V){x, surface(s->area, x, z) + .046f + dy, z};
}
static void disk(const Signal *s, bool active, bool lit, float t) {
    float facing = atan2f(s->vane.x - s->disk.x, s->vane.z - s->disk.z);
    Color edge = active ? 0x78fff7 : lit ? 0x69dedd : 0xffbd43;
    V middle = stone(s, 0, 0, .013f);
    for (int i = 0; i < 24; i++) {
        float a = facing + i * PI / 12, b = a + PI / 12;
        V outer = stone(s, a, DISK_RADIUS, 0), next = stone(s, b, DISK_RADIUS, 0);
        V rim = stone(s, a, 1.96f, 0), end = stone(s, b, 1.96f, 0);
        V inner = stone(s, a, 1.747f, .003f), start = stone(s, b, 1.747f, .003f);
        quad(outer, next, end, rim, i % 2 ? edge : 0xffefbc);
        quad(rim, end, start, inner, i % 2 ? 0x6c3540 : 0x402938);
        V hub = stone(s, a, .618f, .013f), ring = stone(s, b, .618f, .013f);
        tri(middle, hub, ring, i % 2 ? 0x217a97 : 0x194866);
        V ray = stone(s, (a + b) * .5f, i % 2 ? 1.036f : 1.539f, .016f);
        tri(hub, ray, ring, i % 2 ? 0x964c21 : edge);
        if (i % 4 == 0 && (active || !lit)) {
            float w = fmodf(t * .583f + i * .273f, 1);
            V mote = stone(s, a, 2, .048f + w * .819f);
            float radius = .077f * (1 - w * w);
            taper(mote.x, mote.y, mote.z, radius, 0, .125f, 4, edge);
        }
    }
    for (int k = -1; k <= 1; k += 2) {
        V point = stone(s, facing, 2.317f, .058f);
        V wing = stone(s, facing + k * .482f, 1.479f, .058f);
        V joint = stone(s, facing, 1.481f, .058f);
        tri(point, joint, wing, k > 0 ? 0xffffff : 0xffd565);
    }
}

void showSignal(const Game *g) {
    const Signal *s = signalAt(g->p.area);
    if (!s)
        return;
    bool lit = g->p.signals & s->bit;
    float t = g->poseTime * DT;
    if (inView(s->disk.x, s->disk.z, 2.55f) && dist(s->disk.x - eye.x, s->disk.z - eye.z) < 41)
        disk(s, onDisk(&g->p) != NULL, lit, t);
    Point p = s->vane;
    if (!inView(p.x, p.z, 2.62f) || dist(p.x - eye.x, p.z - eye.z) > 41)
        return;
    float y = surface(s->area, p.x, p.z);
    // On the last bend to Reed the lens used to pass right through a
    // brass wing. Let the vane rise on its thread as somebody approaches.
    // The three shooting disks are well beyond this small circle.
    float near = clamp((10 - dist(g->p.x - p.x, g->p.z - p.z)) * .2f, 0, 1);
    float rise = near * near * (3 - 2 * near), height = y + 4.25f * rise;
    float turn = atan2f(s->disk.x - p.x, s->disk.z - p.z);
    float age = (REPLY_TICKS - g->fight.ring) * DT;
    float pulse = g->fight.ring ? clamp(age * 3, 0, 1) * clamp((2.8f - age) * 1.55f, 0, 1) : 0;
    Rig bird;
    const Color paint[] = {0x763e30,
                           0xea792e,
                           0x123369,
                           0xffc04a,
                           lit ? 0x23fbff : 0xec392b,
                           0xffab2f,
                           0x201e32,
                           0xfffbdd,
                           lit ? 0x2fc7eb : 0x2678ae};
    paintRig(&bird, paint, COUNT(paint));
    V at = {p.x, height + 1.36f + .057f * sinf(3 * t) + .776f * pulse, p.z};
    rootJoint(bird.pose + VANE_BODY, at, turn, 1);
    float beat = lit ? .263f + .32f * sinf(t * 4.28f) : -.228f + .053f * sinf(t * 2);
    beat += pulse * .418f * sinf(11.45f * t);
    if (rise > 0)
        beat += rise * (.23f + .345f * sinf(9.4f * t) - beat);
    for (int i = 0; i < 2; i++) {
        int side = i ? 1 : -1;
        rotateJoint(bird.pose + PORT + i, bird.pose + VANE_BODY, (V){.499f * side, .16f, 0}, 0,
                    side * (.043f - .423f * beat), side * beat);
    }
    rotateJoint(bird.pose + VANE_PLATE, bird.pose + VANE_BODY, (V){0}, 0, 0, t * .585f);
    if (g->fight.ring)
        bird.pose[VANE_PLATE].pos =
            addV(at, scaleV(bird.pose[VANE_BODY].z, .093f * sinf(33 * age) * pulse));
    drawModel(&bird, &fisher);
    // The thread draws up after the tail. Clear its whole span from
    // the lens, even when the lit bird is behind the traveler.
    if (rise < 1) {
        V top = addV(at, (V){0, -.243f, 0});
        limb((V){p.x, height + .038f, p.z}, top, .051f * (1 - rise),
             .008f * (1 - rise), 4, lit ? 0x58fdfc : 0xffbb4d);
    }
    if (lit)
        for (int k = 0; k < 9; k++) {
            float a = t * .966f + 2 * k * PI / 9, u = fmodf(t * .566f + k * .125f, 1);
            float r = .53f + u * .995f;
            taper(p.x + r * sinf(a), height + .42f + u * 2.38f, p.z + r * cosf(a), .046f, 0, .131f, 4,
                  k % 2 ? 0xffed97 : 0x96ffff);
        }
    stats.actors++;
}
