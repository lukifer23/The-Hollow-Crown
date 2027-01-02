// The three guests on the broken ferry and their relatives on the salt pans.
// Positive local X runs toward the spout. Every step uses the game's signed
// distance along that axis, including when the crab backs away from the player.
#include "DFKettles.h"
#include "dungeon.h"
#include "pelt.h"
#include "DFFigures.h"
#include "DFMaterials.h"

enum {
    KBody,KFace,KSocket0,KSocket1,KLens0,KLens1,
    KArm0,KArm1,KHand0,KHand1,KTip0,KTip1,
    KThigh0,KThigh1,KThigh2,KThigh3,KThigh4,KThigh5,
    KShin0,KShin1,KShin2,KShin3,KShin4,KShin5,
    KToe0,KToe1,KToe2,KToe3,KToe4,KToe5,KPot,KLid
};
enum {
    KInk,KShadow,KRust,KRed,KOrange,KPeach,KMilk,KCream,KSea,KSky,KWhite,
    KClay,KBlue,KGlaze,KEnamel,KBrass,KGold,KSun,KDyes
};
_Static_assert(KLid<MAX_JOINTS && KDyes<=MAX_PAINTS,"Kettle crab rig");
#include "DFKettles.inc"

#ifdef DF_REPLAY_AUDIT
DFKettleTrace dfKettleTrace;
DFLampTrace dfLampTrace;
DFCrabTrace dfShoreTrace;
#endif

static void dye(Rig *r,Color glaze) {
    static const uint8_t finish[MAX_PAINTS]={
        [KInk]=DFJewel,[KWhite]=DFJewel,[KSea]=DFJewel,[KSky]=DFJewel,
        [KRed]=DFScute,[KOrange]=DFScute,[KGlaze]=DFGlaze,[KEnamel]=DFGlaze,
        [KBlue]=DFGlaze,[KBrass]=DFBrass,[KGold]=DFBrass
    };
    const Color paint[]={
        0x19142e,0x581c37,0xb73632,0xe64a35,0xfc8441,0xffbf70,0xffefbc,0xffe7a1,
        0x177b91,0x79f8ed,0xfffced,0x8d3c32,0x193756,glaze,shade(glaze,.82f),
        0xc17720,0xffbd44,0xffe588
    };
    _Static_assert(COUNT(paint)==KDyes,"Kettle crab paints");
    paintRig(r,paint,KDyes);
    r->finish=finish;
}

static V delta(V a,V b) { return add(a,b,-1); }

// Bones authored along Z. The same endpoint starts the following
// segment. The transverse radii stay constant as the joint bends.
static void bone(Joint *j,const Joint *base,V a,V b) {
    V spine=delta(b,a),axis=unit(spine);
    V u=unit(cross3((V){0,0,1},axis));
    *j=(Joint){transform(base,a),vector(base,u),
               vector(base,cross3(axis,u)),vector(base,spine)};
}

typedef struct {
    float t,phase,pace,lift,tuck,call,tip,wave,peek,sigh;
    int guest;
} Scuttle;

static void steps(Joint *p,const Joint *base,Scuttle c) {
    for (int i=0;i<6;i++) {
        int k=i/2;
        float side=i%2 ? 1 : -1;
        float f=.5f+c.phase/PI+((k+i)&1);
        f-=2*floorf(f*.5f);
        // One planted tripod travels exactly .31 body lengths during
        // half a turn of the clock. Lift the other off the wet sand.
        float swing=clamp(f-1,0,1);
        float up=sinf(PI*swing);
        float x=(fabsf(f-1)-.5f)*.31f;
        if (swing>0) x=.31f*(swing-sinf(2*PI*swing)/PI-.5f);
        V hip={.169f*side,.217f+c.lift,.153f-.196f*k};
        float reach=k==1 ? .579f : .522f;
        float fold=c.guest<0 ? 0 : c.tuck;
        bool hiding=c.guest==1 && c.tip>0;
        if (c.guest==2 && c.tip>0) {
            // One knee, a pause, then the other. Keep the remaining
            // legs planted until the first tripod can bear weight.
            float start=(k+i)&1 ? .54f : .055f;
            start+=.026f*k;
            fold=easy(start,start+.31f,c.tip)*(1-easy(1,1.47f,c.tip));
            up=sinf(PI*fold);
        } else if (hiding) {
            float pause=((k+i)&1)*.308f;
            fold=easy(pause,pause+.674f,c.tuck);
            up=sinf(PI*fold);
        }
        // Stride already represents distance. Scaling it by the
        // smoothing envelope makes planted toes skate on start/stop.
        V toe={side*(reach-.19f*fold)+x,
               (.104f*c.pace+.054f*fold)*up,.255f-.307f*k+.039f*fold*(k-1)};
        V ankle=addV(toe,(V){-.071f*side,.116f,.019f*(k-1)});
        if (hiding) {
            // The little cup sits over the folded legs. Draw the
            // toes inside the foot ring while they are still raised.
            V rest={side*(k==1 ? .226f : .204f),0,-.016f-.101f*k};
            hip=between3(hip,(V){side*.133f,hip.y,.019f-.125f*k},c.tuck);
            toe=between3(toe,rest,fold);
            ankle=between3(ankle,(V){side*.181f,.125f,rest.z},fold);
        }
        V span=delta(ankle,hip);
        // The paired links form an arch in the plane of the foot.
        // A floor for the height keeps the knee on its own side of
        // the line at full extension.
        V direction=unit(span);
        V arch=unit(delta((V){0,1,0},scaleV(direction,direction.y)));
        float lift=sqrtf(fmaxf(.004f,.277f*.277f-.25f*dot3(span,span)));
        V knee=addV(between3(hip,ankle,.5f),scaleV(arch,lift));
        bone(p+KThigh0+i,base,hip,knee);
        bone(p+KShin0+i,base,knee,ankle);
        bone(p+KToe0+i,base,ankle,toe);
#ifdef DF_REPLAY_AUDIT
        {
            DFCrabTrace *tr=c.guest<0 ? &dfShoreTrace : &dfKettleTrace.crab[c.guest];
            tr->hip[i]=p[KThigh0+i].pos;
            tr->knee[i]=p[KShin0+i].pos;
            tr->ankle[i]=p[KToe0+i].pos;
            tr->toe[i]=transform(p+KToe0+i,(V){0,0,1});
            tr->fold[i]=fold;
        }
#endif
    }
}

#ifdef DF_REPLAY_AUDIT
void dfTestShoreStep(const Joint *base,float phase,float pace,float tuck) {
    Joint pose[MAX_JOINTS];
    Scuttle c={.guest=-1,.phase=phase,.pace=pace,.tuck=tuck,.lift=-.064f*tuck};
    steps(pose,base,c);
}
#endif

// Tilt and blink each eye about its own center. Pin's stalks disappear
// under the foot before the two small sockets look out of the spout.
static void faceAndClaws(Joint *p,const Joint *base,Scuttle c) {
    float t=c.t;
    p[KBody]=*base;
    p[KBody].pos=addV(base->pos,scaleV(base->y,c.lift));
    float hide=c.guest==1 && c.tip>0 ? c.tuck : 0;
    if (hide>0) {
        // Turn under the lip as the house comes down, keeping the
        // round belly clear of the front and the planks.
        float curl=easy(.04f,.86f,hide);
        p[KBody].pos=addV(p[KBody].pos,scaleV(base->z,-.097f*curl));
        p[KBody].x=scaleV(base->x,1-.28f*curl);
        p[KBody].z=scaleV(base->z,1-.48f*curl);
    }
    float attention=.079f*sinf(t*1.763f)*(1-c.tuck)-.16f*c.wave;
    rotateJoint(p+KFace,p+KBody,(V){0,.286f,.196f},
                .143f*c.tuck-.135f*c.call,attention,.066f*sinf(t*2.274f));
    Joint *face=p+KFace;
    face->pos=addV(face->pos,vector(base,(V){0,-.048f*c.tuck,-.078f*c.tuck}));
    if (hide>0) {
        float curl=easy(.01f,.59f,hide);
        face->pos=addV(face->pos,vector(base,(V){0,-.087f*curl,-.214f*easy(.32f,.9f,hide)}));
        face->y=scaleV(face->y,1-.23f*curl);
    }
    for (int i=0;i<2;i++) {
        float s=i ? 1 : -1;
        float wave=i==0 ? c.wave : 0;
        float swivel=.084f*sinf(t*2.226f+i*.41f)+.118f*c.call;
        Joint *socket=p+KSocket0+i;
        rotateJoint(socket,face,(V){s*.107f,.399f,.306f},swivel*.5f,0,
                    -.075f*s+.08f*sinf(t*2.21f+i*.53f));
        V center={s*.162f,.625f,.384f};
        V root=transform(face,(V){s*.107f,.399f,.306f});
        if (c.peek>0) {
            // Both eyes still face the player once above the rim.
            V rim=transform(p+KPot,(V){.69f,.586f,0});
            root=addV(rim,scaleV(base->x,s*.037f));
            V end=transform(p+KPot,(V){.624f+.116f*c.peek,.50f+.336f*c.peek,0});
            V target=addV(end,scaleV(base->x,s*(.033f+.077f*c.peek)));
            float size=.14f+.71f*c.peek;
            socket->x=scaleV(base->x,size);
            socket->y=scaleV(base->y,size);
            socket->z=scaleV(base->z,size);
            socket->pos=delta(target,vector(socket,center));
        }
        float shut=clamp(1-12*fabsf(remainderf(t,3.73f)),0,.98f);
        shut=fmaxf(shut,.72f*c.sigh);
        Joint *lens=p+KLens0+i;
        *lens=*socket;
        V old=transform(socket,center);
        // Stretch only the tapered stalk. Keep the socket and the
        // pupil round even when the eyes look in opposite directions.
        float radius=sqrtf(dot3(socket->y,socket->y))*.047f;
        limb(root,old,radius,radius*.76f,7,0xf88942);
        lens->y=scaleV(lens->y,1-shut);
        lens->pos=delta(old,vector(lens,center));
        float settle=c.tuck*(1-wave);
        V shoulder={s*.2f,.244f,.124f},elbow={s*.409f,.287f,.395f};
        // The big claw waves toward the next guest. Turn the whole
        // arm first, then uncurl the outside finger at the end.
        rotateJoint(p+KArm0+i,p+KBody,shoulder,-.167f*c.call-.036f*settle-.713f*wave,
                    s*(-.406f*settle+.17f*c.call+.519f*wave),-wave*(.172f+.35f*sinf(t*16)));
        Joint *arm=p+KArm0+i;
        if (hide>0) arm->pos=addV(arm->pos,vector(base,(V){-.151f*s*hide,-.067f*hide,-.316f*hide}));
        rotateJoint(p+KHand0+i,arm,elbow,-.138f*sinf(t*3.6f+i*2.24f)-.197f*c.call-.66f*wave,
                    s*(.492f+.344f*wave-.16f*settle),.29f*wave*sinf(t*16+1.7f));
        rotateJoint(p+KTip0+i,p+KHand0+i,(V){.406f*s,.411f,.489f},
                    -.25f-.13f*sinf(t*4.83f+i*2.33f)-.20f*c.call-.203f*wave,0,0);
#ifdef DF_REPLAY_AUDIT
        if (c.guest>=0) {
            DFCrabTrace *tr=&dfKettleTrace.crab[c.guest];
            tr->eyes[i]=old;
            tr->palm[i]=transform(p+KHand0+i,(V){s*.407f,.34f,.493f});
            tr->lift=c.lift;
            tr->call=c.wave;
            tr->peek=c.peek;
        }
#endif
    }
}

static void lid(Rig *r,int number,float angle) {
    rotateJoint(r->pose+KLid,r->pose+KPot,(V){-.227f,.533f,0},0,0,angle);
#ifdef DF_REPLAY_AUDIT
    if (number) {
        dfKettleTrace.seen[number]++;
        dfKettleTrace.lid[number]=angle;
        dfKettleTrace.pot[number]=r->pose[KPot];
    }
#endif
}

#ifdef DF_REPLAY_AUDIT
// Conservative clearance inside the lower wall of the shell. The
// smallest profile has twelve sides. Account for the flats and the
// quantization of both meshes. Exclude the two eyes above the spout.
static float foldedClearance(const Rig *r,const Model *m) {
    static const Point profile[]={
        {0,.245f},{.008f,.293f},{.047f,.306f},{.091f,.364f},
        {.183f,.406f},{.321f,.404f},{.395f,.367f},{.471f,.299f},{.492f,.254f},{.54f,.238f}
    };
    V raw[1024];
    const Joint *pot=r->pose+KPot;
    float size=sqrtf(dot3(pot->y,pot->y)),room=1;
    modelVertices(r,m,raw);
    for (int k=0;k<m->count;k++) {
        int j=m->points[k].joint;
        if (j>=KSocket0 && j<=KLens1) continue;
        V v=delta(raw[k],pot->pos);
        float y=v.y/size;
        if (y<0 || y>.54f) continue;
        for (int i=1;i<COUNT(profile);i++) {
            Point a=profile[i-1],b=profile[i];
            if (y>b.x) continue;
            float limit=a.z+(b.z-a.z)*(y-a.x)/(b.x-a.x);
            room=fminf(room,.965f*limit*size-dist(v.x,v.z));
            break;
        }
    }
    return room;
}
#endif

static void show(Rig *r,const Scuttle *crab,bool fine) {
    static const Model *const parts[][2]={
        {&dfTeaHouseSmall,&dfTeaHouse},{&dfTeaCrabSmall,&dfTeaCrab},
        {&dfTeaPincersSmall,&dfTeaPincers},{&dfTeaLegsSmall,&dfTeaLegs}
    };
    int count=crab ? COUNT(parts) : 1,blocks=0;
    for (int i=0;i<count;i++)
        blocks+=(parts[i][fine]->triangles+DFLinearFaces-1)/DFLinearFaces;
    // Retained figures share the shadow and color poses. The compact
    // kit still draws on the ordinary stream if batching is unavailable.
    if (!dfFigureBeginLinear(r,DFCarved,blocks)) fine=false;
    for (int i=0;i<count;i++) {
        drawModel(r,parts[i][fine]);
#ifdef DF_REPLAY_AUDIT
        dfKettleTrace.faces+=parts[i][fine]->triangles;
        if (i && crab->peek==1)
            dfKettleTrace.clearance=fminf(dfKettleTrace.clearance,foldedClearance(r,parts[i][fine]));
#endif
    }
    dfFigureEnd();
}

bool dfShoreCrab(const Joint *base,float time,float phase,float pace,float size,float call,float tuck) {
    float pixels=dfFigurePixels(addV(base->pos,scaleV(base->y,.51f)),size,size);
    if (pixels<31) return false;
    Rig r={0};
    dye(&r,0x28898c);
    Scuttle c={.t=time,.phase=phase,.pace=pace,.call=call,.tuck=tuck,.guest=-1};
    c.lift=.009f*sinf(time*2.15f)+.026f*pace*fabsf(sinf(phase))-.064f*tuck;
    rotateJoint(r.pose+KPot,base,(V){0},.044f*sinf(time*1.88f)+.14f*tuck,
                0,.073f*pace*sinf(phase));
    r.pose[KPot].pos=transform(base,(V){0,.298f+c.lift,-.117f});
    lid(&r,0,.227f*call*(.5f+.5f*sinf(time*27.f)));
    steps(r.pose,base,c);
    faceAndClaws(r.pose,base,c);
    show(&r,&c,pixels>106 && dfFigureFits(base->pos,1,0));
    return true;
}

// The brass foot bears at this height on the back. The new house
// retains its actual size on the shelf and later on a smaller crab.
static float gauge(int n) {
    static const float sizes[]={0,.378f,.514f,.682f,.835f};
    return sizes[n];
}


// The last house is Pin's kettle. The cord runs from the tip of the
// mast to the very same bail that carried it off the bench.
static V endSeat(V center) {
    return addV(center,(V){2.825f,2.647f,2.70f});
}
static const float shelfYaw=.385f;

void dfKettleLamp(const Game *g,float t,V center,Color glaze,float range) {
    V top=addV(center,(V){2.521f,4.815f,1.544f});
    limb(addV(center,(V){1.603f,5.314f,-1.036f}),top,.064f,.033f,6,0xd59c55);
    bool lighting=g->page==POTTERY && g->clay.mode==LIGHT_FEAST && g->clay.step;
    bool calm=g->opt.steady || appleDisplay.reduceMotion;
    float age=DFLampTicks;
    if (lighting && !calm) age-=renderFlash(g->clay.flash);
    float hook=easy(0,10,age),rise=easy(10,44,age),travel=easy(26,54,age),warm=easy(33,52,age);
    V bench=endSeat(center),foot=between3(bench,top,travel);
    foot.y=bench.y+(top.y-.866f-bench.y)*rise;
    foot.x+=.203f*sinf(PI*rise);
    float swing=calm ? 0 : .029f*sinf(2.64f*t)*travel;
    float angle=shelfYaw+(1.29f-shelfYaw)*travel+swing;
    Joint base;
    rootJoint(&base,foot,angle,gauge(1));
    V hung={0,.844f,0};
    Rig r={0};
    dye(&r,glaze);
    rotateJoint(r.pose+KPot,&base,hung,swing,0,-.158f*sinf(2*PI*travel));
    V tie=transform(r.pose+KPot,hung);
    V knot=between3(top,tie,hook);
    if (hook>.009f) {
        V bob=addV(knot,(V){0,.062f*hook,0});
        limb(top,bob,.014f,.014f,6,0x613b37);
        limb(bob,knot,.031f,.024f,7,0xe4a23b);
    }
    float pulse=calm ? 0 : sinf(t*4.12f);
    lid(&r,0,warm*(.166f+.013f*pulse));
    pigment(&r,KSky,mixed(0x79f8ed,0xffdc55,warm));
    pigment(&r,KBlue,mixed(0x193756,0xff9f3a,warm));
    if (warm>0) {
        V wick=transform(r.pose+KPot,(V){.068f,.522f,0});
        int first=nv;
        taper(wick.x,wick.y,wick.z,.064f,.059f,warm*.021f,10,0xffe177);
        if (range<12) {
            // A warm point in each diamond of Pin's old blue slip.
            // These lean with the vessel, even on the swinging line.
            for (int i=0;i<8;i++) {
                float a=i*PI*.25f;
                const Joint *b=r.pose+KPot;
                float w=.126f*warm;
                V low=transform(b,(V){.421f*sinf(a),.332f-w*.415f,.421f*cosf(a)});
                V high=transform(b,(V){.415f*sinf(a),.332f+w*.415f,.415f*cosf(a)});
                V left=transform(b,(V){.419f*sinf(a-w),.332f,.419f*cosf(a-w)});
                V right=transform(b,(V){.419f*sinf(a+w),.332f,.419f*cosf(a+w)});
                quad(low,right,high,left,0xffed8f);
            }
        }
        appleMaterial(first,DFKiteLight);
        if (range<16) {
            float strength=warm*(1-.39f*day)*(1+.048f*pulse);
            dfFXLight(wick.x,wick.y,wick.z,2.92f,0xffb73b,1.39f*strength);
            dfFXFlare(wick.x,wick.y,wick.z,.57f,0xffbd57,.68f*strength);
        }
    }
    show(&r,NULL,range<11 && dfFigureFits(foot,1,0));
#ifdef DF_REPLAY_AUDIT
    dfLampTrace=(DFLampTrace){r.pose[KPot],knot,age,warm};
#endif
}

static void tackle(const Joint *pot,float u) {
    if (u<=0 || u>=1) return;
    V eyelet=transform(pot,(V){0,.844f,0});
    V grip=eyelet;
    grip.y+=1.85f*(1-easy(0,.115f,u)+easy(.84f,1,u));
    V bob=addV(grip,(V){0,.113f,0});
    V top=addV(bob,(V){0,1.89f,0});
    limb(top,bob,.011f,.011f,6,0x9c5a32);
    limb(bob,addV(bob,(V){0,.067f,0}),.027f,.022f,7,0xf7b449);
    for (int i=-1;i<=1;i+=2) {
        V catch=transform(pot,(V){.076f*i,.844f,0});
        catch.y+=grip.y-eyelet.y;
        limb(catch,bob,.014f,.011f,6,0x8e4829);
    }
}

static Joint transfer(int n,V seat,float yaw,V bench,float u,bool take) {
    float width=gauge(n);
    float v=take ? 1-u : u;
    float rise=easy(.115f,.37f,v),lower=1-easy(.63f,.84f,v);
    float slide=easy(.22f,.75f,v),away=rise*lower;
    V pos=between3(seat,bench,slide);
    // Two separate lines. The old house crosses behind the cups.
    // The incoming one passes outboard of the waiting guests.
    float path=take ? .725f : -.975f;
    if (n==4) path=.357f;
    pos.x+=path*away;
    pos.y+=(take ? .365f : .595f)*away;
    float angle=yaw+(shelfYaw-yaw)*slide;
    angle+=away*(take ? -.11f : .17f);
    if (!take) angle-=.353f*easy(.54f,.69f,v)*(1-easy(.81f,.97f,v));
    Joint root,house;
    rootJoint(&root,pos,angle,width);
    rotateJoint(&house,&root,(V){0,.844f,0},-.068f*away,.0f,
                (take ? -.111f : .132f)*sinf(2*PI*slide));
    return house;
}

void dfKettleTable(const Game *g,float time,V center,const Color colors[5]) {
    static const float sizes[]={.643f,.462f,.81f};
    static const float turns[]={-.364f,-.109f,.361f};
    const Pottery *c=&g->clay;
    const Save *p=&g->p;
    bool close=g->page==POTTERY && c->mode!=THROW_POT;
    bool trading=close && c->mode==SHARE_POTS;
    bool calm=g->opt.steady || appleDisplay.reduceMotion;
    bool receipt=trading && c->step;
    float age=receipt ? dfKettleAge(g)-appleDisplay.ride.flash : (float)DFKettleEnd;
    float u=clamp(age/(float)DFKettlePass,0,1);
    int free=4-tradedPots(p);
    V bench=endSeat(center);
    Joint empty;
    rootJoint(&empty,bench,shelfYaw,gauge(free));
#ifdef DF_REPLAY_AUDIT
    dfKettleTrace=(DFKettleTrace){.age=age,.clearance=1};
#endif
    bool fine=close ? dfFigureFits(center,1,0) : dfFigurePixels(bench,2.85f,.6f)>93;
    for (int i=0;i<3;i++) {
        float r=sizes[i],t=time+2.046f*i;
        int number=roomFor(p,i);
        bool selected=trading && c->row==i;
        bool moving=selected && receipt;
        V at=addV(center,(V){2.656f,2.645f,.84f+1.024f*(i-1)});
        Joint base;
        float turn=PI*.5f+turns[i];
        rootJoint(&base,at,turn,r);
        Scuttle a={.t=t,.call=.09f+.058f*sinf(3*t),.guest=i};
        if (selected && c->message) a.tuck=.56f;
        else if (selected) a.call=.65f;
        if (!close && (p->borrowers&HULL_LIT) && localMinute(p)<420) a.tuck=.89f;
        if (moving && !calm) {
            float lift=easy(.115f,.354f,u)*(1-easy(.62f,.862f,u));
            a.call=.65f+.23f*lift;
            if (i==2) {
                a.tip=age/82;
                a.tuck=.67f*easy(6,65,age)*(1-easy(89,121,age));
                a.sigh=easy(59,75,age)*(1-easy(76,112,age));
            } else if (i==0) a.wave=easy(55,72,age)*(1-easy(103,121,age));
            else {
                a.tip=age;
                a.tuck=easy(35,63,age)*(1-easy(105,124,age));
                a.peek=easy(64,76,age)*(1-easy(96,105,age));
            }
        }
        a.lift=.009f*sinf(t*2.15f)-.071f*a.tuck-.042f*a.sigh;
        V seat=transform(&base,(V){0,.30f+a.lift,-.117f});
        float houseYaw=turn+.051f*sinf(t);
        if (moving && !calm && i==1) {
            // Stay up until the eyes are below the lip.
            seat.y+=r*(.237f*sinf(PI*a.tuck)-.222f*easy(.5f,1,a.tuck));
            houseYaw-=a.tuck*.67f;
        }
        Rig rig={0};
        dye(&rig,colors[number]);
        if (moving && u<1) {
            // The save already contains the new owner. Draw that pot
            // heading in and the old number leaving in the same frame.
            rig.pose[KPot]=transfer(number,seat,houseYaw,bench,u,true);
            empty=transfer(free,seat,houseYaw,bench,u,false);
            tackle(rig.pose+KPot,u);
            tackle(&empty,u);
        } else rootJoint(rig.pose+KPot,seat,houseYaw,gauge(number));
        float rattle=calm ? 0 : .072f*a.call*(.5f+.5f*sinf(t*19));
        if (moving) rattle*=easy(.838f,.971f,u);
        lid(&rig,number,rattle+.17f*a.sigh);
        faceAndClaws(rig.pose,&base,a);
        steps(rig.pose,&base,a);
        taper(at.x,at.y-.003f,at.z,r*.344f,r*.36f,.005f,16,0x552d34);
        if (selected) dais(at.x,at.y+.005f,at.z,r*.706f,.028f,28,SUNLIT);
        show(&rig,&a,fine);
        stats.actors++;
    }
    if (close && potGlaze(p) && (trading || !(p->borrowers&HULL_LIT))) {
        Rig spare={0};
        dye(&spare,colors[free]);
        spare.pose[KPot]=empty;
        lid(&spare,free,0);
        show(&spare,NULL,fine);
    }
}
