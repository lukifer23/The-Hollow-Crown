#include "rig.h"
#include "memories.h"
#include "conversations.h"

enum {
    COPPER = 0xcb6632,
    HONEY = 0xffb348,
    BRASS = 0xffda72,
    PORT = 0x843843,
    BLUE = 0x267e96,
    DARK = 0x422735
};

void brassGift(V at, float s, int stamp) {
    float x = at.x, y = at.y, z = at.z;
    if (stamp == TABLE_DUCK) {
        // One nail, hammered into a little swimming bird.
        limb((V){x - .393f * s, y + .328f * s, z}, (V){x + .24f * s, y + .224f * s, z}, s * .061f,
             s * .26f, 8, HONEY);
        limb((V){x + .19f * s, y + .19f * s, z}, (V){x + .248f * s, y + .545f * s, z}, s * .171f,
             s * .122f, 7, HONEY);
        taper(x + .281f * s, y + .442f * s, z, .17f * s, .212f * s, .159f * s, 8, BRASS);
        taper(x + .281f * s, y + .6f * s, z, .212f * s, .092f * s, .117f * s, 8, HONEY);
        box3(x + .504f * s, y + .464f * s, z, .107f * s, .089f * s, .099f * s, COPPER);
        box3(x + .315f * s, y + .57f * s, z - .204f * s, .032f * s, .062f * s, .021f * s, DARK);
        limb((V){x - .167f * s, y + .245f * s, z - .188f * s},
             (V){x + .122f * s, y + .25f * s, z - .184f * s}, s * .031f, s * .121f, 6, BRASS);
    } else {
        box3(x, y, z, .336f * s, .053f * s, .185f * s, HONEY);
        for (int i = -1; i <= 1; i += 2) {
            box3(x + i * .271f * s, y, z, .049f * s, .627f * s, .107f * s, HONEY);
            limb((V){x + i * .31f * s, y + .583f * s, z}, (V){x, y + .792f * s, z}, s * .079f,
                 s * .073f, 4, BRASS);
        }
        box3(x + .173f * s, y + .055f * s, z - .118f * s, .073f * s, .499f * s, .156f * s, COPPER);
        box3(x + .158f * s, y + .291f * s, z - .276f * s, .033f * s, .068f * s, .031f * s, BRASS);
        taper(x - .064f * s, y + .055f * s, z, .073f * s, .069f * s, .183f * s, 6, PORT);
        taper(x - .064f * s, y + .23f * s, z, .071f * s, .005f * s, .165f * s, 5, 0xfff09b);
    }
}

void innLadle(int stamp) {
    // A hooked peg comes out of the mantel to carry the handle.
    limb((V){1.416f,2.52f,3.249f},(V){1.416f,2.52f,2.484f},.067f,.047f,7,DARK);
    limb((V){1.416f,2.52f,2.484f},(V){1.416f,2.618f,2.498f},.047f,.056f,7,COPPER);
    limb((V){1.416f, 1.5f, 2.527f}, (V){1.416f, 2.576f, 2.527f}, .039f, .052f, 7, HONEY);
    taper(1.416f, 1.324f, 2.409f, .109f, .214f, .222f, 9, COPPER);
    taper(1.416f, 1.534f, 2.409f, .222f, .218f, .041f, 9, BRASS);
    brassGift((V){1.416f, 2.452f, 2.423f}, .287f, stamp);
}
static void porridge(float x, float z, float age, Color bowl) {
    taper(x, 1.032f, z, .105f, .187f, .111f, 9, bowl);
    taper(x, 1.14f, z, .189f, .19f, .014f, 9, 0xffe3a0);
    taper(x, 1.154f, z, .159f, .159f, .007f, 9, 0xe89037);
    for (int i = -1; i <= 1; i++) {
        float f = fmodf(age * .714f + i * .333f + 1, 1.f);
        float w = .017f * (1.f - f);
        taper(x + .043f * i, 1.164f, z - .029f * i, .028f, .019f, .019f, 5, i ? PORT : 0x96c642);
        taper(x + .057f * i + .047f * sinf(age * 2.72f + i), 1.183f + .29f * f, z, w, w * .71f,
              .045f, 4, 0xf1d2b0);
    }
}
void serveBreakfast(const Game *g) {
    const float x = 3.165f;
    float t = g->poseTime * DT;
    // The blue jug goes on the sideboard and the smith pulls up a stool.
    taper(x, 0, 1.372f, .17f, .119f, .55f, 6, DARK);
    taper(x, .511f, 1.372f, .347f, .349f, .11f, 8, 0xc87540);
    for (int i = -1; i <= 1; i += 2) {
        int who = i < 0 ? PIP : INNKEEPER;
        villager(g, who, (V){x + i * 1.119f, 0, .247f}, -i * 2.313f, 2.64f);
        porridge(x + i * .449f, -.032f, t + i * .559f, i < 0 ? BLUE : PORT);
        taper(x + i * .557f, 1.025f, .353f, .068f, .084f, .177f, 7, BLUE);
    }
    villager(g, SMITH, (V){x, 0, 1.372f}, PI, 3.69f);
    stats.actors += 3;
    porridge(x, .637f, t, BLUE);
    porridge(x, -1.41f, t + 2, PORT);
    taper(x - .277f, 1.031f, -.656f, .244f, .256f, .047f, 9, 0xffe5a3);
    for (int i = 0; i < 3; i++)
        taper(x - .327f + .114f * (i & 1), 1.081f, -.664f + (i - 1) * .093f, .128f, .091f, .066f, 6,
              COPPER + i * 0x0d0e01);
    // Hammered bronze cup with a turned lip, as distinct from the food.
    taper(x + .399f, 1.027f, -.626f, .071f, .159f, .058f, 10, COPPER);
    taper(x + .399f, 1.085f, -.626f, .159f, .192f, .052f, 10, HONEY);
    taper(x + .399f, 1.137f, -.626f, .2f, .202f, .023f, 10, BRASS);
    taper(x + .399f, 1.16f, -.626f, .17f, .17f, .004f, 10, 0x803926);
    taper(x + .399f, 1.165f, -.614f, .116f, .116f, .004f, 10, COPPER);
    limb((V){x + .377f, 1.122f, -.521f}, (V){x - .12f, 1.055f, .265f}, .026f, .044f, 7, HONEY);
    int mark = g->p.breakfast ? g->p.breakfast : g->stories.course >= 3 ? g->stories.stamp : 0;
    if (mark)
        brassGift((V){x - .092f, 1.06f, .207f}, .328f, mark);
}
