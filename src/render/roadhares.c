#include "thicket.h"

// The two brass runners have different livery and ears. Swift folds
// hers back. Sure's have a tall fork visible above the brake lights.
void brassHare(const Enemy *e, V pos, float t) {
    if (e->fading == 1)
        return;
    const Color enamel = e->move ? 0x287e8a : 0x90334b;
    const Color metal = e->flash ? 0xffedce : e->chill ? 0x87d7ff : e->move ? 0xe7a23f : 0xc46739;
    const Color joint = 0x49344b, rim = 0xffdf93;
    float size = e->fading ? fminf(1, e->fading / 24.f) : 1;
    float moving = clamp(.2f * e->speed, 0, 1);
    float push = windUp(e);
    float reach = sinf(e->walk) * moving;
    float jump = moving * .22f * fmaxf(0, cosf(e->walk));
    float y = .61f - push * .22f + jump + .025f * sinf(t * 3.7f);
    float brow = y + .59f - .13f * push - .14f * moving;
    float far = .31f + moving * .17f - push * .16f;
    Stand q = {pos, sinf(e->yaw), cosf(e->yaw), size, e->stun ? .71f : 1};
    part(&q, (V){0, y, -.32f}, (V){0, y + .08f, .21f}, .384f, .306f, 8, metal);
    part(&q, (V){0, y, -.18f}, (V){0, y + .052f, .071f}, .389f, .351f, 8, enamel);
    part(&q, (V){0, y + .085f, -.53f}, (V){0, y + .24f, -.67f}, .112f, .15f, 6, rim);
    part(&q, (V){0, y + .08f, .21f}, (V){0, brow, far}, .19f, .234f, 7, joint);
    part(&q, (V){0, brow, far - .12f}, (V){0, brow, far + .14f}, .267f, .298f, 8, metal);
    part(&q, (V){0, brow, far + .14f}, (V){0, brow - .05f, far + .36f}, .298f, .134f, 8, rim);
    part(&q, (V){0, brow - .052f, far + .358f}, (V){0, brow, far + .42f}, .086f, .04f, 6, joint);
    for (int side = -1; side <= 1; side += 2) {
        float s = side;
        float tilt = (e->move ? .26f : .054f) + push * .26f + moving * .22f;
        V ear = {s * .13f, brow + .14f, far - .02f};
        V tip = {s * (.27f + .025f * sinf(t * 5)), brow + .93f - tilt * .59f, far - tilt};
        V centre = {.5f * (ear.x + tip.x), .5f * (ear.y + tip.y), .5f * (ear.z + tip.z)};
        part(&q, ear, centre, .087f, .144f, 6, metal);
        part(&q, centre, tip, .144f, .055f, 6, metal);
        ear.z += .085f;
        tip.z += .051f;
        centre.z += .124f;
        part(&q, ear, centre, .046f, .081f, 5, enamel);
        part(&q, centre, tip, .081f, .025f, 5, enamel);
        // Paired hind feet kick back together. The small forefeet
        // extend to take the weight just before the rear ones land.
        float heel = .104f + fmaxf(0, jump - .03f);
        V hip = {s * .304f, y, -.309f};
        V hock = {s * .35f, heel, -.38f - reach * .27f};
        part(&q, hip, hock, .213f, .115f, 7, enamel);
        part(&q, hock, (V){s * .35f, heel, hock.z + .37f}, .093f, .122f, 6, metal);
        V wrist = {s * .198f, heel + .129f * fmaxf(0, -reach), .247f + .213f * reach};
        part(&q, (V){s * .2f, y, .14f}, wrist, .103f, .074f, 6, joint);
        part(&q, wrist, (V){s * .198f, wrist.y, wrist.z + .21f}, .079f, .095f, 6, rim);
        part(&q, hip, (V){s * .544f, y, hip.z}, .076f, .11f, 6, rim);
        part(&q, (V){s * .138f, brow + .033f, far + .251f},
             (V){s * .211f, brow + .033f, far + .278f}, .09f, .082f, 6, joint);
    }
    eyes(&q, .197f, brow + .047f, far + .309f, .048f, e->wind ? 0xff704d : 0xfef7ce);
}
