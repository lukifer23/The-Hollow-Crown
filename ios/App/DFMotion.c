#include "DFMotion.h"
#include "render.h"

static Game previous, picture;
static bool available;

static void clearOffsets(void) {
    appleDisplay.poseBack = appleDisplay.tickBack = appleDisplay.strikeBack = 0;
    appleDisplay.dodgeBack = appleDisplay.landBack = appleDisplay.lessonBack = 0;
}

void dfMotionReset(void) {
    available = false;
    appleDisplay.paging.prepared = false;
    clearOffsets();
}

void dfMotionBeforeStep(const Game *current) {
    appleDisplay.paging.prepared = false;
    previous = *current;
    available = true;
}

static inline float blend(float a, float b, float t) { return a + (b-a)*t; }
static inline float blendAngle(float a, float b, float t) {
    float d = b - a;
    if (fabsf(d) > PI) d = remainderf(d, 2*PI);
    return a + d*t;
}
static inline bool cut(float x, float z, float u, float v) {
    float dx = x-u, dz = z-v;
    return dx*dx + dz*dz > 1.f;
}

Game *dfMotionSample(Game *current, float t) {
    clearOffsets();
    if (!available || t >= 1) return current;
    const Game *a = &previous;
    const Game *b = current;
    if (a->page==MOVES && b->page==MOVES && a->lesson.form==b->lesson.form &&
        b->poseTime==a->poseTime+1) {
        t = fmaxf(0,t);
        picture = *b;
        appleDisplay.poseBack = 1-t;
        picture.spin = blendAngle(a->spin,b->spin,t);
        // Replays, manual seeks and loop boundaries are cuts. Measure
        // the actual advance so the same rule handles either speed.
        int ticks = b->lesson.time-a->lesson.time;
        if (!b->lesson.paused && ticks==(b->lesson.slow ? 1 : 3))
            appleDisplay.lessonBack = (1-t)*ticks/3;
        return &picture;
    }
    if (b->page==a->page && fittingRoom(a) && fittingRoom(b) &&
        a->bookTab==b->bookTab && a->slot==b->slot && b->poseTime==a->poseTime+1) {
        t = fmaxf(0,t);
        picture = *b;
        appleDisplay.poseBack = 1-t;
        if (b->tick==a->tick+1) appleDisplay.tickBack = 1-t;
        // A half-turn has its own presentation curve. Interpolate only
        // ordinary drag increments, including across the wrap at pi.
        if (appleDisplay.mirror.dragTick==b->poseTime || fabsf(remainderf(a->spin-b->spin,2*PI))<1.45f)
            picture.spin = blendAngle(a->spin,b->spin,t);
        return &picture;
    }
    if (b->page == ANGLING && a->page == ANGLING && a->p.area == b->p.area &&
        a->slot == b->slot && a->rod.mode == b->rod.mode && a->rod.water == b->rod.water &&
        a->rod.kind == b->rod.kind && b->rod.time == a->rod.time+1 &&
        b->poseTime == a->poseTime+1) {
        t = fmaxf(0,t);
        picture = *b;
        appleDisplay.poseBack = 1-t;
        if (b->tick == a->tick+1) appleDisplay.tickBack = 1-t;
        picture.rod.cursor = blend(a->rod.cursor,b->rod.cursor,t);
        picture.rod.trout = blend(a->rod.trout,b->rod.trout,t);
        return &picture;
    }
    // An obstacle can pull the walking camera inward by metres in one
    // tick. Interpolate along the shortened orbit without crossing the solid.
    bool clipped = b->view.arm+.8f < a->view.arm && outside(b->p.area) &&
                   !b->cart.active && !b->line.active && !b->p.riding &&
                   !b->opt.firstPerson && fabsf(remainderf(a->p.yaw-b->p.yaw,2*PI)) < .16f &&
                   fabsf(a->view.pitch-b->view.pitch) < .12f;
    // Never sweep through a wall on fast travel, resuming play, mounting,
    // a story transition or a switch between camera rigs.
    if (b->page != PLAY || a->page != PLAY || a->p.area != b->p.area ||
        a->slot != b->slot || a->p.riding != b->p.riding ||
        a->cart.active != b->cart.active || a->line.active != b->line.active ||
        a->opt.firstPerson != b->opt.firstPerson || a->opt.steady != b->opt.steady ||
        cut(a->p.x,a->p.z,b->p.x,b->p.z) || fabsf(a->y-b->y) > 1 ||
        (!clipped && (cut(a->view.x,a->view.z,b->view.x,b->view.z) || fabsf(a->view.y-b->view.y) > 1)) ||
        b->poseTime != a->poseTime + 1) {
        dfMotionReset();
        return current;
    }
    if (t < 0) t = 0;
    appleDisplay.poseBack = 1-t;
    if (b->tick == a->tick+1) appleDisplay.tickBack = 1-t;
    // A hit-stop, charge hold or newly selected attack has no prior
    // sample on this curve. Only rewind consecutive animation samples.
    if (b->attack && a->attack == b->attack+1 && a->attackId == b->attackId &&
        a->fight.action.form == b->fight.action.form) appleDisplay.strikeBack = 1-t;
    if (b->dodge && a->dodge == b->dodge+1) appleDisplay.dodgeBack = 1-t;
    if (a->gait.landing == b->gait.landing+1) appleDisplay.landBack = 1-t;
    picture = *b;
    // Blend positions in metres and wrapped angles along the shorter arc.
    // Leave gameplay counters, action state, quest progress and inventory as-is.
#define VALUE(field) picture.field = blend(a->field, b->field, t)
#define ANGLE(field) picture.field = blendAngle(a->field, b->field, t)
    VALUE(p.x); VALUE(p.z); ANGLE(p.yaw); ANGLE(face);
    VALUE(y); VALUE(vy); VALUE(pitch); ANGLE(walk); VALUE(stride);
    if (!clipped) {
        VALUE(view.x); VALUE(view.y); VALUE(view.z); VALUE(view.arm);
    } else {
        float scale = b->view.arm/a->view.arm;
        float x = blend(a->p.x+(a->view.x-a->p.x)*scale,b->view.x,t);
        float z = blend(a->p.z+(a->view.z-a->p.z)*scale,b->view.z,t);
        float y = blend(a->view.y-(a->view.arm-b->view.arm)*tanf(a->view.pitch),b->view.y,t);
        float height = y-surface(b->p.area,x,z);
        if (height >= .45f && !cameraBlocked(b->p.area,x,z,height) &&
            !(b->p.area == FIELD && height<6.1f && roostBlock(&b->p,x,z,.27f))) {
            picture.view.x = x;
            picture.view.y = y;
            picture.view.z = z;
        }
    }
    VALUE(view.lift); VALUE(view.pitch); ANGLE(view.orbit);
    VALUE(view.rise); VALUE(view.bias); VALUE(view.aim); VALUE(view.crowd); VALUE(view.widen);
    VALUE(gait.speed); VALUE(gait.turn); ANGLE(gait.heading); VALUE(gait.push);
    VALUE(gait.swish.x); VALUE(gait.swish.z); VALUE(gait.flutter.x); VALUE(gait.flutter.z);
    VALUE(gait.trail); VALUE(gait.spread); VALUE(gait.bank);
    if (a->gait.steps && b->gait.steps)
        for (int i=0; i<2; i++) {
            VALUE(gait.shoe[i].x); VALUE(gait.shoe[i].z); VALUE(gait.shoe[i].lift);
            VALUE(gait.shoe[i].heel); VALUE(gait.shoe[i].toe);
        }
    for (int i=0; i<RESIDENTS; i++) {
        const Neighbor *u = &a->folk[i], *v = &b->folk[i];
        if (!u->nearby || !v->nearby || u->away != v->away ||
            cut(u->at.x,u->at.z,v->at.x,v->at.z)) continue;
        VALUE(folk[i].at.x); VALUE(folk[i].at.z); ANGLE(folk[i].facing); ANGLE(folk[i].glance);
        VALUE(folk[i].attention); VALUE(folk[i].speed); ANGLE(folk[i].walk);
        VALUE(folk[i].stride); ANGLE(folk[i].heading);
    }
    for (int i=0; i<PETS; i++) {
        const Buddy *u = &a->party.pet[i], *v = &b->party.pet[i];
        if (!u->active || !v->active || cut(u->x,u->z,v->x,v->z)) continue;
        VALUE(party.pet[i].x); VALUE(party.pet[i].z); ANGLE(party.pet[i].yaw);
        VALUE(party.pet[i].speed); ANGLE(party.pet[i].phase);
        VALUE(party.pet[i].bank); VALUE(party.pet[i].settled);
    }
    for (int i=0; i<PROJECTILES; ++i) {
        const Missile *u = &a->fight.shots[i], *v = &b->fight.shots[i];
        // A launch, reflection, hop or returning crescent starts its own
        // segment. Never connect a reused slot to the previous projectile.
        if (v->left <= 0 || u->left <= v->left || u->launch > 0 || v->launch > 0 ||
            u->owner != v->owner || u->weapon != v->weapon ||
            u->reflected != v->reflected || u->hops != v->hops || u->home != v->home ||
            u->origin.x != v->origin.x || u->origin.z != v->origin.z ||
            u->freeFlight != v->freeFlight || cut(u->x,u->z,v->x,v->z))
            continue;
        VALUE(fight.shots[i].x); VALUE(fight.shots[i].z); VALUE(fight.shots[i].left);
        VALUE(fight.shots[i].rise);
        Missile *m = &picture.fight.shots[i];
        if (m->freeFlight) {
            // The simulation stores height above a changing ground plane.
            // Preserve a straight flight across steep edges and bridges.
            int area = b->p.area;
            m->rise += blend(surface(area,u->x,u->z),surface(area,v->x,v->z),t) -
                       surface(area,m->x,m->z);
        }
        if (m->home == 2 && u->dx*v->dx + u->dz*v->dz > 0) {
            VALUE(fight.shots[i].dx); VALUE(fight.shots[i].dz);
            float length = hypotf(m->dx,m->dz);
            if (length > .001f) {
                m->dx /= length;
                m->dz /= length;
            }
        }
    }
    for (int i=0; i<ENCOUNTERS; i++) {
        const Enemy *u = &a->enemy[i], *v = &b->enemy[i];
        if (u->hp <= 0 || v->hp <= 0 || cut(u->x,u->z,v->x,v->z)) continue;
        VALUE(enemy[i].x); VALUE(enemy[i].z); ANGLE(enemy[i].yaw);
        ANGLE(enemy[i].walk); VALUE(enemy[i].speed);
    }
#undef VALUE
#undef ANGLE
    return &picture;
}

bool dfMotionDraw(Game *sample,const Game *current) {
    // Prioritize requests with the actual traveler's position and heading.
    // The earlier pose belongs only to the camera, models and effects.
    if (available && current->page==PLAY && current->p.area==FIELD)
        appleDisplay.paging.source = current;
    bool ok = frame(sample);
    appleDisplay.paging.source = NULL;
    return ok;
}
