// Bellwater's one-footed pump. Its iron shoe stays where it landed
// while the column compresses. Only a jump can carry it forward.
#include "DFSpout.h"
#include "thicket.h"
#include "deep.h"
#include "warning.h"

#ifdef DF_REPLAY_AUDIT
DFSpoutTrace dfSpoutTrace;
#endif

typedef struct {
    V shoe;
    float yaw,stroke,tilt,lever,reel,sleep,dry,charge,plunge,wet;
} PumpPose;
typedef struct {
    PumpPose last,now,takeoff;
    int tick,slot,age,air,loaded,attacks,released;
    bool valid;
    Point start,ground;
    float velocity;
} PumpClock;
static PumpClock pump;

static float ramp(float a,float b,float u) {
    float v=clamp((u-a)/(b-a),0,1);
    return v*v*(3-2*v);
}

static float strokeAt(float u) {
    // A quick compression at the bottom, then the spring returns.
    return -.118f*sinf(PI*u);
}

static PumpPose homeward(const Enemy *e,float rest,V from) {
    const Encounter *home=encounters+HOLLOW_FOES+THE_SPOUT;
    PumpPose p={.shoe={home->x,0,home->z},.yaw=PI,.sleep=1,.dry=1};
    if (rest>=1) return p;
    float d=dist(from.x-home->x,from.z-home->z);
    // Cover the distance in up to three bounds within the existing
    // return timer. Spend the first and last two ticks of each at rest.
    int hops=d>7.4f ? 3 : d>2.8f ? 2 : 1;
    float n=hops*rest,step=floorf(n),u=n-step;
    float flight=clamp((u-.13f)/.74f,0,1);
    float along=(step+ramp(0,1,flight))/hops;
    p.shoe.x=from.x+(home->x-from.x)*along;
    p.shoe.z=from.z+(home->z-from.z)*along;
    p.shoe.y=from.y*(1-ramp(0,.15f,rest))+4*flight*(1-flight)*fminf(.63f,d*.22f/hops);
    p.yaw=e->yaw+remainderf(PI-e->yaw,2*PI)*ramp(.07f,.94f,rest);
    p.stroke=strokeAt(clamp((u-.87f)/.13f,0,1))+strokeAt(clamp(u/.13f,0,1));
    p.sleep=ramp(.14f,.84f,rest);
    return p;
}

static void hop(const Enemy *e,PumpPose *p) {
    PumpPose old=pump.now;
    Point v={e->x-pump.ground.x,e->z-pump.ground.z};
    bool moving=e->speed>.01f && !e->stun && dist(v.x,v.z)>.001f;
    if (!pump.air) {
        if (!moving) {
            pump.loaded=0;
            // A knockback can push the whole mechanism along the
            // ground. Keep the offset into the spring after impact.
            p->shoe=(V){old.shoe.x+v.x,0,old.shoe.z+v.z};
            return;
        }
        p->shoe=old.shoe;
        int load=e->chill ? 8 : 5;
        if (++pump.loaded<load) {
            p->stroke=strokeAt(pump.loaded/(float)load);
            p->tilt=.057f*sinf(.5f*PI*pump.loaded/load);
            return;
        }
        pump.age=0;
        pump.air=e->chill ? 22 : 17;
        pump.start=(Point){old.shoe.x,old.shoe.z};
        pump.loaded=0;
    }
    // Approach the current live position, with two ticks of lead for
    // the next spring compression. A stop finishes the hop naturally.
    float u=clamp((float)++pump.age/pump.air,0,1);
    float k=ramp(0,1,u),height=pump.air>17 ? .142f : .261f;
    p->shoe.x=pump.start.x+(e->x+2*v.x-pump.start.x)*k;
    p->shoe.z=pump.start.z+(e->z+2*v.z-pump.start.z)*k;
    p->shoe.y=4*height*u*(1-u);
    p->stroke=.066f*sinf(PI*u*2);
    p->tilt=.082f*cosf(PI*u)-.024f;
    if (pump.age>=pump.air) pump.air=0;
}

static void takeAim(const Enemy *e,PumpPose *p) {
    PumpPose a=pump.now;
    float w=windUp(e);
    bool volley=e->move==BLOTS;
    float target=e->wind ? e->aim : e->yaw;
    p->yaw=a.yaw+clamp(remainderf(target-a.yaw,2*PI),-.14f,.14f);
    if (pump.attacks!=e->attacks) pump.released=0;
    else if (pump.released>=0 && ++pump.released>20) pump.released=-1;
    float hit=pump.released>=0 ? 1-ramp(0,19,pump.released) :
              e->wind ? 1-ramp(0,volley ? 8 : 12,e->wind) : 0;
    float wind=ramp(0,.66f,w)*(1-hit);
    p->charge=wind;
    p->plunge=hit;
    p->dry=clamp(a.dry+(e->stun ? .105f : -.07f),0,1);
    p->reel=a.reel+(e->chill ? .003f : .034f+.023f*wind);
    // Let the head settle after the shoe lands. The iris and brass
    // rim should not jump forward on the first tick of compression.
    p->tilt=a.tilt+.34f*(p->tilt-a.tilt);
    p->tilt+=.34f*(wind*(e->pulse ? .027f : -.113f)+hit*(e->pulse ? 0 : volley ? -.038f : .274f)
                 +.12f*p->dry-.046f*clamp(e->flash*.1f,0,1));
    p->stroke+=wind*(e->pulse ? .14f : -.086f)-hit*(e->pulse ? .242f : .092f)-.20f*p->dry;
    p->stroke=clamp(p->stroke,-.30f,.18f);
    float lever=-.16f+.135f*sinf(p->reel)-.38f*p->dry;
    lever+=.84f*wind-.47f*hit;
    // The crank and grip form one rigid lever. Its short kick at the
    // bottom of a stroke is shared by the handle and the linkage.
    pump.velocity=.64f*pump.velocity+.27f*(lever-a.lever)-.32f*(p->stroke-a.stroke);
    p->lever=clamp(a.lever+pump.velocity,-.74f,.83f);
}

void dfSpoutAdvance(const Game *g) {
    if (!g || g->p.area!=DRIPPING_POOL || g->page<PLAY) {
        pump.valid=false;
        return;
    }
    const Enemy *e=g->enemy+HOLLOW_FOES+THE_SPOUT;
    bool same=pump.valid && pump.slot==g->slot;
    if (same && pump.tick==g->poseTime) return;
    bool linked=same && pump.tick+1==g->poseTime &&
                dist(e->x-pump.ground.x,e->z-pump.ground.z)<.48f;
    PumpPose a=pump.now,b={.shoe={e->x,0,e->z},.yaw=e->yaw};
    if (!linked) pump=(PumpClock){.released=-1};
    if (e->hp<=0) {
        if (!linked || e->fading==STILL_TICKS)
            pump.takeoff=linked ? a : b;
        float rest=1-e->fading/(float)STILL_TICKS;
        PumpPose start=pump.takeoff;
        b=homeward(e,rest,start.shoe);
        b.wet=e->fading || !linked || a.sleep<1 ? 0 : a.wet+1;
        if (b.wet>=500) b.wet-=500;
        b.lever=-.32f*b.sleep+.12f*sinf(b.wet*(10*PI/500));
        if (e->fading) {
            float blend=1-ramp(0,.23f,rest);
            b.tilt=start.tilt*blend;
            b.yaw+=remainderf(start.yaw-e->yaw,2*PI)*blend;
            b.lever+=start.lever*blend;
            b.stroke=clamp(b.stroke+start.stroke*blend,-.30f,.18f);
        }
    } else if (linked && g->page==PLAY) {
        hop(e,&b);
        takeAim(e,&b);
    } else if (linked) b=a;
    pump.valid=true;
    pump.slot=g->slot;
    pump.tick=g->poseTime;
    pump.attacks=e->attacks;
    pump.ground=(Point){e->x,e->z};
    pump.last=linked ? a : b;
    pump.now=b;
}

static bool current(const Game *g) {
    return g && g->p.area==DRIPPING_POOL && pump.valid && g->slot==pump.slot && g->poseTime==pump.tick;
}

V dfSpoutShoe(const Game *g) {
    if (current(g)) {
        V a=pump.last.shoe,b=pump.now.shoe;
        float u=appleDisplay.poseBack;
        return (V){b.x+u*(a.x-b.x),b.y+u*(a.y-b.y),b.z+u*(a.z-b.z)};
    }
    const Enemy *e=g->enemy+HOLLOW_FOES+THE_SPOUT;
    V at={e->x,0,e->z};
    return e->hp>0 ? at : homeward(e,1-e->fading/(float)STILL_TICKS,at).shoe;
}

static PumpPose sample(void) {
    PumpPose a=pump.last,b=pump.now;
    float u=appleDisplay.poseBack;
    b.yaw+=remainderf(a.yaw-b.yaw,2*PI)*u;
    if (b.wet<a.wet) a.wet-=500;
#define BETWEEN(field) b.field+=u*(a.field-b.field)
    BETWEEN(stroke);
    BETWEEN(tilt);
    BETWEEN(lever);
    BETWEEN(reel);
    BETWEEN(sleep);
    BETWEEN(dry);
    BETWEEN(charge);
    BETWEEN(plunge);
    BETWEEN(wet);
#undef BETWEEN
    return b;
}

float dfSpoutBucketAngle(const Game *g) {
    return dfPailAngle(current(g) ? sample().wet : fmodf(renderPose(g),500));
}

enum {
    Rubber=0x29273a, Iron=0x414456, Tin=0x7a8590,
    Enamel=0x267474, Flute=0x459887, ReedGreen=0x80c7a4, Seam=0x193f49,
    Copper=0xa75027, Honey=0xe2a539, Lip=0xffdf84, Walnut=0x7e412c,
    Jet=0x438fd0, Blue=0x56c8e4, Silver=0xc8f7ff
};

typedef struct {
    Stand base;
    float cs,sn,slide;
    const Enemy *enemy;
} Stem;

static Color paint(const Stem *q,Color c) {
    const Enemy *e=q->enemy;
    if (e->flash && e->hp>0) return blend(c,0xffffff,.76f);
    if (e->chill && e->hp>0) return blend(c,ICEBLUE,.56f);
    return c;
}

// Turn about the foot, sliding the piston into a fixed lower sleeve.
static V along(const Stem *q,float x,float y,float z) {
    float h=y+q->slide-.19f;
    return in(&q->base,x,.19f+h*q->cs-z*q->sn,h*q->sn+z*q->cs);
}

static void band(const Stem *q,float y,float h,float a,float b,int n,Color c) {
    linkBeam(along(q,0,y,0),along(q,0,y+h,0),a,b,n,paint(q,c));
}

static void foot(const Stem *q) {
    const Stand *f=&q->base;
    int start=nv;
    part(f,(V){0},(V){0,.063f,0},.482f,.507f,18,paint(q,Rubber));
    part(f,(V){0,.063f,0},(V){0,.136f,0},.51f,.482f,18,paint(q,Iron));
    part(f,(V){0,.136f,0},(V){0,.177f,0},.47f,.428f,18,paint(q,Tin));
    part(f,(V){0,.16f,0},(V){0,.222f,0},.39f,.313f,18,paint(q,Seam));
    for (int i=0;i<8;i++) {
        float a=PI*(i+.5f)/4,x=.419f*sinf(a),z=.419f*cosf(a);
        part(f,(V){x,.157f,z},(V){x,.198f,z},.041f,.032f,6,paint(q,Honey));
    }
    appleMaterial(start,DFMetalwork);

    Stem locked=*q;
    locked.slide=0;
    band(&locked,.16f,.121f,.312f,.244f,16,Enamel);
    band(&locked,.28f,.159f,.244f,.251f,16,Flute);
    start=nv;
    band(&locked,.423f,.042f,.256f,.269f,16,Honey);
    limb(along(&locked,0,.465f,0),along(&locked,0,.488f,0),.269f,.257f,16,paint(q,Copper));
    limb(along(&locked,0,.477f,0),along(q,0,.846f,0),.164f,.164f,16,paint(q,Tin));
    appleMaterial(start,DFMetalwork);
}

static void barrel(const Stem *q) {
    // Four ribs run from the foot collar into the flared shoulder.
    band(q,.814f,.067f,.247f,.254f,16,Seam);
    band(q,.881f,.084f,.254f,.211f,16,Flute);
    band(q,.965f,.453f,.211f,.216f,16,Enamel);
    band(q,1.418f,.181f,.216f,.329f,16,Flute);
    band(q,1.599f,.081f,.33f,.353f,16,Seam);
    band(q,1.68f,.385f,.353f,.372f,16,Enamel);
    for (int i=0;i<4;i++) {
        float a=PI*(i+.5f)/2,x=.208f*sinf(a),z=.208f*cosf(a);
        limb(along(q,x,.929f,z),along(q,x,1.5f,z),.028f,.018f,6,paint(q,Flute));
    }
    int first=nv;
    band(q,.845f,.037f,.261f,.262f,16,Honey);
    band(q,1.611f,.043f,.352f,.37f,16,Copper);
    band(q,1.653f,.028f,.37f,.361f,16,Honey);
    band(q,2.041f,.049f,.375f,.431f,20,Copper);
    band(q,2.09f,.055f,.435f,.43f,20,Honey);
    band(q,2.145f,.022f,.43f,.389f,20,Lip);
    appleMaterial(first,DFMetalwork);
    band(q,2.166f,.059f,.389f,.344f,20,Flute);
    band(q,2.225f,.082f,.344f,.311f,20,Enamel);
    band(q,2.307f,.084f,.311f,.237f,20,Flute);
    band(q,2.391f,.074f,.237f,.096f,20,ReedGreen);
    first=nv;
    limb(along(q,0,2.444f,0),along(q,0,2.506f,0),.122f,.098f,12,paint(q,Honey));
    limb(along(q,0,2.505f,0),along(q,0,2.566f,0),.098f,.056f,12,paint(q,Lip));
    for (int side=-1;side<=1;side+=2) {
        V a=along(q,.347f*side,1.89f,0),b=along(q,.377f*side,1.89f,0);
        limb(a,b,.082f,.074f,8,paint(q,Iron));
        limb(b,along(q,.397f*side,1.89f,0),.052f,.045f,6,paint(q,Honey));
    }
    appleMaterial(first,DFMetalwork);
#ifdef DF_REPLAY_AUDIT
    dfSpoutTrace.sleeve=along(q,0,.814f,0);
    dfSpoutTrace.cap=along(q,0,2.566f,0);
#endif
}

static void glance(const Game *g,const Stem *q,PumpPose p,float t) {
    float wink=ramp(.9f,.985f,sinf(t*1.73f+1.63f))*ramp(.75f,.99f,sinf(t*3.52f));
    float open=(1-wink)*(1-ramp(.08f,.65f,p.sleep))*(1-.42f*p.dry);
    float look=0;
    if (g && !p.sleep) {
        float a=atan2f(g->p.x-q->base.o.x,g->p.z-q->base.o.z);
        look=.031f*sinf(a-p.yaw);
    }
    for (int s=-1;s<=1;s+=2) {
        float x=.166f*s;
        V a=along(q,x-.041f*s,1.908f,.28f),b=along(q,x,1.908f,.348f);
        limb(a,b,.135f,.121f,12,paint(q,Seam));
        limb(b,along(q,x,1.908f,.36f),.112f,.103f,12,paint(q,Honey));
        float y=1.908f-.022f*p.dry;
        if (open>.13f) {
            float r=.06f*open;
            limb(along(q,x,y-r*.46f,.361f),along(q,x,y+r*.46f,.365f),r,r*1.08f,10,0xfff2d6);
            float dx=x+look-s*.011f;
            limb(along(q,dx,y-.023f*open,.353f+r),along(q,dx,y+.015f*open,.355f+r),
                 .034f*open,.035f*open,9,0x132a41);
            if (open>.6f) limb(along(q,dx-.011f,y+.004f,.352f+1.52f*r),
                               along(q,dx-.011f,y+.021f,.352f+1.52f*r),.009f,.01f,6,0xfeffe4);
        }
        float lift=.091f*open,slant=.025f*(p.charge+p.plunge)-.017f*(p.sleep+p.dry);
        limb(along(q,x-.082f*s,y+lift-slant,.374f),along(q,x+.071f*s,y+lift+slant,.371f),
             .023f,.014f,7,paint(q,Rubber));
    }
}

// Rotate the bent lever about a real pin. Both pieces and the
// cross-grip use the same angle, even during the release.
static V crank(const Stem *q,float c,float s,float x,float y,float z) {
    return along(q,x,1.968f+y*c-z*s,-.434f+y*s+z*c);
}

static void handle(const Stem *q,float angle) {
    float c=cosf(angle),s=sinf(angle);
    V pivot=crank(q,c,s,0,0,0);
    V elbow=crank(q,c,s,0,.08f,-.444f);
    V end=crank(q,c,s,0,-.502f,-.841f);
    V left=crank(q,c,s,-.213f,-.502f,-.841f),right=crank(q,c,s,.213f,-.502f,-.841f);
    int first=nv;
    for (int k=-1;k<=1;k+=2) {
        limb(along(q,.087f*k,1.945f,-.292f),along(q,.087f*k,1.968f,-.464f),
             .065f,.042f,7,paint(q,Seam));
    }
    limb(pivot,elbow,.058f,.063f,8,paint(q,Iron));
    limb(elbow,end,.064f,.05f,8,paint(q,Tin));
    limb(crank(q,c,s,-.154f,0,0),crank(q,c,s,.154f,0,0),.067f,.067f,10,paint(q,Copper));
    for (int k=-1;k<=1;k+=2) {
        limb(crank(q,c,s,.148f*k,0,0),crank(q,c,s,.177f*k,0,0),.05f,.044f,6,paint(q,Honey));
        limb(crank(q,c,s,.188f*k,-.502f,-.841f),crank(q,c,s,.228f*k,-.502f,-.841f),
             .074f,.061f,8,paint(q,Honey));
    }
    appleMaterial(first,DFMetalwork);
    limb(left,right,.066f,.066f,9,paint(q,Walnut));
#ifdef DF_REPLAY_AUDIT
    dfSpoutTrace.pivot=pivot;
    dfSpoutTrace.grip=end;
#endif
}

// The flared nozzle has an open bore. Sweep the same metal cross
// section around the bend so no caps show between the joints.
static V nozzle(const Stem *q,PumpPose p) {
    struct Section { float y,z,slope,r; Color color; };
    const struct Section tube[]={
        {1.691f,.251f,0,.169f,Seam},{1.691f,.415f,0,.152f,Enamel},
        {1.691f,.493f,0,.162f,Flute},{1.691f,.527f,0,.135f,Enamel},
        {1.675f,.706f,.17f,.118f,Enamel},{1.639f,.809f,.52f,.117f,Flute},
        {1.568f,.895f,.91f,.118f,Enamel},{1.486f,.936f,1.276f,.124f,Enamel},
        {1.416f,.955f,1.35f,.132f,Seam},{1.405f,.958f,1.35f,.153f,Copper},
        {1.352f,.969f,1.35f,.163f,Honey},{1.331f,.974f,1.35f,.158f,Lip},
        {1.331f,.974f,1.35f,.106f,Honey},{1.402f,.958f,1.35f,.095f,Copper},
        {1.428f,.952f,1.35f,.001f,Rubber}
    };
    V ring[2][13];
    int first=nv;
    for (int i=0;i<COUNT(tube);i++) {
        if (i==9) first=nv;
        struct Section k=tube[i];
        float c=cosf(k.slope),s=sinf(k.slope);
        V *a=ring[1-i%2],*b=ring[i%2];
        for (int j=0;j<=12;++j) {
            float u=j*PI/6,dy=k.r*cosf(u);
            b[j]=along(q,k.r*sinf(u),k.y+c*dy,k.z+s*dy);
            if (i && j) quad(a[j-1],a[j],b[j],b[j-1],paint(q,shade(k.color,.94f+.11f*cosf(u))));
        }
    }
    appleMaterial(first,DFMetalwork);
    V out=along(q,0,1.331f,.974f);
    if (p.charge>.01f && q->enemy->move==BLOTS) {
        // Show the hot warning colour also used by the incoming shots.
        float r=.091f*p.charge;
        first=nv;
        limb(along(q,0,1.389f,.963f),out,r*.65f,r,10,0xff794e);
        aglow(first);
    }
    return out;
}

static void whorl(const Stem *q,PumpPose p,V mouth,float t) {
    const Enemy *e=q->enemy;
    float wet=(1-p.dry)*(1-ramp(0,.24f,p.sleep));
    if (wet<.015f || e->hp<=0) return;
    // Spiral down into the shoe on the drain. Frost holds the water
    // against the barrel. The flared skirt rises ahead of a wave.
    float w=p.charge,swirl=e->chill ? 0 : p.reel;
    int first=nv;
    for (int k=0;k<3;k++) {
        V prev={0};
        float old=0;
        for (int i=0;i<=15;i++) {
            float u=i/15.f,a=swirl*1.41f+2.0944f*k+u*3.86f;
            float r=.337f+wet*(.176f+.064f*sinf(2*a+u)+.172f*w);
            float h=(.251f+.98f*u+.142f*sinf(a+u)+w*(e->pulse?.35f:.16f))*wet;
            V at=in(&q->base,r*sinf(a),fmaxf(.083f,h),r*cosf(a));
            float width=wet*(.014f+.058f*sinf(u*PI));
            if (i) linkBeam(prev,at,old,width,6,e->chill ? ICEWHITE : i>12 ? Silver : k==0 ? Jet : Blue);
            prev=at;
            old=width;
        }
    }
    if (!e->chill && !e->wind && !e->stun && !p.plunge) {
        for (int i=0;i<2;i++) {
            float u=fmodf(1.52f*t+i*.5f,1);
            V d=mouth;
            d.y=mouth.y*(1-u*u);
            d.z+=.057f*u*q->base.c;
            d.x+=.057f*u*q->base.s;
            float r=.045f*(1-u*u)*wet;
            limb(d,(V){d.x,d.y+.085f*(1-u),d.z},r,.24f*r,6,Silver);
        }
    }
    aglow(first);
}

// Keep the painted floor warning free. On the contact tick the
// broken edge of the water reaches precisely its outer arc. Only
// the simulation can damage or interrupt the traveler.
static void pressure(const Game *g,const Enemy *e,V mouth) {
    if (!current(g) || e->hp<=0 || e->stun || (!e->wind && pump.released<0 && !e->wave)) return;
    int first=nv,steps=g->opt.steady ? 4 : 8;
    float age=pump.released>=0 ? pump.released-appleDisplay.poseBack : -1;
    if (e->pulse) {
        if (!e->wave) return;
        // The encounter tests an annulus on the ground. Follow the
        // inside of that ring without hiding the leading golden edge.
        float r=(26-e->wave)*ringReach(SPOUT)/26;
        if (r<.46f) return;
        for (int k=0;k<steps*3;k++) {
            float a=2*PI*k/(steps*3),v=.081f+.042f*sinf(5*a+r*6);
            V foot={e->x+(r-.13f)*sinf(a),.04f,e->z+(r-.13f)*cosf(a)};
            V crest={e->x+(r-.08f)*sinf(a+.05f),.124f+v,e->z+(r-.08f)*cosf(a+.05f)};
            limb(foot,crest,.078f,.016f,5,k%4 ? Blue : Silver);
        }
    } else if (e->move==BLOTS) {
        // Prime the actual launch channels. The independent missiles
        // start at the center of the barrel and keep their own trails.
        if (!e->wind || e->wind>19) return;
        ShotPlan salvo=shotPlan(HOLLOW_FOES+THE_SPOUT,e,g->opt.mode);
        float power=1-ramp(0,19,e->wind);
        for (int i=0;i<salvo.count;i++) {
            float a=salvo.angle[i],x=sinf(a),z=cosf(a);
            V root={e->x+.19f*x,MISSILE_HEIGHT,e->z+.19f*z};
            V end={e->x+.44f*x,MISSILE_HEIGHT,e->z+.44f*z};
            limb(root,end,.057f*power,.074f*power,7,0xff9955);
        }
    } else {
        if (e->wind>6 || age>=10) return;
        float fill=e->wind ? 1-ramp(0,6,e->wind) : 1;
        float start=age<0 ? 0 : ramp(.5f,8,age);
        float live=fill*(1-ramp(3,10,age));
        if (live<=.001f) return;
        float width=acosf(BLOW_MIN_COS);
        for (int i=0;i<=steps;i++) {
            float arc=2.f*i/steps-1.f;
            float a=e->aim+arc*width;
            V end={e->x+species[SPOUT].reach*sinf(a),.67f+.26f*cosf(i*3.f),
                   e->z+species[SPOUT].reach*cosf(a)};
            V prev=mouth;
            for (int j=0;j<=6;j++) {
                float u=fill*(start+(1-start)*j/6.f);
                float bend=.57f*u*(1-u);
                V v={mouth.x+(end.x-mouth.x)*u+bend*sinf(e->aim),
                     mouth.y+(end.y-mouth.y)*u*u+bend-.28f*ramp(2,10,age),
                     mouth.z+(end.z-mouth.z)*u+bend*cosf(e->aim)};
                if (j && start<1)
                    linkBeam(prev,v,.036f*live,.034f*live,5,j==6 ? Silver : (i&1) ? Blue : Jet);
                prev=v;
            }
            limb(prev,(V){prev.x-.01f,prev.y+.061f*live,prev.z},.049f*live,.023f*live,6,Silver);
#ifdef DF_REPLAY_AUDIT
            if (i==0 || i==steps || i==steps/2) dfSpoutTrace.spray[2*i/steps]=prev;
#endif
        }
    }
    aglow(first);
}

void dfSpoutDraw(const Game *g,const Enemy *e,V floor,float yaw,float rest,float t) {
    PumpPose p={.yaw=yaw,.sleep=rest,.dry=rest};
    if (current(g)) p=sample();
    else if (rest) p.wet=fmodf(t*60,500);
    if (rest==1) p.sleep=p.dry=1;
    Stem q={{floor,sinf(p.yaw),cosf(p.yaw),1,1},cosf(p.tilt),sinf(p.tilt),p.stroke,e};
#ifdef DF_REPLAY_AUDIT
    int first=nv;
    dfSpoutTrace.shoe=floor;
    dfSpoutTrace.yaw=p.yaw;
    dfSpoutTrace.tilt=p.tilt;
    dfSpoutTrace.stroke=p.stroke;
    dfSpoutTrace.sleep=p.sleep;
    dfSpoutTrace.dry=p.dry;
#endif
    foot(&q);
    barrel(&q);
    handle(&q,p.lever);
    glance(g,&q,p,t);
    V mouth=nozzle(&q,p);
    whorl(&q,p,mouth,t);
    pressure(g,e,mouth);
#ifdef DF_REPLAY_AUDIT
    dfSpoutTrace.faces=(nv-first)/3;
    dfSpoutTrace.nozzle=mouth;
#endif
    if (g && rest==1) dfSpoutBucket(mouth,t,p.wet);
}
