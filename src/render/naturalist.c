#include "animal.h"
#include "naturalist.h"

// Legs swing around a fixed hip. Pace drives the step through the
// travelled phase. A separate slow cycle survives when a grazer stops.
static void cornBird(Rig *r, float t, float phase, float pace, float feed) {
    static const Color cream[] = {0xfff2c5, 0x805658, 0xfffeea, 0xc66b46, 0xf5721d,
                                  0x432d40, 0xffb234, 0x292440, 0xffffff};
    paintRig(r, cream, COUNT(cream));
    Joint *p = r->pose;
    float dip = feed * (1.32f + .122f * sinf(t * 8.91f)) + .075f * sinf(t * 2.13f);
    rotateJoint(p + TENDRIL0, p + BODY, (V){0, .511f, .242f}, dip, .048f * sinf(t * 2.14f), 0);
    rotateJoint(p + SKULL, p + TENDRIL0, (V){0, 1.042f, .29f},
                .066f * sinf(phase) * pace - .41f * feed, .482f * sinf(t * 1.39f) * (1 - pace),
                .098f * sinf(t * 2.647f));
    for (int i = 0; i < 2; i++) {
        float j = i ? 1 : -1;
        float swing = j * sinf(phase);
        rotateJoint(p + LEG0 + i, p + BODY, (V){.13f * j, .307f, -.022f}, swing * .72f * pace, 0,
                    0);
        rotateJoint(p + SAIL0 + i, p + BODY, (V){j * .204f, .6f, .023f}, .033f * sinf(t * 2.94f), 0,
                    j * (.038f + .167f * pace + .091f * pace * sinf(t * 14)));
    }
    drawModel(r, &barleyGoose);
}

static void hollowOwl(Rig *r, float t, float flight, float sleeping) {
    static const Color indigo[] = {0x735392, 0x363159, 0xffebbb, 0xf49962, 0xd8733b,
                                   0x433e76, 0xffce4f, 0x19192d, 0xfffdeb};
    paintRig(r, indigo, COUNT(indigo));
    Joint *p = r->pose;
    // A quick twist, a pause, then a tilt in the opposite direction.
    float watch = clamp(2.6f * sinf(t * 1.42f), -1, 1) * (1 - sleeping);
    rotateJoint(p + SKULL, p + BODY, (V){0, .583f, .042f},
                .399f * sleeping + .07f * sinf(t * 1.66f), (.466f - .32f * flight) * watch,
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

static void cragGoat(Rig *r, float t, float phase, float pace, float graze) {
    static const Color dusk[] = {0x99553b, 0x483140, 0xffedba, 0xe8ad5e, 0xeb8c3d,
                                 0x734039, 0xffda85, 0x221a35, 0xffffff};
    paintRig(r, dusk, COUNT(dusk));
    Joint *p = r->pose;
    float bob = .037f * sinf(t * 2.36f) + .053f * pace * sinf(phase * 2);
    rotateJoint(p + SKULL, p + BODY, (V){0, 1.255f, .436f}, bob + .112f * pace + .569f * graze,
                .372f * sinf(t * 1.64f) * (1 - pace), .054f * sinf(t * 3.12f));
    for (int i = 0; i < 4; ++i) {
        float x = (i & 1) ? .163f : -.163f;
        float d = i < 2 ? .342f : -.412f;
        float stride = sinf(phase + (i >= 2 ? .216f : 0)) * (i == 0 || i == 3 ? 1 : -1);
        rotateJoint(p + LEG0 + i, p + BODY, (V){x, .735f, d}, stride * .763f * pace, 0, 0);
    }
    drawModel(r, &flintIbex);
}

void valleyAnimal(int kind, V origin, float angle, float t, float phase, float pace, float size,
                  Point grade, float flight, float forage) {
    Rig r;
    Joint base;
    if (kind == BARLEY_GOOSE)
        origin.y += size * pace * .035f * fabsf(sinf(phase));
    else if (kind == FLINT_IBEX)
        origin.y += size * pace * .082f * fabsf(cosf(phase));
    rootJoint(&base, origin, angle, size);
    rotateJoint(r.pose + BODY, &base, (V){0}, -atanf(grade.z), 0, atanf(grade.x));
    if (kind == BARLEY_GOOSE)
        cornBird(&r, t, phase, pace, forage);
    else if (kind == LOCKET_OWL)
        hollowOwl(&r, t, flight, forage);
    else
        cragGoat(&r, t, phase, pace, forage);
}
