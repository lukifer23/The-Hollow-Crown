#include "callroom.h"
#include "dungeon.h"
#include "expression.h"
#include "interface.h"
#include "manners.h"
#include "rig.h"
#include "thicket.h"

// The Dark Bit, everybody who came, and a page with stars on it. The rules are
// in src/game/skyful.c, and the places are in src/game/skyplan.c.
enum {
    NIGHTROCK = 0x3f3768, NIGHTLIT = 0x5a5090, NIGHTDEEP = 0x2b2650, NIGHTFLOOR = 0x39325f, FLOORLIT = 0x433b6e, STARLIT = 0xffe9a0, GOLDLINE = 0xffcf5a, STONEBLUE = 0x7f8fd0, STONEPALE = 0xa9b6ea,
    CLOAKY = 0x7a68c4, CLOAKLIT = 0xa090e4, CLOAKHEM = 0xc0b2f6, WHISPERY = 0x8d7fce, WHISPERLIT = 0xb0a4ea, MOSSNIGHT = 0x4a7a86, SIGNPALE = 0xf4ecd8, INKNIGHT = 0x1c1838, POSTWOOD = 0x8a6a58, LIPS = 0xd8a0b0
};
static const Guest comers[SKY_GUESTS] = {{5, 2, 4, 2, 1, FERRY_COAT}, {1, 5, 5, 0, 2, POST_RIDER}, {0, 5, 1, 2, 3, MOSSCLOAK}, {4, 1, 2, 5, 3, NIGHTCOAT}, {3, 0, 4, 1, 5, SMITH_APRON}};
static bool unseen; // The Shush, this frame

static float speck(int i) {
    float v = sinf(i * 37.719f + 1.3f) * 43758.547f;
    return v - floorf(v);
}
static void block(float x, float y, float z, float wide, float high, float deep, Color c) {
    box3(x, y - high / 2, z, wide / 2, high, deep / 2, c);
}
static void nightRock(float x, float z, float r, float h, int seed) {
    taper(x, 0, z, r * 1.02f, r, h * .38f, 11, shade(NIGHTROCK, .9f + .1f * speck(seed)));
    taper(x, h * .38f, z, r, r * .8f, h * .34f, 11, NIGHTLIT);
    taper(x, h * .72f, z, r * .8f, r * .26f, h * .28f, 11, 0x7a6ebc);
    int first = nv;
    for (int k = 0; k < 7; k++) { // Bits of old light, stuck to it
        float a = k * 2.39996f + seed, y = h * (.14f + .6f * speck(k + 9 * seed)), at = y < h * .38f ? r * 1.01f : r * (1 - .18f * (y / h - .38f) / .34f);
        ball((V){x + at * sinf(a), y, z + at * cosf(a)}, .035f + .03f * speck(k + seed), k % 3 ? STARLIT : 0xc9d6ff);
    }
    aglow(first);
}
void darkRoom(void) {
    const float w = DARK_WIDE + 3, d = DARK_DEEP + 3;
    for (int j = 0; j < 12; j++)
        for (int i = 0; i < 8; i++) {
            float x = -w + 2 * w * i / 8, x1 = -w + 2 * w * (i + 1) / 8, z = -d + 2 * d * j / 12, z1 = -d + 2 * d * (j + 1) / 12;
            quad((V){x, 0, z}, (V){x1, 0, z}, (V){x1, 0, z1}, (V){x, 0, z1}, shade((i + j) % 2 ? NIGHTFLOOR : FLOORLIT, .92f + .16f * speck(i + 8 * j)));
        }
    int first = nv;
    for (int k = 0; k < 60; k++) { // Somebody's spilled some
        float x = (speck(k) * 2 - 1) * (DARK_WIDE - 1), z = (speck(k + 80) * 2 - 1) * (DARK_DEEP - 1), r = .04f + .05f * speck(k + 40);
        taper(x, .012f, z, r, r * .4f, .02f, 5, k % 3 ? 0x9d90d8 : STARLIT);
    }
    aglow(first);
    for (int k = 0; k < 44; k++) { // All round the edge, a bit too close together to get through
        float u = k / 44.f * (4 * DARK_WIDE + 4 * DARK_DEEP), x, z;
        if (u < 2 * DARK_WIDE)
            x = -DARK_WIDE + u, z = -DARK_DEEP - .9f;
        else if ((u -= 2 * DARK_WIDE) < 2 * DARK_DEEP)
            x = DARK_WIDE + .9f, z = -DARK_DEEP + u;
        else if ((u -= 2 * DARK_DEEP) < 2 * DARK_WIDE)
            x = DARK_WIDE - u, z = DARK_DEEP + .9f;
        else
            x = -DARK_WIDE - .9f, z = DARK_DEEP - (u - 2 * DARK_WIDE);
        if (z < -DARK_DEEP && fabsf(x) < 1.6f)
            continue; // The way out
        float r = 1.3f + .5f * speck(k + 3), h = 1.4f + 1.6f * speck(k + 21);
        taper(x, 0, z, r, r * .84f, h * .6f, 8, shade(NIGHTDEEP, .9f + .3f * speck(k))), taper(x, h * .6f, z, r * .84f, r * .2f, h * .4f, 8, shade(NIGHTROCK, .9f + .2f * speck(k)));
    }
    for (int i = 0; i < DARK_ROCKS; i++)
        nightRock(darkRocks[i].x, darkRocks[i].z, darkRocks[i].r, darkRocks[i].h, i + 1);
    for (int k = 0; k < 18; k++) { // Night moss, and small round flowers that only bother in the dark
        float a = speck(k + 200) * 2 * PI, x = (k % 2 ? 1 : -1) * (4 + 7.6f * speck(k + 220)), z = -18 + 37 * speck(k + 240);
        if (darkSolid(x, z, .5f, 0))
            continue;
        for (int j = 0; j < 4; j++) {
            float b = a + j * 1.7f, r = .12f + .2f * speck(k + j * 7);
            limb((V){x + r * sinf(b), 0, z + r * cosf(b)}, (V){x + 1.4f * r * sinf(b), .2f + .14f * speck(j + k), z + 1.4f * r * cosf(b)}, .022f, .014f, 4, MOSSNIGHT);
        }
        int glow = nv;
        for (int j = 0; j < 4; j++) {
            float b = a + j * 1.7f, r = .12f + .2f * speck(k + j * 7);
            ball((V){x + 1.4f * r * sinf(b), .22f + .14f * speck(j + k), z + 1.4f * r * cosf(b)}, .055f, k % 3 ? 0xc9b8ff : 0x9fe8e0);
        }
        aglow(glow);
    }
    for (int s = -1; s <= 1; s += 2) { // Two posts, and a lot of light on the other side of them
        limb((V){1.3f * s, 0, -DARK_DEEP + .3f}, (V){1.1f * s, 2.7f, -DARK_DEEP + .2f}, .24f, .16f, 7, NIGHTLIT);
        for (int k = 0; k < 3; k++)
            limb((V){(3.4f + 3 * k) * s, .02f, DARK_LINE + .3f * sinf(k * 2.f)}, (V){(5.6f + 3 * k) * s, .02f, DARK_LINE - .2f * sinf(k * 2.f)}, .3f, .24f, 6, k % 2 ? NIGHTROCK : NIGHTLIT);
    }
    first = nv;
    block(0, .03f, DARK_LINE, 7, .05f, .18f, GOLDLINE);
    quad((V){-1, .05f, -DARK_DEEP + .1f}, (V){1, .05f, -DARK_DEEP + .1f}, (V){1, 2.5f, -DARK_DEEP - .1f}, (V){-1, 2.5f, -DARK_DEEP - .1f}, 0xffe6ae);
    quad((V){-1, 2.5f, -DARK_DEEP - .1f}, (V){1, 2.5f, -DARK_DEEP - .1f}, (V){1, .05f, -DARK_DEEP + .1f}, (V){-1, .05f, -DARK_DEEP + .1f}, 0xffe6ae);
    aglow(first);
    limb((V){-3, 0, 3.9f}, (V){-3, 1.5f, 3.9f}, .06f, .05f, 6, POSTWOOD); // The sign. SHHH
    block(-3, 1.45f, 3.88f, 1.25f, .72f, .08f, SIGNPALE);
    for (int k = 0; k < 3; k++)
        block(-3.3f + .3f * k, 1.6f, 3.82f, .2f, .13f, .03f, 0xb03a5a);
    block(-3, 1.33f, 3.82f, .8f, .05f, .03f, INKNIGHT);
    for (int i = 0; i < STAR_STONES; i++) {
        const DarkRock *k = starStones + i;
        taper(k->x, 0, k->z, k->r, k->r * .72f, .3f, 9, STONEBLUE), taper(k->x, .3f, k->z, k->r * .5f, k->r * .44f, k->h - .55f, 9, STONEPALE), taper(k->x, k->h - .25f, k->z, k->r * .5f, k->r * .84f, .25f, 9, STONEBLUE);
    }
    taper(4.4f, 0, 19.4f, .4f, .46f, .5f, 12, 0x86a8c8), taper(4.4f, .5f, 19.4f, .46f, .36f, .16f, 12, 0x9fc0dc); // A jar
}

// Somebody very tall, who'd love to tell you
static void theShush(V pos, float face, float calm, bool eyes, float tell, bool hurt, float t) {
    Stand q = {{pos.x, pos.y + .06f + .05f * sinf(t * 1.7f), pos.z}, sinf(face), cosf(face), 1 - .22f * calm, 1};
    const Color cloak = hurt ? 0xffffff : CLOAKY, lit = hurt ? 0xffffff : CLOAKLIT; // It only comes out when there's a light on
    if (!eyes) {
        part(&q, (V){0, .02f, 0}, (V){0, 1.1f, 0}, 1.02f, .8f, 14, cloak);
        part(&q, (V){0, 1.1f, 0}, (V){0, 2.1f, .04f}, .8f, .66f, 14, cloak);
        part(&q, (V){0, 2.1f, .04f}, (V){0, 2.75f, .02f}, .66f, .24f, 14, lit);
        part(&q, (V){0, 2.72f, 0}, (V){.1f + .06f * sinf(t * 2), 3.2f, -.3f}, .25f, .05f, 9, lit);
        for (int k = 0; k < 11; k++) { // The hem never quite makes up its mind
            float a = k * 2 * PI / 11, r = 1 + .06f * sinf(t * 2.4f + k * 1.9f);
            part(&q, (V){.95f * sinf(a), .3f, .95f * cosf(a)}, (V){1.12f * r * sinf(a + .1f), .03f, 1.12f * r * cosf(a + .1f)}, .2f, .05f, 5, CLOAKHEM);
        }
        int first = nv;
        for (int k = 0; k < 12; k++) {
            float a = k * 2.39996f, y = .4f + 1.7f * speck(k + 5), r = .99f - .17f * y;
            part(&q, (V){r * sinf(a), y, r * cosf(a)}, (V){(r + .03f) * sinf(a), y + .01f, (r + .03f) * cosf(a)}, .035f, .02f, 5, STARLIT);
        }
        aglow(first);
        float up = calm > .5f ? .25f + .22f * sinf(t * 5) : 0;
        for (int s = -1; s <= 1; s += 2) { // One finger up. Or, these days, both arms
            V elbow = {.86f * s, 1.2f + .3f * calm, .35f}, hand = calm > .5f ? (V){1.15f * s, 1.9f + up * s, .4f} : s > 0 ? (V){.12f, 1.72f, .86f} : (V){-.62f, .95f, .72f};
            part(&q, (V){.6f * s, 1.75f, .05f}, elbow, .22f, .18f, 8, lit), part(&q, elbow, hand, .18f, .12f, 8, lit);
            if (s > 0 && calm <= .5f)
                part(&q, hand, (V){.04f, 2, .8f}, .075f, .05f, 7, WHISPERLIT);
        }
        float wide = calm > .5f || tell > 0 ? .1f + .07f * fabsf(sinf(t * 9)) : .05f;
        part(&q, (V){0, 1.86f, .62f}, (V){0, 1.86f, .73f}, .16f, wide, 9, LIPS);
    }
    int first = nv;
    // These eyes are the whole silhouette in the dark. Hold them open
    // throughout the warning and widen them just before the strike.
    float blink = eyes && tell > 0 ? 1 + .25f * tell : fmodf(t, 3.7f) < .14f ? .25f : 1;
    for (int s = -1; s <= 1; s += 2)
        part(&q, (V){.27f * s, 2.26f, .46f}, (V){.27f * s, 2.26f, .66f}, .21f * blink, .19f * blink, 11, eyes ? 0xfff0b8 : 0xffffff);
    aglow(first);
    for (int s = -1; s <= 1; s += 2) {
        part(&q, (V){.25f * s, 2.24f, .66f}, (V){.25f * s, 2.24f, .7f}, .1f * blink, .09f * blink, 9, INKNIGHT);
        if (!eyes)
            part(&q, (V){.12f * s, 2.52f, .56f}, (V){.44f * s, 2.52f + .1f * calm, .44f}, .035f, .02f, 5, INKNIGHT);
    }
}
void hushBody(const Enemy *e, int kind, V pos, float t) {
    float u = e->fading ? 1 - e->fading / (float)STILL_TICKS : 0, face = e->yaw;
    if (kind == PSST) {
        if (e->fading == 1)
            return;
        float hop = .05f * fabsf(sinf(e->walk * 2 + t * 3)), size = fminf(1, 2.2f * (1 - u)), w = windUp(e);
        Stand q = {{pos.x, pos.y + hop + .5f * u, pos.z}, sinf(face), cosf(face), size, 1};
        Color c = e->flash ? 0xffffff : e->chill ? ICEBLUE : WHISPERY;
        part(&q, (V){0, .02f, 0}, (V){0, .4f, 0}, .3f, .24f, 11, c);
        part(&q, (V){0, .4f, 0}, (V){0, .74f, 0}, .24f, .16f, 11, WHISPERLIT);
        part(&q, (V){0, .74f, 0}, (V){.05f, .92f, -.12f}, .16f, .03f, 9, WHISPERLIT);
        for (int k = 0; k < 7; k++) {
            float a = k * 2 * PI / 7;
            part(&q, (V){.26f * sinf(a), .12f, .26f * cosf(a)}, (V){.38f * sinf(a + .1f), .02f, .38f * cosf(a + .1f)}, .09f, .02f, 5, c);
        }
        for (int s = -1; s <= 1; s += 2) {
            part(&q, (V){.08f * s, .56f, .15f}, (V){.08f * s, .56f, .23f}, .07f, .065f, 8, 0xffffff);
            part(&q, (V){.09f * s, .56f, .23f}, (V){.09f * s, .56f, .25f}, .034f, .03f, 6, INKNIGHT);
        }
        part(&q, (V){0, .43f, .2f}, (V){0, .43f, .25f}, .04f + .03f * w, .035f + .03f * w, 7, INKNIGHT);
        part(&q, (V){.24f, .36f, .06f}, (V){.13f, .48f, .27f}, .06f, .045f, 6, c); // A hand, so that nobody else hears
        return;
    }
    const Encounter *home = encounters + SHUSH_FOE;
    if (u > 0) {
        u = u * u * (3 - 2 * u);
        pos.x += (home->x - pos.x) * u, pos.z += (home->z - pos.z) * u;
        face += remainderf(PI - face, 2 * PI) * u;
    }
    theShush(pos, face, u, unseen && !e->fading, e->wind ? fmaxf(.01f, windUp(e)) : 0, e->flash, t);
}
static float towardYou(const Game *g, float x, float z) {
    const bool talk = g->page == TALK;
    return atan2f((talk ? eye.x : g->p.x) - x, (talk ? eye.z : g->p.z) - z);
}
void darkScene(const Game *g) {
    const Save *p = &g->p;
    const SkyTrip *s = &g->skyful;
    const float t = g->poseTime * DT;
    unseen = !s->seen;
    glowPool(DARK_BIT, 0, -19.4f, 4.4f, 150, 0xffe0a0);
    if (s->hiding)
        for (int i = 0; i < SEEKERS; i++) {
            float x, z, face;
            seekerAt(g, i, &x, &z, &face);
            const bool pleased = s->foundBy == i + 1 && s->grace > 20;
            V at = {x, 1.05f + .12f * fabsf(sinf(t * 3 + i)) + (pleased ? .5f * fabsf(sinf(t * 7)) : 0), z};
            fifthStar(at, .44f, pleased ? towardYou(g, x, z) : face, .16f * sinf(t * 3 + i), pleased, t + i);
            static const float ahead[] = {.4f, 2.1f, 4.1f}, round[] = {1.1f, 1.6f, 2.1f};
            for (int k = 0; k < 3; k++) // As far as it can see, and no farther
                glowPool(DARK_BIT, x + ahead[k] * sinf(face), z + ahead[k] * cosf(face), round[k], (s->grace ? 60 : 150) - 24 * k, i == SEEKERS - 1 ? 0xffb870 : 0xffe9a0);
            contact(DARK_BIT, x, z, .4f, .4f, 90);
        }
    else {
        for (int i = -1; i <= 1; i++) { // Waiting to be asked
            V at = {1.1f * i, .82f + .14f * fabsf(sinf(t * 2.6f + i)), -11.4f + .3f * (i == 0)};
            fifthStar(at, .4f, towardYou(g, at.x, at.z), .15f * sinf(t * 2.6f + i), i == 0 ? 0 : 1, t + i);
        }
        glowPool(DARK_BIT, 0, -11.3f, 3, 140, 0xffe9a0);
    }
    for (int i = 0; i < STAR_STONES; i++) {
        const DarkRock *k = starStones + i;
        const bool lit = shushSettled(p) || (s->seen && s->stone == i);
        const float glint = lit ? 1 : s->rest[i] ? 0 : s->warm && s->stone == i ? .35f + .6f * s->warm / STONE_WARM : .35f + .15f * sinf(t * 2 + i * 2);
        int first = nv;
        ball((V){k->x, k->h + .16f, k->z}, .24f + .05f * glint, s->rest[i] && !lit ? 0x6a74a8 : 0xfff0b8);
        if (glint > 0)
            aglow(first), glowPool(DARK_BIT, k->x, k->z, lit ? 7 : 1.2f + 3.4f * glint, lit ? 190 : 60 + 90 * glint, 0xffe9b0);
    }
    if (p->skyful & JAR_FOUND)
        taper(5.2f, .01f, 19.2f, .36f, .36f, .07f, 12, 0xd9785a);
    else
        taper(4.4f, .66f, 19.4f, .4f, .4f, .1f, 12, 0xd9785a), glowPool(DARK_BIT, 4.4f, 19.4f, 1.6f, 100, 0xffd98a);
    if (shushSettled(p) && !g->enemy[SHUSH_FOE].fading) {
        const Encounter *h = encounters + SHUSH_FOE;
        theShush((V){h->x, 0, h->z}, PI, 1, false, g->page == TALK && g->dialog == SHUSH_FRIEND, false, t);
        contact(DARK_BIT, h->x, h->z, .9f, .9f, 120);
        stats.actors++;
    }
    int first = nv;
    for (int k = 0; k < 20; k++) {
        float v = fmodf(speck(k) + t * (.02f + .02f * speck(k + 60)), 1);
        ball((V){p->x - 9 + 18 * speck(k + 20) + .3f * sinf(t * .6f + k), .2f + 5 * v, p->z - 5 + 16 * speck(k + 40)}, .022f, k % 3 ? 0xcfc8ff : 0xfff0c0);
    }
    aglow(first);
}
// On Nought's island. Whoever's been asked is already here. They came straight away.
void skyCrowd(const Game *g, float t) {
    const Save *p = &g->p;
    const SkyTrip *s = &g->skyful;
    if (!(p->skyful & ALL_INVITED))
        return;
    for (int i = 0; i < SKY_GUESTS; i++) {
        if (!(p->skyful & INVITED << i) || !inView(skySeats[i][0], skySeats[i][1], 1.5f))
            continue;
        const float x = skySeats[i][0], z = skySeats[i][1], hop = s->rising ? .34f * fabsf(sinf(t * 6 + i)) : s->count > i + 2 && s->count < i + 5 ? .2f * fabsf(sinf(t * 7)) : 0;
        figure(g, comers[i], (V){x, hop, z}, atan2f(isleRocks[7].x - x, isleRocks[7].z - z), 3, 221 + i);
        contact(STARLESS, x, z, .42f, .42f, 120);
    }
    if (p->skyful & INVITED) { // Rumble. It's come as it is
        float y = 2.7f + .1f * sinf(t), x = skySeats[0][0] - .7f, z = skySeats[0][1] - .5f;
        for (int k = 0; k < 6; k++)
            ball((V){x + .34f * sinf(k * 1.05f), y + .1f * (k % 2), z + .24f * cosf(k * 1.05f)}, .24f + .05f * (k % 3), k % 2 ? 0x8f96b8 : 0xa8afcc);
    }
    if ((p->skyful & HID_WELL) && !s->rising) { // Back on its stool. It asked to start
        V at = {isleRocks[7].x, 1.02f + .05f * fabsf(sinf(t * 2.6f)), isleRocks[7].z};
        fifthStar(at, .46f, towardYou(g, at.x, at.z), .12f * sinf(t * 2.6f), 1, t);
        glowPool(STARLESS, at.x, at.z, 3.4f, 150, 0xffe9a0);
    }
    if (s->rising) { // Out they come, from under absolutely everything
        const float u = 1 - s->rising / (float)RISING_TICKS;
        int first = nv;
        for (int k = 0; k < 60; k++) {
            float late = .5f * speck(k), v = clamp((u - late) * 2.2f, 0, 1), a = k * 2.39996f, r = 2 + 11 * speck(k + 90);
            if (v > 0 && v < 1)
                ball((V){r * sinf(a), -1 + 26 * v * v, 2.6f + r * cosf(a)}, .09f + .07f * speck(k + 30), k % 4 ? STARLIT : 0xffffff);
        }
        aglow(first);
    }
}
bool skyfulCamera(const Game *g) {
    if (g->page != TALK)
        return false;
    if (g->p.area == STARLESS && g->dialog == COUNT_STOOL) { // Everybody, and all of that behind them
        eye = (V){.7f, 1.5f, -5.4f};
        yaw = -.02f;
        pitch = -.2f;
        return true;
    }
    if (g->p.area != DARK_BIT || g->dialog != SHUSH_FRIEND)
        return false;
    const Encounter *h = encounters + SHUSH_FOE;
    float a = atan2f(h->x - g->p.x, h->z - g->p.z) + .4f;
    eye = (V){h->x - 4.4f * sinf(a), 2.2f, h->z - 4.4f * cosf(a)};
    yaw = a;
    pitch = .24f;
    return true;
}

// ---- Stars that aren't there, on a sky that is
static void twinkle(int x, int y, int r) {
    for (int k = 0; k < 3; k++) {
        int arm = r * (3 - k) / 3 + 1, w = k + 1;
        rect(x - arm, y - w / 2, 2 * arm + 1, w, 0xfff0b4, 110 + 60 * k);
        rect(x - w / 2, y - arm, w, 2 * arm + 1, 0xfff0b4, 110 + 60 * k);
    }
    rect(x - 1, y - 1, 3, 3, 0xffffff, 255);
}
static void thread(float x, float y, float x1, float y1, int alpha) { // Dot to dot
    const int n = (int)(dist(x1 - x, y1 - y) / 4) + 1;
    for (int i = 0; i <= n; i++)
        rect(x + (x1 - x) * i / n, y + (y1 - y) * i / n, 2, 2, 0xcfe0ff, alpha);
}
void usInTheSky(const Save *p, float u, float v, float scale, float t) {
    int at[US_STARS], name;
    float x[US_STARS], y[US_STARS];
    unpackUs(p, at, &name);
    for (int i = 0; i < US_STARS; i++)
        x[i] = 320 + u + (at[i] % US_WIDE - (US_WIDE - 1) / 2.f) * 15 * scale, y[i] = v + (at[i] / US_WIDE - (US_DEEP - 1) / 2.f) * 15 * scale;
    for (int i = 0; i + 1 < US_STARS; i++)
        thread(x[i], y[i], x[i + 1], y[i + 1], 120);
    for (int i = 0; i < US_STARS; i++)
        twinkle(x[i], y[i], (int)((i ? 5 : 7) * scale * (.75f + .25f * sinf(t * (1.6f + .3f * i) + i * 2))) + 1);
}
void starPage(const Game *g) {
    const SkyTrip *s = &g->skyful;
    const float t = g->poseTime * DT;
    enum { LEFT_EDGE = 86, TOP_EDGE = 92, STEP = 52, DOWN_STEP = 46 };
#define SX(c) (LEFT_EDGE + STEP * ((c) % US_WIDE))
#define SY(c) (TOP_EDGE + DOWN_STEP * ((c) / US_WIDE))
    panel(24, 18, 592, 444);
    label(-320, 32, 1, GOLD, s->placed == US_STARS ? "What's it called?" : "Join up the nine");
    rect(44, 66, 552, 298, 0x171438, 255);
    for (int k = 0; k < 90; k++)
        rect(48 + 540 * speck(k + 300), 70 + 288 * speck(k + 400), 1 + k % 2, 1 + k % 2, 0x9fb0e0, 120);
    for (int c = 0; c < US_WIDE * US_DEEP; c++)
        rect(SX(c) - 1, SY(c) - 1, 3, 3, 0x5a5f98, 255);
    for (int i = 0; i + 1 < s->placed; i++)
        thread(SX(s->at[i]), SY(s->at[i]), SX(s->at[i + 1]), SY(s->at[i + 1]), 220);
    if (s->placed && s->placed < US_STARS)
        thread(SX(s->at[s->placed - 1]), SY(s->at[s->placed - 1]), SX(s->cell), SY(s->cell), 90);
    for (int i = 0; i < s->placed; i++)
        twinkle(SX(s->at[i]), SY(s->at[i]), 11 + (int)(2 * sinf(t * 2 + i)));
    if (s->placed < US_STARS) { // Where the next one goes
        const int x = SX(s->cell), y = SY(s->cell), r = 17 + (int)(2 * sinf(t * 5));
        for (int k = -1; k <= 1; k += 2)
            rect(x - r, y + k * r - 1, 9, 3, GOLD, 255), rect(x + r - 8, y + k * r - 1, 9, 3, GOLD, 255), rect(x + k * r - 1, y - r, 3, 9, GOLD, 255), rect(x + k * r - 1, y + r - 8, 3, 9, GOLD, 255);
        label(-320, 378, 1, CREAM, US_STARS - s->placed == 1 ? "One more" : "%d to go", US_STARS - s->placed);
        label(-320, 420, 0, MUTED, "A  Put it here     B  %s     X  Surprise me", s->placed ? "Take one back" : "Not now");
    } else {
        label(-320, 376, 1, CREAM, "%s", usNames[s->name]);
        label(-320, 420, 0, MUTED, "Up / Down  Another name     A  That's it     B  Go back");
    }
#undef SX
#undef SY
}
