// What people have left behind in Dot's four hollows.
// The ledger and the geometry share the original four collected bits.
#include "DFHollows.h"
#include "DFPoseClock.h"
#include "thicket.h"

#ifdef DF_REPLAY_AUDIT
struct DFFindTrace dfFindTrace;
#endif

enum {
    Oxblood=0x912e30, Strawberry=0xd53f34, Lace=0xffefc3, Parchment=0xffdda1,
    Beeswax=0xffc952, Gilt=0xdf9241, Firkin=0x643727, Walnut=0x9d5233
};

static float unfold(float a,float b,float u) {
    float f=clamp((u-a)/(b-a),0,1);
    return f*f*(3-2*f);
}

static V roundAt(V at,float a,float r,float h) {
    return (V){at.x+r*sinf(a),at.y+h,at.z+r*cosf(a)};
}

static void coin(V p,float r) {
    taper(p.x,p.y,p.z,r,r*.96f,.22f*r,8,Gilt);
    taper(p.x,p.y+.22f*r,p.z,.94f*r,.83f*r,.099f*r,8,Beeswax);
}

// The comb is inside a lidded stoneware pot. The little red crimp
// stays visible across the three rings of glaze.
static void crock(V p,float f) {
    const float y[]={0,.062f,.126f,.235f,.276f,.302f,.325f};
    const float r[]={.151f,.184f,.193f,.169f,.133f,.143f,.132f};
    const Color c[]={0x9c521e,0xd77d25,0xffb032,0xffd478,0xeba047,0x8e4622};
    V last[12];
    int first=nv;
    for (int j=0;j<COUNT(y);j++) {
        V ring[12];
        for (int i=0;i<12;i++) ring[i]=roundAt(p,PI*i/6,r[j]*f,y[j]*f);
        if (j) {
            for (int i=0;i<12;i++) {
                int k=(i+1)%12;
                quad(last[i],last[k],ring[k],ring[i],shade(c[j-1],.94f+.06f*cosf(PI*i/3)));
            }
        }
        for (int i=0;i<12;i++) last[i]=ring[i];
    }
    appleMaterial(first,DFGlaze);
    // Cream cloth and the seal, tied with two strands of red.
    for (int i=0;i<14;i++) {
        float a=PI*i/7,b=a+PI/7;
        V l=roundAt(p,a,.14f*f,.341f*f),r=roundAt(p,b,.14f*f,.341f*f);
        tri(l,r,roundAt(p,0,0,.363f*f),i%3 ? Lace : Parchment);
        V u=roundAt(p,a,.168f*f,(i%2 ? .272f : .246f)*f);
        V v=roundAt(p,b,.168f*f,(i%2 ? .246f : .272f)*f);
        quad(l,u,v,r,i%2 ? Parchment : Lace);
    }
    taper(p.x,p.y+.304f*f,p.z,.163f*f,.16f*f,.023f*f,14,Strawberry);
    taper(p.x,p.y+.357f*f,p.z,.049f*f,.047f*f,.021f*f,7,Oxblood);
}

static V clothPoint(V p,float a,float u,float open) {
    float crimp=.5f-.5f*cosf(4*a),edge=u*u;
    float r=.213f+u*(.13f+.113f*crimp)+.094f*edge*open;
    float y=.024f+.014f*sinf(8*a+.6f)*u;
    y+=(.032f+.17f*crimp)*edge*(1-open)+.011f*crimp*open;
    return roundAt(p,a,r,y);
}

// The checked edges fall back in four folds. A little card stays
// on the wrapper when the honey and the bus fare are gone.
static void wrappedLunch(float open) {
    V p=dfHollowFindAt(OLD_HARROW);
    float drop=unfold(.12f,.95f,open);
    int first=nv;
    taper(p.x,.011f,p.z,.22f,.224f,.015f,14,Strawberry);
    for (int j=0;j<24;j++) {
        float a=PI*j/12,b=a+PI/12;
        V left=clothPoint(p,a,0,drop),right=clothPoint(p,b,0,drop);
        for (int k=0;k<4;k++) {
            V x=clothPoint(p,a,.25f*(k+1),drop),y=clothPoint(p,b,.25f*(k+1),drop);
            Color c=k==3 ? Lace : k==1 ? (j%2 ? 0xf09474 : 0xe44b43) :
                    j%2 ? Strawberry : Oxblood;
            quad(left,right,y,x,c);
#ifdef DF_REPLAY_AUDIT
            if (j==9 && k==3) dfFindTrace.edge=x;
#endif
            left=x;
            right=y;
        }
    }
    appleMaterial(first,DFCloth);
    // The bus that never came.
    float leaf=.043f+.022f*drop;
    quad((V){p.x+.22f,leaf,p.z-.048f},(V){p.x+.05f,leaf,p.z+.186f},
         (V){p.x-.205f,leaf,p.z+.048f},(V){p.x-.026f,leaf,p.z-.196f},Parchment);
    for (int j=0;j<3;j++) {
        float x=p.x-.026f-.025f*j,z=p.z-.08f+.04f*j;
        limb((V){x,leaf+.004f,z},(V){x+.137f-j*.019f,leaf+.004f,z+.065f},.005f,.004f,3,Firkin);
    }
    taper(p.x-.099f,leaf+.003f,p.z+.044f,.047f,.043f,.014f,7,Strawberry);
    float left=1-unfold(.26f,.925f,open);
    if (left>.025f) {
        float rise=.173f*sinf(PI*open);
        crock((V){p.x+.06f,.051f+rise,p.z+.017f},left);
        first=nv;
        for (int i=0;i<3;i++)
            coin((V){p.x-.154f-.023f*i,.052f+rise+.017f*i,p.z-.133f+.076f*i},.063f*left);
        appleMaterial(first,DFMetalwork);
    }
}


// Cut from the same pale spring rock as the pool's banks. Narrow
// mortar joints and a dipped lip break the reflected edge on the water.
void dfWishingPool(void) {
    V p=dfHollowFindAt(THE_SPOUT);
    int first=nv;
    taper(p.x,0,p.z,1.58f,1.545f,.218f,32,0x4a6166);
    for (int n=0;n<16;n++) {
        float u=PI/8,a=u*n+.007f,b=u*(n+1)-.007f;
        float h=.269f+.027f*sinf(1.73f*n),r=1.58f+.021f*cosf(4.7f*n);
        const float radius[]={r,r-.012f,r-.042f,1.356f,1.32f,1.325f};
        const float height[]={.007f,h-.049f,h,h-.004f,h-.03f,.19f};
        V l[COUNT(radius)],m[COUNT(radius)],t[COUNT(radius)];
        Color stone=blend(0x8eaba8,0xe2dbc2,.44f+.4f*cosf(2.15f*n));
        for (int i=0;i<COUNT(radius);i++) {
            l[i]=roundAt(p,a,radius[i],height[i]);
            m[i]=roundAt(p,.5f*(a+b),radius[i],height[i]-.007f*(i>0));
            t[i]=roundAt(p,b,radius[i],height[i]);
            if (!i) continue;
            static const float light[]={0,.68f,1,1.09f,.94f,.66f};
            quad(l[i-1],m[i-1],m[i],l[i],shade(stone,light[i]));
            quad(m[i-1],t[i-1],t[i],m[i],shade(stone,light[i]*.97f));
            if (i>1) tri(l[0],l[i-1],l[i],shade(stone,.58f));
            if (i>1) tri(t[0],t[i-1],t[i],shade(stone,.58f));
        }
    }
    appleMaterial(first,DFStone);
    first=nv;
    taper(p.x,.218f,p.z,1.341f,1.341f,.014f,32,0x5fb4d6);
    appleWaterLevel(first,.232f);
    // The other wishes stay exactly where they were.
    first=nv;
    for (int j=0;j<9;j++)
        coin(roundAt(p,.45f+j*2.4f,.71f+.43f*sinf(2.99f*j+1.68f),.235f),.053f+.012f*sinf(5.3f*j));
    appleMaterial(first,DFMetalwork);
    for (int n=0;n<4;n++) {
        float a=n*.36f-.21f;
        V foot=roundAt(p,a,1.61f,0);
        for (int i=-2;i<=2;i++) {
            float r=.19f+.10f*cosf(n*2+i*1.4f);
            V tip=roundAt(foot,a+i*1.1f,r,.31f+r-.04f*i*i);
            V fold=roundAt(foot,a+i*1.1f,r*.22f,.15f);
            tri(foot,roundAt(fold,a+.5f*PI,.066f,.031f),tip,0x80a147);
            tri(foot,roundAt(fold,a-.5f*PI,.056f,-.024f),tip,0x527553);
        }
    }
}

static void skyGlass(V p,float f) {
    int first=nv;
    for (int i=0;i<2;i++) {
        V root=roundAt(p,-.9f+PI*i,.074f*f,0);
        V waist=roundAt(root,-.9f+i*PI,.041f*f,(.129f-.042f*i)*f);
        V cap=roundAt(waist,-.9f+i*PI,.036f*f,.092f*f);
        linkBeam(root,waist,.058f*f,.079f*f,5,0x249bd8);
        limb(waist,cap,.079f*f,0,5,0xa3fff7);
    }
    appleMaterial(first,DFJewel);
}

static void wishes(float open) {
    V p=dfHollowFindAt(THE_SPOUT);
    V swept=roundAt(p,PI+.6f,.738f,.242f);
#ifdef DF_REPLAY_AUDIT
    dfFindTrace.edge=swept;
#endif
    float size=1-unfold(.17f,.912f,open);
    if (size>.025f) {
        V lift=roundAt(swept,0,0,.32f*sinf(PI*open));
        skyGlass(lift,size);
#ifdef DF_REPLAY_AUDIT
        dfFindTrace.edge=lift;
#endif
        int first=nv;
        for (int i=0;i<6;i++)
            coin(roundAt(lift,1.14f*i,.202f*size,.007f*i),.082f*size);
        appleMaterial(first,DFMetalwork);
    }
    if (open>.02f && open<.995f) {
        int first=nv;
        float r=.11f+.43f*open,w=.024f*sinf(PI*open);
        for (int j=0;j<24;j++) {
            float a=j*PI/12,b=a+.245f;
            if (j%8<2) continue;
            quad(roundAt(swept,a,r,0),roundAt(swept,b,r,0),
                 roundAt(swept,b,r+w,0),roundAt(swept,a,r+w,0),0x89e5e9);
        }
        aglow(first);
    }
}

// Both the artwork and the touch ray use this hinge, including the
// remaining movement after an early dismissal of the reply.
DFFindLid dfFindLid(int k,float open) {
    V p=dfHollowFindAt(k);
    if (k==THE_DRAUGHT)
        return (DFFindLid){{p.x,.351f,p.z-.026f},0,1,1.37f*unfold(0,.74f,open)};
    return (DFFindLid){roundAt(p,.53f,.418f,.491f),sinf(.53f),cosf(.53f),
                       1.18f*unfold(0,.84f,open)};
}

static V lidPoint(const DFFindLid *q,float x,float y,float z) {
    float c=cosf(q->angle),s=sinf(q->angle);
    float ahead=z*c+y*s;
    return (V){q->pin.x+x*q->c+ahead*q->s,q->pin.y+y*c-z*s,
               q->pin.z-x*q->s+ahead*q->c};
}

// A half lid swings up at the handle. Its snow travels with it. The
// handle, back lid and the little sealed card stay on the basket.
static void picnic(float open) {
    V p=dfHollowFindAt(THE_DRAUGHT);
    DFFindLid q=dfFindLid(THE_DRAUGHT,open);
    int first=nv;
    V lip[2][4];
    for (int j=0;j<2;j++) {
        for (int i=0;i<4;i++) {
            lip[j][i]=lidPoint(&q,i==0 || i==3 ? -.512f : .512f,.07f*j,
                              i<2 ? -.34f : 0);
        }
        quad(lip[j][0],lip[j][1],lip[j][2],lip[j][3],j ? 0x80462d : Walnut);
    }
    for (int i=0;i<4;i++) {
        int k=(i+1)%4;
        quad(lip[0][i],lip[0][k],lip[1][k],lip[1][i],Firkin);
    }
#ifdef DF_REPLAY_AUDIT
    dfFindTrace.edge=lip[0][0];
#endif
    for (int d=-1;d<=1;d+=2)
        limb(lidPoint(&q,.32f*d,.07f,-.335f),lidPoint(&q,.32f*d,.07f,0),.024f,.021f,5,Walnut);
    appleMaterial(first,DFCarving);
    first=nv;
    limb(lidPoint(&q,-.467f,.077f,-.252f),lidPoint(&q,.462f,.079f,-.235f),
         .053f,.072f,7,0xdde9fc);
    appleMaterial(first,DFWindSnow);
    float size=1-unfold(.69f,.988f,open);
    if (size>.025f) {
        float lift=.254f*unfold(.31f,.78f,open);
        V base={p.x+.095f,.11f+lift,p.z-.185f};
        // Red currant cordial with a narrow neck, cork, and paper label.
        float x=base.x,y=base.y,z=base.z;
        first=nv;
        taper(x,y,z,.077f*size,.092f*size,.104f*size,10,0xb83152);
        taper(x,y+.104f*size,z,.092f*size,.04f*size,.044f*size,10,0xf76466);
        taper(x,y+.148f*size,z,.04f*size,.044f*size,.04f*size,10,0xe44652);
        appleMaterial(first,DFJewel);
        taper(x,y+.188f*size,z,.037f*size,.044f*size,.036f*size,8,Gilt);
        taper(x,y+.039f*size,z,.087f*size,.093f*size,.045f*size,10,Lace);
        first=nv;
        for (int j=0;j<4;j++)
            coin((V){p.x-.127f-.042f*j,y+.011f*j+.06f,p.z-.22f+.023f*j},size*.063f);
        appleMaterial(first,DFMetalwork);
    }
}

// The harpist's folding stand and two leaves of a very old book.
// The gilt rules and the ribbon are still on the wrong page.
static void wrongPage(void) {
    Stand q={{12.8f,0,12.6f},.886f,.464f,1,1};
    int first=nv;
    for (int k=0;k<3;k++)
        limb(in(&q,0,.31f,0),roundAt(q.o,k*PI*2/3,.31f,.015f),.032f,.041f,6,Firkin);
    part(&q,(V){0,.14f,0},(V){0,1.29f,0},.064f,.046f,7,Walnut);
    part(&q,(V){-.556f,1.062f,-.152f},(V){.556f,1.062f,-.152f},.044f,.044f,6,Firkin);
    for (int end=-1;end<=1;end+=2)
        part(&q,(V){0,.916f,0},(V){end*.43f,1.064f,-.13f},.026f,.018f,6,Walnut);
    appleMaterial(first,DFCarving);
    taper(q.o.x,.822f,q.o.z,.077f,.077f,.057f,7,Gilt);
    for (int d=-1;d<=1;d+=2) {
        quad(in(&q,0,1.052f,-.115f),in(&q,d*.518f,1.052f,-.198f),
             in(&q,d*.518f,1.622f,.115f),in(&q,0,1.622f,.196f),Oxblood);
        quad(in(&q,0,1.086f,-.117f),in(&q,d*.484f,1.086f,-.212f),
             in(&q,d*.484f,1.597f,.069f),in(&q,0,1.597f,.164f),d<0 ? Parchment : Lace);
        for (int j=0;j<5;j++) {
            float z=-.125f+j*.041f,y=1.174f+.075f*j,w=.317f+.048f*cosf(3*j+d);
            part(&q,(V){.09f*d,y,z},(V){w*d,y,z-.196f*(w-.09f)},.008f,.009f,3,0x99654e);
        }
        part(&q,(V){d*.061f,1.553f,.117f},(V){d*.434f,1.553f,.043f},.014f,.014f,4,Gilt);
    }
    quad(in(&q,-.04f,1.188f,-.107f),in(&q,.012f,1.188f,-.106f),
         in(&q,.034f,.928f,-.235f),in(&q,-.033f,.91f,-.237f),Strawberry);
}

void dfHarpSeat(void) {
    V p=dfHollowFindAt(TANGLE_HARP);
    int first=nv;
    for (int j=0;j<4;j++) {
        float a=.5f*PI*j+.94f;
        V knee=roundAt(p,a,.368f,.163f),ankle=roundAt(p,a,.304f,.075f);
        linkBeam(roundAt(p,a,.286f,.23f),knee,.081f,.056f,7,Walnut);
        linkBeam(knee,ankle,.057f,.043f,7,Firkin);
        limb(ankle,roundAt(p,a,.357f,.019f),.041f,.053f,7,Walnut);
        V toe=roundAt(p,a,.35f,.002f);
        taper(toe.x,toe.y,toe.z,.065f,.052f,.032f,7,Gilt);
    }
    taper(p.x,.18f,p.z,.325f,.356f,.054f,16,Firkin);
    taper(p.x,.232f,p.z,.339f,.336f,.013f,16,0x66233b);
    for (int j=0;j<16;j++) {
        float a=PI*j/8,b=a+PI/8;
        V l=roundAt(p,a,.43f,.48f),r=roundAt(p,b,.43f,.48f);
        quad(roundAt(p,a,.355f,.229f),roundAt(p,b,.355f,.229f),r,l,j%2 ? Walnut : 0x8f422a);
        quad(l,r,roundAt(p,b,.368f,.457f),roundAt(p,a,.368f,.457f),Gilt);
        quad(roundAt(p,a,.328f,.23f),roundAt(p,b,.328f,.23f),
             roundAt(p,b,.368f,.457f),roundAt(p,a,.368f,.457f),Firkin);
        if (j%2) {
            V v=roundAt(p,a,.403f,.381f);
            for (int d=-1;d<=1;d+=2) {
                V point=roundAt(p,a+d*.094f,.405f,.365f);
                limb(point,roundAt(p,a,.425f,.43f),.013f,.014f,5,Beeswax);
                limb(point,roundAt(p,a,.389f,.305f),.014f,.011f,5,Gilt);
            }
            limb(v,roundAt(p,a,.427f,.381f),.028f,.024f,6,Beeswax);
        }
    }
    appleMaterial(first,DFCarving);
    first=nv;
    for (int i=0;i<2;i++)
        for (int j=0;j<16;j++) {
            float a=PI*j/8,r=i ? .422f : .362f,h=i ? .453f : .247f;
            linkBeam(roundAt(p,a,r,h),roundAt(p,a+PI/8,r,h),.022f,.022f,5,i ? Beeswax : Gilt);
        }
    appleMaterial(first,DFMetalwork);
    // A pair of brass knuckles on the pivot spans the gap between
    // the drum and the opening cushion.
    DFFindLid hinge=dfFindLid(TANGLE_HARP,0);
    Stand pin={hinge.pin,hinge.s,hinge.c,1,1};
    first=nv;
    for (int d=-1;d<=1;d+=2) {
        part(&pin,(V){.073f*d,-.103f,-.028f},(V){.073f*d,0,0},.028f,.033f,6,Gilt);
        part(&pin,(V){.032f*d,0,0},(V){.126f*d,0,0},.035f,.035f,8,Beeswax);
    }
    appleMaterial(first,DFMetalwork);
    wrongPage();
}

static void cushion(float open) {
    V p=dfHollowFindAt(TANGLE_HARP);
    // All the seams travel around the same back pin as the velvet.
    DFFindLid q=dfFindLid(TANGLE_HARP,open);
    const float radius[]={.44f,.473f,.478f,.44f,.295f,.081f};
    const float up[]={0,.034f,.059f,.115f,.145f,.106f};
    const Color c[]={Firkin,Gilt,0xe8ad53,0xb53351,0xe74f6b,0xbe344d};
    int first=nv;
    V prior[COUNT(radius)];
    V center=lidPoint(&q,0,.104f,-.418f),under=lidPoint(&q,0,0,-.418f);
    for (int j=0;j<=16;j++) {
        float d=PI*j/8;
        V v[COUNT(radius)];
        for (int i=0;i<COUNT(radius);i++) {
            float y=up[i]-(i>=3 && !(j%2) ? .011f : 0);
            v[i]=lidPoint(&q,sinf(d)*radius[i],y,cosf(d)*radius[i]-.418f);
            if (j && i) quad(prior[i-1],v[i-1],v[i],prior[i],c[i]);
        }
#ifdef DF_REPLAY_AUDIT
        if (j==8) dfFindTrace.edge=v[2];
#endif
        if (j) {
            tri(under,v[0],prior[0],0x6e342a);
            tri(center,v[COUNT(v)-1],prior[COUNT(v)-1],Gilt);
        }
        for (int i=0;i<COUNT(v);i++) prior[i]=v[i];
    }
    appleMaterial(first,DFCaseVelvet);
    float size=1-unfold(.64f,.982f,open);
    if (size>.025f) {
        float y=.251f+.41f*unfold(.355f,.863f,open);
        V t={p.x,y,p.z};
        quad(roundAt(t,.58f,.237f*size,0),roundAt(t,2,.23f*size,0),
             roundAt(t,3.7f,.237f*size,0),roundAt(t,5.13f,.23f*size,0),Lace);
        skyGlass(roundAt(t,.25f,.076f*size,.009f*size),size);
        first=nv;
        for (int i=0;i<4;i++)
            coin(roundAt(t,2.72f+.35f*i,.182f*size,(.009f+.018f*i)*size),.057f*size);
        appleMaterial(first,DFMetalwork);
    }
}

void dfHollowFind(const Game *g,int k) {
    V at=dfHollowFindAt(k);
    if (!inView(at.x,at.z,k==THE_SPOUT ? 1.7f : 1.3f)) return;
#ifdef DF_REPLAY_AUDIT
    int first=nv;
#endif
    float open=dfFindOpening(g);
    switch (k) {
        case OLD_HARROW: wrappedLunch(open); break;
        case THE_SPOUT: wishes(open); break;
        case THE_DRAUGHT: picnic(open); break;
        case TANGLE_HARP: cushion(open); break;
    }
#ifdef DF_REPLAY_AUDIT
    dfFindTrace.faces=(nv-first)/3;
#endif
}
