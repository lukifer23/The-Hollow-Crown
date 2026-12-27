#include "fireworks.h"

// The inspection deck over the press. Eye, floor, danger ring and
// grate all use the same scale. There are no scenery pawns in a bout.
static V here(float x, float z) {
    return (V){x, 14.022f, z};
}
static void circle(V c, float r, float w, int gaps, Color col) {
    for (int i = 0; i < 24; i++) {
        if (gaps && i % gaps == 0)
            continue;
        float a = i * PI / 12, b = (i + 1) * PI / 12;
        V p = {sinf(a), 0, cosf(a)}, q = {sinf(b), 0, cosf(b)};
        quad(add(c, p, r), add(c, q, r), add(c, q, r - w), add(c, p, r - w), col);
    }
}
static void pit(const Triphammer *r) {
    box3(0, 13.71f, 0, 14, .213f, 13, 0x2c1c32);
    box3(0, 13.952f, 0, 5.67f, .041f, 4.115f, 0x77525a);
    for (int i = -3; i <= 3; i++) {
        for (int j = -2; j <= 2; j++)
            box3(i * 1.573f, 13.996f, j * 1.564f, .763f, .009f, .765f,
                 ((i + j) & 1) ? 0x694753 : 0x634153);
    }
    for (int s = -1; s <= 1; s += 2) {
        float x = 5.598f * s;
        box3(x, 14.019f, 0, .088f, .128f, 4.21f, BRONZE_CAST);
        box3(0, 14.016f, s * 4.046f, 5.61f, .118f, .108f, BRONZE_CAST);
        box3(x + s * .463f, 13.998f, 0, .27f, .035f, 4.198f, 0xe45734);
        for (int i = -4; i <= 4; i++) {
            box3(x + s * .458f, 14.146f, i * .986f, .511f, .066f, .071f, FIRE_IRON);
            box3(x + s * .433f, 14.049f, i * .986f, .079f, .011f, .448f, HONEYED);
        }
    }
    V plate = here(0, -2.35f);
    Color c = r->steam ? 0x705964 : ramCooling(r) ? 0x42e6df : 0x4679cc;
    taper(0, 14.024f, -2.35f, 1.11f, 1.11f, .014f, 16, c);
    for (int i = -2; i <= 2; i++)
        box3(0, 14.052f, -2.35f + .32f * i, i * i == 4 ? .627f : .87f, .018f, .062f,
             r->steam ? FIRE_IRON : BOTTLE_BLUE);
    circle((V){plate.x, 14.083f, plate.z}, 1.121f, .113f, 0, r->steam ? BRONZE_CAST : FROTH);
    if (r->steam) {
        for (int j = 0; j < 4; j++) {
            float q = ((r->age + 15 * j) % 60) / 60.f;
            ball((V){(j - 1.5f) * .337f, 14.12f + q * .89f, -2.35f + q * .31f}, .141f * (1.32f - q),
                 CHALK_ASH);
        }
    }
}
static void castArm(const Triphammer *r, int side) {
    float q = 1.f - r->tick / (float)r->length;
    bool active = (r->beat % 2 ? 1 : -1) == side;
    float reach = !active                   ? 0
                  : r->stage == RAM_LIFT    ? .54f * q
                  : r->stage == RAM_FALL    ? .54f + .46f * q
                  : r->stage == RAM_REBOUND ? 1 - q
                  : r->stage == RAM_EXPOSED ? 1
                                            : 0;
    V root = {side * 1.246f, 15.149f, 4.977f};
    float x = side * 3.2f + (r->tx - side * 3.2f) * reach;
    float z = 3.868f + (r->tz - 3.868f) * reach;
    float height = !active                ? .321f
                   : r->stage == RAM_LIFT ? .321f + 1.301f * q
                   : r->stage == RAM_FALL ? 1.622f * (1 - q * q)
                                          : .135f;
    V knee = {(root.x + x) * .5f + side * (.77f + .779f * (1 - reach)), 15.028f + height,
              4.66f + (z - 4.66f) * .49f};
    V pin = {x, 14.632f + height, z};
    V hand = add(pin, (V){0, 0, 1}, .473f);
    linkBeam(root, knee, .291f, .234f, 7, 0x895149);
    linkBeam(knee, hand, .177f, .148f, 7, 0xcf8b5b);
    taper(knee.x, knee.y - .271f, knee.z, .367f, .347f, .481f, 9, PIPE_DARK);
    taper(knee.x, knee.y + .211f, knee.z, .222f, .214f, .055f, 7, GILT_WIRE);
    box3(x, pin.y - .315f, z, .534f, .572f, .407f, FIRE_IRON);
    box3(x, pin.y - .597f, z, .589f, .312f, .431f, active ? HOT_EDGE : BRONZE_CAST);
    box3(x, pin.y + .219f, z, .416f, .113f, .351f, BURNT_EDGE);
    box3(x, pin.y + .329f, z, .112f, .093f, .354f, active ? HONEYED : GILT_WIRE);
    if (active && r->stage == RAM_EXPOSED) {
        for (int s = -1; s <= 1; s += 2) {
            // The player can be directly over the pin after a parry.
            // Carry each brass end past the shoulders into a white eye.
            V b = add(pin, (V){s * .44f, .118f, 0}, 1);
            V end = add(b, (V){.558f * s, .141f, 0}, 1);
            linkBeam(b, end, .124f, .147f, 6, HONEYED);
            taper(end.x, end.y - .099f, end.z, .214f, .267f, .259f, 6, CHALK_ASH);
            taper(end.x, end.y + .163f, end.z, .138f, .106f, .021f, 6, FIRE_IRON);
        }
    }
}
static void pressure(const Game *g) {
    const Triphammer *r = &g->furnace.ram;
    V mark = here(r->tx, r->tz);
    mark.y += .103f;
    bool fixed = r->stage == RAM_FALL;
    if (r->stage == RAM_LIFT || fixed) {
        float q = r->tick / (float)r->length;
        // Dotted while following. Solid and crossed when the head commits.
        circle(mark, 1.4f, .139f, fixed ? 0 : 3, fixed ? 0xff7d61 : HONEYED);
        if (fixed) {
            mark.y += .023f;
            circle(mark, .361f + 1.039f * q, .101f, 0, CHALK_ASH);
            for (int j = -1; j <= 1; j += 2)
                linkBeam(add(mark, (V){-.562f, 0, -.562f * j}, 1),
                         add(mark, (V){.562f, 0, .562f * j}, 1), .044f, .054f, 4, CHALK_ASH);
        }
    }
    if (ramLoose(g))
        circle(mark, 1.231f, .156f, 4, HONEYED);
    for (int i = 0; i < 3; i++) {
        float x = (i - 1) * .847f;
        box3(x, 13.916f, 4.983f, .463f, 1.456f, .431f, FIRE_IRON);
        taper(x, 15.363f, 4.983f, .391f, .293f, .511f, 7, i >= r->broken ? GILT_WIRE : BURNT_EDGE);
        box3(x, 15.16f, 4.526f, .087f, .193f, .056f, i >= r->broken ? HONEYED : PIPE_DARK);
    }
    castArm(r, 1);
    castArm(r, -1);
}
void hammerFloor(const Game *g) {
    const Triphammer *r = &g->furnace.ram;
    pit(r);
    pressure(g);
    V pos = here(r->x, r->z);
    pos.y += .071f;
    circle(pos, .428f, .419f, 0, PIPE_DARK);
    if (r->guard || r->vine || r->chill || r->evade)
        circle(add(pos, (V){0, .028f, 0}, 1), .78f, .088f, r->guard ? 0 : 4,
               r->guard  ? HONEYED
               : r->vine ? 0x90df92
                         : FROTH);
    if (r->spark) {
        for (int i = 0; i < 9; i++) {
            float a = i * 2.399f;
            float v = 1.f - r->spark / 18.f;
            V p = {r->tx + (v + .59f) * sinf(a), 14.29f + v * (1 - v) * 3.718f,
                   r->tz + (v + .59f) * cosf(a)};
            linkBeam(p, add(p, (V){sinf(a), .26f, cosf(a)}, .16f), .051f, .019f, 4,
                     i % 2 ? GILT_WIRE : CHALK_ASH);
        }
    }
    traveler(g, pos, r->heading);
}
