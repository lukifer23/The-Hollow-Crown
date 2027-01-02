#include "DFSweetShop.h"
#include "DFHearth.h"
#include "thicket.h"
#include <assert.h>

enum { Honey=0xffbf54, Wax=0xffedbd, Walnut=0x703242, Iron=0x392432 };

// Dilly's best jars have a foot and shoulder, then a fitted brass
// stopper. Follow both front facets of the glass with the paper label.
static void sweetJar(V base,float radius,float height,Color glaze,int style) {
    float neck=radius*(style==0 ? .94f : style==1 ? .68f : .51f);
    float shoulder=height*(style==0 ? .76f : style==1 ? .64f : .56f);
    const DFLatheRing profile[]={
        {0,.75f*radius,shade(glaze,.72f),DFGlaze},
        {.121f*height,radius,glaze,DFGlaze},
        {shoulder,radius,glaze,DFGlaze},
        {.81f*height,neck,Iron,DFGlaze},
        {.878f*height,neck+.012f,Honey,DFBrass},
        {.956f*height,neck,Wax,DFBrass},
        {height,0,0,0},
    };
    int sides=style==2 ? 6:8;
    dfTurn(base.x,base.y,base.z,1,sides,profile,COUNT(profile));

    float off=.55f*radius;
    float y=base.y+.5f*(.121f*height+shoulder);
    float h=.28f*(shoulder-.121f*height);
    float z=base.z-radius-.004f;
    // Match the slope from the front vertex to its neighbor. The
    // seam of the seal follows the same vertical crease as the tag.
    float slope=sides==6 ? .57735027f : .41421356f;
    int first=nv;
    for (int side=-1;side<=1;side+=2) {
        float x=base.x+side*off,d=z+slope*off;
        quad((V){base.x,y-h,z},(V){x,y-.73f*h,d},(V){x,y+.73f*h,d},(V){base.x,y+h,z},
             side<0 ? 0xffefd3 : 0xfff8e3);
    }
    appleMaterial(first,DFCloth);
    float w=(style==2 ? .232f:.156f)*radius;
    Color seal=style==0 ? 0xb23047 : style==1 ? 0x784052 : 0x496966;
    quad((V){base.x,y-.52f*h,z-.003f},(V){base.x+w,y,z+slope*w-.003f},
         (V){base.x,y+.52f*h,z-.003f},(V){base.x-w,y,z+slope*w-.003f},seal);
}

V dfSweetJarPlace(int index) {
    return (V){-5.54f,.67f,1.38f+.86f*(index-2)};
}

float dfSweetJarHeight(int index) {
    return (const float[]){.71f,.91f,.774f,.82f,.66f}[index];
}

static void fancyJar(int i,Color color) {
    V m=dfSweetJarPlace(i);
    if (i!=2) {
        float h=dfSweetJarHeight(i);
        const DFLatheRing jar[]={
            {0,.245f,Honey,DFBrass},{.047f,.287f,color,DFGlaze},
            {.116f,.317f,color,DFGlaze},{.55f*h,.328f,Wax,DFGlaze},
            {.59f*h,.328f,color,DFGlaze},{.72f*h,.315f,color,DFGlaze},
            {.821f*h,.238f,Iron,DFGlaze},{.843f*h,.238f,Honey,DFBrass},
            {.869f*h,.265f,Wax,DFBrass},{.92f*h,.24f,Honey,DFBrass},
            {h,.067f,Walnut,DFPost},{h+.053f,.049f,Honey,DFBrass},{h+.071f,0,0,0}
        };
        dfTurn(m.x,m.y,m.z,1,10,jar,COUNT(jar));
        return;
    }
    // Leave the striped humbug jar open. A soft bed inside the broad
    // mouth is still visible once the rather unusual sweet goes home.
    const DFLatheRing jar[]={
        {0,.251f,Honey,DFBrass},{.046f,.309f,Wax,DFGlaze},
        {.136f,.332f,Iron,DFGlaze},{.226f,.344f,0xfff8f2,DFGlaze},
        {.32f,.345f,Iron,DFGlaze},{.418f,.345f,0xfff8f2,DFGlaze},
        {.514f,.344f,Iron,DFGlaze},{.607f,.339f,0xfff8f2,DFGlaze},
        {.686f,.294f,Walnut,DFBrass},{.71f,.294f,Honey,DFBrass},
        {.735f,.323f,Wax,DFBrass},{.774f,.308f,Honey,DFBrass},
        {.769f,.257f,Iron,DFGlaze},{.681f,.25f,0x9c3546,DFCloth},
        {.68f,0,0,0}
    };
    dfTurn(m.x,m.y,m.z,1,16,jar,COUNT(jar));
}

static void sweetShelf(const Face *wall,float u,float height,float half,float depth) {
    int first=nv;
    slab(wall,u,height-.081f,depth*.5f,half,.081f,depth*.5f,0x854737);
    for (int k=-1;k<=1;k+=2) {
        float end=u+(half-.145f)*k;
        slab(wall,end,height-.357f,.086f,.058f,.28f,.083f,Walnut);
        linkBeam(upon(wall,end,height-.323f,.14f),upon(wall,end,height-.095f,depth*.81f),
                 .049f,.066f,6,0xad6347);
    }
    appleMaterial(first,DFPost);
    first=nv;
    facing(wall,u,height-.046f,depth+.003f,half-.005f,.018f,Honey);
    appleMaterial(first,DFBrass);
}

void dfSweetShelves(const Face *north,const Face *west,const Color *sugar,int colors) {
    assert(colors>=5);
    // Clusters of preserves, narrow cordial bottles and low pots.
    // Leave room for the projecting caps above each shoulder.
    static const struct { float r,h; int shape; } stock[]={
        {.183f,.41f,0},{.143f,.613f,2},{.202f,.50f,1},{.147f,.48f,2},
        {.204f,.352f,0},{.172f,.636f,1},{.134f,.674f,2},{.196f,.583f,0},
    };
    static const unsigned char shelf[][17]={
        {1,1,2,4,4,0,5,3,2,3,6,6,4,2,0,7,1},
        {4,2,5,1,6,3,0,0,7,2,4,3,5,1,7,0,4},
        {6,7,3,4,4,7,1,5,6,5,1,7,4,0,3,7,6},
    };
    for (int row=0;row<3;++row) {
        float y=1.55f+.85f*row;
        sweetShelf(north,0,y,5,.502f);
        for (int i=0;i<17;++i) {
            int type=shelf[row][i];
            float u=.583f*(i-8)+.014f*(type-3);
            V m=upon(north,u,y,.267f);
            sweetJar(m,stock[type].r,stock[type].h,sugar[(i+row*2)%colors],stock[type].shape);
        }
    }
    sweetShelf(west,dfSweetJarPlace(2).z,.67f,2.144f,.874f);
    for (int i=0;i<5;++i) fancyJar(i,sugar[i]);
}

// A spun sugar mouse. Leave the tail on the cushion and point its
// little raisin nose toward the customer.
void dfSugarMouse(void) {
    static const DFLatheRing cushion[]={
        {0,.215f,0x8a253f,DFCloth},{.042f,.279f,0xd64262,DFCloth},
        {.058f,.289f,Honey,DFBrass},{.078f,.29f,0xed486c,DFCloth},
        {.115f,.235f,0xcf3859,DFCloth},{.118f,0,0,0}
    };
    const float x=-2.744f,z=1.875f;
    dfTurn(x,1.04f,z,1,16,cushion,COUNT(cushion));
    int first=nv;
    Color icing=0xffe4d7,rose=0xf294a5;
    // Sweep uninterrupted rings from the hindquarters to the nose.
    // All heights refer to the cushion. The low belly meets its top.
    static const struct { float z,x,y,width,up; } form[]={
        {.179f,0,1.246f,0,0},{.163f,0,1.254f,.064f,.068f},
        {.127f,0,1.262f,.098f,.099f},{.073f,0,1.271f,.119f,.117f},
        {.011f,.008f,1.275f,.114f,.121f},{-.037f,.018f,1.294f,.096f,.107f},
        {-.084f,.029f,1.311f,.1f,.106f},{-.127f,.04f,1.307f,.089f,.086f},
        {-.165f,.048f,1.291f,.068f,.062f},{-.208f,.055f,1.278f,.041f,.036f},
        {-.234f,.059f,1.273f,.017f,.015f},{-.239f,.06f,1.273f,0,0}
    };
    enum { Sides=12 };
    V ring[2][Sides];
    for (int j=0;j<COUNT(form);++j) {
        V *r=ring[j&1],*p=ring[1-(j&1)];
        for (int i=0;i<Sides;++i) {
            float a=2*PI*i/(float)Sides;
            r[i]=(V){x+form[j].x+form[j].width*sinf(a),
                     form[j].y+form[j].up*cosf(a),z+form[j].z};
        }
        if (!j) continue;
        for (int i=0;i<Sides;++i) {
            int k=(i+1)%Sides;
            Color c=shade(icing,.94f+.073f*cosf((i+.5f)*2*PI/(float)Sides));
            if (j==1) tri(p[i],r[k],r[i],c);
            else if (j+1==COUNT(form)) tri(p[i],p[k],r[i],c);
            else quad(p[i],p[k],r[k],r[i],c);
        }
    }
    for (int k=-1;k<=1;k+=2) {
        V ear={x+.024f+.081f*k,1.4f,z-.078f+.012f*k};
        V inner={ear.x+.003f,ear.y,ear.z-.021f};
        // Build away from the rim on both sides. A pale rolled edge
        // hides the join and closes the back when seen from the till.
        limb(ear,(V){ear.x,ear.y,ear.z+.021f},.064f,.047f,12,icing);
        linkBeam(ear,inner,.064f,.053f,12,icing);
        limb(inner,(V){inner.x,inner.y,inner.z-.005f},.053f,.04f,12,rose);
        const DFLatheRing raisin[]={
            {0,.007f,Walnut,DFGlaze},{.012f,.014f,Iron,DFGlaze},
            {.021f,.012f,Iron,DFGlaze},{.027f,0,0,0}
        };
        dfTurn(x+.045f+.051f*k,1.319f,z-.161f+.008f*k,1,7,raisin,COUNT(raisin));
        const DFLatheRing paw[]={
            {0,.022f,rose,DFGlaze},{.011f,.029f,icing,DFGlaze},{.048f,.031f,icing,DFGlaze},
            {.077f,.023f,icing,DFGlaze},{.094f,0,0,0}
        };
        dfTurn(x+.016f+.064f*k,1.155f,z-.074f,1,8,paw,COUNT(paw));
    }
    limb((V){x+.058f,1.275f,z-.226f},(V){x+.06f,1.273f,z-.248f},.021f,.011f,8,0xc13a58);

    // A single tapered sugar thread, supported on the cushion.
    enum { Arc=15 };
    for (int j=0;j<=Arc;++j) {
        float a=-.76f+j*.221f,radius=.014f-.00057f*j;
        float vx=sinf(a),vz=cosf(a);
        V mid={x-.083f-.128f*vx,1.155f+radius,z+.122f*vz+.054f};
        if (j<4) mid.y+=.004f*(4-j)*(4-j);
        V *r=ring[j&1],*p=ring[1-(j&1)];
        for (int i=0;i<5;i++) {
            float w=i*2*PI/5;
            r[i]=(V){mid.x-radius*vx*cosf(w),mid.y+radius*sinf(w),
                     mid.z+radius*vz*cosf(w)};
        }
        if (j) for (int i=0;i<5;i++)
            quad(p[i],p[(i+1)%5],r[(i+1)%5],r[i],rose);
        if (j==Arc) for (int i=1;i<4;++i) tri(r[0],r[i],r[i+1],rose);
    }
    appleMaterial(first,DFGlaze);
}

// Each tray has two flavors. The old stacks of three capped cones
// spent more triangles on hidden joints than on the tops of the drops.
void dfSweetsByWeight(V place,int kind,Color a,Color b) {
    int first=nv;
    for (int s=-1;s<=1;s+=2) {
        float z=place.z+s*.365f,x=place.x+s*.233f;
        box3(place.x,place.y,z,.249f,.036f,.016f,0xdba36d);
        box3(x,place.y,place.z,.016f,.036f,.35f,0xffd38b);
    }
    appleMaterial(first,DFPost);
    for (int i=0;i<7;++i) {
        float x=place.x+.133f*(i%3-1),z=place.z-.254f+.084f*i;
        Color c=i%2 ? b : a;
        int shape=kind%3;
        float r=(i%3==1 ? .072f:.068f),h=shape==0 ? .146f : shape==1 ? .104f:.127f;
        const DFLatheRing sweet[]={
            {0,shape==1 ? .045f:r,c,DFGlaze},
            {.34f*h,r,shape==2 ? Wax:c,DFGlaze},
            {.701f*h,r*(shape==0 ? .71f:.97f),c,DFGlaze},
            {h,0,0,0}
        };
        dfTurn(x,place.y,z,1,shape==0 ? 6:7,sweet,COUNT(sweet));
    }
}

// A scoop of boiled sweets between two peppermints. The drawing is
// shallow relief on the sign so it also reads from the shop doorway.
void dfMixSign(const Face *wall) {
    const float u=-2.74f,y=1.47f;
    int first=nv;
    slab(wall,u,y-.207f,.071f,1.21f,.414f,.069f,Walnut);
    facing(wall,u,y-.181f,.146f,1.179f,.362f,0xbd394e);
    appleMaterial(first,DFPost);
    for (int k=-1;k<=1;k+=2) {
        float end=u+1.11f*k,wrap=u+.655f*k;
        first=nv;
        limb(upon(wall,end,y,.145f),upon(wall,end,y,.165f),.032f,.022f,7,Honey);
        facing(wall,u,y+.151f*k-.008f,.151f,1.15f,.016f,Honey);
        appleMaterial(first,DFBrass);
        facing(wall,wrap,y-.011f,.154f,.156f,.022f,Wax);
        for (int n=-1;n<=1;n+=2) {
            tri(upon(wall,wrap+n*.133f,y,.156f),upon(wall,wrap+n*.247f,y+.083f,.156f),
                upon(wall,wrap+n*.247f,y-.086f,.156f),Wax);
        }
        for (int j=0;j<10;j++) {
            float a=j*PI/5,b=a+PI/5;
            tri(upon(wall,wrap,y,.16f),upon(wall,wrap+.132f*cosf(a),y+.102f*sinf(a),.16f),
                upon(wall,wrap+.132f*cosf(b),y+.102f*sinf(b),.16f),j%2 ? Wax:0x63c3ac);
        }
    }
    for (int i=-1;i<=1;i++) {
        Color color=i<0 ? 0xfbb857 : i ? 0x78d8b6 : 0xb5b0fd;
        float height=y+(i ? .047f:.099f);
        limb(upon(wall,u+.093f*i,height,.149f),upon(wall,u+.093f*i,height,.172f),.064f,.056f,8,color);
    }
    quad(upon(wall,u-.16f,y+.031f,.177f),upon(wall,u+.16f,y+.031f,.177f),
         upon(wall,u+.102f,y-.126f,.177f),upon(wall,u-.102f,y-.126f,.177f),Wax);
    facing(wall,u,y+.012f,.182f,.19f,.04f,Honey);
}

void dfGingerTrim(float z,float eaves,int kind,Color gum) {
    int first=nv;
    for (int k=-1;k<=1;k+=2) {
        // Set the piping into the roof edge.
        limb((V){5.2f,eaves+.34f,z},(V){5.2f,eaves-.03f,z+.36f*k},.031f,.024f,8,Wax);
        for (int j=0;j<3;j++) {
            float p=j*.111f+.059f,y=eaves+.325f-p*1.02778f;
            limb((V){5.192f,y,z+k*p},(V){5.165f,y,z+k*p},.025f,.019f,6,j==1 ? gum:0xdd5256);
        }
        float w=z+.15f*k;
        box3(5.237f,eaves-.135f,w,.013f,.144f,.072f,Wax);
        box3(5.22f,eaves-.122f,w,.013f,.113f,.055f,0xc77124);
        box3(5.2f,eaves-.133f,w,.008f,.137f,.007f,Wax);
        box3(5.2f,eaves-.072f,w,.008f,.011f,.061f,Wax);
        linkBeam((V){5.248f,.686f,z+.064f*k},(V){5.248f,.867f,z+.064f*k},.014f,.014f,6,Wax);
    }
    limb((V){5.248f,.867f,z-.064f},(V){5.248f,.867f,z+.064f},.014f,.014f,6,Wax);
    limb((V){5.237f,.78f,z+.034f},(V){5.219f,.78f,z+.034f},.013f,.01f,7,0xffc744);
    limb((V){5.24f,eaves+.113f,z},(V){5.209f,eaves+.113f,z},.064f,.055f,10,Wax);
    limb((V){5.21f,eaves+.113f,z},(V){5.197f,eaves+.113f,z},.043f,.042f,10,gum);
    appleMaterial(first,DFGlaze);
    float flue=z+.14f*(kind==1 ? -1:1);
    box3(5.659f,eaves+.129f,flue,.061f,.322f,.053f,0x993834);
    box3(5.659f,eaves+.405f,flue,.073f,.051f,.065f,Wax);
}
