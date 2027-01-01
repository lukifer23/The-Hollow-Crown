#include "DFShepherd.h"
#include "DFMarch.h"
#include "DFFigures.h"
#include "DFMaterials.h"

enum {
    SRump,SChest,SThroat,SNape,SSkull,SJaw,SLid0,SLid1,SFin0,SFin1,
    STrain0,STrain1,STrain2,STrain3,STrain4,STrain5,
    SUpper0,SUpper1,SUpper2,SUpper3,SLower0,SLower1,SLower2,SLower3,
    SAnkle0,SAnkle1,SAnkle2,SAnkle3,SPaw0,SPaw1,SPaw2,SPaw3
};
enum {
    SCoral,SRusset,SFlame,SHoney,SClaret,SPlum,SDusk,SCopper,SBiscuit,SCream,
    SButter,STusk,SMouth,SInk,SBlue,SOpal,SGleam,SDyes
};
_Static_assert((int)SPaw3<MAX_JOINTS && (int)SDyes<=MAX_PAINTS,"sailback rig");
#include "DFShepherd.inc"

#ifdef DF_REPLAY_AUDIT
DFSailTrace dfSailTrace;
#endif

static const Color scales[SDyes]={
    0xd5523a,0xb0433c,0xf68632,0xffba43,0x8f3447,0x562648,0x432241,0xbd5033,0xe59752,
    0xffdf9a,0xffcc68,0xfff3c9,0x501f30,0x24152f,0x158686,0x80fcf5,0xfffdf1
};
static const uint8_t finish[MAX_PAINTS]={
    [SCoral]=DFScute,[SRusset]=DFScute,[SFlame]=DFScute,[SHoney]=DFScute,
    [SCream]=DFScute,[SButter]=DFFlightFeather,[SCopper]=DFScute,
    [SBlue]=DFJewel,[SOpal]=DFJewel
};

static V add(V a,V b,float k) { return addV(a,scaleV(b,k)); }
static V between(V a,V b,float k) { return add(scaleV(a,1-k),b,k); }
static float dot3(V a,V b) { return a.x*b.x+a.y*b.y+a.z*b.z; }
static float length3(V a) { return sqrtf(dot3(a,a)); }
static V unit(V a) { return scaleV(a,1/fmaxf(length3(a),.00001f)); }
static V cross3(V a,V b) { return (V){a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x}; }
static float ease(float lo,float hi,float x) {
    float u=clamp((x-lo)/(hi-lo),0,1);
    return u*u*(3-2*u);
}
static float pulse(float clock,float at,float half) { return 1-ease(0,half,fabsf(clock-at)); }

static void crown(Joint *p,const Game *g,float t,SkyPose bird) {
    float rest=bird.fold;
    bool call=g->page==WIND_TALE && g->inspected==LOW_CALL && g->wind.first;
    // The shepherd listens for the low and two high notes. Her jaw
    // moves with the breath. The answering call belongs to the kid.
    float age=call ? renderTravel(g->wind.tick) : 0;
    float listen=call ? pulse(age,31,23)+pulse(age,59,15)+pulse(age,76,14) : 0;
    float watch=call ? ease(72,121,age)*(1-ease(182,236,age)) : 0;
    float inhale=.5f+.5f*sinf(t*2.32f);
    float beat=(1-rest)*sinf(bird.beat-.75f);
    rotateJoint(p+SChest,p+SRump,(V){0,.036f,-.26f},
                -.039f*(inhale-.5f)+.021f*beat,0,-.074f*bird.roll);
    rotateJoint(p+SThroat,p+SChest,(V){0,.087f,.675f},
                .084f*(1-rest)-.036f*inhale+.048f*beat+.052f*watch,
                .047f*sinf(t*1.17f)-.196f*bird.roll,0);
    rotateJoint(p+SNape,p+SThroat,(V){0,.523f,1.32f},
                -.082f*rest+.049f*sinf(t*1.82f)-.047f*listen+.07f*watch,
                .092f*rest*sinf(t*1.16f)+.128f*watch,-.139f*bird.roll);
    Joint pivot=p[SNape];
    pivot.pos=transform(&pivot,(V){0,.801f,1.841f});
    float bend=.165f+.348f*rest+.122f*watch+.061f*listen+.041f*sinf(t*1.87f)-.048f*beat;
    float turn=(.068f+.162f*rest)*sinf(t*1.14f)+.149f*watch-.24f*bird.roll;
    rotateJoint(p+SSkull,&pivot,(V){0},bend,turn,.095f*rest*sinf(t*1.4f)-.244f*bird.roll);
    float jaw=.022f+.026f*inhale+.04f*(1-rest)+.08f*listen;
    rotateJoint(p+SJaw,p+SSkull,(V){0,-.189f,.076f},jaw,0,0);
    float blink=pulse(fmodf(t+.18f,4.839f),.24f,.122f);
    if (call) blink=fmaxf(blink,pulse(age,102,7));
    for (int i=0;i<2;i++) {
        float s=i ? 1 : -1;
        V eyeAt={.417f*s,.126f,.568f};
        Joint lid=p[SSkull];
        V center=transform(&lid,eyeAt);
        lid.y=scaleV(lid.y,1-.95f*blink);
        lid.pos=add(center,vector(&lid,eyeAt),-1);
        p[SLid0+i]=lid;
        float twitch=rest*(.088f*sinf(3.1f*t+s)+.165f*listen+.085f*watch);
        rotateJoint(p+SFin0+i,p+SSkull,(V){s*.389f,.033f,.321f},
                    twitch-.044f*beat,-s*(.087f+twitch),s*.075f*inhale);
    }
#ifdef DF_REPLAY_AUDIT
    dfSailTrace.muzzle=transform(p+SSkull,(V){0,-.06f,1.106f});
    dfSailTrace.blink=blink;
    dfSailTrace.jaw=jaw;
#endif
}

static void trainTail(Joint *p,SkyPose bird,float t) {
    // Successively later beats reach the tip. A resting tail curls
    // away from the feet and lifts only where it would enter the bank.
    float air=1-bird.fold;
    for (int i=0;i<6;++i) {
        Joint *joint=p+STrain0+i,*parent=i ? joint-1 : p+SRump;
        V hinge={0,0,-1.001f-.72f*i};
        float bend=(i ? .067f : -.266f)+.04f*sinf(bird.beat-i*.54f)*air;
        float sweep=(.066f+.014f*i)*sinf(1.68f*t-.73f*i)-.154f*bird.fold;
        sweep+=(i ? -.095f : -.43f)*bird.roll;
        rotateJoint(joint,parent,hinge,bend,sweep,0);
        if (bird.fold>.01f) {
            float d=i==5 ? 2.122f : .72f;
            V end=transform(joint,(V){0,0,hinge.z-d});
            float depth=ground(end.x,end.z)+.381f-.05f*i-end.y;
            if (depth>0)
                rotateJoint(joint,parent,hinge,bend+fminf(.54f,depth/d)*ease(0,.51f,bird.fold),sweep,0);
        }
    }
#ifdef DF_REPLAY_AUDIT
    dfSailTrace.tail=transform(p+STrain5,(V){0,.123f,-6.723f});
#endif
}

static Joint bone(V low,V high,V side) {
    V y=add(high,low,-1),axis=unit(y);
    V x=unit(add(side,axis,-dot3(side,axis)));
    return (Joint){low,x,y,cross3(x,axis)};
}

static float footGap(const Joint *foot) {
    // Use the heel, outside pads and all three claw tips. An average
    // terrain height can leave the uphill toes inside the hill.
    static const V sole[]={{0,-.171f,.038f},{-.134f,-.181f,.14f},{.134f,-.181f,.14f},
                           {0,-.171f,.477f},{-.17f,-.171f,.416f},{.17f,-.171f,.416f}};
    float gap=100;
    for (int i=0;i<COUNT(sole);i++) {
        V at=transform(foot,sole[i]);
        gap=fminf(gap,at.y-ground(at.x,at.z));
    }
    return gap;
}

static void legs(Joint *p,const Joint *level,SkyPose bird,const Game *g) {
    // On the dive the body is still translating over the last few
    // inches. Reach towards the landing site before bearing weight.
    bool dive=g->wind.voyage==SKY_RESCUE && renderTravel(g->wind.tick)<65;
    Joint target=*level;
    if (dive) {
        target.pos.x=sites[GILT_KID].x;
        target.pos.z=sites[GILT_KID].z;
    }
    float rise=bird.y-ground(bird.x,bird.z)-1.24f;
    for (int i=0;i<4;i++) {
        bool front=i<2;
        float s=i&1 ? 1 : -1;
        float lift=ease(front ? .058f : .112f,front ? .48f : .59f,rise);
        float tucked=ease(front ? .144f : .251f,dive ? 3.01f : front ? 1.69f : 2.07f,rise);
        Joint *base=p+(front ? SChest : SRump);
        V hip=transform(base,(V){s*(front ? .463f : .43f),-.064f,front ? .668f : -.89f});
        V at=transform(&target,(V){s*(front ? .514f : .564f),0,(front ? .673f : -.997f)+s*.058f});
        float roll=0,bend=0;
        if (lift<1) {
            float groundY=ground(at.x,at.z);
            V toe=add(at,level->z,.445f),edge=add(at,level->x,.18f);
            bend=clamp(atan2f(groundY-ground(toe.x,toe.z),.445f),-.48f,.48f);
            roll=clamp(atan2f(ground(edge.x,edge.z)-groundY,.18f),-.46f,.46f);
            at.y=groundY+.18f;
        }
        V flight=transform(p+SRump,(V){s*.425f,-.582f+.05f*sinf(bird.beat-.62f*i),
                                         front ? -.143f : -1.846f});
        Joint *foot=p+SPaw0+i;
        // First push off, then fold back under the chest. Avoid
        // sweeping a loaded pad backwards through the hillside.
        V hang=transform(level,(V){s*(front ? .514f : .564f),-1.047f,
                                    (front ? .673f : -.997f)+s*.058f});
        rotateJoint(foot,level,(V){0},bend*(1-lift)+.36f*lift+tucked*(1.726f-bird.pitch),
                    s*.109f,roll*(1-lift)+tucked*bird.roll);
        foot->pos=between(between(at,hang,lift),flight,tucked);
        if (tucked<1) {
            float gap=footGap(foot);
            foot->pos.y+=fmaxf(-gap,-gap*(1-lift));
        }
        V ankle=foot->pos,delta=add(ankle,hip,-1);
        // Bend the elbow back, the rear stifle forward. The wrist or
        // hock opens a second time before the pad reaches the slope.
        float upper=front ? .486f : .535f,lower=front ? .435f : .524f;
        float wrist=front ? .322f : .347f;
        float reach=length3(delta);
        float extent=lower+wrist-.057f;
        float limit=upper+extent-.038f;
        if (reach>limit) {
            hip=add(ankle,unit(delta),-limit);
            delta=add(ankle,hip,-1);
            reach=limit;
        }
        extent=clamp(reach-upper+.152f,lower*.96f,extent);
        V pole=unit(cross3(level->x,delta));
        V knee=dfBend(hip,ankle,add(scaleV(pole,front ? 1 : -1),level->x,s*.18f),upper,extent);
        V forearm=add(ankle,knee,-1);
        V hock=dfBend(knee,ankle,add(scaleV(unit(cross3(level->x,forearm)),front ? -1 : 1),
                                     level->x,s*.11f),lower,wrist);
        p[SUpper0+i]=bone(knee,hip,level->x);
        p[SLower0+i]=bone(hock,knee,level->x);
        p[SAnkle0+i]=bone(ankle,hock,level->x);
#ifdef DF_REPLAY_AUDIT
        dfSailTrace.contact[i]=1-lift;
        dfSailTrace.clear[i]=footGap(foot);
        dfSailTrace.feet[i]=ankle;
        dfSailTrace.knees[i]=knee;
#endif
    }
}

// Six long fingers carry a shallow sail. Each edge is evaluated by
// both adjacent panels and by the spar that sits on their seam.
typedef struct { V root,tip,bow; } Ray;

static V along(Ray r,float t) {
    return add(between(r.root,r.tip,t),r.bow,4*t*(1-t));
}
static V sheet(Ray a,Ray b,V normal,float u,float v) {
    float cross=4*u*(1-u);
    float length=v*(1-.094f*cross*ease(.538f,1,v));
    V at=between(along(a,length),along(b,length),u);
    return add(at,normal,cross*length*(1-length));
}

static const float split[]={0,.17f,.37f,.524f,.66f,.728f,.762f,.813f,.897f,.967f,1};

static void vane(Ray a,Ray b,V normal,int k,bool near) {
    static const Color honey[]={0xb34239,0xe8792c,0xf99a37,0xffb444,0xffca5d,
                                 0xffdf7d,0xf69231,0xc54a39,0x903049,0x602743};
    V strip[2][7];
    int steps=near ? 6 : 3;
    int stop=COUNT(split)-1;
    for (int j=0;j<=stop;j+=near ? 1 : 2) {
        int id=near ? j : j/2;
        V *next=strip[id&1],*last=strip[1-(id&1)];
        for (int col=0;col<=steps;col++)
            next[col]=sheet(a,b,normal,col/(float)steps,split[j]);
        if (!id) continue;
        for (int col=1;col<=steps;col++) {
            float rim=(col==steps || col==1) ? .90f : 1;
            Color c=shade(honey[j-1],rim*(k==2 || k==5 ? .93f : 1));
            if (id==1 && length3(add(a.root,b.root,-1))<.001f)
                tri(last[col-1],next[col],next[col-1],c);
            else
                quad(last[col-1],last[col],next[col],next[col-1],c);
        }
    }
    if (!near) return;
    // Pale eyespots and a claret seed follow the camber of the
    // membrane. Leave the narrow trailing fan clear.
    if (k>3) return;
    for (int layer=0;layer<(k==2 ? 2 : 1);layer++) {
        float w=layer ? .075f : .153f,d=layer ? .047f : .121f;
        V lift=scaleV(normal,.031f+.017f*layer);
        V center=addV(sheet(a,b,normal,.5f,.564f),lift);
        V rim[8];
        for (int j=0;j<8;j++) {
            float angle=.25f*j*PI;
            rim[j]=addV(sheet(a,b,normal,.5f+w*sinf(angle),.564f+d*cosf(angle)),lift);
        }
        for (int j=0;j<8;j++)
            tri(center,rim[j],rim[(j+1)%8],layer ? scales[SClaret] : j<4 ? 0xffdd78 : 0xffedaf);
    }
}

static void wing(const Joint *j,SkyPose p,float seconds,int s,bool near) {
    float fly=1-p.fold;
    // The downstroke leads at the shoulder. The wrist opens
    // towards the nose, with a later, larger arc at the tip.
    float up=fly*(.191f+.585f*sinf(p.beat));
    float outer=fly*(.143f+.823f*sinf(p.beat-.771f));
    float tuck=p.fold*.029f*sinf(seconds*2.32f-.44f);
    V pivot=transform(j,(V){s*.463f,.202f,.522f});
    V elbow=transform(j,(V){s*(.854f+fly*(1.127f*cosf(up)-.282f)),
                                  .379f+1.018f*sinf(up)+tuck,-.823f+.616f*fly});
    V wrist=transform(j,(V){s*(.931f+fly*(2.246f*cosf(up)-.142f)),
                                  1.243f+1.863f*sinf(up)-.988f*fly+tuck,
                                  .159f+1.26f*fly+.127f*fly*sinf(p.beat-.42f)});
    V flank=transform(j,(V){s*.445f,-.054f,-1.213f});
    V thumb=add(wrist,j->y,.234f);
    thumb=add(thumb,j->x,s*.133f);
    V point=add(add(thumb,j->z,.27f),j->y,.179f);
    V normal=unit(add(scaleV(j->y,fly),j->x,s*p.fold));
    // One continuous, bowed web. The shoulder's rolled edge has
    // a warm stripe and dark coverts just above the upper arm.
    tri(pivot,elbow,flank,scales[SRusset]);
    Ray leading={pivot,wrist,add(scaleV(normal,.142f),j->z,.096f)};
    V last=pivot,lastStripe=pivot;
    int n=near ? 10 : 6;
    for (int i=1;i<=n;i++) {
        float u=i/(float)n;
        V current=along(leading,u);
        V stripe=between(current,elbow,.161f+.075f*sinf(u*PI));
        if (i==1) tri(pivot,current,stripe,scales[SHoney]);
        else quad(last,current,stripe,lastStripe,scales[i<n/2 ? SHoney : SFlame]);
        tri(elbow,lastStripe,stripe,scales[i<=n/3 ? SClaret : i<=n*2/3 ? SCoral : SCopper]);
        if (near) linkBeam(last,current,.081f-.024f*u,.078f-.024f*u,6,scales[SClaret]);
        last=current; lastStripe=stripe;
    }
    V muscle=add(between(pivot,elbow,.426f),j->y,.068f);
    linkBeam(pivot,muscle,.223f,.205f,n,scales[SPlum]);
    limb(muscle,elbow,.21f,.134f,n,scales[SClaret]);
    V fore=add(between(elbow,wrist,.52f),j->z,.083f);
    linkBeam(elbow,fore,.148f,.142f,n,scales[SDusk]);
    limb(fore,wrist,.145f,.119f,n,scales[SPlum]);
    linkBeam(wrist,thumb,.118f,.071f,n,scales[SCopper]);
    linkBeam(thumb,point,.074f,0,n,scales[STusk]);
    if (near) {
        V stripe=scaleV(j->y,.109f);
        linkBeam(addV(elbow,stripe),addV(fore,stripe),.044f,.05f,6,scales[SFlame]);
        linkBeam(addV(fore,stripe),addV(wrist,stripe),.05f,.023f,6,scales[SHoney]);
    }
    // The leading finger folds down the full length of the flank.
    static const V span[]={{3.58f,.04f,-.78f},{3.09f,.213f,-2.27f},{2.18f,.24f,-3.39f},
                           {1.09f,.02f,-3.95f},{-.17f,-.21f,-3.86f},{-1.04f,-.37f,-3.39f}};
    Ray previous={0};
    for (int k=0;k<COUNT(span);k++) {
        V beam=span[k];
        float lag=sinf(p.beat-.34f*k);
        V extended=addV(wrist,vector(j,(V){s*beam.x*cosf(outer),
                      beam.y+beam.x*sinf(outer)+.183f*lag,beam.z+.106f*lag}));
        V shut=transform(j,(V){s*(.645f+.057f*k),.392f-.166f*k+tuck,-3.515f+.329f*k});
        V end=between(shut,extended,fly);
        V start=k<3 ? wrist : between(wrist,elbow,(k-2)/3.f);
        V bow=add(scaleV(normal,.132f+.088f*fly*sinf(p.beat-.42f*k-.343f)),
                  j->z,-.121f*fly+.039f);
        Ray ray={start,end,bow};
        if (k) vane(previous,ray,scaleV(normal,.592f+.231f*fly*lag),k,near);
        float radius=k ? .047f : .115f;
        int step=near ? 1 : 2;
        for (int i=step;i<COUNT(split);i+=step) {
            float u=split[i-step],v=split[i];
            linkBeam(along(ray,u),along(ray,v),radius*(1-.92f*u),radius*(1-.92f*v),
                     k ? 4 : n,k ? scales[SCopper] : scales[SPlum]);
        }
        if (!k) {
            V vaneTip=addV(end,vector(j,(V){s*(.082f+.339f*fly),fly*.148f*sinf(p.beat),-.61f}));
            V startFeather=along(ray,.774f),mid=between(startFeather,vaneTip,.417f);
            V width=add(scaleV(j->z,.204f*fly),j->y,.125f*p.fold);
            V ridge=add(mid,normal,.046f),a=addV(mid,width),b=add(mid,width,-1);
            tri(startFeather,ridge,a,scales[STusk]);
            tri(startFeather,b,ridge,scales[SHoney]);
            tri(a,ridge,vaneTip,scales[SCream]);
            tri(ridge,b,vaneTip,scales[SHoney]);
#if defined(DF_REPLAY_AUDIT)
            appleDisplay.flight.wing[s>0]=end;
#endif
        }
        previous=ray;
    }
    // A final partial sail runs back to the hip. Follow the same
    // finger and lift the belly of the web under load.
    V rim[5],next[5];
    int count=near ? 4 : 2;
    static const Color panel[]={0x973043,0xc94c35,0xe17634,0xae3d39};
    for (int i=0,step=near ? 1 : 2;i<COUNT(split);i+=step) {
        float u=split[i];
        V edge=along(previous,u);
        for (int k=0;k<=count;k++) {
            float v=k/(float)count;
            float swell=.485f*v*(1-v)*sinf(u*PI);
            next[k]=add(between(flank,edge,v),normal,swell);
        }
        if (i) {
            tri(flank,rim[1],next[1],scales[SClaret]);
            for (int k=1;k<count;k++) {
                Color tint=i>7 ? scales[i==10 ? SPlum : SClaret] : panel[k];
                quad(rim[k],rim[k+1],next[k+1],next[k],tint);
            }
        }
        for (int k=1;k<=count;k++) rim[k]=next[k];
    }
#ifdef DF_REPLAY_AUDIT
    dfSailTrace.wrist[s>0]=wrist;
    dfSailTrace.elbow[s>0]=elbow;
#endif
}

bool dfSailback(const Game *g,SkyPose bird,float t,float range,Joint *shoulders) {
#define PAIR(name) {&dfSail##name##Small,&dfSail##name}
    static const Model *const parts[][2]={
        PAIR(Mantle),PAIR(Skull),PAIR(Crest),PAIR(Eyes),PAIR(Train),
        PAIR(Fore),PAIR(Haunch),PAIR(FrontFeet),PAIR(BackFeet)
    };
#undef PAIR
    float pixels=dfFigurePixels((V){bird.x,bird.y,bird.z},7.2f,3.4f);
    // Reserve both sails and enough room to draw a complete animal
    // if the retained mesh store is unavailable on this frame.
    int blocks[2]={0},faces[2]={0};
    for (int i=0;i<COUNT(parts);i++) for (int k=0;k<2;k++) {
        int n=parts[i][k]->triangles;
        blocks[k]+=(n+DFLinearFaces-1)/DFLinearFaces;
        faces[k]+=n;
    }
    int room=(COUNT(verts)-nv)/3;
    if (room<faces[0]+1430 || (range>25 && pixels<38)) return false;
    bool near=room>=faces[1]+3560 && pixels>=98 &&
              dfFigureFits((V){bird.x,bird.y,bird.z},2.92f,blocks[1]);
    Joint level;
    rootJoint(&level,(V){bird.x,bird.y,bird.z},bird.yaw,1);
    rotateJoint(shoulders,&level,(V){0},-bird.pitch,0,bird.roll);
    Rig r={0};
    r.pose[SRump]=*shoulders;
    crown(r.pose,g,t,bird);
    trainTail(r.pose,bird,t);
    legs(r.pose,&level,bird,g);
    paintRig(&r,scales,SDyes);
    r.finish=finish;
    if (!dfFigureBeginLinear(&r,DFWing,blocks[near])) near=false;
    for (int i=0;i<COUNT(parts);i++) drawModel(&r,parts[i][near]);
    dfFigureEnd();
#ifdef DF_REPLAY_AUDIT
    int first=nv;
#endif
    for (int s=-1;s<=1;s+=2) wing(shoulders,bird,t,s,near);
#ifdef DF_REPLAY_AUDIT
    dfSailTrace.faces=faces[near];
    dfSailTrace.wingFaces=(nv-first)/3;
    dfSailTrace.fold=bird.fold;
#endif
    stats.actors++;
    return true;
}


// The shed quills mark both roosts. Long shafts lie along the bank
// in small windrows. A few catch in the ground by the pointed end.
void dfPerchQuills(V center,float t,bool high) {
    static const struct { float azimuth,radius,sweep,length,rise; } fan[]={
        {.12f,1.02f,.64f,1.11f,.24f},{.47f,1.21f,.35f,1.39f,.68f},
        {1.95f,1.36f,.84f,1.44f,.43f},{2.17f,1.32f,1.17f,1.16f,.22f},
        {3.57f,1.09f,.42f,1.34f,.75f},{4.32f,1.31f,-.74f,1.24f,.29f},
        {5.06f,1.18f,.35f,1.47f,.57f},{5.27f,1.05f,.94f,1.15f,.19f}
    };
    static const float width[]={0,.021f,.082f,.107f,.098f,.105f,.079f,.044f,.004f};
    static const Color rim[]={0x552544,0x87334a,0xc34b36,0xf79633,0xffc452,0xffde77,0xc54a3b,0x682747};
    bool near=length3(add(center,eye,-1))<16;
    if (COUNT(verts)-nv<3*(near ? 784 : 128)) return;
    for (int k=0;k<COUNT(fan);k++) {
        float a=fan[k].azimuth+(high ? .89f : 0);
        V base=add(center,(V){sinf(a),0,cosf(a)},fan[k].radius);
        float turn=a+fan[k].sweep,stand=fan[k].rise;
        V along={sinf(turn),0,cosf(turn)},side={along.z,0,-along.x};
        float wave=.049f*sinf(t*2.09f+a)+.017f*sinf(t*3.82f+3*a);
        float len=fan[k].length;
        V ridge=base,left=base,right=base;
        int step=near ? 1 : 2;
        for (int j=0;j<=8;j+=step) {
            float f=j*.125f;
            V mid=add(add(base,along,f*len*(1-stand*.289f)),side,f*f*(.18f+wave));
            mid.y=ground(mid.x,mid.z)+f*stand+f*f*wave+.131f*f*(1-f);
            V cross=add(side,along,-.217f*f);
            cross.y=.248f-.61f*f;
            V edge=mid;
            edge.y-=width[j]*.212f;
            V l=add(edge,cross,-width[j]),r=add(edge,cross,width[j]*.839f);
            if (near && j==5 && k%3==1) l=add(edge,cross,-.044f);
            if (j) {
                quad(left,ridge,mid,l,rim[j-1]);
                quad(ridge,right,r,mid,shade(rim[j-1],.77f));
                if (near) linkBeam(ridge,mid,.018f-.0019f*(j-1),.018f-.0019f*j,4,scales[SCream]);
            }
            left=l; right=r; ridge=mid;
        }
    }
}
