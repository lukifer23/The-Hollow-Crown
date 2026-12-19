#include "render.h"

// Place the camera on open ground on the speaker's side of the conversation.
// A short arc of alternate views handles conversations against a wall.
bool portraitCamera(const Game *g) {
    if (g->page != TALK || g->dialog >= TRACK)
        return false;
    const Site *b = &sites[g->dialog];
    float start = atan2f(b->x - g->p.x, b->z - g->p.z);
    static const float turn[] = {-.27f, .27f, 0, -.75f, .75f, -1.24f, 1.24f};
    for (int i = 0; i < COUNT(turn); i++) {
        float a = start + turn[i];
        float x = b->x - sinf(a) * 2.03f, z = b->z - cosf(a) * 2.03f;
        if (cameraBlocked(b->area, x, z, 1.52f) || !visibleSite(x, z, g->dialog))
            continue;
        yaw = a;
        pitch = .172f;
        eye = (V){x, surface(b->area, b->x, b->z) + (g->dialog == PIP ? 1.26f : 1.57f), z};
        return true;
    }
    return false;
}

typedef struct {
    float x, z, w, d;
    int area;
    unsigned char density;
} Contact;
static Contact pool[72];
static int count;

void contact(int area, float x, float z, float w, float d, int density) {
    if (count < COUNT(pool) && dist(eye.x - x, eye.z - z) < 27)
        pool[count++] = (Contact){x, z, w, d, area, density};
}
static V point(const Contact *s, float x, float z) {
    float h = surface(s->area, x, z);
    if (!s->area && fabsf(road(z) - x) < 1.9f && z < 65 && (z < 24 || z > 32))
        h += .06f;
    if (s->area && fabsf(x) < 1.7f)
        h += .025f;
    return (V){x, h + .017f, z};
}
int finishContacts(void) {
    int opaque = nv;
    for (int i = 0; i < count; i++) {
        Contact s = pool[i];
        V origin = point(&s, s.x, s.z), last = point(&s, s.x, s.z + s.d);
        for (int j = 1; j <= 10; j++) {
            float a = 2 * PI * j / 10;
            V edge = point(&s, s.x + s.w * sinf(a), s.z + s.d * cosf(a));
            tri(origin, last, edge, 0x15132d);
            verts[nv - 3].a = s.density;
            verts[nv - 2].a = verts[nv - 1].a = 6;
            last = edge;
        }
    }
    count = 0;
    return opaque;
}
