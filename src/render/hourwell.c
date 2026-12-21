#include "dungeon.h"

// Bell mouths hang above the listening rings. The two suspending ropes
// curl into old dispatch tubes up in the ceiling.
static void chimes(int side) {
    float x = side * 6;
    Color c = side < 0 ? 0x3fa3a5 : 0xc96242;
    for (int j = -1; j <= 1; j += 2) {
        limb((V){x + j * .44f, 7.7f, .5f}, (V){x + j * 1.43f, 12.34f, .5f}, .121f, .105f, 6,
             BRONZE);
        limb((V){x + j * 1.4f, 12.25f, .5f}, (V){x + j * 1.42f, 15.72f, .5f}, .41f, .52f, 7,
             COPPER);
    }
    taper(x, 7, .5f, .74f, .45f, 1.34f, 8, BRONZE);
    taper(x, 6.7f, .5f, 1.09f, .79f, .539f, 10, SUNLIT);
    taper(x, 4.67f, .5f, 1.41f, 1.02f, 2.11f, 12, c);
    taper(x, 4.5f, .5f, 1.54f, 1.53f, .23f, 12, SUNLIT);
    taper(x, 3.93f, .5f, 2, 1.49f, .58f, 12, c);
    taper(x, 3.76f, .5f, 2.06f, 2, .19f, 12, SUNLIT);
    taper(x, 3.73f, .5f, 1.83f, 1.83f, .04f, 12, 0x202241);
    taper(x, 3.31f, .5f, .306f, .231f, .56f, 8, BRONZE);
    taper(x, 3, .5f, .29f, .404f, .37f, 8, SUNLIT);
    plaque(x, 5.63f, -.975f, .621f, BASALT);
    wheel((V){x, 5.63f, -.996f}, .62f, .069f, 20, SUNLIT);
    rune(side < 0 ? RUNE_STAR : RUNE_SUN, (V){x, 5.63f, -1.026f}, .414f, true, PEARL);
    dais(x, .042f, .5f, 1.99f, 1.99f, 22, 0x1c314e);
    dais(x, .051f, .5f, 1.941f, .17f, 22, SUNLIT);
    dais(x, .068f, .5f, 1.74f, .098f, 22, c);
    rune(side < 0 ? RUNE_STAR : RUNE_SUN, (V){x, .096f, .5f}, 1.22f, false, c);
}

static void cup(V mouth, int side, float r, Color c) {
    V shank = {mouth.x - .67f * r, mouth.y + .16f * r, mouth.z - r * side};
    limb(shank, mouth, r * .24f, r * .81f, 12, c);
    limb(mouth, (V){mouth.x + .08f * r, mouth.y - .03f * r, mouth.z + r * side * .15f}, r * .85f,
         r * .92f, 12, PEARL);
    limb(mouth, (V){mouth.x + .13f * r, mouth.y - .04f * r, mouth.z + r * side * .19f}, r * .64f,
         r * .78f, 12, BASALT);
}

void wellRoom(void) {
    skyDoor(WELL_LIFT, true);
    skyDoor(WELL_RETURN, false);
    dais(0, .022f, .5f, 4.33f, .124f, 52, COPPER);
    taper(0, 0, .5f, 2.5f, 2.22f, .23f, 14, SLATE);
    taper(0, .23f, .5f, 2.22f, 2.17f, .64f, 14, 0x204568);
    taper(0, .81f, .5f, 2.23f, 2.35f, .19f, 14, SUNLIT);
    taper(0, .995f, .5f, 2.35f, 2.34f, .08f, 14, 0x734a45);
    dais(0, 1.089f, .5f, 2, 2, 26, 0x125775);
    for (int n = 0; n < 5; n++) {
        float a = n * 2 * PI / 5, x = sinf(a), z = cosf(a);
        for (int i = 0; i < 4; i++) {
            V pt = {x * 2.2f, .51f, .5f + z * 2.2f};
            limb(pt, (V){x * 2.29f, .51f, .5f + z * 2.29f}, .223f, .183f, 6, COPPER);
            a += 2 * PI / 20;
            x = sinf(a);
            z = cosf(a);
        }
        taper(3.2f * x, 8, .5f + 3.2f * z, .23f, .6f, 7, 6, BRONZE);
        taper(3.2f * x, 7, .5f + 3.2f * z, 0, .24f, 1, 6, MOONLIT);
    }
    for (int n = 0; n < 3; n++) {
        taper(0, 8.66f + n * .52f, .5f, 3.71f - .51f * n, 3.69f - .51f * n, .17f, 20,
              n == 1 ? MOONLIT : BRONZE);
        dais(0, 8.63f + n * .52f, .5f, 3.79f - .51f * n, .19f, 20, SUNLIT);
    }
    for (int j = -1; j <= 1; j += 2) {
        chimes(j);
        float x = j * 4, z = 10.3f;
        box3(x, 0, z, .8f, .32f, .607f, SLATE);
        box3(x, .31f, z, .68f, .753f, .56f, BRONZE);
        box3(x, 1.05f, z, .84f, .17f, .63f, COPPER);
        box3(x, 1.22f, z, .71f, .055f, .53f, SUNLIT);
        plaque(x, .72f, z - .59f, .26f, BASALT);
        rune(j == 1 ? RUNE_SUN : RUNE_STAR, (V){x, .72f, z - .624f}, .216f, true, PEARL);
        for (int s = -1; s <= 1; s += 2) {
            box3(x + s * .57f, .27f, z - .5f, .051f, .77f, .073f, SUNLIT);
            taper(x + s * 1.38f, 0, z + 3.7f, .57f, .43f, 10.6f, 8, SLATE);
            taper(x + s * 1.38f, 10.31f, z + 3.7f, .46f, .81f, .49f, 8, COPPER);
            for (int i = 0; i < 4; i++)
                taper(x + s * 1.38f, i * 2.29f + .18f, z + 3.7f, .59f - i * .04f, .605f - i * .04f,
                      .12f, 8, SUNLIT);
        }
        box3(x, 2.39f, z + 4.08f, 1.36f, 6.46f, .17f, 0x183144);
        wheel((V){x, 5.21f, z + 3.8f}, 2.36f, .142f, 36, 0xe8a65f);
        wheel((V){x, 5.21f, z + 3.83f}, 1.99f, .066f, 36, SUNLIT);
        if (j == 1) {
            wheel((V){x - .46f, 5.1f, z + 3.634f}, .9f, .32f, 21, 0xff9d46);
            limb((V){x - .6f, 4.33f, z + 3.5f}, (V){x + 1.13f, 5.5f, z + 3.0f}, .21f, .67f, 12,
                 SUNLIT);
            limb((V){x + 1.04f, 5.4f, z + 3.04f}, (V){x + 1.13f, 5.5f, z + 2.88f}, .51f, .559f, 9,
                 BASALT);
        } else {
            for (int n = 0; n < 5; n++) {
                float f = n * .375f;
                tri((V){x - 1.56f + f * .6f, 5.94f - f, z + 3.54f},
                    (V){x + 1.61f - f * .4f, 6.56f - f * 1.77f, z + 3.53f},
                    (V){x - .34f + f * .49f, 4.46f - f * .43f, z + 3.43f}, n % 2 ? PEARL : MOONLIT);
            }
        }
    }
    // Slotted shutters frame the passage out.
    for (int i = 0; i < 12; i++) {
        float z = (i % 6) * 3.61f - 10.01f, x = (i < 6 ? -1 : 1) * 12.42f;
        if (i == 7)
            continue;
        box3(x, 1.34f, z, .053f, .96f, 1.31f, 0x2f3555);
        for (int j = -1; j <= 1; j += 2)
            box3(x - j * .081f, 1.45f + j * .47f + .327f, z, .116f, .06f, 1.44f, BRONZE);
        for (int j = -2; j <= 2; j++)
            box3(x, 1.58f, z + j * .51f, .13f, .55f, .057f, SUNLIT);
    }
}
void lastBells(const Game *g) {
    float t = g->poseTime * DT;
    unsigned k = g->p.keeper;
    bool heard = k & HEARD_BOTH;
    for (int i = 0; i < 7; i++) {
        float u = fmodf(i / 7.f + t * .31f, 1);
        dais(0, 1.112f + i * .003f, .5f, .144f + u * 1.82f, .033f, 24, i % 2 ? MOONLIT : 0x46bcd7);
        if (heard || g->heron.listen) {
            float a = 2 * PI * u;
            V p = {cosf(a), 1.6f + u * 5.06f, .5f + sinf(a)};
            taper(p.x, p.y, p.z, 0, .071f, .21f, 4, PEARL);
        }
    }
    for (int j = -1; j <= 1; j += 2) {
        float x = j * 6;
        bool found = heard || atMirror(j < 0 ? RELIEF_BELL : SUMMON_BELL, g->p.x, g->p.z) ||
                     (g->shade.set && atMirror(j < 0 ? RELIEF_BELL : SUMMON_BELL, g->shade.foot.x,
                                               g->shade.foot.z));
        Color c = found ? MOONLIT : 0xfad06c;
        for (int i = 0; i < 3; i++) {
            float f = fmodf(i * .33f + t * (found ? .76f : .39f), 1);
            dais(x, 3.43f - f * 3.2f, .5f, 1.89f - f * .5f, .041f, 20, c);
        }
        float slot = j * 4;
        bool pulled = k & (j < 0 ? RAISED_WING : SOUND_HORN);
        V p = {slot, 1.73f, pulled ? 9.86f : 10.63f};
        limb((V){slot, 1.21f, 10.3f}, p, .081f, .09f, 7, BRONZE);
        limb((V){p.x - .41f, p.y, p.z}, (V){p.x + .41f, p.y, p.z}, .115f, .115f, 8,
             heard ? PEARL : SLATE);
        if (heard && (!(k & COURT_SIGNAL) || pulled))
            dais(slot, .057f, 10.3f, 1.43f + .066f * sinf(3 * t), .116f, 19, MOONLIT);
    }
}
bool wellView(const Game *g) {
    switch (g->dialog) {
    case WING_TRACT:
        eye = (V){-5.4f, 2.26f, -14.19f};
        yaw = 0;
        pitch = 1.169f;
        return true;
    case RELIEF_BELL:
    case SUMMON_BELL:
        eye = (V){0, 2.39f, -12.44f};
        yaw = 0;
        pitch = .011f;
        return true;
    case WING_SIGNAL:
    case HORN_SIGNAL:
        eye = (V){g->dialog == WING_SIGNAL ? -4 : 4, 2.11f, 7.14f};
        yaw = 0;
        pitch = -.11f;
        return true;
    default:
        return false;
    }
}

void courtSignal(const Game *g) {
    unsigned k = g->p.keeper;
    const Site s = sites[COURT_LIFT];
    if ((k & LIFT_OPEN) && inView(s.x, s.z, 3.1f) && dist(g->p.x - s.x, g->p.z - s.z) < 49) {
        float y = surface(FIELD, s.x, s.z);
        dais(s.x, y + .04f, s.z, 1.41f, 1.41f, 19, 0x382b56);
        dais(s.x, y + .062f, s.z, 1.39f, .154f, 19, SUNLIT);
        dais(s.x, y + .072f, s.z, 1.21f, .129f, 19, MOONLIT);
        rune(RUNE_STAR, (V){s.x, y + .079f, s.z}, .74f, false, 0x8bfffd);
        for (int j = -1; j <= 1; j += 2)
            for (int i = 0; i < 4; i++) {
                float h = .54f + fmodf(g->poseTime * .012f + i * .49f, 2.15f);
                taper(s.x, y + h, s.z + 1.16f * j, .036f, .019f, .09f, 4, MOONLIT);
            }
    }
    float range = dist(g->p.x - 408, g->p.z + 34);
    if (range > 146 || !inView(408, -34, 16))
        return;
    float h = COURT_Y + 13.61f;
    const float x = 408, z = -34;
    // Folded on the parapet since the last watch. The choices move the
    // signal itself, never the walkable arch or the saved pass coordinates.
    taper(x, h, z, .99f, .79f, 1.39f, 10, BRONZE);
    taper(x, h + 1.39f, z, .84f, .7f, 1.84f, 10, PEARL);
    limb((V){x, h + 3, z}, (V){x - .14f, h + 4.47f, z + .6f}, .324f, .242f, 7, COPPER);
    limb((V){x, h + 4.47f, z + .6f}, (V){x - .42f, h + 4.6f, z + 1.04f}, .38f, .294f, 7, PEARL);
    limb((V){x - .4f, h + 4.6f, z + 1}, (V){x - 1.9f, h + 4, z + 1.87f}, .211f, 0, 7, SUNLIT);
    for (int j = -1; j <= 1; j += 2) {
        bool raised = k & RAISED_WING;
        for (int i = 0; i < 7; i++) {
            float a = raised ? 1.19f - i * .178f : .241f - i * .12f;
            float y = h + 2.57f, z0 = z + j * (.52f + i * .11f);
            float u = raised ? 4.85f + i * .373f : 1.55f + i * .29f;
            V p = {x - .49f, y, z0}, q = {x - .51f, y - .57f, z0},
              v = {x + .18f, y + u * sinf(a), z0 + j * u * cosf(a)};
            V mid = {x - .164f, v.y - .626f, v.z - j * .64f};
            tri(p, mid, v, raised ? PEARL : BRONZE);
            tri(q, mid, p, raised ? 0xffb53e : COPPER);
            tri(p, v, (V){v.x, v.y + .55f, v.z - .46f * j}, raised ? SUNLIT : BRONZE);
        }
        if (k & SOUND_HORN) {
            V neck = {x + 1.17f, h + 2.45f, z + j * 3.37f};
            limb((V){x, h + 1.48f, z}, neck, .39f, .31f, 7, COPPER);
            limb(neck, (V){x + 1.51f, h + 2.38f, z + j * 3.82f}, .37f, .41f, 7, BRONZE);
            cup((V){x + 2.17f, h + 2.21f, z + j * 4.86f}, j, 1.49f, SUNLIT);
        }
    }
}
