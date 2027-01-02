#include "animal.h"
#include "naturalist.h"
#if defined(DF_IOS_PORT)
#include "DFKettles.h"
#endif

// Legs swing around a fixed hip. Pace drives the step through the
// travelled phase. A separate slow cycle survives when a grazer stops.
static void cornBird(Rig *r, float t, float phase, float pace, float feed) {
    static const Color cream[] = {0xfff2c5, 0x805658, 0xfffeea, 0xc66b46, 0xf5721d,
                                  0x432d40, 0xffb234, 0x292440, 0xffffff};
    paintRig(r, cream, COUNT(cream));
    Joint *p = r->pose;
    // Up on its toes, both wings out, and a good flap. Then back to breakfast.
    float flap = fidget(t, 11.3f, 1.7f) * (1 - pace), care = noticed(p + BODY, t) * (1 - .8f * feed);
    float dip = feed * (1.32f + .122f * sinf(t * 8.91f)) * (1 - flap) + .075f * sinf(t * 2.13f) - .3f * flap;
    rotateJoint(p + TENDRIL0, p + BODY, (V){0, .511f, .242f}, dip, .048f * sinf(t * 2.14f) + .5f * care, 0);
    rotateJoint(p + SKULL, p + TENDRIL0, (V){0, 1.042f, .29f},
                .066f * sinf(phase) * pace - .41f * feed, .482f * sinf(t * 1.39f) * (1 - pace) * (1 - fabsf(care)) + .55f * care,
                .098f * sinf(t * 2.647f));
    for (int i = 0; i < 2; i++) {
        float j = i ? 1 : -1;
        float swing = j * sinf(phase);
        rotateJoint(p + LEG0 + i, p + BODY, (V){.13f * j, .307f, -.022f}, swing * .72f * pace, 0,
                    0);
        rotateJoint(p + SAIL0 + i, p + BODY, (V){j * .204f, .6f, .023f}, .033f * sinf(t * 2.94f), 0,
                    j * (.038f + .167f * pace + .091f * pace * sinf(t * 14) + flap * (1.45f + .5f * sinf(t * 21))));
    }
    drawModel(r, &barleyGoose);
}

static void hollowOwl(Rig *r, float t, float flight, float sleeping) {
    static const Color indigo[] = {0x735392, 0x363159, 0xffebbb, 0xf49962, 0xd8733b,
                                   0x433e76, 0xffce4f, 0x19192d, 0xfffdeb};
    paintRig(r, indigo, COUNT(indigo));
    Joint *p = r->pose;
    // A quick twist, a pause, then a tilt in the opposite direction.
    float care = noticed(p + BODY, t) * (1 - sleeping) * (1 - flight);
    float watch = clamp(2.6f * sinf(t * 1.42f), -1, 1) * (1 - sleeping);
    rotateJoint(p + SKULL, p + BODY, (V){0, .583f, .042f},
                .399f * sleeping + .07f * sinf(t * 1.66f), (.466f - .32f * flight) * watch * (1 - fabsf(care)) + 1.1f * care,
                .197f * sinf(t * 2.27f) * (1 - flight));
    for (int i = 0; i < 2; i++) {
        float k = i ? 1 : -1;
        rotateJoint(p + LEG0 + i, p + BODY, (V){k * .116f, .166f, .018f}, .696f * flight, 0, 0);
        float beat = 1.48f + .92f * sinf(t * 11.4f);
        rotateJoint(p + SAIL0 + i, p + BODY, (V){k * .188f, .515f, .024f}, .127f * flight, 0,
                    k * (.021f + flight * beat + .023f * sinf(t * 3.53f)));
    }
    drawModel(r, &locketOwl);
}

static void cragGoat(Rig *r, const Joint *base, Point grade, float size, float t, float phase,
                     float pace, float graze) {
    static const Color dusk[] = {0x99553b, 0x483140, 0xffedba, 0xe8ad5e, 0xeb8c3d,
                                 0x734039, 0xffda85, 0x221a35, 0xffffff};
    paintRig(r, dusk, COUNT(dusk));
    Joint *p = r->pose;
    float bob = .037f * sinf(t * 2.36f) + .053f * pace * sinf(phase * 2);
    float toss = fidget(t, 12.1f, 1.1f) * (1 - pace), care = noticed(base, t) * (1 - .8f * graze);
    float lower = 1.71f * graze * (1 - pace) * (1 - toss) - .34f * toss * cosf(t * 13);
    rotateJoint(p + BODY, base, (V){0, .762f, 0}, -atanf(grade.z), 0, atanf(grade.x));
    p[BODY].pos.y += size * (.008f * sinf(t * 2.187f) - pace * (.025f + .046f * cosf(phase * 2)));
    rotateJoint(p + NECK_RUFF, p + BODY, (V){0, .884f, .308f}, lower, .5f * care, 0);
    rotateJoint(p + SKULL, p + NECK_RUFF, (V){0, 1.255f, .436f}, bob + .112f * pace - .29f * lower,
                .372f * sinf(t * 1.64f) * (1 - pace) * (1 - fabsf(care)) + .5f * care, .054f * sinf(t * 3.12f));
    for (int i = 0; i < 2; i++) {
        int s = i ? 1 : -1;
        rotateJoint(p + EAR0 + i, p + SKULL, (V){s * .133f, 1.389f, .471f}, .414f * pace,
                    .191f * s * sinf(t * 2.44f), .171f * s * sinf(t * 5.18f + s));
    }
    rotateJoint(p + TENDRIL0, p + BODY, (V){0, .96f, -.55f}, .131f * sinf(5.32f * t),
                .233f * sinf(3.72f * t), 0);
    animalFeet(p, base, IBEX_STEP, phase, animalEffort(IBEX_STEP, pace), grade, (HartSpring){0});
    drawModel(r, &flintIbex);
}

// The two tripods alternate support. During the first half of the
// cycle the tip moves backwards by exactly one travelled stride.
// Turn the body sideways rather than reversing the animation at corners.
static void potteryHermit(Rig *r, float t, float phase, float pace, float call, float tuck,
                          Color shell, float fit, V leap) {
    static const Color lagoon[] = {0xde4e38, 0x67253a, 0xffedc8, 0x208b90, 0xff9755,
                                   0x203c62, 0xffc450, 0x1e1b38, 0xffffff};
    paintRig(r, lagoon, COUNT(lagoon));
    if (shell)
        pigment(r, CREST, shell);
    Joint *p = r->pose;
    const Joint *base = p + BODY;
    float bob = .024f * pace * fabsf(sinf(phase)), breath = .008f * sinf(t * 2.15f);
    float shake = call * (.5f + .5f * sinf(t * 27.f));
    rotateJoint(p + TENDRIL0, base, (V){0, .372f, -.16f}, .044f * sinf(t * 1.88f) + .35f * tuck, 0,
                .077f * pace * sinf(phase));
    p[TENDRIL0].pos = addV(p[TENDRIL0].pos, scaleV(base->y, bob + breath - .056f * tuck));
    // Exchange the pot about its open foot. The shell lifts and settles,
    // leaving the moving leg roots and eyelids in the ordinary field rig.
    if (fit != 1 || leap.y > 0) {
        Joint *j = p + TENDRIL0;
        V anchor = {0, .348f, -.143f};
        V foot = transform(j, anchor);
        j->x = scaleV(j->x, fit);
        j->z = scaleV(j->z, fit);
        j->y = scaleV(j->y, fit);
        j->pos = addV(addV(foot, scaleV(vector(j, anchor), -1)), leap);
    }
    rotateJoint(p + TENDRIL1, p + TENDRIL0, (V){-.225f, .84f, -.154f}, 0, 0,
                .29f * shake + .02f * pace);
    rotateJoint(p + SKULL, base, (V){0, .284f, .29f}, .12f * tuck - .111f * call,
                .204f * sinf(t * 1.483f) * (1 - tuck), .083f * sinf(t * 2.7f));
    p[SKULL].pos =
        addV(p[SKULL].pos, vector(base, (V){0, breath + bob - .071f * tuck, -.158f * tuck}));
    p[LIDS] = p[SKULL];
    float blink = clamp(1 - 13 * fabsf(remainderf(t, 3.96f)), 0, .96f);
    p[LIDS].pos = addV(p[LIDS].pos, scaleV(p[LIDS].y, .613f * blink));
    p[LIDS].y = scaleV(p[LIDS].y, 1 - blink);
    for (int i = 0; i < 2; i++) {
        float sign = i ? 1 : -1;
        float wave = .5f + .5f * sinf(t * 3.31f + i * 2.14f);
        rotateJoint(p + SAIL0 + i, base, (V){.214f * sign, .25f, .163f},
                    -.344f * tuck - .21f * call - .123f * wave,
                    sign * (.131f * wave - .592f * tuck), 0);
        rotateJoint(p + TIP0 + i, p + SAIL0 + i, (V){.411f * sign, .388f, .493f},
                    .198f - .26f * wave - .311f * shake, 0, 0);
    }
    static const int legs[][3] = {{LEG0, LEG3, FAN0}, {LEG1, LEG2, FAN1}};
    for (int i = 0; i < 2; i++) {
        float f = phase / PI + i;
        f -= 2 * floorf(f * .5f);
        float x = (fabsf(f - 1) - .5f) * .31f * pace;
        float lift = f > 1 ? .108f * pace * sinf(PI * (f - 1)) : 0;
        for (int k = 0; k < 3; k++) {
            int j = legs[i][k];
            // Shear from a fixed hip so the foot slides beneath the
            // shell without opening a gap at the leg root.
            p[j] = *base;
            V slide = vector(base, (V){x, lift, 0});
            p[j].pos = addV(p[j].pos, slide);
            p[j].y = addV(p[j].y, scaleV(slide, -1 / .25f));
        }
    }
    drawModel(r, &kettleCrab);
}

void valleyAnimal(int kind, V origin, float angle, float t, float phase, float pace, float size,
                  Point grade, float flight, float forage) {
    Rig r;
    Joint base;
    if (kind == BARLEY_GOOSE)
        origin.y += size * pace * .035f * fabsf(sinf(phase));
    rootJoint(&base, origin, angle, size);
    rotateJoint(r.pose + BODY, &base, (V){0}, -atanf(grade.z), 0, atanf(grade.x));
    if (kind == BARLEY_GOOSE)
        cornBird(&r, t, phase, pace, forage);
    else if (kind == LOCKET_OWL)
        hollowOwl(&r, t, flight, forage);
    else if (kind == KETTLE_CRAB) {
#if defined(DF_IOS_PORT)
        if (dfShoreCrab(r.pose + BODY, t, phase, pace, size, flight, forage))
            return;
#endif
        potteryHermit(&r, t, phase, pace, flight, forage, 0, 1, (V){0});
    } else
        cragGoat(&r, &base, grade, size, t, phase, pace, forage);
}

void suppingCrab(V at, float size, float angle, float t, Color shell, float fit, V leap, float call,
                 float tuck) {
    Rig r;
    rootJoint(r.pose + BODY, at, angle, size);
    potteryHermit(&r, t, 0, 0, call, tuck, shell, fit, leap);
}
