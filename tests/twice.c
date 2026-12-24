// Does anything flash? Two surfaces in the same place take turns being in front.
// This plays a journey, and every so often draws the same moment again from a
// hair's breadth away. An edge moves by less than a pixel. A patch that changes
// color is two things in one place, and the lines that drew them get printed.
//
//   LOOK=30 build/twice --hidden --bench out.csv --trace build/ROUTE.txt --frames N
//
// LOOK is how many frames to wait between looks. PICTURES is a folder for the
// worst ones, with the flashing in pink.
#include "interface.h"
#include "country.h"
#include "dungeon.h"
#include "expression.h"
#include "gl.h"
#include <SDL.h>
#include <execinfo.h>
#include <stdlib.h>
#include <string.h>

bool __real_frame(Game *g);
void __real_scene(Game *g);
static V nudge;
void __wrap_scene(Game *g) {
    __real_scene(g);
    eye = (V){eye.x + nudge.x, eye.y + nudge.y, eye.z + nudge.z};
}
typedef struct {
    float t;
    Color c;
    void *by[9];
} Hit;
static Hit hits[400];
static int hitCount;
static bool listening;
static V beam;
static float front; // Where the picture starts, along the beam
void noteFace(V a, V b, V c, Color col) {
    if (!listening || hitCount == COUNT(hits))
        return;
    float ax = b.x - a.x, ay = b.y - a.y, az = b.z - a.z, bx = c.x - a.x, by = c.y - a.y, bz = c.z - a.z;
    float px = beam.y * bz - beam.z * by, py = beam.z * bx - beam.x * bz, pz = beam.x * by - beam.y * bx;
    float det = ax * px + ay * py + az * pz;
    if (fabsf(det) < 1e-9f)
        return;
    float tx = eye.x - a.x, ty = eye.y - a.y, tz = eye.z - a.z, u = (tx * px + ty * py + tz * pz) / det;
    float qx = ty * az - tz * ay, qy = tz * ax - tx * az, qz = tx * ay - ty * ax;
    float v = (beam.x * qx + beam.y * qy + beam.z * qz) / det, t = (bx * qx + by * qy + bz * qz) / det;
    if (u < 0 || v < 0 || u + v > 1 || t < front)
        return;
    hits[hitCount] = (Hit){.t = t, .c = col};
    backtrace(hits[hitCount++].by, 9);
}
void noteModel(int first, int n) {
    for (int i = first; listening && i < first + n; i += 3)
        noteFace((V){verts[i].x, verts[i].y, verts[i].z}, (V){verts[i + 1].x, verts[i + 1].y, verts[i + 1].z}, (V){verts[i + 2].x, verts[i + 2].y, verts[i + 2].z},
                 verts[i].r << 16 | verts[i].g << 8 | verts[i].b);
}
static int nearer(const void *a, const void *b) {
    float x = ((const Hit *)a)->t, y = ((const Hit *)b)->t;
    return (x > y) - (x < y);
}
// A face is painted on, and soft paint shifts a little when it's this close.
// That's only the paint if nothing else is there with it.
static bool onlyPaint(void) {
    int drawn = hitCount;
    for (int i = 0; i + 2 < printCount; i += 3)
        noteFace(prints[i].point, prints[i + 1].point, prints[i + 2].point, 0);
    float paint = 1e9f, other = 1e9f;
    for (int i = 0; i < hitCount; i++)
        *(i < drawn ? &other : &paint) = fminf(i < drawn ? other : paint, hits[i].t);
    bool near = false;
    for (int i = 0; i < drawn; i++)
        near |= fabsf(hits[i].t - paint) < .005f;
    hitCount = drawn;
    return paint < other && !near;
}
static bool whoseFault(Game *g, int x, int y) {
    int a = g->p.area;
    nudge = (V){0};
    __real_frame(g);
    float across = (x + .5f) / 320 - 1, up = 1 - (y + .5f) / 240;
    float u = across / (1.36f * lensScale), v = up / (1.8133f * lensScale);
    float s = sinf(yaw), c = cosf(yaw), sp = sinf(pitch), cp = cosf(pitch);
    beam = (V){s * cp + u * c + v * s * sp, -sp + v * cp, c * cp - u * s + v * c * sp};
    float l = sqrtf(beam.x * beam.x + beam.y * beam.y + beam.z * beam.z);
    beam = (V){beam.x / l, beam.y / l, beam.z / l};
    front = .279f * l;
    listening = true, hitCount = 0;
    V held = eye;
    nv = 0;
    if (!outside(a) && a != KITE_SEA)
        room(a);
    else {
        buildLandmarks(a);
        for (int z = -128; z < 128; z += 16)
            for (int x = -128; x < 128; x += 16) {
                if (dist(x + 8 - eye.x, z + 8 - eye.z) > 50)
                    continue;
                nv = 0;
                if (a == FIELD) {
                    villageCell(x, z);
                    for (int i = 0; i < nhouses; i++) // Each house is kept by itself. See scenery.c.
                        if (i != COTTAGE_HOUSE && houses[i].x >= x && houses[i].x < x + 16 && houses[i].z >= z && houses[i].z < z + 16)
                            house(i);
                } else if (abs(x) <= 64 && z >= -40 && z < 88)
                    terrain(a, x, z, false);
            }
    }
    nv = printCount = 0;
    eye = held;
    __real_scene(g);
    bool paint = onlyPaint();
    listening = false;
    nv = 0;
    qsort(hits, hitCount, sizeof *hits, nearer);
    for (int i = 0; i < hitCount && i < 5 && hits[i].t < hits[0].t + .05f; i++) {
        printf("  %.4f %06x", hits[i].t, hits[i].c);
        for (int k = 2; k < 7; k++)
            printf(" %p", hits[i].by[k]);
        puts("");
    }
    return paint;
}
// The village keeps a list of its landmarks. Don't add to it twice.
void __real_treerange(int i, int start);
void __wrap_treerange(int i, int start) {
    if (!listening)
        __real_treerange(i, start);
}
void __real_endLandmark(void);
void __wrap_endLandmark(void) {
    if (!listening)
        __real_endLandmark();
}
// What's on the shelf isn't drawn a corner at a time any more. While we're
// asking who drew what, everything's made again from the start.
bool __real_stillAgain(Still *s, unsigned look);
bool __wrap_stillAgain(Still *s, unsigned look) {
    return !listening && __real_stillAgain(s, look);
}
void __real_stillKeep(Still *s);
void __wrap_stillKeep(Still *s) {
    if (!listening)
        __real_stillKeep(s);
}
static unsigned char first[640 * 480 * 4], again[640 * 480 * 4], changed[640 * 480], inside[640 * 480];
static int look(Game *g, int frameNumber, bool sure) {
    static const V hair[] = {{.0002f, 0, .0001f}, {-.0002f, .0001f, .0002f}, {.0001f, -.0002f, -.0003f}, {-.0003f, .0001f, -.0001f}};
    memset(changed, 0, sizeof changed);
    // Let anything that's still arriving arrive first
    for (int k = 0; k < 3; k++)
        if (!__real_frame(g))
            return 0;
    ReadPixels(0, 0, 640, 480, GL_RGBA, GL_UNSIGNED_BYTE, first);
    __real_frame(g);
    ReadPixels(0, 0, 640, 480, GL_RGBA, GL_UNSIGNED_BYTE, again);
    if (memcmp(first, again, sizeof first)) {
        printf("0 moving by itself, frame %d, %s, page %d\n", frameNumber, places[g->p.area].name, g->page);
        return 0;
    }
    for (int k = 0; k < COUNT(hair); k++) {
        nudge = hair[k];
        __real_frame(g);
        nudge = (V){0};
        ReadPixels(0, 0, 640, 480, GL_RGBA, GL_UNSIGNED_BYTE, again);
        for (int i = 0; i < COUNT(changed); i++)
            changed[i] |= abs(first[4 * i] - again[4 * i]) + abs(first[4 * i + 1] - again[4 * i + 1]) + abs(first[4 * i + 2] - again[4 * i + 2]) > 36;
    }
    int n = 0;
    float u = 0, v = 0;
    memset(inside, 0, sizeof inside);
    for (int j = 1; j < 479; j++)
        for (int i = 1; i < 639; i++) {
            bool all = true;
            for (int b = -1; b <= 1 && all; b++)
                for (int a = -1; a <= 1 && all; a++)
                    all = changed[640 * (j + b) + i + a];
            if (all)
                n++, u += i, v += j, inside[640 * j + i] = 1;
        }
    if (n < 12 || !sure)
        return n < 12 ? 0 : n;
    u /= n, v /= n;
    int bx = 0, by = 0;
    float best = 1e9f;
    for (int i = 0; i < COUNT(inside); i++)
        if (inside[i] && dist(i % 640 - u, i / 640 - v) < best)
            best = dist(i % 640 - u, i / 640 - v), bx = i % 640, by = i / 640;
    printf("%d pixels at %d %d, frame %d, %s at %.2f %.2f, page %d\n", n, bx, 479 - by, frameNumber, places[g->p.area].name, g->p.x, g->p.z, g->page);
    if (getenv("PICTURES") && n > 40) {
        for (int i = 0; i < COUNT(changed); i++)
            if (changed[i])
                first[4 * i] = 255, first[4 * i + 1] = 0, first[4 * i + 2] = 255;
        char name[300];
        snprintf(name, sizeof name, "%s/%06d-%d.bmp", getenv("PICTURES"), n, frameNumber);
        SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 640, 480, 32, SDL_PIXELFORMAT_RGBA32);
        for (int j = 0; j < 480; j++)
            memcpy((char *)s->pixels + 2560 * j, first + 2560 * (479 - j), 2560);
        SDL_SaveBMP(s, name);
        SDL_FreeSurface(s);
    }
    if (whoseFault(g, bx, 479 - by))
        puts("  only paint");
    return n;
}
bool __wrap_frame(Game *g) {
    static int number, every, again;
    if (!every)
        every = getenv("LOOK") ? atoi(getenv("LOOK")) : 30;
    bool drawn = __real_frame(g);
    if (drawn && g->page > CREATE && (again || number % every == 0)) {
        // A far tree can change its shape in this very frame, and that's once.
        // Something that flashes is still doing it in the next.
        again = look(g, number, again) && !again;
    }
    number++;
    return drawn;
}
