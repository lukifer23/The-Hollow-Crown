#include "DFGroom.h"
#include "DFFigures.h"
#include "DFMetalGL.h"
#include "DFMaterials.h"
#include <assert.h>
#include <stdlib.h>

// Coat and feathers share the indexed pattern layout of a flexible
// sleeve. Leave the original world and clothing streams entirely free.
enum { GroomLimit=8192*3 };
static Vertex coat[GroomLimit];
static int16_t pattern[GroomLimit][2];
static int count;
static struct {
    int pet;
    float time,pace,wind,detail;
    bool active,fine;
} sitter;

void dfGroomClear(void) {
    count=0;
    sitter.active=false;
}
int dfGroomCheckpoint(void) { return count; }
const Vertex *dfGroomRewind(int start) {
    assert(!sitter.active && start>=0 && start<=count && !(start%3));
    count=start;
    return coat+start;
}
int dfGroomSubmit(void) {
    if (count) dfMetalDrawCloth(coat,pattern,count);
    return count/3;
}

#ifdef DF_REPLAY_AUDIT
int dfGroomFacets(unsigned kind) {
    int n=0;
    assert(count<=GroomLimit && count%3==0 && !sitter.active);
    for (int i=0;i<count;++i) {
        Vertex v=coat[i];
        assert(isfinite(v.x) && isfinite(v.y) && isfinite(v.z));
        assert(v.a==coat[i-i%3].a);
        if (!(i%3) && (!kind || v.a==kind)) n++;
    }
    return n;
}
#endif
void dfGroomBegin(const Sitter *s,int pet) {
    assert(!sitter.active);
    sitter.detail=detail;
    if (appleDisplay.quality<2) return;
    V center=s->at;
    float height=pet==SASHA_PET ? 1.06f : pet==ANDARNA_PET ? .46f : .66f;
    center.y+=s->size*.42f*height;
    float pixels=dfFigurePixels(center,s->size*1.46f,s->size*height);
    if (pixels<58) return;
    sitter.active=true;
    sitter.pet=pet;
    sitter.fine=pixels>185;
    sitter.time=s->t;
    sitter.pace=clamp(s->pace*.42f,0,1);
    sitter.wind=s->who==OUT_WITH_YOU ? .14f+.64f*sitter.pace : .024f;
    if (s->who==ON_THE_PAGE) detail=1;
}
void dfGroomEnd(void) {
    detail=sitter.detail;
    sitter.active=false;
}
bool dfGroomFine(void) { return sitter.active && sitter.fine; }

typedef struct { V at; Color c; int16_t u,v; } Corner;
static inline Corner point(const Frame *f,V p,Color c,float u,float v) {
    return (Corner){to(f,p),c,(int16_t)(u*8192.f),(int16_t)(v*8192.f)};
}
static inline void push(Corner p,uint8_t kind) {
    assert(count<GroomLimit);
    coat[count]=(Vertex){p.at.x,p.at.y,p.at.z,p.c>>16,p.c>>8,p.c,kind};
    pattern[count][0]=p.u;
    pattern[count++][1]=p.v;
}
static inline void triangle(Corner a,Corner b,Corner c,uint8_t kind) {
    push(a,kind);
    push(b,kind);
    push(c,kind);
}
static void strip(const Corner a[3],const Corner b[3],uint8_t kind) {
    for (int i=0;i<2;++i) {
        triangle(a[i],a[i+1],b[i],kind);
        triangle(b[i],a[i+1],b[i+1],kind);
    }
}

bool dfFurLock(const Frame *f,V root,V direction,V normal,float width,float length,Color a,Color b) {
    if (!sitter.active || count+24>GroomLimit) return false;
    V flow=unit(direction),side=unit(cross3(flow,normal));
    // A cascade from the shoulder toward the tip. Keep the root fixed
    // when the dog shakes, runs or settles into a sit.
    float phase=18.2f*root.x+10.1f*root.z+7.3f*root.y;
    float wave=sinf(phase+4.15f*sitter.time);
    float curl=width*(.23f*wave+.27f*cosf(3.6f*phase)+sitter.wind*sinf(sitter.time*6.7f+phase*.23f));
    float length2=length*(.78f+.141f*sinf(2.3f*phase));
    bool vane=sitter.pet==STELLUM_PET;
    if (!vane) {
        // Shorter outer guard hairs along the crown. Pull the ends down
        // a little so adjacent locks overlap the next row.
        float crown=easy(.36f,.93f,normal.y);
        length2*=1-.27f*crown;
        float fall=fminf(length2*.19f,width*.36f);
        flow=unit(add(flow,(V){0,-1,0},crown*fall/width));
    }
    V middle=add(add(root,flow,.43f*length2),normal,width*(vane ? .31f : .29f));
    V edge=add(add(add(root,flow,length2),side,curl),normal,width*(vane ? .12f : .08f));
    Color base=shade(a,vane ? .89f : .96f), end=mixed(a,b,vane ? .72f : .55f), litEdge=shade(end,vane ? 1.064f : 1.024f);
    Corner start[3],mid[3];
    for (int j=0;j<3;++j) {
        float sign=j-1;
        V p=add(root,side,width*.39f*sign);
        V q=add(middle,side,width*.8f*sign);
        if (j==1) q=add(q,normal,(vane ? .18f : .12f)*width);
        float u=.14f*root.x+.07f*root.y+sign*.031f;
        start[j]=point(f,p,j==1 ? a : base,u,0);
        mid[j]=point(f,q,j==1 ? litEdge : j==0 ? a : mixed(base,end,.51f),u,.05f);
    }
    strip(start,mid,vane ? DFFlightFeather : DFFleece);
    float u=.14f*root.x+.07f*root.y;
    Corner center=point(f,edge,litEdge,u,.115f);
    for (int i=0;i<2;++i) {
        float sideward=i ? 1 : -1;
        float taper=vane ? .17f : .22f+.067f*sinf(5.6f*phase+sideward);
        V shortTip=add(add(edge,side,sideward*width*(vane ? .61f : .39f)),flow,-length2*taper);
        Corner small=point(f,shortTip,end,u+sideward*.017f,.102f);
        triangle(mid[i],mid[i+1],small,vane ? DFFlightFeather : DFFleece);
        triangle(mid[1],small,center,vane ? DFFlightFeather : DFFleece);
    }
    return true;
}

bool dfPinion(const Frame *f,V root,V tip,V out,float width,Color a,Color b,Color gold) {
    if (!sitter.active) return false;
    int spans=sitter.fine ? 5 : 3;
    if (count+spans*24>GroomLimit) return false;
    V way=add(tip,root,-1);
    V side=unit(cross3(unit(way),out));
    float bow=.27f+.084f*sinf(8.7f*sitter.time+root.x*12.f+root.z*7.f);
    for (int back=0;back<2;++back) {
        V n=scaleV(out,back ? -1 : 1);
        V view=outward(f,n);
        Color first=lit(back ? gold : a,view);
        Color last=lit(back ? 0xe39a1c : b,view);
        Corner prior[3];
        for (int i=0;i<=spans;++i) {
            float t=(float)i/spans;
            float w=width*(.46f+.63f*sinf(2.91f*t));
            if (i==spans) w=width*.06f;
            V bend=add(add(root,way,t),out,width*bow*sinf(PI*t));
            Color pigment=mixed(first,last,t);
            Corner next[3];
            for (int j=0;j<3;++j) {
                float sign=j-1;
                V q=add(add(bend,side,w*sign),n,j==1 ? width*.13f+.0015f : .0015f);
                if (j!=1) q=add(q,way,-.086f*t*t);
                Color vane=shade(pigment,j==1 ? 1.12f : j==0 ? .84f : .95f);
                next[j]=point(f,q,vane,.14f*sign,t*.32f);
            }
            if (i) strip(prior,next,DFFlightFeather);
            for (int j=0;j<3;++j) prior[j]=next[j];
        }
    }
    return true;
}

bool dfBeard(const Frame *f,V root,V direction,float width,float length,Color a,Color b) {
    if (!sitter.active || count+36>GroomLimit) return false;
    V way=unit(direction);
    V side=unit(cross3(way,(V){0,1,.01f})),up=cross3(side,way);
    V end=add(root,way,length), waist=add(root,way,.27f*length);
    Corner tip=point(f,end,b,0,.15f);
    Corner foot[4],rim[4];
    for (int k=0;k<4;++k) {
        V d=k==0 ? side : k==1 ? up : k==2 ? scaleV(side,-1) : scaleV(up,-1);
        Color shade0=lit(a,outward(f,d)), shade1=lit(mixed(a,b,.47f),outward(f,d));
        foot[k]=point(f,add(root,d,width*.77f),shade0,k*.02f,0);
        rim[k]=point(f,add(waist,d,width),shade1,k*.02f,.042f);
    }
    for (int k=0;k<4;++k) {
        int t=(k+1)%4;
        triangle(foot[k],foot[t],rim[t],DFScute);
        triangle(foot[k],rim[t],rim[k],DFScute);
        triangle(rim[k],rim[t],tip,DFScute);
    }
    return true;
}

// Turned pieces of the hearth furniture. The very small profiles on the
// collar share the same rim construction. Radii are in the sitter's space.
typedef struct { float h,r; Color paint; uint8_t material; } Band;
static void turnPiece(const Frame *f,V origin,V axis,int sides,const Band *profile,int rings) {
    assert(rings>=2 && sides<=40 && count+(rings-1)*6*sides<=GroomLimit);
    if (count+(rings-1)*6*sides>GroomLimit) return;
    V d=unit(axis);
    V right=unit(cross3(d,fabsf(d.z)<.9f ? (V){0,0,1} : (V){1,0,0}));
    V front=cross3(right,d);
    V lateral[41];
    for (int k=0;k<sides;++k) {
        float a=2*PI*k/sides;
        lateral[k]=add(scaleV(right,sinf(a)),front,cosf(a));
    }
    lateral[sides]=lateral[0];
    float arc=0;
    for (int i=1;i<rings;++i) {
        Band a=profile[i-1],b=profile[i];
        V lo=add(origin,d,a.h),hi=add(origin,d,b.h);
        uint8_t tag=b.material;
        float length=dist(b.r-a.r,b.h-a.h),rim=PI*(a.r+b.r);
        Corner oldA={0},oldB={0};
        for (int k=0;k<=sides;++k) {
            V normal=unit(add(scaleV(lateral[k],b.h-a.h),d,a.r-b.r));
            Color c=lit(b.paint,outward(f,normal));
            float u=rim*k/sides;
            Corner p=point(f,add(lo,lateral[k],a.r),shade(c,.93f),u,arc);
            Corner q=point(f,add(hi,lateral[k],b.r),c,u,arc+length);
            if (k && a.r) triangle(oldA,p,q,tag);
            if (k && b.r) triangle(oldA,q,oldB,tag);
            oldA=p;
            oldB=q;
        }
        arc+=length;
    }
}

static void macawStand(const Frame *f) {
    // A turned cherry post, brass ferrules and a blue enamel foot. Leave
    // the bar's upper surface just under the grasping toes at y=.69.
    static const Band upright[]={
        {0,.246f,0,0},{.029f,.274f,0x28537a,DFGlaze},{.052f,.268f,0x3f8ab0,DFGlaze},
        {.066f,.26f,0xe0ac4c,DFBrass},{.078f,.214f,0x2c79a7,DFGlaze},
        {.093f,.113f,0x58b6c8,DFGlaze},{.118f,.094f,0xb97431,DFBrass},
        {.14f,.084f,0xf4c869,DFBrass},{.158f,.06f,0x623420,DFHide},
        {.229f,.038f,0xa54f29,DFHide},{.383f,.058f,0xc07843,DFHide},
        {.401f,.072f,0x854320,DFHide},{.416f,.073f,0xffcb69,DFBrass},
        {.442f,.061f,0x9f6128,DFBrass},{.469f,.045f,0x79402a,DFHide},
        {.531f,.05f,0xae602b,DFHide},{.574f,.082f,0xd9894a,DFHide},
        {.594f,.09f,0xf9cc70,DFBrass},{.623f,.063f,0xb06e2a,DFBrass},
        {.65f,0,0x965222,DFHide}
    };
    turnPiece(f,(V){0},(V){0,1,0},22,upright,COUNT(upright));
    static const Band spindle[]={
        {-.367f,0,0,0},{-.362f,.028f,0xffe186,DFBrass},{-.351f,.047f,0xf7be64,DFBrass},
        {-.33f,.051f,0xb36328,DFBrass},{-.319f,.049f,0xffdd88,DFBrass},
        {-.29f,.042f,0x824426,DFHide},{-.244f,.044f,0xc37a43,DFHide},
        {.244f,.044f,0xcd8d54,DFHide},{.29f,.042f,0xc37a43,DFHide},
        {.319f,.049f,0x824426,DFHide},{.33f,.051f,0xffdd88,DFBrass},
        {.351f,.047f,0xb36328,DFBrass},{.362f,.028f,0xf7be64,DFBrass},
        {.367f,0,0xffe186,DFBrass}
    };
    turnPiece(f,(V){0,.642f,0},(V){1,0,0},18,spindle,COUNT(spindle));
    for (int sign=-1;sign<=1;sign+=2) {
        // Two arched braces under the ends, each with its own leaf.
        V p={.023f*sign,.473f,0};
        for (int i=1;i<=7;++i) {
            float t=i/7.f;
            V q={sign*(.023f+.23f*t),.473f+.157f*sinf(t*PI*.5f),0};
            rod(f,p,q,.019f,.019f,7,0x954b28);
            p=q;
        }
        bead(f,(V){.116f*sign,.578f,-.019f},(V){.026f,.026f,.009f},8,0xeab35a);
        bead(f,(V){.116f*sign,.578f,-.026f},(V){.014f,.014f,.007f},7,0x228d9d);
    }
}

static void cushion(const Frame *f) {
    // Seam, soft creases tucked into the cord and the depression under
    // Claude's weight. Coordinates stay with the cloth at every fold.
    static const Band course[]={
        {.012f,.36f,0,0},{.02f,.484f,0x642339,DFCloth},{.046f,.528f,0x8f2f47,DFCloth},
        {.084f,.56f,0xb94452,DFCloth},{.101f,.555f,0x93253f,DFCloth},
        {.106f,.57f,0xe8a44b,DFBrass},{.114f,.572f,0xffda86,DFBrass},
        {.12f,.554f,0xad542e,DFBrass},{.133f,.556f,0xc6475e,DFCloth},
        {.153f,.539f,0xdf556a,DFCloth},{.178f,.483f,0xed6671,DFCloth},
        {.184f,.465f,0xfeb482,DFCloth},{.184f,.454f,0xe45959,DFCloth},
        {.19f,.41f,0xea6969,DFCloth},{.177f,.356f,0xd34f55,DFCloth},
        {.162f,.296f,0xad3543,DFCloth},{.159f,0,0xa23042,DFCloth}
    };
    enum { Facets=48 };
    Corner previous[Facets],current[Facets];
    for (int j=0;j<COUNT(course);++j) {
        Band b=course[j];
        for (int i=0;i<Facets;++i) {
            float a=2*PI*i/(float)Facets;
            float crease=(.5f+.5f*cosf(12*a))*(.7f+.3f*sinf(5*a));
            float corner=.5f-.5f*cosf(4*a);
            float fold=easy(.36f,.54f,b.r)*crease;
            float r=b.r*(1+.125f*corner-.026f*fold);
            float y=b.h+.007f*corner*easy(.32f,.5f,b.r)+.009f*fold*(b.h<.11f ? 1 : -1);
            float x=r*1.064f*sinf(a), z=r*.944f*cosf(a);
            Color paint=shade(b.paint,1-.21f*fold+.057f*sinf(a)-.025f*cosf(a));
            current[i]=point(f,(V){x,y,z},paint,x,z+y*.65f);
        }
        for (int i=0;j && i<Facets;++i) {
            int k=(i+1)%Facets;
            triangle(previous[i],previous[k],current[i],b.material);
            if (b.r) triangle(current[i],previous[k],current[k],b.material);
        }
        for (int i=0;i<Facets;++i) previous[i]=current[i];
    }
    for (int x=-1;x<=1;x+=2) for (int z=-1;z<=1;z+=2) {
        V tie={x*.488f,.111f,z*.434f};
        V knot={x*.522f,.079f,z*.463f};
        rod(f,tie,knot,.013f,.017f,6,0xf6c264);
        bead(f,knot,(V){.021f,.022f,.021f},8,0xffce64);
        for (int i=-2;i<=2;++i) {
            V tip={knot.x+x*.024f+i*.011f,.014f+.002f*i*i,knot.z+z*(.027f-.01f*i*x)};
            rod(f,knot,tip,.007f,.009f,5,i%2 ? 0xe79537 : 0xffce76);
        }
    }
}

static void sunStone(const Frame *f) {
    // The pale, level bed must support both outstretched front feet.
    // Break the sandstone into weathered ledges below that line only.
    static const Band edge[]={
        {0,.58f,0,0},{.066f,.621f,0x996143,DFScute},{.095f,.59f,0xb57b56,DFScute},
        {.134f,.571f,0xd3a679,DFScute},{.145f,.554f,0x674555,DFScute},
        {.246f,.572f,0xbf7f54,DFScute},{.262f,.569f,0xeda771,DFScute},
        {.306f,.548f,0xd08956,DFScute},{.352f,.527f,0xdfae74,DFScute},
        {.38f,.537f,0x995e49,DFScute},{.415f,.577f,0xc99565,DFScute},
        {.456f,.567f,0xffd996,DFScute},{.467f,.534f,0xffe9ae,DFScute},
        {.469f,0,0xffdf9d,DFScute}
    };
    enum { Crags=21 };
    Corner prior[Crags],now[Crags];
    for (int j=0;j<COUNT(edge);++j) {
        Band e=edge[j];
        for (int i=0;i<Crags;++i) {
            float a=2*PI*i/(float)Crags;
            float rough=.046f*sinf(4*a)+.027f*sinf(7*a)+.035f*cosf(3*a+.36f*j);
            float r=e.r*(1+rough);
            float y=e.h+(.027f*sinf(3*a)+.022f*cosf(a*5+j*.22f))*sinf(PI*e.h/.47f);
            V p={sinf(a)*r,y,cosf(a)*r};
            Color paint=shade(e.paint,.86f+.27f*rough-.06f*cosf(5*a)+(j>11 ? .14f : 0));
            now[i]=point(f,p,paint,p.x+.4f*p.z,p.y+.39f*p.z);
        }
        for (int i=0;j && i<Crags;++i) {
            int k=(i+1)%Crags;
            triangle(prior[i],prior[k],now[i],e.material);
            if (e.r) triangle(now[i],prior[k],now[k],e.material);
        }
        for (int i=0;i<Crags;++i) prior[i]=now[i];
    }
    // A few blue crystals like the coast, away from the toes.
    for (int sign=-1;sign<=1;sign+=2) for (int j=0;j<4;++j) {
        float a=PI+sign*(.48f+.17f*j),s=sinf(a),c=cosf(a);
        float h=j==1 ? (sign<0 ? .27f : .181f) : j==2 ? .152f : .099f;
        Band b[]={{0,.051f,0,0},{h*.3f,.065f,0x286387,DFJewel},
                 {.75f*h,.042f,j%2 ? 0x35b3c4 : 0x609fdf,DFJewel},{h,0,0xc2ffef,DFJewel}};
        turnPiece(f,(V){s*.591f,.014f,c*.591f},(V){s*.36f,1,c*.3f},5,b,COUNT(b));
    }
}

bool dfPetStand(int pet,float x,float z,float turn) {
    if (appleDisplay.quality<2 || count+3*2000>GroomLimit) return false;
    Frame f=stood((V){x,0,z},turn,1);
    switch (pet) {
    case STELLUM_PET: macawStand(&f); break;
    case CLAUDE_PET: cushion(&f); break;
    case ANDARNA_PET: sunStone(&f); break;
    default: return false;
    }
    return true;
}

bool dfSashaTag(const Frame *f,V at,V up) {
    if (!dfGroomFine() || count+3*900>GroomLimit) return false;
    static const Band strap[]={
        {-.027f,.16f,0,0},{-.024f,.178f,0x8e2620,DFHide},
        {-.02f,.18f,0xffb16a,DFHide},{.017f,.173f,0xd63227,DFHide},
        {.021f,.17f,0xffba70,DFHide},{.025f,.16f,0x8e252b,DFHide}
    };
    turnPiece(f,at,up,28,strap,COUNT(strap));
    V front=unit((V){0,-up.z,up.y});
    V side=unit(cross3(up,front));
    for (int k=-3;k<=3;++k) {
        float a=k*PI/4;
        V n=add(scaleV(front,cosf(a)),side,sinf(a));
        bead(f,add(at,n,.176f),(V){.009f,.009f,.009f},6,0xffcc66);
    }
    // The medallion hangs below the strap, pitching forward when
    // she's standing. Its face carries a raised four-toed paw.
    float sway=sinf(6*sitter.time)*(.003f+sitter.pace*.015f);
    V face=unit(add(front,(V){0,0,1},.88f));
    V bottom=unit(cross3(side,face));
    V clasp=add(at,front,.187f);
    V tag=add(add(add(clasp,bottom,.047f),side,sway),face,.044f);
    rod(f,clasp,tag,.011f,.009f,8,0xfde09a);
    static const Band medal[]={
        {-.011f,0,0,0},{-.01f,.037f,0xdc9236,DFBrass},
        {-.005f,.043f,0xb55e21,DFBrass},{.007f,.043f,0xffbb56,DFBrass},
        {.012f,.038f,0xffe8a3,DFBrass},{.01f,.031f,0xf0ae4d,DFBrass},
        {.01f,0,0x245573,DFGlaze}
    };
    turnPiece(f,tag,face,22,medal,COUNT(medal));
    V center=add(tag,face,.011f);
    bead(f,add(center,bottom,.009f),(V){.013f,.011f,.009f},8,0xffce60);
    for (int i=-3;i<=3;i+=2) {
        V toe=add(add(center,side,.0064f*i),bottom,abs(i)>1 ? -.006f : -.015f);
        bead(f,toe,(V){.0054f,.0054f,.0054f},6,0xffdd87);
    }
    return true;
}
