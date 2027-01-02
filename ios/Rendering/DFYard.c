#include "DFYard.h"
#include "rig.h"
#include <string.h>

DFYardPose dfYard;
#ifdef DF_REPLAY_AUDIT
struct DFYardTrace dfYardTrace;
#endif

// The inspection can receive a second click while the first quarter
// turn is still travelling through the train. Remember every changed
// gear for exactly the fourteen simulation steps of that turn.
enum { TurnTime=14 };
static struct {
    bool valid, shot;
    int time, slot, cog;
    unsigned char train[TurnTime];
    DFYardPose from,to;
    DFYardArrow launch;
    V end;
} floorRun;

static float length(V p) {
    return sqrtf(p.x*p.x+p.y*p.y+p.z*p.z);
}
static float between(float a,float b,float t) {
    return a+(b-a)*t;
}
static float angle(float a,float b,float t) {
    return a+remainderf(b-a,2*PI)*t;
}
static float ease(float t) {
    t=clamp(t,0,1);
    return t*t*(3-2*t);
}
static DFYardPose fixed(const Workshop *w) {
    DFYardPose p={.feet={w->x,0,w->z},.rise=treadHead(w),.time=w->time,
                  .stride=w->stride,.yaw=w->yaw,.draw=w->draw,.wheel=w->wheel,
                  .dodge=w->dodge,.flash=w->spark,.recoil=w->recoil,.guard=w->shield};
    for (int i=0;i<TREAD_POSTS;i++) {
        p.height[i]=treadHeight(w,i);
        p.turn[i]=treadGear(w,i)*.5f*PI;
    }
    // Cross the lip between boards with one short weight transfer
    // instead of stepping up by as much as a quarter metre at once.
    float left=ease((w->x+.5f*TREAD_WIDTH+.32f)/.64f);
    float right=ease((w->x-.5f*TREAD_WIDTH+.32f)/.64f);
    p.feet.y=.054f+between(between(p.height[0],p.height[1],left),p.height[2],right);
    if (!w->fighting) {
        float shoe=fminf(fabsf(w->x),fabsf(w->x+TREAD_WIDTH));
        p.feet.y+=.074f*ease((.92f-shoe)/.32f)*ease((.84f-fabsf(w->z-TREAD_RAIL))/.45f);
    }
    return p;
}

void dfYardPrepare(const Game *g,Cmd c) {
    const Workshop *w=&g->bench;
    if (w->mode!=FLOOR_FIGHT || !w->draw || (c.held&SHOT) || (c.hit&(START|SELECT))) return;
    // At 30 Hz the last draw may have no rendered frame. Solve just
    // the live archer's skeleton before the game consumes the release.
    dfYardSample(g,0);
    dfYardNock(g,&floorRun.launch);
}

static V terminal(const Workshop *w,V tip) {
    if (!w->latch) return (V){w->ax,.84f,TREAD_LATCH};
    Workshop end=*w;
    end.time=(end.time+TREAD_FLIGHT)%180000;
    float x=treadDot(w->lane),lift=w->latch==2 ? .216f : .625f;
    // The rounded crown of the brass pin faces the incoming shot.
    // Fix this point now, even if the opposite arm rises during flight.
    float r=.33f/fmaxf(.33f,dist(tip.x-x,tip.z-TREAD_LATCH));
    return (V){x+(tip.x-x)*r,treadHeight(&end,w->lane)+.261f+lift,
               TREAD_LATCH+(tip.z-TREAD_LATCH)*r};
}

void dfYardAdvance(const Game *g,unsigned held) {
    if (!g) {
        memset(&floorRun,0,sizeof floorRun);
        return;
    }
    const Workshop *w=&g->bench;
    if (w->mode==FLOOR_REST || w->mode==FLOOR_RESULT) return;
    if (g->p.area!=DRILL_YARD || (w->mode!=FLOOR_ROUTE && w->mode!=FLOOR_FIGHT)) {
        floorRun.valid=false;
        return;
    }
    if (!floorRun.valid || floorRun.slot!=g->slot || (!w->time && floorRun.time!=179999)) {
        memset(&floorRun,0,sizeof floorRun);
        floorRun.valid=true;
        floorRun.slot=g->slot;
        floorRun.time=w->time;
        floorRun.cog=w->cog;
        floorRun.from=floorRun.to=fixed(w);
        return;
    }
    if (floorRun.time==w->time) return; // Unpausing does not move the press.
    floorRun.time=w->time;
    floorRun.from=floorRun.to;
    const DFYardPose *old=&floorRun.from;
    DFYardPose p=fixed(w);
    p.braking=!w->fighting && !w->brake && (held&A);
    float dx=w->x-old->feet.x,dz=w->z-old->feet.z;
    float move=dist(dx,dz);
    float walking=w->dodge ? 0 : clamp(move/.096f,0,1);
    p.pace=between(old->pace,walking,walking>old->pace ? .39f : .47f);
    float delta=remainderf(w->yaw-old->yaw,2*PI);
    p.yaw=remainderf(old->yaw+clamp(delta,-.29f,.29f),2*PI);
    if (w->moved) p.direction=atan2f(dx,dz)-p.yaw;
    else p.direction=old->direction;
    p.lean=between(old->lean,clamp(delta,-1,1)*walking,.34f);
    p.guard=between(old->guard,p.guard,w->shield ? .72f : .37f);
    if (w->shield && w->phase==TREAD_LOCK) p.guard=1;
    if (!w->fighting) {
        memmove(floorRun.train+1,floorRun.train,TurnTime-1);
        floorRun.train[0]=(unsigned char)(w->cog^floorRun.cog);
        floorRun.cog=w->cog;
        if (w->spark) {
            for (int j=0;j<TurnTime;j++) {
                unsigned changed=floorRun.train[j];
                if (!changed) continue;
                float left=(1-ease((j+1.f)/(float)TurnTime))*PI*.5f;
                for (int k=0;k<TREAD_POSTS;k++)
                    if (changed&(3u<<(k*2))) p.turn[k]-=left;
            }
        }
    }
    if (w->arrow==TREAD_FLIGHT) {
        floorRun.shot=true;
        floorRun.end=terminal(w,floorRun.launch.tip);
    } else if (!w->arrow && w->spark!=21) floorRun.shot=false;
    floorRun.to=p;
}

void dfYardSample(const Game *g,float back) {
#ifdef DF_REPLAY_AUDIT
    dfYardTrace.flying=false;
#endif
    const Workshop *w=&g->bench;
    if (!floorRun.valid || floorRun.slot!=g->slot || floorRun.time!=w->time) {
        dfYard=fixed(w);
        return;
    }
    const DFYardPose *a=&floorRun.from,*b=&floorRun.to;
    dfYard=*b;
    if (!back) return;
    float t=1-back;
#define LERP(f) dfYard.f=between(a->f,b->f,t)
    LERP(feet.x); LERP(feet.y); LERP(feet.z); LERP(rise);
    LERP(pace); LERP(lean); LERP(guard);
    dfYard.yaw=angle(a->yaw,b->yaw,t);
    dfYard.time-=back;
    dfYard.direction=angle(a->direction,b->direction,t);
    dfYard.stride=angle(a->stride,b->stride,t);
    if (w->draw && a->draw+1==b->draw) LERP(draw);
    if (w->wheel && a->wheel==b->wheel+1) LERP(wheel);
    if (w->dodge && a->dodge==b->dodge+1) LERP(dodge);
    if (w->spark && a->flash==b->flash+1) LERP(flash);
    if (w->recoil && a->recoil==b->recoil+1) LERP(recoil);
    for (int k=0;k<TREAD_POSTS;k++) {
        LERP(height[k]);
        dfYard.turn[k]=angle(a->turn[k],b->turn[k],t);
    }
#undef LERP
}

bool dfYardFlight(const Game *g,DFYardArrow *arrow) {
    const Workshop *w=&g->bench;
    if (!floorRun.valid || !floorRun.shot || floorRun.slot!=g->slot ||
        floorRun.time!=w->time || (!w->arrow && w->spark!=21)) return false;
    float age=TREAD_FLIGHT-w->arrow;
    if (age>0 && w->mode==FLOOR_FIGHT) age-=appleDisplay.poseBack;
    const DFYardArrow *start=&floorRun.launch;
    V shaft=addV(start->tip,scaleV(start->tail,-1));
    V path=addV(floorRun.end,scaleV(start->tip,-1));
    float align=ease(age*.5f),size=length(shaft);
    V direction=addV(scaleV(shaft,1-align),scaleV(path,align*size/fmaxf(.001f,length(path))));
    arrow->tip=addV(start->tip,scaleV(path,age/(float)TREAD_FLIGHT));
    arrow->tail=addV(arrow->tip,scaleV(direction,-size/fmaxf(.001f,length(direction))));
#ifdef DF_REPLAY_AUDIT
    dfYardTrace=(struct DFYardTrace){true,arrow->tail,arrow->tip,floorRun.end,age};
#endif
    return true;
}
