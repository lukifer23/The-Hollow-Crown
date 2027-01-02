#include "DFMotion.h"
#include "DFInput.h"
#include "render.h"
#include "DFPanels.h"
#include "DFPoseClock.h"
#include "DFUndertow.h"
#include "DFPatrol.h"
#include "DFHarrow.h"
#include "DFUnlit.h"
#include "DFSpout.h"
#include "DFKettles.h"
#include "DFYard.h"
#include "DFWarden.h"
#include "DFWolves.h"
#include "DFKittens.h"
#include "DFStride.h"
#include "DFRowan.h"
#include "DFRime.h"
#include "standing.h"
#include "manners.h"
#include <stdlib.h>

static Game previous, picture;
static bool available;

// The river chest and Dot's hidden finds use the same claim clock.
// A revisit or reload shows the resting pose recorded by the save.
static struct {
    int slot,area,start;
    float back;
    bool rolling;
} coffer;

static void clearOffsets(void) {
    coffer.back=0;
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

// The same individual may appear in a different slot when entering a
// neighbouring cell. Match the den before easing through the shorter arc.
typedef struct {
    int tick,area,slot,count;
    struct { int den; float before,now; } face[FLOCK_SIZE];
} FlockPose;
static FlockPose flock;
static void advanceFlock(const Game *g) {
    if (g->page!=PLAY || !g->wild.count || g->wild.area!=g->p.area) {
        flock.count=0;
        return;
    }
    bool same=flock.count && flock.area==g->p.area && flock.slot==g->slot;
    if (same && flock.tick==g->poseTime) return;
    FlockPose old=flock;
    flock.tick=g->poseTime;
    flock.area=g->p.area;
    flock.slot=g->slot;
    flock.count=g->wild.count;
    for (int i=0;i<flock.count;++i) {
        const Animal *a=&g->wild.animal[i];
        float from=a->face;
        if (same && old.tick+1==flock.tick) {
            for (int j=0;j<old.count;++j)
                if (a->den==old.face[j].den) {
                    from=old.face[j].now;
                    break;
                }
        }
        float turn=remainderf(a->face-from,2*PI);
        flock.face[i].den=a->den;
        flock.face[i].before=from;
        flock.face[i].now=remainderf(from+clamp(turn*.3f,-.15f,.15f),2*PI);
    }
}

float dfAnimalFacing(const Game *g,int index) {
    const Animal *a=&g->wild.animal[index];
    if (g->page!=PLAY || flock.tick!=g->poseTime || flock.area!=g->p.area ||
        flock.slot!=g->slot || index>=flock.count || flock.face[index].den!=a->den)
        return a->face;
    return blendAngle(flock.face[index].now,flock.face[index].before,appleDisplay.poseBack);
}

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

// The simulation already chooses a visible, engaged foe. Ease a
// second opening through low branches on the fixed clock. When sight
// is lost, close over the last seen point without tracking a hidden foe.
typedef struct {
    V center;
    float strength;
} Sight;
static struct {
    Sight from,to;
    bool active;
    int tick,area,slot,foe;
} sight;

void dfMotionClearAction(void) {
    appleDisplay.potMoved=0;
    coffer.rolling=false;
    sight.active=false;
    action=(ActionPose){0};
    dfCryptAdvance(NULL);
    dfPatrolAdvance(NULL);
    dfYardAdvance(NULL,0);
    dfHarrowAdvance(NULL);
    dfSpoutAdvance(NULL);
    dfGlassAdvance(NULL);
    dfUnlitAdvance(NULL);
    dfWardenAdvance(NULL);
    dfWolvesAdvance(NULL);
    dfHotelAdvance(NULL);
    dfReinsAdvance(NULL);
    dfStrideAdvance(NULL);
}

static float settle(float t) {
    t=clamp(t,0,1);
    return t*t*(3-2*t);
}

static bool claimed(const Save *p) {
    if (p->area==FIELD) return (p->flags&FOUND)!=0;
    int k=hollowOf(p->area);
    return k>=0 && (p->thanks & ((unsigned)TUCKED_AWAY<<k));
}

static float opening(const Game *g) {
    if (!coffer.rolling || coffer.slot!=g->slot || g->p.area!=coffer.area || g->poseTime<coffer.start)
        return 1;
    float age=g->poseTime-coffer.start-coffer.back;
    return settle(age/32.f);
}

float dfRiverOpening(const Game *g) {
    return !(g->p.flags & FOUND) ? 0 : g->p.area==FIELD ? opening(g) : 1;
}

float dfFindOpening(const Game *g) {
    return hollowOf(g->p.area)>=0 && claimed(&g->p) ? opening(g) : 0;
}

static void advanceSight(const Game *g) {
    if (g->page!=PLAY || !outside(g->p.area)) {
        sight.active=false;
        return;
    }
    bool same=sight.active && sight.area==g->p.area && sight.slot==g->slot;
    if (same && sight.tick==g->poseTime) return;
    bool linked=same && sight.tick+1==g->poseTime;
    int id=g->fight.focus;
    Sight start=linked ? sight.to : (Sight){0},end=start;
    bool engaged=dfCanFocus(g,id);
    // On target changes let the old gap close in place. Sweeping
    // between two foes would expose everything along the arc.
    bool changing=engaged && linked && id!=sight.foe && start.strength>0;
    if (engaged && !changing) {
        const Enemy *e=g->enemy+id;
        V center={e->x,surface(g->p.area,e->x,e->z)+targetHeight(encounters[id].kind),e->z};
        if (!linked || id!=sight.foe || cut(center.x,center.z,start.center.x,start.center.z))
            start=(Sight){center,0};
        end.center=center;
        end.strength=fminf(1,start.strength+.125f);
        sight.foe=id;
    } else if (start.strength>0) {
        end.strength=fmaxf(0,start.strength-(changing ? .25f : .10f));
    } else {
        sight.active=false;
        return;
    }
    sight.active=true;
    sight.area=g->p.area;
    sight.slot=g->slot;
    sight.tick=g->poseTime;
    sight.from=start;
    sight.to=end;
}

float dfThreatSight(const Game *g,V *center) {
    if (!sight.active || g->page!=PLAY || g->p.area!=sight.area || g->slot!=sight.slot ||
        g->poseTime!=sight.tick) return 0;
    float back=appleDisplay.poseBack;
    const Sight a=sight.from,b=sight.to;
    *center=(V){blend(b.center.x,a.center.x,back),blend(b.center.y,a.center.y,back),
                blend(b.center.z,a.center.z,back)};
    return settle(blend(b.strength,a.strength,back));
}

// Wall prediction can shorten the game's boom in a single tick even
// with nothing yet at the lens. Keep a second, visual distance. Plan
// against the same solids, never extend it through the first obstruction,
// and move the eye along the current bearing without delaying a turn.
typedef struct { V eye; float arm; } HallView;
static struct {
    HallView present,prior;
    float bend;
    int pier;
    bool valid;
} hall;

// Pass a round pier on the open shoulder. Commit to the side on
// approach, then bring the camera in front of the pier as it recedes.
// Changing shoulders halfway would send the lens through the column.
// This only offers a longer alternative. Sweep it against every hard
// blocker below before admitting it.
static float hallBearing(const Game *g,bool linked,float *dx,float *dz) {
    const Save *p=&g->p;
    float a=p->yaw-.936f*g->view.orbit,s=sinf(a),c=cosf(a);
    float side=*dx*c-*dz*s,back=-*dx*s-*dz*c;
    if (!linked) {
        hall.pier=0;
        hall.bend=0;
    }
    int id=-1;
    float near=3.7f;
    for (int i=0;i<cryptPillarCount;++i) {
        float d=dist(cryptPillars[i].x-p->x,cryptPillars[i].z-p->z);
        if (d<near) {
            near=d;
            id=i;
        }
    }
    float bend=0,weight=0;
    float vx=p->x-action.x,vz=p->z-action.z;
    float advance=vx*s+vz*c;
    bool forward=linked && advance>.012f && advance>.64f*hypotf(vx,vz);
    if (id>=0 && back>.75f && !g->view.aim && (forward || abs(hall.pier)==id+1)) {
        float x=cryptPillars[id].x-p->x,z=cryptPillars[id].z-p->z;
        float along=-x*s-z*c,across=x*c-z*s;
        if (abs(hall.pier)!=id+1 || (along<-.88f && forward))
            hall.pier=(across>0 ? 1 : -1)*(id+1);
        float sign=hall.pier>0 ? 1 : -1;
        float angle=atan2f(sign*across,along);
        float tangent=angle-asinf(fminf(1,.91f/fmaxf(.1f,near)));
        weight=settle((3.53f-near)/1.17f)*settle((along+2.15f)/1.51f);
        float target=fminf(-.15f,tanf(clamp(tangent,-.55f,.1f)));
        bend=weight*(sign*target*back-side);
    } else {
        hall.pier=0;
    }
    // In the narrow return passage the outer wall can be alongside
    // the traveler for a long stretch. Move across the shoulder toward
    // the free side rather than shortening the arm to eye height.
    if (!hall.pier && fabsf(c)>.72f && !g->view.aim) {
        float edge=places[p->area].width-.63f;
        float x=p->x+2.22f*(*dx);
        bend=clamp((clamp(x,-edge,edge)-x)/(2.22f*c),-.61f,.61f);
        weight=settle(fabsf(bend)*3.1f);
    }
    hall.bend+=clamp(bend-hall.bend,-.048f,.048f);
    *dx+=hall.bend*c;
    *dz-=hall.bend*s;
    return weight;
}

static bool hallStop(const Game *g,float d,float x,float y,float z,float h) {
    return h<.45f || y>=4.34f || sideDoor(&g->p,x,z,.322f) ||
           appleCameraNear(g->p.area,x,z,h,.072f) ||
           (d>g->view.arm && otherOccupants(g,g->p.area,x,z,.23f));
}

static void placeHallView(const Game *g,bool linked) {
    const Camera *v=&g->view;
    const Save *p=&g->p;
    if (p->area==CROOKED_FIELD && v->arm>.1f && !g->opt.steady && !g->opt.firstPerson) {
        // A stamp can shove the traveler half a metre in one tick.
        // Take that displacement over two ticks on a clear boom.
        // Preserve the actual hit, gaze, aim and first-person viewpoint.
        HallView next={{v->x,v->y,v->z},v->arm};
        bool keep=linked && hall.valid;
        if (keep && !v->aim && v->arm>=3.6f && hall.present.arm>=3.6f) {
            V last=hall.present.eye;
            float dx=last.x-v->x,dy=last.y-v->y,dz=last.z-v->z;
            float step=sqrtf(dx*dx+dy*dy+dz*dz);
            if (step>.30f && step<.85f) {
                float back=fminf(.34f,step-.30f)/step;
                next.eye=(V){v->x+back*dx,v->y+back*dy,v->z+back*dz};
            }
        }
        hall.prior=keep ? hall.present : next;
        hall.present=next;
        hall.valid=true;
        hall.pier=0;
        hall.bend=0;
        return;
    }
    if (p->area!=CRYPT || v->arm<.10f || g->opt.steady || g->opt.firstPerson) {
        hall.valid=false;
        return;
    }
    linked=linked && hall.valid;
    float desired=v->arm;
    // The room rig already adds a side step for doorways. The
    // render shoulder replaces it, including on the tick it retracts.
    float turn=p->yaw-v->orbit;
    float dx=(v->x-p->x-v->aside*cosf(turn))/desired;
    float dz=(v->z-p->z+v->aside*sinf(turn))/desired;
    float slope=tanf(v->pitch),focus=v->y-slope*desired;
    // The crypt's learned lens table includes the starting posts of
    // the drowned watch. A sentinel who has walked away leaves no
    // masonry there. Keep the table in the desired distance, and use
    // only real walls and occupants for the hard stop on this sweep.
    float around=hallBearing(g,linked,&dx,&dz);
    float distanceGoal=fmaxf(desired,2.3f*around);
    float range=linked ? fmaxf(distanceGoal,hall.present.arm) : distanceGoal;
    float hard=range,soft=distanceGoal;
    float vx=p->x-action.x,vz=p->z-action.z;
    if (linked && vx*vx+vz*vz<.021f && vx*vx+vz*vz>.00018f && !v->aim) {
        // Reserve enough ticks to approach a column before walking
        // through its tangent. The actual ray below always has priority.
        for (int look=3;look<=27;look+=3) {
            float x=p->x+vx*look,z=p->z+vz*look;
            if (solid(p->area,x,z,.24f)) break;
            for (float d=.1f;d+.058f*look<soft;d+=.16f)
                if (cryptSolid(x+dx*d,z+dz*d,.4f+.009f*look)) {
                    soft=fmaxf(.14f,d-.12f)+.058f*look;
                    break;
                }
        }
    }
    for (float d=.145f;d<=range+.145f;d+=.145f) {
        float step=fminf(range,d);
        float x=p->x+dx*step,z=p->z+dz*step;
        float y=focus+slope*step, h=y-surface(p->area,x,z);
        if (hallStop(g,step,x,y,z,h)) {
            // Refine the last safe distance at a jamb. Quantizing
            // the eye to whole ray steps can add a visible hitch.
            float lo=fmaxf(0,step-.145f),hi=step;
            for (int k=0;k<6;k++) {
                float m=(lo+hi)*.5f;
                x=p->x+dx*m; z=p->z+dz*m;
                y=focus+slope*m; h=y-surface(p->area,x,z);
                if (hallStop(g,m,x,y,z,h)) hi=m;
                else lo=m;
            }
            hard=fmaxf(.1f,lo-.018f);
            break;
        }
        // Estimate the distance to the nearest wall at each point.
        // Widen the sweep progressively. The soft edge is independent
        // of the number of 30, 60 or 120 Hz presentation samples.
        float width=fminf(.42f+.32f*step,1.51f);
        if (step>=soft+.2f || !appleCameraNear(p->area,x,z,h,width)) continue;
        float lo=0,hi=width;
        for (int k=0;k<7;++k) {
            float m=(lo+hi)*.5f;
            if (appleCameraNear(p->area,x,z,h,m)) hi=m;
            else lo=m;
        }
        // Keep room to look down a narrow passage when the camera
        // travels away from, or parallel to, the nearest wall.
        if (step<1.45f && !appleCameraNear(p->area,x+.19f*dx,z+.19f*dz,h,hi+.018f))
            continue;
        float t=hi/width;
        float clear=fmaxf(.12f,step-.18f);
        soft=fminf(soft,clear+(distanceGoal-clear)*settle(t));
    }
    soft=fmaxf(soft,fmaxf(fminf(1.185f,desired),2.04f*around));
    soft=blend(soft,desired,v->aim);
    if (linked) {
        float old=hall.present.arm;
        soft=old+clamp(soft-old,-.134f,.11f);
    }
    float distance=fminf(hard,soft);
    HallView next={{p->x+distance*dx,focus+slope*distance,p->z+distance*dz},distance};
    hall.prior=linked ? hall.present : next;
    hall.present=next;
    hall.valid=true;
}

bool dfHallEye(const Game *g,V *position,float *length) {
    if (!hall.valid || !action.known || g->p.area!=action.area || g->slot!=action.slot ||
        g->poseTime!=action.tick || g->page!=PLAY) return false;
    HallView a=hall.present,b=hall.prior;
    float u=appleDisplay.poseBack;
    V at={blend(a.eye.x,b.eye.x,u),blend(a.eye.y,b.eye.y,u),blend(a.eye.z,b.eye.z,u)};
    if (sideDoor(&g->p,at.x,at.z,.25f) ||
        cameraBlocked(g->p.area,at.x,at.z,at.y-surface(g->p.area,at.x,at.z))) return false;
    *position=at;
    *length=blend(a.arm,b.arm,u);
    return true;
}

static bool inPose(const Game *g);

// A door opened from dialogue or a puzzle can finish the tick before
// the ordinary play camera runs. A frame with the previous world's eye
// can show a solid wall, and the old boom can take many ticks to recover.
void dfMotionStep(Game *g, Cmd c) {
    int area=g->p.area, puzzle=g->p.puzzle;
    Camera from=g->view;
    // At 30 Hz, a dropped draw, or a last fractional display sample,
    // the outgoing game is our last chance to finish this pose. Only
    // run the missing joint solve, never an additional render or step.
    // Being mounted disables the traveler's on-foot action history.
    // Residents still track the rider on ticks without a displayed pose.
    bool walking=inPose(g);
    if (walking || (g->page==PLAY && g->p.riding)) {
        clearOffsets();
        dfFinishManners(g);
        if (walking && !action.visor) dfFinishTravelerPose(g);
        dfFinishResidentPoses(g);
    }
    int boost=area==KITE_SEA ? g->flight.burst : 0;
    int petals=g->flight.petals;
    int sent=g->p.sent;
    bool fire=g->p.firstFire;
    int hollow=hollowOf(area);
    int box=area==FIELD ? CHEST : hollow>=0 ? HOLLOW_FIND+hollow : -1;
    bool closed=g->page==PLAY && box>=0 && !claimed(&g->p);
    if (g->page==WORKSHOP && g->bench.draw) {
        clearOffsets();
        dfYardPrepare(g,c);
    }
    step(g,c);
    if (g->page==WORKSHOP) dfYardAdvance(g,c.held);
    if (g->page!=POTTERY || g->clay.mode!=SHARE_POTS || !g->clay.step)
        appleDisplay.potMoved=0;
    else if (g->clay.flash==DFKettlePass)
        appleDisplay.potMoved=g->poseTime+1;
    if (closed && area==g->p.area && g->page==TALK && g->dialog==box && claimed(&g->p)) {
        coffer.area=area;
        coffer.slot=g->slot;
        coffer.start=g->poseTime;
        coffer.rolling=true;
    } else if (coffer.rolling && (g->slot!=coffer.slot || g->p.area!=coffer.area ||
               !claimed(&g->p) || g->poseTime<coffer.start ||
               g->poseTime-coffer.start>32 || (g->page!=PLAY && g->page!=TALK))) {
        coffer.rolling=false;
    }
    coffer.back=0;
    // Advance the flight pose on simulation ticks, including ticks
    // without a draw. Clear on dismount and preserve across a pause.
    if (area==KITE_SEA || g->p.area==KITE_SEA) {
        // A pickup and the hearth reuse the petal timer. Only a newly
        // delivered letter may rock a bell, never a repeated reading.
        if (area!=KITE_SEA || g->p.area!=KITE_SEA || !g->flight.petals) {
            appleDisplay.air.newLetter=0;
            appleDisplay.air.firstLight=false;
        } else if (g->flight.petals>petals || sent!=g->p.sent || fire!=g->p.firstFire) {
            appleDisplay.air.newLetter=g->p.sent & ~sent;
            appleDisplay.air.firstLight=!fire && g->p.firstFire;
        }
        if (g->p.area!=KITE_SEA || !boost || !g->flight.burst)
            appleDisplay.air.carriedThrust=0;
        else if (g->flight.burst>boost)
            appleDisplay.air.carriedThrust=dfRimeThrust(boost,appleDisplay.air.carriedThrust);
    }
    if (g->p.area!=VAULT || area!=VAULT || g->p.puzzle<3 || g->page<PLAY)
        appleDisplay.vaultOpened=0;
    else if (puzzle<3)
        appleDisplay.vaultOpened=g->poseTime+1;
    if (area!=g->p.area && g->page>=PLAY && from.x==g->view.x &&
        from.y==g->view.y && from.z==g->view.z)
        updateCamera(g,true);
}

void dfMotionAdvance(const Game *g) {
    dfAdvanceOutings(g);
    advanceSight(g);
    advanceFlock(g);
    advanceOrbit(g);
    dfCryptAdvance(g);
    dfPatrolAdvance(g);
    dfHarrowAdvance(g);
    dfSpoutAdvance(g);
    dfGlassAdvance(g);
    dfUnlitAdvance(g);
    dfWardenAdvance(g);
    dfWolvesAdvance(g);
    dfHotelAdvance(g);
    dfReinsAdvance(g);
    float facing=dfStrideAdvance(g);
    if (g->page!=PLAY || g->p.riding || g->cart.active || g->line.active) {
        // A conversation can interrupt a step while the watch is
        // still visible. Only discard the traveler's attack history.
        action=(ActionPose){0};
        return;
    }
    ActionPose old=action;
    if (old.area!=g->p.area || old.slot!=g->slot || old.visor!=!!g->opt.firstPerson || cut(old.x,old.z,g->p.x,g->p.z))
        old.known=false;
    if (old.known && old.tick==g->poseTime && old.attack==g->attack) return;
    bool linked=old.known && old.tick+1==g->poseTime;
    placeHallView(g,linked);
    int form=g->fight.action.form;
    action=(ActionPose){
        .tick=g->poseTime,.area=g->p.area,.slot=g->slot,.known=true,.visor=!!g->opt.firstPerson,
        .x=g->p.x,.z=g->p.z,.heading=g->face,.facing=facing,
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
    action.pivot=starting ? fabsf(remainderf(g->face-old.facing,2*PI))>.28f : old.pivot;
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

static bool movingReply(const Game *g) {
    if (!dfPostCard(g) || !g->flight.petals) return false;
    return (g->flight.card==MAIL_REPLY && appleDisplay.air.newLetter) ||
           (g->flight.card==FIRST_LIGHT && appleDisplay.air.firstLight);
}

bool dfMotionFlight(const Game *g) {
    return movingReply(g) || dfSteeringFlight(g) || (g->page==ROUND_PAGE && g->winds.night.stage==NIGHT_PERCH &&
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
    if (a->page!=ROUND_PAGE || !dfMotionFlight(a) || !dfMotionFlight(b) || u->night.stage!=v->night.stage ||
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
        case WORKSHOP: {
            const Workshop *w=&g->bench;
            if (w->mode!=BENCH_TRY) return onActionFloor(g);
            int limb=w->choice==LIMBS ? (int)(g->p.hammer&LIMB_MASK) : w->choice;
            return w->arrow ? w->arrow>=38 : w->draw>0 && w->draw<NOCKED+pullTime(limb);
        }
        case WIND_TALE: return g->inspected>=LOW_CALL && (g->p.sail&WING_CALL);
        case SKY_LIFT: return g->wind.voyage>=SKY_RESCUE && g->wind.voyage<=SKY_DOWN;
        case HILL_GLIDE: return g->hill.air>0;
        case POT_FLIGHT: return potFlying(g);
        case TALK: return g->p.area==CHOIR && g->dialog==RIVER_WARDEN;
        case OAR_BOUT: return g->p.area==CHOIR;
        case POTTERY:
            if (g->clay.mode==LIGHT_FEAST) return g->clay.step && dfKettleAge(g)<DFLampTicks;
            return g->clay.mode==SHARE_POTS && g->clay.step && dfKettleAge(g)<DFKettleEnd;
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
        case WORKSHOP: {
            const Workshop *u=&a->bench,*v=&b->bench;
            if (u->mode!=v->mode) return b;
            if (v->mode==FLOOR_FIGHT || v->mode==FLOOR_ROUTE) {
                // Interpolate the floor and traveler together. Leave the
                // original positions in the HUD's reach and cue tests.
                if ((u->time+1)%180000==v->time) appleDisplay.poseBack=back;
                return b;
            }
            if (u->choice!=v->choice || u->age+1!=v->age) return b;
            // The diagram needs only a fractional tick. No second
            // game copy and no change to the fitted limb or charge.
            if (v->arrow) appleDisplay.ride.age=COUNTDOWN(bench.arrow);
            else if (u->draw+1==v->draw) appleDisplay.ride.age=back;
            return b;
        }
        case WIND_TALE:
            if (a->inspected!=b->inspected || a->wind.first!=b->wind.first ||
                a->wind.tick+1!=b->wind.tick) return b;
            picture=*b;
            appleDisplay.ride.age=back;
            break;
        case SKY_LIFT: {
            const HighWind *u=&a->wind,*v=&b->wind;
            if (u->voyage!=v->voyage || u->tick+1!=v->tick ||
                u->origin.x!=v->origin.x || u->origin.z!=v->origin.z) return b;
            // Use the authored arc at the display time, including the
            // shoulder pulse. A rescue leaves the traveler's feet planted.
            picture=*b;
            appleDisplay.ride.age=back;
            picture.wind.glance=blendAngle(u->glance,v->glance,t);
            MIX(wind.tilt);
            if (v->voyage!=SKY_RESCUE) {
                SkyPose seat=wingPath(v->voyage,v->tick-back);
                picture.p.x=seat.x;
                picture.p.z=seat.z;
                picture.y=seat.y+1-ground(seat.x,seat.z);
                picture.face=seat.yaw;
            }
            break;
        }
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
        case POTTERY:
            // A changed offer, an early dismissal or a reload is a cut.
            // The exchange has no fractional game state to copy.
            if (a->p.borrowers==b->p.borrowers && a->clay.mode==b->clay.mode &&
                a->clay.row==b->clay.row &&
                dfKettleAge(a)+1==dfKettleAge(b))
                appleDisplay.ride.flash=appleDisplay.poseBack=back;
            return b;
        case FERRY:
            if (a->crossing+1!=b->crossing || a->passage.x!=b->passage.x ||
                a->passage.z!=b->passage.z || a->p.x!=b->p.x || a->p.z!=b->p.z) return b;
            picture=*b;
            appleDisplay.ride.age=back;
            break;
        case TALK:
            picture=*b;
            break;
        case OAR_BOUT:
            // Keep the answer and turn discrete. During a stroke only
            // the arm pose and the padding sample fractional time.
            picture=*b;
            if (a->oars.turn==b->oars.turn && a->oars.land<=b->oars.land)
                MIX(oars.swing);
            appleDisplay.ride.age=COUNTDOWN(oars.land);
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
    // Let the lid finish while reading the note and on the first
    // frame back in play, without blending the two pages or cameras.
    if (coffer.rolling && a->slot==b->slot && a->p.area==coffer.area &&
        b->p.area==coffer.area && claimed(&a->p) && a->poseTime+1==b->poseTime)
        coffer.back=1-fmaxf(0,t);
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
    // The saddle holds position while a letter is open. Sample the
    // wings, bank recovery, player's pan and scene clock. Never blend
    // across opening a letter or granting a reward.
    if (dfPostCard(b) && dfPostCard(a) && (movingReply(b) || appleDisplay.air.postEdge) &&
        a->slot==b->slot && a->poseTime+1==b->poseTime && a->p.sent==b->p.sent &&
        a->p.firstFire==b->p.firstFire && a->flight.card==b->flight.card &&
        a->flight.paper==b->flight.paper && (a->flight.petals==b->flight.petals+1 ||
                                           (!a->flight.petals && !b->flight.petals))) {
        t=fmaxf(t,0);
        picture=*b;
        appleDisplay.poseBack=1-t;
        picture.pitch=blend(a->pitch,b->pitch,t);
        picture.flight.orbit=blendAngle(a->flight.orbit,b->flight.orbit,t);
        picture.flight.beat=blendAngle(a->flight.beat,b->flight.beat,t);
        picture.flight.bank=blend(a->flight.bank,b->flight.bank,t);
        picture.flight.angle=blend(a->flight.angle,b->flight.angle,t);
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
    // An obstacle can pull the travel camera inward by metres in one
    // tick. Interpolate along the shortened orbit without crossing the solid.
    bool clipped = b->view.arm+.8f < a->view.arm && (outside(b->p.area) || b->p.area==CRYPT) &&
                   !b->cart.active && !b->line.active &&
                   !b->opt.firstPerson && fabsf(remainderf(a->p.yaw-b->p.yaw,2*PI)) < .16f &&
                   fabsf(a->view.pitch-b->view.pitch) < .12f;
    // Never sweep through a wall on fast travel, resuming play, mounting,
    // a story transition or a switch between camera rigs.
    if (b->page != PLAY || a->page != PLAY || a->p.area != b->p.area ||
        // The course stores its next gate in the riding field. Passing a
        // flag is continuous motion. Only getting on or off is a cut.
        a->slot != b->slot || !!a->p.riding != !!b->p.riding ||
        a->cart.active != b->cart.active || a->line.active != b->line.active ||
        a->opt.firstPerson != b->opt.firstPerson || a->opt.steady != b->opt.steady ||
        cut(a->p.x,a->p.z,b->p.x,b->p.z) || fabsf(a->y-b->y) > 1 ||
        (!clipped && (cut(a->view.x,a->view.z,b->view.x,b->view.z) || fabsf(a->view.y-b->view.y) > 1)) ||
        b->poseTime != a->poseTime + 1) {
        // Skip interpolation across the cut. Still share terrain work
        // across all display samples of this simulation tick.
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
    if (a->wild.area==b->wild.area)
        for (int i=0;i<a->wild.count && i<b->wild.count;++i) {
            const Animal *u=a->wild.animal+i,*v=b->wild.animal+i;
            if (u->den!=v->den || cut(u->at.x,u->at.z,v->at.x,v->at.z)) continue;
            VALUE(wild.animal[i].at.x); VALUE(wild.animal[i].at.z);
            VALUE(wild.animal[i].pace); VALUE(wild.animal[i].lift);
            VALUE(wild.animal[i].flight); VALUE(wild.animal[i].forage);
            ANGLE(wild.animal[i].phase);
        }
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
        // A routed wolf can still be running for almost a second.
        // Keep the model and its floor contact together until it leaves.
        bool fleeing=ashWolf(i) && v->fading && (u->hp>0 || u->fading);
        if ((!fleeing && (u->hp<=0 || v->hp<=0)) || cut(u->x,u->z,v->x,v->z)) continue;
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
    if (available) appleDisplay.paging.source = current;
    // Use the spare render snapshot only on the stale frame. The
    // navigation and touch passes see the same filtered action.
    int offer=dfOfferedSite(current);
    if (sample->target!=offer) {
        if (sample!=&picture) picture=*sample;
        picture.target=offer;
        sample=&picture;
    }
    bool ok = frame(sample);
    appleDisplay.paging.source = NULL;
    return ok;
}
