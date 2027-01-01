#include "DFMotion.h"
#include "DFInput.h"
#include "render.h"
#include "DFPanels.h"
#include "DFPoseClock.h"

static Game previous, picture;
static bool available;

static void clearOffsets(void) {
    appleDisplay.poseBack = appleDisplay.tickBack = appleDisplay.strikeBack = 0;
    appleDisplay.air.night=appleDisplay.air.fire=appleDisplay.air.loop=appleDisplay.air.flap=0;
    appleDisplay.air.takeoff=appleDisplay.air.burst=0;
    appleDisplay.ride.age=appleDisplay.ride.recovery=appleDisplay.ride.flash=0;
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

const Game *dfPriorPlay(const Game *g) {
    return appleDisplay.poseBack>0 && available && g->page==PLAY && previous.page==PLAY &&
           previous.p.area==g->p.area && previous.poseTime+1==g->poseTime ? &previous : NULL;
}

typedef struct {
    int tick, area, slot, attack, form, hp;
    float x, z, heading, facing, before, origin, arc;
    float brace, close, guardFrom, closeFrom;
    Point drift, driftBefore;
    bool known, pivot, visor;
} ActionPose;
static ActionPose action;
static float settle(float t);
static struct {
    int age, slot, area, ease;
    bool following;
    float from, now;
} orbit;

static void advanceOrbit(const Game *g) {
    const WindTrip *w=&g->winds;
    if (g->page!=ROUND_PAGE || w->night.stage) {
        orbit.following=false;
        return;
    }
    // The auto pilot looks sideways at a passenger on approach. Release
    // that view gently on takeoff without filtering normal manual looks.
    bool linked=orbit.following && orbit.age+1==g->poseTime &&
                orbit.area==g->p.area && orbit.slot==g->slot;
    orbit.following=true;
    orbit.age=g->poseTime;
    orbit.area=g->p.area;
    orbit.slot=g->slot;
    orbit.ease=w->hold ? 32 : linked && orbit.ease ? orbit.ease-1 : 0;
    orbit.from=linked ? orbit.now : w->orbit;
    float follow=orbit.ease ? .205f+.795f*settle((10-orbit.ease)*.1f) : 1;
    orbit.now=blend(orbit.from,w->orbit,follow);
}

float dfRoundOrbit(const Game *g) {
    if (!orbit.following || g->poseTime!=orbit.age ||
        g->slot!=orbit.slot || g->p.area!=orbit.area) return g->winds.orbit;
    return blend(orbit.now,orbit.from,appleDisplay.poseBack);
}

void dfMotionClearAction(void) { action=(ActionPose){0}; }

static float settle(float t) {
    t=clamp(t,0,1);
    return t*t*(3-2*t);
}

// A door opened from dialogue or a puzzle can finish the tick before
// the ordinary play camera runs. A frame with the previous world's eye
// can show a solid wall, and the old boom can take many ticks to recover.
void dfMotionStep(Game *g, Cmd c) {
    int area=g->p.area, puzzle=g->p.puzzle;
    Camera from=g->view;
    step(g,c);
    if (g->p.area!=VAULT || area!=VAULT || g->p.puzzle<3 || g->page<PLAY)
        appleDisplay.vaultOpened=0;
    else if (puzzle<3)
        appleDisplay.vaultOpened=g->poseTime+1;
    if (area!=g->p.area && g->page>=PLAY && from.x==g->view.x &&
        from.y==g->view.y && from.z==g->view.z)
        updateCamera(g,true);
}

void dfMotionAdvance(const Game *g) {
    advanceOrbit(g);
    if (g->page!=PLAY || g->p.riding || g->cart.active || g->line.active) {
        dfMotionClearAction();
        return;
    }
    ActionPose old=action;
    if (old.area!=g->p.area || old.slot!=g->slot || old.visor!=!!g->opt.firstPerson || cut(old.x,old.z,g->p.x,g->p.z))
        old.known=false;
    if (old.known && old.tick==g->poseTime && old.attack==g->attack) return;
    bool linked=old.known && old.tick+1==g->poseTime;
    int form=g->fight.action.form;
    action=(ActionPose){
        .tick=g->poseTime,.area=g->p.area,.slot=g->slot,.known=true,.visor=!!g->opt.firstPerson,
        .x=g->p.x,.z=g->p.z,.heading=g->face,.facing=g->face,
        .before=linked ? old.facing : g->face,.attack=g->attack,.form=form,.hp=g->p.hp,
        .brace=settle(g->fight.brace/(float)BRACE_TICKS)
    };
    if (linked && !action.visor && !g->opt.steady) {
        // Absorb the one-tick shove on a damaging blow. A roll has
        // several travel ticks and needs less damping. Both use actual
        // displacement after collision, never the intended direction.
        action.driftBefore=old.drift;
        bool knocked=g->fight.hitTicks && old.hp>g->p.hp;
        float push=knocked ? .79f : g->dodge ? .42f : 0;
        Point follow={.78f*(old.drift.x+push*(old.x-action.x)),
                      .78f*(old.drift.z+push*(old.z-action.z))};
        float size=hypotf(follow.x,follow.z);
        if (size>.001f) {
            float weight=size>.36f ? .36f/size : 1;
            action.drift=(Point){follow.x*weight,follow.z*weight};
        }
    }
    if (action.brace && hostile(g,g->fight.focus)) {
        const Enemy *e=g->enemy+g->fight.focus;
        float d=dist(e->x-g->p.x,e->z-g->p.z);
        action.close=settle((6.25f-d)*.32f);
    }
    if (!linked || !g->attack) return;
    const Technique *move=forms+form;
    int age=move->duration-g->attack;
    bool starting=!old.attack || old.form!=form || (age==0 && old.attack!=g->attack);
    if (starting) {
        action.guardFrom=old.brace;
        action.closeFrom=old.close;
    } else {
        action.guardFrom=old.guardFrom;
        action.closeFrom=old.closeFrom;
    }

    // Target assistance can rotate the facing by 48 degrees on the
    // first tick. Unwrap the same turns through anticipation, then plant
    // in the exact game direction before the first active frame.
    float delta=remainderf(g->face-old.heading,2*PI);
    int length=move->contact<9 ? move->contact : 9;
    if (action.visor || age+1>=length || move->contact<2) return;
    action.pivot=starting ? fabsf(delta)>.28f : old.pivot;
    if (!action.pivot) return;
    action.origin=starting ? old.facing : old.origin;
    action.arc=(starting ? remainderf(g->face-old.facing,2*PI) : old.arc+delta);
    action.facing=action.origin+action.arc*settle((age+1)/(float)length);
}

static bool inPose(const Game *g) {
    return action.known && g->page==PLAY && action.tick==g->poseTime &&
           action.area==g->p.area && action.slot==g->slot;
}

float dfActorFacing(const Game *g) {
    if (!inPose(g)) return g->face;
    return blendAngle(action.facing,action.before,appleDisplay.poseBack);
}

Point dfCombatDrift(const Game *g) {
    if (!inPose(g) || g->opt.steady || g->opt.firstPerson) return (Point){0};
    return (Point){blend(action.drift.x,action.driftBefore.x,appleDisplay.poseBack),
                   blend(action.drift.z,action.driftBefore.z,appleDisplay.poseBack)};
}

float dfGuardTransfer(const Game *g,float *nearby) {
    if (!g->attack || !inPose(g) || !action.guardFrom) return 0;
    const Technique *move=forms+action.form;
    int age=move->duration-g->attack;
    float elapsed=age+1-(age ? appleDisplay.strikeBack : appleDisplay.poseBack);
    float weight=action.guardFrom*(1-settle(elapsed/fminf(5,move->contact)));
    if (weight>0) *nearby=action.closeFrom;
    return weight;
}

bool dfMotionFlight(const Game *g) {
    return dfSteeringFlight(g) || (g->page==ROUND_PAGE && g->winds.night.stage==NIGHT_PERCH &&
                                   !g->winds.night.relay && !g->winds.night.help);
}

static void airborneShot(Flying *v,const Flying *u,float t) {
    // New launches and reused slots have no previous position.
    if (v->left<=0 || v->left!=u->left-1 || cut(u->x,u->z,v->x,v->z) || fabsf(u->y-v->y)>1) return;
    v->x=blend(u->x,v->x,t);
    v->y=blend(u->y,v->y,t);
    v->z=blend(u->z,v->z,t);
}

static Game *roundFlight(const Game *a,Game *b,float t) {
    const WindTrip *u=&a->winds, *v=&b->winds;
    if (!dfMotionFlight(a) || !dfMotionFlight(b) || u->night.stage!=v->night.stage ||
        u->night.stop!=v->night.stop || u->peak.here!=v->peak.here || u->pick!=v->pick ||
        a->p.area!=b->p.area || a->slot!=b->slot || a->poseTime+1!=b->poseTime ||
        cut(u->x,u->z,v->x,v->z) || fabsf(u->y-v->y)>1 || u->taken>v->taken)
        return b;
    picture=*b;
    appleDisplay.poseBack=1-t;
    if (a->tick+1==b->tick) appleDisplay.tickBack=1-t;
    if (u->night.age+1==v->night.age) appleDisplay.air.night=1-t;
    if (u->night.fire==v->night.fire+1) appleDisplay.air.fire=1-t;
    if (u->loop==v->loop+1) appleDisplay.air.loop=1-t;
    if (u->flap==v->flap+1) appleDisplay.air.flap=1-t;
    WindTrip *w=&picture.winds;
#define WIND(field) w->field=blend(u->field,v->field,t)
    WIND(x); WIND(y); WIND(z);
    w->yaw=blendAngle(u->yaw,v->yaw,t);
    WIND(speed); WIND(climb); WIND(turn); WIND(bank); WIND(dive); WIND(swoop);
    WIND(orbit); WIND(closest); WIND(drift);
    if (u->racing==v->racing && u->course==v->course && u->flown<=v->flown) WIND(flown);
    if (w->peak.here) {
        WIND(peak.light);
        for (int i=0;i<HAILSTONES;++i)
            if (u->peak.source[i]==v->peak.source[i])
                airborneShot(w->peak.hail+i,u->peak.hail+i,t);
        for (int i=0;i<PUFFS_OUT;++i)
            airborneShot(w->peak.puff+i,u->peak.puff+i,t);
    }
#undef WIND
    return &picture;
}

bool dfMotionActivity(const Game *g) {
    switch (g->page) {
        case HILL_GLIDE: return g->hill.air>0;
        case POT_FLIGHT: return potFlying(g);
        case FERRY: return true;
        case SKATING: return g->skater.duration>0;
        case ROOT_RUN: return g->leaf.state==CARVING || g->leaf.state==MAP_OF_MARCH;
        case FAIR_GAME: return g->fair.game && !g->fair.over;
        default: return false;
    }
}

// Ride distance moves the whole world past the camera. A half-frame of
// character motion alone would still leave the track and obstacles juddering.
// Only borrow time within a continuous leg. The live event flags, counters
// for scoring, prompts and button availability always belong to this tick.
static Game *activity(const Game *a,Game *b,float t) {
    if (a->page!=b->page || a->slot!=b->slot || a->p.area!=b->p.area ||
        a->poseTime+1!=b->poseTime || !dfMotionActivity(a)) return b;
    float back=1-t;
#define MIX(field) picture.field=blend(a->field,b->field,t)
#define COUNTDOWN(field) (a->field==b->field+1 ? back : 0)
    switch (b->page) {
        case HILL_GLIDE:
            if (a->hill.air+1!=b->hill.air || cut(a->hill.x,a->hill.z,b->hill.x,b->hill.z) ||
                fabsf(a->hill.y-b->hill.y)>1) return b;
            picture=*b;
            MIX(hill.x); MIX(hill.y); MIX(hill.z);
            MIX(hill.bank); MIX(hill.vy); MIX(hill.tilt); MIX(hill.beat);
            picture.hill.yaw=blendAngle(a->hill.yaw,b->hill.yaw,t);
            appleDisplay.ride.recovery=COUNTDOWN(hill.flap);
            break;
        case POT_FLIGHT:
            if (a->teapot.gone+1!=b->teapot.gone || a->teapot.to!=b->teapot.to) return b;
            picture=*b;
            MIX(teapot.x); MIX(teapot.y); MIX(teapot.vx); MIX(teapot.vy);
            appleDisplay.ride.age=back;
            appleDisplay.ride.recovery=COUNTDOWN(teapot.baa);
            break;
        case ROOT_RUN:
            if (a->leaf.state!=b->leaf.state || a->leaf.door!=b->leaf.door ||
                (a->leaf.tick+1!=b->leaf.tick && !(b->leaf.state==MAP_OF_MARCH &&
                  a->leaf.tick==360 && b->leaf.tick==360))) return b;
            picture=*b;
            MIX(leaf.lane); MIX(leaf.speed); MIX(leaf.lift); MIX(leaf.vertical); MIX(leaf.lean);
            picture.leaf.turn=blendAngle(a->leaf.turn,b->leaf.turn,t);
            if (a->leaf.tick!=b->leaf.tick) appleDisplay.ride.age=back;
            appleDisplay.ride.recovery=COUNTDOWN(leaf.landing);
            appleDisplay.ride.flash=COUNTDOWN(leaf.flash);
            break;
        case SKATING: {
            const Skater *u=&a->skater,*v=&b->skater;
            if (u->from!=v->from || u->dest!=v->dest || u->duration!=v->duration ||
                u->timer+1!=v->timer) return b;
            picture=*b;
            appleDisplay.ride.age=back;
            break;
        }
        case FERRY:
            if (a->crossing+1!=b->crossing || a->passage.x!=b->passage.x ||
                a->passage.z!=b->passage.z || a->p.x!=b->p.x || a->p.z!=b->p.z) return b;
            picture=*b;
            appleDisplay.ride.age=back;
            break;
        case FAIR_GAME:
            if (a->fair.game!=b->fair.game || a->fair.shots!=b->fair.shots ||
                !!a->fair.flying!=!!b->fair.flying) return b;
            picture=*b;
            MIX(fair.aim); MIX(fair.power);
            appleDisplay.ride.recovery=COUNTDOWN(fair.flying);
            break;
        default: return b;
    }
#undef COUNTDOWN
#undef MIX
    appleDisplay.poseBack=back;
    if (a->tick+1==b->tick) appleDisplay.tickBack=back;
    return &picture;
}

Game *dfMotionSample(Game *current, float t) {
    clearOffsets();
    if (!available || t >= 1) return current;
    const Game *a = &previous;
    const Game *b = current;
    if (b->page==KEEPSAKES && a->page==KEEPSAKES && a->slot==b->slot &&
        a->row==b->row && b->poseTime==a->poseTime+1) {
        // The gold band reads its back at a precise angle on a fixed
        // tick. Interpolate the object alone and keep that event discrete.
        t=fmaxf(0,t);
        picture=*b;
        appleDisplay.poseBack=1-t;
        picture.spin=blendAngle(a->spin,b->spin,t);
        return &picture;
    }
    if (b->page==ROUND_PAGE) return roundFlight(a,current,fmaxf(0,t));
    if (dfMotionActivity(b)) return activity(a,current,fmaxf(0,t));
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
    if (b->page==a->page && ((fittingRoom(a) && fittingRoom(b)) ||
        (dfFriendPortrait(a) && dfFriendPortrait(b) && a->row==b->row)) &&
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
    // The first roll tick already travelled one step. The last drops
    // the counter to zero. Both endpoints have a real half-step.
    if (a->dodge==b->dodge+1 || (!a->dodge && b->dodge==EVADE_TICKS-1))
        appleDisplay.dodgeBack=1-t;
    if (a->gait.landing == b->gait.landing+1) appleDisplay.landBack = 1-t;
    picture = *b;
    // Blend positions in metres and wrapped angles along the shorter arc.
    // Leave gameplay counters, action state, quest progress and inventory as-is.
#define VALUE(field) picture.field = blend(a->field, b->field, t)
#define ANGLE(field) picture.field = blendAngle(a->field, b->field, t)
    VALUE(p.x); VALUE(p.z); ANGLE(p.yaw); ANGLE(face);
    VALUE(y); VALUE(vy); VALUE(pitch); ANGLE(walk); VALUE(stride);
    if (b->p.area==KITE_SEA) {
        VALUE(flight.altitude); VALUE(flight.climb); VALUE(flight.speed); VALUE(flight.turn);
        VALUE(flight.bank); VALUE(flight.angle); VALUE(flight.overlook);
        ANGLE(flight.orbit); ANGLE(flight.beat);
        if (a->flight.takeoff==b->flight.takeoff+1) appleDisplay.air.takeoff=1-t;
        if (a->flight.burst==b->flight.burst+1)
            appleDisplay.air.burst=1-t;
    }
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
