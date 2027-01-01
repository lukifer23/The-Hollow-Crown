#include "DFHounds.h"
#include "DFWolves.h"
#include "DFMaterials.h"
#include "thicket.h"

// One palette per carving. The warding glass and the spring pup's
// enamel both change to the original orange during the warning.
enum {
    HBody,HShade,HPlate,HBevel,HCoal,HMantle,HDeep,HBrass,HRim,HRusset,HVoice,
    HIris,HGlass,HLight,HFlag,HTongue,HTooth,HChalk,HCore,HClaw,HInlay,HInks
};
_Static_assert(HInks<=MAX_PAINTS,"hound colors");
#include "DFHounds.inc"

#define PIECE(actor,name) {&df##actor##name##Small,&df##actor##name}
#define DOG(actor) {PIECE(actor,Body),PIECE(actor,Collar),PIECE(actor,Face),PIECE(actor,Teeth), \
                    PIECE(actor,Crown),PIECE(actor,Tail),PIECE(actor,Fore),PIECE(actor,Rear),PIECE(actor,Pads)}
const DFCaninePart dfCarved[DFCanineParts]=DOG(Quarry);
const DFCaninePart dfClockDog[DFCanineParts]=DOG(Copper);
#undef DOG
#undef PIECE

void dfHoundPaint(Rig *r,const Enemy *e,int slot) {
    static const Color palette[][HInks]={
        {0x545b7a,0x343650,0x727b9c,0x9aabc3,0x161325,0x404467,0x23283c,
         0xd39a47,0xffda82,0x935639,0x2e172c,0x17bab9,0x9cffff,0xedffff,
         0x89faff,0xa1484e,0xffefca,0xb5bcc7,0x123754,0xecd78d,0x537e92},
        {0xe2692f,0x973240,0xfa8c42,0xffbe66,0x221931,0xbb4236,0x6d3649,
         0xecac3e,0xffdf82,0x9a4825,0x442036,0x19aea9,0x94fefd,0xf5fff0,
         0x8dfffb,0xd04d56,0xfff3cc,0xffd478,0x133e4f,0xffec9b,0x368e9d}
    };
    static const uint8_t stone[MAX_PAINTS]={
        [HBody]=DFStone,[HPlate]=DFStone,[HMantle]=DFStone,[HBrass]=DFBrass,[HRim]=DFBrass,
        [HIris]=DFJewel,[HGlass]=DFJewel,[HFlag]=DFJewel,[HClaw]=DFBrass,[HCoal]=DFSteel
    };
    static const uint8_t copper[MAX_PAINTS]={
        [HBody]=DFBrass,[HPlate]=DFBrass,[HMantle]=DFMetalwork,[HBrass]=DFBrass,[HRim]=DFBrass,
        [HIris]=DFJewel,[HGlass]=DFJewel,[HFlag]=DFJewel,[HClaw]=DFBrass,[HCoal]=DFSteel
    };
    bool toy=e->toy==BOLT;
    Color tint[HInks];
    for (int i=0;i<HInks;i++) tint[i]=palette[toy][i];
    if (e->wind) {
        tint[HIris]=0xfc4d22;
        tint[HFlag]=tint[HGlass]=0xff8058;
        tint[HInlay]=0xf86b39;
    } else if (e->stun) {
        tint[HGlass]=tint[HIris]=0xfff8ad;
    }
    // A hit can land while Bolt is still winding up. Keep the warning
    // vivid in the eyes, band and tail throughout the hit flash.
    if (e->flash) for (int i=0;i<HInks;i++) {
        if (e->wind && (i==HIris || i==HGlass || i==HInlay || i==HFlag)) continue;
        tint[i]=shade(tint[i],1+.119f*e->flash);
    }
#ifdef DF_REPLAY_AUDIT
    dfWolfTrace[slot].crest=tint[HFlag];
#else
    (void)slot;
#endif
    paintRig(r,tint,HInks);
    r->finish=toy ? copper : stone;
}

static float smooth(float low,float high,float x) {
    float u=clamp((x-low)/(high-low),0,1);
    return u*u*(3-2*u);
}

Mood dfHoundMood(const Game *g,const Enemy *e,Mood prior,bool linked) {
    bool toy=e->toy==BOLT;
    Mood m={.awake=1};
    // A raised shield reaches much farther forward than a relaxed
    // hand. Gather before contact only when facing the player. A dodge
    // beside the painted lane must still let the spring rush past.
    float dx=g->p.x-e->x,dz=g->p.z-e->z;
    float gap=dist(dx,dz);
    float ahead=(dx*sinf(e->yaw)+dz*cosf(e->yaw))/fmaxf(gap,.01f);
    float line=smooth(.694f,.974f,ahead);
    m.near=line*(1-smooth(toy ? 1.12f : 2.19f,toy ? 2.69f : 2.94f,gap));
    float front=(-dx*sinf(g->face)-dz*cosf(g->face))/fmaxf(gap,.01f);
    m.brace=g->shield ? smooth(.41f,.97f,front)*m.near : 0;
    if (linked) m.brace=prior.brace+clamp(m.brace-prior.brace,-.124f,.257f);
    float length=e->windLength ? e->windLength : species[HOUND].windup;
    float wind=e->wind ? smooth(0,.58f,1-e->wind/length) : 0;
    m.hurt=e->stun || e->flash;
    if (linked) m.hurt=prior.hurt+clamp(m.hurt-prior.hurt,-.115f,.175f);
    if (toy) {
        // The lane sets the direction. The drive can end on any tick
        // at the shield, the wall or the end of the run. Settle from
        // that instant and stop spinning when the spring has unwound.
        // The muzzle extends well beyond the collision cylinder.
        // Ease the carving back by at most one radius as the spring
        // compresses. Advance all four landing sites with the body.
        m.offset=line*clamp(.755f*(1.565f+.27f*m.brace-gap),0,species[HOUND].radius);
        if (linked) m.offset=prior.offset+clamp(m.offset-prior.offset,-.087f,.265f);
        if (e->drive) {
            m.spring=1;
            m.fold=1-smooth(1,14,RUSH_LENGTH-e->drive);
        } else if (e->wind) {
            m.spring=1-smooth(0,6,e->wind);
            m.fold=1;
        } else if (linked && prior.spring>0) {
            m.spring=fmaxf(0,prior.spring-.125f);
            m.fold=prior.fold*.64f;
            m.impact=sinf((1-m.spring)*PI*.65f);
        } else if (linked) m.impact=fmaxf(0,prior.impact-.094f);
        m.key=remainderf((linked ? prior.key : .29f)+
                         (e->drive ? .439f : e->wind ? -.095f : e->stun ? 0 : .031f),2*PI);
        m.wind=wind*(1-m.spring);
    } else {
        // The stone sentry's collision stays at the original reach.
        // Lower the shoulders, drive from the hind feet and close the
        // jaw on the exact tick the game resolves the bite.
        m.leap=e->wind ? 1-smooth(0,9,e->wind) : smooth(1,HOUND_LANDING,e->pounce);
        m.shut=e->wind ? 1-smooth(0,5,e->wind) : e->pounce>0;
        m.wind=wind*(1-m.leap);
        if (e->pounce) m.impact=sinf(PI*e->pounce/(float)HOUND_LANDING);
    }
    if (e->fading || (e->stun && !toy && !e->pounce && !e->wind)) {
        // The maul can catch a foreleg already in the air. The warning
        // is gone at once, but the pads still have to reach the ground.
        if (e->fading) m.retreat=smooth(0,13,STILL_TICKS-e->fading);
        m.wind=linked ? fmaxf(0,prior.wind-.126f) : 0;
        m.leap=linked ? fmaxf(0,prior.leap-.094f) : 0;
        m.shut=linked ? fmaxf(0,prior.shut-.19f) : 0;
        m.impact=linked ? fmaxf(0,prior.impact-.13f) : 0;
    }
    return m;
}

// The shield keeps traveling after contact. Take up that movement in
// the shell, collar and snout before letting the spring relax.
static float recoil(Mood m) {
    return fminf(1,m.impact*1.78f)*m.brace;
}

void dfHoundSpine(Joint *p,const AnimalPose *a,bool clock) {
    DFStride w=a->step;
    Mood m=a->m;
    float turn=w.lean,phase=2*PI*w.phase;
    float weight=w.drive*(1-m.spring);
    float back=w.bound*sinf(phase-.57f)*weight;
    float rock=.056f*weight*sinf(phase)*(1-w.bound);
    float breath=clock ? 0 : .008f*sinf(a->t*1.93f);
    float bounce=weight*((.024f+.032f*w.bound)*cosf(2*phase+.41f));
    Joint trunk;
    rootJoint(&trunk,(V){0},0,1);
    float angle=-atanf(a->grade.z)+.17f*m.wind+.074f*m.leap+.126f*m.impact-
                .089f*m.spring+.126f*m.spring*m.fold-.173f*m.retreat;
    rotateJoint(&trunk,&trunk,(V){0,.85f,0},angle,0,
                .84f*atanf(a->grade.x)+rock-.094f*turn+.055f*m.hurt);
    trunk.pos.y+=breath+bounce+.148f*m.leap+.357f*m.spring+.081f*m.spring*m.fold
                 -.13f*m.wind-.109f*m.impact-.069f*m.hurt+.131f*m.retreat;
    trunk.pos.z+=.443f*m.leap-.112f*m.wind-.045f*m.hurt;
    if (clock) {
        trunk.pos.z-=.174f*m.near+.068f*m.brace+.167f*recoil(m);
        trunk.pos.y-=.087f*m.spring*m.near;
    } else {
        trunk.pos.z-=m.brace*(.145f+.298f*m.leap+.159f*m.wind+.122f*m.impact);
        trunk.pos.y-=.082f*m.leap;
    }
    rotateJoint(p+WHip,&trunk,(V){0,.834f,-.142f},.118f*back+.085f*m.spring*m.fold,.14f*turn,-rock);
    rotateJoint(p+WWaist,&trunk,(V){0,.844f,0},.052f*back,0,0);
    rotateJoint(p+WChest,&trunk,(V){0,.842f,.15f},-.117f*back-.071f*m.spring*m.fold,-.142f*turn,-.45f*rock);
    // The clockwork waist contracts on the wind-up and the recoil.
    if (clock) {
        float gather=.081f*(m.wind+m.impact+m.spring*m.fold)-.039f*m.spring;
        p[WHip].pos.z+=gather;
        p[WChest].pos.z-=gather;
        p[WWaist].pos=addV(p[WWaist].pos,scaleV(p[WWaist].z,-.275f*gather));
        p[WWaist].z=scaleV(p[WWaist].z,1-4.21f*gather);
    }
    rotateJoint(p+WNeck,p+WChest,(V){0,.978f,.371f},.147f*m.wind+.115f*m.leap+
                .059f*m.impact-.18f*m.retreat+.029f*weight*sinf(2*phase),0,0);
    p[WNeck].pos.z-=clock ? .118f*recoil(m) : .071f*m.wind;
}

static Joint mount(const Joint *base,V at) {
    Joint p=*base;
    p.pos=transform(base,at);
    return p;
}

void dfHoundHeadAndTail(Joint *p,const AnimalPose *a,bool clock) {
    Mood m=a->m;
    DFStride w=a->step;
    float t=a->t,phase=2*PI*w.phase;
    float close=m.shut;
    Joint skull=mount(p+WNeck,(V){0,1.228f,.748f});
    float tilt=clock ? .125f*sinf(t*2.16f)*(1-m.wind-m.spring) : 0;
    if (clock) skull.pos.z-=.102f*recoil(m);
    float flinch=m.hurt*(clock ? .192f*sinf(t*10.35f) : .119f);
    float pitch=.46f*atanf(a->grade.z)-.283f*m.wind+.049f*m.leap+
                .027f*sinf(2*phase+.61f)*w.drive+.112f*m.impact-.14f*m.hurt;
    rotateJoint(p+WSkull,&skull,(V){0},pitch,-.142f*w.lean,tilt+flinch);
    // Pitch the nose toward chest height on the player's side of the
    // slope. Let the shield take the weight instead of going over it.
    float seek=clock ? m.near*m.spring : m.leap;
    if (seek>0) {
        float ground=surface(a->g->p.area,a->g->p.x,a->g->p.z);
        V snout=transform(p+WSkull,(V){0,-.046f,clock ? .555f : .651f});
        float low=snout.y+a->root.pos.y-ground-1.171f;
        pitch+=seek*clamp(1.926f*low,-.17f,.552f);
        rotateJoint(p+WSkull,&skull,(V){0},pitch,-.142f*w.lean,tilt+flinch);
    }
    float bite=clock ? .03f+.15f*m.wind+.31f*m.spring+.17f*m.hurt :
                       .028f+.049f*w.drive+.37f*m.wind+.48f*m.leap;
    rotateJoint(p+WJaw,p+WSkull,(V){0,-.114f,.136f},bite*(1-.97f*close),0,0);
    p[WEye0]=p[WSkull];
    rotateJoint(p+WEye1,p+WHip,(V){0,1.193f,-.307f},0,m.key,0);
    float waggle=clock ? .18f*sinf(4.83f*t)*(1-m.wind)*(1-m.spring) : .029f*sinf(2.4f*t);
    for (int i=0;i<2;i++) {
        int s=i ? 1 : -1;
        float glower=clock ? .07f+.262f*m.wind-.27f*m.hurt : .28f+.163f*m.wind;
        rotateJoint(p+WBrow0+i,p+WSkull,(V){s*.184f,.161f,.249f},0,0,s*glower);
        Joint ear=mount(p+WSkull,(V){s*.212f,.198f,-.047f});
        float flap=clock ? .092f*sinf(2*phase+.8f*s)*w.drive+.163f*m.impact : 0;
        float fold=.139f*w.drive+.56f*m.wind+.242f*m.leap+.974f*m.spring+
                   .377f*m.hurt+.203f*m.retreat+flap;
        rotateJoint(p+WEar0+i,&ear,(V){0},-.128f-fold,.112f*s+waggle,-s*(.132f+.422f*fold));
    }
    static const V hinge[]={{0,.858f,-.558f},{0,.934f,-.823f},{0,.994f,-1.06f},{0,1.07f,-1.286f}};
    for (int i=0;i<4;i++) {
        float swing=clock ? .124f*sinf(5*t-.541f*i)+.131f*m.hurt : .049f*sinf(1.93f*t-.353f*i);
        float lag=w.drive*sinf(phase-.44f*i)*(clock ? .076f : .049f);
        float rise=(i ? .053f : .123f)*m.wind-.139f*m.spring-.119f*m.leap-.128f*m.impact;
        rotateJoint(p+WTail0+i,p+(i ? WTail0+i-1 : WHip),hinge[i],
                    rise+lag+(i ? -.027f : .052f),swing-.182f*w.lean,0);
    }
}

static void glint(V center,float age,int hash,Color gold) {
    float u=age/21.f,spread=(.19f+.0037f*hash)*u;
    float angle=hash*2.36f+u*3.07f;
    float size=(.031f+.000247f*hash)*(1-u*u)*smooth(0,.129f,u);
    V p=addV(center,(V){spread*cosf(angle),.093f+u*(.846f+.008f*hash),spread*sinf(angle)});
    V axis={size*cosf(angle),0,size*sinf(angle)};
    V a=addV(p,axis),b=addV(p,scaleV(axis,-1));
    V tip=addV(p,(V){0,1.81f*size,0});
    V base=addV(p,(V){.39f*axis.z,-size,-.39f*axis.x});
    tri(a,b,tip,gold);
    tri(a,base,tip,0xfff0bc);
    tri(b,base,tip,gold);
    tri(a,b,base,0xe59a42);
}

// Each link uses its own local axes. Measure the wave on the assembled
// carving. Sampling every seventeenth face like the original carving
// would throw several hundred sparks from one creature at close range.
void dfHoundEmbers(const Rig *r,const DFCaninePart *parts,bool close,float age,float ground,int slot) {
    V world[1024];
    int count=0;
    for (int j=0;j<DFCanineParts;j++) count+=parts[j][close]->triangles;
    int stride=(count+DFHoundSparks-1)/DFHoundSparks;
#ifdef DF_REPLAY_AUDIT
    dfWolfTrace[slot].faces=count;
#else
    (void)slot;
#endif
    for (int j=0,face=0;j<DFCanineParts;j++) {
        const Model *m=parts[j][close];
        modelVertices(r,m,world);
        for (int i=0;i<m->triangles;i++,face++) {
            Facet f=m->faces[i];
            V a=world[f.a],b=world[f.b],c=world[f.c];
            V at=scaleV(addV(a,addV(b,c)),1.f/3);
            int hash=(face*67+f.b*11)%101;
            float t=age-7-12.4f*clamp((at.y-ground)/1.94f,0,1)-.024f*hash;
            Color color=r->palette[f.paint][f.light&15];
            if (t<=0) {
                tri(a,b,c,color);
                continue;
            }
            Color gold=hash<44 ? 0xffc351 : hash<85 ? 0xffed99 : 0x68efe8;
            if (t<9) {
                float k=smooth(0,9,t);
                V shift=addV(scaleV(at,k),(V){0,.213f*k*k,0});
                tri(addV(scaleV(a,1-k),shift),addV(scaleV(b,1-k),shift),addV(scaleV(c,1-k),shift),
                    blend(color,gold,smooth(0,4,t)));
            }
            if (face%stride==0 && t>3 && t<24) {
                glint(at,t-3,hash,gold);
#ifdef DF_REPLAY_AUDIT
                ++dfWolfTrace[slot].sparks;
#endif
            }
        }
    }
}
