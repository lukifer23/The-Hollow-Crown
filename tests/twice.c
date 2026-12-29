// Does anything flash? Two surfaces in the same place take turns being in front.
// This plays a journey, and every so often draws the same moment again from a
// hair's breadth away. An edge moves by less than a pixel. A patch that changes
// color is two things in one place, and the lines that drew them get printed.
//
//   LOOK=30 build/twice --hidden --bench out.csv --trace build/ROUTE.txt --frames N
//
// LOOK is how many frames to wait between looks. PICTURES is a folder for the
// worst ones, with the flashing in pink.
// CROWN_FLASH_AT adds known trouble spots (ascending comma-separated frames).
#include "interface.h"
#include "country.h"
#include "dungeon.h"
#include "expression.h"
#include "gl.h"
#include <SDL.h>
#include <execinfo.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

bool __real_frame(Game *g);
// The terrain streamer may finish a new ridge on each call. Run it
// exactly once per real frame. The stability draw and the four tiny
// camera shifts must see the same resident rows as the original view.
// Also inspect subsequent live frames until the last upload arrives.
static bool requestedCountry, repeatView;
bool __real_prepareCountry(const Game *g);
bool __wrap_prepareCountry(const Game *g) {
    if (repeatView) {
        if (!requestedCountry)
            abort();
        return true;
    }
    requestedCountry = true;
    return __real_prepareCountry(g);
}
void reviewScene(Game *g);
void __real_scene(Game *g);
static V nudge;
void __wrap_scene(Game *g) {
    reviewScene(g);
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
void noteLeaf(V a, V b, V c, Color col) {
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
        noteLeaf((V){verts[i].x, verts[i].y, verts[i].z}, (V){verts[i + 1].x, verts[i + 1].y, verts[i + 1].z}, (V){verts[i + 2].x, verts[i + 2].y, verts[i + 2].z},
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
        noteLeaf(prints[i].point, prints[i + 1].point, prints[i + 2].point, 0);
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
bool reviewStill(Still *s, unsigned look);
bool __wrap_stillAgain(Still *s, unsigned look) {
    return !listening && reviewStill(s, look);
}
void __real_stillKeep(Still *s);
void __wrap_stillKeep(Still *s) {
    if (!listening)
        __real_stillKeep(s);
}
// A one-pixel edge in the 480 x 360 scene can color three adjacent
// pixels on the panel. On the confirmation frame, keep the actual source
// of each composite too. Read before the renderer returns to the HUD.
enum { WORLD_W = 480, WORLD_H = 360, SAMPLES = WORLD_W * WORLD_H };
static unsigned char original[4 * SAMPLES], shifted[4 * SAMPLES], moved[SAMPLES];
static unsigned char *take;
static __typeof__(BindFramebuffer) bindFrame;
static bool captured;
static void observe(GLenum target, GLuint next) {
    if (target == GL_FRAMEBUFFER && !next) {
        GLint buffer, size[4];
        GetIntegerv(GL_FRAMEBUFFER_BINDING, &buffer);
        GetIntegerv(GL_VIEWPORT, size);
        if (buffer && !size[0] && !size[1] && size[2] == WORLD_W && size[3] == WORLD_H) {
            ReadPixels(0, 0, WORLD_W, WORLD_H, GL_RGBA, GL_UNSIGNED_BYTE, take);
            captured = true;
        }
    }
    bindFrame(target, next);
}
static bool sample(Game *g, unsigned char *source) {
    captured = false;
    if (!source)
        return __real_frame(g);
    take = source;
    bindFrame = BindFramebuffer;
    BindFramebuffer = observe;
    bool ok = __real_frame(g);
    BindFramebuffer = bindFrame;
    return ok;
}
static bool different(const unsigned char *a, const unsigned char *b) {
    return abs(a[0] - b[0]) + abs(a[1] - b[1]) + abs(a[2] - b[2]) > 36;
}
// Most of the panel is unchanged by a subpixel movement. Skip only
// byte-identical spans. Alpha differences alone still cannot mark RGB.
// Retain marks from earlier nudges. During the direct-render comparison
// also compute the full scalar result, including the scene readback.
enum { SPAN = 8 };
_Static_assert(!(640 * 480 % SPAN) && !(SAMPLES % SPAN), "whole RGBA spans");
static void addChanges(unsigned char *marks, const unsigned char *a, const unsigned char *b, int n) {
    bool check = getenv("CROWN_FLASH_WITNESS") != NULL;
    for (int i = 0; i < n; i += SPAN) {
        unsigned char expected[SPAN];
        if (check)
            for (int k = 0; k < SPAN; k++)
                expected[k] = marks[i + k] | different(a + 4 * (i + k), b + 4 * (i + k));
        if (memcmp(a + 4 * i, b + 4 * i, 4 * SPAN))
            for (int k = i; k < i + SPAN; ++k)
                marks[k] |= different(a + 4 * k, b + 4 * k);
        if (check && memcmp(marks + i, expected, SPAN))
            abort();
    }
}
// The four contributing texels surround this panel pixel's center.
// Only exclude a change we can trace to an edge. Keep any unexplained
// shift (including the HUD), and any patch even two source pixels wide.
static bool edgeOnly(int i, int j) {
    int x = ((2 * i + 1) * WORLD_W - 640) / (2 * 640);
    int y = ((2 * j + 1) * WORLD_H - 480) / (2 * 480);
    if (x < 1 || x + 2 >= WORLD_W || y < 1 || y + 2 >= WORLD_H)
        return false;
    const unsigned char *p = moved + y * WORLD_W + x;
    if (!(p[0] || p[1] || p[WORLD_W] || p[WORLD_W + 1]))
        return false;
    for (int b = -1; b <= 1; ++b)
        for (int a = -1; a <= 1; ++a) {
            const unsigned char *q = p + b * WORLD_W + a;
            if (q[0] && q[1] && q[WORLD_W] && q[WORLD_W + 1])
                return false;
        }
    return true;
}
// Check the four center samples of a panel pixel, a narrow seam, a
// genuine patch at either edge of that seam, and an unexplained change.
static void checkFilter(void) {
    unsigned char *p = moved + 179 * WORLD_W + 239;
    if (edgeOnly(320, 240))
        abort();
    for (int i = -1; i <= 2; ++i)
        p[WORLD_W * i] = 1;
    if (!edgeOnly(320, 240))
        abort();
    for (int k = -1; k <= 1; k += 2) {
        p[k] = p[WORLD_W + k] = 1;
        if (edgeOnly(320, 240))
            abort();
        p[k] = p[WORLD_W + k] = 0;
    }
    memset(moved, 0, sizeof moved);
}
static int number, looks, followups, sources;
// On request fingerprint every sampled panel, including all four
// nudges. Do not keep gigabytes of images or charge this to releases.
static void witness(const unsigned char *pixels, int offset) {
    if (!getenv("CROWN_FLASH_WITNESS"))
        return;
    uint64_t h = UINT64_C(14695981039346656037);
    for (int i = 0; i < 640 * 480 * 4; ++i)
        h = (h ^ pixels[i]) * UINT64_C(1099511628211);
    printf("Panel %d %d %016llx\n", number, offset, (unsigned long long)h);
}
static void report(void) {
    printf("Checked flashes %d frames %d looks %d followups %d sources\n", number, looks, followups, sources);
}
static unsigned char first[640 * 480 * 4], again[640 * 480 * 4], changed[640 * 480], inside[640 * 480];
static int look(Game *g, int frameNumber, bool sure) {
    static const V hair[] = {{.0002f, 0, .0001f}, {-.0002f, .0001f, .0002f}, {.0001f, -.0002f, -.0003f}, {-.0003f, .0001f, -.0001f}};
    memset(changed, 0, sizeof changed);
    // Allow the usual pose and room caches to settle on this terrain.
    for (int k = 0; k < 3; k++)
        if (!sample(g, sure && k == 2 ? original : NULL))
            abort();
    bool source = captured;
    if (source)
        memset(moved, 0, sizeof moved);
    ReadPixels(0, 0, 640, 480, GL_RGBA, GL_UNSIGNED_BYTE, first);
    if (!__real_frame(g))
        abort();
    ReadPixels(0, 0, 640, 480, GL_RGBA, GL_UNSIGNED_BYTE, again);
    witness(first, 0);
    if (memcmp(first, again, sizeof first)) {
        printf("0 moving by itself, frame %d, %s, page %d\n", frameNumber, places[g->p.area].name, g->page);
        return 0;
    }
    for (int k = 0; k < COUNT(hair); k++) {
        nudge = hair[k];
        if (!sample(g, source ? shifted : NULL))
            abort();
        nudge = (V){0};
        source &= captured;
        if (source)
            addChanges(moved, original, shifted, SAMPLES);
        ReadPixels(0, 0, 640, 480, GL_RGBA, GL_UNSIGNED_BYTE, again);
        witness(again, k + 1);
        addChanges(changed, first, again, COUNT(changed));
    }
    sources += source;
    int n = 0, edges = 0;
    float u = 0, v = 0;
    memset(inside, 0, sizeof inside);
    for (int j = 1; j < 479; j++) {
        // A solid 3 by 3 patch necessarily contains its center. Search
        // centers in the same row order so even the centroid is exact.
        const unsigned char *row = changed + 640 * j, *p = row + 1;
        while ((p = memchr(p, 1, row + 639 - p))) {
            int i = (int)(p++ - row);
            bool all = true;
            for (int b = -1; b <= 1 && all; b++)
                for (int a = -1; a <= 1 && all; a++)
                    all = changed[640 * (j + b) + i + a];
            if (all && source && edgeOnly(i, j))
                ++edges;
            else if (all)
                n++, u += i, v += j, inside[640 * j + i] = 1;
        }
    }
    if (edges && getenv("PICTURES"))
        printf("frame %d, %d edge pixels, %d other\n", frameNumber, edges, n);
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
    static int every, again, extra[16], count, next;
    if (!every) {
        every = getenv("LOOK") ? atoi(getenv("LOOK")) : 30;
        if (every < 1 || atexit(report))
            abort();
        checkFilter();
        const char *at = getenv("CROWN_FLASH_AT");
        while (at) {
            char *end;
            long k = strtol(at, &end, 10);
            if (*at < '0' || *at > '9' || k >= INT_MAX || count == COUNT(extra) ||
                (count && k <= extra[count - 1]) || (*end && *end != ','))
                abort();
            extra[count++] = (int)k;
            at = *end ? end + 1 : NULL;
        }
    }
    extern bool intermediate;
    bool pin = next < count && number == extra[next];
    static bool arriving;
    bool inspect = g->page > CREATE && (again || arriving || pin || number % every == 0);
    if (inspect)
        intermediate = false;
    requestedCountry = false;
    bool drawn = __real_frame(g);
    bool pending = requestedCountry &&
                   (stats.waitingRows || stats.waitingCells || stats.inkPending);
    if (arriving && drawn && inspect && requestedCountry && !pending)
        printf("Terrain settled at %d\n", number);
    arriving = drawn && inspect && pending;
    if (drawn && inspect) {
        if (pin) {
            printf("Also inspected frame %d in %s\n", number, places[g->p.area].name);
            if (requestedCountry)
                printf("Terrain at %d rows %d cells %d paint %d\n", number,
                       stats.waitingRows, stats.waitingCells, stats.inkPending);
            next++;
        }
        // A far tree can change its shape in this very frame, and that's once.
        // Something that flashes is still doing it in the next.
        if (again)
            ++followups;
        else
            ++looks;
        repeatView = true;
        again = look(g, number, again) && !again;
        repeatView = false;
    }
    number++;
    return drawn;
}
