#include "DFNest.h"
#include "thicket.h"
#include <assert.h>

// The shell and its pigment share a local coordinate system. Keep the
// base in the straw as the egg rocks about its wider end.
typedef struct {
    float x,z,sine,cosine;
} Cradle;

static V shellAt(Cradle c,float azimuth,float latitude,float lift) {
    float h=sinf(latitude);
    float r=.321f*cosf(latitude)*(1-.197f*h)+lift;
    float x=r*sinf(azimuth),y=.434f*h+.137f;
    return (V){c.x+x*c.cosine+y*c.sine,.507f+y*c.cosine-x*c.sine,c.z+r*cosf(azimuth)};
}

static void speckle(Cradle c,float a,float h,float radius,Color ink) {
    V middle=shellAt(c,a,h,.006f),edge[10];
    for (int i=0;i<10;++i) {
        float u=2*PI*i/10;
        edge[i]=shellAt(c,a+radius*cosf(u),h+.79f*radius*sinf(u),.003f);
    }
    for (int i=0;i<10;++i) tri(middle,edge[i],edge[(i+1)%10],ink);
}

static V straw(V p,float angle,float r,float height) {
    return (V){p.x+r*sinf(angle),height,p.z+r*cosf(angle)};
}

static void lining(V p,int seed) {
    // Ribbons thread alternately over and under one another at the rim.
    // Their angles stay fixed while the shell moves.
    for (int band=0;band<3;++band) {
        float r=.40f+.147f*band;
        for (int strip=0;strip<2;++strip) {
            V prev[2]={0};
            for (int i=0;i<=42;++i) {
                float a=i*2*PI/42;
                float u=a*7+.71f*seed+.87f*band+strip*PI;
                float radius=r+.039f*cosf(u);
                float y=.335f+.032f*band+.022f*sinf(u);
                V inner=straw(p,a,radius-.048f,y-.016f);
                V outer=straw(p,a,radius+.048f,y+.016f);
                if (i) {
                    Color dye=strip ? 0xeeb860 : 0xb57c3c;
                    quad(prev[0],inner,outer,prev[1],shade(dye,.94f+.09f*sinf(u)));
                }
                prev[0]=inner;
                prev[1]=outer;
            }
        }
    }
    for (int i=0;i<36;++i) {
        float a=2*PI*i/36;
        V mid={p.x,.311f,p.z};
        tri(mid,straw(p,a,.38f,.312f),straw(p,a+2*PI/36,.38f,.312f),0x85542e);
        float r=.573f+.126f*cosf(13*i+seed);
        V base=straw(p,a,r,.363f),tip=straw(p,a+.4f,r+.133f,.403f+.11f*sinf(i*7+seed));
        V flank=straw(p,a+.177f,r+.025f,.41f);
        tri(base,flank,tip,i%3 ? 0xffce74 : 0xc98d48);
    }
}

void dfNestBasket(int which) {
    const WarmSpot *at=warmNests+which;
    V p={at->x,.3f,at->z};
    enum { Sides=40 };
    V ends[2][Sides];
    // A turned wall under the reeds keeps the ground out of sight.
    static const float profile[][2]={{.57f,.02f},{.737f,.181f},{.855f,.348f},
                                      {.852f,.425f},{.794f,.456f},{.736f,.393f},{.715f,.30f}};
    static const Color tint[]={0x86512c,0xad7139,0x9a542a,0xebb356,0xc68a45,0x92602e};
    for (int j=0;j<COUNT(profile);++j) {
        V *ring=ends[j%2],*prev=ends[1-j%2];
        for (int i=0;i<Sides;++i) {
            float a=2*PI*i/(float)Sides;
            float rise=.022f*sinf(5*a+which)*profile[j][1]*2;
            ring[i]=straw(p,a,profile[j][0]+.012f*sinf(7*a),profile[j][1]+rise);
        }
        if (!j) continue;
        for (int i=0;i<Sides;++i) {
            int next=(i+1)%Sides;
            quad(prev[i],prev[next],ring[next],ring[i],tint[j-1]);
            if (j==COUNT(profile)-1) tri(p,ring[i],ring[next],0xdba652);
        }
    }
    for (int band=0;band<3;++band) {
        for (int i=0;i<Sides;++i) {
            float a=2*PI*i/(float)Sides,b=2*PI*(i+1)/(float)Sides;
            float radius=.70f+.074f*band,y=.092f+.096f*band;
            float wave=.025f*sinf(5*a+band*PI+which),end=.025f*sinf(5*b+band*PI+which);
            V lo=straw(p,a,radius+.011f,y+wave);
            V hi=straw(p,b,radius+.011f,y+end);
            V tip=straw(p,b,radius+.067f,y+end+.083f);
            V top=straw(p,a,radius+.067f,y+wave+.083f);
            quad(lo,hi,tip,top,band==1?0xd8994a:0xeeb965);
        }
    }
    lining(p,which);
}

bool dfNestDetail(const Game *g,int k,float t,Color shell) {
    const WarmSpot *at=warmNests+k;
    float dx=eye.x-at->x,dz=eye.z-at->z;
    if (!inView(at->x,at->z,1.1f)) return false;
    float d2=dx*dx+dz*dz;
    int detail=d2<16 ? appleDisplay.quality : d2<49 && appleDisplay.quality ? 1 : 0;
    // The board can have a sleeping companion and three pupils on it
    // too. Keep space for the steam, gifts and the traveler's party.
    if (nv>COUNT(verts)-16000) return false;
    int start=nv;
    bool cozy=g->p.warm&((unsigned)NEST_COZY<<k);
    float angle=cozy ? .03f*sinf(t*.9f+k) : (k==4?.18f:.1f)*sinf(t*1.9f+2*k);
    if (g->page==NEST_PAGE && g->warm.egg==k && g->warm.rolled) {
        float age=40-g->warm.rolled;
        angle+=.56f*sinf(age*.32f)*(1-age/40.f);
    }
    Cradle c={at->x,at->z,sinf(angle),cosf(angle)};
    const int n=detail>2 ? 28 : detail==2 ? 22 : detail ? 16 : 12;
    const int rows=detail>2 ? 18 : detail==2 ? 14 : detail ? 10 : 8;
    V rings[2][28];
    for (int row=0;row<=rows;++row) {
        float h=PI*(row/(float)rows-.5f);
        V *ring=rings[row&1],*last=rings[1-(row&1)];
        for (int i=0;i<n;++i) ring[i]=shellAt(c,2*PI*i/n,h,0);
        if (!row) continue;
        Color dye=blend(shell,0xfff1c2,.16f*(1+sinf(h)));
        dye=shade(dye,.87f+.13f*clamp((h+.91f)*1.1f,0,1));
        for (int i=0;i<n;++i) {
            int j=(i+1)%n;
            if (row==1) tri(last[i],ring[j],ring[i],dye);
            else if (row==rows) tri(last[i],last[j],ring[i],dye);
            else quad(last[i],last[j],ring[j],ring[i],dye);
        }
    }
    for (int i=0;i<10;++i) {
        float a=2.39996f*i+k,h=-.57f+.157f*i;
        speckle(c,a,h,.123f+.036f*sinf(i*7+k),shade(shell,.70f));
        if (detail>=2) speckle(c,a+.244f,h+.104f,.047f,shade(shell,.77f));
    }
    assert(nv-start<=3500);
    (void)start;
    return true;
}
