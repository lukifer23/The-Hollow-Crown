// Can you see yourself? Stand wherever a traveler can walk, turn all the way
// round and count how much of the coat reaches the picture. A lens with room to
// move has no excuse for showing the back of a pillar.
//   lens PART PARTS SPOTS SEED (in the environment). One line for each hidden view.
#include "everywhere.h"
#include "gl.h"
#include "rig.h"
#include "standing.h"
#include <stdio.h>
#include <stdlib.h>

bool __real_frame(Game *g);
void __real_traveler(const Game *g, V feet, float angle);

enum { PICTURE_W = 640, PICTURE_H = 480, HIDDEN = 1100, SIDE = 121 };
static int setting(const char *name) {
    const char *s = getenv(name);
    return s ? atoi(s) : 0;
}
static bool blue, drawn;
static float air; // How far you can see in here
static int views, hidden, close; // Close is under 1.2 m, where the game stops drawing them

void __wrap_hud(Game *g) { (void)g; }
void __wrap_traveler(const Game *g, V feet, float angle) {
    int start = nv;
    drawn = true;
    __real_traveler(g, feet, angle);
    for (int i = start; i < nv; i++) {
        Vertex *v = verts + i;
        if (v->y < feet.y + .35f)
            continue;
        v->r = blue ? 0 : 255;
        v->g = 0;
        v->b = blue ? 255 : 0;
        v->a = 0;
    }
}
static int coat(Game *g) {
    static unsigned char a[PICTURE_H * PICTURE_W][4], b[PICTURE_H * PICTURE_W][4];
    drawn = false;
    for (int pass = 0; pass < 2; pass++) {
        blue = pass;
        if (!__real_frame(g))
            abort();
        air = airEnds();
        ReadPixels(0, 0, PICTURE_W, PICTURE_H, GL_RGBA, GL_UNSIGNED_BYTE, pass ? b : a);
    }
    if (!drawn) // With the lens at their shoulder you look past them, on purpose.
        return HIDDEN;
    int n = 0;
    for (int i = 0; i < PICTURE_H * PICTURE_W; i++)
        n += a[i][0] > b[i][0] + 50 && b[i][2] > a[i][2] + 50;
    return n;
}
// Bring the lens in until the traveler comes back. The cover is just behind it.
static float cover(Game *g) {
    Camera v = g->view;
    float dx = (v.x - g->p.x) / v.arm, dz = (v.z - g->p.z) / v.arm, d = v.arm;
    while (d > .9f) {
        d -= .15f;
        g->view.arm = d;
        g->view.x = g->p.x + dx * d;
        g->view.z = g->p.z + dz * d;
        g->view.y = v.y - tanf(v.pitch) * (v.arm - d);
        if (coat(g) >= HIDDEN)
            break;
    }
    g->view = v;
    return d;
}
static float chance(unsigned *r) {
    *r = *r * 1664525u + 1013904223u;
    return (*r >> 8) / 16777216.f;
}
static void around(int res, int area, float x, float z, float turn) {
    static Game g;
    if (solid(area, x, z, .32f))
        return;
    Save p = everywhere;
    p.area = area;
    if (setting("LEARN")) // What isn't built yet can't be in anybody's way
        p.cottage = 0;
    p.x = x;
    p.z = z;
    p.bells = FIRST_BELLS;
    p.moreBells = MORE_BELLS;
    g = (Game){.opt = {.mode = 1, .res = res, .assist = true}};
    resume(&g, p);
    g.page = PLAY;
    g.p.area = area;
    g.p.x = x;
    g.p.z = z;
    g.poseTime = 300;
    g.notice = 0;
    if (otherOccupants(&g, area, x, z, .32f)) // Built, parked or standing there in this save
        return;
    for (int t = 0; t < 8; t++) {
        g.tick = 2000;
        g.p.yaw = g.face = t * PI / 4 + turn;
        updateCamera(&g, true);
        views++;
        close += g.view.arm < 1.2f;
        if (g.view.arm < 1.2f || coat(&g) >= HIDDEN) // Their back's to a wall
            continue;
        g.tick += 3170; // People move along. Pillars don't.
        updateCamera(&g, true);
        if (coat(&g) >= HIDDEN)
            continue;
        g.tick = 2000;
        updateCamera(&g, true);
        hidden++;
        float d = cover(&g), e = d + .2f;
        float px = x + (g.view.x - x) / g.view.arm * e, pz = z + (g.view.z - z) / g.view.arm * e;
        float high = g.view.y - tanf(g.view.pitch) * (g.view.arm - e) - surface(area, px, pz);
        printf("HID %d %.2f %.2f %.3f %.2f %.2f %.2f %.2f %.2f\n", area, x, z, g.p.yaw, g.view.arm, d, px, pz, high);
    }
}
static void walk(int res, int area, int spots, unsigned *r) {
    static bool seen[SIDE][SIDE];
    static short at[SIDE * SIDE][2];
    int n = 0, first = -1;
    if (area == FIELD) { // Miles of it. Stay near the places people go.
        for (int i = 0; i < SITES; i++)
            for (int k = 0; sites[i].area == area && k < (spots + 59) / 60; k++) {
                float x = sites[i].x + 18 * chance(r) - 9, z = sites[i].z + 18 * chance(r) - 9;
                around(res, area, x, z, chance(r) * PI / 4);
            }
        return;
    }
    memset(seen, 0, sizeof seen);
    for (int i = 0; i < SITES; i++) {
        if (sites[i].area != area)
            continue;
        if (first < 0)
            first = i;
        int u = SIDE / 2 + (int)roundf((sites[i].x - sites[first].x) * 2);
        int v = SIDE / 2 + (int)roundf((sites[i].z - sites[first].z) * 2);
        for (int j = -3; j <= 3; j++)
            for (int k = -3; k <= 3; k++) {
                int a = u + j, b = v + k;
                if (a < 0 || b < 0 || a >= SIDE || b >= SIDE || seen[a][b] ||
                    solid(area, sites[first].x + (a - SIDE / 2) * .5f, sites[first].z + (b - SIDE / 2) * .5f, .32f))
                    continue;
                seen[a][b] = true;
                at[n][0] = a;
                at[n++][1] = b;
            }
    }
    for (int k = 0; k < n; k++)
        for (int d = 0; d < 4; d++) {
            int a = at[k][0] + (d == 0) - (d == 1), b = at[k][1] + (d == 2) - (d == 3);
            if (a < 0 || b < 0 || a >= SIDE || b >= SIDE || seen[a][b] ||
                solid(area, sites[first].x + (a - SIDE / 2) * .5f, sites[first].z + (b - SIDE / 2) * .5f, .32f))
                continue;
            seen[a][b] = true;
            at[n][0] = a;
            at[n++][1] = b;
        }
    for (int k = 0; n && k < spots; k++) {
        int m = (int)((k + chance(r) * .99f) * n / spots);
        float x = sites[first].x + (at[m][0] - SIDE / 2) * .5f + .3f * chance(r) - .15f;
        float z = sites[first].z + (at[m][1] - SIDE / 2) * .5f + .3f * chance(r) - .15f;
        around(res, area, x, z, chance(r) * PI / 4);
    }
}
// What was left in the ruins stands by a wall. It can't be in a doorway, on top
// of anything you use or where a pillar already is, and there's room for each.
static void remains(void) {
    int bad = 0;
    for (int i = 0; i < leftCount(); i++) {
        int wall, other;
        float u, v;
        const int a = leftAt(i, &wall, &u);
        const Place *p = places + a;
        const bool side = wall < 2;
        const float sign = wall == 1 || wall == 3 ? -1 : 1, half = side ? p->depth : p->width;
        const float reach = sign * (side ? p->width : p->depth);
        bool wrong = fabsf(u) > half - 1;
        for (int k = 0; k < SITES; k++)
            if (sites[k].area == a) {
                const float along = side ? sites[k].z : sites[k].x, out = side ? sites[k].x : sites[k].z;
                wrong |= fabsf(along - u) < 1.6f && fabsf(out - reach) < 2;
            }
        for (int k = -2; k <= 2; k++) {
            const float along = u + .45f * k, out = reach - sign * .9f;
            wrong |= solid(a, side ? out : along, side ? along : out, .3f);
        }
        for (int k = 0; k < i; k++)
            wrong |= leftAt(k, &other, &v) == a && other == wall && fabsf(u - v) < 2.3f;
        if (wrong)
            printf("LEFT %d %d %.2f %s\n", a, wall, u, p->name);
        bad += wrong;
    }
    printf("RUINS %d %d\n", leftCount(), bad);
}
bool __wrap_frame(Game *start) {
    int parts = setting("PARTS"), spots = setting("SPOTS");
    unsigned r = setting("SEED") * 2654435761u + setting("PART");
    if (!setting("PART"))
        remains();
    for (int area = setting("PART"); area < AREAS; area += parts) {
        if (getenv("ONLY") && setting("ONLY") != area)
            continue;
        views = hidden = close = 0;
        air = 0;
        walk(start->opt.res, area, spots, &r);
        printf("AREA %d %d %d %d %s\n", area, views, hidden, close, places[area].name);
        if (places[area].underground && air > 0)
            printf("AIR %d %.0f %.0f %s\n", area, air, 2 * fmaxf(places[area].width, places[area].depth), places[area].name);
        fflush(stdout);
    }
    exit(0);
}
