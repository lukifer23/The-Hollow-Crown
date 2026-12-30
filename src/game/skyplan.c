#include "game.h"

// The Dark Bit. It's behind Nought's house, and it's the best place to hide
// there has ever been. Six big rocks this side of the gold line, and three
// stones on the other side that light up when somebody stands by them.
const DarkRock darkRocks[DARK_ROCKS] = {{-5, -9, 1.5f, 2.3f}, {5, -10, 1.5f, 2.1f}, {0, -4.6f, 1.6f, 2.5f}, {-7.6f, -2, 1.3f, 2}, {7.6f, -2.6f, 1.4f, 2.2f}, {-9.6f, -13.6f, 1.1f, 1.7f}};
const DarkRock starStones[STAR_STONES] = {{-6.4f, 9.6f, .75f, 1.3f}, {6.4f, 10.4f, .75f, 1.3f}, {0, 16.4f, .75f, 1.3f}};
const float skySeats[SKY_GUESTS][2] = {{-3.2f, -2}, {-1.6f, -2.9f}, {3.3f, -2}, {5.4f, 1.6f}, {3.3f, 7.2f}};
const char *const usNames[US_NAMES] = {"Us", "The Big Spoon", "The Teapot", "The Wobbly Kite", "The Lost Sock", "The Dragon", "The Good Stick", "The Squashed Bun",
                                       "The Left Boot", "The Rabbit", "The Boat", "The Button", "The Best Hat", "The Sneeze", "The Cat", "The Way Home"};
// Keep the full footprint for feet and for the seekers. A raised camera
// can see past the shoulders of the stones (nightRock in render/skyful.c).
static float shoulder(const DarkRock *k, float height) {
    float u = clamp(height / k->h, 0, 1);
    if (u < .38f)
        return 1.02f * k->r;
    if (u < .72f)
        return k->r * (1 - .2f * (u - .38f) / .34f);
    return k->r * (.8f - .54f * (u - .72f) / .28f);
}
static bool darkBlock(float x, float z, float r, float height, bool lens) {
    if (fabsf(x) > DARK_WIDE - r || fabsf(z) > DARK_DEEP - r)
        return true;
    for (int i = 0; i < DARK_ROCKS; i++) {
        const DarkRock *k = darkRocks + i;
        if (height < k->h && dist(x - k->x, z - k->z) < (lens ? shoulder(k, height) : k->r) + r)
            return true;
    }
    for (int i = 0; i < STAR_STONES; i++)
        if (height < starStones[i].h && dist(x - starStones[i].x, z - starStones[i].z) < starStones[i].r + r)
            return true;
    return false;
}
bool darkSolid(float x, float z, float r, float height) {
    return darkBlock(x, z, r, height, false);
}
bool darkLens(float x, float z, float height) {
    return darkBlock(x, z, .16f, height, true);
}
// Three go round a rock each. The fourth goes round everything, and it takes its time.
void seekerAt(const Game *g, int i, float *x, float *z, float *face) {
    const float t = (HIDE_TICKS - g->skyful.hiding) * DT;
    if (i < SEEKERS - 1) {
        const DarkRock *k = darkRocks + i;
        const float way = i % 2 ? -1 : 1, r = k->r + 1.6f, a = way * t * .62f + 2 * i;
        *x = k->x + r * sinf(a), *z = k->z + r * cosf(a);
        *face = a + way * PI / 2;
        return;
    }
    static const float at[][2] = {{0, -15.4f}, {10.8f, -15.4f}, {10.8f, 2.6f}, {-10.8f, 2.6f}, {-11.6f, -16.6f}, {0, -15.4f}};
    float left = t * 1.75f;
    for (int k = 0; k + 1 < COUNT(at); k++) {
        const float dx = at[k + 1][0] - at[k][0], dz = at[k + 1][1] - at[k][1], d = dist(dx, dz);
        *face = atan2f(dx, dz);
        if (left <= d || k + 2 == COUNT(at)) {
            left = fminf(left, d);
            *x = at[k][0] + dx * left / d, *z = at[k][1] + dz * left / d;
            return;
        }
        left -= d;
    }
}
// Can that one see you? There mustn't be a rock in the way, and it has to be looking.
bool seekerSees(const Game *g, int i) {
    float x, z, face;
    seekerAt(g, i, &x, &z, &face);
    const float dx = g->p.x - x, dz = g->p.z - z, d = dist(dx, dz);
    if (d > 6)
        return false;
    if (d > 1.2f && fabsf(remainderf(atan2f(dx, dz) - face, 2 * PI)) > .75f)
        return false;
    for (int k = 0; k < DARK_ROCKS; k++) {
        const DarkRock *s = darkRocks + k;
        const float u = clamp(((s->x - x) * dx + (s->z - z) * dz) / fmaxf(.01f, d * d), 0, 1);
        if (dist(x + dx * u - s->x, z + dz * u - s->z) < s->r)
            return false;
    }
    return true;
}
// Nine stars and a name, in two words
void unpackUs(const Save *p, int at[US_STARS], int *name) {
    for (int i = 0; i < US_STARS; i++)
        at[i] = p->us[i / 5] >> 6 * (i % 5) & 63;
    *name = p->us[1] >> 24 & 15;
}
void packUs(Save *p, const signed char at[US_STARS], int name) {
    p->us[0] = 0, p->us[1] = (unsigned)name << 24;
    for (int i = 0; i < US_STARS; i++)
        p->us[i / 5] |= (unsigned)at[i] << 6 * (i % 5);
}
