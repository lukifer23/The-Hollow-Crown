#include "rig.h"

enum {
    SPINDLE,
    HULL,
    HOUR,
    NECK,
    MASK,
    TUFT,
    BILL,
    SHAFT0,
    SHAFT1,
    TOES0,
    TOES1,
    ARM0,
    ARM1,
    VANE0,
    VANE1,
    VANE2,
    VANE3,
    VANE4,
    VANE5,
    VANE6,
    VANE7,
    VANE8
};
enum { NIGHT, BRONZE, KING, RIM, TEALPLATE, IVORY, OPAL, PEARL, INDIGO, LACQUER, IRIS, JET };
#include "rook.h"

void rook(const Enemy *e, V pos, float time) {
    Rig r;
    bool ready = e->wind || e->drive;
    Color colors[] = {0x222040, 0xcd6633, 0x275095, 0xffbf45, 0x21b3ac, 0xffdda0,
                      0x75fef2, 0xffffff, 0x722256, 0xed3e37, 0xffb925, 0x161431};
    if (ready)
        colors[IRIS] = colors[OPAL] = 0xff5831;
    if (e->stun)
        colors[IRIS] = 0xfffde3;
    if (e->flash)
        for (int i = 0; i < COUNT(colors); ++i)
            colors[i] = shade(colors[i], 1 + e->flash * .079f);
    paintRig(&r, colors, COUNT(colors));
    Joint *p = r.pose;
    rootJoint(p + SPINDLE, pos, e->yaw, 1);
    float breath = sinf(3.14f * time), speed = clamp(e->speed * .29f, 0, 1);
    float wind = e->wind ? clamp((e->windLength - e->wind) * .069f, 0, 1) : 0;
    float open = wind * clamp(e->wind * .096f, 0, 1);
    float bow = e->stun ? clamp(e->stun * .1f, 0, 1) : 0;
    float throw = e->drive              ? 1
                  : e->state == RECOVER ? clamp((e->wait - (e->pulse ? 48 : 30)) * .081f, 0, 1)
                                        : 0;
    float crouch = (e->move == CLOCK_RUSH ? .223f : -.184f) * open + throw * .22f;
    rotateJoint(p + HULL, p + SPINDLE, (V){0, 1, 0},
                crouch + breath * .026f + .191f * bow - .014f * e->flash, 0,
                .024f * speed * sinf(e->walk));
    p[HULL].pos.y += .056f * fabsf(sinf(e->walk)) * speed - .15f * open;
    rotateJoint(p + NECK, p + HULL, (V){0, 1.69f, .27f}, -.64f * crouch - .21f * open + .194f * bow,
                .09f * sinf(1.951f * time), 0);
    rotateJoint(p + MASK, p + NECK, (V){0, 2.336f, .518f},
                .093f * breath + .523f * bow + .189f * throw, 0, .095f * sinf(time * 2.51f));
    rotateJoint(p + TUFT, p + MASK, (V){0, 2.94f, .511f}, -.251f * breath - .441f * throw, 0, 0);
    rotateJoint(p + BILL, p + MASK, (V){0, 2.304f, .853f}, open * .446f + throw * .523f + .071f, 0,
                0);
    rotateJoint(p + HOUR, p + HULL, (V){0, 1.432f, .74f}, 0, 0,
                ready ? -e->wind * .195f : -time * 1.4f);
    float spread = .886f + .047f * breath + .114f * open - .334f * throw - .276f * bow;
    for (int i = 0; i < 9; i++)
        rotateJoint(p + VANE0 + i, p + HULL, (V){0, 1.164f, -.637f}, -.17f - .247f * throw,
                    .015f * (i - 4), .357f * (i - 4) * spread);
    for (int i = 0; i < 2; i++) {
        int s = i ? 1 : -1;
        float step = speed * s * sinf(e->walk);
        float raise = speed * fmaxf(0, s * cosf(e->walk));
        rotateJoint(p + ARM0 + i, p + HULL, (V){.676f * s, 1.61f, .0f},
                    .131f * breath - .542f * throw + .16f * step, s * .127f * throw,
                    s * (.143f + .083f * breath + 1.092f * open + .351f * throw));
        rotateJoint(p + SHAFT0 + i, p + SPINDLE, (V){.386f * s, .895f, 0}, .484f * step, 0, 0);
        p[SHAFT0 + i].pos.y += .116f * raise;
        rotateJoint(p + TOES0 + i, p + SHAFT0 + i, (V){.386f * s, .161f, .053f},
                    -.484f * step + .181f * raise, 0, 0);
    }
    drawModel(&r, &paradeTrain);
    drawModel(&r, &palaceClock);
    drawModel(&r, &clockwings);
}
