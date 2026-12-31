#include "game.h"

// The coast, the caves, the observatory and the looking rooms on paper.
const CryptWall coastWalls[] = {{-13.6f, -14.2f, 3.2f, 2.4f}, {-7.6f, -17.4f, 1.1f, 1.1f}, {-20.4f, 1.2f, 1.6f, 4.8f},
                                {18.6f, -18.6f, 3.4f, 2.6f},  {8.6f, -19.4f, 2, 1.4f}};
const int coastWallCount = COUNT(coastWalls);
const CryptWall caveWalls[] = {{-7.4f, -6, 4.6f, 1.2f}, {7.4f, -6, 4.6f, 1.2f}, {-8, 3, 4, 1.1f}, {5, 3, 3.4f, 1.1f}};
const int caveWallCount = COUNT(caveWalls);
const CryptWall starWalls[] = {{-7.6f, -8.4f, 1.4f, .9f}, {7.8f, -.4f, .9f, 1.6f}};
const int starWallCount = COUNT(starWalls);
const CryptWall lookWalls[] = {{-9.6f, -7, 3.2f, .5f}, {9.6f, -7, 3.2f, .5f}, {0, -2.6f, 2.6f, .5f},
                               {-9.8f, 3.4f, 3, .5f},  {9.8f, 3.4f, 3, .5f}};
const int lookWallCount = COUNT(lookWalls);

const Point spouts[SPOUTS] = {{-1.2f, -6}, {1.2f, -6}, {-1.4f, 3}, {.2f, 3}, {9.8f, 3}};
int spoutClock(int tick, int i) {
    // Neighbours take turns, so one side of a gap is always about to be dry.
    int t = (tick + i * SPOUT_ROUND / 2) % SPOUT_ROUND;
    return t < SPOUT_HISS ? 1 : t < SPOUT_HISS + SPOUT_WET ? 2 : 0;
}

const Point sunIn = {-9.4f, -4}, sunWindow = {-4, 9.6f};
const Point sunMirrors[SUN_MIRRORS] = {{4, -4}, {4, 5}, {-4, 5}};
// Somebody dusted them, and put them back any old how.
int sunNotch(int mirror) {
    static const int clicks[SUN_MIRRORS] = {3, 3, 5};
    return clicks[mirror];
}
float sunAim(int mirror, int turn) { // Eighths of a turn from north, clockwise
    return ((turn - sunNotch(mirror) + (mirror == 1 ? 6 : 0) + NOTCHES) % NOTCHES) * PI / 4;
}
int sunPath(const int turn[SUN_MIRRORS], Point *way, int most) {
    int n = 0, at = 0;
    way[n++] = sunIn;
    while (n < most) {
        Point m = sunMirrors[at];
        way[n++] = m;
        if (n == most)
            break;
        if (turn[at] == sunNotch(at)) {
            if (++at < SUN_MIRRORS)
                continue;
            way[n++] = sunWindow;
            break;
        }
        // Off to a wall somewhere, making a bright spot on it.
        float a = sunAim(at, turn[at]), s = sinf(a), c = cosf(a), far = 40;
        float w = places[OBSERVATORY].width - .3f, d = places[OBSERVATORY].depth - .3f;
        if (fabsf(s) > .01f)
            far = fminf(far, ((s > 0 ? w : -w) - m.x) / s);
        if (fabsf(c) > .01f)
            far = fminf(far, ((c > 0 ? d : -d) - m.z) / c);
        way[n++] = (Point){m.x + s * far, m.z + c * far};
        break;
    }
    return n;
}
bool sunHome(const int turn[SUN_MIRRORS]) {
    for (int i = 0; i < SUN_MIRRORS; i++)
        if (turn[i] != sunNotch(i))
            return false;
    return true;
}

// Wet feet begin here. With a radius, anywhere within it counts.
bool seaAt(float x, float z, float r, bool out) {
    if (z < SHORE_Z - r || dist(x, z - ISLE_Z) < ISLE_R - r)
        return false;
    return !out || z > CHANNEL_Z - r;
}
bool seaStops(const Save *p, float x, float z, float r) {
    return p->area == GLASS_COAST && seaAt(x, z, r, p->coast & SEA_OUT);
}
bool coastSolid(int area, float x, float z, float r, float height) {
    const CryptWall *walls = area == GLASS_COAST ? coastWalls : area == TIDE_CAVES ? caveWalls : area == OBSERVATORY ? starWalls : lookWalls;
    int count = area == GLASS_COAST ? coastWallCount : area == TIDE_CAVES ? caveWallCount : area == OBSERVATORY ? starWallCount : lookWallCount;
    // The channel is there whatever the tide is doing. The rest is up to the shells.
    if (area == GLASS_COAST && height < .6f && seaAt(x, z, r, true))
        return true;
    if (height > (area == LOOKING_ROOMS ? 4.1f : 3.2f)) // Those have a gold cap, and the lens used to sit on it
        return false;
    for (int i = 0; area == OBSERVATORY && i < SUN_MIRRORS; i++)
        if (dist(x - sunMirrors[i].x, z - sunMirrors[i].z) < .5f + r)
            return true;
    for (int i = 0; i < count; i++) {
        const CryptWall *w = walls + i;
        if (fabsf(x - w->x) < w->wide + r && fabsf(z - w->z) < w->deep + r)
            return true;
    }
    return false;
}
