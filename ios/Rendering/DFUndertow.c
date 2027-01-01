#include "DFUndertow.h"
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
    int attacks,move,impact,summon;
    bool present;
} DrownedPose;
static struct {
    int tick,slot;
    bool current;
    DrownedPose foe[CRYPT_END-CRYPT_FOES];
} tideClock;

static Stroke strokeFor(const Enemy *e,int kind,int impact) {
    bool pulse=kind==DROWNED_CAPTAIN && e->pulse;
    float ticks=e->windLength ? e->windLength : pulse ? 72 : species[kind].windup;
    float u=e->wind ? clamp(1-e->wind/ticks,0,1) : 0;
    Stroke s={.progress=u,.yaw=e->yaw,.stagger=e->stun ? 1 : 0};
    if (!e->stun && !e->fading) {
        if (e->wind) {
            s.drop=1-easy(0,pulse ? 14 : 13,e->wind);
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
    if (!g || g->p.area!=CRYPT || g->page!=PLAY) {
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
            s.yaw=a.yaw+clamp(delta,-.192f,.192f);
        }
        w->now=s;
    }
}

static Stroke sampleStroke(const Game *g,const Enemy *e,int kind) {
    if (!g || !tideClock.current || tideClock.slot!=g->slot || tideClock.tick!=g->poseTime ||
        g->p.area!=CRYPT || g->page!=PLAY)
        return strokeFor(e,kind,-1);
    int id=(int)(e-g->enemy);
    if (id<CRYPT_FOES || id>=CRYPT_END) return strokeFor(e,kind,-1);
    const DrownedPose *w=tideClock.foe+(id-CRYPT_FOES);
    if (!w->present) return strokeFor(e,kind,-1);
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

static void underArmor(Rig *r,const Joint *base,const Enemy *e,float t,Stroke stroke,bool captain) {
    Joint *p=r->pose;
    float stride=clamp(e->speed/2,0,1);
    float f=e->walk;
    float sway=.028f*sinf(t*1.3f)+.035f*stride*cosf(f);
    sway+=stroke.stagger*(.14f*sinf(t*9)-sway);
    float thrust=stroke.drop-stroke.wind;
    float bow=.155f*thrust+.012f*sinf(2.1f*t);
    bow+=stroke.stagger*(-.18f-bow);
    p[UHip]=origin(base,(V){0,.042f*stride*fabsf(cosf(f)),0});
    Joint torso;
    rotateJoint(&torso,p+UHip,(V){0,.9f,0},bow,.23f*thrust+.096f*stride*sinf(f),-sway);
    p[UChest]=torso;
    V head={0,1.929f,.039f};
    Joint neck=origin(&torso,head);
    rotateJoint(p+UHead,&neck,(V){0},-.63f*bow+.034f*cosf(1.98f*t),
                -.155f*thrust-.087f*stride*sinf(f),.42f*sway);
    for (int i=0;i<2;++i) {
        float s=i ? 1 : -1;
        float sweep=s*sinf(f)*stride;
        float lift=stride*fmaxf(0,s*cosf(f));
        V foot={s*.256f,.127f*lift,sweep*.379f};
        V knee={s*(.242f+.055f*lift),.48f+.104f*lift,.124f+sweep*.234f+.074f*lift};
        V hip={s*.204f,.941f+.036f*lift,0};
        span(p+UThigh0+i,base,knee,hip);
        span(p+UShin0+i,base,add(foot,(V){0,1,0},.118f),knee);
        Joint boot=origin(base,foot);
        rotateJoint(p+UBoot0+i,&boot,(V){0,0,0},-.081f*lift,.147f*s,0);
    }
    for (int i=0;i<3;++i)
        rotateJoint(p+UWeed0+i,&torso,(V){0,1.61f,-.225f},
                    stride*.164f+.06f*sinf(2.27f*t+i),.045f*sinf(t*1.39f+i),
                    .027f*cosf(t*1.94f+i));
    if (captain) {
        rotateJoint(p+UBeard,p+UHead,(V){0,-.156f,.226f},-.062f*sinf(2.48f*t)-bow,.01f,.079f*sinf(1.8f*t));
    }
}

static void arms(Rig *r,const Joint *base,const Enemy *e,float t,Stroke stroke,bool captain) {
    Joint *p=r->pose;
    float guard=stroke.guard;
    bool pulse=captain && e->pulse;
    float lift=stroke.wind,hit=stroke.drop;
    float high=pulse ? lift*.39f : lift, low=pulse ? .23f*hit : hit;
    float peal=fmaxf(pulse ? lift : 0,stroke.call);
    float step=.053f*clamp(e->speed/2,0,1)*sinf(e->walk);
    V hand={.658f-.204f*low,1.04f+1.09f*high-.114f*low,.241f-.32f*high+.522f*low-step};
    V door={-.746f+.626f*guard,.028f+.275f*guard,.187f+.457f*guard};
    V grip=captain ? (V){-.645f,1.047f+.824f*peal,.422f+step+.24f*hit} :
                     add(door,(V){0,.801f,-.102f},1);
    for (int i=0;i<2;++i) {
        float s=i ? 1 : -1;
        V shoulder={.458f*s,1.568f,0};
        Joint plate=origin(p+UChest,shoulder);
        rotateJoint(p+UShoulder0+i,&plate,(V){0},i ? -.514f*high : -.245f*guard,
                    0,s*(i ? .42f*high : .19f*lift));
        V elbow=i ? (V){.723f,1.256f+.466f*high,.032f+.275f*low} :
                    (V){-.703f+.211f*guard,1.249f+.234f*peal,.053f+.118f*guard};
        V wrist=i ? hand : grip;
        span(p+UArm0+i,base,elbow,jointLocal(base,plate.pos));
        span(p+UFore0+i,base,wrist,elbow);
        p[UGrip0+i]=origin(base,wrist);
    }
    float arc=.441f+(captain ? 1.67f : 1.31f)*high-(captain ? .925f : .852f)*low;
    rotateJoint(p+UBlade,p+UGrip1,(V){0},-arc,.06f+.36f*high-.22f*low,step-.34f*low);
    p[UGrip1]=p[UBlade];
    float ring=0;
    if (!captain) {
        Joint panel=origin(base,door);
        rotateJoint(p+UShield,&panel,(V){0},.043f*guard,-.682f+.548f*guard,-.023f*sinf(2.29f*t));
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

bool dfCryptOpponent(const Enemy *e,int kind,V pos,float t,const Game *sample) {
    bool captain=kind==DROWNED_CAPTAIN, wisp=kind==WISP;
    assert(captain || wisp || kind==SENTINEL);
    if (e->fading==1) return true;
    float scale=captain ? 1.42f : 1;
    V center=add(pos,(V){0,1,0},scale*(wisp ? 1.28f : 1.19f));
    float pixels=dfFigurePixels(center,scale*(wisp ? 1.4f : 2.36f),scale*(wisp ? 1.04f : 2.26f));
    if (pixels<=0) return false;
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
    int blocks=0;
    int span=detail>230 ? DFBlockSize : DFLinearFaces;
    for (int i=0;i<n;++i) blocks+=(parts[i]->triangles+span-1)/span;
    float reach=scale*(wisp ? 1.16f : 1.43f);
    if (!dfFigureFits(pos,reach,blocks)) return false;
    Rig r={0};
    dyes(&r,e,captain,wisp);
    Stroke stroke=sampleStroke(sample,e,kind);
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
        underArmor(&r,&root,e,t,stroke,captain);
        arms(&r,&root,e,t,stroke,captain);
#ifdef DF_REPLAY_AUDIT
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
    if (!dfFigureBeginScaled(&r,pos,DFCarved,reach)) return false;
    dfFigureContours(detail);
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
    if (detail<=0) return false;
    int span=detail>230 ? DFBlockSize : DFLinearFaces;
    int blocks=(dfDrownedHelm.triangles+span-1)/span+(dfCoralCrown.triangles+span-1)/span;
    if (!dfFigureFits(at,scale,blocks)) return false;
    Rig r={0};
    dyes(&r,NULL,true,false);
    rootJoint(r.pose+UHead,at,PI,scale);
    r.pose[UBeard]=r.pose[UHead];
    if (!dfFigureBeginScaled(&r,at,DFCarved,scale)) return false;
    dfFigureContours(detail);
    drawModel(&r,&dfDrownedHelm);
    drawModel(&r,&dfCoralCrown);
    dfFigureEnd();
    return true;
}
