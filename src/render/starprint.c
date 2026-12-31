#include "interface.h"
#include "room.h"
#if defined(__APPLE__)
#include "DFPanels.h"
#endif

// Joined points copied from the children's punched ribbons. Five drawings
// share one alphabet at the eyepiece, on the ceiling and on the cards.
typedef struct {
    int8_t x, y;
} Stitch;
enum { GAP = 120 };
#define CUT {GAP, 0}
static const Stitch fish[] = {
    {-39, 8},  {-21, 0},  {7, -6},   {34, -5},  {52, 3},    {62, 14},   {46, 25},
    {22, 29},  {-5, 29},  {-27, 21}, {-39, 15}, {-65, 33},  {-59, 11},  {-68, -10},
    {-39, 8},  {-39, 15}, CUT,       {-20, 4},  {-33, -19}, {-33, -47}, {-16, -34},
    {8, -25},  {19, -6},  CUT,       {-18, 0},  {-23, -26}, {-2, -9},   CUT,
    {-11, 14}, {15, 0},   {29, -22}, {32, 1},   {21, 18},   {-3, 24},   {-11, 14},
    CUT,       {40, -1},  {34, 12},  {41, 20},  CUT,        {47, 8},    {46, 8},
    CUT,       {50, 18},  {56, 18},  CUT,       {8, 29},    {-13, 43},  {-13, 30}};
static const Stitch pot[] = {
    {-26, -13}, {27, -13}, {34, 1},    {58, -16},  {66, -11},  {47, 9},   {34, 12},   {27, 25},
    {-22, 25},  {-34, 14}, {-33, -1},  {-26, -13}, CUT,        {-33, 0},  {-53, -13}, {-60, -5},
    {-55, 10},  {-34, 12}, CUT,        {-24, -15}, {-29, -33}, {-9, -44}, {11, -41},  {22, -28},
    {20, -15},  CUT,       {-14, -14}, {-10, -22}, {-3, -22},  {1, -14},  CUT,        {-30, 8},
    {-17, 13},  {14, 13},  {34, 7},    CUT,        {-15, 26},  {-10, 35}, {-27, 43},  {-20, 51},
    {-2, 41},   {-2, 26},  CUT,        {11, 25},   {9, 42},    {37, 40},  {33, 34},   {21, 33},
    {23, 26},   CUT,       {54, -23},  {45, -32},  {53, -44},  {42, -54}, CUT,        {-25, 0},
    {-21, 4},   {-18, 0}};
static const Stitch post[] = {
    {-12, 14},  {-24, 26},  {-42, 37},  {-57, 35},  {-65, 24}, {-60, 15}, {-50, 12}, {-46, 18},
    {-51, 24},  {-57, 21},  CUT,        {-54, 32},  {-35, 22}, {-22, 5},  {-3, -5},  {17, -3},
    {28, -23},  {26, -43},  {39, -31},  {52, -31},  {53, -25}, {69, -21}, {65, -11}, {44, -10},
    {36, -3},   {29, 17},   {21, 26},   {6, 26},    {1, 20},   {-12, 14}, CUT,       {41, -30},
    {43, -45},  {51, -32},  CUT,        {45, -23},  {44, -22}, CUT,       {12, -6},  {-4, -34},
    {-45, -51}, {-31, -32}, {-53, -25}, {-31, -16}, {-42, -6}, {-9, -9},  {8, 6},    CUT,
    {-36, -43}, {2, -13},   {-28, -24}, CUT,        {-13, 18}, {-18, 36}, {-4, 36},  {-7, 22},
    CUT,        {30, 17},   {40, 29},   {54, 29},   {42, 18},  {32, 10},  CUT,       {-6, 1},
    {22, 1},    {22, 20},   {-6, 20},   {-6, 1},    {8, 13},   {22, 1}};
static const Stitch wing[] = {{-48, 39}, {-51, 21},  {-38, -6}, {-12, -24}, {22, -29}, {67, -47},
                              {43, -16}, {13, -9},   {54, -16}, {30, 3},    {6, 7},    {39, 6},
                              {15, 21},  {-6, 20},   {17, 26},  {-5, 33},   {-27, 30}, {-48, 39},
                              CUT,       {-63, 47},  {-22, 13}, {7, -6},    {44, -28}, CUT,
                              {-23, 13}, {-18, -12}, CUT,       {-22, 13},  {9, 15}};
static const Stitch snail[] = {
    {-50, 23}, {-55, 6},  {-50, -17}, {-29, -33}, {-8, -36}, {16, -24},  {25, -5},
    {22, 16},  {10, 25},  {-17, 22},  {-30, 10},  {-29, -6}, {-14, -17}, {1, -13},
    {8, -3},   {2, 8},    {-9, 9},    {-12, 1},   {-6, -3},  CUT,        {-51, 21},
    {-67, 35}, {-19, 32}, {12, 37},   {43, 34},   {55, 18},  {60, -3},   {53, -13},
    {39, -9},  {35, 8},   {22, 16},   CUT,        {42, -10}, {28, -33},  {27, -39},
    {33, -41}, {35, -36}, {28, -33},  CUT,        {54, -12}, {57, -36},  {62, -40},
    {66, -36}, {64, -31}, {57, -36},  CUT,        {48, 4},   {53, 6},    {58, 2}};
#undef CUT
typedef struct {
    const Stitch *path;
    int size;
    Color tone;
    Stitch pins[3];
} Pattern;
#define DESIGN(a, c) a, COUNT(a), c
static const Pattern patterns[] = {{DESIGN(fish, 0x76efff), {{-59, 11}, {-33, -47}, {62, 14}}},
                                   {DESIGN(pot, 0xffae7b), {{-60, -5}, {53, -44}, {37, 40}}},
                                   {DESIGN(post, 0xceadff), {{-57, 35}, {-45, -51}, {69, -21}}},
                                   {DESIGN(wing, 0x80ffdc), {{-48, 39}, {67, -47}, {39, 6}}},
                                   {DESIGN(snail, 0xffbf5b), {{-67, 35}, {-8, -36}, {60, -3}}}};
#undef DESIGN

static const Pattern *homePicture(const Save *p, int n) {
    return patterns + (n ? n - 1 : (p->keeper & RAISED_WING) ? 3 : 4);
}
typedef struct {
    Point center;
    float scale;
    int turn;
} Frame;
static Point placed(Frame f, Stitch s) {
    int x = s.x, y = s.y;
    for (int k = 0; k < f.turn; k++) {
        int tmp = x;
        x = -y;
        y = tmp;
    }
    return (Point){f.center.x + f.scale * x, f.center.z + f.scale * y};
}
static Point radial(Point p, float angle, float r) {
    return (Point){p.x + r * cosf(angle), p.z + r * sinf(angle)};
}
static void dial(Point p, float r, float w, int n, Color c, int alpha) {
    Point a = {p.x + r, p.z}, b = {p.x + r - w, p.z};
    for (int i = 1; i <= n; i++) {
        Point u = radial(p, i * (2 * PI / n), r), v = radial(p, i * (2 * PI / n), r - w);
        inkFace(a, u, b, c, alpha);
        if (w < r)
            inkFace(u, v, b, c, alpha);
        a = u;
        b = v;
    }
}
static void stroke(Point a, Point b, float width, Color c, int alpha) {
    float x = b.x - a.x, y = b.z - a.z, r = .5f * width / fmaxf(.001f, dist(x, y));
    Point u = {a.x + r * y, a.z - r * x}, v = {a.x - r * y, a.z + r * x};
    Point m = {b.x + r * y, b.z - r * x}, n = {b.x - r * y, b.z + r * x};
    inkFace(u, m, v, c, alpha);
    inkFace(v, m, n, c, alpha);
}
static void glint(Point p, float r, Color c) {
    for (int i = 0; i < 4; i++) {
        Point a = radial(p, i * PI * .5f, r);
        Point b = radial(p, (i - .5f) * PI * .5f, .38f * r);
        Point d = radial(p, (i + .5f) * PI * .5f, .38f * r);
        inkFace(p, b, a, c, 255);
        inkFace(p, a, d, c, 255);
    }
}
static void tracePlate(const Pattern *q, Frame f, float time) {
    for (int i = 0; i < q->size; i++) {
        Stitch s = q->path[i];
        if (s.x == GAP)
            continue;
        Point p = placed(f, s);
        if (i && q->path[i - 1].x != GAP) {
            Point b = placed(f, q->path[i - 1]);
            stroke(b, p, 6 * f.scale, q->tone, 41);
            stroke(b, p, 1.7f * f.scale, q->tone, 255);
        }
        if (i % 4 == 0)
            glint(p, 4.3f * f.scale + 1.2f * sinf(time * 3 + i), CREAM);
        else
            dial(p, 1.55f * f.scale, 1.55f * f.scale, 5, CREAM, 255);
    }
}
static void skyField(int x, int y, int w, int h, int n, float time) {
    for (int i = 0; i < n; i++) {
        int u = x + (73 * i + 17 * i * i + 5) % w, v = y + (131 * i + 67 * i * i + 3) % h;
        if (i % 6 == 1)
            glint((Point){u, v}, 3.6f + 1.5f * sinf(i * 4 + time * 2), i % 3 ? 0x93a7d8 : CREAM);
        else
            rect(u, v, 2 + i % 2, 2 + i % 2, i % 2 ? 0x859bd5 : 0xffcc9b, 156);
    }
}
static void registerMarks(const Pattern *q, Frame f, bool moving, bool matched) {
    for (int i = 0; i < 3; i++) {
        Point p = placed(f, q->pins[i]);
        if (moving) {
            dial(p, 6, 6, 12, matched ? TEAL : 0xf9feff, 255);
            glint(p, 9, 0xffffff);
        } else {
            dial(p, 13, 5, 19, 0x211639, 245);
            dial(p, 12, 3.5f, 18, matched ? TEAL : GOLD, 255);
            if (!matched) {
                int x = p.x, y = p.z;
                rect(x - 1, y - 17, 2, 6, GOLD, 255);
                rect(x - 1, y + 11, 2, 6, GOLD, 255);
            }
        }
    }
}

static void cottageSky(const Game *g, float t) {
    const Save *p = &g->p;
    int i = g->scope.image;
    const Pattern *q = homePicture(p, i);
    rect(0, 0, 640, 480, 0x101731, 244);
    for (int k = 0; k < 16; k++)
        rect(0, k * 30, 640, 30, 0x5a448c, 18 + 6 * k);
    skyField(12, 36, 616, 348, 121, t);
    Point pivot = {320, 222};
    for (int k = 0; k < 3; k++)
        dial(pivot, 176 - k * 9, 1.1f, 72, q->tone, 39);
    for (int j = -1; j <= 1; j += 2) {
#if defined(__APPLE__)
        if (TOUCH_UI) {
            dfArrowButton(288+235*j,185,64,j<0 ? LEFT : RIGHT,j<0 ? "Previous picture" : "Next picture");
            continue;
        }
#endif
        Point h = {320 + j * 235, 217};
        dial(h, 27, 2, 24, GOLD, 200);
        Point r = {h.x + 6 * j, 217};
        stroke((Point){h.x - 4 * j, 206}, r, 3, GOLD, 255);
        stroke((Point){h.x - 4 * j, 228}, r, 3, GOLD, 255);
    }
    Frame f = {{320 + sinf(t * .27f) * 6, 222 + cosf(t * .41f) * 4}, 2.41f, 0};
    tracePlate(q, f, t);
    registerMarks(q, f, true, false);
    const char *name = i                           ? slides[i - 1].name
                       : (p->keeper & RAISED_WING) ? "The road on golden wings"
                                                   : "The horn snail";
    label(-320, 20, 1, GOLD, "%s", name);
    int count = 1 + picturesMade(p);
    for (int k = 0, j = 0; k <= 3; k++) {
        if (!hasSlide(p, k))
            continue;
        int x = 320 - (count - 1) * 15 + j++ * 30;
        if (favoriteSlide(p) == k)
            icon(x - 10, 376, 20, I_HEART, CREAM);
        icon(x - 10, 397, 20, k == i ? I_SPARK : I_BEZEL, k == i ? GOLD : MUTED);
    }
    rect(0, 425, 640, 55, INK, 237);
    label(-320, 440, 0, TEAL, "Left / Right   Picture      A   Set favorite      B   Back");
}
void printPanel(const Game *g) {
    float t = g->poseTime * DT;
    if (g->p.area == HOME) {
        cottageSky(g, t);
        return;
    }
    const Scope *s = &g->scope;
    const Slide *d = slides + s->image;
    const Pattern *q = patterns + s->image;
    bool ready = alignedSlide(s);
    Point c = {194, 211};
    const float pitch = 10;
#if defined(__APPLE__)
    _Static_assert(DF_PLATE_STEP==10,"Drag and optical spacing agree");
#endif
    Frame goal = {{c.x + d->x * pitch, c.z + d->y * pitch}, 1.15f, 0};
    Frame f = {{c.x + s->x * pitch, c.z + s->y * pitch}, 1.15f, (4 + s->turn - d->turn) % 4};
    rect(0, 0, 640, 480, 0x151a34, 248);
    skyField(7, 8, 625, 385, 68, t);
    dial(c, 182, 182, 72, 0x593843, 255);
    dial(c, 181, 2, 72, 0xe09c60, 255);
    dial(c, 171, 171, 72, 0x151534, 255);
    dial(c, 170, 4, 72, 0xc18651, 255);
    dial(c, 155, 155, 72, 0x152347, 255);
    dial(c, 153, 2, 72, 0x99694d, 255);
    for (int j = 0; j < 60; j++) {
        float a = j * (2 * PI / 60);
        stroke(radial(c, a, 155), radial(c, a, j % 5 ? 159 : 165), j % 5 ? 1.4f : 2.8f, GOLD, 255);
    }
    for (int i = -5; i <= 5; i++) {
        rect(c.x + pitch * i - 1, c.z - 4, 2, 8, 0x93a7c7, 100);
        rect(c.x - 4, c.z + pitch * i - 1, 8, 2, 0x93a7c7, 100);
    }
    skyField(88, 107, 209, 205, 47, t);
    for (int i = 0; i < 4; i++) {
        Point screw = radial(c, PI / 4 + i * PI / 2, 176);
        dial(screw, 6, 6, 10, 0x432b35, 255);
        glint(screw, 8, CREAM);
    }
    tracePlate(q, f, t);
    registerMarks(q, goal, false, ready);
    registerMarks(q, f, true, ready);
    label(-194, 3, 0, GOLD, "THE NIGHT GLASS");
    if (!TOUCH_UI) label(-194, 396, 0, ready ? TEAL : CREAM, "%s",
          ready ? "A   Take the picture" : "D-pad   Slide     X   Turn");
    int x = 388;
    rect(x, 40, 237, 345, 0x1c2542, 253);
    rect(x, 40, 237, 3, GOLD, 233);
    rect(x, 382, 237, 3, GOLD, 233);
    label(-507, 55, 0, q->tone, "%s", d->name);
    rect(398, 90, 217, 1, MUTED, 100);
    paragraph(ready      ? "All three stars fit!"
              : s->flash ? "Almost. The three big stars go in the rings."
                         : "Fit the big stars into the three gold rings.",
              401, 103, 212, CREAM);
    if (ready) {
        icon(490, 204, 36, I_CHECK, TEAL);
        paragraph("Hold the glass still and take a picture.", 401, 258, 212, CREAM);
    } else if (s->help) {
        int dx = d->x - s->x, dy = d->y - s->y, r = (4 + d->turn - s->turn) % 4;
        label(402, 219, 0, GOLD, "Try this");
        label(402, 257, 0, r ? TEAL : MUTED, TOUCH_UI ? "Turns     %d" : "X   Turn     %d", r);
        label(402, TOUCH_UI ? 283 : 291, 0, dx ? TEAL : MUTED, TOUCH_UI ? "%s %d" : "%s    %d", dx < 0 ? "Left" : "Right",
              dx < 0 ? -dx : dx);
        label(402, TOUCH_UI ? 309 : 325, 0, dy ? TEAL : MUTED, TOUCH_UI ? "%s %d" : "%s    %d", dy < 0 ? "Up" : "Down",
              dy < 0 ? -dy : dy);
    } else {
        icon(491, 196, 31, I_SPARK, GOLD);
        paragraph(d->clue, 401, 239, 212, q->tone);
    }
    if (TOUCH_UI) {
#if defined(__APPLE__)
        label(-509,8,0,MUTED,"%d   /   3   kept",picturesMade(&g->p));
        const int keys[]={LEFT,UP,DOWN,RIGHT};
        const char *const names[]={"Slide left","Slide up","Slide down","Slide right"};
        for (int i=0;i<4;++i) dfArrowButton(374+i*64,348,60,keys[i],names[i]);
#endif
        if (!ready) drawText(-194,389,0,TEAL,"Drag to slide the glass",338);
        touchButton(19,415,125,61,"Back",B);
        touchButton(150,415,147,61,s->help ? "Hide hint" : "Hint",Y);
        if (!ready) touchButton(303,415,126,61,"Turn",X);
        touchButton(ready ? 303 : 435,415,ready ? 318 : 186,61,ready ? "Take the picture" : "Check",A);
        return;
    }
    label(-509, 396, 0, MUTED, "%d   /   3   kept", picturesMade(&g->p));
    rect(0, 429, 640, 51, INK, 248);
    label(-320, 442, 0, TEAL, "A   %s         Y   %s         B   Back", ready ? "Print" : "Check",
          s->help ? "Hide hint" : "Hint");
}

// A suspended image just under the rafters. Tilt toward the door so
// even a small traveler can see it on the way in. No second texture.
static V inAir(Stitch s, float t) {
    float h = -s.y * .0215f;
    return (V){s.x * .026f + .086f * sinf(.3f * t), 3.87f + h * .78f + .047f * sinf(.5f * t),
               3.11f - .62f * h};
}
void starCeiling(const Game *g) {
    const Save *p = &g->p;
    if (!placedAt(p, NIGHT_GLASS))
        return;
    if (g->page == ARRANGE && g->room.spot == placedAt(p, NIGHT_GLASS) && !g->room.choice)
        return;
    const Pattern *q = homePicture(p, favoriteSlide(p));
    float t = g->poseTime * DT;
    for (int i = 0; i < q->size; i++) {
        if (q->path[i].x == GAP)
            continue;
        V a = inAir(q->path[i], t);
        if (i && q->path[i - 1].x != GAP) {
            V b = inAir(q->path[i - 1], t);
            float ang = atan2f(a.y - b.y, a.x - b.x);
            float x = .014f * sinf(ang), y = -.014f * cosf(ang);
            quad((V){a.x + x, a.y + y, a.z}, (V){a.x - x, a.y - y, a.z}, (V){b.x - x, b.y - y, b.z},
                 (V){b.x + x, b.y + y, b.z}, q->tone);
        }
        if (i % 3)
            continue;
        float r = .043f + .014f * sinf(2 * t + i);
        quad((V){a.x, a.y + r * 1.7f, a.z - .02f}, (V){a.x - r, a.y, a.z - .02f},
             (V){a.x, a.y - r * 1.7f, a.z - .02f}, (V){a.x + r, a.y, a.z - .02f}, 0xffed91);
    }
}
