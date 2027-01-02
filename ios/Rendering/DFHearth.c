#include "DFHearth.h"
#include "thicket.h"
#include "DFSight.h"
#include <assert.h>

enum { Honey=0xffbf54, Wax=0xffedbd, Walnut=0x703242, Iron=0x392432 };

void dfTurn(float x,float y,float z,float size,int sides,const DFLatheRing *rings,int count) {
    assert(sides>=3 && sides<=24 && count>=2);
    V layer[2][25];
    float sine[25],cosine[25];
    for (int i=0;i<sides;i++) {
        float a = 2*PI*i/sides;
        sine[i] = sinf(a);
        cosine[i] = cosf(a);
    }
    for (int j=0;j<count;j++) {
        V *next = layer[j&1], *last = layer[1-(j&1)];
        float r = size*rings[j].radius;
        for (int i=0;i<sides;i++)
            next[i] = (V){x+r*sine[i],y+size*rings[j].y,z+r*cosine[i]};
        next[sides] = next[0];
        if (!j) continue;
        DFLatheRing base = rings[j-1];
        int first = nv;
        for (int i=0;i<sides;i++) {
            float height = rings[j].y - base.y;
            float taper = base.radius-rings[j].radius;
            float lit = .86f+.137f*sine[i]-.097f*cosine[i];
            lit += .18f*taper/sqrtf(taper*taper+height*height);
            Color ink = shade(base.dye,lit);
            if (rings[j].radius==0)
                tri(last[i],last[i+1],next[i],ink);
            else
                quad(last[i],last[i+1],next[i+1],next[i],ink);
        }
        appleMaterial(first,base.finish);
    }
}

void dfEarthenware(float x,float y,float z,float size,Color clay) {
    const DFLatheRing shape[] = {
        {0,.596,Honey,DFBrass},{.105,.644,clay,DFGlaze},
        {.374,.854,clay,DFGlaze},{.677,.976,Wax,DFGlaze},
        {.762,.99,clay,DFGlaze},{1.053,1,Honey,DFBrass},
        {1.112,.992,clay,DFGlaze},{1.331,.859,clay,DFGlaze},
        {1.649,.492,clay,DFGlaze},{1.809,.446,clay,DFGlaze},
        {2.176,.475,Honey,DFBrass},{2.28,.585,Honey,DFBrass},
        {2.416,.584,Wax,DFGlaze},{2.45,.428,Walnut,DFGlaze},
        {2.063,.392,Iron,DFGlaze},{2.047,0,0,0}
    };
    dfTurn(x,y,z,size,size>.2f ? 16 : 12,shape,COUNT(shape));
}

// The soil, leaves and flowers share one root and stay attached to the
// pot. Indoor leaves have a central fold and no outdoor wind weights.
typedef struct {
    V root;
    float ux,uz,size;
} Stem;

static Stem shoot(V root,float size,float angle) {
    return (Stem){root,sinf(angle)*size,cosf(angle)*size,size};
}

static V sprout(Stem stem,float reach,float across,float height) {
    return (V){stem.root.x+reach*stem.ux+across*stem.uz,stem.root.y+height*stem.size,
               stem.root.z+reach*stem.uz-across*stem.ux};
}

// Broad lower leaves hang over the rim. New growth opens from the
// middle and stands much taller. Run the vein to the curled tip.
static void foldLeaf(Stem s,float reach,float lift,float arch,float width,Color green) {
    static const float profile[]={0,.39f,.91f,1,.64f,0};
    V last=sprout(s,.037f,0,-.014f),a=last,b=last;
    for (int i=1;i<COUNT(profile);++i) {
        float t=i*.2f;
        float u=.037f+(reach-.037f)*t*(.57f+.43f*t);
        float y=lift*t+4*arch*t*(1-t);
        float r=width*profile[i], bend=s.ux*.032f*t*t;
        V mid=sprout(s,u,bend,y);
        V l=sprout(s,u,bend-r,y+r*(.16f-.65f*t));
        V h=sprout(s,u,bend+r,y+r*(.48f-.63f*t));
        float tint=.61f+.41f*t+.18f*profile[i];
        Color lo=shade(green,tint*.83f),hi=shade(green,tint*1.09f);
        if (i==1) {
            tri(last,l,mid,lo);
            tri(last,mid,h,hi);
        } else if (i==COUNT(profile)-1) {
            tri(a,mid,last,lo);
            tri(last,mid,b,hi);
        } else {
            quad(a,l,mid,last,lo);
            quad(last,mid,h,b,hi);
        }
        a=l;
        b=h;
        last=mid;
    }
}

// Bend the midrib first. Each pair of leaflets grows along that
// segment, so their tips keep turning over with the end of the frond.
static void frond(Stem s,float reach,float lift,Color green) {
    V a=sprout(s,.024f,-.009f,-.009f),b=sprout(s,.024f,.009f,-.009f);
    float last=.024f,low=-.009f;
    float arch=lift>.5f ? .74f : 1.013f;
    for (int k=1;k<=7;k++) {
        float t=k/7.f,r=.024f+(reach-.024f)*t*(.36f+.64f*t);
        float y=lift*t+arch*t*(1-t);
        float rib=.011f-.008f*t;
        V l=sprout(s,r,-rib,y),h=sprout(s,r,rib,y);
        Color ink=shade(green,.67f+.42f*t);
        quad(a,l,h,b,shade(ink,1.16f));
        if (k>1) for (int side=-1;side<=1;side+=2) {
            float span=(.104f+.01f*s.uz)*(1-.67f*t*t)*side;
            float fold=.023f*side*s.ux-.027f*t;
            float u=r-last,v=y-low;
            V start=sprout(s,last+.16f*u,0,low+.16f*v);
            V end=sprout(s,last+.75f*u,0,low+.75f*v);
            V back=sprout(s,last+.29f*u,span*.69f,low+.29f*v+fold);
            V tip=sprout(s,r+.23f*u,span, y+.23f*v+fold);
            V lip=sprout(s,r+.13f*u,span*.48f,y+.13f*v+fold*.44f+.005f);
            tri(start,back,end,shade(ink,.91f));
            tri(end,back,lip,ink);
            tri(lip,back,tip,shade(ink,1.19f));
        }
        a=l;
        b=h;
        last=r;
        low=y;
    }
    V tip=sprout(s,reach+.041f,0,lift-.068f);
    V left=sprout(s,reach+.025f,-.017f,lift-.021f);
    V right=sprout(s,reach+.025f,.017f,lift-.021f);
    quad(a,left,right,b,green);
    tri(left,tip,right,shade(green,1.14f));
}

// Tilt the blossom up and out from its stem. The petals share a
// recessed throat, then roll back slightly at their edges.
static V corolla(Stem s,float u,float v,float up) {
    return sprout(s,.74f*v+.673f*up,u,.74f*up-.673f*v);
}

static void bloom(Stem s,float reach,float lift,float radius,Color color) {
    V root=sprout(s,.04f,0,-.009f),knee=sprout(s,reach*.61f,.027f,lift*.63f);
    V tip=sprout(s,reach,0,lift);
    linkBeam(root,knee,s.size*.014f,s.size*.011f,5,0x427144);
    linkBeam(knee,tip,s.size*.011f,s.size*.009f,5,0x649344);
    s.root=tip;
    s.size*=radius;
    s.ux*=radius;
    s.uz*=radius;
    V center=corolla(s,0,0,.43f);
    for (int i=0;i<5;i++) {
        float a=(i+.24f)*(PI*2/5);
        float x=sinf(a),y=cosf(a);
        V l=corolla(s,.64f*x-.381f*y,.64f*y+.381f*x,.329f);
        V r=corolla(s,.64f*x+.381f*y,.64f*y-.381f*x,.329f);
        V lobe=corolla(s,.919f*x-.25f*y,.919f*y+.25f*x,.378f);
        V edge=corolla(s,.919f*x+.25f*y,.919f*y-.25f*x,.378f);
        V point=corolla(s,x,y,.352f);
        V fold=corolla(s,x*.59f,y*.59f,.227f);
        tri(tip,l,fold,shade(color,.91f));
        tri(tip,fold,r,color);
        tri(fold,l,lobe,shade(color,1.09f));
        quad(fold,lobe,point,edge,shade(color,1.22f));
        tri(fold,edge,r,shade(color,1.11f));
        V left=corolla(s,.21f*x-.153f*y,.21f*y+.153f*x,.121f);
        V right=corolla(s,.21f*x+.153f*y,.21f*y-.153f*x,.121f);
        tri(left,center,right,i<2 ? 0xe89231 : 0xffcf49);
    }
}

void dfHousePlant(float x,float z,float size,enum DFPlanting form,Color glaze) {
    bool flowers=form==DFPrimroses || form==DFViolets;
    bool fern=form==DFIndoorFern;
    Color band=shade(glaze,.53f);
    const DFLatheRing bowl[]={
        {0,.157f,band,DFGlaze},{.045f,.176f,glaze,DFGlaze},{.079f,.177f,Wax,DFGlaze},
        {.093f,.19f,glaze,DFGlaze},{.168f,.249f,glaze,DFGlaze},
        {.259f,.276f,glaze,DFGlaze},{.303f,.276f,Wax,DFGlaze},
        {.324f,.267f,band,DFGlaze},{.361f,.261f,glaze,DFGlaze},
        {.368f,.295f,glaze,DFGlaze},{.418f,.299f,Wax,DFGlaze},
        {.432f,.26f,band,DFGlaze},{.375f,.246f,0x442333,DFCarving},
        {.389f,.198f,0x654131,DFCarving},{.386f,.098f,0x402137,DFCarving},
        {.386f,0,0,0}
    };
    dfTurn(x,0,z,size,14,bowl,COUNT(bowl));
    // A ring of painted diamonds on the belly. Each lies on one face
    // of the wheel-thrown body, safely below the white slip line.
    int first=nv;
    V root={x,.386f*size,z};
    for (int i=0;i<14;i++) {
        Stem s=shoot((V){x,0,z},size,(i+.5f)*PI/7);
        V a=sprout(s,.258f,0,.202f),b=sprout(s,.273f,-.036f,.262f);
        V c=sprout(s,.273f,0,.294f),d=sprout(s,.273f,.036f,.262f);
        Color stroke=i%2 ? Wax : shade(glaze,1.27f);
        if (fern) {
            V tip=sprout(s,.257f,.049f,.202f);
            tri(b,c,tip,stroke);
            tri(c,d,tip,shade(stroke,.8f));
        } else {
            tri(a,b,d,shade(stroke,.83f));
            tri(d,b,c,stroke);
        }
    }
    appleMaterial(first,DFGlaze);
    first=nv;
    float angle=x*2.63f-z*1.3f+(float)form*1.13f;
    for (int i=0;i<(fern ? 8 : flowers ? 11 : 15);i++) {
        Stem s=shoot(root,size,angle+i*2.4f);
        float t=(i%5)*.25f;
        if (fern) {
            frond(s,i<5 ? .412f-.045f*t : .217f+.103f*t,
                  i<5 ? .263f+.259f*t : .61f+.344f*t,i%2 ? 0x4d8648 : 0x74af4a);
        } else {
            float reach=i<7 ? .444f-.082f*t : .142f+.114f*t;
            float lift=i<7 ? .104f+.22f*t : .456f+.263f*t;
            foldLeaf(s,reach,flowers ? lift*.614f : lift,.141f+t*.057f,
                     flowers ? .083f : .103f,i%3 ? 0x589353 : 0x8cb853);
        }
    }
    if (flowers) for (int i=0;i<5;++i) {
        Color petal=form==DFViolets ? (i%2 ? 0x979cef : 0xddacee) :
                             i==3 ? 0xffe9ae : i%2 ? 0xf898a9 : 0xd9576c;
        bloom(shoot(root,size,angle+2.4f*i),i==4 ? .084f : .268f+.061f*(i%2),
              i==4 ? .807f : .499f+.065f*((i*3)%4),.113f+.021f*(i%2),petal);
    }
    appleMaterial(first,DFCarving);
}

void dfCopperPot(void) {
    // Stay below the handle and inside the fire irons. The darker
    // surface inside the rolled copper rim belongs to the stew.
    const DFLatheRing shape[] = {
        {.644,.243,0x672721,DFBrass},{.683,.368,0x952c1c,DFBrass},
        {.791,.482,0xb53717,DFBrass},{.874,.512,0xd67829,DFBrass},
        {.931,.509,0xaa411c,DFBrass},{1.061,.486,0xad451e,DFBrass},
        {1.173,.439,0x813015,DFBrass},{1.217,.497,0xe79f28,DFBrass},
        {1.268,.474,0xfec46b,DFBrass},{1.266,.413,0x751e15,DFBrass},
        {1.219,.395,0x751b19,DFGlaze},{1.219,0,0,0}
    };
    dfTurn(0,0,2.741f,1,24,shape,COUNT(shape));
    int first = nv;
    for (int k=-3;k<=3;k++) {
        float a = k*.428f;
        V p = {.471f*sinf(a),1.095f,2.741f-.471f*cosf(a)};
        limb(p,(V){p.x*1.068f,p.y,2.741f+(p.z-2.741f)*1.068f},.025,.017,7,Honey);
    }
    appleMaterial(first,DFBrass);
    // A raised iron cradle, charred wood and glowing cracks beneath the pot.
    for (int i=-1;i<=1;i+=2) {
        float d = i*.987f;
        linkBeam((V){d,.253f,2.54f},(V){d,.653f,2.54f},.063,.049,8,Iron);
        taper(d,.637,2.54,.086,.064,.06,8,0x995b36);
        linkBeam((V){d*.812f,.416f,2.91f},(V){d*.136f,.359f,2.634f},.129,.102,10,0x4f2530);
    }
    for (int i=-6;i<=6;i++) {
        float a = i*.144f;
        taper(a,.266,2.52+.054*sinf(2.17f*i),.108,.052,.089+.019*cosf(2.18f*i),7,0x7e291e);
    }
}

void dfStool(float x,float z) {
    static const DFLatheRing seat[] = {
        {0,.19,0x683439,DFPost},{.055,.204,0xa55428,DFPost},
        {.103,.145,Walnut,DFPost},{.168,.119,0x8f442c,DFPost},
        {.357,.093,0xb06030,DFPost},{.414,.162,0xa75529,DFPost},
        {.455,.149,Walnut,DFPost},{.505,.235,0x713336,DFPost},
        {.523,.318,0x975024,DFBeam},{.56,.345,0xbc6733,DFBeam},
        {.613,.342,0xe79a49,DFBeam},{.632,.32,0xb5683a,DFFloor},
        {.632,0,0,0}
    };
    dfTurn(x,0,z,1,12,seat,COUNT(seat));
}

// The top and sides of a wrapped textile or board need different
// projections. Classify the actual triangle once during assembly.
void dfSurfaceFinish(int first,bool fabric) {
    for (int i=first;i<nv;i+=3) {
        Vertex *a = verts+i,*b = a+1,*c = a+2;
        float x = (b->y-a->y)*(c->z-a->z)-(b->z-a->z)*(c->y-a->y);
        float y = (b->z-a->z)*(c->x-a->x)-(b->x-a->x)*(c->z-a->z);
        float z = (b->x-a->x)*(c->y-a->y)-(b->y-a->y)*(c->x-a->x);
        bool flat = y*y>x*x+z*z;
        a->a = b->a = c->a = fabric ? (flat ? DFRug : DFTapestry) : (flat ? DFFloor : DFBeam);
    }
}

void dfPull(float x,float y,float z) {
    int first = nv;
    limb((V){x,y,z},(V){x,y,z-.022f},.061f,.056f,12,0xbc682c);
    linkBeam((V){x,y,z-.022f},(V){x,y,z-.075f},.021f,.032f,8,0x986031);
    limb((V){x,y,z-.071f},(V){x,y,z-.12f},.048f,.033f,10,Honey);
    appleMaterial(first,DFBrass);
}

void dfPress(float x) {
    int first = nv;
    for (int k=-1;k<=1;k+=2) {
        box3(x+k*.51f,.084f,3.917f,.479f,.779f,.031f,0xb95a2d);
        box3(x+k*.51f,.177f,3.88f,.391f,.597f,.02f,0x913f22);
    }
    appleMaterial(first,DFPost);
    for (int k=-1;k<=1;k+=2) dfPull(x+k*.196f,.567f,3.869f);
}

// The seam follows the pinched corners of a stuffed linen pillow.
void dfBolster(void) {
    enum { Across=16, Deep=8 };
    V row[2][Across+1];
    int start = nv;
    for (int layer=-1;layer<=1;layer+=2) {
        for (int j=0;j<=Deep;j++) {
            float v = 2.f*j/(float)Deep-1.f;
            V *line = row[j&1], *back = row[1-(j&1)];
            for (int i=0;i<=Across;i++) {
                float u = 2.f*i/(float)Across-1.f;
                float fill = sqrtf((1-u*u)*(1-v*v));
                float tuck = .093f*fill*(.93f+.07f*cosf(12.f*u));
                line[i] = (V){-3+.707f*u*(1-.042f*v*v),
                               .884f+layer*tuck+.045f*v+.013f*u*u,
                               3.138f+.309f*v*(1-.052f*u*u)};
                if (i && j)
                    quad(back[i-1],back[i],line[i],line[i-1],
                         shade(0xffdfb3,.899f+.125f*fill+.033f*cosf(17*u)));
            }
        }
    }
    dfSurfaceFinish(start,true);
    start = nv;
    for (int j=0;j<=Deep;j+=Deep) {
        float v = 2.f*j/(float)Deep-1.f;
        V prior = {0};
        for (int i=0;i<=Across;i++) {
            float u = 2.f*i/(float)Across-1.f;
            V p = {-3+.707f*u*(1-.042f*v*v),.884f+.045f*v+.013f*u*u,
                   3.138f+.309f*v*(1-.052f*u*u)};
            if (i) linkBeam(prior,p,.009,.009,5,0xd88f42);
            prior=p;
        }
    }
    appleMaterial(start,DFCloth);
}

void dfCoverlet(Color cloth,Color border) {
    // Fold the existing dyes over both sides, leaving the sewn diamonds
    // and earned blanket undisturbed on top.
    for (int j=-1;j<=1;j+=2) {
        V row[2][4];
        for (int i=0;i<=36;i++) {
            V *next = row[i&1], *last = row[1-(i&1)];
            float z = .51f+i*(2.22f/36.f), wave = cosf(14.f*z+1.7f*j);
            float end = .43f+.023f*wave;
            next[0] = (V){-3+j*.912f,.852f,z};
            next[1] = (V){-3+j*1.002f,.789f,z};
            next[2] = (V){-3+j*(1.014f+.018f*wave),end+.061f,z};
            next[3] = (V){-3+j*(1.019f+.014f*wave),end,z};
            if (!i) continue;
            for (int k=0;k<3;k++) {
                Color c = k==2 || fabsf(fabsf(z-1.63f)-.853f)<.094f ? border : cloth;
                quad(last[k],last[k+1],next[k+1],next[k],shade(c,.86f+.081f*wave));
            }
        }
    }
}

void dfKindling(float t) {
    // The hot core and the curled higher edge share a root on the grate.
    // Heights and drift are driven by presentation time at every refresh.
    int start = nv;
    for (int i=-6;i<=6;i++) {
        float a = 1.945f*i, x = i*.144f;
        float sway = .111f*sinf(4.82f*t+a);
        float z = 2.768f+.204f*cosf(3.931f*i);
        float height = .505f+.182f*sinf(8.71f*t+a)+.129f*sinf(5.73f*t-2*a);
        if (fabsf(x)<.45f) height *= .646f;
        V ring[2][6];
        for (int j=0;j<=4;j++) {
            float u = j*.25f;
            V p = {x+sway*u+.063f*u*sinf(a+6.11f*t+4.5f*u),.302f+height*u,
                   z+.071f*sinf(t*5.47f+a)*u};
            float radius = j ? .189f*(1-u)*(1+.159f*sinf(5.91f*t+j*a)) : .122f;
            V *next = ring[j&1], *last = ring[1-(j&1)];
            for (int k=0;k<6;k++)
                next[k] = (V){p.x+radius*sinf(k*PI/3),p.y,p.z+radius*cosf(k*PI/3)};
            if (!j) continue;
            const Color heat[] = {0xffe370,0xffca3d,0xff982b,0xff6423,0xec4921};
            for (int k=0;k<6;k++) {
                int n = (k+1)%6;
                int first = nv;
                tri(last[k],last[n],next[n],heat[j-1]);
                if (j<4) tri(next[n],next[k],last[k],heat[j]);
                for (int m=first; m<nv; ++m) {
                    Color ink = verts[m].y==p.y ? heat[j] : heat[j-1];
                    verts[m].g = ink>>8;
                    verts[m].b = ink;
                }
            }
        }
    }
    appleMaterial(start,0);
}


// The three gatherings at the rail fan out at the hem. The two rows at
// the tie form a narrow band and a second band weights the lower edge.
// Real folds interrupt the light from the glass behind them.
void dfDrapes(const Face *wall,float u,Color cloth) {
    static const float row[][4]={
        {1.48f,.596f,.597f,.081f},{1.543f,.607f,.581f,.079f},
        {1.948f,.784f,.367f,.052f},{2.16f,.922f,.227f,.028f},
        {2.247f,.92f,.233f,.028f},{2.73f,.749f,.408f,.069f},
        {3.18f,.644f,.522f,.084f},{3.579f,.607f,.56f,.079f}
    };
    V fold[2][13];
    for (int side=-1;side<=1;side+=2) {
        int start=nv;
        for (int j=0;j<COUNT(row);j++) {
            V *line=fold[j&1],*last=fold[1-(j&1)];
            for (int i=0;i<=12;i++) {
                float v=i/12.f, wave=cosf(6*PI*v);
                float at=u+side*(row[j][1]+v*row[j][2]);
                float y=row[j][0]+(j<2 ? .029f*wave : 0);
                line[i]=upon(wall,at,y,.202f+row[j][3]*wave);
                if (i && j) {
                    Color dye=j==4 ? Honey : j==1 ? blend(cloth,Honey,.42f) : cloth;
                    float lit=.916f+.173f*sinf((i-.5f)*PI*.5f);
                    quad(last[i-1],last[i],line[i],line[i-1],shade(dye,lit));
                }
            }
        }
        appleMaterial(start,DFTapestry);
        start=nv;
        V knot=upon(wall,u+side*.987f,2.196f,.259f);
        V tie=upon(wall,u+side*.945f,2.001f,.276f);
        linkBeam(knot,tie,.019f,.024f,5,Honey);
        taper(tie.x,tie.y-.142f,tie.z,.065f,.028f,.151f,7,0xf1c976);
        V cap=upon(wall,u+side*1.343f,3.621f,.21f);
        taper(cap.x,cap.y-.072f,cap.z,.053f,.087f,.076f,8,0xcd8c49);
        taper(cap.x,cap.y+.004f,cap.z,.087f,.031f,.088f,8,Honey);
        appleMaterial(start,DFMetalwork);
    }
    int start=nv;
    limb(upon(wall,u-1.344f,3.621f,.21f),upon(wall,u+1.344f,3.621f,.21f),
         .049f,.049f,8,0xdfa851);
    appleMaterial(start,DFMetalwork);
}

// Rounded square cross-sections with a rolled seam. The final ring
// leaves the original sitting height and the back's buttons exposed.
static void padded(const Stand *q,bool back,Color fabric) {
    static const float radii[]={.82f,.98f,1,.988f,.968f,.88f,.59f};
    static const float fill[]={-1.f,-.64f,-.06f,.06f,.56f,.84f,.955f};
    V rings[2][25];
    int begin=nv;
    for (int j=0;j<COUNT(radii);j++) {
        V *a=rings[j&1],*b=rings[1-(j&1)];
        float h=fill[j];
        for (int i=0;i<=24;i++) {
            float angle=(i%24)*(2*PI/24),x=cosf(angle),y=sinf(angle);
            float r=radii[j]/powf(x*x*x*x*x*x+y*y*y*y*y*y,1.f/6);
            x*=r;
            y*=r;
            a[i]=back ? in(q,.463f*x,.759f+.489f*y,-.4f+.124f*h)
                      : in(q,.361f*x,.42f+.092f*h,.04f+.376f*y);
            if (i && j) {
                Color dye=j==3 ? blend(fabric,Wax,.31f) :
                    shade(fabric,back ? .902f+.124f*y+.118f*h : 1.02f+.164f*h);
                quad(b[i-1],b[i],a[i],a[i-1],dye);
            }
        }
        if (!j || j+1==COUNT(radii)) {
            float d=j ? 1 : -1;
            V middle=back ? in(q,0,.759f,-.4f+.124f*d) : in(q,0,.42f+.092f*d,.04f);
            for (int i=0;i<24;i++) tri(middle,a[i],a[i+1],shade(fabric,back ? 1.02f : 1.182f));
        }
    }
    dfSurfaceFinish(begin,true);
}

void dfSeatPads(float x,float z,float turn,Color fabric) {
    Stand q={{x,0,z},sinf(turn),cosf(turn),1,1};
    padded(&q,false,fabric);
    padded(&q,true,fabric);
}

// The lamps are in the moving stream. Moving onto the high shoulder
// sometimes puts a shade between the viewer and the traveler. Withdraw
// the cord, globe and shade together. Leave the light in the room.
void dfPendant(float x,Color c) {
    float dx=x-eye.x,dz=-.4f-eye.z,dy=fmaxf(0,3.177f-eye.y);
    float d=sqrtf(dx*dx+dy*dy+dz*dz);
    float u=clamp((d-1.48f)/.99f,0,1);
    int level=(int)(16*u*u*(3-2*u)+.5f);
    if (!level) return;
    DFSight group=dfSightGroup();
    group.level=level;
    limb((V){x,5,-.4f},(V){x,3.564f,-.4f},.015f,.015f,5,Iron);
    DFLatheRing shade[]={
        {0,.206,0xffd676,DFBrass},{.014,.331,0x773b27,DFBrass},
        {.047,.323,c,DFCloth},{.086,.268,c,DFCloth},
        {.249,.147,0xffcc62,DFBrass},{.258,.154,0x643637,DFBrass},
        {.287,.105,0xd49446,DFBrass},{.324,.032,Iron,DFMetalwork},{.361,.022,0,0}
    };
    dfTurn(x,3.272f,-.4f,1,12,shade,COUNT(shade));
    int first=nv;
    static const DFLatheRing globe[]={
        {0,0,0xffefbd,0},{.043,.107,0xffe299,0},{.112,.168,0xffc35b,0},{.169,.151,0,0}
    };
    dfTurn(x,3.168f,-.4f,1,10,globe,COUNT(globe));
    aglow(first);
    dfSightEnd(group);
}
