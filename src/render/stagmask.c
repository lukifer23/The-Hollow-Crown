#include "dungeon.h"
#include "humanoid.h"

// Exercise clothing, wooden masks lined with felt and the old cork
// buckler. Hands and knees still use the traveler's two-bone solvers.
// Slots zero and one are the masks. Two is the traveler. Three is Dot.
enum { CLARET=0x8a2538, DRILL_RED=0xe0583e, COAL=0x30243b, MAPLE=0xd18043,
       CHAMOIS=0xffd677, COTTON=0xffefd8, POND=0x247782, RUSHES=0x8ff4d0 };

static float curve(float t) {
    return sinf(PI*clamp(t,0,1));
}
static void guardPose(Pose *p,float blow,float tuck,float guard,float feint,float arc) {
    p->weapon = SWORD;
    p->guard = true;
    p->ready = 1;
    p->plant = .42f;
    p->lean += .067f + .29f*blow - .11f*tuck + .12f*guard;
    p->turn = .24f+.25f*tuck-.55f*blow;
    p->lift -= .066f*blow+.035f*guard;
    p->arms = (GuardPose){
        .right={.41f-.22f*blow-.18f*arc, 1.026f+.474f*tuck+.164f*guard-.146f*feint, .38f+.351f*blow-.12f*tuck},
        .left={-.432f+.205f*guard, .968f+.26f*guard, .24f-.23f*blow+.378f*guard},
        .yaw=-.312f+.51f*tuck+.25f*blow-1.224f*arc+.317f*feint,
        .bend=-.732f-.796f*tuck+.764f*blow+.29f*guard-.54f*feint,.roll=-.616f};
}
void drillPose(const Game *g, Pose *p, int who) {
    const Yard *y = &g->yard;
    int t=y->time;
    *p = (Pose){.role=who==3?DOT:-1,.elapsed=t*DT,.breath=sinf(t*.048f+who),
                .phase=t*.125f+who,.nod=.042f*sinf(t*.113f+who)};
    if (y->mode == YARD_RETURN) {
        float pull=curve(t/29.f);
        p->guard=true;
        p->ready=1;
        p->lean=.083f+.16f*pull;
        p->lift=-.095f*pull;
        p->nod=.11f-.22f*pull;
        p->arms.right=(V){.307f,.924f,.205f};
        p->arms.left=(V){-.307f,.924f,.205f};
        V *hand=who==2?&p->arms.right:&p->arms.left;
        *hand=(V){who==2?.152f:-.152f,1.096f-.18f*pull,.546f};
        return;
    }
    if (!y->bout) {
        if (y->stepping && who-2==y->active) {
            p->phase = PI * (1 - y->stepping*.1f);
            p->stride = .82f;
            p->speed = 3.f;
            p->lift = .181f*sinf(p->phase);
        } else {
            p->nod = .16f;
            p->roll = .047f*p->breath;
        }
        return;
    }
    if (who==2) {
        float age = forms[SWEEP_OUT].duration - y->swing;
        float turn = y->swing ? curve((age-1)/14.f) : 0;
        float arc = y->swing ? curve((age-5)/15.f) : 0;
        float dodge = y->dash ? curve((14-y->dash)/14.f) : 0;
        float recoil = y->stun ? curve(y->stun/22.f) : 0;
        p->phase=y->pace;
        p->stride=y->stride;
        p->speed=4*y->stride;
        p->lean=.176f*y->stride-.29f*recoil+.326f*dodge;
        p->roll=-.381f*dodge*(y->dx*cosf(y->face)-y->dz*sinf(y->face));
        p->lift=-.147f*dodge;
        guardPose(p,turn,y->swing ? curve((age+1)/7.f) : 0,y->blocking?1:0,recoil,arc);
        return;
    }
    if (who==3) {
        bool holding = y->rival[y->active^1].mode == GUARD_SWAP;
        float push=holding ? .54f+.33f*sinf(t*.15f) : 0;
        p->stride = .23f+.17f*push;
        p->phase = t*.207f;
        guardPose(p,0,.18f,holding ? push : .16f,0,0);
        return;
    }
    const YardRival *r=y->rival+who;
    bool stag=who==STAG_MASK;
    bool rush=r->mode==YARD_RUSH, up=r->mode==LIFT_SHIELD;
    bool waiting=r->mode==GUARD_SWAP;
    float spent=r->mode==CATCH_BREATH || r->mode==PINNED_STEP ? clamp((r->length-r->age)*.092f,0,1) : 0;
    float cock=up ? clamp(r->age/15.f,0,1) : 0;
    float feint=up && !stag && !r->second && (r->run&1) ? curve((r->age-3)/19.f) : 0;
    if (up && !stag && y->protect)
        feint=curve((r->age-19)/23.f);
    float push=rush ? clamp((r->age+1)/4.f,0,1) : waiting && !y->traded ? .28f+.23f*sinf(t*.155f) : 0;
    float block=stag ? clamp(.26f+cock*.54f+.8f*push-spent,0,1) : .29f*waiting;
    p->speed=rush?6.9f:2;
    p->stride=rush?.94f:r->mode==FOLLOW_STEP?.53f:waiting?.31f:.043f;
    p->phase=t*(rush?.442f:.192f);
    p->lean=.15f*push+.29f*spent;
    p->nod+=.167f*spent+cock*(stag?.297f:-.06f);
    p->lift=-.091f*spent-.08f*cock;
    p->roll=spent*.16f+feint*.2f;
    guardPose(p,stag?.22f*push:push,cock*(1-.71f*feint),block,feint,!stag && rush ? curve(r->age/13.f) : 0);
}
static V atHead(const Rig *r, float x, float y, float z) {
    return transform(r->pose+NECK, (V){x,y,z});
}
static void mask(const Rig *r, bool stag, float flick) {
    Color outer=stag?CLARET:0x3c3c60, inner=stag?DRILL_RED:0xb6acd6;
    V forehead=atHead(r,0,1.887f,.236f), nose=atHead(r,0,1.509f,.431f);
    for(int i=-1;i<=1;i+=2) {
        V temple=atHead(r,.265f*i,1.797f,.131f), cheek=atHead(r,.192f*i,1.501f,.221f);
        tri(forehead,temple,nose,i>0?inner:outer);
        tri(temple,cheek,nose,inner);
        tri(cheek,nose,atHead(r,0,1.41f,.26f),outer);
        V stripe=atHead(r,.166f*i,1.738f,.313f);
        limb(stripe,atHead(r,.067f*i,1.649f,.376f),.054f,.032f,5,COAL);
        limb(atHead(r,.09f*i,1.663f,.394f),atHead(r,.136f*i,1.695f,.379f),.019f,.03f,5,CHAMOIS);
        if (stag) {
            V root=atHead(r,.15f*i,1.794f,.11f), fork=atHead(r,.232f*i,2.118f,.033f);
            V tip=atHead(r,.491f*i,2.408f,-.063f);
            limb(root,fork,.094f,.07f,6,MAPLE);
            limb(fork,tip,.078f,.044f,5,CHAMOIS);
            limb(tip,atHead(r,.51f*i,2.49f,-.076f),.08f,.054f,6,DRILL_RED);
            V end=atHead(r,.187f*i,2.382f,.099f);
            limb(fork,end,.054f,.036f,5,CHAMOIS);
            limb(end,atHead(r,.161f*i,2.434f,.116f),.072f,.047f,6,DRILL_RED);
            tri(temple,atHead(r,.474f*i,1.981f,.03f),atHead(r,.228f*i,1.932f,-.068f),inner);
        } else {
            V root=atHead(r,.097f*i,1.776f,.053f);
            V middle=atHead(r,.182f*i,2.211f,-.103f);
            V tip=atHead(r,i*(.227f+.104f*flick),2.567f,-.191f-.252f*flick);
            limb(root,middle,.067f,.127f,6,outer);
            limb(middle,tip,.128f,.044f,6,COTTON);
            limb(atHead(r,.172f*i,2.19f,.021f),atHead(r,i*(.213f+.086f*flick),2.532f,-.148f-.248f*flick),.064f,.03f,5,0xef889d);
        }
    }
    limb(nose,atHead(r,0,1.491f,.477f),.073f,.05f,6,stag?COAL:0xee7784);
    limb(forehead,atHead(r,0,1.78f,.337f),.041f,.018f,5,CHAMOIS);
}
static void buckler(const Rig *r, int who, const Yard *y) {
    V hand=grip(r,0);
    const Joint *waist=r->pose+WAIST;
    V out=vector(waist,(V){-.21f,.11f,1});
    V back=addV(hand,scaleV(out,.072f)), front=addV(back,scaleV(out,.112f));
    float size=who==STAG_MASK?.584f:who==3?.366f:.314f;
    Color surface=who==STAG_MASK?CLARET:who==3?MAPLE:POND;
    limb(back,front,size,size*.945f,10,who==2 && y->guard?RUSHES:CHAMOIS);
    limb(front,addV(front,scaleV(out,.055f)),size*.87f,size*.827f,10,surface);
    limb(front,addV(front,scaleV(out,.137f)),size*.32f,size*.145f,7,who==2 && y->guard?COTTON:CHAMOIS);
    if (who==STAG_MASK)
        for(int k=-1;k<=1;k+=2) {
            V root=addV(front,vector(waist,(V){.093f*k,.067f,.078f}));
            V tip=addV(front,vector(waist,(V){.271f*k,.324f,.097f}));
            limb(root,tip,.042f,.028f,5,CHAMOIS);
        }
}
void drillKit(const Rig *r, const Pose *p, int who, const Yard *y) {
    if (y->mode==YARD_RETURN) {
        heldRope(who==2?-1:1,grip(r,who==2),y->time);
        return;
    }
    if (!y->bout)
        return;
    if (who==STAG_MASK || who==HARE_MASK)
        mask(r,who==STAG_MASK,sinf(y->time*.191f)*.24f+.44f+clamp(p->lean*.8f,0,.34f));
    if (who!=HARE_MASK)
        buckler(r,who,y);
    if (who==3)
        return;
    V hand=grip(r,1), axis=vector(r->pose+WAIST,shaft(p->arms));
    V start=addV(hand,scaleV(axis,-.181f)), guard=addV(hand,scaleV(axis,.146f));
    V end=addV(hand,scaleV(axis,who==STAG_MASK?.611f:.982f));
    limb(start,guard,.036f,.044f,5,MAPLE);
    limb(guard,addV(guard,scaleV(axis,.063f)),.119f,.125f,7,who==2?RUSHES:CHAMOIS);
    limb(guard,end,.081f,.062f,7,COTTON);
    limb(end,addV(end,scaleV(axis,.083f)),.079f,.041f,7,who==2?POND:DRILL_RED);
    if (who==2 && y->fit) {
        Joint h;
        rotateJoint(&h,r->pose+WAIST,(V){0},p->arms.bend,p->arms.yaw,p->arms.roll);
        h.pos=hand;
        gripFitting(&h,y->fit);
    }
}
