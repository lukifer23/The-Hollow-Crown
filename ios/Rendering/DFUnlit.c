#include "DFUnlit.h"
#include "DFFigures.h"
#include "DFMaterials.h"
#include "DFPatrol.h"
#include "thicket.h"
#include "pelt.h"

enum {
    UBody,UEye0,UEye1,UEar0,UEar1,UTuft,UCurl,UPaw0,UPaw1,UArm0,UArm1,UHandle,UWaxEdge,ULoop
};
enum {
    UNight,UInk,UDusk,UHaze,UPlum,ULining,UStar,UPupil,UBlue,UIce,UGlint,
    USteel,UTin,UBlueTin,UBronze,UCopper,UGold,UWax,UDyes
};
_Static_assert(ULoop<MAX_JOINTS && UDyes<=MAX_PAINTS,"unlit residents");
#include "DFUnlit.inc"

typedef struct {
    Point at,pad;
    float planted;
    float lift,load,swing,heading,bend,wind,draw,ready,kick,stun,fall;
} Hop;
typedef struct {
    Hop prev,now;
    Point launch;
    float peak,compression;
    int age,duration,attacks,release;
    bool active;
} Hopper;
typedef struct {
    float prev,now;
    bool watching,last;
} Gaze;
static struct {
    Gaze gaze[3];
    int hp,flash,split;
    bool gather,oldHit;
    Hopper actors[DEEP_END-DEEP_FOES];
    int tick,slot;
    bool active;
} unlitClock;
#ifdef DF_REPLAY_AUDIT
DFUnlitTrace dfUnlitTrace[DEEP_END-DEEP_FOES];
DFDimTrace dfDimTrace[3];
#endif

static float ease(float a,float b,float x) {
    float u=clamp((x-a)/(b-a),0,1);
    return u*u*(3-2*u);
}

static Hop rest(const Enemy *e) {
    Point at={e->x,e->z};
    float w=windUp(e);
    return (Hop){.draw=w*(1-ease(.72f,.972f,w)),.ready=ease(.38f,.95f,w),
                 .at=at,.pad=at,.heading=e->yaw,.planted=e->yaw,.wind=w,
                 .fall=e->fading ? 1-e->fading/(float)STILL_TICKS : 0};
}

static bool puff(const Game *g,int id) {
    for (int i=0;i<PROJECTILES;i++) {
        const Missile *b=g->fight.shots+i;
        if (b->owner==id && b->left>0 && b->x==b->origin.x && b->z==b->origin.z) return true;
    }
    return false;
}

// A dimling bounds on two paws. A snuffer winds up its single handle
// and springs off a much wider base. Distance starts a hop, but elapsed
// simulation steps finish it even if an attack stops the chase.
static void advance(Hopper *p,const Game *g,int id,bool same) {
    const Enemy *e=g->enemy+id;
    bool cap=encounters[id].kind==SNUFFER;
    if (e->under || (!e->fading && e->hp<=0)) {
        p->active=false;
        return;
    }
    Hop a=p->now, s=rest(e);
    float dx=s.at.x-a.at.x,dz=s.at.z-a.at.z;
    if (!same || !p->active || dx*dx+dz*dz>.25f*.25f) {
        *p=(Hopper){.active=true,.prev=s,.now=s,.attacks=e->attacks,.release=-1};
        return;
    }
    p->prev=a;
    // Keep angle precision after long patrols. Move both ends of an
    // interpolation through the seam together.
    a.heading=p->prev.heading=remainderf(a.heading,2*PI);
    a.planted=p->prev.planted=remainderf(a.planted,2*PI);
    float turn=remainderf(s.heading-a.heading,2*PI);
    s.heading=a.heading+clamp(turn,-.184f,.184f);
    s.bend=a.bend*.76f+.24f*clamp(turn,-.7f,.7f);
    s.stun=a.stun+clamp((e->stun ? 1.f : 0.f)-a.stun,-.114f,.26f);
    // Draw and alignment have different envelopes. Reusing the decaying
    // windup for both would inhale a second time on the firing tick.
    s.draw=fmaxf(a.draw-.112f,s.draw);
    s.ready=fmaxf(a.ready-.108f,s.ready);
    s.wind=fmaxf(a.wind-.14f,s.wind);
    if (e->wind || e->fading) p->release=-1;
    else if (p->attacks!=e->attacks && (!cap || puff(g,id))) p->release=0;
    else if (p->release>=0 && ++p->release>=17) p->release=-1;
    p->attacks=e->attacks;
    if (cap && p->release==0) s.ready=1;
    if (p->release>=0)
        s.kick=ease(0,4,p->release)*(1-ease(4,17,p->release));

    float drift=dist(s.at.x-a.pad.x,s.at.z-a.pad.z);
    float travel=dist(dx,dz);
    float spring=cap ? .095f : .081f;
    s.pad=a.pad;
    s.planted=a.planted;
    float pivot=remainderf(s.heading-a.planted,2*PI);
    // The foot stops first. Travel through the spring above it for
    // several steps before straightening the shaft or the soft hem.
    float load=p->compression;
    if (a.load>=p->compression) p->compression=load=0;
    if (!p->age && ((drift>spring && travel>.0004f) || (!cap && fabsf(pivot)>.45f))) {
        p->age=1;
        p->launch=a.pad;
        float effort=ease(.002f,cap ? .0333f : .0433f,travel);
        p->peak=(cap ? .054f : .081f)+(cap ? .111f : .158f)*effort;
        p->duration=(cap ? 14 : 11)+(int)(effort*5);
    } else if (p->age) {
        p->age++;
    } else if (travel>.0004f) {
        load=fmaxf(load,.54f*ease(0,spring,drift));
    }
    if (p->age) {
        float u=p->age/(float)p->duration;
        float rise=ease(0,.31f,u),land=ease(.58f,1,u);
        // Peel away from the last fixed spot, pass under the body and
        // reach ahead by two steps. Keep this landing through the turn.
        s.planted+=clamp(pivot,-.233f,.233f);
        float reach=land*fminf(2,.083f/fmaxf(.001f,travel));
        s.pad.x=p->launch.x+rise*(s.at.x-p->launch.x+reach*dx);
        s.pad.z=p->launch.z+rise*(s.at.z-p->launch.z+reach*dz);
        s.lift=4*p->peak*u*(1-u);
        s.swing=sinf(2*PI*u);
        if (p->age==p->duration) {
            p->compression=p->peak/(cap ? .165f : .239f);
            p->age=0;
        }
    }
    s.load=a.load+clamp(load-a.load,-.163f,.206f);
    p->now=s;
}

// A hit can split the Big Dim on the next step. Its old flash
// still matters to target selection but the white silhouette
// mustn't follow it to its hiding place.
static void onSplit(const Game *g,bool linked) {
    const Enemy *e=g->enemy+BIG_DIM_FOE;
    bool fresh=!linked || unlitClock.split!=e->toy;
    if (fresh) {
        unlitClock.gather=e->toy && e->wait &&
            (g->enemy[SHADE_FOES].wait==e->wait || g->enemy[SHADE_FOES+1].wait==e->wait);
        // A second arrow can arrive as they move. Hide only the
        // previous impact. With no prior pose (e.g. after restoring
        // Metal), the 9-tick hit and 96-tick pause counters have
        // already spent two and one ticks respectively at the split.
        bool carried=linked ? e->hp==unlitClock.hp && e->flash+1==unlitClock.flash :
                              e->flash==e->wait-(96-9+1);
        unlitClock.oldHit=unlitClock.gather && e->flash && carried && !e->stun;
    } else if (e->hp!=unlitClock.hp || !e->flash || e->stun || e->flash>unlitClock.flash) {
        unlitClock.oldHit=false;
    }
    if (e->hp<=0 || e->state!=RECOVER || e->wind || e->wave) unlitClock.gather=false;
    unlitClock.split=e->toy;
    unlitClock.hp=e->hp;
    unlitClock.flash=e->flash;

    // During the shared pause the real one used to keep its
    // previous bearing and sometimes the end of a swipe. Have
    // all three watch the traveler. Keep a dissolving copy looking
    // the same way even after a reset. Blend into the first step.
    for (int i=0;i<3;i++) {
        const Enemy *actor=e+i;
        Gaze *p=unlitClock.gaze+i;
        bool watching=(unlitClock.gather && actor->hp>0) || (i && actor->fading);
        bool turn=watching && !actor->wind && !actor->speed;
        float yaw=actor->yaw;
        if (turn) {
            float dx=g->p.x-actor->x,dz=g->p.z-actor->z;
            yaw=dx*dx+dz*dz>.01f ? atan2f(dx,dz) : PI;
        }
        *p=(Gaze){fresh ? yaw : p->now,yaw,turn,!fresh && p->watching};
    }
}

static Enemy dimPose(const Game *g,int id,const Enemy *e) {
    Enemy out=*e;
    if (!g || !unlitClock.active || g->slot!=unlitClock.slot ||
        g->poseTime!=unlitClock.tick || g->p.area!=UNLIT_ROOMS) return out;
    if (id==BIG_DIM_FOE && unlitClock.gather && unlitClock.oldHit) out.flash=0;
    const Gaze *p=unlitClock.gaze+(id-BIG_DIM_FOE);
    if (p->watching) out.state=CHASE;
    if (p->watching || p->last) out.yaw=p->now+appleDisplay.poseBack*remainderf(p->prev-p->now,2*PI);
    return out;
}

void dfUnlitAdvance(const Game *g) {
    if (!g || g->page<PLAY || g->p.area!=UNLIT_ROOMS) {
        unlitClock.active=false;
        return;
    }
    bool same=unlitClock.active && unlitClock.slot==g->slot;
    if (same && unlitClock.tick==g->poseTime) return;
    bool linked=same && unlitClock.tick+1==g->poseTime;
    unlitClock.tick=g->poseTime;
    unlitClock.slot=g->slot;
    unlitClock.active=true;
    onSplit(g,linked);
    for (int id=DEEP_FOES;id<DEEP_END;id++) {
        if (encounters[id].kind==BIG_DIM) continue;
        Hopper *p=&unlitClock.actors[id-DEEP_FOES];
        if (linked && p->active && g->page!=PLAY) p->prev=p->now;
        else advance(p,g,id,linked);
    }
}

static Hop sample(const Game *g,int id,const Enemy *e) {
    if (!g || !unlitClock.active || g->p.area!=UNLIT_ROOMS ||
        g->poseTime!=unlitClock.tick || g->slot!=unlitClock.slot) return rest(e);
    const Hopper *p=&unlitClock.actors[id-DEEP_FOES];
    if (!p->active) return rest(e);
    float back=appleDisplay.poseBack;
    Hop s=p->now;
#define FROM(field) s.field+=(p->prev.field-s.field)*back
    FROM(draw); FROM(ready);
    FROM(at.x); FROM(at.z); FROM(pad.x); FROM(pad.z); FROM(lift); FROM(load);
    FROM(heading); FROM(planted); FROM(swing); FROM(bend); FROM(wind); FROM(kick); FROM(stun); FROM(fall);
#undef FROM
    return s;
}

static float rollOver(float fall) {
    return ease(.018f,.466f,fall)-.083f*ease(.466f,.553f,fall)*(1-ease(.553f,.67f,fall));
}

static float opacity(bool cap,float fall) {
    return 1-(cap ? ease(.54f,.94f,fall) : ease(.23f,.87f,fall));
}

void dfUnlitShadow(const Game *g,int id,float *x,float *z,float *size,int *alpha) {
    Hop s=sample(g,id,g->enemy+id);
    bool cap=encounters[id].kind==SNUFFER;
    *x+=s.pad.x-s.at.x;
    *z+=s.pad.z-s.at.z;
    *size=(cap ? .405f : .621f)+.62f*s.lift;
    float density=1-2*s.lift;
    if (cap && s.fall>0) {
        float side=sinf(1.247f*rollOver(s.fall));
        *x+=.694f*side*cosf(s.heading);
        *z-=.694f*side*sinf(s.heading);
        *size+=.594f*side;
    } else if (!cap) {
        density*=1-ease(.01f,.55f,s.fall);
    }
    *alpha=(int)(180*density*opacity(cap,s.fall));
}

static void dye(Rig *rig,const Enemy *e,bool lit) {
    static const Color day[UDyes]={
        0x261b46,0x473370,0x7258a9,0x8d71c0,0xad93de,0xe3b6e3,0xffe2ab,
        0x261d43,0x75cbde,0xdcfcff,0xffffff,0x4d486a,0xb3b0c7,0x8d90b2,
        0x835237,0xcc8950,0xffcf7a,0xffe5ad
    };
    static const Color dusk[UDyes]={
        0x0f0c20,0x1b1434,0x281e48,0x37285c,0x45316d,0x70467d,0xb4806e,
        0x171630,0x8fc9ed,0xd4faff,0xffffff,0x211f39,0x494a6b,0x383752,
        0x45304a,0x885b52,0xc38b5f,0x736278
    };
    static const uint8_t finish[MAX_PAINTS]={
        [UDusk]=DFCaseVelvet,[UHaze]=DFCaseVelvet,[UPlum]=DFCaseVelvet,
        [UBlue]=DFJewel,[UIce]=DFJewel,[USteel]=DFSteel,[UTin]=DFSteel,
        [UBlueTin]=DFSteel,[UBronze]=DFBrass,[UCopper]=DFBrass,[UGold]=DFBrass
    };
    paintRig(rig,lit ? day : dusk,UDyes);
    if (e->wind) {
        pigment(rig,UBlue,0xff9e47);
        pigment(rig,UIce,0xffed98);
    }
    if (e->flash) {
        for (int i=0;i<UDyes;i++)
            if (i!=UPupil && i!=UNight) pigment(rig,i,0xfff3f0);
    }
    rig->finish=finish;
}

static void blink(Joint *p,float t,float y,float strain) {
    float beat=remainderf(t,3.42f);
    float closing=.92f*(1-ease(.012f,.113f,fabsf(beat)));
    Joint lid=p[UBody];
    V center={0,y,0},at=transform(&lid,center);
    lid.y=scaleV(lid.y,1-fmaxf(.36f*strain,closing));
    lid.pos=addV(at,scaleV(vector(&lid,center),-1));
    p[UEye0]=p[UEye1]=lid;
}

static V plant(V o,Hop s) {
    return (V){o.x+s.pad.x-s.at.x,o.y+s.lift,o.z+s.pad.z-s.at.z};
}

static void dimling(Joint *p,V ground,Hop s,float t) {
    Joint axis;
    ground.y+=s.lift;
    float raise=s.lift/.239f;
    float height=1-.26f*s.wind-.168f*s.load+.126f*raise+.022f*sinf(t*3.15f);
    rootJoint(&axis,ground,s.heading,1);
    axis.pos=add(axis.pos,axis.z,.305f*s.kick-.075f*s.wind);
    axis.y=scaleV(axis.y,height);
    float girth=1+.375f*(1-height);
    axis.x=scaleV(axis.x,girth);
    axis.z=scaleV(axis.z,girth);
    float wobble=.037f*sinf(t*2.31f)+.046f*s.swing;
    rotateJoint(p+UBody,&axis,(V){0,.32f,0},.144f*s.swing-.116f*s.wind+.22f*s.kick,
                .068f*sinf(t*1.86f),wobble-.102f*s.bend+.133f*s.stun*sinf(32*t));
    blink(p,t,.521f,s.wind);
    for (int i=0;i<2;i++) {
        float k=i ? 1 : -1;
        rotateJoint(p+UEar0+i,p+UBody,(V){k*.24f,.751f,-.06f},
                    -.208f*s.swing+.081f*sinf(t*3.49f+k)-.26f*s.kick,0,
                    k*(.074f*sinf(4.32f*t+1.7f*k)-.49f*s.wind-.16f*s.load));
        // Keep the soles flat. The body can still look around above them.
        V base={ground.x+s.pad.x-s.at.x,ground.y,ground.z+s.pad.z-s.at.z};
        rootJoint(p+UPaw0+i,base,s.planted,1);
    }
    rotateJoint(p+UTuft,p+UBody,(V){0,.824f,0},-.246f*s.swing,0,.188f*sinf(t*4));
    rotateJoint(p+UCurl,p+UBody,(V){0,.266f,-.37f},
                .182f*sinf(t*3.2f)-.194f*s.swing+.18f*s.wind,
                .355f*sinf(t*3.1f)+.629f*s.bend,.186f*sinf(t*2.2f));
}

static void snuffer(Joint *p,V ground,Hop s,float t) {
    V base=plant(ground,s);
    rootJoint(p+UPaw0,base,s.planted,1);
    Joint axis;
    // Lean away as the air gathers, then return the nozzle to the
    // missile line at release. The handle pivots at both ferrules.
    float gather=s.draw;
    float idle=(1-s.ready)*(1-ease(0,.42f,s.fall));
    float tilt=.045f*sinf(t*2.33f)*idle-.32f*gather+.212f*s.kick+.107f*s.swing;
    float roll=(.064f*sinf(t*2.71f)-.17f*s.bend)*idle+.15f*s.stun*sinf(26*t);
    ground.y+=s.lift-.119f*s.load+.018f*idle*sinf(t*3.3f)-.05f*s.kick;
    rootJoint(&axis,ground,s.heading,1);
    rotateJoint(p+UBody,&axis,(V){0,.99f,0},tilt,0,roll);
    p[UBody].pos=add(p[UBody].pos,axis.z,-.411f*s.ready+.073f*s.kick);
    blink(p,t,1.401f,s.wind);
    Joint *shaft=p+UHandle;
    *shaft=axis;
    V top=transform(p+UBody,(V){0,.868f,0});
    V foot=transform(p+UPaw0,(V){0,.12f,0});
    shaft->y=scaleV(addV(top,scaleV(foot,-1)),1.f/(.868f-.12f));
    shaft->pos=add(foot,shaft->y,-.12f);
    for (int i=0;i<2;i++) {
        float k=i ? 1 : -1;
        float tuck=ease(.083f,.416f,s.fall);
        float swing=k*(.165f*sinf(3.57f*t+k)+.992f*s.wind-.28f*s.kick);
        rotateJoint(p+UArm0+i,p+UBody,(V){.35f*k,1.023f,0},.172f*s.swing,
                    -.246f*s.wind*k,swing+(i ? 1.77f-swing : .47f-swing)*tuck);
    }
    // The two soft drops on the landing edge bend under the rim.
    float press=ease(.28f,.46f,s.fall);
    rotateJoint(p+UWaxEdge,p+UBody,(V){.432f,.856f,0},0,0,-.58f*press);
    p[UWaxEdge].pos=add(p[UWaxEdge].pos,p[UBody].x,-.033f*press);
    rotateJoint(p+ULoop,p+UBody,(V){0,1.697f,0},
                -.23f*s.swing+.116f*sinf(t*3.86f)-.418f*s.kick,0,-.39f*roll);
}

// The heel and the rolled brass rim support the fallen cap. The
// handle can be leaning when struck, so solve from the two centers.
static V tipOver(V v,V side,float c,float s) {
    float x=v.x*side.x+v.z*side.z;
    float across=(c-1)*x+s*v.y;
    return (V){v.x+side.x*across,c*v.y-s*x,v.z+side.z*across};
}

static void topple(Joint *pose,V ground,Hop h,const Model *const *kit,int parts) {
    float roll=rollOver(h.fall);
    if (roll<=0) return;
    V side={cosf(h.heading),0,-sinf(h.heading)};
    V heel=transform(pose+UPaw0,(V){0,.032f,.038f});
    V rim=transform(pose+UBody,(V){0,.865f,0});
    V span=addV(rim,scaleV(heel,-1));
    // The 16-sided rim faces with the body. The 12-sided heel can
    // still point along the previous stride when the cap is turned.
    float sector=fabsf(remainderf(h.heading-h.planted,PI/6));
    float width=.203f*cosf(PI/12-sector);
    float turn=roll*atan2f(span.y,.478f-width+span.x*side.x+span.z*side.z);
    float c=cosf(turn),s=sinf(turn);
    for (int i=0;i<=ULoop;i++) {
        Joint *p=pose+i;
        V delta=addV(p->pos,scaleV(ground,-1));
        p->pos=addV(ground,tipOver(delta,side,c,s));
        p->x=tipOver(p->x,side,c,s);
        p->y=tipOver(p->y,side,c,s);
        p->z=tipOver(p->z,side,c,s);
    }
    float low=HUGE_VALF;
    for (int k=0;k<parts;k++) {
        const Model *m=kit[k];
        for (int i=0;i<m->count;i++) {
            const JointPoint *v=m->points+i;
            const Joint *j=pose+v->joint;
            float y=j->pos.y+(j->x.y*v->x+j->y.y*v->y+j->z.y*v->z)/1024;
            low=fminf(low,y);
        }
    }
    float lift=h.lift*(1-ease(0,.22f,h.fall));
    float dy=ground.y+lift-low;
    for (int i=0;i<=ULoop;i++) pose[i].pos.y+=dy;
}

// A bit of shadow gets lighter and drifts up instead of falling over.
static void drift(Joint *pose,V ground,float fall) {
    float u=ease(0,.92f,fall);
    for (int i=0;i<=UPaw1;i++) {
        Joint *p=pose+i;
        float size=1-.58f*u;
        p->pos=add(ground,addV(p->pos,scaleV(ground,-1)),size);
        p->pos.y+=1.36f*u;
        p->x=scaleV(p->x,size);
        p->y=scaleV(p->y,size);
        p->z=scaleV(p->z,size);
    }
}

// Four thin curls draw toward the bell while it inhales. They belong
// to the warning, so an interruption removes them with the windup.
static void inhale(const Joint *bell,float t) {
    int first=nv;
    for (int i=0;i<4;i++) {
        float turn=i*2.4f;
        float u=1-fmodf(t*1.63f+i*.25f,1);
        float r=1.12f*u;
        V a={.64f*r*sinf(turn+u),MISSILE_HEIGHT+.51f*r*cosf(turn+u),.429f+r};
        V b={.5f*r*sinf(turn+.85f*u),MISSILE_HEIGHT+.4f*r*cosf(turn+.85f*u),.429f+.78f*r};
        limb(transform(bell,a),transform(bell,b),.008f,.026f,4,0xb7a8e8);
    }
    aglow(first);
}

#ifdef DF_REPLAY_AUDIT
// Observe the submitted joints after the correction. Include all wax,
// arms and decorative parts in the floor test, not just the two pivots.
static void contactTrace(DFUnlitTrace *tr,const Rig *r,const Model *const *kit,int count,float floor) {
    tr->low=tr->heel=tr->rim=HUGE_VALF;
    for (int k=0;k<count;k++) {
        const Model *m=kit[k];
        for (int i=0;i<m->count;i++) {
            const JointPoint *v=m->points+i;
            V q=transform(r->pose+v->joint,scaleV((V){v->x,v->y,v->z},1.f/1024));
            float dy=q.y-floor;
            tr->low=fminf(tr->low,dy);
            if (v->joint==UPaw0) tr->heel=fminf(tr->heel,dy);
            if (v->joint==UBody && v->y<=960) tr->rim=fminf(tr->rim,dy);
        }
    }
}
#endif

bool dfUnlitDraw(const Game *g,int id,const Enemy *e,int kind,V ground,float t,bool lit) {
    if (kind==BIG_DIM && g && id>=BIG_DIM_FOE && id<CURIOUS_FOES) {
        Enemy look=dimPose(g,id,e);
        int start=nv;
        dimBody(&look,kind,ground,t,lit);
#ifdef DF_REPLAY_AUDIT
        dfDimTrace[id-BIG_DIM_FOE]=(DFDimTrace){
            .faces=(nv-start)/3,.state=look.state,.flash=look.flash,.heading=look.yaw,
            .lit=lit,.gather=unlitClock.gather
        };
#endif
        (void)start;
        return true;
    }
    if (kind!=DIMLING && kind!=SNUFFER) return false;
    bool cap=kind==SNUFFER;
    Hop s=sample(g,id,e);
    int coverage=(int)(16*opacity(cap,s.fall)+.5f);
    if (coverage<=0) return true;
    Rig r={0};
    dye(&r,e,lit);
    if (cap) snuffer(r.pose,ground,s,t+id*1.479f);
    else dimling(r.pose,ground,s,t+id*1.479f);
    float height=cap ? 1.91f : 1.06f;
    // Use the traveler's view of the encounter, independent of the
    // cap drawing back or either body moving through the top of a hop.
    V center={ground.x,ground.y+height*.5f,ground.z};
    float pixels=dfFigureAtRange(center,height);
    // The rim and foot become contact geometry in a fall. Never
    // swap them out in the middle of a roll.
    bool small=pixels<(cap ? 92 : 64) && !(cap && e->fading);
    const Model *kit[]={small ? &dfExtinguisherSmall : &dfExtinguisher,
                        small ? &dfPufferSmall : &dfPuffer,&dfPatches};
    const Model *shadow[]={small ? &dfDimlingSmall : &dfDimling,&dfDimStars};
    bool fine=!small && appleDisplay.quality>=2;
    int parts=cap ? 2+fine : 1+(fine && lit);
    if (s.fall>0) {
        if (cap) topple(r.pose,ground,s,kit,parts);
        else drift(r.pose,ground,s.fall);
    }
    int faces=dfPatrolSubmit(&r,cap ? kit : shadow,parts,
                             ground,height*.61f,pixels>330 ? dfFigurePixels(center,height*.84f,height)*.69f : 0,
                             coverage,DFCarved);
    if (!faces) return false;
    if (cap && e->wind && !e->fading) inhale(r.pose+UBody,t);
#ifdef DF_REPLAY_AUDIT
    if (g) {
        // The center of each flat bottom ring, after its bone transform.
        V hinge=transform(r.pose+UBody,(V){0,.868f,0});
        V foot=transform(r.pose+UPaw0,cap ? (V){0,0,.038f} : (V){-.181f,0,.32f});
        V other=cap ? foot : transform(r.pose+UPaw1,(V){.181f,0,.32f});
        V seam=transform(r.pose+UHandle,(V){0,.868f,0});
        V gap=addV(hinge,scaleV(seam,-1));
        dfUnlitTrace[id-DEEP_FOES]=(DFUnlitTrace){
            .foot=foot,.other=other,.hinge=hinge,
            .gap=cap ? sqrtf(gap.x*gap.x+gap.y*gap.y+gap.z*gap.z) : 0,
            .tip=transform(r.pose+UBody,cap ? (V){0,MISSILE_HEIGHT,.411f} : (V){0,.382f,.449f}),
            .lift=s.lift,.heading=s.heading,.wind=s.wind,.release=s.kick,
            .tick=g->poseTime,.faces=faces};
        if (cap && e->fading)
            contactTrace(&dfUnlitTrace[id-DEEP_FOES],&r,kit,parts,ground.y);
    }
#endif
    return true;
}
