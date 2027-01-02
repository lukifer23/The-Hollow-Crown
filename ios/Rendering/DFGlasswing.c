#include "DFPatrol.h"
#include "DFFigures.h"
#include "DFEffects.h"
#include "DFMaterials.h"
#include "pelt.h"

enum {
    FChest,FHead,FPod,FFan,FEye0,FEye1,FFeel0,FFeel1,FWing0,FWing1,FWrist0,FWrist1,
    FCape0,FCape1,FHeel0,FHeel1,FLeg0,FLeg1,FLeg2,FLeg3,FLeg4,FLeg5,
    FHook0,FHook1,FHook2,FHook3,FHook4,FHook5,FKey,FFlag0,FFlag1,
    // The two tin frames use this set of links for ribbons instead.
    FRibbon0=FLeg0,FRibbon1,FRibbon2,FRibbon3,FRibbon4,FRibbon5,
    FRibbon6,FRibbon7,FRibbon8,FRibbon9,FRibbon10,FRibbon11
};
enum {
    FMidnight,FDark,FShade,FVelvet,FShale,FDown,FRuff,FBlush,FBorder,FFringe,FSilk,FAqua,FCrest,
    FCopper,FBrass,FSun,FHoney,FCharge,FEyeGlass,FShine,FTints
};
_Static_assert(FFlag1<MAX_JOINTS && FRibbon11<FKey && FTints<=MAX_PAINTS,"glasswing rig");
#include "DFGlasswing.inc"

#ifdef DF_REPLAY_AUDIT
DFFlareTrace dfFlareTrace[3];
#endif

static float ease(float a,float b,float x) {
    float u=clamp((x-a)/(b-a),0,1);
    return u*u*(3-2*u);
}

typedef struct {
    float heading,lean,bank,wind,kick,flash,fall,fold;
} WingPose;
typedef struct {
    WingPose before,now;
    Point spot;
    int attacks,age;
    bool active;
} WingClock;
static struct {
    int tick,slot,area;
    bool active;
    WingClock clock[3];
} wingbeats;

static bool fired(const Game *g,int id) {
    for (int i=0;i<PROJECTILES;i++) {
        const Missile *b=g->fight.shots+i;
        if (b->owner==id && b->left>0 && b->x==b->origin.x && b->z==b->origin.z) return true;
    }
    return false;
}

static void advance(WingClock *p,const Game *g,int id,bool same) {
    const Enemy *e=g->enemy+id;
    if (e->hp<=0 && !e->fading) {
        p->active=false;
        return;
    }
    bool linked=same && p->active && dist(e->x-p->spot.x,e->z-p->spot.z)<.33f;
    int age=linked && p->age>=0 && p->age<21 ? p->age+1 : -1;
    // A canceled warning or a full shot pool must never produce a kick.
    if (e->wind || e->fading) age=-1;
    else if (linked && p->attacks!=e->attacks && fired(g,id)) age=0;
    float wind=e->wind ? ease(0,29,e->windLength-e->wind) : 0;
    float kick=age>=0 ? ease(0,6,age)*(1-ease(6,21,age)) : 0;
    float settle=e->wind ? ease(0,13,14-e->wind) : age>=0 ? 1-ease(0,12,age) : 0;
    WingPose s={.heading=e->wind ? e->aim : e->yaw,.wind=wind,.kick=kick,.flash=clamp(e->flash*.1f,0,1),
                .fall=e->fading ? 1-e->fading/(float)STILL_TICKS : 0,.fold=settle};
    if (linked) {
        WingPose a=p->now;
        float turn=remainderf(s.heading-a.heading,2*PI);
        float dx=e->x-p->spot.x,dz=e->z-p->spot.z;
        float side=dx*cosf(a.heading)-dz*sinf(a.heading);
        float forward=dx*sinf(a.heading)+dz*cosf(a.heading);
        // The kites cross the ring in opposing figure eights. Bank into
        // actual lateral travel, then square up on the painted line.
        float bank=clamp(-4.2f*side-.23f*turn,-.427f,.427f);
        float lean=clamp(3.8f*forward,-.221f,.267f);
        s.bank=a.bank+clamp((bank-a.bank)*.21f,-.051f,.051f);
        s.lean=a.lean+clamp((lean-a.lean)*.19f,-.054f,.054f);
        float limit=e->wind ? .18f : .129f;
        s.heading=a.heading+clamp(turn*(e->wind ? .51f : .239f),-limit,limit);
        s.flash=a.flash+clamp(s.flash-a.flash,-.127f,.211f);
        s.wind=a.wind+clamp(s.wind-a.wind,-.098f,.082f);
        s.fold=a.fold+clamp(s.fold-a.fold,-.113f,.128f);
        s.kick=a.kick+clamp(s.kick-a.kick,-.198f,.283f);
    }
    p->before=linked ? p->now : s;
    p->now=s;
    p->spot=(Point){e->x,e->z};
    p->attacks=e->attacks;
    p->age=age;
    p->active=true;
}

void dfGlassAdvance(const Game *g) {
    if (!g || g->page<PLAY || (g->p.area!=FIELD && g->p.area!=TRAINING)) {
        wingbeats.active=false;
        return;
    }
    bool same=wingbeats.active && wingbeats.slot==g->slot && wingbeats.area==g->p.area;
    if (same && wingbeats.tick==g->poseTime) return;
    bool linked=same && wingbeats.tick+1==g->poseTime;
    wingbeats.tick=g->poseTime;
    wingbeats.area=g->p.area;
    wingbeats.slot=g->slot;
    wingbeats.active=true;
    const int ids[]={WOOD_MOTH,PEAL,CHIME_KITE};
    for (int i=0;i<COUNT(ids);i++) {
        WingClock *p=wingbeats.clock+i;
        if (encounters[ids[i]].area!=g->p.area) p->active=false;
        else if (linked && p->active && g->page!=PLAY) p->before=p->now;
        else advance(p,g,ids[i],linked);
    }
}

static WingPose sample(const WingClock *p,float back) {
    WingPose s=p->now;
#define FROM(field) s.field+=(p->before.field-s.field)*back
    FROM(heading); FROM(lean); FROM(bank); FROM(wind);
    FROM(kick); FROM(flash); FROM(fall); FROM(fold);
#undef FROM
    return s;
}

static void dye(Rig *r,const Enemy *e,int id,WingPose s,float shimmer) {
    static const uint8_t silk[MAX_PAINTS]={
        [FVelvet]=DFCaseVelvet,[FDown]=DFFleece,[FRuff]=DFFleece,[FBlush]=DFGlaze,
        [FSilk]=DFGlaze,[FAqua]=DFGlaze,[FCrest]=DFGlaze,[FCopper]=DFBrass,[FBrass]=DFBrass,
        [FSun]=DFBrass,[FCharge]=DFJewel,[FEyeGlass]=DFJewel
    };
    static const uint8_t tin[MAX_PAINTS]={
        [FDark]=DFSteel,[FShade]=DFSteel,[FDown]=DFBrass,[FRuff]=DFBrass,
        [FBlush]=DFGlaze,[FSilk]=DFCloth,[FVelvet]=DFCloth,[FBorder]=DFBrass,
        [FCopper]=DFBrass,[FBrass]=DFBrass,[FSun]=DFBrass,[FCharge]=DFJewel,[FEyeGlass]=DFJewel
    };
    Color c[]={0x16173c,0x2e214c,0x512e69,0x874aa6,0xbba2fb,0xe379ad,0xffc0c3,
               0xe266aa,0x382453,0x9e5aa2,0x9563cb,0x68d9ed,0xd49df9,
               0xb05938,0xe6964b,0xffce62,0xffe588,0xffcb61,0x8bfbec,0xfffeed};
    _Static_assert(COUNT(c)==FTints,"Flare paints");
    if (id==WOOD_MOTH) {
        c[FSilk]=mixed(c[FSilk],0x63cee6,shimmer*.38f);
        c[FAqua]=mixed(c[FAqua],0xc8fcff,shimmer*.33f);
    } else {
        bool left=id==PEAL;
        c[FShade]=0x563a52;
        c[FDark]=0x272549;
        c[FBorder]=0x753a3c;
        c[FFringe]=0xffeda5;
        c[FSilk]=left ? 0xf54763 : 0x2bbcec;
        c[FAqua]=left ? 0xffa0a0 : 0xc3ffff;
        c[FVelvet]=left ? 0x911f42 : 0x31378d;
        c[FBlush]=left ? 0xcc295c : 0x3654ca;
        c[FCrest]=0xffcc40;
        c[FDown]=0xd07725;
        c[FRuff]=0xffcf64;
    }
    if (e->wind) {
        c[FCrest]=0xff7539;
        c[FEyeGlass]=0xff9953;
        c[FCharge]=mixed(0xff5a29,0xfff6b1,s.wind);
    }
    if (e->flash && !e->fading) {
        for (int i=FDark;i<=FBlush;i++) c[i]=mixed(c[i],0xfff9ea,.63f);
    }
    if (e->fading) c[FCharge]=c[FEyeGlass]=0x2b2542;
    paintRig(r,c,COUNT(c));
    r->finish=id==WOOD_MOTH ? silk : tin;
}

// The first edge belongs to the spar. Thread five unchanging lengths and
// the brass point back from it. As the lower wing skims the floor the
// ribbon streams out behind it instead of stretching or clipping away.
static void pennant(Joint *p,int i,WingPose s,float beat,float t,float floorY) {
    float side=i ? 1 : -1;
    Joint *b=p+FRibbon0+i*6;
    b[0]=p[FHeel0+i];
    V bind={side*.769f,-.641f,-.347f};
    V at=transform(b,bind);
    for (int j=1;j<=6;j++) {
        float u=j-1;
        float wave=t*6.17f-u*.916f+.67f*i;
        float bearing=s.heading-.71f*s.bank+.17f*sinf(wave)+.091f*side;
        float hang=ease(.103f,.623f,at.y-floorY);
        float slope=(.869f+.22f*cosf(wave)+.138f*s.lean)*hang+.081f*sinf(beat-u*.57f);
        Joint cross;
        rootJoint(&cross,at,bearing,1);
        float length=j==6 ? .15531f : .137004f;
        at=add(at,cross.z,-length*cosf(slope));
        at.y-=length*sinf(slope);
        bind.y-=j==6 ? .136f : .109f;
        bind.z-=j==6 ? .075f : .083f;
        Joint *k=j==6 ? p+FFlag0+i : b+j;
        rotateJoint(k,&cross,(V){0},0,0,.27f*sinf(wave+.72f)-.19f*s.bank);
        k->pos=add(at,vector(k,bind),-1);
    }
}

static void pose(Rig *r,V ground,int id,float t,WingPose s) {
    bool kite=id!=WOOD_MOTH;
    Joint *p=r->pose;
    float seed=id==PEAL ? 2.61f : id==CHIME_KITE ? 5.14f : .61f;
    float beat=t*(kite ? 10.86f : 14.31f)+seed+.126f*sinf(t*3.01f+seed);
    float sweep=sinf(beat)+.123f*sinf(2*beat);
    float loose=1-s.fold;
    float drop=ease(.013f,.73f,s.fall);
    float bank=s.bank+.039f*sinf(t*2.57f+seed)+.381f*drop;
    float open=(.46f+.553f*sweep)*loose-.155f*s.fold+.52f*s.kick;
    float recoil=.23f*s.kick+.112f*s.flash*loose;
    float floorY=ground.y;
    // Settle the lantern on the simulation's launch point, then kick
    // back from it. Do not carry a moving muzzle into the shot.
    Joint axis;
    float rise=.069f*sinf(t*3.63f+seed)-.052f*cosf(beat+.52f)+.077f*s.wind;
    ground.y+=MISSILE_HEIGHT+loose*rise+.118f*s.kick-.246f*drop;
    rootJoint(&axis,ground,s.heading,1);
    axis.pos=add(axis.pos,axis.z,-recoil);
    rotateJoint(p+FChest,&axis,(V){0},s.lean-.29f*s.kick+.091f*s.wind-.13f*s.flash,0,bank);
    Joint *chest=p+FChest;
    rotateJoint(p+FHead,chest,(V){0,.183f,-.082f},.087f*sinf(t*3.8f+seed)-.112f*s.wind-.2f*s.flash,
                loose*(.091f*sinf(t*1.93f+seed)-.28f*s.bank),-.46f*bank);
    rotateJoint(p+FPod,chest,(V){0,-.042f,-.196f},.153f*sinf(beat-.98f)-.24f*s.kick+.22f*s.wind,
                0,-.17f*s.bank);
    rotateJoint(p+FFan,p+FPod,(V){0,-.341f,-.243f},.211f*sinf(beat-1.63f)+.14f*s.fold,0,
                -.67f*s.bank+.084f*cosf(t*3.95f+seed));
    if (kite) {
        rotateJoint(p+FKey,chest,(V){0,.127f,-.49f},0,0,t*1.56f+s.wind*.48f);
    }
#ifdef DF_REPLAY_AUDIT
    DFFlareTrace *row=dfFlareTrace+(id==PEAL ? 1 : id==CHIME_KITE ? 2 : 0);
    row->core=chest->pos;
    row->head=transform(p+FHead,(V){0,.297f,.123f});
    row->tail=transform(p+FFan,(V){0,kite ? -.674f : -.565f,-.314f});
    row->charge=s.wind;
    row->kick=s.kick;
    row->drift=s.bank;
    row->heading=s.heading;
    row->slope=bank;
    row->opening=open;
#endif
    for (int i=0;i<2;i++) {
        float side=i ? 1 : -1;
        V pivot={side*.149f,.317f,.177f};
        Joint eyeFrame=p[FHead];
        float shut=kite ? 0 : .89f*ease(.981f,1,sinf(1.837f*t+seed))*loose*(1-s.wind);
        eyeFrame.pos=add(eyeFrame.pos,eyeFrame.y,pivot.y*shut);
        eyeFrame.y=scaleV(eyeFrame.y,1-shut);
        p[FEye0+i]=eyeFrame;
        V feeler={.109f*side,.458f,-.073f};
        rotateJoint(p+FFeel0+i,p+FHead,feeler,(kite ? .076f : .192f)*sinf(beat-.171f*i)
                    -.33f*s.wind+.362f*s.kick,0,.076f*cosf(t*4.19f+i*2.8f));
        V hinge={side*.144f,.096f,-.154f};
        V wrist={side*.708f,.314f,0};
        V lower={side*.139f,.031f,-.212f};
        V joint={side*.55f,-.16f,-.282f};
        float flap=open+.138f*side*s.bank;
        float catchUp=loose*(sinf(beat-.78f)-sinf(beat))*.46f;
        float angle=.129f*cosf(beat)*loose+.159f*s.wind-.219f*s.kick;
        rotateJoint(p+FWing0+i,chest,hinge,.071f*cosf(beat),side*(flap+drop*.574f),side*angle);
        rotateJoint(p+FWrist0+i,p+FWing0+i,wrist,0,side*(catchUp+.252f*drop-.148f*s.fold),0);
        float fan=.286f+.487f*sinf(beat-.77f)*loose+.421f*s.kick;
        rotateJoint(p+FCape0+i,chest,lower,.082f*cosf(beat-.83f),side*(fan+.342f*drop),
                    side*(-.16f*s.wind+.076f*cosf(beat-.63f)));
        rotateJoint(p+FHeel0+i,p+FCape0+i,joint,0,
                    side*(.24f*sinf(beat-2.23f)*loose+.17f*drop-.17f*s.fold),0);
        if (kite) pennant(p,i,s,beat,t,floorY);
        else {
            for (int j=0;j<3;j++) {
                int k=j*2+i;
                float y=.091f-.063f*j,z=-.054f-.101f*j;
                V base={side*.14f,y,z},knee={side*(.269f+.024f*j),y-.114f,z+.179f};
                float tuck=.135f*sinf(beat-.56f*j)+.26f*s.wind-.27f*s.kick;
                rotateJoint(p+FLeg0+k,chest,base,-tuck,side*.08f,side*.113f*sinf(t*4.6f+i+j));
                rotateJoint(p+FHook0+k,p+FLeg0+k,knee,tuck+.123f*sinf(beat-.67f*j-.95f),0,0);
            }
        }
#ifdef DF_REPLAY_AUDIT
        row->fore[i]=transform(chest,hinge);
        row->wrist[i]=transform(p+FWrist0+i,wrist);
        V tip=kite ? (V){side*1.344f,.765f,-.098f} : (V){side*1.404f,.661f,-.111f};
        row->wing[i]=transform(p+FWrist0+i,tip);
        row->cape[i]=transform(chest,lower);
        row->heel[i]=transform(p+FHeel0+i,joint);
        row->lower[i]=transform(p+FHeel0+i,kite ? (V){side*.796f,-.786f,-.347f} :
                                                      (V){side*.789f,-.869f,-.349f});
        row->feeler[i]=transform(p+FFeel0+i,(V){.371f*side,.806f,-.196f});
        if (kite) {
            // Inspect both edges of the actual exported strip, including
            // its quantized last point. Only its centreline is inextensible.
            V knots[7]={0};
            row->clearance[i]=100;
            row->length[i]=0;
            for (int j=0;j<dfTinPennants.count;j++) {
                const JointPoint *pt=dfTinPennants.points+j;
                int link=pt->joint==FFlag0+i ? 6 : pt->joint-FRibbon0-6*i;
                if (link<0 || (link>=6 && pt->joint!=FFlag0+i)) continue;
                V v=transform(p+pt->joint,scaleV((V){pt->x,pt->y,pt->z},1.0f/1024));
                row->clearance[i]=fminf(row->clearance[i],v.y-floorY);
                knots[link]=add(knots[link],v,link==6 ? 1 : .5f);
            }
            for (int j=1;j<7;j++) {
                V d=add(knots[j],knots[j-1],-1);
                row->length[i]+=sqrtf(d.x*d.x+d.y*d.y+d.z*d.z);
            }
            row->leg[i]=knots[0];
            row->silk[i]=knots[6];
        } else {
            row->leg[i]=transform(p+FLeg0+i,(V){side*.269f,-.023f,.125f});
            row->silk[i]=transform(p+FHook0+i,(V){side*.162f,-.191f,.147f});
        }
#endif
    }
}

bool dfGlassDraw(const Game *g,const Enemy *e,V ground,float t) {
    int id=e->toy==PEAL || e->toy==CHIME_KITE ? e->toy : WOOD_MOTH;
    int slot=id==PEAL ? 1 : id==CHIME_KITE ? 2 : 0;
    const WingClock *p=wingbeats.clock+slot;
    bool attached=g && wingbeats.active && wingbeats.tick==g->poseTime && wingbeats.area==g->p.area &&
                  wingbeats.slot==g->slot && p->active && e==g->enemy+id;
    WingPose s=attached ? sample(p,appleDisplay.poseBack) : (WingPose){.heading=e->yaw};
    bool kite=id!=WOOD_MOTH;
    int coverage=(int)(16.5f-16*ease(.18f,.76f,s.fall));
    if (coverage>0) {
        Rig rig={0};
        float shimmer=.5f+.5f*sinf(t*5.76f);
        dye(&rig,e,id,s,shimmer);
        pose(&rig,ground,id,t,s);
        const Model *glass[]={&dfGlassLamps,&dfGlassLegs,&dfGlassSails,&dfGlassScales};
        const Model *silk[]={&dfTinLamps,&dfTinWeights,&dfTinSails,&dfTinPennants,&dfTinRosettes};
        V flare=rig.pose[FChest].pos;
        float pixels=dfFigurePixels(flare,1.48f,1.84f);
        bool fine=appleDisplay.quality>=2 && pixels>69;
        int faces=dfPatrolSubmit(&rig,kite ? silk : glass,(kite ? 4 : 3)+fine,ground,1.16f,
                                pixels*.72f,coverage,DFWing);
        if (!faces) return false;
#ifdef DF_REPLAY_AUDIT
        dfFlareTrace[slot].faces=faces;
        dfFlareTrace[slot].coverage=coverage;
#endif
        if (e->wind && g) {
            V front=add(flare,rig.pose[FChest].z,.069f);
            dfFXLight(front.x,front.y,front.z,1.22f,0xff5532,.18f+.371f*s.wind);
            dfFXFlare(front.x,front.y,front.z,.227f+.196f*s.wind,0xff8843,.51f+.18f*s.fold);
        }
    }
    if (s.fall>.16f) {
        for (int i=0;i<12;i++) {
            float u=clamp((s.fall-.16f)*1.79f-i*.037f,0,1);
            if (u<=0 || u>=1) continue;
            float a=i*2.4f+.879f*u,r=.326f+.521f*u;
            dfFXFlare(ground.x+r*cosf(a),ground.y+1.19f+.47f*sinf(i*7.86f)+.78f*u,ground.z+r*sinf(a),
                      .124f,kite ? 0xffdb78 : i%2 ? 0x9af6ff : 0xff97b9,.77f*sinf(PI*u));
        }
    }
    return true;
}
