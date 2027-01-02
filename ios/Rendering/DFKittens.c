#include "DFKittens.h"
#include "DFFigures.h"
#include "DFMaterials.h"
#include "pelt.h"
#include "joinery.h"

// Unit length is the distance between the rows of paws, not height
// at the ear. The same joints carry a curled sleeper and a hunter.
enum {
    KHip,KBack,KChest,KNeck,KHead,KLids,KEarL,KEarR,
    KTip0,KTip1,KTip2,KTip3,KTip4,KTip5,KTip6,KTip7,
    KUpper0,KUpper1,KUpper2,KUpper3,KLower0,KLower1,KLower2,KLower3,
    KHock2,KHock3,KPad0,KPad1,KPad2,KPad3
};
enum {
    KCoat,KStripe,KFlank,KBib,KApron,KSock,KBlush,KRose,
    KIris,KHoney,KInk,KLash,KSpark,KWhisker,KDyes
};
_Static_assert(KPad3<MAX_JOINTS && KDyes<=MAX_PAINTS,"kitten joints and dyes");
#include "DFKittens.inc"

static void markings(Rig *r,int who) {
    // Humbug's liquorice stripes, the marmalade baker, blue-black
    // Shadow, the cream climber, Button's socks, Cuckoo's walnut coat.
    static const Color guest[KITTENS][8]={
        {0xf4efe6,0x392c40,0xe5d3cc,0xfff7e9,0xf8eadb,0x483447,0x48a88e,0xffeb98},
        {0xe89a4a,0xb65325,0xda7734,0xfff0d8,0xf7ce91,0xfff4de,0x549883,0xf9ed84},
        {0x4a4660,0x302b47,0x39314e,0x857d9b,0x6a6684,0x564c73,0xffb32f,0xffea63},
        {0xf3ddb0,0xe3ba84,0xe9c289,0xfffff6,0xfff1d8,0xffffff,0x419ed0,0xb8f3ff},
        {0x9aa0b0,0x666079,0x85859c,0xfffafa,0xe8e3e6,0xffffff,0x389886,0x9ffabb},
        {0x9a6a44,0x503047,0x835035,0xf9cc90,0xb98158,0x59332c,0x78a45c,0xffdb6c}
    };
    const Color *q=guest[who];
    Color paint[KDyes]={q[0],q[1],q[2],q[3],q[4],q[5],0xffa7a1,0xbb4558,
                        q[6],q[7],0x241c35,0x2d2037,0xffffee,who==2 ? 0xeedca9 : 0x57405a};
    static const uint8_t sheen[MAX_PAINTS]={[KIris]=DFJewel,[KHoney]=DFJewel,[KSpark]=DFJewel};
    paintRig(r,paint,COUNT(paint));
    r->finish=sheen;
}

static void span(Joint *bone,V low,V high) {
    V y=add(high,low,-1),v=unit(y);
    V ref=fabsf(v.x)<.9f ? (V){1,0,0} : (V){0,0,1};
    V x=unit(add(ref,v,-dot3(ref,v)));
    *bone=(Joint){low,x,y,cross3(x,v)};
}

static void tail(Joint *p,V rump,float t,float rest,float lean,float spring,int who) {
    // Walk along an arc of fixed length. The last four rings respond
    // after the haunches, so a change of direction runs down the tip.
    float handed=who%2 ? 1 : -1;
    V last=rump;
    for (int i=0;i<8;i++) {
        float u=i/7.f;
        float curl=handed*(.11f+2.81f*u);
        float swing=.43f*sinf(t*2.91f-3.7f*u+who)+.37f*lean;
        float a=swing+(curl-swing)*rest;
        float b=(.19f+1.21f*sinf(2.63f*u)-.66f*spring+.22f*sinf(4.15f*t+who-u*4))* (1-rest)
                +(-.64f+.61f*u)*rest;
        V axis={sinf(a)*cosf(b),sinf(b),-cosf(a)*cosf(b)};
        if (i) last=add(last,axis,i==7 ? .082f : .216f);
        last.y=fmaxf(last.y,.112f);
        V side={-cosf(a),0,-sinf(a)};
        p[KTip0+i]=(Joint){last,side,axis,cross3(side,axis)};
    }
}

static void expression(Joint *p,const DFKittenPose *k,V skull,float t) {
    float sleep=k->sleep,wait=k->sit,seed=k->who*1.77f;
    float watch=k->watch;
    Joint base;
    rootJoint(&base,skull,0,1);
    float tilt=.081f*sinf(t*2.1f+seed)+.077f*sinf(t*.857f-seed);
    float look=sinf(t*1.26f+seed)*.203f+.112f*sinf(t*.61f+seed);
    float lift=.063f*cosf(t*1.84f+seed)+.14f*wait;
    float yaw=look*(1-watch)+watch*k->yaw;
    float high=lift*(1-watch)+watch*k->pitch;
    rotateJoint(p+KHead,&base,(V){0},.24f*sleep-high,yaw-.24f*sleep,
                tilt*(.27f+.73f*wait)+.25f*sleep-.16f*k->stride.lean);
    // Close the lashes around the same line as the eye. The iris and
    // both reflections fold under it instead of lingering on the face.
    float blink=fabsf(remainderf(t+seed,3.18f+.216f*k->who));
    float lid=clamp(1-blink*9.4f,0,1);
    lid=fmaxf(lid*lid*(3-2*lid),sleep);
    p[KLids]=p[KHead];
    p[KLids].y=scaleV(p[KLids].y,1-.987f*lid);
    p[KLids].pos=add(p[KLids].pos,p[KHead].z,-.098f*lid);
    for (int i=0;i<2;i++) {
        int s=i*2-1;
        float twitch=remainderf(t+seed+i*.311f,2.735f+.26f*i);
        float flick=.29f*clamp(1-fabsf(twitch)*5.2f,0,1)*sinf(20*twitch);
        rotateJoint(p+KEarL+i,p+KHead,(V){.308f*s,.217f,-.01f},-.24f*sleep+flick,
                    -.17f*yaw+.09f*s,-s*(.19f*sleep+flick+.054f*k->stride.drive));
    }
}

// A pad belongs to the floor while it bears weight. Work towards
// that point from the shoulder and fold back from the heel. Knees
// and elbows bend in opposite directions. Never scale a planted pad.
static void leg(Joint *p,const DFKittenPose *k,int i,V top,float size) {
    const DFStride *step=&k->stride;
    DFPad pad=step->pad[i];
    bool front=i<2;
    int side=i%2 ? 1 : -1;
    float x=(pad.at.x-step->center.x)/size,z=(pad.at.z-step->center.z)/size;
    float c=cosf(step->yaw),s=sinf(step->yaw);
    V point={x*c-z*s,pad.lift,x*s+z*c};
    float air=k->air,reach=k->bat;
    V gather={side*.244f,front ? .162f : .229f,front ? .452f : -.422f};
    point=between3(point,gather,air);
    if (front) {
        bool lead=i==k->lead;
        point=between3(point,(V){.186f*side,lead ? 1.53f : .96f,lead ? 1.095f : .917f},reach);
    }
    Joint base;
    float twist=remainderf(pad.yaw-step->yaw,2*PI);
    float bend=pad.pitch*(1-air)+.25f*air-(front ? 1.26f*reach : 0);
    // Roll around the sole, including the longer front toes. A
    // pivot in the ankle can put the outer toe through the floor.
    float sine=sinf(bend);
    float sole=sine*(sine>0 ? .146f : -.062f);
    float toes=sine*.209f-.038f*cosf(bend);
    point.y=fmaxf(point.y,fmaxf(sole,toes));
    rootJoint(&base,point,twist*(1-air),1);
    rotateJoint(p+KPad0+i,&base,(V){0},bend,0,0);
    V ankle=transform(p+KPad0+i,(V){0,.112f,.015f});
    V joint=ankle;
    if (!front) {
        float close=fmaxf(k->sleep,k->sit);
        joint=addV(ankle,(V){0,.24f-.136f*close,-.13f-.101f*close});
        span(p+KHock2+i-2,ankle,joint);
    }
    V line=add(joint,top,-1),along=unit(line);
    // Keep a small bend even at full reach and take up small
    // differences in length under the thick fur at the shoulder.
    V pole={.18f*side,0,front ? -1 : 1};
    V hinge=unit(add(pole,along,-dot3(pole,along)));
    float arch=sqrtf(fmaxf(.0025f,(front ? .207f : .157f)-.25f*dot3(line,line)));
    V mid=add(between3(top,joint,.51f),hinge,arch*(1-.58f*k->sleep));
    mid.y=fmaxf(mid.y,.142f);
    span(p+KUpper0+i,mid,top);
    span(p+KLower0+i,joint,mid);
}

static void pose(Rig *r,const DFKittenPose *k,float t) {
    Joint *p=r->pose;
    const DFStride *step=&k->stride;
    float rest=k->sleep,sit=k->sit,leap=k->bat;
    float breath=.021f*sinf(t*(2.97f+k->who*.083f)+k->who*1.59f);
    float sway=.043f*step->drive*cosf(2*PI*step->phase);
    float rise=step->drive*(.038f+.04f*step->bound)*twoSpeeds(step->phase,4*PI,2*PI,step->bound,0);
    V hip={sway,.804f+rise-.313f*sit-.399f*rest,-.386f+.075f*sit};
    V chest={-sway+.051f*step->lean,.862f-rise+breath+.134f*sit-.431f*rest+
                               .273f*leap,.337f-.247f*sit-.196f*leap};
    V head={chest.x,.472f+chest.y-.351f*rest+.12f*leap,
            chest.z+.241f-.127f*sit+.034f*rest-.196f*leap};
    V mid=between3(hip,chest,.49f);
    mid.y+=.028f+.049f*step->bound+.02f*rest;
    Joint base;
    rootJoint(&base,(V){0},0,1);
    float slope=atan2f(chest.y-hip.y,chest.z-hip.z);
    V at[3]={hip,mid,chest};
    for (int i=0;i<3;i++) {
        float offset=(i-1)*.38f;
        rotateJoint(p+i,&base,(V){0},-slope*(i==1 ? 1 : .715f),0,-step->lean*.131f);
        p[i].pos=add(at[i],p[i].z,-offset);
    }
    span(p+KNeck,chest,head);
    expression(p,k,head,t);
    V rump=transform(p+KHip,(V){0,.012f,-.604f});
    tail(p,rump,t,rest+(1-rest)*.72f*sit,step->lean,k->air,k->who);
    for (int i=0;i<4;i++) {
        V root=i<2 ? chest : hip;
        root.x+=(i%2 ? 1 : -1)*(i<2 ? .207f : .224f);
        leg(p,k,i,root,DFKitSize);
    }
    rootJoint(&base,k->feet,step->yaw,DFKitSize);
    for (int i=0;i<=KPad3;i++) {
        Joint j=p[i];
        p[i]=(Joint){transform(&base,j.pos),vector(&base,j.x),vector(&base,j.y),vector(&base,j.z)};
    }
}

#ifdef DF_REPLAY_AUDIT
bool dfCheckPadContact;
static void pawSurfaces(const Rig *r,const Model *feet,int who) {
    V v[1024];
    modelVertices(r,feet,v);
    float low=10,sole=10;
    for (int i=0;i<feet->count;i++) {
        low=fminf(low,v[i].y);
        if (feet->points[i].joint>=KPad0) sole=fminf(sole,v[i].y);
    }
    dfHotelTrace.floorHeight[who]=low;
    dfHotelTrace.toeHeight[who]=sole;
}
#endif

void dfDrawKitten(const DFKittenPose *k,float t) {
    V center=addV(k->feet,(V){0,.215f,0});
    float pixels=dfFigurePixels(center,.53f,.47f);
    static const Model *const part[][3]={
        {&dfKitCoatSmall,&dfKitFaceSmall,&dfKitFeetSmall},
        {&dfKitCoat,&dfKitFace,&dfKitFeet}
    };
    int blocks[2]={0};
    for (int fine=0;fine<2;fine++) for (int i=0;i<3;i++)
        blocks[fine]+=(part[fine][i]->triangles+DFLinearFaces-1)/DFLinearFaces;
    int fine=pixels>102 && dfFigureFits(center,.57f,blocks[1]);
    Rig r={0};
    markings(&r,k->who);
    pose(&r,k,t);
#ifdef DF_REPLAY_AUDIT
    dfHotelTrace.draws[k->who]++;
    for (int i=0;i<4;i++) {
        const Joint *joint=r.pose+KPad0+i;
        dfHotelTrace.sole[k->who][i]=joint->pos;
        dfHotelTrace.toe[k->who][i]=transform(joint,(V){0,.057f,.211f});
    }
#endif
    // The same low-detail mesh can still be skinned on the CPU when
    // the pose stream is full, including on the quay and at the play.
    if (!dfFigureBeginLinear(&r,DFPelt,blocks[fine])) fine=0;
#ifdef DF_REPLAY_AUDIT
    if (dfCheckPadContact) pawSurfaces(&r,part[fine][2],k->who);
#endif
    for (int i=0;i<3;i++) drawModel(&r,part[fine][i]);
    dfFigureEnd();
}

void kitten(V at,float turn,int who,float t,bool asleep) {
    DFKittenPose k={.feet=at,.who=who,.sleep=asleep,.sit=!asleep};
    DFPaws paws={0};
    dfPadStep(&paws,(Point){at.x,at.z},turn,DFKitSize,k.sit,k.sleep,0,0,false);
    k.stride=paws.now;
    dfDrawKitten(&k,t);
}
