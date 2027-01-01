// The letters were written three centuries before the courier arrives.
// Keep the old compass, shelf and bell locations. Each tower is turned
// and dressed in world space once, when the renderer carves the room.
#include "DFKite.h"
#include "DFEffects.h"
#include "rig.h"
#include "visibility.h"

static V up(V v, float h) {
    v.y += h;
    return v;
}

static V around(V v, float a, float radius, float h) {
    return (V){v.x + radius * sinf(a), v.y + h, v.z + radius * cosf(a)};
}

static V offset(V v, V direction, float distance) {
    return addV(v, scaleV(direction, distance));
}

// A course starts at the previous lip. Inward steps give the top ledge
// its highlight without filling in the mouth of a shell or a brazier.
typedef struct {
    float h, r;
    Color paint;
    unsigned char material;
} Course;

static void turned(V center, int sides, const Course *shape, int levels) {
    for (int j = 1; j < levels; ++j) {
        const Course a = shape[j-1], b = shape[j];
        float slope = a.r - b.r;
        float normal = slope / hypotf(b.h - a.h, slope);
        int start = nv;
        V low = around(center, 0, a.r, a.h), high = around(center, 0, b.r, b.h);
        for (int i = 1; i <= sides; ++i) {
            float angle = i * 2 * PI / sides;
            V next = around(center, angle, a.r, a.h), rim = around(center, angle, b.r, b.h);
            float k = .91f + .16f * normal + .16f * (1 - fabsf(normal)) * cosf(angle + .31f);
            Color paint = shade(b.paint, k);
            if (a.r > 0) tri(low, next, high, paint);
            if (b.r > 0) tri(next, rim, high, paint);
            low = next;
            high = rim;
        }
        if (b.material) appleMaterial(start, b.material);
    }
}

static V millBase(SkyPoint p, int side) {
    return (V){p.x + side * 4.56f, p.y - 11.74f, p.z - side * .57f};
}

// Fit the door and shutters to the taper of the drum. Each ledge
// projects a little farther than the curve it borders.
static V millWall(V base, float angle, float width, float h, float lip) {
    float r = 1.88f - .12f * h;
    return around(base, angle + width / r, r + lip, h);
}

static void windowArch(V base, float a, float sill, float w, float rise, float lip, Color paint) {
    float h = sill + rise;
    V bottom = millWall(base, a, -w, sill, lip), tip = millWall(base, a, -w, h, lip);
    for (int i = 1; i <= 6; ++i) {
        float t = PI * i / 6;
        float x = -w * cosf(t);
        V next = millWall(base, a, x, sill, lip);
        V top = millWall(base, a, x, h + w * sinf(t), lip);
        quad(bottom, tip, top, next, paint);
        tip = top;
        bottom = next;
    }
}

static void millWindow(V base, float a, bool door, bool warm) {
    float y = door ? .132f : 3.07f;
    float w = door ? .565f : .31f;
    float h = door ? 1.26f : .66f;
    windowArch(base, a, y, w, h, .042f, 0x743937);
    windowArch(base, a, y, w - .077f, h, .081f, 0x203050);
    if (door) {
        for (int i = -2; i <= 2; ++i) {
            float u = i * .18f;
            float head = y + h + sqrtf(.204f - u*u) - .091f;
            quad(millWall(base, a, u-.079f, y, .115f), millWall(base, a, u+.079f, y, .115f),
                 millWall(base, a, u+.079f, head, .115f), millWall(base, a, u-.079f, head, .115f),
                 i % 2 ? 0xb24a30 : 0x9e412e);
        }
        for (int i=0; i<=1; ++i) {
            float z=y+.38f+i*.69f;
            linkBeam(millWall(base,a,-.41f,z,.163f),millWall(base,a,.41f,z,.163f),
                     .052f,.052f,4,0x31283d);
        }
        V pin = millWall(base,a,-.245f,y+.68f,.138f);
        limb(pin, millWall(base,a,-.245f,y+.68f,.24f),.078f,.073f,6,0xfcc66e);
    } else {
        if (warm) windowArch(base,a,y+.083f,w-.131f,h-.084f,.104f,0xffac48);
        linkBeam(millWall(base,a,0,y,.13f), millWall(base,a,0,y+h+.16f,.13f),
                 .033f,.032f,4,0xefbc86);
        linkBeam(millWall(base,a,-w-.1f,y,.083f), millWall(base,a,w+.1f,y,.083f),
                 .09f,.09f,4,0x83412b);
    }
}

static void millTower(V base, int side) {
    static const Course courses[] = {
        {-.06f,2.05f,0,0}, {.37f,1.99f,0x64475a,DFStone}, {.5f,1.82f,0xad7860,DFStone},
        {2.12f,1.626f,0xffdfa7,DFPlaster}, {2.16f,1.77f,0x623442,0},
        {2.32f,1.75f,0xa64836,DFBeam}, {2.37f,1.596f,0xf0aa61,0},
        {4.44f,1.347f,0xffedc5,DFPlaster}, {4.65f,1.57f,0x683141,DFBeam},
        {4.77f,1.95f,0x983325,DFBeam}, {4.92f,1.96f,0xdb6a3a,DFBeam},
        {4.96f,2.033f,0x24304b,0}, {5.12f,1.62f,0x43678b,0},
        {5.15f,1.71f,0x1c2945,0}, {5.47f,1.246f,0x39577e,0},
        {5.5f,1.32f,0x132640,0}, {5.95f,.781f,0x355177,0},
        {5.97f,.88f,0x192747,0}, {6.53f,.243f,0x293e65,0},
        {6.55f,.331f,0xf07b31,0}, {6.748f,.295f,0xffcc4d,0},
        {7.35f,0,0xe18a39,0}
    };
    turned(base, 18, courses, COUNT(courses));
    for (int i=0; i<9; ++i) {
        float t = i * 2 * PI / 9;
        V peg = around(base,t,1.72f,2.26f);
        V neck = around(base,t,1.39f,4.54f);
        int start = nv;
        linkBeam(peg,neck,.111f,.079f,5,0x80453d);
        linkBeam(around(base,t,1.47f,3.97f),around(base,t,1.871f,4.846f),
                 .081f,.105f,4,0x713740);
        appleMaterial(start,DFPost);
        if (i%3!=0) millWindow(base,t+PI/9,false,(i+side+1)%4==0);
        // Standing seams follow the curve, riveted into the gold cap.
        V eave = around(base,t,2.033f,4.992f);
        V joint = around(base,t,1.34f,5.515f);
        V cap = around(base,t,.235f,6.596f);
        linkBeam(eave,joint,.044f,.048f,4,0x83a6b3);
        linkBeam(joint,cap,.048f,.032f,4,0x6b91aa);
    }
    millWindow(base,side<0 ? .303f : -2.01f,true,false);
}

// Raise the axle slightly into the crosswind. The blade tips pass
// beyond the flared eave and in front of the stone plinth at the bottom.
static Joint millAxle(SkyPoint site, int side) {
    V base = millBase(site, side);
    float a = side < 0 ? -1.08f : -.515f;
    V front = {sinf(a),0,cosf(a)}, right = {cosf(a),0,-sinf(a)};
    V normal = up(scaleV(front,.971338f),.237703f);
    V top = up(scaleV(front,-.237703f),.971338f);
    return (Joint){offset(up(base,3.59f),normal,2.59f),right,top,normal};
}

static V bladePoint(const Joint *blade, float r, float w, float bow) {
    return transform(blade,(V){w,r,bow});
}

static void sail(const Joint *blade, float wind) {
    // The sewn edge stays on the spar. The free edge twists a little
    // in the gust. The dark return of each seam is visible from above.
    static const struct { float r, w; Color dye; } bands[] = {
        {.79f,.39f,0}, {1.08f,.60f,0x9d2926}, {1.62f,.773f,0xd43326},
        {1.77f,.814f,0xffdf9d}, {2.43f,.98f,0xef4b30}, {2.98f,1.031f,0xd4311e},
        {3.27f,1.018f,0xffe9b6}, {3.54f,.945f,0xffad35}
    };
    V prev[4];
    for (int i=0;i<COUNT(bands);i++) {
        float r=bands[i].r;
        float fullness = sinf((r-.79f)*PI/2.75f);
        V row[4];
        for (int j=0;j<4;j++) {
            float u=j/3.f;
            float slack = u*fullness;
            float flutter = .047f*slack*sinf(2.9f*r-wind);
            float bow = (u-1)*.03f - .194f*sinf(u*PI) + .112f*slack + flutter;
            row[j]=bladePoint(blade,r+.153f*u,bands[i].w*u,bow);
            if (i && j) quad(prev[j-1],prev[j],row[j],row[j-1],
                            shade(bands[i].dye,j==1 ? .78f : j==2 ? 1 : 1.09f));
        }
        for (int j=0;j<4;j++) prev[j]=row[j];
    }
}

static Joint millBlade(const Joint *hub, float angle) {
    float c=cosf(angle), s=sinf(angle);
    return (Joint){hub->pos,addV(scaleV(hub->x,c),scaleV(hub->y,-s)),
                   addV(scaleV(hub->x,s),scaleV(hub->y,c)),hub->z};
}

static void rotor(const Joint *hub, float angle, bool working, float wind) {
    for (int i=0;i<4;++i) {
        Joint blade=millBlade(hub,angle+i*PI*.5f);
        V tip=bladePoint(&blade,3.627f,0,0);
        limb(hub->pos,tip,.129f,.071f,5,0x5b3440);
        if (working) sail(&blade,wind+i*1.73f);
        else linkBeam(bladePoint(&blade,.96f,.58f,0),
                      bladePoint(&blade,3.573f,.89f,0),.053f,.047f,4,0x693b31);
        for (int k=0;k<5;++k) {
            if (working && k%4) continue;
            float r=.96f+.625f*k;
            float w=.626f+.081f*k;
            linkBeam(bladePoint(&blade,r,-.135f,-.044f),bladePoint(&blade,r+.14f,w,-.044f),
                     .043f,.057f,4,working ? 0xfabe63 : 0xb27241);
        }
    }
    limb(offset(hub->pos,hub->z,-1.38f),offset(hub->pos,hub->z,.165f),.244f,.305f,9,0x77353b);
    limb(offset(hub->pos,hub->z,.12f),offset(hub->pos,hub->z,.34f),.43f,.36f,10,0xffab39);
    limb(offset(hub->pos,hub->z,.34f),offset(hub->pos,hub->z,.55f),.245f,.07f,7,0x772531);
}

void dfTwinMills(SkyPoint site) {
    millTower(millBase(site,-1),-1);
    millTower(millBase(site,1),1);
    Joint bare=millAxle(site,1);
    rotor(&bare,.71f,false,0);
}

void dfMillCloth(SkyPoint site, float t) {
    Joint working=millAxle(site,-1);
    rotor(&working,1.71f*t-1,true,t*3.1f);

    // Tess's brother took down the red cloth for blankets. One last
    // strip flutters on the tied-off frame while the bread mill turns.
    Joint bare=millAxle(site,1);
    Joint high=millBlade(&bare,.71f);
    V a=bladePoint(&high,3.46f,.07f,.054f);
    V b=bladePoint(&high,3.52f,.432f,.072f);
    for (int i=1;i<=6;++i) {
        float f=i/6.f;
        float u=4.47f*t-i*.93f;
        V c=bladePoint(&high,3.46f-.566f*f,.07f+f*(1.81f+.23f*sinf(u)),.054f+.5f*f+.16f*f*cosf(u));
        V d=bladePoint(&high,3.52f-.375f*f,.432f+f*(1.81f+.23f*sinf(u)),.072f+.5f*f+.16f*f*cosf(u));
        quad(a,b,d,c,i==2 ? 0xffdc84 : shade(0xde3327,.88f+.12f*cosf(u)));
        a=c;
        b=d;
    }
}

static V bellSide(int post) {
    static const float angles[POST_BAG]={.97f,-1.33f,3.02f};
    float a=angles[post];
    return (V){cosf(a),0,-sinf(a)};
}

static void bellFrame(V p, int post) {
    V side=bellSide(post);
    static const Course step[]={
        {0,1.87f,0,0}, {.35f,1.8f,0x4c4252,DFStone}, {.39f,1.75f,0xffb554,0},
        {.57f,1.61f,0x87514c,DFStone}, {.57f,0,0xe6a066,0}
    };
    turned(p,12,step,COUNT(step));
    for (int s=-1;s<=1;s+=2) {
        V base=offset(up(p,.49f),side,1.308f*s);
        int first=nv;
        limb(base,up(base,3.598f),.183f,.142f,6,0x523142);
        linkBeam(offset(up(base,2.91f),side,.01f),offset(up(base,3.56f),side,-.62f*s),
                 .113f,.101f,5,0x863836);
        appleMaterial(first,DFPost);
        taper(base.x,base.y,base.z,.32f,.273f,.481f,7,0x454161);
        taper(base.x,base.y+.463f,base.z,.303f,.298f,.116f,7,0xffc05c);
        taper(base.x,base.y+3.21f,base.z,.23f,.23f,.267f,6,0xc7784c);
    }
    V crown=up(p,4.15f);
    limb(offset(crown,side,-1.75f),offset(crown,side,1.75f),.216f,.216f,6,0x283450);
    for (int s=-1;s<=1;s+=2) {
        V end=offset(crown,side,1.68f*s);
        linkBeam(up(p,4.76f),up(end,.166f),.174f,.137f,5,0xf29332);
        limb(up(end,-.16f),up(end,.503f),.214f,.07f,5,0xffc65b);
    }
    taper(p.x,p.y+4.03f,p.z,.35f,.235f,.584f,8,0x543045);
    taper(p.x,p.y+4.616f,p.z,.281f,0,.398f,7,perches[post].paint);
}

// Keep each island's original enamel and compass bearings. A small
// gap between keys reads as a seam even when the platform turns.
void dfCompass(SkyPoint site, float r, int post) {
    static const Color enamel[]={0x5ca486,0xc37455,0x965965,0x245679,0x38618b};
    V base={site.x,site.y-11.74f,site.z};
    Color tile=enamel[post];
    const Course floor[]={
        {-.32f,.839f*r,0,0}, {-.144f,.84f*r,0x29486b,0},
        {-.07f,.822f*r,0xffcf79,0}, {-.05f,.8f*r,0x6e493f,0},
        {-.05f,.593f*r,0x335768,0}, {.051f,.579f*r,0xfbb460,0},
        {.112f,.548f*r,0xffda83,0}, {.136f,.527f*r,0x75343c,0},
        {.136f,0,tile,DFStonePath}
    };
    turned(base,36,floor,COUNT(floor));
    for (int j=0;j<32;++j) {
        float a=j*PI/16, l=a-.089f, h=a+.089f;
        V u=around(base,l,.602f*r,.012f), v=around(base,h,.602f*r,.012f);
        V w=around(base,h,.793f*r,.012f), x=around(base,l,.793f*r,.012f);
        quad(u,v,w,x,j%2 ? 0x5897a4 : 0x64a8b1);
        if (j%2) continue;
        float width=j%8 ? .027f : .11f;
        V point=around(base,a,.703f*r,.09f);
        V left=around(base,a-width,.706f*r,.071f), right=around(base,a+width,.706f*r,.071f);
        V inside=around(base,a,.603f*r,.076f);
        V outside=around(base,a,j%8 ? .779f*r : .933f*r,.078f);
        tri(inside,left,point,0xffe39a);
        tri(inside,right,point,0xc6834a);
        tri(point,left,outside,j%8 ? 0x95cede : 0xc16338);
        tri(point,right,outside,j%8 ? 0xd5f3f3 : 0xffda7e);
        if (j%4) continue;
        V tip=around(base,a,.488f*r,.206f), tail=around(base,a,.154f*r,.195f);
        V edge=around(base,a-.182f,.281f*r,.196f), other=around(base,a+.182f,.281f*r,.196f);
        tri(tip,tail,edge,shade(tile,1.185f));
        tri(tip,tail,other,shade(tile,.768f));
    }
    // Short courses of cut slate between the eight points of the
    // compass. Leave the original enamel visible along the joints.
    if (post==WIND_DOOR) {
        int start=nv;
        for (int j=0;j<24;++j) {
            float a=PI*j/12;
            Color cut=shade(tile,.941f+.082f*sinf(2.725f*j));
            quad(around(base,a+.004f,.155f*r,.164f),around(base,a+.258f,.155f*r,.164f),
                 around(base,a+.257f,.511f*r,.164f),around(base,a+.005f,.511f*r,.164f),cut);
        }
        appleMaterial(start,DFStonePath);
    }
    if (post<POST_BAG) bellFrame(base,post);
}

static void bellFlag(V p, int post, float t) {
    static const Color cloth[]={0x08704e,0xc23326,0xe68e11};
    taper(p.x,p.y+4.1f,p.z,.122f,.079f,4.17f,6,0x663a49);
    taper(p.x,p.y+8.14f,p.z,.232f,0,.524f,6,0xffd34d);
    // Between the towers the wind runs straight along the avenue.
    V breeze=post==TWIN_MILLS ? (V){-.39f,0,-.921f} :
             post==PEAR_WATCH ? (V){.18f,0,.984f} : (V){.925f,0,.38f};
    V side={breeze.z,0,-breeze.x};
    V a=up(p,8.02f), b=up(p,6.29f);
    for (int i=1;i<=8;++i) {
        float f=i/8.f;
        float phase=4.17f*t-6.3f*f;
        float dx=f*(3.84f+.142f*sinf(phase));
        V c=offset(offset(up(p,8.02f+f*(.241f*cosf(phase)-.174f)),breeze,dx),
                   side,.641f*f*sinf(phase));
        V d=offset(up(c,-1.73f),side,.214f*f*cosf(phase+.73f));
        Color dye=shade(i==4 || i==5 ? 0xfff6d4 : cloth[post],.96f+.149f*cosf(phase));
        if (i==8) {
            V notch=offset(up(a,-.865f),breeze,-.329f);
            tri(a,c,notch,dye);
            tri(b,d,notch,dye);
        } else quad(a,b,d,c,dye);
        a=c;
        b=d;
    }
}

static void bell(V p, int post, float swing) {
    int start=nv;
    const Course brass[]={
        {1.797f,0,0,0}, {1.797f,.866f,0x4e3042,0}, {1.896f,1.012f,0xb36030,0},
        {2.02f,.99f,0xffe391,0}, {2.117f,.835f,0xf2a037,0},
        {2.47f,.64f,0x9a4430,0}, {2.56f,.627f,0xffbf47,0},
        {3.23f,.566f,perches[post].paint,0}, {3.344f,.536f,0xffbf47,0},
        {3.565f,.302f,0xda6f2d,0}, {3.62f,.131f,0xffd573,0}
    };
    turned(p,12,brass,COUNT(brass));
    taper(p.x,p.y+3.566f,p.z,.173f,.141f,.591f,7,0x873f27);
    taper(p.x,p.y+1.23f,p.z,.178f,.298f,.302f,7,0xd77631);
    taper(p.x,p.y+1.524f,p.z,.297f,.126f,.31f,7,0xffcb56);
    if (swing==0) return;
    // Swing around the crossbar so the lip clears the two uprights.
    V side=bellSide(post), s={side.z,0,-side.x};
    float a=sinf(swing), b=cosf(swing);
    for (int i=start;i<nv;++i) {
        Vertex *v=verts+i;
        float dx=(v->x-p.x)*s.x+(v->z-p.z)*s.z;
        float dy=v->y-p.y-4.11f;
        float delta=dx*(b-1)-a*dy;
        v->x+=s.x*delta;
        v->y+=dx*a+dy*(b-1);
        v->z+=s.z*delta;
    }
}


// Six flecks inside the door, pulled by the same updraft as the
// original guide. Taper their span to zero at both ends. Leave the
// large, orange approach marker to the game's guidance setting.
static void doorGleam(SkyPoint p, float t) {
    for (int j=0;j<6;++j) {
        float u=fmodf(t*.427f+j/6.f,1);
        float f=sinf(PI*u);
        float a=t*.821f+j*2.781f+.337f*f;
        float r=1.42f+.436f*f+.27f*cosf(2*a);
        V point={p.x+r*sinf(a),p.y-10.617f+4.85f*u,p.z+r*cosf(a)};
        V tip=up(point,f*.468f), foot=up(point,-f*.588f);
        V left=around(point,a,f*.267f,0), right=around(point,a,-f*.267f,0);
        V ridge=around(point,a+PI/2,f*.288f,.051f);
        tri(left,tip,ridge,0xffd05a);
        tri(right,tip,ridge,0xfffaac);
        tri(left,foot,ridge,0xe78629);
        tri(right,foot,ridge,0xffb944);
    }
}

static void lanterns(SkyPoint p, float time, float open);
static void hangingGlass(V p, float t, float heat);

void dfMovingLandings(const Game *g, float t) {
    const Flight *f=&g->flight;
    Frustum lens=dfOpenLens();
    for (int i=0;i<PERCHES;++i) {
        SkyPoint site=perches[i].sky;
        // Include both mills, their longest blades and the shadow
        // side of the landing. The much taller guide stays independent.
        Bounds bounds={{site.x-13,site.y-15,site.z-15},{site.x+13,site.y,site.z+13}};
#ifdef DF_REPLAY_AUDIT
        if (!dfAllIslands && !inFrustum(&lens,&bounds)) continue;
#else
        if (!inFrustum(&lens,&bounds)) continue;
#endif
        if (i==WIND_DOOR) {
            dfGateCloth(site,t);
            if (storyGuide(g) && f->goal==i) {
                int first=nv;
                doorGleam(site,t);
                appleMaterial(first,DFKiteLight);
            }
            continue;
        }
        if (i==TWIN_MILLS) dfMillCloth(site,t);
        V p={site.x,site.y-11.74f,site.z};
        if (i==SKY_HEARTH) {
            float heat=g->p.firstFire ? 1 : 0;
            if (heat && appleDisplay.air.firstLight && f->petals)
                heat=clamp((66-f->petals-appleDisplay.poseBack)/53.f,0,1);
            hangingGlass(p,t,heat);
            if (heat>0) dfSunFire(up(p,2.648f),t,heat);
            continue;
        }
        bool delivered=g->p.sent & (1<<i);
        float opened=delivered ? 1 : 0;
        if (delivered && (appleDisplay.air.newLetter & (1u<<i)) && f->petals)
            opened=1-clamp((f->petals+appleDisplay.poseBack)/43.f,0,1);
        if (i==PEAR_WATCH) lanterns(site,t,opened);
        bell(p,i,.456f*sinf(10.34f*opened)*(1-opened)*(1-opened));
        if (delivered) bellFlag(p,i,t);
    }
}

static void shell(V p, int egg) {
    // Ribs flare at the equator. The lip has thickness and a separate,
    // dark lining so a hole stays a hole from both sides of the perch.
    enum { N=18 };
    static const Course foot[]={
        {.108f,1.04f,0,0}, {.51f,1.39f,0x9b4d26,0},
        {.983f,1.613f,0xc37a35,0}, {1.39f,1.73f,0xf09d30,0},
        {1.474f,1.79f,0xffef99,0}, {1.886f,1.79f,0x833c27,0},
        {1.976f,1.73f,0xffe477,0}
    };
    turned(p,N,foot,COUNT(foot));
    for (int i=0;i<N;i+=2) {
        float a=i*2*PI/(float)N;
        V side=around(p,a,1.872f,1.686f);
        V top=around(p,a,1.745f,2.126f), bottom=around(p,a,1.745f,1.25f);
        V l=around(p,a-.142f,1.81f,1.684f), r=around(p,a+.142f,1.81f,1.684f);
        tri(bottom,l,side,0xa64c15);
        tri(top,l,side,0xffbe2f);
        tri(bottom,r,side,0xee8e26);
        tri(top,r,side,0xffea94);
    }
    // A different side gave way in each shell. Keep a clear view of
    // the cavity from the normal turn and a high shoulder at the back.
    static const float chip[N]={.21f,.78f,.49f,.99f,.68f,.84f,.34f,.62f,.14f,
                                .76f,.32f,.51f,.28f,.94f,.35f,.69f,.05f,.31f};
    V last[6];
    for (int i=0;i<=N;++i) {
        float a=(i%N)*2*PI/(float)N;
        float fracture=chip[(i*(egg==1 ? 5 : 1)+7*egg)%N];
        float h=2.43f+.27f*egg+fracture*1.055f+.347f*cosf(a-egg*.752f);
        float r=1.693f-.13f*(h-2)*(h-2);
        V now[]={
            around(p,a,1.73f,1.976f),around(p,a,1.716f,2.173f),
            around(p,a,r,h),around(p,a,r-.136f,h-.047f),
            around(p,a,1.51f,1.873f),around(p,a,1.128f,.72f)
        };
        if (i) {
            float k=.85f+.09f*sinf(3*a+egg)+.23f*cosf(a+.314f);
            Color glint=i%6==3 ? 0xffe887 : i%3==2 ? 0xffbf32 : 0xe58b21;
            quad(last[0],last[1],now[1],now[0],shade(0xf19428,k));
            quad(last[1],last[2],now[2],now[1],shade(glint,k));
            quad(last[2],last[3],now[3],now[2],0xfff1ad);
            quad(last[3],last[4],now[4],now[3],shade(0x834634,1.21f-k*.4f));
            quad(last[4],last[5],now[5],now[4],shade(0x402e3c,1.13f-k*.27f));
            tri(last[5],up(p,.57f),now[5],0x292539);
        }
        for (int j=0;j<COUNT(now);++j) last[j]=now[j];
    }
}

// The wands pass alternately inside and outside the upright forks.
static V osier(V p, float t, float row) {
    float radius=6.14f+.18f*cosf(t*3)+.39f*sinf(t*7+row*PI)+row*.132f;
    float h=.489f+row*.464f+.21f*cosf(t*4-row*.391f)+.11f*sinf(t*9);
    return around(p,t,radius,h);
}

void dfGildedNest(SkyPoint site) {
    V p={site.x,site.y-11.74f,site.z};
    for (int i=0;i<3;++i)
        shell(around(p,i*2*PI/3+1.787f,3.56f,0),i);
    static const Color wicker[]={0x813f32,0xae5e32,0xcc8137};
    for (int j=0;j<3;++j) {
        V from=osier(p,0,j);
        for (int i=1;i<=28;++i) {
            V to=osier(p,i*PI/14,j);
            linkBeam(from,to,.32f,.351f,5,shade(wicker[j],1-.063f*(i%3)));
            from=to;
        }
    }
    for (int i=0;i<14;++i) {
        float t=i*PI/7;
        V foot=around(p,t-.257f,5.929f,.154f);
        V fork=around(p,t,6.586f,1.437f+.18f*sinf(t*4));
        linkBeam(foot,fork,.347f,.178f,5,0xa05a31);
        V end=around(p,t+.278f,7.143f,1.843f+.845f*cosf(t*5));
        limb(fork,end,.23f,0,5,0xf9b54e);
        if (i%3==1) continue;
        V spur=around(p,t-.104f,7.072f,2.213f+.305f*sinf(2*t));
        limb(fork,spur,.164f,.038f,5,0x8a4a2d);
        V tip=around(p,t-.24f,7.423f,2.437f+.397f*sinf(2*t));
        tri(fork,tip,spur,0xffda7e);
        tri(fork,tip,around(p,t-.17f,6.783f,1.695f),0xd07422);
    }
}

typedef struct { float x,z,k,twist; } OrchardTree;
static const OrchardTree orchardTrees[]={
    {-4.565f,3.36f,1.13f,-.38f},{4.793f,.131f,.967f,.43f},{-2.296f,-4.855f,1.018f,.13f}
};

static V pearFoot(SkyPoint site, int tree) {
    return (V){site.x+orchardTrees[tree].x,site.y-11.74f,site.z+orchardTrees[tree].z};
}

// One hook shared by the retained branch tip and the hanging lamp.
static V hook(V p, int tree, int j) {
    float angle=.855f+orchardTrees[tree].twist+(j-1)*2.094395f;
    float k=orchardTrees[tree].k;
    return around(p,angle,(j==1 ? 3.35f : 3.127f)*k,(4.647f+j*.319f)*k);
}

static void willowLeaf(V base,float a,float r,float lift,Color green) {
    V tip=around(base,a,r,lift), spine=around(base,a,.55f*r,.452f*lift+.17f);
    V one=around(base,a-.37f,.504f*r,.442f*lift),two=around(base,a+.37f,.57f*r,.52f*lift);
    tri(base,one,spine,green);
    tri(one,tip,spine,shade(green,1.16f));
    tri(base,two,spine,shade(green,.62f));
    tri(two,tip,spine,shade(green,.76f));
}

static void frostedLeaves(V p, float k, int seed) {
    static const Color leaves[]={0x30876f,0x0b725e,0x26766a,0x389781};
    Color green=leaves[seed%4];
    int first=nv;
    V previous[4];
    for (int i=0;i<=9;++i) {
        float a=(i%9)*2*PI/9, s=sinf(3*a+seed), t=cosf(4*a-seed);
        V next[]={
            around(p,a,(.714f+.13f*t)*k,(-.421f+.081f*s)*k),
            around(p,a,(1.134f+.177f*s)*k,(.071f+.137f*t)*k),
            around(p,a,(.841f-.118f*t)*k,(.542f+.216f*s)*k),
            around(p,a,(.766f+.081f*t)*k,(.649f+.182f*s)*k)
        };
        if (i) {
            float hue=.911f+.083f*t+.131f*cosf(a);
            tri(previous[0],next[0],up(p,-.649f*k),shade(green,.462f*hue));
            quad(previous[0],previous[1],next[1],next[0],shade(green,hue*.745f));
            quad(previous[1],previous[2],next[2],next[1],shade(green,hue*1.14f));
            quad(previous[2],previous[3],next[3],next[2],i%2 ? 0x95cad7 : 0x9ed6df);
            tri(previous[3],next[3],up(p,1.025f*k),shade(0xdaf4ee,1+.051f*s));
            if (i%2) willowLeaf(next[1],a+.38f,.66f*k,-.312f*k,green);
        }
        for (int j=0;j<4;++j) previous[j]=next[j];
    }
    appleMaterial(first,DFLeavesSnow);
}

void dfFrostOrchard(SkyPoint site) {
    for (int i=0;i<COUNT(orchardTrees);++i) {
        V p=pearFoot(site,i);
        float k=orchardTrees[i].k;
        V knee=around(p,-1.1f,.35f*k,1.09f*k);
        V fork=around(p,-.504f,.19f*k,2.21f*k);
        V stem=around(p,-1.98f,.36f*k,3.828f*k);
        V crown=around(p,-1.47f,.24f*k,4.978f*k);
        int start=nv;
        linkBeam(up(p,.02f),knee,.623f*k,.387f*k,8,0x613643);
        linkBeam(knee,fork,.417f*k,.32f*k,7,0x844639);
        linkBeam(fork,stem,.34f*k,.264f*k,7,0x683441);
        linkBeam(stem,crown,.241f*k,.128f*k,6,0x5d3742);
        for (int j=0;j<5;++j) {
            float a=j*2*PI/5+i;
            V foot=around(p,a,1.44f*k,.106f);
            linkBeam(up(knee,-.216f*k),foot,.244f,.121f,5,0x673b34);
            willowLeaf(around(p,a,.648f*k,.236f),a+.296f,k,.255f,0x629d83);
        }
        appleMaterial(start,DFPost);
        for (int j=0;j<3;++j) {
            V tip=hook(p,i,j);
            V elbow=up(addV(scaleV(fork,.41f),scaleV(tip,.59f)),-.24f*k);
            V bend=up(addV(scaleV(elbow,.46f),scaleV(tip,.54f)),.325f*k);
            V tuft=addV(scaleV(stem,.539f),scaleV(tip,.461f));
            tuft.y+=.659f*k;
            start=nv;
            linkBeam(fork,elbow,.224f*k,.181f*k,6,0x743c37);
            linkBeam(elbow,bend,.187f*k,.126f*k,5,0x7c4c34);
            limb(bend,tip,.144f*k,.064f*k,5,0x643336);
            linkBeam(elbow,tuft,.156f*k,.088f*k,5,0x553343);
            appleMaterial(start,DFPost);
            frostedLeaves(tuft,1.026f*k,3*i+j);
            willowLeaf(tip,1.81f*i+2.51f*j,1.052f,.325f,0x51bc84);
        }
        frostedLeaves(crown,1.342f*k,4+i);
    }
}

static Color warmMetal(Color from, Color to, float u) {
    Color col=0;
    for (int i=0;i<=16;i+=8) {
        float a=(from>>i)&255, b=(to>>i)&255;
        col|=(Color)(a+(b-a)*u+.5f)<<i;
    }
    return col;
}

static V pearLamp(V pivot, float u, float breeze) {
    // Five panels peel back from the bronze socket. The metal keeps
    // casting a shadow when the amber glass starts to shine.
    V body=up(pivot,-2.096f);
    int start=nv;
    const Course pear[]={
        {0,0,0,0}, {.172f,.408f,0xa9542a,0},
        {.505f,.639f,warmMetal(0x7691b3,0xff8521,u),0},
        {.872f,.595f,warmMetal(0xb5cadb,0xffda3a,u),0},
        {1.424f,.321f,warmMetal(0xe0f0f3,0xfff37d,u),0},
        {1.554f,.238f,0xffa239,0}
    };
    turned(body,8,pear,COUNT(pear));
    if (u>0) appleMaterial(start,DFKiteLight);
    taper(pivot.x,pivot.y-.57f,pivot.z,.308f,.147f,.217f,7,0xae6126);
    taper(pivot.x,pivot.y-.385f,pivot.z,.122f,.071f,.385f,5,0x4b3541);
    for (int j=0;j<5;++j) {
        float a=j*2*PI/5;
        V top=around(body,a,.177f,1.58f);
        V ridge=around(body,a,.77f+.182f*u,.628f+.443f*u);
        V point=around(body,a,.353f+1.01f*u,.08f+.572f*u);
        V l=around(body,a-.557f+.323f*u,.671f+.204f*u,.566f+.489f*u);
        V r=around(body,a+.557f-.323f*u,.671f+.204f*u,.566f+.489f*u);
        tri(top,l,ridge,warmMetal(0xe0f1fa,0xffda72,u));
        tri(top,r,ridge,warmMetal(0x8bacce,0xe57b27,u));
        tri(ridge,l,point,warmMetal(0x82a1c6,0xffbe33,u));
        tri(ridge,r,point,warmMetal(0x516a96,0xb24822,u));
    }
    // Damped pendulum rotation in a common wind direction.
    float c=cosf(breeze), s=sinf(breeze);
    for (int i=start;i<nv;++i) {
        Vertex *v=verts+i;
        float x=v->x-pivot.x, y=v->y-pivot.y;
        v->x=pivot.x+x*c-y*s;
        v->y=pivot.y+y*c+x*s;
    }
    V light={pivot.x+1.304f*s,pivot.y-1.304f*c,pivot.z};
    if (u>0) dfFXFlare(light.x,light.y,light.z,1.886f,0xffae24,.626f*u);
    return light;
}

#ifdef DF_REPLAY_AUDIT
DFPear dfPears[9];
_Static_assert(COUNT(dfPears)==3*COUNT(orchardTrees),"One lamp per branch");
#endif

static void lanterns(SkyPoint p, float t, float open) {
    for (int i=0;i<COUNT(orchardTrees);++i) {
        V center={0};
        float glow=0;
        for (int j=0;j<3;++j) {
            V pivot=hook(pearFoot(p,i),i,j);
            float wake=clamp(open*2.52f-.544f*j-.19f*i,0,1);
            float sway=sinf(2.56f*t+.358f*pivot.x-.2f*pivot.z);
            float u=wake*wake*(3-2*wake);
#ifdef DF_REPLAY_AUDIT
            int first=nv;
#endif
            V lamp=pearLamp(pivot,u,.096f*sway+.021f*sinf(3.2f*t+i));
#ifdef DF_REPLAY_AUDIT
            dfPears[3*i+j]=(DFPear){pivot,u,first,nv};
#endif
            center=addV(center,scaleV(lamp,u));
            glow+=u;
        }
        // A single pool of light follows the lamps on each bough.
        // Keeping the list short also avoids abrupt light swaps at High.
        if (glow>.002f) {
            center=scaleV(center,1/glow);
            dfFXLight(center.x,center.y,center.z,4.83f,0xff9b32,.397f*glow);
        }
    }
}

// The First Hearth. A row of hollow bronze leaves cups the sleeping
// sun. The four slopes of the frame leave a low window on either side.
static V sunPillar(V p, int post) {
    float a=(post%10)*PI/5;
    float height=3.865f+1.884f*cosf(2*a);
    return around(p,a,7.467f,height);
}

static V ropePeg(V p, int post) {
    V a=sunPillar(p,post), b=sunPillar(p,post+1);
    return up(scaleV(addV(a,b),.5f),-.689f);
}

static void colonnade(V p, int post) {
    float a=post*PI/5;
    V crown=sunPillar(p,post);
    V base={crown.x,p.y,crown.z};
    float h=crown.y-base.y;
    const Course section[]={
        {-.09f,1.154f,0,0}, {.374f,1.107f,0x433554,DFStone},
        {.442f,.975f,0xffac48,0}, {.733f,.924f,0xa34231,0},
        {.789f,.84f,0xffd47b,0}, {.942f,.709f,0x443149,0},
        {h-.383f,.59f,0x784057,DFStone}, {h-.264f,.805f,0xad5d46,0},
        {h-.156f,.847f,0x612d3d,0}, {h+.145f,.862f,0xffa72f,0},
        {h+.251f,.655f,0xffdd83,0}, {h+.296f,.599f,0x326780,0},
        {h+.626f,.402f,0x42b1b7,0},{h+.746f,.448f,0xfbb33b,0},
        {h+1.259f,0,0xffe9a3,0}
    };
    turned(base,7,section,COUNT(section));
    // Two long dark recesses in the shaft, picked out on one side.
    for (int k=-1;k<=1;k+=2) {
        float v=a+k*1.32f;
        V foot=around(base,v,.762f,.872f);
        V head=around(crown,v,.64f,-.298f);
        linkBeam(foot,head,.166f,.111f,5,0x492f4b);
        linkBeam(around(foot,v,.149f,0),around(head,v,.108f,0),.063f,.042f,4,0xe69d65);
    }
    V next=sunPillar(p,post+1);
    V prev=crown;
    for (int k=1;k<=4;++k) {
        float u=k*.25f;
        V to=up(addV(scaleV(crown,1-u),scaleV(next,u)),-2.756f*u*(1-u));
        linkBeam(prev,to,.096f,.096f,5,0xe99c37);
        prev=to;
    }
}

static void hangingGlass(V p, float t, float heat) {
    for (int i=0;i<10;++i) {
        V peg=ropePeg(p,i);
        float a=(i+.5f)*PI/5;
        float swing=.167f*sinf(2.47f*t+peg.x*.43f-peg.z*.145f);
        V end=around(peg,a,swing,-1.209f+.5f*swing*swing);
        linkBeam(peg,end,.062f,.091f,4,0x6c3237);
        V hub=up(end,.653f);
        float u=clamp(heat*3.41f-1.678f-.565f*cosf(a),0,1);
        limb(hub,up(hub,.274f),.427f,.158f,6,warmMetal(0xc06c3d,0xffc43b,u));
        int first=nv;
        limb(hub,end,.448f,.122f,6,warmMetal(0x4bbbbe,0xffdb43,u));
        if (u>0) {
            appleMaterial(first,DFKiteLight);
            dfFXFlare(end.x,end.y+.359f,end.z,1.381f,0xffc83a,.71f*u);
        }
        limb(end,up(end,-.156f),.159f,.026f,5,0xb25e34);
    }
}

static void sunRay(V p,float a) {
    V base=around(p,a,2.649f,1.376f), ridge=around(p,a,3.533f,2.711f);
    V l=around(p,a-.107f,3.414f,2.912f), r=around(p,a+.107f,3.414f,2.912f);
    V point=around(p,a+.067f,3.986f,3.836f);
    tri(base,l,ridge,0xbe6524);
    tri(base,ridge,r,0xfbb533);
    tri(ridge,l,point,0xfbab2b);
    tri(ridge,point,r,0xffec93);
    V fold=around(p,a,3.318f,2.964f);
    tri(l,point,fold,0xc96120);
    tri(fold,point,r,0xffce53);
}

void dfFirstHearth(SkyPoint site) {
    V p={site.x,site.y-11.74f,site.z};
    for (int i=0;i<10;++i) colonnade(p,i);
    static const Course bowl[]={
        {.123f,3.131f,0,0}, {.415f,2.836f,0x4b3547,DFStone},
        {.476f,2.58f,0xffd15a,0},{.753f,2.47f,0xa85039,0},
        {.802f,2.063f,0xe5a052,0},{1.297f,1.817f,0x24394e,0},
        {1.326f,2.67f,0x693648,0},{1.591f,2.769f,0xffae34,0},
        {1.681f,2.695f,0x7f422d,0},{2.767f,3.281f,0x157284,0},
        {2.86f,3.461f,0x572d46,0},{3.168f,3.47f,0xf9852c,0},
        {3.252f,3.485f,0xffde71,0},{3.252f,3.02f,0xffc040,0},
        {3.137f,2.915f,0x7d4839,0},{2.359f,2.528f,0x402036,0},
        {2.359f,0,0x211830,0}
    };
    turned(p,24,bowl,COUNT(bowl));
    for (int i=0;i<12;++i) {
        float a=i*PI/6;
        sunRay(p,a);
        // A halo engraved on the paving survives the cold state.
        V c=around(p,a,4.56f,.277f);
        V l=around(p,a-.083f,4.13f,.263f), r=around(p,a+.083f,4.13f,.263f);
        V tip=around(p,a,i%3==0 ? 6.f : 5.255f,.246f);
        tri(c,l,tip,0xf1a544);
        tri(c,tip,r,0xffd67b);
        V start=around(p,a,3.184f,.234f);
        tri(c,l,start,0x9e643e);
        tri(c,start,r,0xf48c35);
        // Staves of burnt thorn arch inward over the ashes.
        V root=around(p,a,2.467f,2.493f);
        V heart=around(p,a+.406f,.58f,2.683f);
        limb(root,heart,.31f,.268f,5,i%2 ? 0x48232d : 0x654038);
        linkBeam(around(p,a+.04f,2.304f,2.787f),up(heart,.246f),
                 .054f,.081f,4,i%2 ? 0xa55836 : 0xd58a49);
    }
    static const Course core[]={
        {2.352f,.864f,0,0},{2.831f,.932f,0x9a5734,0},{2.948f,.736f,0xfbc448,0},
        {3.088f,.416f,0x8f4937,0},{3.12f,0,0xffc054,0}
    };
    turned(p,12,core,COUNT(core));
}

// South Gate looks back towards the Sanctuary of the Wind. Its two
// red columns carry the same bands and snow lip as the three roofs.
static V windPost(V p, int side, bool low) {
    return addV(p,(V){side*(low ? 5.802f : 4.497f),0,low ? 5.11f : 0});
}

static void gateColumn(V foot) {
    static const Course courses[]={
        {.054f,1.336f,0,0}, {.39f,1.277f,0x3a324e,DFStone},
        {.54f,1.178f,0xc96b34,0}, {.626f,1.174f,0xffda80,0},
        {.681f,1.016f,0x76404a,0}, {1.224f,.951f,0x434969,DFStone},
        {1.357f,.944f,0xf59b42,0}, {1.452f,.819f,0xffda7d,0},
        {1.542f,.751f,0x6a2f48,0}, {3.585f,.642f,0xbf4238,DFPost},
        {3.711f,.81f,0x87394b,0}, {3.924f,.854f,0xffb847,0},
        {4.033f,1.009f,0x81343f,0}, {4.228f,1.101f,0x37618c,0},
        {4.342f,1.128f,0xffca64,0}, {4.572f,1.128f,0x20507a,0},
        {4.776f,.916f,0xf1f6ed,0}, {4.776f,0,0xdef0ff,0}
    };
    turned(foot,10,courses,COUNT(courses));
}

// Extrude a single continuous, elliptical curve. The soffit, keystones,
// copper roll and snow cover have separate cross sections. The gold
// molding on each face catches the light from above the saddle.
static void gateArch(V p) {
    typedef struct {float r, depth; Color c;} Rail;
    static const Rail cross[]={
        {-.565f,.55f,0x472e49}, {-.481f,.701f,0xfba64a},
        {-.365f,.693f,0xffde86}, {-.298f,.604f,0x93443c},
        {.261f,.604f,0x71384c}, {.264f,.808f,0x602944},
        {.448f,.815f,0xffc353}, {.554f,.652f,0x304b78},
        {.667f,.703f,0x27678b}, {.729f,.578f,0x90cdeb},
        {.803f,.349f,0xe7f9ff}, {.846f,0,0xf2fcff}
    };
    enum { count=2*COUNT(cross)-1 };
    V prev[count], row[count];
    for (int j=0;j<=20;++j) {
        float a=PI*j/20, x=cosf(a), y=sinf(a);
        for (int k=0;k<COUNT(cross);++k) {
            Rail e=cross[k];
            V v=addV(p,(V){(4.497f+e.r)*x,4.519f+(2.693f+e.r)*y,e.depth});
            row[k]=v;
            row[count-1-k]=(V){v.x,v.y,p.z-e.depth};
        }
        if (j) for (int k=0;k<count;++k) {
            int next=(k+1)%count;
            int rail=k<count/2 ? next : count-1-k;
            float key=(rail==4 && j%4==2) ? 1.361f : 1.f;
            Color c=shade(cross[rail].c,key*(.927f+.09f*x+.063f*y));
            quad(prev[k],prev[next],row[next],row[k],c);
        }
        for (int k=0;k<count;++k) prev[k]=row[k];
    }
}
// A sun on either face and a third on the paving, visible during
// the steep bank when the other two disappear under the snow lip.
static void doorSun(V center, int face) {
    V vertical=face ? (V){0,1,0} : (V){0,0,1};
    V out=face ? (V){0,0,face} : (V){0,1,0};
    float radius=face ? .935f : 1.578f;
    V boss=offset(center,out,.473f);
    V last[7];
    for (int i=0;i<=32;++i) {
        float a=i*PI/16.f;
        V d=addV((V){sinf(a)*radius,0,0},scaleV(vertical,cosf(a)*radius));
        float ray=i%4==0 ? .876f : i%2 ? .406f : .702f;
        V rim[]={
            offset(offset(center,d,.922f),out,face ? -.846f : -.127f),
            offset(offset(center,d,.922f),out,.035f),
            offset(addV(center,d),out,.137f),
            offset(offset(center,d,.922f),out,.213f),
            offset(offset(center,d,ray),out,.234f),
            offset(offset(center,d,.364f),out,.268f),
            offset(offset(center,d,.306f),out,.391f)
        };
        if (i) {
            Color paint[]={0,0x623044,0xb35c2c,0xffcd69,0x235078,i%2 ? 0xffae34 : 0xffed94,0xb95625};
            for (int j=1;j<COUNT(rim);++j)
                quad(last[j-1],last[j],rim[j],rim[j-1],shade(paint[j],.964f+.137f*d.x));
            tri(last[6],rim[6],boss,i%2 ? 0xffd759 : 0xffee8a);
        }
        for (int j=0;j<COUNT(rim);++j) last[j]=rim[j];
    }
}

// Two short strings of the votive cloth from the sanctuary. Solve
// the cable once for each peg. Each panel starts on those same pegs.
static V knot(V p, int side, int peg) {
    V a=up(windPost(p,side,false),4.175f);
    V b=up(windPost(p,side,true),3.907f);
    float u=peg/7.f;
    return up(addV(scaleV(a,1-u),scaleV(b,u)),-2.471f*u*(1-u));
}

void dfSouthGate(SkyPoint site) {
    V p={site.x,site.y-11.74f,site.z};
    gateArch(p);
    doorSun(up(p,.209f),0);
    for (int side=-1;side<=1;side+=2) {
        gateColumn(windPost(p,side,false));
        doorSun(addV(p,(V){0,7.205f,side*.846f}),side);
        static const Course pier[]={
            {-.16f,.656f,0,0}, {.384f,.56f,0x414360,DFStone},
            {.571f,.335f,0xffb850,0}, {.616f,.263f,0x844437,0},
            {3.718f,.16f,0xb7403a,DFPost}, {3.786f,.329f,0xb5622f,0},
            {3.978f,.345f,0xffce72,0}, {4.154f,.362f,0x264066,0},
            {4.516f,.2f,0x70c8de,0}, {4.693f,0,0xfff3c4,0}
        };
        turned(windPost(p,side,true),7,pier,COUNT(pier));
        for (int j=1;j<=7;++j)
            limb(knot(p,side,j-1),knot(p,side,j),.048f,.048f,4,0x743c3b);
    }
}

void dfGateCloth(SkyPoint site, float t) {
    V p={site.x,site.y-11.74f,site.z};
    static const Color weave[]={0xf05439,0xffc449,0x60cee2,0xef5130,0xfff5d5};
    for (int side=-1;side<=1;side+=2) {
        V wind={.9285f,0,-.3714f*side};
        for (int j=0;j<5;++j) {
            V a=knot(p,side,j+2), b=knot(p,side,j+3);
            V across=scaleV((V){b.x-a.x,0,b.z-a.z},.5f);
            V middle=scaleV(addV(a,b),.5f);
            float phase=3.437f*t-.614f*j-side*.853f;
            for (int i=1;i<=5;++i) {
                float bend=1.018f+.355f*sinf(phase-i*.981f)+.192f*cosf(phase*.61f+.177f*i);
                float step=j%2 ? .326f : .401f;
                middle=offset(up(middle,-step*cosf(bend)),wind,step*sinf(bend));
                float width=1-.103f*i;
                Color c=shade(i==4 ? 0xffd479 : weave[j],.814f+.237f*sinf(bend));
                if (i==5) tri(a,b,middle,c);
                else {
                    V end=offset(middle,across,width), start=offset(middle,across,-width);
                    quad(a,b,end,start,c);
                    a=start;
                    b=end;
                }
            }
        }
    }
}
