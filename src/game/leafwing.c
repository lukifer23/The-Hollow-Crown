#include "game.h"

// A held jump opens the mantle near the apex. Updraft is still a press
// and spends its own second leap. No airtime or altitude enters a save.
void windLift(Game *g, Cmd c) {
    Locomotion *m = &g->gait;
    bool was = m->gliding;
    unsigned action = (c.hit | c.held) & (L | R | X | B | SHOT);
    if (action || !(c.held & Y)) {
        if (was && action)
            m->folded = true;
        else if (!(c.held & Y))
            m->folded = false;
    }
    m->gliding = g->p.secondFire && outside(g->p.area) && !g->p.riding && g->y > 0 &&
                 g->vy <= 1.44f && (c.held & Y) && !m->folded && !action && !g->dodge &&
                 !g->attack && !drawing(g) && !g->fight.hurtTime;
    if (m->gliding) {
        if (!was)
            g->sound = RUSTLE;
        m->queueJump = 0;
        // Coast along the descending path, with a small, bounded
        // braking impulse on opening late. It cannot generate lift.
        // Somebody who's passed lesson one takes a corner each.
        const float sink = canGlide(&g->p) && following(&g->p, BELLWING) ? -.84f : -1.21f;
        if (g->vy < sink)
            g->vy = fminf(sink, g->vy + .711f);
        else
            g->vy = fmaxf(sink, g->vy - 17 * DT);
    } else {
        g->vy -= (airy(g->p.area) ? ISLE_FALL : 17) * DT;
        if (was && (c.hit & B))
            g->vy = fminf(-5.6f, g->vy);
    }
    m->spread = clamp(m->spread + (m->gliding ? .093f : -.139f), 0, 1);
    float target = m->gliding ? clamp(m->turn * 4.34f, -1, 1) : 0;
    m->bank += .187f * (target - m->bank);
}

Save safeProfile(const Game *g) {
    Save p = g->p;
    if (g->page == DRESSING)
        restoreAppearance(&p, g->previous);
    p.followFlag = flagIndex(g) + 1;
    p.followPlace = placeIndex(g) + 1;
    p.followWork = workSlot(g) + 1;
    // A local map pin lasts for this visit. A board invitation can also
    // name the host or task after a stop, even just inside their door.
    int area = areaPin(g), site = spotPin(g);
    p.followArea = site >= 0 && area == p.area ? 0 : area + 1;
    p.followNotice = 0;
    if (g->noticeRoute && (site >= 0 || (!g->pin && g->arrived))) {
        int there = site >= 0 ? area : p.area;
        if (noticeSite(&p, g->noticeRoute - 1, there) == (site >= 0 ? site : g->arrived - 1)) {
            p.followNotice = g->noticeRoute;
            p.followArea = there + 1;
        }
    }
    // A whole district is a poor substitute for a friend. Keep only an
    // actionable destination. A board referral retains its own identity.
    if (g->pin)
        p.followFriend = 0;
    int visit = site >= 0 ? site : !g->pin && g->arrived > 0 ? g->arrived - 1 : -1;
    if (!p.followNotice && visit >= 0 && spyPin(g) < 0) {
        for (int pet = 0; pet < ALL_PETS; ++pet)
            if (visit == petSite(pet) && petFindable(&p, pet)) {
                p.followArea = sites[visit].area + 1;
                p.followFriend = pet + 1;
                break;
            }
    }
    // More than one job leads through the same door. Remember the
    // unfinished one even if we stop beside it to read the price.
    p.followRepair = 0;
    if (visit >= 0 && (p.inn & OWN_INN) && !p.followNotice && !p.followFriend && spyPin(g) < 0) {
        for (int i = 0; i < REPAIRS; i++)
            if (visit == repairs[i].site && !mended(&p, i)) {
                p.followArea = sites[visit].area + 1;
                p.followRepair = i + 1;
                break;
            }
    }
    p.viaSign = guidedTravel(g) ? g->viaSign : 0;
    // Never resume in the path of a swing whose warning was not saved.
    if (seekingDawn(&p)) {
        p.x = 0;
        p.z = -14.4f;
        p.yaw = 0;
    } else if (g->page == SKY_LIFT && g->wind.voyage != SKY_RESCUE) {
        p.x = g->wind.origin.x;
        p.z = g->wind.origin.z;
    } else if (p.area == STARLESS && (g->y > 0 || g->isle.puff || isleSolid(p.x, p.z, .32f, 0))) {
        p.x = isleFooting(g).x;
        p.z = isleFooting(g).z;
    } else if (rowing(g)) { // Tied up, as far as the save knows
        p.x = MOOR_X;
        p.z = -.6f;
        p.yaw = 0;
    } else if (g->gait.over) {
        p.x = g->gait.lastGround.x;
        p.z = g->gait.lastGround.z;
    }
    return p;
}
// True on a forced return. That displacement must never feed the walk cycle.
bool groundWing(Game *g, float x, float z) {
    Locomotion *m = &g->gait;
    Save *p = &g->p;
    // Subtract the change in ground height to keep an actual
    // descending world-space trajectory. Retain normal wall collision.
    bool freeFall = p->area == FIELD && g->y > 0;
    if (m->gliding || freeFall) {
        g->y += surface(p->area, x, z) - surface(p->area, p->x, p->z);
        if (p->area != FIELD)
            g->y = fminf(g->y, 6.24f);
    }
    if (m->over) {
        float radius = p->riding ? .49f : .32f;
        bool clear = !solid(p->area, p->x, p->z, radius) &&
                     !occupied(g, p->area, p->x, p->z, radius);
        if (clear)
            m->over = false;
        else if ((g->y <= 1.912f || !flightClear(p->area, p->x, p->z, g->y)) &&
                 !(p->area == FIELD && overRail(p->x, p->z, radius, g->y))) {
            p->x = m->lastGround.x;
            p->z = m->lastGround.z;
            m->over = false;
            g->y = g->vy = 0;
            m->gliding = m->folded = m->secondJump = false;
            m->updraft = m->queueJump = 0;
            m->landing = 12;
            g->sound = LAND;
            note(g, "Back on safe ground");
            m->speed = m->push = m->spread = m->bank = g->stride = 0;
            g->moving = 0;
            return true;
        }
    }
    if ((!m->gliding && !freeFall) || g->y > 0)
        return false;
    g->sound = LAND;
    g->y = g->vy = 0;
    m->landing = 12;
    m->gliding = m->folded = m->secondJump = false;
    m->updraft = m->queueJump = 0;
    return false;
}
