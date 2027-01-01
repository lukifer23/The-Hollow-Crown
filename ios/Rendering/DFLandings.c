// The letters were written three centuries before the courier arrives.
// Keep the old compass, shelf and bell locations. Each tower is turned
// and dressed in world space once, when the renderer carves the room.
#include "DFKite.h"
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
    if (post<POST_BAG) bellFrame(base,post);
}

static void bellFlag(V p, int post, float t) {
    static const Color cloth[]={0x08704e,0xc23326,0xe68e11};
    taper(p.x,p.y+4.1f,p.z,.122f,.079f,4.17f,6,0x663a49);
    taper(p.x,p.y+8.14f,p.z,.232f,0,.524f,6,0xffd34d);
    // Between the towers the wind runs straight along the avenue.
    V breeze=post==TWIN_MILLS ? (V){-.39f,0,-.921f} : (V){.925f,0,.38f};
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

void dfMovingLandings(const Game *g, float t) {
    const Flight *f=&g->flight;
    Frustum lens=dfOpenLens();
    for (int i=0;i<POST_BAG;++i) {
        SkyPoint site=perches[i].sky;
        // Include both mills, their longest blades and the shadow
        // side of the landing. The much taller guide stays independent.
        Bounds bounds={{site.x-13,site.y-15,site.z-15},{site.x+13,site.y,site.z+13}};
#ifdef DF_REPLAY_AUDIT
        if (!dfAllIslands && !inFrustum(&lens,&bounds)) continue;
#else
        if (!inFrustum(&lens,&bounds)) continue;
#endif
        if (i==TWIN_MILLS) dfMillCloth(site,t);
        V p={site.x,site.y-11.74f,site.z};
        bool delivered=g->p.sent & (1<<i);
        float swing=0;
        if (delivered && (appleDisplay.air.newLetter & (1u<<i)) && f->petals) {
            float u=1-clamp((f->petals+appleDisplay.poseBack)/43.f,0,1);
            swing=.456f*sinf(10.34f*u)*(1-u)*(1-u);
        }
        bell(p,i,swing);
        if (delivered) bellFlag(p,i,t);
    }
}
