#pragma once
#include "thicket.h"

// For anybody who's soft. A body here is one skin over a row of hoops, colored
// corner by corner, so that there's no seam between a shoulder and a side, and
// a stripe can fade out. The fur grows out of the skin and starts the color
// that the skin is.
typedef struct {
    V o, x, y, z; // Where, and which way is sideways, up and ahead
} Frame;
typedef struct {
    V at;
    float w, t, b; // Half as wide, and how far to the top and the bottom
} Hoop;
typedef Color (*Dye)(V at, V out, float u);

extern float detail; // Every whisker when you're close, and rather fewer from across the room
void lookedAt(V at, float size);
int sides(int n);

static inline int min(int a, int b) {
    return a < b ? a : b;
}
static inline int max(int a, int b) {
    return a > b ? a : b;
}
static inline V add(V a, V b, float k) {
    return (V){a.x + k * b.x, a.y + k * b.y, a.z + k * b.z};
}
static inline V between3(V a, V b, float u) {
    return (V){a.x + (b.x - a.x) * u, a.y + (b.y - a.y) * u, a.z + (b.z - a.z) * u};
}
static inline float dot3(V a, V b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}
static inline V cross3(V a, V b) {
    return (V){a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
static inline V unit(V a) {
    float l = sqrtf(dot3(a, a));
    return l > 1e-6f ? (V){a.x / l, a.y / l, a.z / l} : (V){0, 1, 0};
}
// Colors here get mixed tens of thousands of times a second, so it's all done
// in whole numbers.
static inline Color mixed(Color a, Color b, float u) {
    unsigned k = u <= 0 ? 0 : u >= 1 ? 256 : (unsigned)(u * 256), j = 256 - k;
    return (((a & 0xff00ff) * j + (b & 0xff00ff) * k) >> 8 & 0xff00ff) | (((a & 0xff00) * j + (b & 0xff00) * k) >> 8 & 0xff00);
}
#define blend mixed
static inline float easy(float a, float b, float x) { // 0 up to a, 1 after b, and no corners
    x = clamp((x - a) / (b - a), 0, 1);
    return x * x * (3 - 2 * x);
}
static inline V to(const Frame *f, V p) {
    return add(add(add(f->o, f->x, p.x), f->y, p.y), f->z, p.z);
}
static inline V outward(const Frame *f, V n) {
    return unit(add(add((V){f->x.x * n.x, f->x.y * n.x, f->x.z * n.x}, f->y, n.y), f->z, n.z));
}
Frame stood(V at, float turn, float size);
Frame joint(const Frame *f, V at, float yaw_, float pitch_, float roll_); // Look left, look up, lean over
Color lit(Color c, V world);
void tri3(V a, V b, V c, Color p, Color q, Color r);
void quad3(V a, V b, V c, V d, Color p, Color q, Color r, Color s);
void rod(const Frame *f, V a, V b, float r, float s, int n, Color c);
void globe(const Frame *f, V c, V r, int rings, int n, Dye dye);
void bead(const Frame *f, V c, V r, int n, Color col); // A globe that's only one color
// A skin over the hoops. Hint says which way is up, for hoops that stand on end.
void pelt(const Frame *f, const Hoop *h, int count, int cuts, int n, V hint, Dye dye);
void plainPelt(const Frame *f, const Hoop *h, int count, int cuts, int n, V hint, Color c);
V skin(const Hoop *h, int count, float u, float a, V hint, V *out);
void tuft(const Frame *f, V root, V way, V out, float width, float len, Color a, Color b);
typedef struct {
    float u0, u1, a0, a1; // Where from and to, along and around
    int along, around;
    float len, width, lift;
    V sweep; // Sideways, up, and on along whoever it is
    float paler, sway;
} Fur;
void furry(const Frame *f, const Hoop *h, int count, V hint, Dye dye, const Fur *k);
typedef struct {
    V at, gaze;
    float r, pupil, iris, upper, lower; // Lids go from 0, open, to 1
    Color white, light, dark, lid;
    float slit; // How narrow the pupil is, for cats and dragons
} Eye;
void eyeball(const Frame *f, const Eye *e);
