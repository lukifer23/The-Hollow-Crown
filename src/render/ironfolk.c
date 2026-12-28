#include "thicket.h"

// Old farming implements in the livery of the sheepfold. Each has a
// different height and moving outline, even against the setting sun.
enum {
    WALNUT = 0x7a4332, COPPER_WIRE = 0xe49353, NIGHT_IRON = 0x373648, RIVET = 0xc1dde0,
    ROPE = 0xffd687, GLOW_EYE = 0xfff9ba, PINE_COAT = 0x227371, CLOTH_RED = 0xad3d39
};

static void shoe(const Stand *q, float x, float hip, float offset, float stride, float up) {
    V hinge = {x, hip, offset}, knee = {x, hip * .61f + up, offset + stride * .42f + .16f};
    V foot = {x, .13f + up, offset + stride};
    part(q, hinge, knee, .091f, .078f, 5, COPPER_WIRE);
    part(q, knee, foot, .072f, .062f, 5, NIGHT_IRON);
    part(q, foot, (V){x, up + .125f, foot.z + .19f}, .113f, .10f, 6, WALNUT);
    part(q, (V){x - .092f, knee.y, knee.z}, (V){x + .092f, knee.y, knee.z}, .105f, .105f, 6, RIVET);
}
static void visor(const Stand *q, float y, float z, Color iron, bool alert, bool blink) {
    part(q, (V){0, y - .14f, z}, (V){0, y + .18f, z}, .23f, .27f, 7, NIGHT_IRON);
    part(q, (V){0, y + .125f, z}, (V){0, y + .2f, z}, .33f, .29f, 8, ROPE);
    part(q, (V){0, y + .2f, z}, (V){0, y + .36f, z}, .29f, .09f, 8, iron);
    if (!blink)
        for (int side = -1; side <= 1; side += 2) {
            float x = side * .104f;
            int start = nv;
            part(q, (V){x, y, z + .2f}, (V){x, y, z + .277f}, .066f, .056f, 6,
                 alert ? 0xff7847 : GLOW_EYE);
            aglow(start);
        }
}
static void wicker(const Stand *q, const Enemy *e, float y, float draw, Color iron) {
    bool raised = !e->stun && !e->wind && !e->wait && !e->chill && e->state != RECOVER;
    float up = raised ? .91f : .52f, side = raised ? -.14f : -.74f;
    V left = {side, up, .52f}, grip = {.57f, y + draw * .53f, .42f - draw * .74f};
    part(q, (V){-.37f, y, 0}, left, .15f, .12f, 6, iron);
    part(q, (V){.37f, y, 0}, grip, .15f, .11f, 6, iron);
    V tip = {grip.x, grip.y + .69f + draw * .26f, grip.z + .43f};
    if (e->pulse)
        tip = (V){.35f, .51f, 1.94f};
    part(q, (V){grip.x, grip.y - .52f, grip.z - .1f}, tip, .048f, .061f, 6, WALNUT);
    part(q, (V){tip.x - .23f, tip.y, tip.z}, (V){tip.x + .23f, tip.y, tip.z}, .164f, .164f, 7, RIVET);
    // The woven hurdle comes down before the hammer goes up.
    float h = raised ? .141f : .084f;
    for (int i = -4; i <= 4; i++) {
        float x = side + i * .135f, z = left.z + .17f - .012f * i * i;
        part(q, (V){x, up - 4 * h, z}, (V){x, up + (4 + (i % 2 == 0)) * h, z}, .072f, .055f, 5,
             i & 1 ? WALNUT : iron);
        part(q, (V){x, up + .22f * h, z + .025f}, (V){x, up + 1.48f * h, z + .025f}, .069f, .066f, 5, ROPE);
    }
    for (int i = -1; i <= 1; i += 2)
        for (int j = -1; j <= 1; j += 2)
            part(q, (V){side, up + i * h * 2, .75f}, (V){side + j * .593f, up + i * h * 2, .55f},
                 .046f, .046f, 5, COPPER_WIRE);
}
static void seedBow(const Stand *q, float y, float draw, Color iron) {
    // The seed slides between the rails as the string comes taut.
    float h = y - .04f + .2f * draw, z = .68f + .15f * draw, nock = z - .22f - draw * .71f;
    for (int side = -1; side <= 1; side += 2) {
        V top = {.86f * side, h, z - .21f - .12f * draw};
        part(q, (V){.31f * side, y, 0}, (V){.16f * side, h, z - .19f}, .11f, .079f, 5, iron);
        part(q, (V){.07f * side, h, -.15f}, (V){.07f * side, h, z + .3f}, .05f, .044f, 5, COPPER_WIRE);
        part(q, (V){0, h, z}, top, .073f, .044f, 5, WALNUT);
        part(q, top, (V){0, h, nock}, .018f, .018f, 4, ROPE);
        part(q, (V){side * .14f, y + .67f, -.06f}, (V){side * .56f, y + 1.14f, -.25f}, .064f, .015f, 5, ROPE);
    }
    part(q, (V){0, h + .045f, nock}, (V){0, h + .045f, nock + .7f}, .034f, .02f, 5, RIVET);
    part(q, (V){0, h + .045f, nock + .56f}, (V){0, h + .045f, nock + .75f}, .104f, .035f, 6, 0xffbc38);
}
void ironBody(const Enemy *e, int kind, V pos, float t) {
    if (e->fading == 1)
        return;
    bool hook = kind == BILLHOOK, high = kind == SOWER;
    float w = windUp(e), jump = fminf(1, e->speed * .51f);
    float k = e->fading ? fminf(1, e->fading * .042f) : 1;
    float turn = e->yaw + (e->fading ? (1 - k) * 4.2f : 0);
    Stand q = {pos, sinf(turn), cosf(turn), k, e->stun ? .76f : 1};
    Color coat = hook ? 0xdca73b : high ? PINE_COAT : CLOTH_RED;
    Color iron = e->flash ? 0xffffff : e->chill ? 0x85cdf2 : coat;
    float y = (hook ? .64f : high ? 1.38f : 1.04f) - .14f * w + .024f * sinf(t * 3);
    bool blink = e->stun || sinf(t * 2.6f + kind) > .997f;
    for (int side = -1; side <= 1; side += 2) {
        float x = side * (hook ? .203f : high ? .163f : .235f);
        float f = e->walk + (side < 0 ? PI : 0);
        shoe(&q, x, y - .14f, hook ? .31f : 0, .24f * jump * sinf(f), .155f * jump * fmaxf(0, cosf(f)));
        if (hook)
            shoe(&q, x, y - .14f, -.31f, -.24f * jump * sinf(f), .155f * jump * fmaxf(0, -cosf(f)));
    }
    if (hook) {
        part(&q, (V){0, y, -.51f}, (V){0, y, .45f}, .214f, .276f, 7, iron);
        visor(&q, y + .33f, .4f, iron, e->wind, blink);
        // A sprung crook, carried over the back, folds forward on release.
        float reach = e->pulse ? 1.65f : -.16f - w * .56f;
        V at = {0, y + .29f, -.78f}, end = {0, y + .96f + w * .33f, reach};
        part(&q, (V){0, y, -.34f}, at, .09f, .06f, 6, NIGHT_IRON);
        part(&q, at, end, .067f, .104f, 6, RIVET);
        part(&q, end, (V){0, end.y - .23f, end.z + .24f}, .101f, .087f, 6, COPPER_WIRE);
        part(&q, (V){0, end.y - .23f, end.z + .24f}, (V){0, end.y - .4f, end.z + .1f}, .087f, .02f, 6, RIVET);
    } else {
        part(&q, (V){0, y - .31f, 0}, (V){0, y + .38f, 0}, high ? .202f : .315f, high ? .32f : .443f, 7, iron);
        part(&q, (V){0, y - .11f, 0}, (V){0, y, 0}, .34f, .36f, 7, COPPER_WIRE);
        visor(&q, y + .62f, .04f, iron, e->wind, blink);
        if (high)
            seedBow(&q, y + .19f, w, iron);
        else
            wicker(&q, e, y + .14f, w, iron);
    }
}
