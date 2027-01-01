#include "DFSeat.h"
#include "DFRowan.h"
#include "DFRime.h"
#include "hoofbeat.h"

static V delta(V a,V b) { return addV(a,scaleV(b,-1)); }
static float norm(V v) { return sqrtf(v.x*v.x+v.y*v.y+v.z*v.z); }

// Post at the trot, take a light seat through the gallop, rise clear
// of the saddle in a jump and settle back over the haunches on landing.
void dfSeatPose(Pose *p,const Game *g,HartSpring s) {
    float speed=p->speed;
    float turn=s.turn;
    float land=s.land;
    Hoofbeat motion=hoofbeat(speed);
    float gallop=motion.gallop;
    float phase=g->walk;
    float step=.5f*(1-cosf(2*phase-.58f));
    float bound=.5f*(1+sinf(phase-.32f));
    float rise=(1-s.tuck)*speed*((1-gallop)*(.025f+.039f*motion.trot)*step+
                                gallop*(.017f+.039f*bound));
    p->postBag=g->p.outfit==POST_RIDER;
    p->phase=phase;
    p->spring=s.tuck;
    p->vertical=s.arc;
    p->land=land;
    p->lift=.865f+rise+.064f*s.tuck-.017f*land;
    // skeleton adds another .265 radians as the weight comes down.
    p->lean=.083f+.17f*speed+.214f*s.tuck-.134f*s.arc-.161f*land+
            .054f*speed*sinf(phase-.49f);
    p->turn=.082f*turn+.033f*speed*sinf(phase-.41f);
    p->roll=-.147f*turn+.039f*speed*cosf(phase-.31f);
    p->turnSpeed=.48f*turn;
    p->crosswind=-.61f*turn+.12f*sinf(2.31f*p->elapsed);
    p->drape=(Point){.54f*turn+.109f*speed*sinf(phase-.714f),speed};
}

// The stirrup hangs from the saddle. Take the rise out of the ankle
// goal before solving the knee. A broad coat must not widen the horse.
void dfSeatLeg(Joint *j,const Pose *p,int i,float drop) {
    float s=i ? 1 : -1,x=s*.12f;
    V hip={x,.806f,0},knee={x,.437f,0},ankle={x,.111f,0};
    float reach=p->speed*sinf(p->phase-.68f);
    float brace=p->spring-.54f*p->land;
    float weight=.016f*reach+.012f*p->turnSpeed*s;
    float height=1.216f+.018f*brace+weight;
    V goal={s*.513f/norm(j[WAIST].x),height-drop,
            .175f+.018f*reach+.021f*brace+.015f*p->turnSpeed*s};
    if (p->rime) {
        // Rime carries the rider high on the neck between the sails.
        // Open the knees over the pad and keep the toes above the spar.
        float load=(1-.57f*p->speed)*sinf(p->phase-.583f);
        reach=.54f*load+.35f*p->speed;
        brace=.12f*load;
        goal=(V){s*.658f/norm(j[WAIST].x),1.749f+.013f*load-drop,
                 .085f+.028f*reach+.019f*s*p->turnSpeed};
    }
    Joint *thigh=j+THIGH_L+i,*shin=j+SHIN_L+i,*boot=j+BOOT_L+i;
    twoBones(thigh,shin,j+WAIST,hip,knee,goal,(V){s*1.56f,0,1},.326f);
    rotateJoint(boot,p->saddle ? p->saddle : j+WAIST,ankle,-.062f-.074f*reach+.057f*brace,.111f*s,-.045f*s);
    boot->pos=delta(transform(shin,ankle),vector(boot,ankle));
}

// Hold the pack close to the shoulder blades, with the two free ends
// of the coat lifting from under its lower seam. The ordinary road
// mantle can catch air all the way up to the clasp.
void dfSeatWear(Joint *j,const Pose *p) {
    bool mail=p->postBag;
    float run=p->speed,t=p->elapsed,phase=p->phase,bank=p->turnSpeed;
    float swing=run*sinf(phase-.94f);
    float drag=.247f*bank+.031f*sinf(2.89f*t)-.059f*swing;
    float breeze=.028f*sinf(3.53f*t)+.057f*swing;
    float rise=clamp(run+.18f*p->spring-.35f*p->land,0,1);
    float cape=mail ? -.211f+.043f*rise+.22f*breeze :
               .257f+.291f*rise+.059f*p->spring-.043f*p->land+breeze;
    rotateJoint(j+CAPE,j+RIBS,(V){0,1.31f,-.198f},cape,-.53f*drag,.47f*drag);
    if (mail) {
        rotateJoint(j+DFMail,j+CAPE,(V){0,1.146f,-.326f},
                    .009f+.023f*run*sinf(phase-1.46f),.077f*drag,.082f*drag);
        j[DFMail].pos=addV(j[DFMail].pos,scaleV(j[CAPE].z,-.038f));
    }
    float comb=.084f+.278f*rise+.078f*run*sinf(phase-.45f)+.021f*p->breath;
    rotateJoint(j+PLUME,j+NECK,(V){.043f,1.88f,-.298f},comb,-drag,drag);
    rotateJoint(j+MANE,j+NECK,(V){0,1.76f,0},.38f*comb,-.42f*drag,.21f*drag);
    for (int i=0;i<2;i++) {
        float s=i ? 1 : -1;
        float bend=.087f*run*sinf(phase-1.23f+.46f*s)+.054f*sinf(5.28f*t+.71f*s);
        rotateJoint(j+BRAID_L+i,j+NECK,(V){.237f*s,1.647f,0},
                    .57f*comb+bend,-drag,.162f*drag+.059f*rise*s);
        float fan=(mail ? .751f : .229f)+.166f*rise+.079f*p->spring+bend;
        rotateJoint(j+HEM_L+i,j+CAPE,(V){0,.748f,-.361f},
                    fan,-.073f*s*rise+.28f*drag,.083f*s+.86f*drag+.044f*swing);
    }
}

// Guide each rein over the shoulder and into the moving ring. The tip
// stays in the fist. Only the part between the two clasps can slacken.
void dfSeatTack(const Rig *r,const Pose *p,int i,V hand,V stud) {
    float s=i ? 1 : -1;
    const Joint *saddle=p->saddle,*boot=r->pose+BOOT_L+i;
    float follow=p->speed*sinf(p->phase-1.3f);
    float slack=.084f-.049f*p->speed+.017f*follow+.014f*s*p->turnSpeed;
    V line=delta(stud,hand);
    V sag={s*(.039f-.012f*follow),-slack,0};
    V bow=vector(saddle,sag);
    V last=hand;
    int n=appleDisplay.quality>=2 ? 7 : 4;
    float arc=0;
    for (int k=1;k<=n;k++) {
        float t=(float)k/n;
        V at=addV(addV(hand,scaleV(line,t)),scaleV(bow,4*t*(1-t)));
        V d=delta(at,last);
        limb(addV(last,scaleV(d,-.044f)),at,.014f,.014f,6,
             k==n ? 0xe9a844 : k==1 ? 0x8b4736 : 0x58303b);
        arc+=norm(d);
        last=at;
    }
    V tread=transform(boot,(V){s*.12f,.019f,.103f});
    V bar=scaleV(boot->x,.118f*s);
    V arch=transform(boot,(V){s*.12f,.189f,.115f});
    V corner=transform(saddle,(V){s*.423f,1.473f,.104f});
    V pin=transform(saddle,(V){s*.294f,1.483f,.042f});
    if (p->rime) {
        corner=transform(saddle,(V){s*.551f,1.881f,-.103f});
        pin=transform(saddle,(V){s*.339f,1.932f,-.072f});
    }
    limb(pin,corner,.027f,.019f,6,0x733935);
    limb(corner,arch,.022f,.017f,6,0x57283a);
    limb(delta(tread,bar),addV(tread,bar),.015f,.015f,6,0xe6a84f);
    for (int side=-1;side<=1;side+=2) {
        V gate=addV(addV(tread,scaleV(bar,side*.95f)),scaleV(boot->y,.093f));
        limb(addV(tread,scaleV(bar,side)),gate,.013f,.013f,6,0xb96533);
        limb(gate,arch,.013f,.012f,6,0xf3be59);
    }
#ifdef DF_REPLAY_AUDIT
    if (p->rime) {
        dfRimeTrace.hand[i]=hand;
        dfRimeTrace.tread[i]=tread;
        dfRimeTrace.slack[i]=arc-norm(line);
        dfRimeTrace.collar[i]=norm(delta(last,dfRimeTrace.socket[i]));
    } else if (dfReinsView) {
        DFRowanTrace *trace=&dfRowanTrace;
        trace->hand[i]=hand;
        trace->stud[i]=last;
        trace->tread[i]=tread;
        trace->slack[i]=arc-norm(line);
        trace->collar[i]=norm(delta(last,trace->socket[i]));
        V ankle={s*.12f,.111f,0};
        trace->ankleGap[i]=norm(delta(transform(boot,ankle),transform(r->pose+SHIN_L+i,ankle)));
        if (p->postBag) {
            trace->mail=transform(r->pose+DFMail,(V){0,.924f,-.521f});
            trace->roll=transform(r->pose+DFMail,(V){0,1.136f,-.32f});
        }
    }
#else
    (void)arc;
#endif
}
