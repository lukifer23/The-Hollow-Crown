#include "DFPaws.h"

static float ease(float lo,float hi,float x) {
    float t=clamp((x-lo)/(hi-lo),0,1);
    return t*t*(3-2*t);
}
static float mix(float a,float b,float u) { return a+(b-a)*u; }
static float turn(float a,float b,float u) { return a+remainderf(b-a,2*PI)*u; }
static Point plus(Point a,Point b,float k) { return (Point){a.x+b.x*k,a.z+b.z*k}; }
static Point blend(Point a,Point b,float u) {
    return (Point){mix(a.x,b.x,u),mix(a.z,b.z,u)};
}
static Point target(Point at,float yaw,int i,float size,float sit,float lie) {
    bool front=i<2;
    float x=(i&1 ? 1 : -1)*(front ? .211f+.065f*lie : .237f+.092f*sit+.06f*lie);
    float z=front ? .474f+.27f*lie-.092f*sit : -.497f+.423f*sit+.25f*lie;
    float c=cosf(yaw)*size,s=sinf(yaw)*size;
    return (Point){at.x+x*c+z*s,at.z+z*c-x*s};
}

// A walk lifts four separate feet, a trot lifts diagonal pairs. At
// speed the hind feet gather first, the back extends and each front
// pad lands separately. Preserve the order when blending those gaits.
static float offset(int i,float trot,float bound) {
    switch (i) {
        case 1: return .5f-.354f*bound;
        case 2: return .75f-.25f*trot-.047f*bound;
        case 3: return .25f-.25f*trot-.388f*bound;
        default: return 0;
    }
}

void dfPadStep(DFPaws *w,Point center,float yaw,float size,float sit,float lie,
               float leap,float seed,bool linked) {
    DFStride *p=&w->now;
    Point delta=plus(center,p->center,-1);
    float distanceMoved=dist(delta.x,delta.z)/size;
    float rotation=remainderf(yaw-p->yaw,2*PI);
    if (!linked || distanceMoved>.57f || fabsf(rotation)>1.f) {
        *w=(DFPaws){0};
        p->center=center;
        p->yaw=yaw;
        p->phase=seed;
        for (int i=0;i<4;i++) {
            p->pad[i].at=target(center,yaw,i,size,sit,lie);
            p->pad[i].yaw=yaw;
        }
        w->prev=*p;
        return;
    }
    w->prev=*p;
    p->center=center;
    p->yaw=yaw;
    float travel=fmaxf(distanceMoved,.49f*fabsf(rotation));
    float swept=distanceMoved+.48f*fabsf(rotation);
    float speed=fminf(13,travel/DT);
    w->travel=blend(w->travel,delta,.56f);
    w->swing=mix(w->swing,rotation,.53f);
    p->lean=mix(p->lean,clamp(w->swing*8,-1,1),.184f);
    p->drive=mix(p->drive,ease(.02f,1.26f,speed),.232f);
    p->trot=mix(p->trot,ease(.78f,1.72f,speed),.22f);
    // A tight turn raises cadence without turning a stationary pivot
    // into a gallop.
    p->bound=mix(p->bound,ease(2.29f,4.84f,distanceMoved/DT),.178f);
    float length=.80f+.289f*fminf(8,speed)+.08f*fmaxf(0,speed-8);
    float cadence=fminf(.065f,swept/length);
    float phase=p->phase+cadence;
    float support=.642f-.126f*p->trot-.285f*p->bound;
    // An escort pup can run the same road as a grown wolf at less
    // than half its size. Reduce stance time in that long bound.
    support=fminf(support,.67f/fmaxf(.1f,length));
    float period=clamp(1/fmaxf(cadence,.019f),15,49);
    float lead=fminf(10,period*support*.5f);
    bool moving=travel>.0002f;
    bool flight=moving && (p->bound>.27f || (fabsf(rotation)>.12f && speed>3));
    // Only feet planted on both ends of the tick support an animal
    // at intermediate display times. A foot landing this tick cannot
    // yet take the last supporting foot's weight.
    int planted=0;
    for (int i=0;i<4;i++) planted+=w->span[i]==0;
    for (int i=0;i<4;i++) {
        DFPad *pad=p->pad+i;
        Point stance=target(center,yaw,i,size,sit,lie);
        Point d=plus(stance,pad->at,-1);
        float error=dist(d.x,d.z)/size;
        float twist=fabsf(remainderf(pad->yaw-yaw,2*PI));
        float prev=p->phase-offset(i,w->prev.trot,w->prev.bound);
        float next=phase-offset(i,p->trot,p->bound);
        if (moving && floorf(next)>floorf(prev)) w->queued[i]=6;
        else if (w->queued[i]) --w->queued[i];
        bool adjust=!moving && (error>.046f || twist>.24f);
        float cycle=next-floorf(next);
        bool strained=error>.382f || twist>.529f;
        bool swinging=cycle<1-support;
        // At speed, let the trailing leg push off before its partner.
        // Rejoin the phase in progress after a lunge or an abrupt turn.
        if (flight && !swinging && error<.615f && twist<.94f) strained=false;
        // Let the other paw of the pair take the weight before
        // releasing this one. Otherwise an abrupt pivot can strand
        // all four feet in the air for most of a stride.
        if (w->span[i]==0 && (w->queued[i] || adjust || strained)) {
            if (!flight && planted<=1) continue;
            if (!flight && w->span[i^1]>0) {
                bool anchored=!w->span[i^2] || !w->span[i^3];
                if (!anchored || (error<.397f && twist<.575f)) continue;
            }
            --planted;
            w->queued[i]=0;
            float time=flight && swinging ? period*(1-support-cycle) : period*(1-support);
            w->span[i]=adjust ? 10.f : clamp(time,flight ? 7 : 9,22);
            w->age[i]=0;
            w->height[i]=adjust ? .051f : .105f+.062f*p->trot+.084f*p->bound;
        }
        if (!w->span[i]) continue;
        // Follow a forecast of mid-stance while airborne. Give up the
        // forecast when braking, never drag a planted foot into place.
        float old=w->age[i];
        float advance=1/w->span[i];
        if (error>.595f || twist>.81f) advance=fmaxf(advance,.082f);
        if (flight && !swinging && old>.51f) advance=fmaxf(advance,.134f);
        if (!flight && w->queued[i^1]) advance=fmaxf(advance,.108f);
        if (!moving && leap==0) advance=fmaxf(advance,.1f);
        float u=old+advance;
        // Finish on the intended tick even when repeated fractions
        // such as one twenty-second fall just short of one.
        if (u>.997f) u=1;
        float a=ease(0,1,old), b=ease(0,1,u);
        float fraction=u>=1 ? 1 : clamp((b-a)/fmaxf(.000001f,1-a),0,1);
        float remain=(1-u)*w->span[i];
        float forecast=moving ? fminf(lead+remain,(.31f+1.12f*(1-u))/fmaxf(.001f,swept)) : 0;
        if (fabsf(w->swing)>.001f) forecast=fminf(forecast,.805f/fabsf(w->swing));
        float heading=yaw+w->swing*forecast;
        Point mid=plus(center,w->travel,forecast);
        Point to=target(mid,heading,i,size,sit,lie);
        Point step=plus(to,pad->at,-1);
        float distance=dist(step.x,step.z)/size;
        // Motion in world coordinates must include the carrier's
        // travel. A fixed cap here can leave the fastest pup behind.
        float speedLimit=.082f+1.74f*travel+.046f*fabsf(p->lean);
        float limit=fminf(fraction,speedLimit/fmaxf(.001f,distance));
        pad->at=plus(pad->at,step,limit);
        Point reach=plus(pad->at,stance,-1);
        float separation=dist(reach.x,reach.z);
        float radius=(.41f+.044f*p->bound)*size;
        if (separation>radius) {
            // Keep a long push-off continuous even when the opposite
            // foot lands late. The radius converges at walking speed.
            float pull=fminf(1-radius/separation,speedLimit*size/separation);
            pad->at=plus(pad->at,reach,-pull);
        }
        pad->yaw=turn(pad->yaw,heading,fraction);
        // Roll off the toes, curl the wrist under the chest and extend
        // again before touch down. The rear hock clears the front pad.
        float arc=4*u*(1-u);
        pad->lift=arc*arc*w->height[i]*(1+.31f*(1-2*u));
        pad->pitch=arc*arc*(1.04f-1.49f*u)*(i<2 ? 1 : .68f);
        w->age[i]=u;
        if (u>=1) w->span[i]=0;
    }
    p->phase=phase-floorf(phase);
}

DFStride dfPadSample(const DFPaws *w,float back) {
    DFStride p=w->now;
    if (back<=0) return p;
    const DFStride *a=&w->prev;
    p.center=blend(p.center,a->center,back);
    p.yaw=turn(p.yaw,a->yaw,back);
    p.phase+=back*remainderf(a->phase-p.phase,1);
    p.drive=mix(p.drive,a->drive,back);
    p.trot=mix(p.trot,a->trot,back);
    p.bound=mix(p.bound,a->bound,back);
    p.lean=mix(p.lean,a->lean,back);
    for (int i=0;i<4;i++) {
        DFPad *f=p.pad+i;
        const DFPad *prev=a->pad+i;
        f->at=blend(f->at,prev->at,back);
        f->yaw=turn(f->yaw,prev->yaw,back);
        f->pitch=mix(f->pitch,prev->pitch,back);
        f->lift=mix(f->lift,prev->lift,back);
    }
    return p;
}
