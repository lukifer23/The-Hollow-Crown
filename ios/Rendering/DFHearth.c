#include "DFHearth.h"
#include <assert.h>

enum { Honey=0xffbf54, Wax=0xffedbd, Walnut=0x703242, Iron=0x392432 };

// A turned section belongs to the lower ring. Follow the profile back
// down inside the lip, so even a view from above sees the hollow neck.
typedef struct {
    float y, radius;
    Color dye;
    unsigned char finish;
} Section;

static void turn(float x,float y,float z,float size,int sides,const Section *rings,int count) {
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
        Section base = rings[j-1];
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
    const Section shape[] = {
        {0,.596,Honey,DFBrass},{.105,.644,clay,DFGlaze},
        {.374,.854,clay,DFGlaze},{.677,.976,Wax,DFGlaze},
        {.762,.99,clay,DFGlaze},{1.053,1,Honey,DFBrass},
        {1.112,.992,clay,DFGlaze},{1.331,.859,clay,DFGlaze},
        {1.649,.492,clay,DFGlaze},{1.809,.446,clay,DFGlaze},
        {2.176,.475,Honey,DFBrass},{2.28,.585,Honey,DFBrass},
        {2.416,.584,Wax,DFGlaze},{2.45,.428,Walnut,DFGlaze},
        {2.063,.392,Iron,DFGlaze},{2.047,0,0,0}
    };
    turn(x,y,z,size,size>.2f ? 16 : 12,shape,COUNT(shape));
}

void dfCopperPot(void) {
    // Stay below the handle and inside the fire irons. The darker
    // surface inside the rolled copper rim belongs to the stew.
    const Section shape[] = {
        {.644,.243,0x672721,DFBrass},{.683,.368,0x952c1c,DFBrass},
        {.791,.482,0xb53717,DFBrass},{.874,.512,0xd67829,DFBrass},
        {.931,.509,0xaa411c,DFBrass},{1.061,.486,0xad451e,DFBrass},
        {1.173,.439,0x813015,DFBrass},{1.217,.497,0xe79f28,DFBrass},
        {1.268,.474,0xfec46b,DFBrass},{1.266,.413,0x751e15,DFBrass},
        {1.219,.395,0x751b19,DFGlaze},{1.219,0,0,0}
    };
    turn(0,0,2.741f,1,24,shape,COUNT(shape));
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
    static const Section seat[] = {
        {0,.19,0x683439,DFPost},{.055,.204,0xa55428,DFPost},
        {.103,.145,Walnut,DFPost},{.168,.119,0x8f442c,DFPost},
        {.357,.093,0xb06030,DFPost},{.414,.162,0xa75529,DFPost},
        {.455,.149,Walnut,DFPost},{.505,.235,0x713336,DFPost},
        {.523,.318,0x975024,DFBeam},{.56,.345,0xbc6733,DFBeam},
        {.613,.342,0xe79a49,DFBeam},{.632,.32,0xb5683a,DFFloor},
        {.632,0,0,0}
    };
    turn(x,0,z,1,12,seat,COUNT(seat));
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
            float v = 2.f*j/Deep-1.f;
            V *line = row[j&1], *back = row[1-(j&1)];
            for (int i=0;i<=Across;i++) {
                float u = 2.f*i/Across-1.f;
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
        float v = 2.f*j/Deep-1.f;
        V prior = {0};
        for (int i=0;i<=Across;i++) {
            float u = 2.f*i/Across-1.f;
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
