#include "rig.h"
enum { ROOT, BODY, HEAD, EAR_L, EAR_R, JAW, BLINK, PAW_L, PAW_R, TAIL, FLAME };
enum {
    RUSSET,
    OCHRE,
    WINE,
    ROSE,
    BISCUIT,
    BOOT,
    PIPING,
    TIE,
    SKY,
    VEST,
    MOSS,
    EMBER,
    LIMON,
    BRIGHT,
    INK
};
#include "wick.h"
#include "manners.h"
static void lampKeeper(const Game *g, V at, float face) {
    bool talking = g->page == TALK && g->dialog == WICK;
    Rig r;
    const Color colors[] = {0xb94c2c, 0xff9740, 0x6e2d36, 0xff9c79, 0xffe7ac,
                            0x452643, 0xffba40, 0x174665, 0x43f6dd, 0x175453,
                            0x63aa57, 0xff872c, 0xffe044, 0xffffec, 0x170f25};
    paintRig(&r, colors, COUNT(colors));
    float t = g->poseTime * DT, f = g->speaking * DT;
    float voice = talking ? clamp((1.53f - f) * 2, 0, 1) : 0;
    float hop = voice * .055f * fabsf(sinf(4.1f * f));
    float x = at.x, y = at.y, z = at.z;
    if (talking)
        face = yaw + PI + .19f;
    Joint *b = r.pose;
    rootJoint(b, (V){x, y + hop, z}, face, 1);
    rotateJoint(b + BODY, b, (V){0, .194f, 0}, .067f * sinf(t * 4.1f), .045f * cosf(t * 3),
                -.095f * voice);
    rotateJoint(b + HEAD, b + BODY, (V){0, .708f, 0}, -.041f + voice * .093f * sinf(10 * f),
                .119f * sinf(t * 2.9f), .091f * sinf(3.9f * t));
    float blink = fmaxf(.054f, clamp(1.05f - fmaxf(0, cosf(1.942f * t) - .985f) * 92, 0, 1));
    b[BLINK] = b[HEAD];
    b[BLINK].pos = addV(b[BLINK].pos, scaleV(b[BLINK].y, .982f * (1 - blink)));
    b[BLINK].y = scaleV(b[BLINK].y, blink);
    rotateJoint(b + JAW, b + HEAD, (V){0, .786f, .171f}, voice * (.19f + .183f * sinf(24 * f)), 0,
                0);
    for (int k = 0; k < 2; k++) {
        int side = k ? 1 : -1;
        float twitch = .14f * sinf(t * 2.71f + k) + .227f * voice * cosf(15 * f);
        rotateJoint(b + EAR_L + k, b + HEAD, (V){side * .247f, 1.12f, 0}, twitch * .5f, 0,
                    side * twitch);
        float wave = voice * (k ? .411f + .5f * sinf(f * 6) : 1.09f + .34f * sinf(15 * f));
        rotateJoint(b + PAW_L + k, b + BODY, (V){.202f * side, .602f, 0},
                    -.14f * sinf(3 * t + k) - wave, 0, side * (.12f + wave * .632f));
    }
    rotateJoint(b + TAIL, b + BODY, (V){0, .29f, -.214f}, .106f * sinf(3.4f * t), -.1f,
                .164f * sinf(4.17f * t));
    rotateJoint(b + FLAME, b + TAIL, (V){-.773f, 1.504f, -.246f}, .134f * sinf(18 * t), 0,
                .349f * sinf(12 * t));
    contact(BLACKROOT, x, z, .64f, .496f, 171);
    drawModel(&r, &wickCoat);
    drawModel(&r, &wickFace);
    stats.actors++;
}
void wickAt(const Game *g, V at, float face) {
    lampKeeper(g, at, face);
}
void wick(const Game *g) {
    const Site *s = sites + WICK;
    if (onStage(g, WICK) || !inView(s->x, s->z, 1.4f) || dist(s->x - eye.x, s->z - eye.z) > 31)
        return;
    float x = s->x, z = s->z;
    lampKeeper(g, (V){x, surface(BLACKROOT, x, z), z}, turnTo(g, WICK, dist(g->p.x - x, g->p.z - z) < 6 ? atan2f(g->p.x - x, g->p.z - z) : -1.8f));
}
