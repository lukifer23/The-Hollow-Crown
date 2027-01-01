#include "DFRowan.h"
#include "animal.h"

typedef struct {
    Point at;
    float lift, tip, along, across;
    int settle,duration;
    bool released;
} Pastern;
typedef struct {
    int area,slot,tick,stopped;
    bool ready;
    Point center;
    float face;
    Pastern leg[4];
    DFReins feet;
} Ride;
static Ride old,now;

static float mix(float a,float b,float t) { return a+t*(b-a); }
static float angle(float a,float b,float t) { return a+remainderf(b-a,2*PI)*t; }
static float approach(float x,float goal,float limit) { return x+clamp(goal-x,-limit,limit); }

static Point roadPoint(Point p,float c,float s) {
    return (Point){now.center.x+c*p.x+s*p.z,now.center.z-s*p.x+c*p.z};
}

// At a halt the stride clock stops immediately but the trot and gallop
// weights decay over several ticks. A stationary leg must not chase
// the shifting phase offsets. Keep supporting feet where they fell,
// bringing overextended and airborne ones home on staggered arcs.
static bool restStep(int i,const Pastern *from,Pastern *p,float *lift,float *tip) {
    static const int order[]={0,3,2,1};
    float reach=hypotf(from->along,from->across);
    if (!from->settle && (old.feet.road.held&(1u<<i)) &&
        (reach<.16f || now.stopped<=order[i])) return true;
    int age=from->settle;
    if (!age && (reach>.028f || from->lift>.024f))
        age=5+(int)fminf(6,reach*8);
    if (age>1) {
        p->settle=age-1;
        p->duration=from->duration ? from->duration : age;
        float v=age/(float)p->duration, u=(age-1)/(float)p->duration;
        float weight=gaitMix(u)/gaitMix(v);
        p->along=from->along*weight;
        p->across=from->across*weight;
        *lift=fmaxf(sinf(PI*u)*.078f,from->lift-.061f);
        *tip=approach(from->tip,0,.145f);
    } else {
        p->along=p->across=*lift=*tip=0;
    }
    return false;
}

static void place(const Game *g,int i,bool linked,float c,float s,Point grade,
                  HartSpring spring,HoofStep step) {
    const Pastern *from=&old.leg[i];
    Pastern *p=&now.leg[i];
    Point base=hartFoot(i);
    unsigned bit=1u<<i;
    bool supported=step.grounded && !g->y;
    float lift=step.height, tip=step.tip;
    p->across=clamp(spring.side*(1-spring.tuck)*step.reach,-.13f,.13f);
    p->along=mix(spring.forward,1,spring.tuck)*step.reach;
    bool pin=false;
    if (linked && now.stopped) {
        pin=restStep(i,from,p,&lift,&tip);
        supported=!p->settle;
    } else if (linked) {
        // Gait changes can move the desired strike by most of a metre
        // in a tick. Limit motion relative to the shoulder, separately
        // from travel down the road, and lift before changing a plant.
        float pace=clamp(g->gait.speed/GALLOP_SPEED,0,1);
        float sweep=.084f+.129f*pace;
        float goal=p->along;
        p->along=approach(from->along,goal,sweep);
        p->across=approach(from->across,p->across,.076f);
        bool reaching=fabsf(goal-p->along)>.008f;
        supported&=!reaching;
        if (reaching) lift=fmaxf(lift,.072f);
        if (supported && (old.feet.road.held&bit)) {
            Point at=roadPoint((Point){base.x+p->across,base.z+p->along},c,s);
            pin=hypotf(from->at.x-at.x,from->at.z-at.z)<.11f &&
                fabsf(remainderf(old.feet.yaw[i]-now.face,2*PI))<.24f;
            if (!pin) {
                lift=fmaxf(.067f,lift);
                supported=false;
            }
        }
    }
    DFReins *out=&now.feet;
    if (pin) {
        // Retain position AND orientation. A hoof twisting in place
        // otherwise looks as if it is skidding around the bend.
        p->at=from->at;
        float dx=p->at.x-now.center.x, dz=p->at.z-now.center.z;
        p->across=dx*c-dz*s-base.x;
        p->along=dx*s+dz*c-base.z;
        out->road.held|=bit;
        out->road.height[i]=old.feet.road.height[i];
        out->pitch[i]=old.feet.pitch[i];
        out->roll[i]=old.feet.roll[i];
        out->yaw[i]=old.feet.yaw[i];
    } else {
        p->at=roadPoint((Point){base.x+p->across,base.z+p->along},c,s);
        if (linked) {
            // A one-tick lift disappears between consecutive 30 Hz
            // samples. Keep the second tick clear of the ground even
            // if the new gait has already reached its next strike.
            p->released=(old.feet.road.held&bit)!=0;
            if (from->released) {
                lift=fmaxf(.057f,lift);
                supported=false;
            }
            // Build flex over more than one frame on push-off. The
            // first centimetre of lift bends a straight knee the most.
            float rise=(old.feet.road.held&bit) ? .048f : .089f+.026f*g->stride;
            lift=approach(from->lift,lift,rise);
            tip=approach(from->tip,tip,.198f);
        }
        if (supported && lift<=.003f && fabsf(tip)<.035f) {
            out->road.held|=bit;
            lift=tip=0;
        }
        p->lift=lift;
        p->tip=tip;
        int area=g->p.area;
        float y=renderedFloor(area,p->at.x,p->at.z);
        if (spring.tuck>0) y=mix(y,renderedFloor(area,g->p.x,g->p.z),spring.tuck);
        out->road.height[i]=y+g->y+lift;
        out->pitch[i]=tip-atanf(grade.z)*(1-spring.tuck);
        out->roll[i]=atanf(grade.x)*(1-spring.tuck);
        out->yaw[i]=now.face;
    }
    out->road.spot[i]=p->at;
}

void dfReinsAdvance(const Game *g) {
    if (!g || !g->p.riding) {
        now.ready=false;
        return;
    }
    const Save *p=&g->p;
    // An overlay can continue drawing the world behind it. Freeze the
    // feet until play resumes, then recheck identity and displacement.
    if (g->page!=PLAY) {
        if (now.ready && now.slot==g->slot && now.area==p->area &&
            p->x==now.center.x && p->z==now.center.z) now.tick=g->poseTime;
        else now.ready=false;
        return;
    }
    bool linked=now.ready && now.slot==g->slot && now.area==p->area &&
                hypotf(now.center.x-p->x,now.center.z-p->z)<.6f;
    if (linked && now.tick==g->poseTime) return;
    linked=linked && now.tick+1==g->poseTime;
    old=now;
    now=(Ride){.ready=true,.area=p->area,.slot=g->slot,.tick=g->poseTime,
               .center={p->x,p->z},.face=g->face};
    if (!g->moving && !g->y) now.stopped=linked ? (old.stopped<16 ? old.stopped+1 : 16) : 1;
    if (linked) {
        float turn=remainderf(g->face-old.face,2*PI);
        now.face=remainderf(old.face+clamp(.48f*turn,-.141f,.141f),2*PI);
    }
    now.feet.face=now.face;
    float s=sinf(now.face), c=cosf(now.face);
    Point grade=footing(p->area,p->x,p->z,now.face,1);
    HartSpring spring=hartSpring(g);
    // The grade can reverse under the shoulders as the first pair
    // clears a slope. Carry the chest into the jump over several ticks
    // without delaying the actual lift or moving a grounded hoof.
    float pitch=-atanf(grade.z*(1-spring.tuck))-.238f*spring.arc;
    now.feet.incline=linked ? approach(old.feet.incline,pitch,.085f) : pitch;
    now.feet.turn=linked ? approach(old.feet.turn,spring.turn,.088f) : spring.turn;
    spring.side=sinf(g->gait.heading-now.face);
    spring.forward=cosf(g->gait.heading-now.face);
    Hoofbeat beat=hoofbeat(g->stride);
    for (int i=0;i<4;i++) {
        HoofStep step=leapingStep(hoofprint(beat,g->walk,i),i,spring);
        place(g,i,linked,c,s,grade,spring,step);
    }
    if (!linked) old=now;
}

void dfReinsSample(const Game *g,DFReins *out,HartSpring *spring) {
    if (!now.ready || now.tick!=g->poseTime || now.area!=g->p.area ||
        now.slot!=g->slot || hypotf(now.center.x-g->p.x,now.center.z-g->p.z)>.6f) return;
    *out=now.feet;
    float u=appleDisplay.poseBack;
    spring->land=sinf(PI*(g->gait.landing-appleDisplay.landBack)/12.f);
    spring->tracks=&out->road;
    spring->ride=out;
    spring->turn=mix(out->turn,old.feet.turn,u);
    if (!u) return;
    out->incline=mix(out->incline,old.feet.incline,u);
    out->face=angle(now.face,old.face,u);
    for (int i=0;i<4;i++) {
        const DFReins *prev=&old.feet;
        Point a=now.leg[i].at,b=old.leg[i].at;
        out->road.spot[i]=(Point){mix(a.x,b.x,u),mix(a.z,b.z,u)};
        out->road.height[i]=mix(out->road.height[i],prev->road.height[i],u);
        out->pitch[i]=mix(out->pitch[i],prev->pitch[i],u);
        out->roll[i]=mix(out->roll[i],prev->roll[i],u);
        out->yaw[i]=angle(out->yaw[i],prev->yaw[i],u);
        if (!(prev->road.held&(1u<<i)) || a.x!=b.x || a.z!=b.z)
            out->road.held&=~(1u<<i);
    }
}


#if defined(DF_REPLAY_AUDIT)
DFRowanTrace dfRowanTrace;
int dfReinsView;

static float betweenJoints(V a,V b) {
    V d=addV(a,scaleV(b,-1));
    return sqrtf(d.x*d.x+d.y*d.y+d.z*d.z);
}

// Compare endpoints from both adjacent bones. A joint solver can reach
// the road while the rendered fetlock and hoof still separate.
void dfRecordHart(const Joint *j,HartSpring s,int faces) {
    if (!s.tracks || !dfReinsView) return;
    DFRowanTrace *r=&dfRowanTrace;
    r->faces=faces;
    r->held=s.tracks->held;
    r->chest=transform(j+BODY,(V){0,1.075f,0});
    r->withers=transform(j+NECK_RUFF,(V){0,1.187f,.526f});
    r->saddle=transform(j+BODY,(V){0,1.512f,-.072f});
    r->muzzle=transform(j+SKULL,(V){0,1.793f,1.406f});
    r->tail=transform(j+TENDRIL0,(V){0,.733f,-1.221f});
    r->blink=1-betweenJoints(j[LIDS].y,(V){0});
    for (int i=0;i<2;i++) {
        float side=i ? 1 : -1;
        r->ears[i]=transform(j+EAR0+i,(V){side*.539f,2.218f,.675f});
        r->stifle[i]=transform(j+THIGH0+i,(V){side*.248f,.807f,-.559f});
    }
    for (int i=0;i<4;i++) {
        Point at=hartFoot(i);
        V root={at.x,1.134f,at.z},ankle={at.x,.184f,at.z},knee={at.x,.57f,at.z};
        const Joint *leg=j+LEG0+i,*shin=j+FOOT0+i,*hoof=j+HOOF0+i;
        r->shoulder[i]=transform(i<2 ? leg : j+THIGH0+i-2,root);
        r->knee[i]=transform(shin,knee);
        r->ankle[i]=transform(hoof,ankle);
        r->foot[i]=transform(hoof,(V){at.x,0,at.z});
        r->toe[i]=transform(hoof,(V){at.x,.002f,at.z+.165f});
        r->seam[i]=fmaxf(betweenJoints(transform(leg,knee),r->knee[i]),
                         betweenJoints(transform(shin,ankle),r->ankle[i]));
        if (i>=2) r->seam[i]=fmaxf(r->seam[i],betweenJoints(r->stifle[i-2],
            transform(leg,(V){at.x,.807f,at.z})));
        if (s.tracks->held&(1u<<i)) {
            Point spot=s.tracks->spot[i];
            r->gap[i]=betweenJoints(r->foot[i],(V){spot.x,s.tracks->height[i],spot.z});
        }
    }
}
#endif
