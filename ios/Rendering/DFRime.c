#include "DFRime.h"
#include "DFFigures.h"
#include "DFMaterials.h"
#include "frost.h"

enum {
    RChest,RThroat,RFirst,RSecond,RThird,RTip,RFan0,RFan1,
    RSail0,RSail1,RWrist0,RWrist1,RPinion0,RPinion1,RQuills0,RQuills1,
    RUpper0,RUpper1,RUpper2,RUpper3,RLower0,RLower1,RLower2,RLower3,
    RPaw0,RPaw1,RPaw2,RPaw3,RClaw0,RClaw1,RClaw2,RClaw3
};
enum {
    RWhite,RPearl,RButter,RSky,RHoar,RIce,RFrost,RAzure,RBlue,RLapis,
    RGold,RHoney,RRed,RClaret,RLeather,RLamp,RDyes
};
_Static_assert((int)RClaw3<MAX_JOINTS && (int)RDyes<=MAX_PAINTS,"Rime's winter coat");
#include "DFRime.inc"

#ifdef DF_REPLAY_AUDIT
DFRimeTrace dfRimeTrace;
#endif

static const Color winter[RDyes]={
    0xe2f4ff,0xc4e9f4,0xffefc9,0x7ba2c1,0x90cce7,0x79c6e5,0x99fcff,0x337eac,0x29547e,0x1d365e,
    0xffce58,0xd88b35,0xbc3533,0x842e3d,0x5e3636,0xfff7aa
};
static const uint8_t finish[MAX_PAINTS]={
    [RWhite]=DFFlightFeather,[RPearl]=DFFlightFeather,[RSky]=DFScute,[RHoar]=DFScute,
    [RIce]=DFFlightFeather,[RAzure]=DFFlightFeather,[RBlue]=DFFlightFeather,
    [RLapis]=DFFlightFeather,[RHoney]=DFMetalwork,[RLamp]=DFJewel
};
static float ease(float x) {
    x=clamp(x,0,1);
    return x*x*(3-2*x);
}

// A feather refreshes the boost clock. A second one during a glide
// should not kick the wings back to their unloaded shape in one frame.
float dfRimeThrust(float ticks,float carried) {
    float in=ease((105-ticks)/16.f);
    return ease(ticks/16.f)*(carried+(1-carried)*in);
}

static void paws(Joint *j,const Flight *f,float tuck,float stroke,float reach) {
    // The upper arm rocks back while the thigh swings forward. Successive
    // folds draw the heel and the knuckles up under the coat at speed.
    // Angles here are relative to the chest, resolved at each pivot.
    for (int i=0;i<4;i++) {
        bool back=i>=2;
        int s=i%2 ? 1 : -1;
        V hip=back ? (V){.623f*s,.985f,-1.383f} : (V){.751f*s,1.036f,.645f};
        V knee=back ? (V){.903f*s,.338f,-.929f} : (V){1.01f*s,.381f,.187f};
        V ankle=back ? (V){.974f*s,.186f,-1.911f} : (V){.922f*s,-.038f,.852f};
        V digits=back ? (V){.926f*s,-.018f,-2.347f} : (V){.89f*s,-.303f,.984f};
        float turn=s*f->bank;
        float phase=f->beat-(back ? .96f : .34f)+s*.095f;
        float drive=stroke*sinf(phase),lag=stroke*sinf(phase-.67f);
        float lower=stroke*sinf(phase-1.04f),curl=stroke*sinf(phase-1.45f);
        float upper=back ? -.045f-.152f*tuck+.079f*drive+.106f*turn :
                            .039f+.126f*tuck-.106f*drive-.086f*turn-.118f*reach;
        float shin=back ? -.238f+.307f*tuck+.125f*lag-.197f*turn-.181f*reach :
                           -.112f-.191f*tuck-.127f*lag+.097f*turn+.199f*reach;
        float heel=back ? -.78f+.652f*tuck+.183f*lower-.254f*turn-.203f*reach :
                           .209f+.598f*tuck+.154f*lower+.187f*turn-.179f*reach;
        float claw=back ? -1.164f+.937f*tuck+.225f*curl-.14f*turn-.35f*reach :
                           .207f+.917f*tuck+.233f*curl+.162f*turn-.321f*reach;
        float splay=(1-tuck)*.092f+.044f*drive;
        rotateJoint(j+RUpper0+i,j+RChest,hip,upper,-.039f*s,s*(.043f+splay));
        rotateJoint(j+RLower0+i,j+RUpper0+i,knee,shin-upper,s*.073f,-s*.071f);
        rotateJoint(j+RPaw0+i,j+RLower0+i,ankle,heel-shin,s*(.108f+.086f*lag),s*.093f*lower);
        rotateJoint(j+RClaw0+i,j+RPaw0+i,digits,claw-heel,0,s*.096f*curl);
#ifdef DF_REPLAY_AUDIT
        dfRimeTrace.hip[i]=transform(j+RUpper0+i,hip);
        dfRimeTrace.knee[i]=transform(j+RLower0+i,knee);
        dfRimeTrace.ankle[i]=transform(j+RPaw0+i,ankle);
        dfRimeTrace.foot[i]=transform(j+RClaw0+i,digits);
        V toe=back ? (V){0,-.248f,-.275f} : (V){0,-.257f,-.208f};
        dfRimeTrace.claw[i]=transform(j+RClaw0+i,addV(digits,toe));
#endif
    }
}

static void wings(Joint *j,const Joint *original,const Flight *f) {
    const int source[]={DRAGON_CHEST,THROAT,HAUNCH,RUDDER,TAIL_MID,TAIL_FIN,FAN_L,FAN_R,
                        SAIL_L,SAIL_R,WRIST_L,WRIST_R,PINION_L,PINION_R};
    _Static_assert(COUNT(source)==RQuills0,"all of the courier's hinges");
    for (int i=0;i<COUNT(source);i++) j[i]=original[source[i]];
    float glide=ease((f->speed-1.3f)/18.f);
    float dive=ease(f->angle*3.2f);
    float rise=ease(f->climb*.121f);
    float stretch=ease((f->takeoff+appleDisplay.air.takeoff)/53.f);
    float tuck=ease(.82f*glide+.26f*dive+.17f*rise);
    float stroke=1-.69f*glide*(1-.82f*rise);
    paws(j,f,tuck,stroke,stretch);
    for (int i=0;i<2;i++) {
        int s=i ? 1 : -1;
        // In recovery the loose primaries bend aft after the outer
        // spar. The slipstream flattens the camber on a long glide.
        float flex=stroke*sinf(f->beat-2.64f),drag=stroke*cosf(f->beat-2.27f);
        rotateJoint(j+RQuills0+i,j+RPinion0+i,(V){4.801f*s,1.415f,.682f},
                    -.078f*drag+.049f*dive,s*(.109f*drag+.066f*glide),
                    s*(.172f*flex-.091f*rise)+.097f*f->bank);
#ifdef DF_REPLAY_AUDIT
        dfRimeTrace.socket[i]=transform(j+RChest,(V){s*.282f,2.016f,.443f});
        dfRimeTrace.shoulder[i]=transform(j+RSail0+i,(V){s*.769f,1.236f,.344f});
        dfRimeTrace.elbow[i]=transform(j+RWrist0+i,(V){s*2.933f,1.673f,1.153f});
        dfRimeTrace.wrist[i]=transform(j+RPinion0+i,(V){s*3.967f,1.54f,.88f});
        dfRimeTrace.tip[i]=transform(j+RPinion0+i,(V){s*5.834f,1.346f,.471f});
        dfRimeTrace.primary[i]=transform(j+RQuills0+i,(V){s*6.836f,1.248f,-1.269f});
        dfRimeTrace.fan[i]=transform(j+RFan0+i,(V){s*1.419f,.657f,-5.703f});
#endif
    }
#ifdef DF_REPLAY_AUDIT
    dfRimeTrace.pad=transform(j+RChest,(V){0,1.941f,-.217f});
    dfRimeTrace.tail=transform(j+RTip,(V){0,.472f,-6.62f});
    dfRimeTrace.speed=f->speed;
    dfRimeTrace.climb=f->climb;
    dfRimeTrace.stroke=f->beat;
    dfRimeTrace.tuck=tuck;
#endif
}

bool dfRimeCoat(const Game *g,const Joint *courier) {
#define PAIR(name) {&dfRime##name##Small,&dfRime##name}
    static const Model *const parts[][2]={
        PAIR(Mantle),PAIR(Train),PAIR(Post),PAIR(Shoulder),PAIR(Haunch),
        PAIR(Forefeet),PAIR(Hindfeet),PAIR(Port),PAIR(Starboard),
        PAIR(LeftFlight),PAIR(LeftCoverts),PAIR(RightFlight),PAIR(RightCoverts)
    };
#undef PAIR
    // Keep the same articulated silhouette if the lower tiers cannot
    // retain the fine surface. Leave room for the head and the rider.
    int blocks[2]={0},faces[2]={0};
    for (int i=0;i<COUNT(parts);i++) for (int k=0;k<2;k++) {
        int n=parts[i][k]->triangles;
        blocks[k]+=(n+DFLinearFaces-1)/DFLinearFaces;
        faces[k]+=n;
    }
    int room=(COUNT(verts)-nv)/3;
    if (room<faces[0]+3800) return false;
    V at=courier[DRAGON_CHEST].pos;
    bool fine=room>=faces[1]+3800 && dfFigureFits(at,2.85f,blocks[1]);
    Rig r={0};
    wings(r.pose,courier,&g->flight);
    paintRig(&r,winter,RDyes);
    if (g->p.feathers==ALL_PLUMES) {
        pigment(&r,RFrost,0xffea92);
        pigment(&r,RAzure,0x595bc1);
        pigment(&r,RLapis,0x402361);
    }
    r.finish=finish;
    if (!dfFigureBeginLinear(&r,DFWing,blocks[fine])) fine=false;
    for (int i=0;i<COUNT(parts);i++) drawModel(&r,parts[i][fine]);
    dfFigureEnd();
#ifdef DF_REPLAY_AUDIT
    dfRimeTrace.faces=faces[fine];
#endif
    return true;
}