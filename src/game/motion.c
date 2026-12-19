#include "game.h"

static bool closeTo(float x, float z, float a, float b, float radius) {
    float u = x - a, v = z - b;
    return u * u + v * v < radius * radius;
}

bool occupied(int area, float x, float z, float radius) {
    if (area == FIELD)
        for (int i = KEEPER; i < TRACK; i++)
            if (closeTo(x, z, sites[i].x, sites[i].z, radius + .33f))
                return true;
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
    if (!p->area)
        for (int i = KEEPER; i < TRACK; i++)
            separate(p->x, p->z, &dx, &dz, sites[i].x, sites[i].z, .65f);
    if (p->area <= VAULT) {
        Enemy *e = g->enemy + p->area;
        if (e->hp > 0)
            separate(p->x, p->z, &dx, &dz, e->x, e->z, p->area == VAULT ? 1.1f : .86f);
    }
    slide(p->area, &p->x, &p->z, dx, dz, .32f);
}

void updateCamera(Game *g, bool snap) {
    const Save *p = &g->p;
    Camera *view = &g->view;
    float s = sinf(p->yaw), c = cosf(p->yaw);
    float baseY = surface(p->area, p->x, p->z) + 1.45f;
    float focus = baseY + g->y * (g->opt.steady ? .07f : .64f);
    if (g->opt.firstPerson) {
        *view = (Camera){p->x, baseY + .14f + g->y, p->z, 0};
        return;
    }
    // Trace a short boom from the shoulder, letting low objects pass below
    // the lens. Pull in immediately and ease back after clearing the wall.
    float wanted = 4.45f;
    float slope = tanf(g->pitch);
    float dx = -s + .115f * c, dz = -c - .115f * s;
    float target = 0, bottom = baseY - .98f;
    for (int i = 1; i <= 27; i++) {
        float d = wanted * i / 27;
        float x = p->x + dx * d, z = p->z + dz * d;
        float h = surface(p->area, x, z), y = fmaxf(focus + slope * d, h + .45f);
        if (cameraBlocked(p->area, x, z, y - h) ||
            (p->area && y > (places[p->area].underground ? 7.7f : 4.82f)))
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
