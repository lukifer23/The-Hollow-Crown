#include "game.h"

// The Dark Bit. It's behind Nought's house, and it's the best place to hide
// there has ever been. Six big rocks this side of the gold line, and three
// stones on the other side that light up when somebody stands by them.
const DarkRock darkRocks[DARK_ROCKS] = {{-5, -9, 1.5f, 2.3f}, {5, -10, 1.5f, 2.1f}, {0, -4.6f, 1.6f, 2.5f}, {-7.6f, -2, 1.3f, 2}, {7.6f, -2.6f, 1.4f, 2.2f}, {-9.6f, -13.6f, 1.1f, 1.7f}};
const DarkRock starStones[STAR_STONES] = {{-6.4f, 9.6f, .75f, 1.3f}, {6.4f, 10.4f, .75f, 1.3f}, {0, 16.4f, .75f, 1.3f}};
const float skySeats[SKY_GUESTS][2] = {{-3.2f, -2}, {-1.6f, -2.9f}, {3.3f, -2}, {5.4f, 1.6f}, {3.3f, 7.2f}};
const char *const usNames[US_NAMES] = {"Us", "The Big Spoon", "The Teapot", "The Wobbly Kite", "The Lost Sock", "The Dragon", "The Good Stick", "The Squashed Bun",
                                       "The Left Boot", "The Rabbit", "The Boat", "The Button", "The Best Hat", "The Sneeze", "The Cat", "The Way Home"};
bool darkSolid(float x, float z, float r, float height) {
    if (fabsf(x) > DARK_WIDE - r || fabsf(z) > DARK_DEEP - r)
        return true;
    for (int i = 0; i < DARK_ROCKS; i++)
        if (height < darkRocks[i].h && dist(x - darkRocks[i].x, z - darkRocks[i].z) < darkRocks[i].r + r)
            return true;
    for (int i = 0; i < STAR_STONES; i++)
        if (height < starStones[i].h && dist(x - starStones[i].x, z - starStones[i].z) < starStones[i].r + r)
            return true;
    return false;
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
