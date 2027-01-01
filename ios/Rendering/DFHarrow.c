// Old Harrow. The axle, beam pivot and wheel centers share one bearing.
// This clock samples resolved positions once per game tick. e->walk is a
// gait cycle and can advance even when a rush is blocked by a hayrick.
#include "DFHarrow.h"
#include "thicket.h"

#ifdef DF_REPLAY_AUDIT
DFHarrowTrace dfHarrowTrace;
#endif

static const float size=1.18f, radius=.382f, track=.545f;
typedef struct {
    Point center;
    float heading,roll[2],pitch,jar,hat,wind,sleep;
} Carriage;
static struct {
    int slot,tick;
    bool active,stopped;
    Carriage last,now;
    Point corner;
    float impact,spin;
} harrowClock;

static float curve(float a,float b,float x) {
    float u=clamp((x-a)/(b-a),0,1);
    return u*u*(3-2*u);
}

// On the way home it can finally do that corner. Choose once, while
// the traveler is still where the last blow (or song) found them.
// A live charge always uses the game's straight line.
static float nearSegment(Point a,Point b,Point p) {
    float dx=b.x-a.x,dz=b.z-a.z;
    float u=clamp(((p.x-a.x)*dx+(p.z-a.z)*dz)/fmaxf(.001f,dx*dx+dz*dz),0,1);
    return dist(p.x-a.x-dx*u,p.z-a.z-dz*u);
}

static Point lastCorner(const Game *g,const Enemy *e) {
    const Encounter *home=encounters+HOLLOW_FOES+OLD_HARROW;
    Point start={e->x,e->z},end={home->x,home->z};
    if (fabsf(start.x-end.x)<1.6f || fabsf(start.z-end.z)<1.6f) return end;
    const Point ways[]={end,{end.x,start.z},{start.x,end.z}};
    int choice=0;
    float best=-1;
    for (int j=0;j<COUNT(ways);j++) {
        float gap=2.18f;
        for (int i=-1;i<LAIR_PROPS;i++) {
            Point post=i<0 ? (Point){g->p.x,g->p.z} : hollowProps[OLD_HARROW][i];
            gap=fminf(gap,nearSegment(start,ways[j],post));
            gap=fminf(gap,nearSegment(ways[j],end,post));
        }
        if (gap>best+.07f) {
            best=gap;
            choice=j;
        }
    }
    return ways[choice];
}

// The wheels gather speed and brake before each pivot. A long roll
// spends most of its time at constant speed.
static float rollLeg(float elapsed,float length) {
    float t=clamp(elapsed/fmaxf(length,.001f),0,1);
    const float ramp=.16f;
    float near=fminf(t,1-t);
    float u=(near<ramp ? .5f*near*near/ramp : near-.5f*ramp)/(1-ramp);
    return t<.5f ? u : 1-u;
}

static void park(Carriage *p,Point bend,float rest) {
    const Encounter *home=encounters+HOLLOW_FOES+OLD_HARROW;
    if (rest>=1) {
        p->center=(Point){home->x,home->z};
        p->heading=PI;
        p->wind=0;
        p->sleep=1;
        return;
    }
    float x=bend.x-p->center.x,z=bend.z-p->center.z;
    float dx=home->x-bend.x,dz=home->z-bend.z;
    float first=dist(x,z),last=dist(dx,dz);
    float a=first>.001f ? remainderf(atan2f(x,z)-p->heading,PI) : 0;
    float b=last>.001f ? remainderf(atan2f(dx,dz)-p->heading-a,PI) : 0;
    float c=remainderf(PI-p->heading-a-b,2*PI);
    // The second leg can be backed into. Leave the lanterns toward
    // the entrance if the last rows run north or south.
    if (last>.001f && fabsf(c)>PI*.51f) {
        b+=copysignf(PI,c);
        c=remainderf(PI-p->heading-a-b,2*PI);
    }
    float turnA=ceilf(fabsf(a)*5),turnB=ceilf(fabsf(b)*5),turnC=ceilf(fabsf(c)*5);
    float rolls=(float)STILL_TICKS-turnA-turnB-turnC;
    float legA=roundf(rolls*first/fmaxf(.001f,first+last));
    float legB=rolls-legA,at=rest*(float)STILL_TICKS;
    if (turnA>0) p->heading+=a*curve(0,turnA,at);
    at-=turnA;
    float u=rollLeg(at,legA);
    at-=legA;
    if (turnB>0) p->heading+=b*curve(0,turnB,at);
    at-=turnB;
    float v=rollLeg(at,legB);
    if (turnC>0) p->heading+=c*curve(legB,legB+turnC,at);
    p->center.x+=x*u+dx*v;
    p->center.z+=z*u+dz*v;
    p->wind=0;
    p->sleep=curve(.16f,.96f,rest);
}

static Carriage pose(const Enemy *e,float rest,Point corner) {
    Carriage p={.center={e->x,e->z},.heading=e->yaw,.wind=windUp(e),.sleep=rest};
    if (rest>0) park(&p,corner,rest);
    // Only the sprung beam rears. The shoes touch down when the
    // wave is released, even on the slower, frozen countdown.
    float lift=e->pulse ? curve(0,.72f,p.wind)*curve(0,6,e->wind) : 0;
    p.pitch=.365f*lift-.037f*curve(.2f,1,p.sleep);
    if (e->wave && !rest) {
        int age=26-e->wave;
        p.pitch+=.076f*expf(-.18f*age)*sinf(.60f*age)-.054f*curve(4,0,age);
    }
    return p;
}

void dfHarrowAdvance(const Game *g) {
    if (!g || g->p.area!=CROOKED_FIELD || g->page<PLAY) {
        harrowClock.active=false;
        return;
    }
    const Enemy *e=g->enemy+HOLLOW_FOES+OLD_HARROW;
    bool same=harrowClock.active && g->slot==harrowClock.slot;
    if (same && g->poseTime==harrowClock.tick) return;
    Carriage a=harrowClock.now;
    float rest=e->hp>0 ? 0 : 1-e->fading/(float)STILL_TICKS;
    if (e->fading && (!same || e->fading==STILL_TICKS))
        harrowClock.corner=lastCorner(g,e);
    Carriage b=pose(e,rest,harrowClock.corner);
    float dx=b.center.x-a.center.x,dz=b.center.z-a.center.z;
    bool linked=same && g->poseTime==harrowClock.tick+1 &&
                dx*dx+dz*dz<(rest>0 ? 1.44f : .36f);
    if (!linked) {
        harrowClock.spin=harrowClock.impact=0;
    } else if (g->page!=PLAY) {
        b=a;
    } else {
        // A new target can be almost a half-turn behind us. Take the
        // turn during anticipation. The locked rush always faces its line.
        float error=remainderf(b.heading-a.heading,2*PI);
        float limit=rest>0 ? .36f : .156f;
        float turn=e->drive ? error : clamp(error,-limit,limit);
        b.heading=remainderf(a.heading+turn,2*PI);
        float mid=a.heading+turn*.5f;
        float run=dx*sinf(mid)+dz*cosf(mid);
        for (int i=0;i<2;i++) {
            float advance=run-(2*i-1)*track*size*turn;
            b.roll[i]=remainderf(a.roll[i]+advance/(size*radius),2*PI);
        }
        if (e->stun && !harrowClock.stopped && !rest) harrowClock.impact=1;
        else harrowClock.impact*=.84f;
        float knock=harrowClock.impact,bumps=clamp(fabsf(run)*5,0,1);
        float cant=bumps*.032f*sinf(3*b.roll[0])-.047f*knock;
        b.jar=a.jar+.52f*(cant-a.jar);
        b.pitch+=b.jar;
        // The borrowed hat lags the beam under braking. A damped
        // hinge keeps the brim attached even through repeated impacts.
        harrowClock.spin=.72f*harrowClock.spin-.16f*a.hat-.60f*(b.pitch-a.pitch);
        b.hat=clamp(a.hat+harrowClock.spin,-.15f,.17f);
    }
    harrowClock.active=true;
    harrowClock.stopped=e->stun!=0;
    harrowClock.slot=g->slot;
    harrowClock.tick=g->poseTime;
    harrowClock.last=linked ? a : b;
    harrowClock.now=b;
}

static bool current(const Game *g) {
    return g && g->p.area==CROOKED_FIELD && harrowClock.active &&
           g->slot==harrowClock.slot && g->poseTime==harrowClock.tick;
}

static float phase(float a,float b) {
    return b+remainderf(a-b,2*PI)*appleDisplay.poseBack;
}

Point dfHarrowCenter(const Game *g) {
    const Enemy *e=g->enemy+HOLLOW_FOES+OLD_HARROW;
    if (!current(g)) return pose(e,1-e->fading/(float)STILL_TICKS,lastCorner(g,e)).center;
    Point a=harrowClock.last.center,b=harrowClock.now.center;
    float u=appleDisplay.poseBack;
    return (Point){b.x+(a.x-b.x)*u,b.z+(a.z-b.z)*u};
}

static Carriage sample(void) {
    Carriage a=harrowClock.last,b=harrowClock.now;
    b.heading=phase(a.heading,b.heading);
    for (int i=0;i<2;i++) b.roll[i]=phase(a.roll[i],b.roll[i]);
    b.sleep+=(a.sleep-b.sleep)*appleDisplay.poseBack;
    b.pitch+=(a.pitch-b.pitch)*appleDisplay.poseBack;
    b.hat+=(a.hat-b.hat)*appleDisplay.poseBack;
    b.wind+=(a.wind-b.wind)*appleDisplay.poseBack;
    return b;
}

typedef struct {
    Stand axle;
    const Enemy *enemy;
    float sn,cs;
} Frame;

static Color paint(const Enemy *e,Color c) {
    return e->flash ? 0xffffff : e->chill ? blend(c,ICEBLUE,.55f) : c;
}

static V pivot(const Frame *f,float x,float y,float z) {
    return in(&f->axle,x,radius+(y-radius)*f->cs+z*f->sn,z*f->cs-(y-radius)*f->sn);
}

static void rod(V a,V b,float r,float tip,int sides,Color col) {
    limb(a,b,size*r,size*tip,sides,col);
}

// One continuous six-sided section. The inner felloe is oak, under
// a black iron tire. The one replaced spoke carries a brass peg.
static void wheel(const Frame *f,int i,float turn) {
    const Stand *q=&f->axle;
    const Enemy *e=f->enemy;
    int s=2*i-1;
    float x=s*track;
    Color rim=paint(e,0x34313c),edge=paint(e,0x797b87);
    Color oak=paint(e,0xa56936),old=paint(e,0x71432e),gold=paint(e,0xffc366);
    enum { arcs=24, sections=6 };
    const float width[sections]={-.044f,.044f,.062f,.061f,-.061f,-.062f};
    const float offset[sections]={0,0,.016f,.082f,.082f,.016f};
    const Color color[sections]={rim,edge,oak,old,oak,edge};
    V prev[sections],start[sections];
    int first=nv;
#ifdef DF_REPLAY_AUDIT
    float floorGap=1;
#endif
    for (int j=0;j<=arcs;j++) {
        float a=turn+2*PI*(j%arcs)/(float)arcs;
        float dy=cosf(a),dz=sinf(a);
        V ring[sections];
        for (int l=0;l<sections;l++) {
            float r=radius-offset[l];
            ring[l]=in(q,x+width[l],radius+r*dy,r*dz);
            if (!j) start[l]=ring[l];
            if (j==arcs) ring[l]=start[l];
        }
        if (j) {
            for (int l=0;l<sections;l++) {
                int m=(l+1)%sections;
                bool join=(l==2 || l==4) && !(j%4);
                quad(prev[l],prev[m],ring[m],ring[l],join ? old : color[l]);
            }
        }
        for (int l=0;l<sections;l++) prev[l]=ring[l];
#ifdef DF_REPLAY_AUDIT
        floorGap=fminf(floorGap,ring[0].y-q->o.y);
#endif
    }
    appleMaterial(first,DFMetalwork);
    V hub=in(q,x,radius,0);
    first=nv;
    for (int j=0;j<6;j++) {
        float a=turn+PI*j/3;
        V end=in(q,x,radius+.314f*cosf(a),.314f*sinf(a));
        linkBeam(hub,end,.046f,.031f,5,j ? oak : gold);
    }
    appleMaterial(first,DFPost);
    first=nv;
    rod(in(q,x-.117f*s,radius,0),in(q,x+.09f*s,radius,0),.096f,.099f,10,rim);
    rod(in(q,x+.086f*s,radius,0),in(q,x+.121f*s,radius,0),.084f,.069f,8,edge);
    V peg=in(q,x+.068f*s,radius+.342f*cosf(turn),.342f*sinf(turn));
    rod(in(q,x+.055f*s,radius+.342f*cosf(turn),.342f*sinf(turn)),peg,.03f,.022f,5,gold);
    rod(in(q,x+.12f*s,radius,0),in(q,x+.156f*s,radius,0),.051f,.031f,6,gold);
    appleMaterial(first,DFMetalwork);
#ifdef DF_REPLAY_AUDIT
    dfHarrowTrace.hub[i]=hub;
    dfHarrowTrace.pin[i]=peg;
    dfHarrowTrace.clearance[i]=floorGap;
#endif
}

// Broad forged backs curl down to the polished soil-facing edges.
static void tooth(const Frame *f,int n) {
    float x=.32f*n;
    Color steel=paint(f->enemy,0x78899e),dark=paint(f->enemy,0x46546b);
    Color bevel=paint(f->enemy,0xdfeced);
    const float z[]={.63f,.74f,.825f,.91f,1.04f,1.20f};
    const float y[]={.555f,.455f,.31f,.195f,.125f,.076f};
    const float w[]={.076f,.069f,.06f,.062f,.071f,.005f};
    const float t[]={.06f,.063f,.049f,.04f,.032f,.004f};
    V last[4];
    for (int j=0;j<COUNT(z);j++) {
        V edge[4]={
            pivot(f,x-w[j],y[j],z[j]),pivot(f,x,y[j]+t[j],z[j]+t[j]),
            pivot(f,x+w[j],y[j],z[j]),pivot(f,x,y[j]-t[j],z[j]-t[j])
        };
        if (j) {
            quad(last[0],last[1],edge[1],edge[0],j==5 ? bevel : steel);
            quad(last[1],last[2],edge[2],edge[1],j>=4 ? bevel : dark);
            quad(last[2],last[3],edge[3],edge[2],dark);
            quad(last[3],last[0],edge[0],edge[3],steel);
        }
        for (int k=0;k<4;k++) last[k]=edge[k];
    }
    V shoe=pivot(f,x,.555f,.635f);
    rod(pivot(f,x-.087f,.555f,.635f),pivot(f,x+.087f,.555f,.635f),.103f,.103f,7,dark);
    rod(shoe,pivot(f,x,.595f,.748f),.043f,.032f,6,paint(f->enemy,0xf9bf69));
#ifdef DF_REPLAY_AUDIT
    if (!n) dfHarrowTrace.tooth=last[3];
#endif
}

static void carriage(const Frame *f) {
    const Enemy *e=f->enemy;
    Color dark=paint(e,0x443544),iron=paint(e,0x5b6072),brass=paint(e,0xe7a653);
    Color wood=paint(e,0xb57439),heart=paint(e,0x804326);
    int first=nv;
    rod(pivot(f,-.56f,radius,0),pivot(f,.56f,radius,0),.065f,.066f,8,iron);
    for (int s=-1;s<=1;s+=2) {
        V bearing=pivot(f,.285f*s,radius,0);
        rod(pivot(f,.21f*s,radius,0),pivot(f,.34f*s,radius,0),.108f,.103f,8,dark);
        rod(bearing,pivot(f,.072f*s,.68f,-.32f),.052f,.062f,6,iron);
        rod(bearing,pivot(f,.45f*s,.55f,.63f),.055f,.048f,6,iron);
        rod(pivot(f,.245f*s,radius,0),pivot(f,.29f*s,radius,0),.112f,.112f,8,brass);
    }
    appleMaterial(first,DFMetalwork);
    first=nv;
    rod(pivot(f,0,.77f,-.79f),pivot(f,0,.61f,.92f),.11f,.14f,8,wood);
    rod(pivot(f,-.758f,.55f,.63f),pivot(f,.758f,.55f,.63f),.087f,.087f,8,heart);
    for (int s=-1;s<=1;s+=2) {
        V root=pivot(f,.084f*s,.74f,-.56f),knee=pivot(f,.28f*s,1.13f,-1.02f);
        V hand=pivot(f,.368f*s,1.235f,-1.24f);
        rod(root,knee,.069f,.047f,6,heart);
        rod(knee,hand,.049f,.046f,6,wood);
        rod(hand,pivot(f,.38f*s,1.25f,-1.48f),.059f,.044f,7,paint(e,0x833c2a));
        rod(pivot(f,.118f*s,.83f,-.665f),pivot(f,.177f*s,.83f,-.665f),.038f,.034f,6,brass);
    }
    rod(pivot(f,-.226f,.995f,-.855f),pivot(f,.226f,.995f,-.855f),.036f,.036f,6,wood);
    appleMaterial(first,DFBeam);
    first=nv;
    for (int j=-2;j<=2;j++) tooth(f,j);
    appleMaterial(first,DFMetalwork);
}

static void lamps(const Frame *f,Carriage p) {
    const Enemy *e=f->enemy;
    Color dark=paint(e,0x413343),rim=paint(e,0xb36a33),gold=paint(e,0xf7bc62);
    float wake=1-curve(.36f,.7f,p.sleep);
    float tilt=.052f*p.wind-.081f*!!e->stun;
    int first=nv;
    rod(pivot(f,0,.63f,.68f),pivot(f,0,.984f,.615f),.238f,.177f,9,dark);
    for (int s=-1;s<=1;s+=2) {
        float x=.186f*s;
        rod(pivot(f,x,.785f,.58f),pivot(f,x,.8f,.89f),.147f,.156f,9,dark);
        rod(pivot(f,x,.798f,.846f),pivot(f,x,.8f,.913f),.168f,.152f,10,rim);
        rod(pivot(f,x,.80f,.898f),pivot(f,x,.80f,.936f),.137f,.129f,10,gold);
        rod(pivot(f,x,.80f,.928f),pivot(f,x,.80f,.95f),.116f,.112f,10,dark);
        rod(pivot(f,.036f*s,.85f+.043f*wake-tilt,.976f),
            pivot(f,.358f*s,.88f+.072f*wake+tilt,.91f),.047f,.037f,6,dark);
    }
    appleMaterial(first,DFMetalwork);
    if (wake<.02f) return;
    first=nv;
    for (int s=-1;s<=1;s+=2) {
        float x=.186f*s;
        float h=(.064f+.024f*p.wind)*wake;
        Color glass=e->stun ? 0x83edff : e->drive ? 0xff6529 : blend(0xffcf54,0xff702d,p.wind);
        rod(pivot(f,x,.794f-h,.939f),pivot(f,x,.794f+h,.939f),.078f,.081f,7,glass);
        rod(pivot(f,x-.014f,.794f-h*.58f,1.005f),pivot(f,x-.014f,.803f+h*.57f,1.005f),
            .033f,.026f,5,0xfff6cb);
    }
    aglow(first);
}

static void borrowedHat(const Frame *f,Carriage p,float t) {
    const Enemy *e=f->enemy;
    float nod=p.hat-.47f*p.sleep+.016f*(1-p.sleep)*sinf(t*3);
    float sn=sinf(nod),cs=cosf(nod),up=1.02f-.053f*p.sleep,z=.538f+.104f*p.sleep;
#define CAP(X,Y,Z) pivot(f,(X),up+(Y)*cs+(Z)*sn,z+(Z)*cs-(Y)*sn)
    int first=nv;
    Color sun=paint(e,0xf9cd65),straw=paint(e,0xd68c37),shade=paint(e,0x995128);
    V crown=CAP(0,.042f,0);
    for (int j=0;j<18;j++) {
        float a=PI*j/9,b=PI*(j+1)/9;
        float ha=.039f*cosf(2*a)+.019f*sinf(3*a),hb=.039f*cosf(2*b)+.019f*sinf(3*b);
        V l=CAP(.529f*sinf(a),ha,.51f*cosf(a)),r=CAP(.529f*sinf(b),hb,.51f*cosf(b));
        V u=CAP(.526f*sinf(a),ha-.046f,.505f*cosf(a)),v=CAP(.526f*sinf(b),hb-.046f,.505f*cosf(b));
        tri(l,r,crown,j%4 ? sun : paint(e,0xf4bd56));
        quad(l,u,v,r,j%4 ? straw : sun);
        tri(v,u,CAP(0,-.033f,0),shade);
#ifdef DF_REPLAY_AUDIT
        if (!j) dfHarrowTrace.brim=u;
#endif
    }
    rod(crown,CAP(0,.309f,-.043f),.312f,.216f,13,straw);
    rod(CAP(0,.256f,-.034f),CAP(0,.327f,-.045f),.241f,.203f,13,sun);
    appleMaterial(first,DFStraw);
    rod(CAP(0,.049f,0),CAP(0,.155f,-.02f),.319f,.281f,13,paint(e,0xb73129));
    rod(CAP(0,.123f,-.014f),CAP(0,.155f,-.019f),.30f,.287f,13,paint(e,0xef5940));
    V knot=CAP(-.238f,.091f,.181f);
    rod(knot,CAP(-.36f,.153f,.082f),.032f,.076f,6,paint(e,0xd9353a));
    rod(knot,CAP(-.183f,.145f,.304f),.036f,.064f,6,paint(e,0xec5840));
    rod(knot,CAP(-.284f,.112f,.242f),.058f,.047f,7,sun);
#undef CAP
}

static void daisies(const Stand *q,float open) {
    if (open<.025f) return;
    for (int j=0;j<7;j++) {
        float a=2.4f*j,r=.71f+.24f*sinf(3.9f*j);
        float x=r*sinf(a),z=.19f+r*cosf(a),h=open*(.225f+.058f*cosf(7.5f*j));
        part(q,(V){x,0,z},(V){x,h,z},.014f,.012f,4,0x5a8a4e);
        for (int k=0;k<6;k++) {
            float b=PI*k/3+a,dx=.094f*open*sinf(b),dz=.094f*open*cosf(b);
            quad(in(q,x,h,z),in(q,x+.67f*dx-.28f*dz,h+.009f,z+.67f*dz+.28f*dx),
                 in(q,x+dx,h+.023f,z+dz),in(q,x+.67f*dx+.28f*dz,h+.009f,z+.67f*dz-.28f*dx),0xfffcf4);
        }
        part(q,(V){x,h,z},(V){x,h+.026f*open,z},.037f*open,.023f*open,6,0xffbc36);
    }
}

void dfHarrowDraw(const Game *g,const Enemy *e,V ground,float yaw,float rest,float t) {
    Carriage p;
    if (current(g)) p=sample();
    else {
        const Encounter *home=encounters+HOLLOW_FOES+OLD_HARROW;
        if (g && e->fading) rest=1-e->fading/(float)STILL_TICKS;
        p=pose(e,rest,g && e->fading ? lastCorner(g,e) : (Point){home->x,home->z});
        if (!g) p.heading=yaw;
    }
    Frame f={{ground,sinf(p.heading),cosf(p.heading),size,1},e,sinf(p.pitch),cosf(p.pitch)};
#ifdef DF_REPLAY_AUDIT
    int begin=nv;
    dfHarrowTrace=(DFHarrowTrace){.center=pivot(&f,0,radius,0),.yaw=p.heading,.sleep=p.sleep};
#endif
    wheel(&f,0,p.roll[0]);
    wheel(&f,1,p.roll[1]);
    carriage(&f);
    lamps(&f,p);
    borrowedHat(&f,p,t);
    if (e->stun && !e->fading && e->hp>0) {
        for (int j=0;j<9;j++) {
            float a=j*2.4f+t*2.3f,y=1.49f+.088f*sinf(t*6+j);
            V root={.57f*sinf(a),y,.44f+.51f*cosf(a)};
            part(&f.axle,root,(V){root.x+.14f,y+.092f,root.z+.054f},.022f,.012f,4,0xffdd72);
        }
    }
    daisies(&f.axle,curve(.51f,1,p.sleep));
#ifdef DF_REPLAY_AUDIT
    dfHarrowTrace.faces=(nv-begin)/3;
#endif
}
