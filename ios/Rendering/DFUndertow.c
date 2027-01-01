#include "DFUndertow.h"
#include "DFMarch.h"
#include "DFFigures.h"
#include "DFEffects.h"
#include "DFMaterials.h"
#include "pelt.h"
#include <assert.h>

enum {
    UHip,UChest,UHead,UShoulder0,UShoulder1,UThigh0,UThigh1,UShin0,UShin1,
    UBoot0,UBoot1,UArm0,UArm1,UFore0,UFore1,UGrip0,UGrip1,UBlade,UShield,
    UKnocker,UWeed0,UWeed1,UWeed2,UBeard,UCrab,UClaw0,UClaw1,UBell,UClapper
};
enum { ULamp,UHandle,UFlame,USpark0,USpark1,USpark2,USpark3,USpark4 };
enum { USteel,UDark,UEdge,USeam,URim,UVerdigris,UBrass,ULeather,UWood,UOak,UGrain,
       USea,UFire,USilver,UPearl,UShell,UKelp,UKelpTip,UCoral,USalmon,UCoat };
_Static_assert(UClapper<MAX_JOINTS && USpark4<MAX_JOINTS && UCoat<=MAX_PAINTS,"drowned watch rig");
#include "DFUndertow.inc"
#ifdef DF_REPLAY_AUDIT
DFUndertowTrace dfUndertowTrace,dfCryptTrace[CRYPT_END-CRYPT_FOES];
#endif

static const uint8_t metals[MAX_PAINTS]={
    [USteel]=DFSteel,[UDark]=DFSteel,[UEdge]=DFSteel,[URim]=DFBrass,
    [UVerdigris]=DFSteel,[UBrass]=DFBrass,[ULeather]=DFHide,
    [UWood]=DFHide,[UOak]=DFHide,[UGrain]=DFHide,[USea]=DFJewel,[UFire]=DFJewel,
    [USilver]=DFSteel,[UPearl]=DFJewel,[UShell]=DFGlaze,[UKelp]=DFCloth
};
static void dyes(Rig *r,const Enemy *e,bool captain,bool wisp) {
    static const Color watch[]={
        0x436374,0x263850,0x7993a3,0x101527,0x60aca2,0x34837f,0xda9941,0x412633,
        0x945337,0x754031,0x442632,0x48d8cf,0x86ffdd,0xb8dffc,0xffebcc,0xe4a487,
        0x195b48,0x509770,0xd74739,0xff9476
    };
    _Static_assert(COUNT(watch)==UCoat,"watch pigments");
    Color dye[UCoat];
    for (int i=0;i<UCoat;++i) dye[i]=watch[i];
    if (captain) {
        dye[USteel]=0x344b78;
        dye[UDark]=0x232947;
        dye[URim]=0xefbb59;
        dye[UEdge]=0x617eb5;
        dye[USea]=0x67bffe;
    }
    if (captain || wisp) dye[UFire]=0x9cefff;
    if (e && e->wind) {
        dye[UFire]=0xffad4e;
        dye[USea]=0xf47b46;
    }
    if (e && e->flash && !e->fading) {
        for (int j=0;j<3;++j) dye[j]=mixed(dye[j],0xfff9dc,.82f);
        dye[UFire]=0xffffff;
    }
    if (!e || e->fading) dye[UFire]=dye[USea]=0x121f2e;
    paintRig(r,dye,UCoat);
    r->finish=metals;
}

static void glow(V at,float radius,float strength,Color color) {
    dfFXLight(at.x,at.y,at.z,1.29f+radius,color,strength);
    if (dist(eye.x-at.x,eye.z-at.z)>.72f)
        dfFXFlare(at.x,at.y,at.z,radius,color,strength);
}

// Each armor section is authored from ankle to knee, knee to hip or
// wrist to elbow in a unit local length. Keep both ends where the limbs
// actually meet even during the heavy overhead stroke.
static void span(Joint *joint,const Joint *root,V a,V b) {
    V y=add(b,a,-1), axis=unit(y);
    V ref=fabsf(axis.x)<.98f ? (V){1,0,0} : (V){0,0,1};
    V x=unit(add(ref,axis,-dot3(ref,axis)));
    *joint=(Joint){transform(root,a),vector(root,x),vector(root,y),vector(root,cross3(x,axis))};
}
static Joint origin(const Joint *parent,V at) {
    Joint j=*parent;
    j.pos=transform(parent,at);
    return j;
}

static void lantern(Rig *r,const Enemy *e,V base,float t,float progress,float fall) {
    float bob=.12f*sinf(t*2.7f+base.x);
    float charge=easy(0,1,progress);
    base.y+=1.28f+bob-.9f*fall;
    Joint j;
    rootJoint(&j,base,t*.9f,1);
    Joint *p=r->pose;
    float tilt=.186f*sinf(t*3.1f)+.23f*charge;
    rotateJoint(p+ULamp,&j,(V){0},.15f*sinf(2*t),0,tilt);
    rotateJoint(p+UHandle,p+ULamp,(V){0,.49f,0},.41f*sinf(3.6f*t),.17f,0);
    rotateJoint(p+UFlame,&j,(V){0,-.193f,0},0,t*1.36f,.139f*sinf(8*t));
    p[UFlame].x=scaleV(p[UFlame].x,1+.78f*charge);
    p[UFlame].z=scaleV(p[UFlame].z,1+.78f*charge);
    p[UFlame].y=scaleV(p[UFlame].y,1+.26f*charge+.067f*sinf(13*t));
    for (int k=0;k<5;++k) {
        float a=t*.8f+2*PI*charge+k*(2*PI/5);
        float d=.42f+.1f*sinf(t*2+k);
        p[USpark0+k]=origin(&j,(V){d*sinf(a),.18f*sinf(a*1.7f),d*cosf(a)});
    }
    if (!e->fading) glow(base,.4f+.14f*charge,.42f+.43f*charge,r->palette[UFire][9]);
}

typedef struct {
    float wind,drop,guard,progress,stagger,fall,yaw,call;
} Stroke;

// Mirror the combat clock, even for enemies that just left the camera.
// A canceled wind-up leaves weight in the wrist. Only an actual change
// to attacks can take the anchor through its contact pose. Neither a
// stagger nor the call for lanterns is an attack.
typedef struct {
    Stroke last,now;
    DFMarch walk;
    int attacks,move,impact,summon;
    bool present;
} DrownedPose;
static struct {
    int tick,slot;
    bool current;
    DrownedPose foe[CRYPT_END-CRYPT_FOES];
} tideClock;

static Stroke strokeFor(const Enemy *e,int kind,int impact) {
    bool captain=kind==DROWNED_CAPTAIN, pulse=captain && e->pulse;
    float ticks=e->windLength ? e->windLength : pulse ? 72 : species[kind].windup;
    float u=e->wind ? clamp(1-e->wind/ticks,0,1) : 0;
    Stroke s={.progress=u,.yaw=e->yaw,.stagger=e->stun ? 1 : 0};
    if (!e->stun && !e->fading) {
        if (e->wind) {
            s.drop=1-easy(0,pulse ? 14 : captain ? 16 : 14,e->wind);
            s.wind=easy(0,.57f,u)*(1-s.drop);
        } else if (impact>=0)
            s.drop=1-easy(4,pulse ? 25 : 26,impact);
        if (kind==SENTINEL && !e->wind && !e->wait && e->state!=PATROL)
            s.guard=1;
    }
    if (e->fading) s.fall=1-e->fading/(float)STILL_TICKS;
    return s;
}

void dfCryptAdvance(const Game *g) {
    if (!g || g->p.area!=CRYPT || g->page<PLAY) {
        tideClock.current=false;
        return;
    }
    if (tideClock.current && tideClock.slot==g->slot && tideClock.tick==g->poseTime) return;
    bool next=tideClock.current && tideClock.tick+1==g->poseTime && tideClock.slot==g->slot;
    tideClock.current=true;
    tideClock.slot=g->slot;
    tideClock.tick=g->poseTime;
    for (int i=CRYPT_FOES;i<CRYPT_END;++i) {
        const Enemy *e=g->enemy+i;
        DrownedPose *w=tideClock.foe+(i-CRYPT_FOES);
        if (e->hp<=0 && !e->fading) { w->present=false; continue; }
        int kind=encounters[i].kind;
        bool linked=next && w->present;
        w->present=true;
        if (linked && g->page!=PLAY) {
            // Finish placing the lifted foot when the room stops for
            // dialogue. Never advance an attack or replay a bell call.
            w->last=w->now;
            if (kind!=WISP)
                dfMarchStep(&w->walk,(Point){e->x,e->z},w->now.yaw,
                            kind==DROWNED_CAPTAIN ? 1.42f : 1,true,e->fading!=0);
            continue;
        }
        if (e->fading || e->stun || e->wind || !e->wait) w->impact=-1;
        else if (!linked) {
            int age=(e->pulse ? 83 : species[kind].rest)-e->wait;
            w->impact=e->state==RECOVER && e->attacks && age>=0 && age<26 ? age : -1;
        } else if (e->attacks!=w->attacks) w->impact=0;
        else if (w->impact>=0) ++w->impact;
        if (!linked || e->fading) w->summon=0;
        else if (i==UNDERTOW && e->move && !w->move) w->summon=40;
        else if (w->summon) --w->summon;
        w->attacks=e->attacks;
        w->move=e->move;
        Stroke s=strokeFor(e,kind,w->impact);
        if (w->summon) {
            float age=41-w->summon;
            s.call=easy(0,12,age)*(1-easy(19,41,age));
        }
        w->last=linked ? w->now : s;
        if (linked) {
            Stroke a=w->last;
            // Limit the weight transfer on interruption and as the
            // shield comes back up. Never delay the actual strike.
            if (e->fading || e->stun || (!e->wind && w->impact<0)) {
                s.wind=fmaxf(s.wind,a.wind-.084f);
                s.drop=fmaxf(s.drop,a.drop-.097f);
            }
            if (kind==WISP && !e->wind)
                s.progress=fmaxf(0,a.progress-.129f);
            s.call=fmaxf(s.call,a.call-.113f);
            s.stagger=a.stagger+clamp(s.stagger-a.stagger,-.117f,.16f);
            s.guard=a.guard+clamp(s.guard-a.guard,-.142f,.118f);
            float delta=remainderf(s.yaw-a.yaw,2*PI);
            float turn=kind==WISP ? .192f : kind==DROWNED_CAPTAIN ? .115f : .12f;
            s.yaw=a.yaw+clamp(delta,-turn,turn);
        }
        if (kind!=WISP)
            dfMarchStep(&w->walk,(Point){e->x,e->z},s.yaw,
                        kind==DROWNED_CAPTAIN ? 1.42f : 1,linked,e->fading!=0);
        w->now=s;
    }
}

static Stroke sampleStroke(const Game *g,const Enemy *e,int kind,const DFMarch **walk) {
    if (!g || !tideClock.current || tideClock.slot!=g->slot || tideClock.tick!=g->poseTime ||
        g->p.area!=CRYPT || g->page<PLAY)
        return strokeFor(e,kind,-1);
    int id=(int)(e-g->enemy);
    if (id<CRYPT_FOES || id>=CRYPT_END) return strokeFor(e,kind,-1);
    const DrownedPose *w=tideClock.foe+(id-CRYPT_FOES);
    if (!w->present) return strokeFor(e,kind,-1);
    *walk=&w->walk;
    Stroke s=w->now;
    float back=appleDisplay.poseBack;
#define FROM(field) s.field+=(w->last.field-s.field)*back
    FROM(wind); FROM(drop); FROM(guard); FROM(progress);
    FROM(stagger); FROM(fall); FROM(yaw); FROM(call);
#undef FROM
    return s;
}

// Bring the articulated shoulder back into the root's coordinates.
// Its Y basis is shorter during collapse, so use all three lengths.
static V jointLocal(const Joint *root,V pos) {
    V d=add(pos,root->pos,-1);
    return (V){dot3(d,root->x)/dot3(root->x,root->x),
               dot3(d,root->y)/dot3(root->y,root->y),
               dot3(d,root->z)/dot3(root->z,root->z)};
}

// Walk in world space. Find both ankles first so the pelvis can lower
// for the longer reach before bending either knee. The height of a boot
// and its rotation share the same heel or toe contact.
static float underArmor(Rig *r,const Joint *base,float t,Stroke stroke,bool captain,
                        const DFStance *step) {
    Joint *p=r->pose;
    float stride=step->pace, shift=step->weight;
    float pivot=remainderf(step->heading-stroke.yaw,2*PI);
    float sway=.024f*sinf(t*1.3f)+.057f*shift;
    sway+=stroke.stagger*(.14f*sinf(t*9)-sway);
    float thrust=stroke.drop-stroke.wind;
    float bow=.155f*thrust+.012f*sinf(2.1f*t)+.052f*stride;
    bow+=stroke.stagger*(-.18f-bow);

    V ankle[2],hip[2];
    V lean={shift*.052f*cosf(pivot),0,-shift*.052f*sinf(pivot)};
    float bob=(.059f*fabsf(shift)-.037f*stride)-.043f*stroke.stagger;
    for (int i=0;i<2;++i) {
        float side=i ? 1 : -1;
        const DFSole *f=&step->foot[i];
        V boot=jointLocal(base,(V){f->spot.x,base->pos.y,f->spot.z});
        boot.y=f->lift;
        Joint sole=origin(base,boot);
        rotateJoint(p+UBoot0+i,&sole,(V){0},f->pitch,remainderf(f->yaw-stroke.yaw,2*PI),0);
        ankle[i]=jointLocal(base,transform(p+UBoot0+i,(V){0,.123f,0}));
        hip[i]=(V){side*.199f*cosf(pivot),.935f,-side*.199f*sinf(pivot)};
        // The center of mass stays over the long leg through a corner.
        // Distribute the reach between a lateral shift and the knee.
        V to=add(ankle[i],hip[i],-1);
        float length=hypotf(to.x,to.z);
        if (length>.354f) {
            float support=1-easy(0,.18f,f->lift);
            float offset=clamp((length-.354f)*.65f,0,.147f)*support;
            lean.x+=to.x*offset/length;
            lean.z+=to.z*offset/length;
        }
    }
    for (int i=0;i<2;++i) {
        hip[i]=addV(hip[i],lean);
        float dx=ankle[i].x-hip[i].x,dz=ankle[i].z-hip[i].z;
        float room=sqrtf(fmaxf(0,.859f*.859f-dx*dx-dz*dz));
        bob=fminf(bob,fmaxf(-.134f,ankle[i].y+room-hip[i].y));
    }
    float lead=clamp((ankle[1].z-ankle[0].z)*1.67f,-1,1);
    for (int i=0;i<2;++i) {
        float side=i ? 1 : -1;
        hip[i].y+=bob;
        float aim=pivot+.176f*side;
        V knee=dfBend(hip[i],ankle[i],(V){sinf(aim),0,cosf(aim)},.449f,.423f);
        span(p+UThigh0+i,base,knee,hip[i]);
        span(p+UShin0+i,base,ankle[i],knee);
    }
    Joint hips=origin(base,(V){lean.x,bob,lean.z});
    rotateJoint(p+UHip,&hips,(V){0,.916f,0},0,pivot-.096f*lead,.032f*shift);
    Joint torso;
    rotateJoint(&torso,&hips,(V){0,.9f,0},bow,.23f*thrust+.127f*lead,-sway);
    p[UChest]=torso;
    V head={0,1.929f,.039f};
    Joint neck=origin(&torso,head);
    rotateJoint(p+UHead,&neck,(V){0},-.63f*bow+.034f*cosf(1.98f*t),
                -.155f*thrust-.102f*lead,.42f*sway);
    for (int i=0;i<3;++i)
        rotateJoint(p+UWeed0+i,&torso,(V){0,1.61f,-.225f},
                    stride*.164f+.06f*sinf(2.27f*t+i),.045f*sinf(t*1.39f+i),
                    .027f*cosf(t*1.94f+i)-.087f*shift);
    if (captain) {
        rotateJoint(p+UBeard,p+UHead,(V){0,-.156f,.226f},-.062f*sinf(2.48f*t)-bow,.01f,.079f*sinf(1.8f*t));
    }
    return lead;
}

static void arms(Rig *r,const Joint *base,const Enemy *e,float t,Stroke stroke,bool captain,
                 float lead,const DFStance *feet) {
    Joint *p=r->pose;
    float guard=stroke.guard;
    bool pulse=captain && e->pulse;
    float lift=stroke.wind,hit=stroke.drop;
    float high=pulse ? lift*.39f : lift, low=pulse ? .23f*hit : hit;
    float peal=fmaxf(pulse ? lift : 0,stroke.call);
    float marching=feet->pace*(1-fmaxf(peal,fmaxf(high,low)));
    float step=lead*marching*(captain ? .151f : .184f);
    // The wrist travels around the shoulder, not through its socket.
    // Recover the free arm swing as the load comes off the blade.
    V hand={.658f-.204f*low+.042f*marching,
            1.04f+1.09f*high-.114f*low-.073f*marching+.027f*feet->weight,
            .241f-.32f*high+.522f*low-step+.366f*sinf(PI*high)};
    // Carry the chapel door on the shield side while marching.
    // Behind the brace the boots and raised knee must remain legible.
    V door={-.746f+.626f*guard-.342f*marching,
            .11f+.247f*guard+.086f*marching+.034f*feet->weight,
            .245f+.456f*guard+.052f*marching+.26f*step};
    V grip={-.645f,1.047f+.824f*peal,.422f+.89f*step+.24f*hit};
    if (!captain) {
        Joint panel=origin(base,door);
        rotateJoint(p+UShield,&panel,(V){0},.043f*guard,
                    -.682f+.548f*guard-.238f*marching,-.023f*sinf(2.29f*t)+.037f*marching);
        grip=jointLocal(base,transform(p+UShield,(V){0,.801f,-.102f}));
    }
    for (int i=0;i<2;++i) {
        float s=i ? 1 : -1;
        V shoulder={.458f*s,1.568f,0};
        Joint plate=origin(p+UChest,shoulder);
        V socket=jointLocal(base,plate.pos);
        V wrist=i ? hand : grip;
        V arm=add(wrist,socket,-1);
        float reach=sqrtf(dot3(arm,arm));
        if (reach>.866f) {
            // Let the pauldron follow a full reach. Keep the weapon
            // on its contact path without telescoping the vambrace.
            socket=add(socket,arm,1-.866f/reach);
            plate.pos=transform(base,socket);
        }
        rotateJoint(p+UShoulder0+i,&plate,(V){0},i ? -.514f*high : -.245f*guard,
                    0,s*(i ? .42f*high : .19f*lift));
        V pole={s*.89f,-.46f+.46f*(i ? high : peal),-.76f};
        V elbow=dfBend(socket,wrist,pole,.445f,.435f);
        span(p+UArm0+i,base,elbow,socket);
        span(p+UFore0+i,base,wrist,elbow);
        p[UGrip0+i]=origin(base,wrist);
    }
    float arc=.441f-.22f*marching-.62f*step+(captain ? 1.67f : 1.31f)*high-(captain ? .925f : .852f)*low;
    rotateJoint(p+UBlade,p+UGrip1,(V){0},-arc,.06f+.36f*high-.22f*low,step-.34f*low);
    p[UGrip1]=p[UBlade];
    float ring=0;
    if (!captain) {
        rotateJoint(p+UKnocker,p+UShield,(V){0,.917f,.122f},-.13f-.41f*high-.081f*sinf(t*3.24f),0,0);
    } else {
        ring=.086f*sinf(1.7f*t)+.54f*peal*sinf(24*t)+(pulse ? .37f*hit : 0);
        rotateJoint(p+UBell,p+UGrip0,(V){0},-.231f*hit,0,ring);
        rotateJoint(p+UClapper,p+UBell,(V){0,-.164f,0},0,0,-.753f*ring);
        p[UCrab]=origin(p+UShoulder1,(V){.013f,.283f,.119f});
        for (int i=0;i<2;i++) {
            float s=i ? 1 : -1;
            rotateJoint(p+UClaw0+i,p+UCrab,(V){.076f*s,0,.053f},
                        .307f*sinf(t*4+2*i),0,s*(.26f*cosf(t*3)+.417f*high));
        }
    }
#ifdef DF_REPLAY_AUDIT
    dfUndertowTrace.hand=p[UGrip1].pos;
    dfUndertowTrace.tip=transform(p+UBlade,(V){0,0,captain ? 1.113f : 1.032f});
    dfUndertowTrace.grip=p[UGrip0].pos;
    dfUndertowTrace.ring=ring;
#endif
}

static int blocksFor(const Model *const *parts,int n,int span) {
    int blocks=0;
    for (int i=0;i<n;++i) blocks+=(parts[i]->triangles+span-1)/span;
    return blocks;
}

// Preserve the reduced pose on the CPU even if another group has filled
// the Metal instance buffer. Never overrun the shared scenery buffer.
static bool simple(const Rig *r,const Model *const *parts,int n) {
    if (dfFigureBeginLinear(r,DFCarved,blocksFor(parts,n,DFLinearFaces))) return true;
    int space=COUNT(verts)-nv;
    for (int i=0;i<n;++i) space-=3*parts[i]->triangles;
    return space>=0;
}

bool dfCryptOpponent(const Enemy *e,int kind,V pos,float t,const Game *sample) {
    bool captain=kind==DROWNED_CAPTAIN, wisp=kind==WISP;
    assert(captain || wisp || kind==SENTINEL);
    if (e->fading==1) return true;
    float scale=captain ? 1.42f : 1;
    V center=add(pos,(V){0,1,0},scale*(wisp ? 1.28f : 1.19f));
    float pixels=dfFigurePixels(center,scale*(wisp ? 1.4f : 2.36f),scale*(wisp ? 1.04f : 2.26f));
    const Model *parts[12];
    int n=0;
    if (wisp) {
        parts[n++]=&dfBentLantern;
        if (!e->fading) parts[n++]=&dfLostLight;
    } else {
        parts[n++]=&dfDrownedHelm;
        parts[n++]=&dfDrownedCoat;
        parts[n++]=&dfDrownedBoots;
        parts[n++]=&dfDrownedArms;
        parts[n++]=&dfTideWrack;
        if (captain) {
            parts[n++]=&dfCoralCrown;
            parts[n++]=&dfCaptainsWheel;
            parts[n++]=&dfCaptainsShells;
            parts[n++]=&dfLittleCrab;
            parts[n++]=&dfCaptainsAnchor;
            parts[n++]=&dfTideBell;
        } else {
            parts[n++]=&dfDrownedSun;
            parts[n++]=&dfDrownedShoulders;
            parts[n++]=&dfWakeBlade;
            parts[n++]=&dfChapelDoor;
        }
    }
    // Flat and rounded blocks share a draw. Fade the bevels last,
    // after the original profile is large enough to read.
    float detail=pixels*(wisp ? .95f : .62f);
    int span=detail>230 ? DFBlockSize : DFLinearFaces;
    float reach=scale*(wisp ? 1.16f : 1.43f);
    bool detailed=pixels>0 && dfFigureFits(pos,reach,blocksFor(parts,n,span));
    if (!detailed) {
        span=DFLinearFaces;
        if (!wisp) {
            n=0;
            parts[n++]=&dfWatchMail;
            parts[n++]=&dfWatchHelm;
            if (captain) {
                parts[n++]=&dfWatchBell;
                parts[n++]=&dfWatchCrown;
                parts[n++]=&dfCaptainsAnchor;
            } else {
                parts[n++]=&dfWakeBlade;
                parts[n++]=&dfWatchShield;
            }
        }
    }
    Rig r={0};
    dyes(&r,e,captain,wisp);
    const DFMarch *walk=NULL;
    Stroke stroke=sampleStroke(sample,e,kind,&walk);
#ifdef DF_REPLAY_AUDIT
    dfUndertowTrace=(DFUndertowTrace){.kind=kind,.charge=stroke.wind,.release=stroke.drop,
        .scale=scale,.guard=stroke.guard,.call=stroke.call,.lit=!e->fading};
#endif
    if (wisp) lantern(&r,e,pos,t,stroke.progress,stroke.fall);
    else {
        float gone=stroke.fall;
        Joint root;
        rootJoint(&root,pos,stroke.yaw,scale);
        // Settle every fitting onto the floor as the light leaves the
        // armor. Even the swinging anchor stays attached to the wrist.
        root.y=scaleV(root.y,1-.72f*easy(0,.625f,gone)-.24f*easy(.75f,1,gone));
        DFMarch still;
        if (!walk) {
            dfMarchStep(&still,(Point){pos.x,pos.z},stroke.yaw,scale,false,false);
            walk=&still;
        }
        DFStance feet=dfMarchSample(walk,appleDisplay.poseBack);
        float lead=underArmor(&r,&root,t,stroke,captain,&feet);
        arms(&r,&root,e,t,stroke,captain,lead,&feet);
#ifdef DF_REPLAY_AUDIT
        // The last three landmarks come from the drawn greave and sole.
        // Measuring only the intended foot target would miss a bad bind.
        for (int i=0;i<2;++i) {
            dfUndertowTrace.shoulder[i]=transform(r.pose+UArm0+i,(V){0,1,0});
            dfUndertowTrace.elbow[i]=r.pose[UArm0+i].pos;
            dfUndertowTrace.hip[i]=transform(r.pose+UThigh0+i,(V){0,1,0});
            dfUndertowTrace.knee[i]=r.pose[UThigh0+i].pos;
            dfUndertowTrace.ankle[i]=r.pose[UShin0+i].pos;
            dfUndertowTrace.heel[i]=transform(r.pose+UBoot0+i,(V){0,0,-.153f});
            dfUndertowTrace.toe[i]=transform(r.pose+UBoot0+i,(V){0,0,.341f});
        }
        if (captain) dfUndertowTrace.bell=transform(r.pose+UClapper,(V){0,-.585f,0});
#endif
        if (!e->fading) {
            Color light=r.palette[UFire][9];
            if (captain) {
                V at=transform(r.pose+UClapper,(V){0,-.585f,0});
                float ring=fmaxf(stroke.call,e->pulse ? stroke.wind+.5f*stroke.drop : 0);
                glow(at,.215f+.27f*ring,.27f+.63f*ring,light);
            }
            Joint *head=r.pose+UHead;
            for (int i=-1;i<=1;i+=2) {
                V at=transform(head,(V){.094f*i,-.003f,.349f});
                V toward=unit(add(eye,at,-1));
                float facing=clamp(dot3(toward,head->z)/scale,0,1);
                if (facing>0)
                    dfFXFlare(at.x,at.y,at.z,scale*(.099f+.053f*stroke.wind),light,
                              facing*(.48f+.22f*stroke.wind));
            }
            if (e->wind) {
                V at=transform(head,(V){0,0,.424f});
                dfFXLight(at.x,at.y,at.z,1.11f,light,.27f+.3f*stroke.wind);
            }
        }
    }
#ifdef DF_REPLAY_AUDIT
    dfUndertowTrace.head=r.pose[wisp ? ULamp : UHead].pos;
#endif
    if (detailed) {
        if (!dfFigureBeginScaled(&r,pos,DFCarved,reach)) return false;
        dfFigureContours(detail);
    } else if (!simple(&r,parts,n)) return false;
    for (int i=0;i<n;++i) {
        drawModel(&r,parts[i]);
#ifdef DF_REPLAY_AUDIT
        dfUndertowTrace.triangles+=parts[i]->triangles*(span==DFBlockSize ? 4 : 1);
#endif
    }
    dfFigureEnd();
    return true;
}

// After the fight, the unlit helmet on the stand is the very same
// slotted visor and coral comb. Its kelp hangs still, facing the door.
bool dfCryptRelic(V stand) {
    float scale=1.42f;
    V at=add(stand,(V){0,1,0},.24f*scale);
    float detail=dfFigurePixels(at,scale,scale);
    int span=detail>230 ? DFBlockSize : DFLinearFaces;
    const Model *parts[]={&dfDrownedHelm,&dfCoralCrown};
    Rig r={0};
    dyes(&r,NULL,true,false);
    rootJoint(r.pose+UHead,at,PI,scale);
    r.pose[UBeard]=r.pose[UHead];
    if (detail>0 && dfFigureFits(at,scale,blocksFor(parts,2,span)) &&
        dfFigureBeginScaled(&r,at,DFCarved,scale)) {
        dfFigureContours(detail);
    } else {
        parts[0]=&dfWatchHelm;
        parts[1]=&dfWatchCrown;
        if (!simple(&r,parts,2)) return false;
    }
    drawModel(&r,parts[0]);
    drawModel(&r,parts[1]);
    dfFigureEnd();
    return true;
}
