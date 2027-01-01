#include "DFWolves.h"
#include "DFHounds.h"
#include "DFMarch.h"
#include "DFFigures.h"
#include "DFMaterials.h"
#include "pelt.h"

enum {
    WCoat,WSlate,WFlank,WBib,WInk,WBlack,WWhisker,WNose,WEar,WIvory,WAmber,WHoney,WSpark,
    WRose,WFang,WHackle,WBrindle,WDyes
};
_Static_assert(WPad3<MAX_JOINTS && WDyes<=MAX_PAINTS,"wolf joints and paints");
#include "DFWolves.inc"

enum { Mother=0,Kevin=5,Pack=6,Wolves=Pack+CRYPT_FOES-ASH_WOLVES,
       StoneDog=Wolves,SpringDog,Canines };
#ifdef DF_MEASURE_JOURNEY
DFWolfFrame dfWolfFrame;
_Static_assert(Wolves<32,"one bit per wolf");
#endif
#ifdef DF_REPLAY_AUDIT
DFWolfTrace dfWolfTrace[DFWolfSlots];
_Static_assert((int)Canines==(int)DFWolfSlots,"wolf observations");
#endif

// Sleeping by the path, getting scratched, the trot to the lamp and
// all attacks still belong to the game. Their poses advance even while
// looking the other way or running at half the simulation rate.
typedef struct {
    DFPaws gait;
    Mood prev,now;
    float size,out;
    bool present;
} Wolf;
static struct {
    int area,slot,tick;
    bool active;
    Wolf actor[Canines];
} pack;

static float mix(float a,float b,float t) { return a+(b-a)*t; }
static float ease(float a,float b,float x) {
    float t=clamp((x-a)/(b-a),0,1);
    return t*t*(3-2*t);
}
static float approach(float a,float b,float step) { return a+clamp(b-a,-step,step); }

static void advanceWolf(Wolf *w,int id,Point at,float yaw,float size,Mood m,bool linked) {
    if (linked && id<Wolves) {
        Mood a=w->now;
        m.joy=approach(a.joy,m.joy,.035f);
        m.lie=approach(a.lie,m.lie,.046f);
        m.sit=approach(a.sit,m.sit,.051f);
        m.awake=approach(a.awake,m.awake,.052f);
        m.look=approach(a.look,m.look,.048f);
        m.hurt=approach(a.hurt,m.hurt,.156f);
        m.retreat=approach(a.retreat,m.retreat,.112f);
        m.wind=fmaxf(a.wind-.094f,m.wind);
        m.leap=fmaxf(a.leap-.109f,m.leap);
    }
    if (linked) {
        // Notice can turn a patrolling sentry around in one simulation
        // tick. Place its feet through the turn before the chase.
        float angle=w->gait.now.yaw, limit=id==StoneDog ? .166f : .213f;
        yaw=angle+clamp(remainderf(yaw-angle,2*PI),-limit,limit);
    }
    w->present=true;
    w->prev=linked ? w->now : m;
    w->now=m;
    w->size=size;
    float seed=fmodf(.157f+id*.387f,1);
    if (linked && id==SpringDog && m.spring>=.999f) {
        // All four paws leave the floor. Carry their new landing sites
        // with the moving spring, preserving the previous display sample.
        DFStride before=w->gait.now;
        dfPadStep(&w->gait,at,yaw,size,0,0,0,before.phase,false);
        w->gait.prev=before;
    } else dfPadStep(&w->gait,at,yaw,size,m.sit,m.lie,m.leap,seed,linked);
}

static void family(Wolf *w,const Game *g,int i,bool linked) {
    const Save *p=&g->p;
    if (i==Mother) {
        const Dumpling *d=&g->dumpling;
        Mood m={.lie=1};
        float yaw=roadsLit(p) ? PI : -2.25f;
        if (d->here) {
            m=(Mood){.lie=d->lie,.sit=d->sit,.look=d->look,.awake=d->awake,.joy=d->joy/300.f};
            yaw=d->yaw;
        }
        advanceWolf(w,i,dumplingAt(g),yaw,1.12f,m,linked);
        return;
    }
    float size=pupSize(pupStage(p));
    if (i==Kevin) {
        const Labor *l=&g->labor;
        // He turns back to check on the traveler. Let him finish
        // circling before folding his hind legs. Pace is zero for
        // the first tick after loading, even mid-escort.
        bool settled=linked && w->gait.now.drive<.14f &&
                     fabsf(remainderf(l->yaw-w->gait.now.yaw,2*PI))<.02f;
        Mood m={.awake=1,.sit=l->pace<.05f && settled,.joy=1};
        advanceWolf(w,i,l->goose,l->yaw,size,m,linked);
        return;
    }
    // Two pups chase each other, one watches the road, one is asleep.
    // Sample their little circles here so a missed draw can never turn
    // a corner into a teleport. The game still owns when they grow.
    static const Point bed[]={{-1.25f,-.35f},{1.3f,-.2f},{-.95f,-1.25f},{1.1f,-1.1f}};
    int k=i-1;
    float room=size/.4f;
    Point at={dumplingDen.x+bed[k].x*room,dumplingDen.z+bed[k].z*room};
    float yaw=PI+.7f*(k-1.5f);
    float gap=dist(p->x-at.x,p->z-at.z),side=atan2f(p->x-at.x,p->z-at.z);
    Mood m={.awake=1};
    float t=g->poseTime*DT;
    if (k<2) {
        float a=t*1.15f+k*2.2f;
        bool play=gap>1.9f;
        w->out=linked ? approach(w->out,play,.03f) : play;
        float r=w->out*.42f*room;
        at.x+=r*sinf(a);
        at.z+=r*cosf(a);
        yaw=play ? a+PI*.5f : side;
        m.sit=!play;
        m.joy=1;
    } else if (k==2) {
        m.sit=1;
        m.look=gap<7 ? clamp(remainderf(side-yaw,2*PI),-.85f,.85f) : .4f*sinf(t*.7f);
        m.joy=gap<4;
    } else {
        yaw=2.2f;
        m=(Mood){.lie=1};
    }
    advanceWolf(w,i,at,remainderf(yaw,2*PI),size,m,linked);
}

static void ash(Wolf *w,int id,const Enemy *e,bool linked) {
    float length=e->windLength ? e->windLength : species[HOUND].windup;
    float wind=e->wind ? ease(0,.58f,1-e->wind/length) : 0;
    float leap=e->wind ? 1-ease(0,7,e->wind) : ease(0,HOUND_LANDING,e->pounce);
    if (e->fading) wind=leap=0;
    Mood m={.awake=1,.wind=wind*(1-leap),.leap=leap,
            .hurt=e->stun || e->flash,.retreat=!!e->fading};
    advanceWolf(w,id,(Point){e->x,e->z},e->yaw,1,m,linked);
}

// Kevin is the second pup running around the den. Potato, who
// sleeps through the adventure, stays curled up in the fourth bed.
bool dfCubAtHome(const Game *g,int cub) {
    return cub!=2 || heldJob(&g->p,ESCORT)!=KEVIN_HOME;
}

static void guardian(Wolf *w,int i,const Game *g,const Enemy *e,bool linked) {
    Mood m=dfHoundMood(g,e,w->now,linked);
    Point at={e->x-m.offset*sinf(e->yaw),e->z-m.offset*cosf(e->yaw)};
    if (e->fading) {
        float u=clamp((STILL_TICKS-e->fading)/14.f,0,1);
        at.x+=e->recoil.x*u*(2-u);
        at.z+=e->recoil.z*u*(2-u);
    }
    advanceWolf(w,i,at,e->yaw,1,m,linked);
}

void dfWolvesAdvance(const Game *g) {
    if (!g || g->page<PLAY || (g->p.area!=FIELD && g->p.area!=BELLBOUGH && g->p.area!=TRAINING)) {
        pack.active=false;
        return;
    }
    bool same=pack.active && pack.slot==g->slot && pack.area==g->p.area;
    if (same && pack.tick==g->poseTime) return;
    bool next=same && pack.tick+1==g->poseTime;
    pack.active=true;
    pack.slot=g->slot;
    pack.area=g->p.area;
    pack.tick=g->poseTime;
    for (int i=0;i<Canines;i++) {
        Wolf *w=pack.actor+i;
        bool linked=next && w->present;
        w->present=false;
        if (i>=Wolves) {
            int key=i==StoneDog ? ROAD_HOUND : BOLT;
            const Enemy *e=g->enemy+key;
            if (encounters[key].area==g->p.area && (e->hp>0 || e->fading))
                guardian(w,i,g,e,linked);
        } else if (i<Pack) {
            if (i==Kevin ? (g->labor.goosing==KEVIN_HOME && heldJob(&g->p,ESCORT)==KEVIN_HOME) :
                g->p.area==BELLBOUGH && (!i || (roadsLit(&g->p) && dfCubAtHome(g,i))))
                family(w,g,i,linked);
        } else {
            int key=ASH_WOLVES+i-Pack;
            const Enemy *e=g->enemy+key;
            if (encounters[key].area==g->p.area && (e->hp>0 || e->fading)) ash(w,i,e,linked);
        }
    }
}

static Mood wish(const Wolf *w,float back) {
    Mood m=w->now;
#define SAMPLE(field) m.field=mix(w->now.field,w->prev.field,back)
    SAMPLE(lie); SAMPLE(sit); SAMPLE(look); SAMPLE(awake); SAMPLE(joy);
    SAMPLE(wind); SAMPLE(leap); SAMPLE(hurt); SAMPLE(retreat);
    SAMPLE(spring); SAMPLE(fold); SAMPLE(impact); SAMPLE(shut);
    SAMPLE(near); SAMPLE(brace); SAMPLE(offset);
    m.key+=back*remainderf(w->prev.key-m.key,2*PI);
#undef SAMPLE
    m.lie=ease(0,1,m.lie);
    m.sit=ease(0,1,m.sit)*(1-m.lie);
    return m;
}

static void coat(Rig *r,int i,const Enemy *e) {
    static const Color fur[][4]={
        {0x918cad,0x5e597d,0xbab3ca,0xede2da},
        {0xb88f74,0x775144,0xd1af92,0xf6e7cd},
        {0x9c97b4,0x68648c,0xcfc6da,0xf5e7de},
        {0x99929a,0x554f64,0xc4b6ad,0xf4e3c9},
        {0x837f90,0x4e4a5c,0xb7b0b6,0xeadecd}
    };
    int which=e ? 3+i%2 : i==Kevin ? 1 : i ? 1+i%2 : 0;
    Color inks[]={0,0,0,0,0x211c34,0x0f1021,0x816876,0x59526d,0xca868a,0xffefdf,
                  0xffae43,0xffe580,0xffffee,0xd0717d,0xfff7da,0,0};
    _Static_assert(COUNT(inks)==WDyes,"coat swatches");
    for (int j=0;j<4;j++) inks[j]=fur[which][j];
    inks[WHackle]=inks[WSlate];
    inks[WBrindle]=inks[WFlank];
    if (e) {
        // Keep the existing amber warning on the silhouette. It can
        // be read over a shoulder or at night, even with the eyes shut.
        if (e->wind) {
            inks[WAmber]=0xff5126;
            inks[WHoney]=0xff9762;
            inks[WHackle]=inks[WBrindle]=0xf86b39;
        }
        if (e->stun) inks[WAmber]=0xfff2ae;
        if (e->flash) for (int j=0;j<WDyes;j++) inks[j]=shade(inks[j],1+.119f*e->flash);
    }
    static const uint8_t finish[MAX_PAINTS]={
        [WInk]=DFJewel,[WBlack]=DFJewel,[WAmber]=DFJewel,[WHoney]=DFJewel,[WSpark]=DFJewel
    };
#ifdef DF_REPLAY_AUDIT
    dfWolfTrace[i].crest=inks[WHackle];
#endif
    paintRig(r,inks,WDyes);
    r->finish=finish;
}

static Joint origin(const Joint *base,V v) {
    Joint j=*base;
    j.pos=transform(base,v);
    return j;
}
static void resize(Joint *j,float k) {
    j->x=scaleV(j->x,k);
    j->y=scaleV(j->y,k);
    j->z=scaleV(j->z,k);
}

// Flex the waist independently of the shoulder and pelvis. During a
// bound the shoulders absorb the landing before the haunches gather.
static void backbone(Joint *p,const AnimalPose *a) {
    DFStride w=a->step;
    Mood m=a->m;
    float phase=w.phase*(2*PI),beat=phase*2;
    float breath=mix(sinf(a->t*1.47f),sinf(a->t*2.68f),m.awake);
    float back=w.bound*sinf(phase-.51f);
    float forward=.524f*m.leap-.076f*m.wind;
    float up=mix(.027f*sinf(beat-.56f),.072f*cosf(beat+.26f),w.bound)*w.drive;
    float gait=.054f*w.drive*sinf(phase+.39f)*(1-w.bound);
    Joint line;
    rootJoint(&line,(V){0},0,1);
    float pitch=-atanf(a->grade.z)-.564f*m.sit+.111f*m.wind-.092f*m.leap;
    float roll=.76f*atanf(a->grade.x)+gait-.113f*w.lean+.03f*m.hurt;
    rotateJoint(&line,&line,(V){0,.84f,0},pitch,0,roll);
    line.pos.z+=forward-.16f*m.sit;
    line.pos.y+=.012f*breath+up-.24f*m.sit-.46f*m.lie-.134f*m.wind+
                (.156f+a->grade.z*.524f)*m.leap-.065f*m.hurt;
    rotateJoint(p+WHip,&line,(V){0,.84f,-.12f},.149f*back,.057f*gait+.144f*w.lean,-gait);
    rotateJoint(p+WWaist,&line,(V){0,.85f,0},.06f*back,0,0);
    rotateJoint(p+WChest,&line,(V){0,.84f,.112f},-.13f*back-.023f*m.lie,-.151f*w.lean,-.59f*gait);
    p[WChest].pos.y+=.007f*breath-.025f*m.wind;
    rotateJoint(p+WNeck,p+WChest,(V){0,1.028f,.38f},.064f*breath+.186f*m.wind+
                .264f*m.sit+.32f*m.lie*(1-m.awake),.38f*m.look,.04f*m.joy);
}

static void muzzle(Joint *p,const AnimalPose *a) {
    Mood m=a->m;
    DFStride w=a->step;
    float t=a->t;
    float doze=m.lie*(1-m.awake);
    float sniff=.5f+.5f*sinf(t*1.64f);
    float follow=.023f*sinf(t*2.14f)+.04f*sinf(4*PI*w.phase)*w.drive;
    float tilt=.103f*m.joy*sinf(t*2.67f)+.126f*doze-.145f*m.hurt;
    Joint skull=origin(p+WNeck,(V){0,1.247f,.732f});
    skull.pos.y+=.034f*m.sit-.321f*doze-.069f*m.wind+.095f*m.leap;
    float pitch=.263f*m.sit-.193f*m.wind+.097f*m.leap-.196f*m.joy+.079f*doze+
                .43f*atanf(a->grade.z)+follow+.049f*sniff-.102f*m.hurt;
    float gaze=m.look*(.694f-.41f*doze)-.193f*w.lean+.056f*sinf(1.63f*t)*(1-w.drive);
    rotateJoint(p+WSkull,&skull,(V){0},pitch,gaze,tilt);
    if (a->cub) resize(p+WSkull,1.24f);
    float mouth=.014f+.021f*sniff+.213f*m.joy*m.awake+.065f*w.drive+
                .36f*m.wind+.39f*m.leap+.128f*m.hurt;
    rotateJoint(p+WJaw,p+WSkull,(V){0,-.112f,.133f},mouth*(1-doze),0,0);
    if (doze>0) {
        V chin=transform(p+WJaw,(V){0,-.235f,.426f});
        V floor=transform(&a->root,chin);
        float ground=surface(a->g->p.area,floor.x,floor.z);
        float push=fmaxf(0,(ground-floor.y)/a->size+.068f);
        p[WSkull].pos.y+=push;
        p[WJaw].pos.y+=push;
    }
    float blink=1-ease(.026f,.114f,fabsf(remainderf(t+.24f,3.631f+.361f*sinf(a->id))));
    float threat=a->hunting ? 1-m.retreat : 0;
    for (int i=0;i<2;i++) {
        int s=i ? 1 : -1;
        Joint *eye=p+WEye0+i;
        *eye=p[WSkull];
        float sleepy=clamp(1-m.awake*(1+(i ? 1 : -1)*doze),0,1);
        float close=fmaxf(fmaxf(blink,sleepy),.63f*m.hurt);
        float open=1-.98f*close-.16f*threat*(1-close);
        eye->pos=add(eye->pos,eye->y,.048f*(1-open));
        eye->y=scaleV(eye->y,open);
        rotateJoint(p+WBrow0+i,p+WSkull,(V){s*.182f,.163f,.263f},
                    0,0,s*(.389f*threat-.11f*m.joy+.17f*m.wind-.16f*m.hurt));
        p[WBrow0+i].pos=add(p[WBrow0+i].pos,p[WSkull].y,-.045f*threat-.029f*close+.017f*m.joy);
        Joint ear=origin(p+WSkull,(V){s*.214f,.196f,-.059f});
        float twitch=ease(.872f,1,sinf(t*2.87f+s*1.93f+.56f*sinf(t)));
        float fold=.326f*doze+.169f*w.drive+.36f*m.wind+.26f*m.leap+.243f*m.hurt+.39f*m.retreat;
        rotateJoint(p+WEar0+i,&ear,(V){0},.074f-.84f*fold-.229f*twitch,
                    .179f*s+.191f*m.look+.18f*s*twitch,
                    -s*(.137f+fold+.161f*twitch+.15f*m.joy+.04f*sinf(4*PI*w.phase)*w.drive));
        if (a->cub) resize(p+WEar0+i,.929f);
    }
#ifdef DF_REPLAY_AUDIT
    dfWolfTrace[a->id].blink=blink;
#endif
}

static void brush(Joint *p,const AnimalPose *a) {
    static const V hinge[]={{0,.85f,-.554f},{0,.842f,-.825f},{0,.783f,-1.043f},{0,.739f,-1.301f}};
    DFStride w=a->step;
    Mood m=a->m;
    float sleep=m.lie*(1-m.awake);
    for (int i=0;i<4;i++) {
        float t=a->t-i*.057f;
        float beat=w.phase*(2*PI)-i*.332f;
        float wag=.14f*m.awake*sinf(2.76f*t)+.46f*m.joy*sinf(t*10.31f);
        float lift=.083f*sinf(2.59f*t)+.091f*sinf(beat)*w.drive;
        float bend=i ? (.123f+lift)*(.92f-.78f*m.lie)-.064f*m.retreat :
                     -.123f+.22f*m.wind+.251f*m.joy-.146f*m.retreat+.559f*m.sit+.07f*sleep+lift;
        float swing=i ? .62f*wag+.413f*m.lie+.304f*m.sit-.181f*w.lean :
                      wag+.408f*m.lie+.232f*m.sit-.384f*w.lean;
        Joint *j=p+WTail0+i;
        const Joint *parent=i ? j-1 : p+WHip;
        rotateJoint(j,parent,hinge[i],bend,swing,0);
        // When sitting on a bank, the long brush can curl uphill.
        // Lift each successive link to keep the pale tip above the dirt.
        V tip=i==3 ? (V){0,.688f,-1.617f} : hinge[i+1];
        V end=transform(&a->root,transform(j,tip));
        float floor=surface(a->g->p.area,end.x,end.z);
        float room=i==3 ? .089f : .17f;
        float lack=room-(end.y-floor)/a->size;
        if (lack>0)
            rotateJoint(j,parent,hinge[i],bend+fminf(.65f,lack*4.61f),swing,0);
    }
}

static void segment(Joint *j,V low,V high) {
    V y=add(high,low,-1);
    V axis=unit(y);
    V ref=fabsf(axis.x)<.92f ? (V){1,0,0} : (V){0,0,1};
    V x=unit(add(ref,axis,-dot3(ref,axis)));
    *j=(Joint){low,x,y,cross3(x,axis)};
}

// Sample the actual surface under each pad. The body follows the
// average grade but the feet can be on opposite sides of a crest.
typedef struct {
    V root,joint,ankle;
    float compression;
} Plant;

static Plant stepPose(Joint *p,const AnimalPose *a,int i) {
    bool fore=i<2;
    int s=i&1 ? 1 : -1;
    Mood m=a->m;
    DFPad f=a->step.pad[i];
    float x=(f.at.x-a->root.pos.x)/a->size,z=(f.at.z-a->root.pos.z)/a->size;
    float yaw=a->step.yaw,c=cosf(yaw),sn=sinf(yaw);
    V sole={x*c-z*sn,0,x*sn+z*c};
    float floor=surface(a->g->p.area,f.at.x,f.at.z);
    sole.y=(floor-a->root.pos.y)/a->size;
    // The leading forepaw leaves first. The other paw reaches after
    // it. Both hind feet drive against the ground until the final push.
    float release=fore ? (i ? .103f : .012f) : (i==2 ? .374f : .498f);
    float extend=clamp((m.leap-release)/(1-release),0,1);
    float lift=f.lift+(fore ? .303f : .145f)*extend;
    // Bolt's spring gathers both wrists under his chest. The leading
    // paw reaches before the second while the rear legs stream behind.
    float spring=m.spring;
    if (a->id==SpringDog) {
        // The front pair absorbs the hit before the back springs
        // touch down. Reverse that order as Bolt leaves the floor.
        static const float push[]={.012f,.128f,.381f,.59f};
        static const float land[]={.409f,.264f,.13f,.01f};
        spring=ease(m.impact>0 ? land[i] : push[i],1,spring);
    }
    float tuck=spring*m.fold;
    if (spring>0) {
        float lead=i&1 ? .029f : -.056f;
        lift+=spring*(fore ? .293f+lead : .238f)+tuck*(fore ? .29f : .21f);
        sole.z+=spring*(fore ? .36f+lead-.263f*m.near : -.35f)+tuck*(fore ? -.47f : .245f);
    }
    sole.y+=lift+.038f*fabsf(f.pitch);
    sole.z+=(fore ? (i ? .609f : .689f)-.197f*m.brace : .345f-.144f*m.brace)*extend;
    Joint paw;
    rootJoint(&paw,sole,remainderf(f.yaw-yaw,2*PI)+s*.061f,1);
    // Freeze the slope under the pad as well as its point of contact.
    // Reusing the grade below the moving torso twists toes on a crest.
    float heading=f.yaw+s*.061f;
    float step=(a->id>=Wolves ? .244f : .18f)*a->size,dx=step*sinf(heading),dz=step*cosf(heading);
    float ahead=surface(a->g->p.area,f.at.x+dx,f.at.z+dz)-floor;
    float side=surface(a->g->p.area,f.at.x+dz,f.at.z-dx)-floor;
    float bend=f.pitch-atanf(clamp(ahead/step,-.64f,.64f))-(fore ? .179f : -.241f)*extend;
    bend+=tuck*(fore ? .89f : .54f)+spring*(fore ? -.174f : .127f);
    rotateJoint(p+WPad0+i,&paw,(V){0},bend,0,atanf(clamp(side/step,-.52f,.52f)));
    if (a->cub) resize(p+WPad0+i,1.139f);
    if (a->id>=Wolves && lift>0) {
        // The longest claw arcs below the pad as the ankle curls.
        V tip=transform(&a->root,transform(p+WPad0+i,(V){0,.012f,.244f}));
        float gap=tip.y-surface(a->g->p.area,tip.x,tip.z);
        if (gap<.006f) p[WPad0+i].pos.y+=.006f-gap;
    }
    V ankle=transform(p+WPad0+i,(V){0,.088f,-.024f});
    float fold=clamp(lift*3.24f,0,1);
    Joint *shoulder=p+(fore ? WChest : WHip);
    V root=transform(shoulder,fore ? (V){s*.217f,.931f,.422f} : (V){s*.215f,.868f,-.437f});
    V joint=ankle;
    if (fore) {
        // The scapula slides with the leading paw. Roll the carpus
        // under the chest while keeping the wrist-to-pad length.
        V wrist={0,.157f-.051f*fold-.087f*m.lie,-.021f+.108f*fold-.133f*m.lie};
        joint=add(ankle,unit(wrist),.1584f);
        root.z+=clamp(.36f*(joint.z-root.z),-.121f,.121f);
        root.y+=.049f*fold;
    } else {
        root.z+=clamp(.215f*(ankle.z-root.z-.125f),-.097f,.097f);
        root.y+=.06f*fold+.042f*m.sit;
    }
#ifdef DF_REPLAY_AUDIT
    dfWolfTrace[a->id].lift[i]=lift;
#endif
    V line=add(joint,root,-1);
    float distance=sqrtf(dot3(line,line));
    float travel=distance-(fore ? .794f : 1.063f);
    return (Plant){root,joint,ankle,clamp(travel,0,.145f)};
}

static void limbPose(Joint *p,const AnimalPose *a,int i,Plant contact,float drop) {
    bool fore=i<2;
    int s=i&1 ? 1 : -1;
    V root=contact.root,ankle=contact.ankle,hock=contact.joint,knee;
    root.y-=drop;
    V line=add(hock,root,-1);
    float reach=sqrtf(dot3(line,line)),limit=fore ? .732f : 1.022f;
    if (reach>limit) {
        root=add(root,line,1-limit/reach);
        reach=limit;
    }
    float spread=s*(.028f+.121f*a->m.lie+.102f*a->m.sit);
    if (fore) {
        knee=dfBend(root,hock,(V){spread,-line.z,line.y},.355f,.393f);
    } else {
        // Three links, two hinges. First solve for the stifle using
        // the effective reach of the folded shin and metatarsal. Then
        // open the hock behind it. Placing the hock at a fixed offset
        // from the paw instead can trap the toes against the shin.
        const float thigh=.394f,shin=.407f,instep=.274f;
        float open=ease(.25f,1.06f,reach);
        float extent=mix(.347f,.666f,open);
        knee=dfBend(root,ankle,(V){spread,line.z,-line.y},thigh,extent);
        V calf=add(ankle,knee,-1);
        hock=dfBend(knee,ankle,(V){spread*.41f,-calf.z,calf.y},shin,instep);
    }
    segment(p+WUpper0+i,knee,root);
    segment(p+WLower0+i,hock,knee);
    segment(p+WCuff0+i,ankle,hock);
}

static void carryWeight(Joint *p,const AnimalPose *a) {
    // A long bound on a slope can leave a pad well below the body.
    // Let the chest and pelvis take the load before solving either
    // pair of legs. The middle of the spine bridges both movements.
    Plant contact[4];
    for (int i=0;i<4;i++) contact[i]=stepPose(p,a,i);
    float fore=fmaxf(contact[0].compression,contact[1].compression);
    float rear=fmaxf(contact[2].compression,contact[3].compression);
    float chest=.89f*fore+.11f*rear,hip=.89f*rear+.11f*fore;
    p[WHip].pos.y-=hip;
    p[WWaist].pos.y-=.5f*(chest+hip);
    p[WChest].pos.y-=chest;
    p[WNeck].pos.y-=chest;
    for (int i=0;i<4;i++) limbPose(p,a,i,contact[i],i<2 ? chest : hip);
}

static void poseInWorld(Joint *p,const Joint *root) {
    for (int i=0;i<=WPad3;i++) {
        Joint j=p[i];
        p[i]=(Joint){transform(root,j.pos),vector(root,j.x),vector(root,j.y),vector(root,j.z)};
    }
}

#ifdef DF_REPLAY_AUDIT
static void inspect(const AnimalPose *a,const Joint *p,const Enemy *e) {
    DFWolfTrace *r=dfWolfTrace+a->id;
    r->center=a->root.pos;
    r->neck=transform(p+WNeck,(V){0,1.17f,.623f});
    r->nose=transform(p+WSkull,(V){0,-.017f,.586f});
    r->chin=transform(p+WJaw,(V){0,-.18f,.479f});
    r->tail=transform(p+WTail3,(V){0,.688f,-1.617f});
    r->scale=a->size; r->yaw=a->step.yaw; r->phase=a->step.phase;
    r->drive=a->step.drive; r->trot=a->step.trot; r->bound=a->step.bound;
    r->lie=a->m.lie; r->sit=a->m.sit; r->joy=a->m.joy; r->awake=a->m.awake;
    r->leap=a->m.leap; r->wind=a->m.wind;
    if (e) {
        r->spring=a->m.spring; r->fold=a->m.fold; r->key=a->m.key;
        r->impact=a->m.impact; r->shut=a->m.shut;
        r->rush=e->drive; r->stun=e->stun;
        r->attacks=e->attacks; r->windup=e->wind; r->retreat=e->fading; r->pounce=e->pounce;
    }
    for (int i=0;i<2;i++) {
        float s=i ? 1 : -1;
        r->ears[i]=transform(p+WEar0+i,(V){s*.085f,.394f,-.061f});
        r->eyes[i]=transform(p+WEye0+i,(V){s*.174f,.113f,.291f});
    }
    if (a->id>=Wolves) {
        bool toy=a->id==SpringDog;
        r->nose=transform(p+WSkull,(V){0,-.049f,toy ? .555f : .651f});
        r->chin=transform(p+WJaw,(V){0,-.204f,toy ? .448f : .551f});
        r->tail=transform(p+WTail3,toy ? (V){0,1.235f,-1.761f} : (V){0,1.336f,-1.798f});
        for (int i=0;i<2;i++) {
            int s=i ? 1 : -1;
            r->eyes[i]=transform(p+WSkull,(V){s*(toy ? .193f : .17f),.093f,toy ? .311f : .297f});
            r->ears[i]=transform(p+WEar0+i,toy ? (V){.101f*s,.364f,-.082f} : (V){.081f*s,.424f,-.139f});
        }
    }
    for (int i=0;i<4;i++) {
        int s=i&1 ? 1 : -1;
        r->socket[i]=i<2 ? transform(p+WChest,(V){s*.217f,.931f,.422f}) :
                            transform(p+WHip,(V){s*.215f,.868f,-.437f});
        r->hip[i]=transform(p+WUpper0+i,(V){0,1,0});
        r->knee[i]=p[WUpper0+i].pos;
        r->hock[i]=p[WLower0+i].pos;
        r->ankle[i]=p[WCuff0+i].pos;
        r->paw[i]=p[WPad0+i].pos;
        r->toe[i]=transform(p+WPad0+i,a->id<Wolves ? (V){0,.029f,.181f} : (V){0,.012f,.244f});
    }
}
#endif

static bool available(const Game *g,const Wolf *w) {
    return pack.active && pack.tick==g->poseTime && pack.area==g->p.area &&
           pack.slot==g->slot && w->present;
}

void dfHoundShadow(const Game *g,int id,float *x,float *z,int *alpha) {
    const Wolf *w=pack.actor+(id==BOLT ? SpringDog : StoneDog);
    if (!available(g,w)) return;
    float back=appleDisplay.poseBack;
    const DFStride *b=&w->gait.now,*a=&w->gait.prev;
    *x=mix(b->center.x,a->center.x,back);
    *z=mix(b->center.z,a->center.z,back);
    float air=mix(w->now.spring,w->prev.spring,back);
    float leap=mix(w->now.leap,w->prev.leap,back);
    *alpha=(int)(*alpha*(1-.73f*air-.36f*leap)+.5f);
}

static bool draw(const Game *g,int i,const Enemy *e) {
    Wolf fresh={0};
    const Wolf *w=pack.actor+i;
    if (g->page==PLAYBILL && i==SpringDog) {
        // Keep the ticket's rotating pup independent from a retired act.
        Mood m={.awake=1,.key=remainderf(renderPose(g)*.031f,2*PI)};
        advanceWolf(&fresh,i,(Point){0},e->yaw,1,m,false);
        w=&fresh;
    } else if (!available(g,w)) {
        if (i>=Wolves) guardian(&fresh,i,g,e,false);
        else if (e) ash(&fresh,i,e,false);
        else family(&fresh,g,i,false);
        w=&fresh;
    }
    float back=appleDisplay.poseBack;
    DFStride stride=dfPadSample(&w->gait,back);
    Point v=stride.center;
    float size=w->size;
    V at={v.x,surface(g->p.area,v.x,v.z),v.z};
    V center=at;
    center.y+=.846f*size;
    float pixels=dfFigurePixels(center,1.932f*size,1.75f*size);
#define PAIR(name) {&dfWolf##name##Small,&dfWolf##name}
    static const DFCaninePart fur[DFCanineParts]={
        PAIR(Body),PAIR(Head),PAIR(Eyes),PAIR(Jaw),PAIR(Ears),PAIR(Brush),
        PAIR(Fore),PAIR(Rear),PAIR(Pads)
    };
#undef PAIR
    const DFCaninePart *pieces=i==StoneDog ? dfCarved : i==SpringDog ? dfClockDog : fur;
    int blocks[2]={0},faces[2]={0};
    for (int k=0;k<2;k++) for (int j=0;j<DFCanineParts;j++) {
        int n=pieces[j][k]->triangles;
        blocks[k]+=(n+DFLinearFaces-1)/DFLinearFaces;
        faces[k]+=n;
    }
    bool close=pixels>123 && dfFigureFits(center,1.44f*size,blocks[1]);
    Rig r={0};
    if (i>=Wolves) dfHoundPaint(&r,e,i);
    else coat(&r,i,e);
    AnimalPose a={.g=g,.id=i,.grade=footing(g->p.area,v.x,v.z,stride.yaw,size),
                 .t=renderPose(g)*DT+i*1.716f,.size=size,.cub=i>Mother && i<Pack,
                 .hunting=e!=NULL,.step=stride,.m=wish(w,back)};
    rootJoint(&a.root,at,stride.yaw,size);
    if (i>=Wolves) dfHoundSpine(r.pose,&a,i==SpringDog);
    else backbone(r.pose,&a);
    carryWeight(r.pose,&a);
    if (i>=Wolves) dfHoundHeadAndTail(r.pose,&a,i==SpringDog);
    else {
        muzzle(r.pose,&a);
        brush(r.pose,&a);
    }
    poseInWorld(r.pose,&a.root);
    int first=dfFigureCheckpoint();
    bool breaking=i>=Wolves && e->fading && STILL_TICKS-e->fading>=7;
    // Fragments and glints use the shared dynamic buffer. Prefer the
    // lighter carving under pressure, then the ordinary Metal dissolve.
    int room=(COUNT(verts)-nv)/3;
    bool scatter=breaking;
    if (scatter && room<faces[close]+4*DFHoundSparks) {
        close=false;
        scatter=room>=faces[0]+4*DFHoundSparks;
    }
    if (!scatter && !dfFigureBeginLinear(&r,i>=Wolves ? DFCarved : DFPelt,blocks[close])) {
        // drawModel can skin the same moving limbs on the CPU. Retain
        // the original fallback if neither buffer can hold the pose.
        if (room<faces[0] || breaking || (i<Wolves && e && e->fading)) return false;
        close=false;
    }
#ifdef DF_REPLAY_AUDIT
    inspect(&a,r.pose,e);
#endif
    if (scatter) {
        dfHoundEmbers(&r,pieces,close,STILL_TICKS-e->fading-back,at.y,i);
        return true;
    }
    for (int j=0;j<DFCanineParts;j++) {
        const Model *part=pieces[j][close];
        drawModel(&r,part);
#ifdef DF_MEASURE_JOURNEY
        if (i<Wolves) {
            dfWolfFrame.actors|=1u<<i;
            dfWolfFrame.triangles+=part->triangles;
        }
#endif
#ifdef DF_REPLAY_AUDIT
        dfWolfTrace[i].faces+=part->triangles;
#endif
    }
    dfFigureEnd();
    if (!e) {
        if (i==Mother) contact(g->p.area,v.x,v.z,.85f,.95f,150);
        else contact(g->p.area,v.x,v.z,.8f*size,.9f*size,110);
    }
    if ((i<Wolves || breaking) && e && e->fading<24 && e->fading>0) dfFigureDissolve(first,(e->fading*16+23)/24);
    return true;
}

bool dfDrawWolf(const Game *g,int cub) {
    return draw(g,cub,NULL);
}

bool dfDrawHound(const Game *g,const Enemy *e) {
    if (!g) return false;
    if (e==g->enemy+ROAD_HOUND) return draw(g,StoneDog,e);
    if (e==g->enemy+BOLT || (g->page==PLAYBILL && e->toy==BOLT)) return draw(g,SpringDog,e);
    return ashWolf(e->toy) && draw(g,Pack+e->toy-ASH_WOLVES,e);
}
