#include "DFWarden.h"
#include "DFFigures.h"
#include "DFMarch.h"
#include "DFMaterials.h"
#include "pelt.h"

enum {
    RSeat,RCoat,RBoot0,RBoot1,RHead,RJaw,REye0,REye1,RBrow0,RBrow1,RFin0,RFin1,
    RWhisker0,RWhisker1,RBeard0,RBeard1,RBeard2,RLeaf0,RLeaf1,RLeaf2,RHat,
    RUpper0,RUpper1,RLower0,RLower1,RCup,RHand,ROar,RGuest
};
enum {
    RSkin,RShade,RMoss,RChin,RCream,RDeep,RBlack,RGlint,RAmber,RHoney,
    RSedge,RReed,RTip,RWeed,RCloth,RRiver,RSlate,RInk,RTrim,RBrass,
    RStraw,RBrim,RRed,RBlue,RChina,RLeather,RSole,RHide,RHem,RWood,RLinen,RDyes
};
_Static_assert(RGuest<MAX_JOINTS && RDyes<=MAX_PAINTS,"River Warden rig");
#include "DFWarden.inc"

#ifdef DF_REPLAY_AUDIT
DFWardenTrace dfWardenTrace;
#endif

static void dye(Rig *r) {
    static const Color inks[]={
        0x70a595,0x345564,0x508579,0x9cc09b,0xffe1a0,0x382738,0x171324,0xfff7da,
        0xe09c41,0xffdd74,0x61804a,0x7f9f57,0xadb75b,0x305e4e,0x365673,0x28415e,
        0x557b8b,0x182a43,0x4bb4ad,0xc78636,0xe6af50,0x9c592f,0xd84a41,0x2c79b3,
        0xb7ebff,0x794134,0x311f27,0x9c5f43,0xffc483,0xbd804a,0xffe8b4
    };
    _Static_assert(COUNT(inks)==RDyes,"Warden paints");
    static const uint8_t finish[MAX_PAINTS]={
        [RBlack]=DFJewel,[RGlint]=DFJewel,[RAmber]=DFJewel,
        [RCloth]=DFCloth,[RRiver]=DFCloth,[RSlate]=DFSlateFloor,[RInk]=DFCloth,
        [RBrass]=DFBrass,[RTrim]=DFGlaze,[RChina]=DFGlaze,[RBlue]=DFGlaze,
        [RLeather]=DFHide,[RHide]=DFHide,[RLinen]=DFCloth,[RRed]=DFCloth
    };
    paintRig(r,inks,RDyes);
    r->finish=finish;
}

static Joint at(const Joint *base,V center) {
    Joint j=*base;
    j.pos=transform(base,center);
    return j;
}

// The grip and the pillow share a rigid pole. Neither shortens as the
// padded end turns toward the camera. The little one stays on the same
// side of the screen as the player's chosen guard.
static Joint oarFrame(const Joint *base,V hand,V axis,float size,bool guest) {
    V y=unit(axis), x;
    if (guest) x=unit(cross3(y,(V){0,0,1}));
    else x=unit(add((V){1,0,0},y,-y.x));
    V z=cross3(x,y);
    return (Joint){transform(base,hand),scaleV(vector(base,x),size),
                   scaleV(vector(base,y),size),scaleV(vector(base,z),size)};
}

typedef struct {
    V palm;
    float raise,down,lean,side,age;
} Paddle;

// A constant-speed middle and eased end caps keep the whole stroke
// within nine ticks. A normalized straight blend would race through
// the middle, particularly on the large overhead arc.
static float followThrough(float t) {
    const float soft=.175f;
    t=clamp(t,0,1);
    if (t<soft) return .5f*t*t/(soft*(1-soft));
    if (t>1-soft) return 1-.5f*(1-t)*(1-t)/(soft*(1-soft));
    return (t-.5f*soft)/(1-soft);
}
static V rollFrom(V a,V b,float u) {
    float angle=acosf(clamp(dot3(a,b),-1,1));
    if (angle<.002f) return unit(between3(a,b,u));
    return unit(addV(scaleV(a,sinf((1-u)*angle)),scaleV(b,sinf(u*angle))));
}

static Paddle swing(Joint *p,const Game *g,const Joint *base,float t) {
    const OarBout *b=&g->oars;
    int direction=oarSide(b->turn), k=direction+1;
    static const V high[]={{2.56f,3.57f,1.07f},{.541f,4.428f,1.859f},{-.07f,3.454f,2.122f}};
    static const V hood[]={{.87f,.46f,.25f},{-.118f,.926f,-.352f},{-.907f,.385f,.18f}};
    static const V meet[]={{1.54f,2.44f,1.824f},{.882f,3.24f,2.064f},{.07f,2.64f,1.87f}};
    float age=b->land ? OAR_LAND-b->land-appleDisplay.ride.age : 0;
    float recover=1-easy(13,34,age);
    float up=easy(0,1,b->swing);
    float over=followThrough(age/9);
    float bounce=b->blocked ? .127f*sinf(PI*easy(9,18,age)) : 0;
    float down=over-bounce;
    // Return through the middle instead of reversing the blow. Wait
    // indefinitely at the top when the peaceful rules require it.
    V rest={1.514f,2.32f+.032f*sinf(t*1.81f),1.55f};
    V ready=unit((V){.187f,1,.092f});
    V lift=between3(rest,high[k],up);
    V target={-.73f*direction,direction ? 2.133f : 2.194f,4.433f};
    V land=unit(add(target,meet[k],-1));
    V palm=between3(lift,meet[k],down);
    palm=between3(rest,palm,recover);
    V rising=unit(between3(ready,hood[k],up));
    V axis=rollFrom(rising,land,down);
    axis=unit(between3(ready,axis,recover));
    p[ROar]=p[RHand]=oarFrame(base,palm,axis,1,false);

    float block=easy(0,6,age)*(1-easy(16,32,age));
    V start={.45f,.8f+.019f*sinf(2*t),4.55f};
    V hand=b->guard ? (V){-.622f*b->guard,.798f,4.55f} : (V){.707f,2.04f,4.544f};
    V slant=b->guard ? (V){-.121f*b->guard,1.6f,-.094f} : (V){-1.55f,.037f,0};
    V grip=between3(start,hand,block);
    // The borrowed shaft catches the overhead pad. On a side guard
    // it is the two thicker cushions that should meet.
    grip.z+=(b->guard ? .376f : .265f)*block;
    V directionHeld=between3((V){-1,.923f,-.089f},slant,block);
    p[RGuest]=oarFrame(base,grip,directionHeld,.533f,true);
    return (Paddle){palm,up*(1-down)*recover,down*recover,(up-.23f*down)*recover,direction,age};
}

// The dialogue can be tapped away in the middle of a word. Finish the
// cup gesture and let the jaw settle in the world after the panel closes.
typedef struct { float greeting,nod,syllable,look,attention; } Reply;
static struct {
    int time,slot;
    bool present;
    Reply before,now;
} voice;

static Reply response(const Game *g) {
    float word=g->page==TALK && g->dialog==RIVER_WARDEN ? g->speaking : 0;
    float greeting=easy(0,19,word)*(1-easy(45,89,word));
    float speak=easy(0,6,word)*(1-easy(103,151,word));
    return (Reply){greeting,greeting*sinf(.122f*word-.11f),
                   speak*(.55f+.19f*sinf(.231f*word)+.26f*sinf(.485f*word-.33f)),
                   -clamp(atan2f(g->p.x,15.4f-g->p.z),-.71f,.71f),
                   1-easy(3.4f,9.58f,dist(g->p.x,g->p.z-15.4f))};
}

void dfWardenAdvance(const Game *g) {
    if (!g || g->p.area!=CHOIR || g->page<PLAY) {
        voice.present=false;
        return;
    }
    bool same=voice.present && voice.slot==g->slot;
    if (same && voice.time==g->poseTime) return;
    Reply r=response(g);
    voice.before=same && voice.time+1==g->poseTime ? voice.now : r;
    Reply last=voice.before;
    voice.now.greeting=fmaxf(r.greeting,last.greeting-.062f);
    voice.now.syllable=fmaxf(r.syllable,last.syllable-.183f);
    voice.now.nod=last.nod+clamp(r.nod-last.nod,-.148f,.148f);
    // The lesson moves the traveler from the rack to the middle of
    // the floor in one tick. Turn to follow at the neck's own speed.
    voice.now.look=last.look+clamp(r.look-last.look,-.021f,.021f);
    voice.now.attention=last.attention+clamp(r.attention-last.attention,-.037f,.037f);
    voice.present=true;
    voice.slot=g->slot;
    voice.time=g->poseTime;
}

static Reply sampleReply(const Game *g) {
    if (!voice.present || voice.time!=g->poseTime || voice.slot!=g->slot) return response(g);
    Reply r=voice.now;
    float f=appleDisplay.poseBack;
    r.greeting+=(voice.before.greeting-r.greeting)*f;
    r.nod+=(voice.before.nod-r.nod)*f;
    r.look+=(voice.before.look-r.look)*f;
    r.attention+=(voice.before.attention-r.attention)*f;
    r.syllable+=(voice.before.syllable-r.syllable)*f;
    return r;
}

static void listen(Joint *p,const Joint *base,float t,Paddle stroke,float breath,
                   float attention,Reply reply) {
    float look=reply.look;
    float lift=stroke.raise, land=stroke.down;
    float greeting=reply.greeting, syllable=reply.syllable;
    float dip=.037f*sinf(1.55f*t+.58f)+.118f*attention+.071f*land;
    dip+=.068f*reply.nod;
    float turn=look*.71f-.18f*stroke.side*lift;
    float tip=.021f*sinf(1.713f*t)+.074f*greeting+.057f*lift;
    Joint head=at(base,(V){.363f*sinf(turn)+.121f*stroke.lean,
                  3.895f+.053f*breath-.054f*attention+.091f*lift-.128f*land,
                  .771f+.118f*attention+.123f*land});
    rotateJoint(p+RHead,&head,(V){0},dip,turn,tip);
    rotateJoint(p+RJaw,p+RHead,(V){0,-.212f,.047f},.01f+.112f*syllable+.013f*breath,0,0);
    for (int j=0;j<3;++j) {
        float wave=t*1.617f+j*.96f;
        // Heavy reeds follow the jaw but hang down under their own weight.
        rotateJoint(p+RBeard0+j,p+RJaw,(V){.567f*(j-1),-.397f,.69f},
                    -.68f*dip-.048f*syllable-.098f-.066f*sinf(wave),
                    .066f*cosf(wave)-.157f*turn,.084f*sinf(wave*.81f)-.616f*tip);
        rotateJoint(p+RLeaf0+j,p+RBeard0+j,(V){.574f*(j-1),-.926f,.978f},
                    .104f*sinf(wave-.859f)+.136f*land,0,
                    .089f*sinf(wave*.81f-.871f)-.105f*turn);
    }
    float blink=fmodf(t+.223f*sinf(t*.893f),5.121f);
    float open=.061f+.939f*easy(.012f,.152f,fabsf(blink-.204f));
    for (int j=0;j<2;++j) {
        float s=j ? 1 : -1;
        p[REye0+j]=p[RHead];
        Joint *eyeJoint=p+REye0+j;
        // Keep the gaze anchored to the eye socket, even fully closed.
        float closure=open*(1-.139f*land);
        float move=.19f*(1-closure)-.028f*attention+.029f*lift;
        eyeJoint->pos=add(eyeJoint->pos,eyeJoint->y,move);
        eyeJoint->pos=add(eyeJoint->pos,eyeJoint->x,.074f*(look-turn));
        eyeJoint->y=scaleV(eyeJoint->y,closure);
        float wonder=greeting*(j ? .102f : .061f)+.043f*syllable;
        float tilt=s*(.168f*lift-.213f*land+.128f*greeting);
        rotateJoint(p+RBrow0+j,p+RHead,(V){s*.449f,.457f,.772f},0,0,tilt);
        p[RBrow0+j].pos=add(p[RBrow0+j].pos,p[RHead].y,wonder-.07f*(1-open));
        rotateJoint(p+RFin0+j,p+RHead,(V){s*.872f,.109f,-.028f},
                    .077f*sinf(t*3.24f+j),s*(.121f*sinf(2.1f*t+.61f*j)-.241f*greeting),
                    s*(.119f*lift-.05f*land));
        rotateJoint(p+RWhisker0+j,p+RHead,(V){s*.575f,-.172f,.872f},
                    .078f*sinf(2.2f*t+s),.046f*turn,s*(.06f*sinf(2.88f*t+.681f*j)
                    -.094f*land+.078f*syllable+.052f*greeting));
    }
    Joint straw=at(p+RHead,(V){-.148f,.788f,-.106f});
    rotateJoint(p+RHat,&straw,(V){0},.024f*sinf(1.497f*t)-.041f*land,.087f,
                .142f-.32f*tip+.019f*sinf(1.49f*t));
#ifdef DF_REPLAY_AUDIT
    dfWardenTrace.openness=open;
    dfWardenTrace.voice=syllable;
    dfWardenTrace.brow=transform(p+RBrow1,(V){.395f,.513f,.845f});
    dfWardenTrace.lip=transform(p+RJaw,(V){0,-.351f,1.03f});
    dfWardenTrace.reed=transform(p+RLeaf1,(V){0,-1.416f,1.019f});
#endif
}

static void sleeve(Joint *bone,const Joint *base,V bottom,V top) {
    V y=add(top,bottom,-1), up=unit(y);
    V x=unit(cross3(up,(V){0,0,1}));
    V z=cross3(x,up);
    *bone=(Joint){transform(base,bottom),vector(base,x),vector(base,y),vector(base,z)};
}

static void arms(Joint *p,const Joint *base,float t,Paddle stroke,float breath,float greeting) {
    // The cup stays level even while the other hand swings across the
    // body. Draw the tea and both sides of the handle with its fingers.
    V cup={-1.158f-.124f*stroke.raise+.062f*greeting,
           2.188f+.04f*breath+.192f*greeting+.031f*stroke.down,
           1.857f+.036f*sinf(t*1.27f)+.092f*greeting};
    Joint wrist=at(base,cup);
    rotateJoint(p+RCup,&wrist,(V){0},0,.113f*sinf(t*1.16f)+.054f*greeting,0);
    for (int i=0;i<2;++i) {
        float s=i ? 1 : -1;
        V socket={s*1.345f,2.726f+.041f*breath,.232f};
        if (i) {
            socket.y+=.287f*stroke.raise-.12f*stroke.down;
            socket.x-=.282f*stroke.side*stroke.raise+.131f*stroke.down;
            socket.z+=.228f*stroke.raise+.241f*stroke.down;
        }
        V end=i ? stroke.palm : cup;
        V line=add(end,socket,-1);
        float reach=sqrtf(dot3(line,line));
        if (reach>2.37f) socket=add(socket,line,1-2.37f/reach);
        // Aim the oar elbow out past the coat. A backward pole becomes
        // parallel to the line of reach as the hand crosses the face.
        V pole=i ? (V){1,-.74f+.23f*stroke.raise,.391f} : (V){-.832f,-.782f,-.632f};
        V elbow=dfBend(socket,end,pole,1.216f,1.193f);
        sleeve(p+RUpper0+i,base,elbow,socket);
        sleeve(p+RLower0+i,base,end,elbow);
#ifdef DF_REPLAY_AUDIT
        dfWardenTrace.shoulder[i]=transform(p+RUpper0+i,(V){0,1,0});
        dfWardenTrace.elbow[i]=p[RUpper0+i].pos;
        dfWardenTrace.wrist[i]=p[i ? RHand : RCup].pos;
#endif
    }
}

static void pose(Joint *p,const Game *g,float t) {
    float breath=sinf(1.539f*t+.027f*sinf(2.8f*t));
    Reply reply=sampleReply(g);
    float attention=reply.attention;
    float greeting=reply.greeting;
    Joint *base=p+RSeat;
    rootJoint(base,(V){0,0,15.4f},PI,1);
    for (int i=0;i<2;++i) {
        float s=i ? 1 : -1;
        Joint boot=at(base,(V){1.037f*s,0,1.933f});
        rotateJoint(p+RBoot0+i,&boot,(V){0},0,.121f*s,0);
    }
    Paddle stroke={0};
    if (g->page==OAR_BOUT) stroke=swing(p,g,base,t);
    else {
        stroke.palm=(V){1.088f,1.758f+.009f*breath+.13f*greeting,1.886f};
        Joint rest=at(base,stroke.palm);
        rotateJoint(p+RHand,&rest,(V){0},.084f+.021f*breath-.202f*greeting,-.161f,.051f*greeting);
    }
    float bow=.026f*breath+.071f*attention+.055f*stroke.down;
    rotateJoint(p+RCoat,base,(V){0,1.28f,0},bow,-.134f*stroke.lean,.048f*stroke.raise);
    listen(p,base,t,stroke,breath,attention,reply);
    arms(p,base,t,stroke,breath,greeting);
#ifdef DF_REPLAY_AUDIT
    dfWardenTrace.cup=transform(p+RCup,(V){.492f,.118f,.169f});
    dfWardenTrace.rim=transform(p+RCup,(V){.492f,.118f,.27f});
    dfWardenTrace.age=stroke.age;
    if (g->page==OAR_BOUT) {
        dfWardenTrace.shaft=p[ROar].pos;
        dfWardenTrace.tip=transform(p+ROar,(V){0,3.047f,0});
        dfWardenTrace.loan=p[RGuest].pos;
        dfWardenTrace.spare=transform(p+RGuest,(V){0,3.047f,0});
    }
#endif
}

bool dfDrawWarden(const Game *g,float t) {
#ifdef DF_REPLAY_AUDIT
    dfWardenTrace=(DFWardenTrace){0};
#endif
    V center={0,2.53f,15.4f};
    float pixels=dfFigurePixels(center,4.13f,4.97f);
    bool bout=g->page==OAR_BOUT;
    // The Warden is almost five metres high even when seated. Keep
    // the normal figure budget available for the visitor and clothing.
#define PAIR(part) {&dfRiver##part##Small,&dfRiver##part}
    const Model *const pieces[][2]={
        PAIR(Cheeks),PAIR(Eyes),PAIR(Whiskers),PAIR(Reeds),PAIR(Boater),
        PAIR(Coat),PAIR(Slates),PAIR(Trousers),PAIR(Patches),PAIR(Sleeves),PAIR(Service),
        {bout ? &dfRiverClaspSmall : &dfRiverRestingSmall,
         bout ? &dfRiverClasp : &dfRiverResting},
        PAIR(Oar),PAIR(Spare)
    };
#undef PAIR
    int count=COUNT(pieces)-(bout ? 0 : 2);
    int blocks[2]={0};
    for (int k=0;k<2;++k) {
        int step=DFLinearFaces;
        for (int j=0;j<count;++j) blocks[k]+=(pieces[j][k]->triangles+step-1)/step;
    }
    bool near=pixels>157 && dfFigureFits(center,2.55f,blocks[1]);
    Rig r={0};
    dye(&r);
    pose(r.pose,g,t);
    if (!dfFigureBeginLinear(&r,DFCarved,blocks[near])) return false;
    for (int j=0;j<count;++j) {
        const Model *part=pieces[j][near];
        drawModel(&r,part);
#ifdef DF_REPLAY_AUDIT
        dfWardenTrace.triangles+=part->triangles;
#endif
    }
    dfFigureEnd();
    return true;
}
