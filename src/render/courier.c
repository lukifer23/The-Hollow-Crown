#include "rig.h"

enum { HULL, COWL, TAIL, PORT, STARBOARD, SLING };
enum { JADE, INK, PEACOCK, RIM, BRASS, MARMALADE, HONEY, POM, CRIMSON, SHINE, WICKER, TEAL };
#include "tippet.h"

void tippet(const Game *g) {
    Courier c;
    if (!courierAt(&g->p, &c))
        return;
    float x = c.position.x, z = c.position.z, range = dist(eye.x - x, eye.z - z);
    if (range > 86 || !inView(x, z, 3))
        return;
    float u = g->p.x - x, v = g->p.z - z, d = dist(u, v);
    float t = g->poseTime * DT, flap = sinf(t * 14), drift = sinf(t * 3.01f);
    float near = clamp((7 - d) / 4, 0, 1);
    float sail = clamp((2.63f - d) * .79f, 0, 1);
    sail = sail * sail * (3 - 2 * sail);
    float level = surface(FIELD, x, z) + 1.67f + .102f * drift + .038f * flap;
    // Always leave space to walk or ride underneath the basket.
    level += sail * (1.41f + .83f * !!g->p.riding);
    if (range < 39)
        contact(FIELD, x, z, .53f, .63f, 102 - 53 * sail);
    float angle = c.yaw;
    float look = near * (u * cosf(angle) - v * sinf(angle)) / fmaxf(1,d);
    angle += .284f * look;
    Rig r;
    Color colors[] = {0x139a91, 0x19243f, 0x30458d, 0xffcc57, 0xc25d28, 0xf48032,
                      0xffeca8, 0xff5751, 0xa42549, 0xf4fffe, 0xe6974a, 0x17637a};
    paintRig(&r, colors, COUNT(colors));
    Joint *j = r.pose;
    rootJoint(j, (V){x, level, z}, angle, 1.02f);
    rotateJoint(j + COWL, j, (V){0, .293f, .31f}, .07f + .108f * drift + .26f * sail,
                .24f * look + .121f * sinf(2.13f * t), .17f * near * cosf(3.46f * t));
    rotateJoint(j + TAIL, j, (V){0, .326f, -.538f}, .17f * flap, .164f * drift, 0);
    for (int i = 0; i < 2; ++i) {
        float side = i ? 1 : -1;
        rotateJoint(j + PORT + i, j, (V){side * .26f, .32f, .1f}, -.14f, side * .115f,
                    side * (.045f + .714f * flap));
    }
    rotateJoint(j + SLING, j, (V){0, .212f, -.07f}, -.125f + .135f * drift, 0,
                .102f * cosf(2.71f * t));
    drawModel(&r, &clockworkWren);
    stats.actors++;
}
