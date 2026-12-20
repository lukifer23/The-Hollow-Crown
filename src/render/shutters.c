#include "interface.h"

// Angles are measured clockwise in eighths of a turn, like the cut
// channels in the shutters. Front faces sit a little closer to the aisle.
static V pane(float turn, float r, float z) {
    float a = turn * (PI / 4);
    return (V){r * sinf(a), 3.19f + r * cosf(a), z};
}
static void coin(V p, float r, Color c) {
    V q = {p.x, p.y + r, p.z};
    for (int i = 1; i <= 8; i++) {
        float a = i * PI / 4;
        V b = {p.x + sinf(a) * r, p.y + cosf(a) * r, p.z};
        tri(p, q, b, c);
        q = b;
    }
}
static void arcStrip(float a, float length, float inner, float outer, float z, Color c) {
    int n = (int)ceilf(fabsf(length) * 5);
    V u = pane(a, inner, z), v = pane(a, outer, z);
    for (int i = 1; i <= n; i++) {
        float s = a + length * i / n;
        V m = pane(s, inner, z), q = pane(s, outer, z);
        quad(u, m, q, v, c);
        u = m;
        v = q;
    }
}
static void stem(float a, float length, float r, float w, float z, Color c) {
    float dx = w * cosf(a * PI / 4), dy = -w * sinf(a * PI / 4);
    V p = pane(a, r, z), q = pane(a, r + length, z);
    quad((V){p.x + dx, p.y + dy, z}, (V){p.x - dx, p.y - dy, z}, (V){q.x - dx, q.y - dy, z},
         (V){q.x + dx, q.y + dy, z}, c);
}
static void trackGlass(float inner, float outer, float bend, float a, float z, float w, Color col) {
    float mid = (inner + outer) * .5f;
    arcStrip(a, bend, mid - w, mid + w, z, col);
    stem(a, mid - inner + w, inner, w, z, col);
    stem(a + bend, outer - mid + w, mid - w, w, z, col);
}
static void wheel(const Game *g, int ring, int lit) {
    const SchoolView *s = &g->school;
    const Shutter *r = shutters + ring;
    bool playing = g->page == ROSE_WINDOW && !(g->p.lark & EIGHTH_LIGHT);
    bool focus = playing && s->ring == ring;
    float a = ringPosition(&g->p, ring) + (playing ? s->tween[ring] : 0);
    float inner = .38f + ring * .52f, outer = inner + .52f;
    Color edge = focus ? 0xffe391 : 0x452c43;
    float f = ring < lit ? .91f : focus ? .653f : .376f;
    float z = 6.804f;
    for (int k = 0; k < PANES; k++) {
        float turn = a + k;
        V p = pane(turn - .464f, inner + .015f, z), q = pane(turn + .464f, inner + .015f, z);
        V u = pane(turn - .477f, outer - .017f, z), v = pane(turn + .477f, outer - .017f, z);
        V t = pane(turn, outer - .017f, z);
        tri(p, q, t, shade(r->glass, f * .71f));
        tri(p, t, u, shade(r->glass, f));
        tri(q, v, t, shade(r->glass, f * 1.18f));
    }
    arcStrip(0, 8, inner - .034f, inner + .04f, z - .033f, edge);
    arcStrip(0, 8, outer - .033f, outer + .016f, z - .033f, edge);
    trackGlass(inner, outer, r->bend, a, z - .064f, .106f, 0x17172e);
    Color ray = ring < lit ? 0xffcb4b : focus ? 0xd3f1fb : 0x7890b3;
    trackGlass(inner, outer, r->bend, a, z - .093f, .063f, ray);
    coin(pane(a, inner + .04f, z - .137f), .092f, ray);
    coin(pane(a + r->bend, outer - .035f, z - .137f), .091f, ray);
    if (ring < lit)
        trackGlass(inner, outer, r->bend, a, z - .16f, .023f, 0xfff8b5);
}

// A little bird with an upturned wing and a brass key. Repeated at the
// teacher's pane, outside the school and on the students' last boat.
void larkEmblem(V center, float size, bool lit) {
    static const float contour[][2] = {
        {-.99f, .158f},   {-.361f, .014f},  {.063f, .354f},   {.237f, .302f},  {-.13f, .932f},
        {.495f, .496f},   {.704f, .155f},   {1.031f, -.031f}, {.665f, -.103f}, {.371f, -.299f},
        {-.242f, -.245f}, {-.897f, -.387f}, {-.545f, -.096f}, {-.99f, .158f}};
    V middle = center;
    middle.y -= .037f * size;
    V last = {0};
    for (int i = 0; i < COUNT(contour); i++) {
        V pt = {center.x + contour[i][0] * size, center.y + contour[i][1] * size, center.z};
        if (i)
            tri(middle, last, pt,
                lit ? (i % 2 ? 0xffed88 : 0xf3a232) : (i % 2 ? 0xb7ece3 : 0x47bdb1));
        last = pt;
    }
    center.z -= .016f;
    coin((V){center.x + .49f * size, center.y + .128f * size, center.z}, .098f * size, INK);
    limb((V){center.x + .744f * size, center.y - .059f * size, center.z},
         (V){center.x + .744f * size, center.y - .671f * size, center.z}, .062f * size, .05f * size,
         4, 0xfdb844);
    coin((V){center.x + .837f * size, center.y - .581f * size, center.z}, .122f * size, 0xffdf77);
}

static void rose(const Game *g) {
    int lit = litRings(&g->p);
    bool complete = (g->p.lark & EIGHTH_LIGHT) != 0;
    V hub = pane(0, 0, 6.875f);
    coin(hub, 2.785f, 0x321d34);
    arcStrip(0, 8, 2.449f, 2.546f, 6.815f, 0xbe7346);
    arcStrip(0, 8, 2.372f, 2.428f, 6.8f, 0xffc15e);
    for (int i = 0; i < PANES; ++i) {
        V b = pane(i, 1.956f, 6.803f), t = pane(i, 2.461f, 6.803f);
        V l = pane(i - .392f, 2.23f, 6.803f), r = pane(i + .392f, 2.23f, 6.803f);
        Color color = complete ? (i % 2 ? 0xf78558 : 0xffbe45) : (i % 2 ? 0x583353 : 0x324069);
        tri(b, t, l, color);
        tri(r, b, t, shade(color, 1.22f));
        if (i < BOATS) {
            arcStrip(i - .069f, .138f, 2.075f, 2.298f, 6.743f, complete ? 0xffffc3 : 0x8996ae);
            coin(pane(i, 2.293f, 6.719f), .119f, complete ? 0xfffca9 : 0xb3acc1);
        }
    }
    larkEmblem(pane(7, 2.216f, 6.66f), .346f, lit == SHUTTERS);
    for (int i = 0; i < SHUTTERS; i++)
        wheel(g, i, lit);
    coin(pane(0, 0, 6.692f), .312f, 0x873550);
    stem(raySource, .418f, 0, .09f, 6.602f, 0xffce3e);
    for (int i = 0; i < PANES; i++)
        tri(pane(i - .376f, .125f, 6.558f), pane(i, .279f, 6.558f), pane(i + .376f, .125f, 6.558f),
            0xffda55);
    coin(pane(0, 0, 6.538f), .165f, 0xffffb2);
    if (lit < SHUTTERS) {
        float radius = .38f + lit * .52f;
        float pulse = sinf(g->poseTime * DT * 5.f);
        V at = pane(firstRay(lit), radius, 6.532f);
        coin(at, .12f + .021f * pulse, 0xff9334);
        at.z -= .025f;
        coin(at, .074f, 0xfffdbc);
    }
}

void schoolScene(const Game *g) {
    rose(g);
    bool done = g->p.lark & EIGHTH_LIGHT;
    if (g->page == ROSE_WINDOW)
        return;
    float time = g->poseTime * DT;
    // Project the window's colors on the floorboards once it is whole.
    if (done) {
        for (int i = 0; i < PANES; i++) {
            Color c = (Color[]){0xffb355, 0xdf6470, 0x6dd5c5, 0x737bda}[i % 4];
            float a = i * PI / 4;
            V v = {2.4f * sinf(a), .046f, 3.206f + 1.628f * cosf(a)};
            V edge = {v.x + .48f * cosf(a), .046f, v.z - .329f * sinf(a)};
            V foot = {v.x - .48f * cosf(a), .046f, v.z + .329f * sinf(a)};
            tri((V){0, .046f, 3.206f}, foot, edge, shade(c, .82f));
            tri((V){v.x * 1.24f, .046f, 3.206f + (v.z - 3.206f) * 1.24f}, edge, foot,
                shade(c, .94f));
        }
        for (int i = 0; i < 16; i++) {
            float t = fmodf(time * .24f + i * .618f, 1);
            V m = {2.26f * sinf(2.41f * i + .44f * t), .21f + 3.216f * t,
                   3.82f + 1.887f * cosf(1.91f * i)};
            coin(m, .017f + .028f * sinf(t * PI), 0xffe889);
        }
        taper(5.38f, 2.702f, 2.8f, .24f, .131f, .182f, 6, 0xffc262);
        taper(5.38f, 2.884f, 2.8f, .132f, .057f, .334f, 6, 0xffed75);
        for (int i = 0; i < 7; i++)
            box3(-5.446f, .98f, 3.763f - .316f * i, .023f, .174f, .074f,
                 i % 2 ? 0xf79b51 : 0x7cc8ff);
    }
}

void rosePanel(const Game *g) {
    const SchoolView *s = &g->school;
    const Save *p = &g->p;
    int lit = litRings(p);
    bool done = (p->lark & EIGHTH_LIGHT) != 0;
    panel(390, 22, 237, 381);
    label(-508, 35, 0, GOLD, "The Eighth Window");
    rect(404, 67, 208, 1, 0x92574e, 255);
    if (done) {
        icon(477, 82, 64, I_SUN, GOLD);
        label(-508, 160, 0, TEAL, "Miss Lark   /   +30 XP");
        paragraph("She counted seven. They called back, 'Eight! We counted you too.'", 407, 203,
                  207, CREAM);
        paragraph("A click from the parcel cupboard.", 407, 328, 207, GOLD);
    } else {
        label(-508, 79, 0, CREAM, "Join the gold line");
        for (int i = 0; i < SHUTTERS; i++) {
            int y = 120 + 42 * i;
            if (s->ring == i)
                rect(403, y - 2, 211, 34, SELECTED, 255);
            icon(410, y, 27, i < lit ? I_CHECK : I_SUN, i < lit ? GOLD : shutters[i].glass);
            label(447, y + 2, 0, s->ring == i ? GOLD : CREAM, "%s", shutters[i].name);
            if (s->ring == i)
                label(556, y + 2, 0, CREAM, "<   >");
        }
        rect(404, 253, 208, 1, 0x985e46, 255);
        if (lit == SHUTTERS) {
            label(-508, 282, 0, GOLD, "All three connected");
            label(-508, 336, 0, TEAL, "A   Light the bird");
        } else if (s->help) {
            label(-508, 274, 0, TEAL, "Try the %s", shutters[lit].name);
            label(-508, 313, 0, GOLD, "Turn %s", nextTurn(p, lit) > 0 ? "right   >" : "<   left");
            label(-508, 362, 0, CREAM, "Y   Hide hint");
        } else {
            paragraph(s->wrong ? "The light stops here. Turn this ring."
                               : "Start in the middle. Turn a ring to catch the light.",
                      404, 267, 209, s->wrong ? GOLD : CREAM);
            label(-508, 361, 0, TEAL, "Y   Hint");
        }
    }
    panel(13, 414, 614, 52);
    if (done)
        label(-320, 428, 0, CREAM, "A   Step away from the window");
    else
        label(-320, 428, 0, CREAM,
              "Up / Down   Ring     Left / Right   Turn     A   Light     B   Back");
}
