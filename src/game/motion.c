#include "game.h"

static bool closeTo(float x, float z, float a, float b, float radius) {
    float u = x - a, v = z - b;
    return u * u + v * v < radius * radius;
}

bool occupied(int area, float x, float z, float radius) {
    for (int n = 0; n < RESIDENTS; n++) {
        const Site *actor = &sites[actorSite(n)];
        if (actor->area == area && closeTo(x, z, actor->x, actor->z, radius + .33f))
            return true;
    }
    return false;
}

// Project just the inward part of a step away from a character.
// A previous save at the exact center of a character can always step out.
static void separate(float x, float z, float *dx, float *dz, float a, float b, float radius) {
    float u = x - a, v = z - b;
    if (!closeTo(x + *dx, z + *dz, a, b, radius) || u * (*dx) + v * (*dz) >= 0)
        return;
    float d = dist(u, v);
    if (d < .001f)
        return;
    float nx = u / d, nz = v / d;
    float penetration = nx * (*dx) + nz * (*dz) + fmaxf(0, d - radius);
    if (penetration < 0) {
        *dx -= nx * penetration;
        *dz -= nz * penetration;
    }
}

void slide(int area, float *x, float *z, float dx, float dz, float radius) {
    if (!solid(area, *x + dx, *z + dz, radius)) {
        *x += dx;
        *z += dz;
        return;
    }
    // Follow a wall in the direction of the larger free component.
    bool freeX = !solid(area, *x + dx, *z, radius);
    bool freeZ = !solid(area, *x, *z + dz, radius);
    if (freeX && (!freeZ || fabsf(dx) > fabsf(dz)))
        *x += dx;
    else if (freeZ)
        *z += dz;
}

void moveTraveler(Game *g, float dx, float dz) {
    Save *p = &g->p;
    float radius = p->riding ? .49f : .32f;
    for (int n = 0; n < RESIDENTS; n++) {
        const Site *actor = &sites[actorSite(n)];
        if (actor->area == p->area)
            separate(p->x, p->z, &dx, &dz, actor->x, actor->z, radius + .33f);
    }
    if (p->area == WINDMERE && !p->riding)
        separate(p->x, p->z, &dx, &dz, sites[ROWAN].x, sites[ROWAN].z, 1.11f);
    for (int i = 0; i < ENCOUNTERS; i++) {
        Enemy *e = g->enemy + i;
        if (e->hp > 0 && encounters[i].area == p->area)
            separate(p->x, p->z, &dx, &dz, e->x, e->z, species[encounters[i].kind].radius + .32f);
    }
    slide(p->area, &p->x, &p->z, dx, dz, radius);
}

void updateCamera(Game *g, bool snap) {
    const Save *p = &g->p;
    Camera *view = &g->view;
    float s = sinf(p->yaw), c = cosf(p->yaw);
    float baseY = surface(p->area, p->x, p->z) + (p->riding ? 2.05f : 1.45f);
    float focus = baseY + g->y * (g->opt.steady ? .07f : .64f);
    if (g->opt.firstPerson) {
        *view = (Camera){.x = p->x, .y = baseY + .14f + g->y, .z = p->z, .pitch = g->pitch};
        return;
    }
    // Raise the boom a little in close quarters. Small creatures and the
    // markings at their feet otherwise disappear behind the cloak.
    float lift = 0;
    if (!g->opt.steady && g->fight.conflict && hostile(g, g->fight.focus)) {
        const Enemy *e = &g->enemy[g->fight.focus];
        float d = dist(e->x - p->x, e->z - p->z);
        lift = clamp((9.f - d) * .25f, 0, 1);
        if (encounters[g->fight.focus].kind == WARDEN)
            lift *= .47f;
    }
    view->lift = snap ? lift : view->lift + clamp(lift - view->lift, -.024f, .036f);
    view->pitch = fminf(.86f, g->pitch + view->lift * .241f);
    // Trace a short boom from the shoulder, letting low objects pass below
    // the lens. Pull in immediately and ease back after clearing the wall.
    float wanted = p->riding ? 5.85f : 4.45f;
    float slope = tanf(view->pitch);
    float shoulder = .115f + .163f * view->lift;
    float dx = -s + shoulder * c, dz = -c - shoulder * s;
    float target = 0, bottom = baseY - .98f;
    for (int i = 1; i <= 27; i++) {
        float d = wanted * i / 27;
        float x = p->x + dx * d, z = p->z + dz * d;
        float h = surface(p->area, x, z), y = fmaxf(focus + slope * d, h + .45f);
        if (cameraBlocked(p->area, x, z, y - h) ||
            (!outside(p->area) && y > (places[p->area].underground ? 7.7f : 4.82f)))
            break;
        // Keep the camera on the visible side of any tall change in grade.
        if (h > focus + slope * d + .15f)
            break;
        target = d;
    }
    if (!snap && target > view->arm)
        target = fminf(target, view->arm + clamp((target - view->arm) * .115f, .045f, .16f));
    view->arm = target;
    view->x = p->x + dx * target;
    view->z = p->z + dz * target;
    bottom = fmaxf(bottom, surface(p->area, view->x, view->z) + .45f);
    view->y = fmaxf(bottom, focus + slope * target);
}
