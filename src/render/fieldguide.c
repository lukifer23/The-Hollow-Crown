#include "interface.h"
#include "rig.h"

Point footing(int area, float x, float z, float yaw, float size) {
    float s = sinf(yaw), c = cosf(yaw);
    float l = .55f * size, w = .26f * size;
    float forward = surface(area, x + s * l, z + c * l) - surface(area, x - s * l, z - c * l);
    float side = surface(area, x + c * w, z - s * w) - surface(area, x - c * w, z + s * w);
    return (Point){clamp(side / (2 * w), -.37f, .37f), clamp(forward / (2 * l), -.51f, .51f)};
}

void showWildlife(const Game *g) {
    const int area = g->p.area;
    float t = g->tick * DT;
    for (int n = 0; n < FLOCK_SIZE; n++) {
        const Habitat *h = habitat + n;
        if (h->area != area)
            continue;
        const Animal *a = g->wild.animal + n;
        float x = a->at.x, z = a->at.z, d = dist(eye.x - x, eye.z - z);
        if (d > 23 || d < .81f || !inView(x, z, 1.56f))
            continue;
        float r = kinds[h->kind].radius;
        contact(area, x, z, r * 1.46f, r * 1.34f, h->kind == SKIMMER ? 78 : 149);
        wildModel(h->kind, (V){x, surface(area, x, z) + a->lift, z}, a->face, t + n * 2.43f,
                  a->phase, a->pace, h->size,
                  h->kind == WIND_FAWN ? footing(area, x, z, a->face, h->size) : (Point){0});
        stats.actors++;
    }
}
void guidePortrait(Game *g) {
    int kind = g->row;
    float t = g->poseTime * DT;
    eye = (V){.824f, 1.39f, -2.88f};
    pitch = .159f;
    yaw = 0;
    furnishings(g);
    if (!(g->p.sketches & kinds[kind].stamp))
        return;
    static const float sizes[] = {1.559f, 1.224f, .59f, .833f};
    V at = {-.456f, kind == SKIMMER ? .981f : 0, 0};
    contact(HOME, at.x, at.z, .741f, .561f, 149);
    wildModel(kind, at, PI - .675f + .283f * sinf(t * 1.11f), t, t, .0f, sizes[kind], (Point){0});
    stats.actors++;
}
void guidePanel(Game *g) {
    int i = g->row;
    const AnimalKind *a = &kinds[i];
    panel(24, 24, 592, 63);
    icon(43, 39, 34, I_PAW, TEAL);
    label(86, 37, 1, GOLD, "Ivi's field guide");
    label(448, 43, 0, CREAM, "Page   %d / %d", i + 1, KINDS);
    bool found = g->p.sketches & a->stamp;
    panel(283, 96, 333, 363);
    label(-449, 111, 1, GOLD, "%s", a->name);
    label(306, 155, 0, TEAL, "%s", found ? "Sketch complete" : "Where to look");
    paragraph(found ? a->notes : a->habitat, 306, 189, 287, CREAM);
    if (!found)
        paragraph("Face it. Stand still and hold L1 or F to draw.", 306, 287, 287, GOLD);
    rect(306, 361, 289, 2, GOLD, 119);
    label(306, 376, 0, TEAL, "Left / Right    Turn page");
    label(306, 412, 0, CREAM, "A   Track quest      B   Back");
    for (int n = 0; n < KINDS; n++) {
        rect(39 + n * 56, 407, 49, 47, INK, 223);
        if (n == i)
            rect(39 + n * 56, 407, 49, 3, GOLD, 255);
        bool sketched = (g->p.sketches & kinds[n].stamp) != 0;
        icon(47 + n * 56, 414, 33, sketched ? I_CHECK : I_PAW, sketched ? TEAL : MUTED);
    }
}
void sketchView(const Game *g) {
    int n = g->wild.subject;
    const Animal *a = g->wild.animal + n;
    const Save *p = &g->p;
    float dx = a->at.x - p->x, dz = a->at.z - p->z;
    float d = dist(dx, dz);
    float height[] = {.42f, .58f, .96f, .10f};
    float width[] = {1.89f, 2.28f, 3.487f, 2.781f};
    int k = habitat[n].kind;
    float r = fminf(d, width[k]);
    eye.x = a->at.x - dx * r / d;
    eye.z = a->at.z - dz * r / d;
    float focus = surface(p->area, a->at.x, a->at.z) + height[k] + a->lift;
    eye.y = fmaxf(focus + .4f, surface(p->area, eye.x, eye.z) + .76f);
    yaw = atan2f(dx, dz);
    pitch = atan2f(eye.y - focus, r);
}
void sketchMeter(const Game *g) {
    int n = g->wild.subject;
    if (n < 0 || !outside(g->p.area) ||
        (!g->wild.progress && (!g->opt.guide || g->p.tracked != Q_WILD)))
        return;
    const AnimalKind *k = kinds + habitat[n].kind;
    if (g->wild.progress) {
        for (int k = -1; k <= 1; k += 2)
            for (int j = -1; j <= 1; j += 2) {
                int x = 320 + 238 * k, y = 230 + 154 * j;
                rect(x - (k > 0 ? 27 : 0), y, 30, 3, CREAM, 215);
                rect(x, y - (j > 0 ? 27 : 0), 3, 30, CREAM, 215);
            }
        rect(157, 404, 326, 49, INK, 219);
        label(-320, 410, 0, CREAM, "%s",
              g->wild.progress == SKETCH_TIME ? "Added to the field guide" : k->name);
        rect(177, 439, 286, 6, 0x394954, 245);
        rect(177, 439, 286 * g->wild.progress / SKETCH_TIME, 6, GOLD, 255);
        if (g->saved)
            label(521, 416, 0, TEAL, "Saved");
        return;
    }
    if (g->notice)
        return;
    rect(157, 282, 326, 49, INK, 211);
    label(-320, 288, 0, CREAM, "Hold L1 / F     %s", k->name);
    rect(177, 317, 286, 6, 0x394954, 245);
    rect(177, 317, 286 * g->wild.progress / SKETCH_TIME, 6, GOLD, 255);
}
