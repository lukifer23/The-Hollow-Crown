#include "rig.h"

enum AnimalBone {
    BODY,
    SKULL,
    JAW,
    FAN0,
    FAN1,
    LEG0,
    LEG1,
    LEG2,
    LEG3,
    SAIL0,
    SAIL1,
    TIP0,
    TIP1,
    TENDRIL0,
    TENDRIL1,
    TENDRIL2
};
enum Paint { HIDE, RIDGE, BELLY, CREST, SAFFRON, MEMBRANE, AMBER, ONYX, GLINT };
#include "bestiary.h"

void drake(V origin, float angle, float t, float size, float flight, float call) {
    static const Color colors[] = {[HIDE] = 0x22a8ad,  [RIDGE] = 0x20687f,   [BELLY] = 0xffd68d,
                                   [CREST] = 0xffe1a1, [SAFFRON] = 0xffac36, [MEMBRANE] = 0xf57531,
                                   [AMBER] = 0xffad30, [ONYX] = 0x15122b,    [GLINT] = 0xffffff};
    Rig r;
    paintRig(&r, colors, COUNT(colors));
    Joint *p = r.pose;
    float stroke = sinf(t * 6.16f), breathe = sinf(t * 2.21f);
    origin.y += size * (.034f * breathe - .105f * flight * stroke);
    rootJoint(p + BODY, origin, angle, size);
    rotateJoint(p + SKULL, p + BODY, (V){0, 1.124, .441}, -.124f * call + .081f * breathe,
                .213f * sinf(t * 1.68f), .089f * sinf(t * 1.87f));
    rotateJoint(p + JAW, p + SKULL, (V){0, 1.171, .623}, .289f * call, 0, 0);
    for (int i = 0; i < 2; i++) {
        float j = i ? 1 : -1;
        rotateJoint(p + FAN0 + i, p + SKULL, (V){.344f * j, 1.394, .487}, 0,
                    .19f * j * sinf(t * 3.87f + i), .217f * j * call);
        float swing = flight * .495f * stroke + (1 - flight) * (.063f * breathe - .23f);
        rotateJoint(p + SAIL0 + i, p + BODY, (V){.211f * j, .896, .149}, 0,
                    j * (1 - flight) * .361f, j * swing);
        rotateJoint(p + TIP0 + i, p + SAIL0 + i, (V){.849f * j, 1.468, .123}, .075f,
                    .34f * j * (1 - flight),
                    j * (flight * .298f * sinf(t * 6.16f - 1.18f) - (1 - flight) * .273f));
        for (int k = 0; k < 2; k++) {
            float tuck = flight * (.622f + k * .252f + .148f * j * sinf(t * 3.42f));
            rotateJoint(p + LEG0 + i + 2 * k, p + BODY,
                        (V){(.219f + .02f * k) * j, .641, .243f - .572f * k}, tuck, 0,
                        .082f * j * flight);
        }
    }
    const V tail[] = {{0, .67, -.443}, {0, .644, -.881}, {0, .75, -1.237}};
    for (int i = 0; i < 3; i++)
        rotateJoint(p + TENDRIL0 + i, p + (i ? TENDRIL0 + i - 1 : BODY), tail[i],
                    .124f * sinf(t * 3.11f - .61f * i) - .08f * flight,
                    .286f * sinf(t * 2.94f - .711f * i), 0);
    drawModel(&r, &bellwing);
}

void hare(V origin, float angle, float t, float size, float phase, float hop) {
    const Color colors[] = {[HIDE] = 0xf7c485,  [RIDGE] = 0x159e9e,   [BELLY] = 0xffe9c7,
                            [CREST] = 0x9b4f2f, [SAFFRON] = 0xffb851, [MEMBRANE] = 0xeb7e70,
                            [AMBER] = 0xffbe36, [ONYX] = 0x231b2e,    [GLINT] = 0xffffff};
    Rig r;
    paintRig(&r, colors, COUNT(colors));
    Joint *p = r.pose;
    float k = hop * fabsf(sinf(phase));
    origin.y += size * (.234f * k + .007f * sinf(t * 3.76f));
    rootJoint(p + BODY, origin, angle, size);
    rotateJoint(p + SKULL, p + BODY, (V){0, .31f, .187f}, .135f * sinf(t * 3.261f) - k * .212f,
                .097f * sinf(t * 4.17f), .084f * sinf(t * 2.4f));
    for (int i = 0; i < 2; i++) {
        float j = i ? 1 : -1;
        rotateJoint(p + FAN0 + i, p + SKULL, (V){.096f * j, .45, .211f},
                    -.383f * k - .142f * sinf(t * 4.77f + i), 0,
                    -.095f * j * (sinf(t * 4.61f + i) + 1));
        rotateJoint(p + LEG0 + i, p + BODY, (V){.107f * j, .177, .092}, -.451f * k, 0, 0);
        rotateJoint(p + LEG2 + i, p + BODY, (V){.177f * j, .276, -.173}, .693f * k, 0, 0);
    }
    drawModel(&r, &riverHare);
}
