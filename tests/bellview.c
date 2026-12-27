// Proximity alone cannot catch a working bell behind a solid door.
// Render two passes through the ordinary depth buffer. Change only the
// paint on the traveler (arrival) or the hanging bell (walking up).
#include "everywhere.h"
#include "rig.h"
#include "gl.h"
#include <stdio.h>
#include <stdlib.h>

bool __real_frame(Game *g);
void __real_traveler(const Game *g, V feet, float angle);
void __real_waybell(const Game *g);

static bool arriving, blue;
static void paintTarget(int start, float low) {
    for (int i = start; i < nv; i++) {
        Vertex *v = verts + i;
        if (v->y < low)
            continue;
        v->r = blue ? 0 : 255;
        v->g = 0;
        v->b = blue ? 255 : 0;
        v->a = 0;
    }
}
void __wrap_traveler(const Game *g, V feet, float angle) {
    int start = nv;
    __real_traveler(g, feet, angle);
    if (arriving)
        paintTarget(start, feet.y + .35f);
}
void __wrap_waybell(const Game *g) {
    int start = nv;
    __real_waybell(g);
    if (!arriving)
        paintTarget(start, surface(g->p.area, g->p.x, g->p.z) + 1.5f);
}
static int visible(Game *g) {
    static unsigned char a[480 * 640][4], b[480 * 640][4];
    updateCamera(g, true);
    blue = false;
    if (!__real_frame(g))
        abort();
    ReadPixels(0, 0, 640, 480, GL_RGBA, GL_UNSIGNED_BYTE, a);
    blue = true;
    if (!__real_frame(g))
        abort();
    ReadPixels(0, 0, 640, 480, GL_RGBA, GL_UNSIGNED_BYTE, b);
    int pixels = 0;
    for (int i = 0; i < COUNT(a); i++)
        pixels += a[i][0] > b[i][0] + 50 && b[i][2] > a[i][2] + 50;
    return pixels;
}

static bool examine(int stop, int res) {
    const Site *s = sites + bellSite(stop);
    const Site *from = sites + bellSite(stop == MAP_VALE ? MAP_WINDMERE : MAP_VALE);
    Save p = everywhere;
    p.area = from->area;
    p.x = from->x;
    p.z = from->z;
    p.bells = FIRST_BELLS;
    p.moreBells = MORE_BELLS;
    static Game g;
    g = (Game){.opt = {.mode = 1, .steady = true, .res = res}};
    resume(&g, p);
    if (!rideBell(&g, stop) || g.p.area != s->area || nearest(&g) != bellSite(stop))
        return false;
    arriving = true;
    int travelerPixels = visible(&g);
    // The inn wall and the turns in the crypt rule out some directions.
    // Count only views from the same unbroken piece of walkable ground.
    arriving = false;
    g.opt.firstPerson = true;
    g.notice = g.far.peal = 0;
    g.pitch = .06f;
    int clear = 0, best = 0, paths = 0;
    for (int a = 0; a < 8; a++) {
        float t = a * PI / 4;
        bool open = true;
        for (int k = 1; k <= 5; k++) {
            g.p.x = s->x + .44f * k * sinf(t);
            g.p.z = s->z + .44f * k * cosf(t);
            if (solid(s->area, g.p.x, g.p.z, .4f)) {
                open = false;
                break;
            }
        }
        if (!open)
            continue;
        paths++;
        g.p.yaw = g.face = t + PI;
        int n = visible(&g);
        if (n > best)
            best = n;
        if (n > 300)
            clear++;
    }
    bool ok = travelerPixels > 1600 && clear >= 2;
    printf("%s %2d %-20s %5d traveler, %d/%d approaches, %d bell\n", ok ? "Seen" : "HIDDEN", stop,
           places[s->area].name, travelerPixels, clear, paths, best);
    return ok;
}

bool __wrap_frame(Game *start) {
    printf("Waybell scene width %d\n", resolution[start->opt.res]);
    int good = 0;
    for (int i = 0; i < FAR_STOPS; i++)
        good += examine(i, start->opt.res);
    printf("%s %d of %d visible waybell arrivals and approaches\n",
           good == FAR_STOPS ? "PASS" : "FAIL", good, FAR_STOPS);
    exit(good != FAR_STOPS);
}
