#include "DFClockwork.h"
#include "DFFigures.h"
#include "DFEffects.h"
#include "DFMaterials.h"
#include "animal.h"
#include "DFClockwork.inc"

// The CPU ember pass has a 1024-position scratch buffer per piece.
_Static_assert(COUNT(dfEscapement_points)<=1024 && COUNT(dfKeeperMask_points)<=1024 &&
               COUNT(dfKeeperGuards_points)<=1024, "Each mechanism fits in the ember pass");

static const uint8_t alloy[MAX_PAINTS]={
    [HIDE]=DFBrass,[BELLY]=DFBrass,[AMBER]=DFBrass,[CREST]=DFBrass,
    [RIDGE]=DFSteel,[ONYX]=DFSteel,[GLINT]=DFJewel
};

#ifdef DF_REPLAY_AUDIT
DFKeeperTrace dfKeeperTrace;
#endif

static float ease(float t) {
    t=clamp(t,0,1);
    return t*t*(3-2*t);
}

// Move from lift to contact without visiting the lowered idle pose in
// between. Frost can skip a counter update, so interpolate only adjacent
// values that actually changed. Never retime the hit, pulse or stagger.
void dfKeeperBeat(const Enemy *e,const Enemy *prior,float *windup,float *impact) {
    if (e->fading) return;
    *windup=*impact=0;
    if (e->wind) {
        float length=e->windLength ? e->windLength : e->pulse ? 72 : species[WARDEN].windup;
        float left=e->wind;
        if (prior && prior->wind==e->wind+1) left+=appleDisplay.poseBack;
        float drop=ease(1-left/(e->pulse ? 14 : 11));
        *windup=ease((length-left)/(.55f*length))*(1-drop);
        *impact=drop;
    } else if (e->state==RECOVER && e->wait>0) {
        int rest=e->pulse ? 83 : species[WARDEN].rest;
        float age=rest-e->wait;
        if (prior && age==0 && prior->wind==1) {
            *impact=ease(1-appleDisplay.poseBack/(e->pulse ? 14 : 11));
            *windup=1-*impact;
        } else if (age>=0) {
            if (prior && prior->wait==e->wait+1) age-=appleDisplay.poseBack;
            *impact=1-ease(age/(e->pulse ? 23 : 18));
        }
    }
}

static void movement(Rig *rig,const Enemy *e,float time,float windup,float impact) {
    Joint *p=rig->pose;
    V pivot={0,1.859f,0};
    // Two teeth a second, easing into the detent at each step. Evaluate
    // from the interpolated pose clock so pausing never advances the wheel.
    float tick=2*time;
    float wheel=(tick-.81f*sinf(2*PI*tick)/(2*PI))*(2*PI/16);
    float tension=ease(windup),release=ease(impact);
    float recoil=.035f*clamp(e->stun*.25f,0,1)*sinf(time*31);
    float pull=.237f*tension-.139f*release+recoil;
    rotateJoint(p+TENDRIL0,p+BODY,pivot,0,0,wheel+pull);
    rotateJoint(p+TENDRIL1,p+BODY,pivot,0,0,-2*wheel-2.54f*pull);
    // Move the core along its own axle. Leave clearance for the blades
    // as a fist rises and for the gear teeth when the body pitches.
    Joint *iris=p+TENDRIL1;
    float stroke=.046f*tension+.018f*release+.005f*(1+sinf(2*PI*tick));
    iris->pos=addV(iris->pos,scaleV(iris->z,stroke));
#ifdef DF_REPLAY_AUDIT
    dfKeeperTrace=(DFKeeperTrace){.wheel=wheel+pull,.iris=-2*wheel-2.54f*pull,
        .stroke=stroke,.windup=windup,.impact=impact};
    for (int i=0;i<2;++i)
        dfKeeperTrace.fist[i]=transform(p+TIP0+i,(V){i ? 1.201f : -1.201f,.57f,.65f});
#endif
}

// Light the nearby brass from the moving crystal. The lens glow falls away
// as the keeper turns its back. The depth buffer handles crossed fists.
static void crystal(const Rig *rig,const Enemy *e,float time,float windup) {
    float fade=e->fading ? clamp(1-(STILL_TICKS-e->fading)/7.f,0,1) : 1;
    if (fade<=0) return;
    const Joint *iris=rig->pose+TENDRIL1;
    V v=transform(iris,(V){0,1.859f,.698f});
    V n=iris->z;
    float facing=clamp(((eye.x-v.x)*n.x+(eye.y-v.y)*n.y+(eye.z-v.z)*n.z)*.89f,0,1);
    unsigned color=e->stun ? 0xfffbaf : e->wind ? 0xff8058 : 0x7df8ff;
    float charge=e->wind ? .28f+.72f*windup : 0;
    float glow=fade*(.36f+.48f*charge+.053f*sinf(time*4*PI));
#ifdef DF_REPLAY_AUDIT
    dfKeeperTrace.detailed=1;
    dfKeeperTrace.light=glow*facing;
#endif
    dfFXLight(v.x,v.y,v.z,1.43f+.36f*charge,color,glow);
    if (facing>0)
        dfFXFlare(v.x,v.y,v.z,.37f+.28f*charge,color,facing*glow);
}

void dfKeeper(Rig *rig,const Enemy *enemy,const Model *frame,const Model *hands,
              float time,float windup,float impact) {
    rig->finish=alloy;
    movement(rig,enemy,time,windup,impact);
    bool close=dfFigureBeginScaled(rig,rig->pose[BODY].pos,DFCarved,1.76f);
    drawEmbers(rig,frame,enemy->fading,3.56f);
    drawEmbers(rig,hands,enemy->fading,3.56f);
    if (close) {
        crystal(rig,enemy,time,windup);
        drawEmbers(rig,&dfEscapement,enemy->fading,3.56f);
        drawEmbers(rig,&dfKeeperMask,enemy->fading,3.56f);
        drawEmbers(rig,&dfKeeperGuards,enemy->fading,3.56f);
    }
    dfFigureEnd();
}
