#include <stdlib.h>
#include "pelt.h"
#if defined(DF_IOS_PORT)
#include "DFGroom.h"
#endif

float detail = 1;
void lookedAt(V at, float size) {
    float d = dist(at.x - eye.x, at.z - eye.z) / size;
    detail = d < 2.5f ? 1 : d < 5 ? .72f : .52f;
}
int sides(int n) {
    int k = (int)(n * detail + .5f);
    return k < 4 ? 4 : k;
}
Frame stood(V at, float turn, float size) {
    float s = size * sinf(turn), c = size * cosf(turn);
    return (Frame){at, {c, 0, -s}, {0, size, 0}, {s, 0, c}};
}
Frame joint(const Frame *f, V at, float yaw_, float pitch_, float roll_) {
    float s = sinf(yaw_), c = cosf(yaw_), sp = sinf(pitch_), cp = cosf(pitch_), sr = sinf(roll_), cr = cosf(roll_);
    V z = {s * cp, sp, c * cp}, x = {c, 0, -s}, y = {-s * sp, cp, -c * sp};
    V a = add((V){x.x * cr, x.y * cr, x.z * cr}, y, sr), b = add((V){y.x * cr, y.y * cr, y.z * cr}, x, -sr);
    Frame k = {.o = to(f, at)};
    k.x = add(add((V){f->x.x * a.x, f->x.y * a.x, f->x.z * a.x}, f->y, a.y), f->z, a.z);
    k.y = add(add((V){f->x.x * b.x, f->x.y * b.x, f->x.z * b.x}, f->y, b.y), f->z, b.z);
    k.z = add(add((V){f->x.x * z.x, f->x.y * z.x, f->x.z * z.x}, f->y, z.y), f->z, z.z);
    return k;
}
// The light's from above, and a little from one side. What's underneath goes
// warm and plum colored, and never black.
Color lit(Color c, V n) {
    int k = (int)(256 * (.8f + .25f * n.y + .06f * n.x + .04f * n.z)), r = (c >> 16) * k >> 8, g = (int)(c >> 8 & 255) * k >> 8, b = (int)(c & 255) * k >> 8;
    c = (Color)min(r, 255) << 16 | (Color)min(g, 255) << 8 | (Color)min(b, 255);
    float dusk = .13f - .17f * n.y;
    return dusk > 0 ? mixed(c, 0x5a3550, dusk > .24f ? .24f : dusk) : c;
}
void tri3(V a, V b, V c, Color p, Color q, Color r) {
    if (nv + 3 > COUNT(verts))
        abort();
    V at[] = {a, b, c};
    Color col[] = {p, q, r};
    for (int i = 0; i < 3; i++)
        verts[nv++] = (Vertex){at[i].x, at[i].y, at[i].z, col[i] >> 16, col[i] >> 8, col[i], 255};
}
void quad3(V a, V b, V c, V d, Color p, Color q, Color r, Color s) {
    tri3(a, b, c, p, q, r);
    tri3(c, d, a, r, s, p);
}
void rod(const Frame *f, V a, V b, float r, float s, int n, Color c) {
    float k = sqrtf(dot3(f->z, f->z));
    limb(to(f, a), to(f, b), r * k, s * k, n, c);
}
enum { MOST_AROUND = 20 };
// Every ring's one of a few sizes, so the going round is only worked out once.
static const V *round_(int n) {
    static V all[MOST_AROUND + 1][MOST_AROUND + 1];
    if (!all[n][0].y)
        for (int j = 0; j <= n; j++)
            all[n][j] = (V){sinf(2 * PI * (j % n) / n), cosf(2 * PI * (j % n) / n), 0};
    return all[n];
}
typedef struct { // The way it's facing, with the size taken out
    Frame f;
} World;
static World turnedBy(const Frame *f) {
    float k = 1 / sqrtf(dot3(f->y, f->y));
    return (World){{{0, 0, 0}, {f->x.x * k, f->x.y * k, f->x.z * k}, {f->y.x * k, f->y.y * k, f->y.z * k}, {f->z.x * k, f->z.y * k, f->z.z * k}}};
}
static inline V inWorld(const World *w, V n) {
    return to(&w->f, n);
}
static Color one;
static Color only(V at, V out, float u) {
    (void)at, (void)out, (void)u;
    return one;
}
void globe(const Frame *f, V c, V r, int rings, int n, Dye dye) {
    V last[MOST_AROUND + 1], now[MOST_AROUND + 1];
    Color was[MOST_AROUND + 1], is[MOST_AROUND + 1];
    n = min(sides(n), MOST_AROUND);
    rings = max(3, (int)(rings * detail + .5f));
    const V *trig = round_(n);
    const World world = turnedBy(f);
    const V flat = {1 / r.x, 1 / r.y, 1 / r.z};
    for (int i = 0; i <= rings; i++) { // From the back of the head to the end of the nose
        float a = PI * i / rings, w = sinf(a), z = -cosf(a);
        for (int j = 0; j <= n; j++) {
            V u = {w * trig[j].x, w * trig[j].y, z}, p = {c.x + u.x * r.x, c.y + u.y * r.y, c.z + u.z * r.z};
            V out = unit((V){u.x * flat.x, u.y * flat.y, u.z * flat.z});
            now[j] = to(f, p);
            is[j] = lit(dye(p, out, i / (float)rings), inWorld(&world, out));
        }
        for (int j = 0; i && j < n; j++) {
            if (i > 1)
                tri3(last[j], last[j + 1], now[j + 1], was[j], was[j + 1], is[j + 1]);
            if (i < rings)
                tri3(last[j], now[j + 1], now[j], was[j], is[j + 1], is[j]);
        }
        for (int j = 0; j <= n; j++)
            last[j] = now[j], was[j] = is[j];
    }
}
void bead(const Frame *f, V c, V r, int n, Color col) {
    one = col;
    globe(f, c, r, n > 7 ? 5 : 4, n, only);
}
static float curve(float a, float b, float c, float d, float u) { // Through b and c, minding a and d
    return b + .5f * u * (c - a + u * (2 * a - 5 * b + 4 * c - d + u * (3 * (b - c) + d - a)));
}
static Hoop hoopAt(const Hoop *h, int count, float u) {
    float s = clamp(u, 0, 1) * (count - 1);
    int i = min((int)s, count - 2);
    const Hoop *b = h + i, *c = b + 1, *a = i ? b - 1 : b, *d = i + 2 < count ? c + 1 : c;
    s -= i;
#define ALONG(m) curve(a->m, b->m, c->m, d->m, s)
    Hoop k = {{ALONG(at.x), ALONG(at.y), ALONG(at.z)}, ALONG(w), ALONG(t), ALONG(b)};
#undef ALONG
    k.w = fmaxf(k.w, .0005f), k.t = fmaxf(k.t, .0005f), k.b = fmaxf(k.b, .0005f);
    return k;
}
typedef struct {
    Hoop h;
    V d, s, u;
    float slope;
} Slice;
static Slice slice(const Hoop *h, int count, float u, V hint) {
    Hoop a = hoopAt(h, count, u - .04f), b = hoopAt(h, count, u + .04f);
    Slice k = {.h = hoopAt(h, count, u)};
    V d = add(b.at, a.at, -1);
    float l = sqrtf(dot3(d, d));
    k.d = unit(d);
    k.s = unit(cross3(hint, k.d));
    k.u = cross3(k.d, k.s);
    k.slope = l > 1e-5f ? clamp((b.w + b.t - a.w - a.t) * .5f / l, -2, 2) : 0;
    return k;
}
static inline V onSlice(const Slice *k, float s, float c, V *out) {
    float up = c > 0 ? k->h.t : k->h.b;
    V p = add(add(k->h.at, k->s, s * k->h.w), k->u, c * up);
    float x = s * up, y = c * k->h.w, l = 1 / sqrtf(x * x + y * y); // Square to the side of an oval
    V n = add(add((V){k->d.x * -k->slope, k->d.y * -k->slope, k->d.z * -k->slope}, k->s, x * l), k->u, y * l);
    float m = 1 / sqrtf(1 + k->slope * k->slope);
    *out = (V){n.x * m, n.y * m, n.z * m};
    return p;
}
V skin(const Hoop *h, int count, float u, float a, V hint, V *out) {
    Slice k = slice(h, count, u, hint);
    return onSlice(&k, sinf(a), cosf(a), out);
}
void pelt(const Frame *f, const Hoop *h, int count, int cuts, int n, V hint, Dye dye) {
    V last[MOST_AROUND + 1], now[MOST_AROUND + 1];
    Color was[MOST_AROUND + 1], is[MOST_AROUND + 1];
    n = min(sides(n), MOST_AROUND);
    int rings = (count - 1) * cuts;
    if (detail < 1 && cuts > 1)
        rings = (int)(rings * detail);
    const V *trig = round_(n);
    const World world = turnedBy(f);
    for (int i = 0; i <= rings; i++) {
        float u = i / (float)rings;
        Slice k = slice(h, count, u, hint);
        for (int j = 0; j <= n; j++) {
            V out, p = onSlice(&k, trig[j].x, trig[j].y, &out);
            now[j] = to(f, p);
            is[j] = lit(dye(p, out, u), inWorld(&world, out));
        }
        for (int j = 0; i && j < n; j++)
            quad3(last[j], last[j + 1], now[j + 1], now[j], was[j], was[j + 1], is[j + 1], is[j]);
        if ((!i || i == rings) && k.h.w > .004f) { // Round it off, rather than leave a hole
            V end = add(k.h.at, k.d, (i ? .3f : -.3f) * k.h.w), way = i ? k.d : (V){-k.d.x, -k.d.y, -k.d.z};
            Color c = lit(dye(end, way, u), outward(f, way));
            for (int j = 0; j < n; j++)
                tri3(to(f, end), now[j], now[j + 1], c, is[j], is[j + 1]);
        }
        for (int j = 0; j <= n; j++)
            last[j] = now[j], was[j] = is[j];
    }
}
void plainPelt(const Frame *f, const Hoop *h, int count, int cuts, int n, V hint, Color c) {
    one = c;
    pelt(f, h, count, cuts, n, hint, only);
}
// One lick of fur. Widest in the middle, so that a lot of them together look
// soft, and not like somebody you shouldn't sit on.
void tuft(const Frame *f, V root, V way, V out, float width, float len, Color a, Color b) {
#if defined(DF_IOS_PORT)
    if (dfFurLock(f,root,way,out,width,len,a,b)) return;
#endif
    way = unit(way);
    V side = unit(cross3(way, out)), mid = add(add(root, way, .36f * len), out, .12f * width), tip = to(f, add(root, way, len));
    V r = to(f, root), l = to(f, add(mid, side, -width)), m = to(f, add(mid, side, width));
    Color c = blend(a, b, .4f);
    tri3(r, l, tip, a, c, b);
    tri3(r, tip, m, a, b, c);
}
void furry(const Frame *f, const Hoop *h, int count, V hint, Dye dye, const Fur *k) {
    int along = max(2, (int)(k->along * detail + .5f)), around = max(2, (int)(k->around * detail + .5f));
    const World world = turnedBy(f);
    float grow = 1 + .4f * (1 - detail);
#if defined(DF_IOS_PORT)
    if (dfGroomFine()) {
        around+=around/3;
        grow*=.86f;
    }
#endif
    for (int i = 0; i < along; i++) {
        float u = k->u0 + (k->u1 - k->u0) * (i + .5f) / along;
        Slice s = slice(h, count, u, hint);
        for (int j = 0; j < around; j++) {
            float odd = (i * 7 + j * 5) % 5 * .25f - .5f, a = k->a0 + (k->a1 - k->a0) * (j + .5f + .5f * (i % 2) - .25f) / around;
#if defined(DF_IOS_PORT)
            if (dfGroomFine()) {
                // Stagger locks around the body without swimming as it bends.
                float seed=i*11.7f+j*4.83f;
                odd=.49f*sinf(seed);
                a+=.23f*sinf(1.4f*seed)*(k->a1-k->a0)/around;
            }
#endif
            V out, p = onSlice(&s, sinf(a), cosf(a), &out), way = add(add((V){k->sweep.x, k->sweep.y, 0}, s.d, k->sweep.z), out, k->lift);
            way.x += k->sway * sinf(i * 1.3f + j);
            Color c = lit(dye(p, out, u), inWorld(&world, out));
            tuft(f, add(p, out, -.004f), way, out, k->width * grow, k->len * (1 + .3f * odd), c, blend(c, 0xfffaf0, clamp(k->paler * (1 + odd), 0, 1)));
        }
    }
}
void eyeball(const Frame *f, const Eye *e) {
#if defined(DF_IOS_PORT)
    const int n = dfGroomFine() ? 19 : min(sides(12), MOST_AROUND);
#else
    const int n = min(sides(12), MOST_AROUND);
#endif
    const V *trig = round_(n);
    V g = unit(e->gaze), s = unit(cross3((V){0, 1, 0}, g)), u = cross3(g, s), mid = to(f, add(e->at, g, e->r));
    const float ring[] = {e->pupil, e->iris, 1.45f}, thin[] = {1 - e->slit, 1, 1};
    V p[3][MOST_AROUND + 1];
    for (int i = 0; i < 3; i++) {
        float out = e->r * sinf(ring[i]);
        V hub = add(e->at, g, e->r * cosf(ring[i]));
        for (int j = 0; j <= n; j++)
            p[i][j] = to(f, add(add(hub, s, out * trig[j].y * thin[i]), u, out * trig[j].x));
    }
    const Color edge = lit(e->white, outward(f, g)), far = shade(edge, .7f);
    for (int j = 0; j < n; j++) {
        Color a = blend(e->light, e->dark, .5f + .5f * trig[j].x), b = blend(e->light, e->dark, .5f + .5f * trig[j + 1].x); // Lit from underneath, the way that eyes are
        tri3(mid, p[0][j], p[0][j + 1], 0x100e16, 0x100e16, 0x100e16);
        quad3(p[0][j], p[0][j + 1], p[1][j + 1], p[1][j], a, b, e->dark, e->dark);
        quad3(p[1][j], p[1][j + 1], p[2][j + 1], p[2][j], edge, edge, far, far);
    }
    // The light in it's always on the same side, whichever way anybody's looking
    for (int k = 0; k < (detail > .6f ? 2 : 1); k++) {
        float r = k ? .11f : .2f, x = k ? -.24f : .28f, y = k ? -.3f : .34f;
        V c = add(add(add(e->at, g, e->r * (k ? .95f : .92f)), s, e->r * x), u, e->r * y);
        for (int j = 0; j < 5; j++) {
            float a = 2 * PI * j / 5, b = 2 * PI * (j + 1) / 5;
            tri3(to(f, c), to(f, add(add(c, s, e->r * r * cosf(a)), u, e->r * r * sinf(a))), to(f, add(add(c, s, e->r * r * cosf(b)), u, e->r * r * sinf(b))), 0xffffff, 0xffffff, 0xffffff);
        }
    }
#if defined(DF_IOS_PORT)
    enum { MAX_DOWN = 5, ACROSS = 14 };
    const int rows=dfGroomFine() ? MAX_DOWN : 3;
#else
    enum { rows = 3, MAX_DOWN = 3, ACROSS = 8 };
#endif
    const World world = turnedBy(f);
    int m = max(4, sides(ACROSS));
    for (int k = 0; k < 2; k++) {
        float open = k ? -.95f : .95f, edge_ = open + (-.32f - open) * (k ? e->lower : e->upper), back = k ? -1.75f : 1.75f;
#if defined(DF_IOS_PORT)
        // Upper and lower lids follow different arcs. Bring both to the
        // same lash line at full closure, including a long sleeping pose.
        if (k) edge_+=(-.32f-edge_)*easy(.63f,1,e->upper);
#endif
        V q[MAX_DOWN + 1][ACROSS + 1];
        Color c[MAX_DOWN + 1][ACROSS + 1];
        for (int i = 0; i <= rows; i++) {
#if defined(DF_IOS_PORT)
            float sweep=(float)i/rows;
            if (i==1 && rows==5) sweep=.045f;  // narrow lash line follows the moving lid
            float el=edge_+(back-edge_)*sweep, ce=cosf(el), se=sinf(el);
#else
            float el = edge_ + (back - edge_) * i / rows, ce = cosf(el), se = sinf(el);
#endif
            V way = add((V){g.x * ce, g.y * ce, g.z * ce}, u, se);
            for (int j = 0; j <= m; j++) {
                float az = -1.5f + 3.f * j / m, ca = cosf(az);
                V out = add((V){way.x * ca, way.y * ca, way.z * ca}, s, sinf(az));
                q[i][j] = to(f, add(e->at, out, e->r * 1.12f));
#if defined(DF_IOS_PORT)
                Color pigment=i ? e->lid : shade(e->lid,.43f);
                c[i][j]=lit(pigment,inWorld(&world,out));
#else
                c[i][j] = lit(i ? e->lid : shade(e->lid, .72f), inWorld(&world, out));
#endif
            }
        }
        for (int i = 0; i < rows; i++)
            for (int j = 0; j < m; j++)
                quad3(q[i][j], q[i][j + 1], q[i + 1][j + 1], q[i + 1][j], c[i][j], c[i][j + 1], c[i + 1][j + 1], c[i + 1][j]);
    }
}
