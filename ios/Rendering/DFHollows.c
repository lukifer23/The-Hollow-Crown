// Beyond Dot's lantern. Seed the details once, at room build time.
// The collision plane, all three hay centers and every planted row
// remain in the same place as the story and the fight.
#include "DFHollows.h"
#include "thicket.h"
#include "DFSight.h"
#include "DFWorldTap.h"
#include <stdlib.h>
#include <string.h>

static float fleck(unsigned seed) {
    seed=(seed^0xa529u)*0x9e3779b9u;
    seed^=seed>>16;
    seed*=0x7feb352du;
    seed^=seed>>15;
    return (seed>>8)*(1.f/16777216);
}

static float wash(float value) {
    float a=clamp(value,0,1);
    return a*a*(3-2*a);
}

static Color fieldSoil(float x,float z,float waves) {
    // Aspect of the worked land, with warm stubble toward the headlands.
    float outer=dist(x,(z-4)*.95f)+waves*.46f;
    float bed=wash((9.6f-outer)*.65f);
    float dust=wash((12.5f-outer)*.47f);
    float line=fabsf(x-.47f*sinf(z*.53f));
    float foot=wash((2.3f-line)*.56f)*wash((-z-2.f)*.31f);
    Color stalks=blend(0x8c934d,0xc3ae60,.48f+.26f*waves);
    Color soil=blend(0x81563b,0xaa7042,.55f+.26f*waves);
    Color soilEdge=blend(0x697938,stalks,dust);
    Color tint=blend(soilEdge,soil,bed);
    return blend(tint,0xc39757,.73f*foot);
}

void dfFieldFloor(int first) {
    for (int i=first;i<nv;i++) {
        Vertex *v=verts+i;
        float x=v->x,z=v->z;
        float waves=.68f*sinf(.7f*x+.24f*z)+.55f*cosf(.57f*z-.32f*x)+.38f*sinf(1.3f*z);
        Color c=fieldSoil(x,z,waves);
        float side=wash((fabsf(x)-11.5f)*.35f);
        float back=wash((fabsf(z)-15.8f)*.41f);
        float gate=wash((fabsf(x)-3.2f)*.6f)*wash(1-fabsf(z-(float)HOLLOW_LINE)*.32f);
        float dapple=.09f*waves-.23f*fmaxf(side,fmaxf(back,gate));
        c=shade(c,1+dapple);
        v->r=c>>16;
        v->g=c>>8;
        v->b=c;
        v->a=DFLoam;
    }
}

// A cut row is continuous along its centerline. Loose clods crop the
// ends and push out from the sides. Keep the crest below the independent
// flashing mound that comes up as Harrow charges.
void dfFurrows(void) {
    int first=nv;
    for (int i=-8;i<=8;i++) {
        float x=i*1.05f, half=sqrtf(81.f-x*x)*.98f;
        unsigned seed=(i+9)*311u;
        int n=4+(int)(.94f*half);
        V prev[5];
        for (int j=0;j<=n;j++) {
            float t=(float)j/n,z=4+(2*t-1)*half;
            float end=wash(fminf(j,n-j)*.42f);
            float spread=.36f+.086f*fleck(seed+j)-.28f*(1-end);
            float y=end*(.028f+.026f*fleck(seed+j+31));
            float yEdge=end*.013f-.006f;
            V p[5]={{x-spread,-.012f,z-.10f},{x-.66f*spread,yEdge,z+.05f},
                    {x,y-.006f,z},{x+.66f*spread,y*.37f-.004f,z+.12f},
                    {x+spread,-.012f,z}};
            if (j) {
                float light=.94f+.12f*fleck(seed+37+j);
                Color earth=blend(0x98704c,0x8e5337,.33f+.30f*sinf(z+.7f*i));
                const float gain[]={.76f,.89f,1.14f,1.f};
                for (int m=0;m<4;m++)
                    quad(prev[m],prev[m+1],p[m+1],p[m],shade(earth,gain[m]*light));
            }
            for (int m=0;m<5;m++) prev[m]=p[m];
        }
    }
    appleMaterial(first,DFLoam);
}

static void scatter(float x,float z,float reach,int count,unsigned seed) {
    // Fallen stems lie in crossing bunches, concentrated by the stack
    // or in the worn ruts outside. A different angle per handful.
    for (int i=0;i<count;i++) {
        float a=2*PI*fleck(seed+i);
        float r=reach*sqrtf(fleck(seed+i+197));
        float cx=x+r*sinf(a),cz=z+r*cosf(a);
        float angle=2*PI*fleck(seed+350+i);
        Color c=blend(0xa66837,0xebc36a,fleck(seed+743+i));
        int stems=i%3 ? 3 : 1;
        for (int j=0;j<stems;j++) {
            float lay=angle+.92f*(fleck(seed+96*i+j)-.5f);
            float u=sinf(lay),v=cosf(lay);
            float len=.035f+.18f*fleck(seed+457+i*3+j);
            float dx=cx+.18f*(fleck(seed+308*i+j)-.5f);
            float dz=cz+.23f*(fleck(seed+659*i+j)-.5f),h=.006f+.003f*j;
            tri((V){dx-u*len,h,dz-v*len},(V){dx+.024f*v,h+.007f,dz-.024f*u},
                (V){dx+u*len,h,dz+v*len},c);
        }
    }
}

static void windrow(float x,float z,float h,unsigned seed) {
    for (int i=0;i<7;i++) {
        float a=6.28f*fleck(seed+i),u=sinf(a),v=cosf(a);
        float r=.37f*fleck(seed+i+91),high=h*(.57f+.5f*fleck(seed+i+313));
        V root={x+r*u,-.015f,z+r*v};
        V head={root.x+high*(.32f*u+.19f),high,root.z+high*.35f*v};
        meadowBlade(root,head,.042f*v,-.042f*u,blend(0x8c9545,0xc9ad4f,fleck(seed+i+419)));
    }
}

void dfHarvestMargin(void) {
    // The camp lamp, gold warning line and center of the rush stay clear.
    for (int side=-1;side<=1;side+=2) {
        scatter(1.62f*side,-13.6f,1.15f,13,475+side);
        scatter(2.4f*side,-6.3f,.96f,12,230+side);
        for (int i=0;i<17;i++) {
            unsigned seed=i*37u+side*249u;
            float angle=.12f+i*.161f+fleck(seed+12)*.084f;
            float r=9.58f+1.04f*fleck(seed+48);
            float x=side*r*sinf(angle),z=4+r*cosf(angle);
            windrow(x,z,.27f+.42f*fleck(seed),seed);
            if (i%7==1) meadowFlower((V){x,0,z},.38f,.13f,0xfff1db);
        }
    }
}

static void hayrick(float x,float z,int id) {
    // A sun-bleached cap hangs over a drum of straw, tied at the waist.
    // Wide at the foot like the solid circle the plow hits.
    enum { n=16 };
    const float height[]={-.04f,.27f,.54f,.88f,1.02f,.96f,1.31f,1.60f,1.85f};
    const float radius[]={1.21f,1.13f,1.06f,.99f,.92f,1.117f,.78f,.42f,.092f};
    const Color color[]={0x996333,0xc08c3d,0xcda049,0xd3a947,0x88532e,0xdfae4f,0xe7c060,0xf4d77e};
    V prev[n], lash[n];
    const float step=2*PI/(float)n;
    int first=nv;
    unsigned seed=id*101u+7;
    float lean=.192f*(2*fleck(seed)-1),turn=5.1f*fleck(seed+10);
    for (int k=0;k<COUNT(radius);k++) {
        V ring[n];
        for (int i=0;i<n;i++) {
            float a=turn+step*i;
            float y=height[k]+.061f*sinf(a+.21f*k)*k/8.f+(fleck(seed+i+k*29)-.5f)*(k==5 ? .16f : .052f);
            float r=radius[k]*(.965f+.083f*fleck(seed+i+81));
            ring[i]=(V){x+r*sinf(a)+lean*y,y,z+r*cosf(a)+.041f*y};
        }
        if (k)
            for (int i=0;i<n;i++) {
                int j=(i+1)%n;
                Color c=shade(color[k-1],.88f+.19f*fleck(seed+i+67));
                quad(prev[i],prev[j],ring[j],ring[i],c);
                if (k==2) {
                    V l=ring[i];
                    l.x+=.007f*sinf(turn+step*i);
                    l.z+=.007f*cosf(turn+step*i);
                    lash[i]=l;
                }
                if (k==5 || k==1 || k==7) {
                    V tip=ring[i];
                    tip.x+=.075f*sinf(turn+step*i);
                    tip.y-=.062f+.21f*fleck(seed+i+54*k);
                    tip.z+=.075f*cosf(turn+step*i);
                    tri(ring[i],ring[j],tip,shade(c,1.33f));
                }
            }
        for (int i=0;i<n;i++) prev[i]=ring[i];
    }
    V top={x+lean*1.94f,1.94f,z+.08f};
    for (int i=0;i<n;i++) tri(prev[i],prev[(i+1)%n],top,0xe6bc67);
    appleMaterial(first,DFStraw);
    // A cord set into the waist. The seam follows the same vertices
    // as the straw surface so it cannot hang away from the stack.
    for (int i=0;i<n;i++) {
        V a=lash[i], b=lash[(i+1)%n], c=b, d=a;
        c.y+=.047f; d.y+=.047f;
        quad(a,b,c,d,0x87562e);
        a.y+=.008f; b.y+=.008f;
        c.y-=.025f; d.y-=.025f;
        float u=.01f*sinf(turn+step*i), v=.01f*cosf(turn+step*i);
        a.x+=u; b.x+=u; c.x+=u; d.x+=u;
        a.z+=v; b.z+=v; c.z+=v; d.z+=v;
        quad(a,b,c,d,0xcd9258);
    }
    for (int i=0;i<11;i++) {
        float a=turn+i*2.4f;
        limb(top,(V){top.x+.14f*sinf(a),1.94f+.28f*fleck(seed+31+i),top.z+.13f*cosf(a)},
             .019f,0,3,0xdeb455);
    }
}

// The loose straw stays in the field when the lens passes through a stack.
void dfHayChaff(void) {
    for (int i=0;i<LAIR_PROPS;i++) {
        Point p=hollowProps[OLD_HARROW][i];
        scatter(p.x,p.z,1.86f,38,i*101u+1295);
    }
}

#ifdef DF_REPLAY_AUDIT
int dfHayCoverage[LAIR_PROPS],dfBackCoverage,dfLampCoverage;
#endif

void dfHayricks(const Game *g) {
    // One immutable copy per stack. Only the camera coverage varies.
    static Vertex straw[LAIR_PROPS][1664];
    static int count[LAIR_PROPS];
    for (int i=0;i<LAIR_PROPS;i++) {
        Point p=hollowProps[OLD_HARROW][i];
        DFSight s=dfSightGroup();
        if (!g->opt.firstPerson) {
            s.level=dfSightVolume(g,(V){p.x,2.08f,p.z},1.15f,1.f);
        }
        // Through the straw is still through a solid object for picking.
        dfWorldBody((V){p.x,0,p.z},1.75f,1.15f);
        if (!count[i]) {
            hayrick(p.x,p.z,i);
            count[i]=nv-s.first;
            if (count[i]>COUNT(straw[i])) abort();
            memcpy(straw[i],verts+s.first,count[i]*sizeof(Vertex));
        } else {
            if (nv+count[i]>COUNT(verts)) abort();
            memcpy(verts+nv,straw[i],count[i]*sizeof(Vertex));
            nv+=count[i];
        }
        dfSightEnd(s);
#ifdef DF_REPLAY_AUDIT
        dfHayCoverage[i]=s.level;
#endif
    }
}
// Elms grow through the old boundary. Keep their crowns behind the
// hedge so the opening between the two gates stays visible in a chase.
static void elm(float x,float z,float h,unsigned seed) {
    float lean=.65f*(fleck(seed)-.5f);
    V crotch={x+lean,h*.55f,z};
    int first=nv;
    limb((V){x,-.2f,z},crotch,.35f,.21f,8,0x614738);
    V bough[3];
    for (int j=0;j<3;j++) {
        float a=2.1f*j+3.7f*fleck(seed+60),r=h*(j==1 ? .07f : .21f);
        bough[j]=(V){crotch.x+r*sinf(a),h*(j==1 ? .94f : .72f+.14f*fleck(seed+j)),z+r*cosf(a)};
        limb(crotch,bough[j],.16f,.074f,6,0x654635);
    }
    appleMaterial(first,DFPost);
    for (int j=0;j<3;j++) {
        Color c=blend(0x5b833c,0xa29c44,fleck(seed+j));
        foliage(bough[j].x,h*(j==1 ? .82f : .60f),bough[j].z,.33f*h,.45f*h,8,c);
    }
}

void dfFieldHedge(float x,float z,float r,float h,int id) {
    unsigned seed=307u*id+162;
    float high=h*(.57f+.18f*fleck(seed+4));
    Color c=blend(0x4b753a,0x869438,fleck(seed+43));
    foliage(x,-.49f,z,1.23f*r,high+.78f,7,c);
    if ((id+1)%5==0) {
        float k=.62f*r;
        foliage(x+.16f,-.21f,z-.67f,k,high*.61f,6,shade(c,.83f));
    }
    if (id%9==2 || id==104) {
        float away=1+2.5f/dist(x,z);
        elm(x*away,z*away,4.8f+3.f*fleck(seed+21),seed);
    }
}

void dfFieldHills(void) {
    // Face each slope back toward the valley. Even the inner edge
    // starts outside the fence, so the hills cannot cover the trees.
    enum { segments=56 };
    V last[4];
    for (int i=0;i<=segments;i++) {
        float a=2*PI*(i%segments)/(float)segments;
        float u=sinf(a),v=cosf(a);
        float roll=1.1f*cosf(a*7)+.65f*sinf(a*5)+.26f*sinf(a*11);
        float h=5.65f+roll+.36f*sinf(13*a+.45f);
        float l=1.f/fmaxf(fabsf(u)/17.f,fabsf(v)/21.f);
        float ridge=l+9+1.7f*roll;
        V p[4]={{l*u,-.35f,l*v},
                {(l+2)*u,h*.46f,(l+2)*v},
                {(ridge-3)*u,h*.89f,(ridge-3)*v},
                {ridge*u,h,ridge*v}};
        if (i) {
            float gain=.97f+.041f*roll;
            quad(last[0],p[0],p[1],last[1],shade(0x5b793c,gain));
            quad(last[1],p[1],p[2],last[2],shade(0x75904e,gain));
            quad(last[2],p[2],p[3],last[3],shade(0x9cb45d,gain));
        }
        for (int j=0;j<4;j++) last[j]=p[j];
    }
}

// Two lengths of thorn and a splintered gate where the plow came through.
// Fence ends remain behind the authored +/-4.4 m gap on both sides.
void dfFieldBank(int s) {
    float z=HOLLOW_LINE;
    for (int i=0;i<8;i++) {
        float x=s*(5.13f+1.19f*i);
        unsigned seed=257u*(i+4)+s*31;
        float h=1.72f+.37f*fleck(seed);
        Color c=blend(0x53814a,0x99a438,fleck(seed+53));
        foliage(x,-.36f,z,.72f,h+.35f,7,c);
        if (i%2) foliage(x+.28f*s,.17f,z-.093f,.58f,h,6,shade(c,1.03f));
        if (i%3==1) {
            windrow(x,z-.86f,.46f,seed+173);
            meadowFlower((V){x-.36f,0,z-.76f},.35f,.095f,0xf3e5ce);
        }
    }
    for (int side=-1;side<=1;side+=2) {
        int first=nv;
        float face=z+side*.55f;
        for (int i=0;i<4;i++) {
            float x=s*(4.56f+2.87f*i);
            limb((V){x,-.13f,face},(V){x+.072f*s,1.29f+.29f*fleck(17u+i+s),face},
                 .103f,.089f,6,0x835132);
        }
        appleMaterial(first,DFPost);
        first=nv;
        for (int j=0;j<2;j++) {
            float y=.47f+j*.52f;
            V last={4.49f*s,y+.14f*s,face+.064f*side};
            for (int i=1;i<4;i++) {
                float x=s*(4.62f+2.87f*i);
                V next={x,y+.06f*sinf(i*4.2f+s),last.z};
                limb(last,next,.086f,.077f,5,0xb07841);
                last=next;
            }
        }
        // A torn diagonal and two pegs still clinging to the post.
        float end=face+.108f*side;
        V broken={5.11f*s,.52f+.15f*s,end};
        limb((V){4.61f*s,1.16f,end},broken,.08f,.07f,5,0xae6833);
        for (int j=0;j<3;j++) {
            V tip={broken.x+s*(.08f+.042f*j),broken.y-.08f*(3-j),end+.033f*(j-1)};
            limb(broken,tip,.038f,0,4,0xe0a460);
        }
        appleMaterial(first,DFBeam);
        first=nv;
        for (int j=0;j<2;j++) {
            float y=.47f+j*.52f+.14f*s;
            limb((V){4.61f*s,y,end},(V){4.61f*s,y,end+.086f*side},.04f,.047f,6,0x544141);
        }
        appleMaterial(first,DFMetalwork);
    }
}
