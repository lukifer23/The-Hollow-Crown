#include "hoofbeat.h"

// Order in the rig is left fore, right fore, left hind, right hind.
// Gather the walk into diagonal pairs, then split those contacts as
// the haunches take over. Both fronts reach before the airborne beat.
HoofStep hoofprint(Hoofbeat gait, float angle, int leg) {
    static const float walk[] = {.25f, -.25f, 0, .5f};
    static const float trot[] = {.5f, 0, 0, .5f};
    static const float gallop[] = {.446f, .302f, 0, .138f};
    float center = walk[leg] + gait.trot * (trot[leg] - walk[leg]);
    center += gait.gallop * (gallop[leg] - center);
    float u = angle / (2 * PI) - center;
    u -= floorf(u + .5f);
    float half = .5f * gait.support;
    if (fabsf(u) <= half || !gait.drive)
        return (HoofStep){-u * gait.length, 0, 0, true};

    // Push off behind the body, bring the knee up, then unfold to
    // meet the road. Hinds tuck later, while the foreleg reaches out.
    float swing = ((u < 0 ? u + 1 : u) - half) / (1 - gait.support);
    float arc = sinf(PI * swing);
    float push = leg < 2 ? 1 : -1;
    float reach = gait.length * half * (2 * gaitMix(swing) - 1);
    // Sweep beyond the contact patch on either side of the aerial
    // phase. The rear foot pushes off first. The forefoot extends to
    // catch the rider's weight before it comes back under the body.
    float sweep = (.073f * gait.trot + .317f * gait.gallop) * sinf(2 * PI * swing);
    reach -= sweep * (1 - push * .42f * cosf(PI * swing));
    float high = .102f + .115f * gait.trot + .145f * gait.gallop;
    float toe = gait.drive * (.253f + .438f * gait.trot) * sinf(2 * PI * swing);
    return (HoofStep){reach + gait.drive * arc * push * .049f,
                      gait.drive * high * arc * (1 + .23f * push * cosf(PI * swing)), toe * arc,
                      false};
}

// Retain real contact points through gentle bends. A sharp reversal
// releases an overextended leg immediately. Nothing here is serialized.
void settleMount(Game *g) {
    HoofTracks *tracks = &g->gait.tracks;
    if (!g->p.riding || g->y || g->page != PLAY) {
        tracks->held = 0;
        return;
    }
    float c = cosf(g->face), s = sinf(g->face);
    float direction = g->gait.heading - g->face;
    float across = sinf(direction), along = cosf(direction);
    Hoofbeat gait = hoofbeat(g->stride);
    for (int i = 0; i < 4; i++) {
        unsigned bit = 1u << i;
        HoofStep step = hoofprint(gait, g->walk, i);
        if (!step.grounded) {
            tracks->held &= ~bit;
            continue;
        }
        Point foot = hartFoot(i);
        foot.x += clamp(across * step.reach, -.13f, .13f);
        foot.z += along * step.reach;
        Point at = {g->p.x + c * foot.x + s * foot.z, g->p.z - s * foot.x + c * foot.z};
        if (tracks->held & bit) {
            Point old = tracks->spot[i];
            float limit = g->moving ? .135f : .037f;
            if (dist(at.x - old.x, at.z - old.z) < limit)
                continue;
        }
        tracks->spot[i] = at;
        tracks->height[i] = surface(g->p.area, at.x, at.z);
        tracks->held |= bit;
    }
}
