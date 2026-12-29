#include "thicket.h"

// The keepers in the cut are paid in sound. The loose clapper reaches
// towards the ram during a toll. A bell left by itself swings low.
enum {
    RUST = 0xaf4d36, BLUED = 0x354455, LEATHER = 0x6e3f36, BRONZE = 0xd88332,
    BONE = 0xffe2a6, TOPAZ = 0xffc53d, RIM = 0xf8e69d, SHADE_IRON = 0x293047
};
static void chimer(const Stand *q, const Enemy *e, float t, float pull, Color metal) {
    float sway = sinf(t * (e->wind ? 13 : 3));
    float y = 1.29f + .12f * sinf(t * 4) + (e->move ? .38f : -.37f) * pull;
    float lean = sway * (.078f + .22f * pull);
    V neck = {lean, y + .21f, 0}, mouth = {-.63f * lean, y - .3f, .07f};
    part(q, mouth, neck, .41f, .246f, 9, metal);
    part(q, (V){mouth.x, y - .39f, .07f}, mouth, .511f, .46f, 9, e->wind ? RIM : TOPAZ);
    part(q, neck, (V){lean, y + .37f, 0}, .29f, .172f, 7, TOPAZ);
    part(q, (V){0, y - .23f, 0}, (V){lean * 1.4f, y - .58f, pull * .5f}, .078f, .1f, 5, SHADE_IRON);
    part(q, (V){lean * 1.4f, y - .66f, pull * .5f}, (V){lean * 1.4f, y - .52f, pull * .5f},
         .154f, .136f, 6, e->wind ? 0xfffbc4 : BRONZE);
    for (int sign = -1; sign <= 1; sign += 2) {
        float s = sign;
        // Forged handle, two narrow eye holes and white paper streamers.
        part(q, (V){lean, y + .26f, 0}, (V){lean + s * .164f, y + .51f, 0}, .067f, .051f, 5, BLUED);
        part(q, (V){lean + s * .164f, y + .51f, 0}, (V){lean, y + .59f, 0}, .05f, .065f, 5, BLUED);
        V eye = {lean * .28f + s * .134f, y - .063f, .33f};
        part(q, eye, (V){eye.x - s * .046f, y + .054f, .31f}, .07f, .054f, 5, SHADE_IRON);
        V knot = {s * .37f, y - .27f, -.08f};
        V fold = {s * (.51f + .29f * pull), y - .5f + pull * .37f, -.21f};
        part(q, knot, fold, .08f, .065f, 4, RUST);
        part(q, fold, (V){fold.x + .11f * sway, fold.y - .267f + pull * .22f, -.31f}, .073f, .045f, 4, BONE);
    }
}

static void gateRam(const Stand *q, const Enemy *e, float t, float pull, Color metal) {
    float stride = fminf(1, e->speed * .39f);
    float gait = e->walk, drop = e->drive ? 1 : e->wind ? .48f + .52f * pull : 0;
    float back = .88f + .048f * (stride ? cosf(gait * 2) : sinf(t * 3)) - .078f * drop;
    // Brass rivets over the paired rear straps are visible from behind.
    part(q, (V){0, back, -.68f}, (V){0, back, .35f}, .37f, .465f, 8, metal);
    for (int side = -1; side <= 1; side += 2) {
        float x = side * .28f;
        for (int end = -1; end <= 1; end += 2) {
            float f = gait + (side == end ? 0 : PI);
            float z = .42f * end - .045f, toe = z + .27f * stride * sinf(f);
            float lift = stride * fmaxf(0, cosf(f)) * .185f;
            if (end == 1 && side == 1 && e->wind) {
                float stomp = fmaxf(0, sinf((e->windLength - e->wind) * PI / 21));
                lift += .235f * stomp;
                toe -= .14f * stomp;
            }
            V joint = {x, .4f + lift, (toe + z) * .5f + end * .15f}, sole = {x, lift + .145f, toe};
            part(q, (V){x, back, z}, joint, .163f, .095f, 6, BLUED);
            part(q, joint, sole, .104f, .087f, 5, BRONZE);
            part(q, sole, (V){x, lift + .056f, toe + .075f}, .119f, .135f, 5, SHADE_IRON);
        }
        part(q, (V){x, back + .22f, -.691f}, (V){x, back - .21f, -.691f}, .069f, .072f, 5, LEATHER);
        part(q, (V){x, back + .11f, -.691f}, (V){x, back + .11f, -.798f}, .065f, .061f, 5, TOPAZ);
    }
    float chin = back + .28f - .345f * drop, snout = .56f + .12f * drop;
    part(q, (V){0, chin, .105f}, (V){0, chin, snout}, .42f, .451f, 7, BLUED);
    part(q, (V){0, chin + .18f, snout}, (V){0, chin - .184f, snout + .25f}, .339f, .239f, 7, metal);
    part(q, (V){0, chin - .17f, snout + .253f}, (V){0, chin - .211f, snout + .316f}, .233f, .21f, 7, SHADE_IRON);
    for (int side = -1; side <= 1; side += 2) {
        float x = side * .22f;
        part(q, (V){x, chin + .134f, snout + .21f}, (V){x * .36f, chin + .063f, snout + .282f},
             .056f, .043f, 5, e->wind || e->drive ? RIM : TOPAZ);
        // Segmented horns curl down and forwards as the visor tips.
        V root = {x * 1.24f, chin + .26f, snout - .14f};
        for (int i = 1; i <= 9; ++i) {
            float a = i * .534f + drop * .42f;
            V b = {side * (.621f - .003f * (9 - i) * (9 - i)),
                   chin + .096f + (.478f - .028f * i) * cosf(a),
                   snout - .074f - (.49f - .025f * i) * sinf(a)};
            part(q, root, b, .183f - .015f * i, .171f - .015f * i, 6, i & 1 ? BONE : 0xe3a554);
            root = b;
        }
    }
}

void tollBody(const Enemy *e, int kind, V pos, float t) {
    if (e->fading == 1)
        return;
    float k = e->fading ? fminf(1, e->fading / 24.f) : 1;
    Stand q = {pos, sinf(e->yaw), cosf(e->yaw), k, e->stun ? .72f : 1};
    float pull = windUp(e);
    Color metal = e->flash ? 0xffeed9 : e->chill ? 0x91e3ff : kind == TOLL_BELL ? BRONZE : RUST;
    if (kind == TOLL_BELL)
        chimer(&q, e, t, pull, metal);
    else
        gateRam(&q, e, t, pull, metal);
}
