#include "DFPatrol.h"
#include "DFMarch.h"
#include "DFFigures.h"
#include "DFEffects.h"
#include "DFMaterials.h"
#include "pelt.h"

enum {
    PWheel,PLamp0,PLamp1,PSprout0,PSprout1,PThigh0,PThigh1,PShin0,PShin1,
    PBoot0,PBoot1,PArm0,PArm1,PFore0,PFore1,PHand0,PHand1
};
enum {
    PFlint,PShale,PEdge,PChalk,PLine,PDeep,PIron,PCopper,PGold,PMark,PMoss,PLichen,
    PLeaf,PVein,PGlow,PLight,PPaints
};
_Static_assert(PHand1<MAX_JOINTS && PPaints<=MAX_PAINTS,"millstone rig");
#include "DFPatrol.inc"
#ifdef DF_REPLAY_AUDIT
DFPatrolTrace dfMillTrace;
#endif

static float ease(float a,float b,float x) {
    float u=clamp((x-a)/(b-a),0,1);
    return u*u*(3-2*u);
}

typedef struct {
    float yaw,wind,impact,stun,fall,flinch,lead,follow;
} FlarePose;
typedef struct {
    FlarePose before,now;
    int attacks,age;
    float turn;
    bool visible,deflected;
} FlareClock;
static struct {
    int tick,slot;
    bool active;
    FlareClock imp;
    int blocked;
    Impact blow;
    DFMarch boots;
} stone;

// Sample the warning and the actual release. A parry can stun on the
// release tick itself, while a strike during warning can cancel it.
static void advance(FlareClock *p,const Enemy *e,int kind,bool linked) {
    float duration=e->windLength ? e->windLength : species[kind].windup;
    float high=e->wind ? ease(0,.58f,1-e->wind/duration) : 0;
    bool released=linked && e->attacks!=p->attacks;
    if (released) {
        p->age=0;
        p->deflected=false;
    }
    else if (e->wind || e->fading) p->age=-1;
    else if (linked && p->age>=0) p->age=p->age<25 ? p->age+1 : -1;
    else if (!linked) {
        p->deflected=false;
        int age=species[kind].rest-e->wait;
        p->age=e->attacks && e->state==RECOVER && age>=0 && age<25 ? age : -1;
    }
    p->attacks=e->attacks;
    float drop=e->wind ? 1-ease(0,14,e->wind) : p->age>=0 ? 1-ease(3,25,p->age) : 0;
    FlarePose s={.yaw=e->yaw,.wind=high*(1-drop),.impact=drop,.stun=e->stun && !released,
              .fall=e->fading ? 1-e->fading/(float)STILL_TICKS : 0,.flinch=clamp(.094f*e->flash,0,1)};
    if (p->age>=0) {
        float after=ease(0,6,p->age)*drop;
        s.follow=p->deflected ? -after : after;
    }
    if (linked) {
        FlarePose a=p->now;
        // Steering can alternate on successive ticks at the chest.
        // Let the wheel follow the average direction, then line up
        // with the locked strike well before the final downswing.
        float error=remainderf(s.yaw-a.yaw,2*PI);
        float desired=clamp(error*(e->wind ? .38f : .249f),-.162f,.162f);
        p->turn+=.6f*(desired-p->turn);
        s.yaw=a.yaw+p->turn;
        s.flinch=a.flinch+clamp(s.flinch-a.flinch,-.13f,.246f);
        s.lead=a.lead;
        s.stun=a.stun+clamp(s.stun-a.stun,-.12f,.127f);
        if (!e->wind && p->age<0) {
            s.wind=fmaxf(s.wind,a.wind-.085f);
            s.impact=fmaxf(s.impact,a.impact-.094f);
            s.follow=a.follow+clamp(-a.follow,-.114f,.114f);
        }
    }
    if (!linked) p->turn=0;
    p->before=linked ? p->now : s;
    p->now=s;
    p->visible=true;
}

// A stopped hammer blow has two existing impacts, one on the shield
// and one at ground level. Keep the latter up at the knuckles for its
// lifetime. Snapshot the ring entry so a later effect cannot inherit it.
static void guardBlow(const Game *g,const Enemy *e) {
    stone.blocked=-1;
    if (!g->shield || !g->invul || g->dodge) return;
    Point at={e->x+1.04f*sinf(e->aim),e->z+1.04f*cosf(e->aim)};
    int id=-1;
    bool shield=false;
    for (int i=0;i<IMPACTS;i++) {
        const Impact *q=&g->fight.sparks[i];
        if (q->life<20) continue;
        if (q->height==.19f && dist(q->x-at.x,q->z-at.z)<.002f) id=i;
        if ((q->height==1.06f || q->height==1.03f) && dist(q->x-g->p.x,q->z-g->p.z)<.08f)
            shield=true;
    }
    if (id<0 || !shield) return;
    stone.blocked=id;
    stone.blow=g->fight.sparks[id];
    stone.imp.deflected=true;
}

Impact dfPatrolBurst(const Game *g,int index) {
    Impact q=g->fight.sparks[index];
    const Impact *b=&stone.blow;
    if (stone.active && g->p.area==FIELD && stone.slot==g->slot && stone.tick==g->poseTime &&
        index==stone.blocked && q.x==b->x && q.z==b->z && q.height==b->height &&
        q.color==b->color && q.life<=b->life) {
        q.height=.96f;
        q.color=0xffdfa0;
#ifdef DF_REPLAY_AUDIT
        dfMillTrace.spark=(V){q.x,surface(FIELD,q.x,q.z)+q.height,q.z};
#endif
    }
    return q;
}

void dfPatrolAdvance(const Game *g) {
    if (!g || g->p.area!=FIELD || g->page<PLAY) {
        stone.active=false;
        return;
    }
    bool same=stone.active && stone.slot==g->slot;
    if (same && stone.tick==g->poseTime) return;
    FlareClock *p=&stone.imp;
    bool linked=same && stone.tick+1==g->poseTime && p->visible;
    stone.tick=g->poseTime;
    stone.slot=g->slot;
    stone.active=true;
    const Enemy *e=g->enemy+CACHE_STONE;
    if (e->hp<=0 && !e->fading) { p->visible=false; return; }
    Point at={e->x,e->z};
    if (dist(at.x-stone.boots.center.x,at.z-stone.boots.center.z)>.32f) linked=false;
    if (!linked) stone.blocked=-1;
    if (linked && g->page!=PLAY) p->before=p->now;
    else {
        advance(p,e,COBBLE,linked);
        if (linked && p->age==0) guardBlow(g,e);
        else if (p->age<0 || p->age>20) stone.blocked=-1;
    }
    dfMarchStride(&stone.boots,at,p->now.yaw,1,linked,e->fading!=0,.365f);
    const DFStance *feet=&stone.boots.now;
    Point l=feet->foot[0].spot,r=feet->foot[1].spot;
    float ahead=(r.x-l.x)*sinf(feet->heading)+(r.z-l.z)*cosf(feet->heading);
    float lead=clamp(1.87f*ahead,-1,1)*feet->pace;
    p->now.lead+=clamp(.38f*(lead-p->now.lead),-.187f,.187f);
}

static FlarePose sample(const FlareClock *p,float back) {
    FlarePose s=p->now;
#define FROM(field) s.field+=(p->before.field-s.field)*back
    FROM(yaw); FROM(wind); FROM(impact); FROM(stun); FROM(fall); FROM(flinch); FROM(lead); FROM(follow);
#undef FROM
    return s;
}

// The links are sculpted from the distal pivot to the proximal one
// with radius in metres. Only the local Y basis follows link length.
static void bone(Joint *j,const Joint *frame,V end,V root) {
    V y=add(root,end,-1),axis=unit(y);
    V ref=fabsf(dot3(axis,frame->x))<.98f ? frame->x : frame->z;
    V x=unit(add(ref,axis,-dot3(ref,axis)));
    *j=(Joint){end,x,y,cross3(x,axis)};
}

static void millPaint(Rig *r,const Enemy *e) {
    static const uint8_t materials[MAX_PAINTS]={
        [PFlint]=DFVaultStone,[PShale]=DFVaultStone,[PEdge]=DFCarving,
        [PIron]=DFSteel,[PCopper]=DFBrass,[PGold]=DFBrass,[PMark]=DFBrass,
        [PGlow]=DFJewel,[PLight]=DFJewel
    };
    Color paint[]={0x66768c,0x414863,0x8794a2,0xaeb8bd,0x30324b,0x171d34,
                   0x493746,0xb55b32,0xf4b958,0x863d36,0x6a8739,0xaabc54,
                   0x91c040,0xe9df64,0xffca36,0xfff2ad};
    _Static_assert(COUNT(paint)==PPaints,"millstone colors");
    if (e->wind) {
        paint[PGlow]=0xff6035;
        paint[PLight]=0xffd479;
        paint[PMark]=0xff8b32;
    }
    if (e->stun) paint[PGlow]=0xfff9a6;
    if (e->flash && !e->fading) {
        for (int i=0;i<=PChalk;++i) paint[i]=mixed(paint[i],0xfffada,.79f);
        paint[PGlow]=0xffffff;
    }
    if (e->fading) paint[PGlow]=paint[PLight]=0x21213b;
    paintRig(r,paint,COUNT(paint));
    r->finish=materials;
}

static V atSurface(const Joint *base,float x,float z,bool terrain) {
    V p=transform(base,(V){x,0,z});
    if (terrain) p.y=surface(FIELD,p.x,p.z);
    return p;
}

static V stepOn(Joint *boot,const DFSole *foot,V ground,V offset,bool terrain,int side) {
    Joint base;
    rootJoint(&base,addV((V){foot->spot.x,ground.y,foot->spot.z},offset),foot->yaw,1);
    V heel=atSurface(&base,0,-.13f,terrain), toe=atSurface(&base,0,.24f,terrain);
    float rise=atSurface(&base,.146f,0,terrain).y-atSurface(&base,-.146f,0,terrain).y;
    float slope=atan2f(heel.y-toe.y,.37f),bank=atan2f(rise,.292f);
    base.pos.y=heel.y+(toe.y-heel.y)*(.13f/.37f)+.77f*foot->lift;
    rotateJoint(boot,&base,(V){0},slope+.77f*foot->pitch,0,bank);
#ifdef DF_REPLAY_AUDIT
    V front=transform(boot,(V){0,0,.24f});
    V back=transform(boot,(V){0,0,-.13f});
    dfMillTrace.toe[side]=front;
    dfMillTrace.heel[side]=back;
    dfMillTrace.lift[side]=.77f*foot->lift;
    dfMillTrace.contact[side]=terrain ? fminf(front.y-surface(FIELD,front.x,front.z),
                                              back.y-surface(FIELD,back.x,back.z)) : 0;
#else
    (void)side;
#endif
    return transform(boot,(V){0,.123f,0});
}

static void millPose(Rig *r,const Enemy *e,V ground,const DFStance *step,FlarePose s,float t,bool terrain) {
    Joint *p=r->pose;
    V offset={ground.x-e->x,0,ground.z-e->z};
    if (!terrain) offset=(V){0};
    float shift=step->weight,pace=step->pace;
    float high=s.wind,hit=s.impact,fall=ease(.08f,.69f,s.fall);
    Joint facing,hips;
    rootJoint(&facing,ground,s.yaw,1);
    rootJoint(&hips,ground,step->heading,1);
    float bob=.048f*fabsf(shift)-.019f*pace+.047f*high-.092f*hit-.049f*s.stun*(1-hit);
    V center=transform(&hips,(V){.067f*shift,.608f+bob-.157f*fall,.022f*pace});
    V ankle[2];
    // Lean back over the trailing heel before flexing the hips on a
    // downhill step. A standing boot must not drag to catch the body.
    for (int i=0;i<2;i++) {
        ankle[i]=stepOn(p+PBoot0+i,step->foot+i,ground,offset,terrain,i);
        V hip=add(center,hips.x,i ? .221f : -.221f);
        float dx=ankle[i].x-hip.x,dz=ankle[i].z-hip.z;
        float d=hypotf(dx,dz);
        float shiftBack=ease(.319f,.501f,d)*fmaxf(d-.319f,0)*.87f/fmaxf(d,.001f);
        center.x+=shiftBack*dx;
        center.z+=shiftBack*dz;
    }
    for (int i=0;i<2;i++) {
        V hip=add(center,hips.x,i ? .221f : -.221f);
        float dx=hip.x-ankle[i].x,dz=hip.z-ankle[i].z;
        float reach=sqrtf(fmaxf(.015f,.672f*.672f-dx*dx-dz*dz));
        center.y=fminf(center.y,ankle[i].y+reach);
    }
    float lead=s.lead;
    for (int i=0;i<2;i++) {
        float side=i ? 1 : -1;
        V hip=add(center,hips.x,side*.221f);
        V knee=dfBend(hip,ankle[i],add(hips.z,hips.x,side*.34f),.346f,.341f);
        bone(p+PThigh0+i,&hips,knee,hip);
        bone(p+PShin0+i,&hips,ankle[i],knee);
#ifdef DF_REPLAY_AUDIT
        dfMillTrace.hip[i]=hip;
        dfMillTrace.knee[i]=knee;
        dfMillTrace.ankle[i]=ankle[i];
#endif
    }
    Joint shell=facing;
    shell.pos=add(center,facing.z,.143f*hit-.045f*high-.052f*s.flinch);
    shell.pos.y+=.374f+.015f*sinf(2.22f*t)-.063f*fall;
    float dip=.207f*hit-.142f*high+.058f*pace-.24f*s.flinch+.529f*fall;
    float sway=-.124f*shift+.02f*sinf(3*t)+s.stun*.153f*sinf(t*8);
    rotateJoint(p+PWheel,&shell,(V){0},dip,.151f*lead*(1-hit)+.13f*fall,sway);
    Joint *wheel=p+PWheel;
#ifdef DF_REPLAY_AUDIT
    dfMillTrace.root=wheel->pos;
#endif
    for (int i=0;i<2;i++) {
        float side=i ? 1 : -1;
        Joint lamp=*wheel;
        lamp.pos=transform(wheel,(V){side*.136f,.035f,.392f});
        float shut=e->wind ? .21f*high : .92f*ease(.987f,1,sinf(t*1.71f+.53f));
        rotateJoint(p+PLamp0+i,&lamp,(V){0},0,0,side*(.17f-.45f*high+.29f*s.stun));
        p[PLamp0+i].y=scaleV(p[PLamp0+i].y,1-shut);
        Joint stem=*wheel;
        stem.pos=transform(wheel,(V){side*.036f,.597f,-.016f});
        float sweep=.127f*sinf(3.7f*t+.81f*i)-.255f*pace-.19f*high+.54f*hit-.36f*s.flinch;
        rotateJoint(p+PSprout0+i,&stem,(V){0},sweep,0,.19f*shift+.081f*sinf(2*t+i));
        V shoulder=transform(wheel,(V){side*.586f,.028f,.006f});
        float idle=fmaxf(0,1-high-hit);
        float swing=4*high*hit;
        float walk=side*lead*idle;
        // Spread the heavy hands to clear the mill on the upswing. The
        // downstroke travels out towards the two sides of the impact.
        // Pass through guard height on release. Carry on down on a
        // miss, or knock both fists apart if stopped on the strike.
        float away=fmaxf(0,-s.follow),down=fmaxf(0,s.follow);
        float width=.184f+.334f*high*idle*4-.475f*hit+.145f*s.stun+.25f*away;
        float up=-.621f+1.43f*high+.715f*hit+.014f*sinf(t*2+i)+.1f*fabsf(walk)
                 -.631f*down+.235f*away;
        float forward=.135f-.267f*walk-.104f*high+.558f*hit+.208f*swing
                      +.09f*down-.338f*away+.104f*s.stun;
        V to=vector(&facing,(V){side*width,up,forward});
        float reach=sqrtf(dot3(to,to));
        if (reach>.991f) to=scaleV(to,.991f/reach);
        V wrist=addV(shoulder,to);
        V pole=vector(&facing,(V){side*.82f,.046f-.36f*high,-1});
        V elbow=dfBend(shoulder,wrist,pole,.498f,.507f);
        bone(p+PArm0+i,&facing,elbow,shoulder);
        bone(p+PFore0+i,&facing,wrist,elbow);
        Joint hand=facing;
        hand.pos=wrist;
        rotateJoint(p+PHand0+i,&hand,(V){0},.381f*hit-.735f*high+.27f*walk,.18f*side,
                    side*(.173f*idle-.32f*hit+.29f*high));
#ifdef DF_REPLAY_AUDIT
        dfMillTrace.eye[i]=lamp.pos;
        dfMillTrace.shoot[i]=transform(p+PSprout0+i,(V){side*.227f,.378f-i*.088f,-.014f});
        dfMillTrace.shoulder[i]=shoulder;
        dfMillTrace.elbow[i]=elbow;
        dfMillTrace.fist[i]=wrist;
#endif
    }
}

static int budget(const Model *const *parts,int count,int span) {
    int blocks=0;
    for (int i=0;i<count;i++) blocks+=(parts[i]->triangles+span-1)/span;
    return blocks;
}

// Small or distant carvings keep the same moving links in a linear
// batch. At large sizes curve the silhouette and preserve the grooves.
int dfPatrolSubmit(const Rig *r,const Model *const *parts,int n,V ground,float size,
                   float contours,int coverage,int kind) {
    int first=dfFigureCheckpoint();
    bool curved=contours>230 && dfFigureFits(ground,size,budget(parts,n,DFBlockSize));
    if (curved) {
        if (!dfFigureBeginScaled(r,ground,kind,size)) return false;
        dfFigureContours(contours);
    } else if (!dfFigureBeginLinear(r,kind,budget(parts,n,DFLinearFaces))) return false;
    int faces=0;
    for (int j=0;j<n;j++) {
        drawModel(r,parts[j]);
        faces+=parts[j]->triangles;
    }
    dfFigureEnd();
    if (coverage<16) dfFigureDissolve(first,coverage);
    return faces*(curved ? 4 : 1);
}

bool dfPatrolDraw(const Game *g,const Enemy *e,int kind,V ground,float t) {
    if (kind!=COBBLE) return false;
    bool attached=g && stone.active && stone.tick==g->poseTime && stone.slot==g->slot &&
                  g->p.area==FIELD && e==g->enemy+CACHE_STONE && stone.imp.visible;
    FlareClock one={0};
    DFMarch standing;
    if (!attached) {
        advance(&one,e,kind,false);
        dfMarchStep(&standing,(Point){ground.x,ground.z},e->yaw,1,false,false);
    }
    float back=attached ? appleDisplay.poseBack : 0;
    FlarePose s=sample(attached ? &stone.imp : &one,back);
    DFStance feet=dfMarchSample(attached ? &stone.boots : &standing,back);
    int coverage=(int)(16.5f-16*ease(.19f,.747f,s.fall));
#ifdef DF_REPLAY_AUDIT
    dfMillTrace=(DFPatrolTrace){.wind=s.wind,.impact=s.impact,.stagger=s.stun,
                                .weight=feet.weight,.heading=s.yaw,.coverage=coverage};
#endif
    if (coverage>0) {
        Rig rig={0};
        millPaint(&rig,e);
        millPose(&rig,e,ground,&feet,s,t,g && g->p.area==FIELD);
        const Model *parts[]={&dfMillstone,&dfMillBoots,&dfMillHammers,&dfMillFurrows};
        float pixels=dfFigurePixels(rig.pose[PWheel].pos,1.76f,1.94f);
        int count=appleDisplay.quality>=2 && pixels>75 ? 4 : 3;
        int faces=dfPatrolSubmit(&rig,parts,count,ground,1.09f,pixels*.74f,coverage,DFCarved);
        if (!faces) return false;
#ifdef DF_REPLAY_AUDIT
        dfMillTrace.faces=faces;
#endif
        if (e->wind) {
            V at=transform(rig.pose+PWheel,(V){0,0,.49f});
            dfFXLight(at.x,at.y,at.z,.93f,0xff6624,.17f+.24f*s.wind);
        }
    }
    if (s.fall>.16f) {
        float age=(s.fall-.16f)/.84f;
        for (int i=0;i<16;i++) {
            float u=clamp(age*1.5f-.033f*i,0,1);
            if (u<=0 || u>=1) continue;
            float a=i*2.4f+u*1.74f,r=.16f+.51f*u;
            dfFXFlare(ground.x+r*cosf(a),ground.y+.25f+(i%5)*.21f+1.09f*u,ground.z+r*sinf(a),
                      .134f,i%3 ? 0xffb33a : 0x87f7eb,.81f*sinf(PI*u));
        }
    }
    return true;
}
