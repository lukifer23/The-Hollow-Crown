#include "rig.h"

enum { TAR = 0x4a2c34, VERDIGRIS = 0x238383, OXIDE = 0x114e5a, BRASS_RIM = 0xffb23a };
static void lightGlass(V base, float r, bool lit, bool detail) {
    float x = base.x, y = base.y, z = base.z;
    taper(x, y, z, r * .68f, r, .29f * r, 6, BRASS_RIM);
    taper(x, y + .28f * r, z, r * .84f, r * .85f, 1.29f * r, 6, lit ? 0xffec75 : 0x45849a);
    taper(x, y + 1.54f * r, z, r * 1.05f, r * .67f, .21f * r, 6, BRASS_RIM);
    taper(x, y + 1.75f * r, z, r * 1.18f, r * .58f, .441f * r, 6, VERDIGRIS);
    if (detail)
        for (int i = 0; i < 6; i++) {
            float a = 2 * PI * i / 6;
            taper(x + cosf(a) * r * .82f, y + .26f * r, z + sinf(a) * r * .82f, .068f * r, .09f * r,
                  1.3f * r, 4, OXIDE);
        }
}

// The small bell hangs below the light. The bird's perch is the copper lip.
void saltLantern(const Game *g, int id, V foot) {
    int lamp = id - SALT_ROOST;
    bool lighting = g->tern.leg + 1 == lamp && g->tern.call >= 38;
    bool lit = g->p.lamps >= lamp + TERN_SENT || lighting;
    float x = foot.x, y = foot.y, z = foot.z;
    float d = dist(x - eye.x, z - eye.z);
    if (d < 1.7f || (blocksView(g, (V){x, y + 2, z}, .24f) &&
                     !(g->page == TALK && g->dialog == id) && !g->tern.call))
        return;
    bool detail = d < 17;
    taper(x, y - .29f, z, .274f, .173f, .671f, 6, OXIDE);
    taper(x, y + .364f, z, .12f, .094f, 1.201f, 6, TAR);
    taper(x, y + .352f, z, .192f, .173f, .1f, 6, BRASS_RIM);
    lightGlass((V){x, y + 1.258f, z}, .274f, lit, detail);
    taper(x, y + 1.814f, z, .219f, .324f, .113f, 7, 0x925126);
    taper(x, y + 1.89f, z, .321f, .319f, .04f, 7, BRASS_RIM);
    if (detail) {
        float ring =
            lamp == g->tern.leg + 1 && g->tern.call ? .091f * sinf(g->tern.call * .32f) : 0;
        // Face the chime towards the lane.
        float s = lamp == 3 ? 1 : -1;
        limb((V){x, y + 1.17f, z}, (V){x + s * .53f, y + 1.17f, z}, .054f, .068f, 5, OXIDE);
        float bell = x + s * .432f;
        limb((V){bell, y + 1.17f, z}, (V){bell + ring, y + .94f, z}, .028f, .033f, 4, 0xbb5731);
        taper(bell + ring, y + .84f, z, .124f, .062f, .173f, 6, BRASS_RIM);
        taper(bell + ring, y + .828f, z, .136f, .134f, .044f, 6, 0xffefaa);
        taper(bell + ring * 1.28f, y + .782f, z, .049f, .049f, .073f, 5, TAR);
        for (int k = 0; k < lamp; k++)
            taper(x, y + .53f + k * .091f, z, .134f, .132f, .049f, 6, 0xfff3ba);
    }
    if (lit) {
        if (lighting) {
            float u = (g->tern.call - 38) / 53.f;
            for (int n = 0; n < 16; n++) {
                float a = n * 2.4f;
                float r = .21f + u * (.69f + (n % 3) * .23f);
                float size = (1 - u) * .101f;
                float h = y + 1.47f + u * (2 + (n % 5) * .37f) - 1.48f * u * u;
                taper(x + r * cosf(a), h, z + r * sinf(a), size, .001f, size * 2, 4,
                      n % 2 ? 0xffdd58 : 0xfff7b9);
            }
        }
        // Wind blows the sparks up past the copper lip.
        for (int i = 0; i < 7; i++) {
            float phase = i * 2.47f + g->tick * .012f;
            float high = fmodf(i * .31f + g->tick * .007f, 1.18f);
            taper(x + .41f * cosf(phase), y + 1.2f + high, z + .41f * sinf(phase),
                  .041f * (1 - high * .6f), 0, .093f, 3, 0xffeb66);
        }
    }
}

void ternFlight(const Game *g) {
    const FlightPath *f = &g->tern;
    float x = f->at.x, z = f->at.z;
    if (dist(x - eye.x, z - eye.z) > 48 || !inView(x, z, 1.24f))
        return;
    float y = ground(x, z) + f->height;
    if (!f->call && g->page == PLAY && blocksView(g, (V){x, y + .68f, z}, .326f))
        return;
    fireTern((V){x, y, z}, f, g->poseTime * DT);
    if (f->spread > .2f) {
        for (int k = 1; k <= 7; k++) {
            float d = k * .213f;
            float spark = y + .341f + .071f * sinf(f->beat + k) - d * .166f;
            taper(x - d * sinf(f->yaw), spark, z - d * cosf(f->yaw), .058f - k * .005f, 0, .095f, 4,
                  k % 2 ? 0xffeb71 : 0xff8133);
        }
    }
    stats.actors++;
}

void loftGift(V base, float t) {
    lightGlass(base, .201f, true, true);
    float x = base.x, y = base.y + .21f, z = base.z - .171f;
    for (int i = -1; i <= 1; i += 2)
        tri((V){x, y - .048f, z}, (V){x + .129f * i, y + .053f + .026f * sinf(t * 1.54f), z},
            (V){x + .026f * i, y + .003f, z}, OXIDE);
    taper(x, base.y + .421f, base.z, .081f, .024f, .11f, 6, BRASS_RIM);
}
