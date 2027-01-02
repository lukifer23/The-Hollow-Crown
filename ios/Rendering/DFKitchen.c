#include "DFKitchen.h"
#include "DFHearth.h"

const V dfLadleBase={DF_STEW_X,1.06f,DF_STEW_Z};
const V dfLadleTip={3.986f,1.456f,-3.532f};
const V dfBreadArc={5.45f,1.352f,-1.8f};
const V dfCrumbPlace={5.36f,1.147f,-1.815f};

enum {
    Copper=0xbb5837, Butter=0xffe1a1, Crust=0xd07432, Malt=0x8e3920,
    Cream=0xfff1c1, Nut=0x643334, Ink=0x342332, Spruce=0x266066, Gold=0xffbc4c
};

// The little round rolls on the board have a toasted edge and a
// cross opened up by the oven. The half inside has been nibbled.
static void bun(float x,float y,float z,float r,int seeds) {
    const DFLatheRing roll[]={
        {0,.73f,Malt,255},{.19f,.954f,Crust,255},{.483f,1,0xe48c43,255},
        {.728f,.799f,0xf8ad5a,255},{.919f,.429f,0xffc777,255},{.984f,0,0,0}
    };
    dfTurn(x,y,z,r,11,roll,COUNT(roll));
    for (int s=-1;s<=1;s+=2) {
        float t=seeds%2 ? .25f : -.48f;
        V a={x,y+r*.99f,z};
        for (int k=1;k<=3;k++) {
            float u=.217f*k*s;
            V b={x+u*r,y+r*(1-.354f*u*u),z+u*t*r};
            V c={x+u*t*r,y+r*(1-.354f*u*u),z-u*r};
            V d={x+(a.z-z),a.y,z-(a.x-x)};
            float end=k==3 ? .008f : .081f;
            limb(a,b,r*.087f,r*end,4,Cream);
            limb(d,c,r*.08f,r*end,4,Butter);
            a=b;
        }
    }
}

static void pantry(void) {
    int first=nv;
    box3(5.47f,0,-1.4f,.474f,.9f,1.59f,0x632935);
    box3(5.456f,.041f,-1.4f,.502f,.098f,1.61f,0x873531);
    for (int i=0;i<4;i++) {
        float z=-2.594f+i*.796f;
        box3(4.98f,.169f,z,.034f,.676f,.382f,i==2 ? 0xb24e3b : 0xad4439);
        box3(4.94f,.246f,z,.011f,.515f,.292f,0x87332c);
        box3(4.927f,.27f,z,.009f,.476f,.269f,0xba5136);
    }
    appleMaterial(first,DFPost);
    first=nv;
    box3(5.45f,.857f,-1.4f,.515f,.05f,1.625f,0x722d24);
    box3(5.45f,.897f,-1.4f,.56f,.063f,1.66f,0xe0a161);
    box3(4.893f,.91f,-1.4f,.014f,.019f,1.66f,0xb66836);
    appleMaterial(first,DFBeam);
    first=nv;
    for (int i=0;i<4;i++) {
        float z=-2.594f+i*.796f;
        limb((V){4.93f,.64f,z},(V){4.865f,.64f,z},.023f,.043f,7,Gold);
        limb((V){4.865f,.64f,z},(V){4.846f,.64f,z},.043f,.032f,7,Butter);
    }
    appleMaterial(first,DFBrass);
}

// Talla has pushed the slats around the bend. Leave room in front
// for two ears, with the lip low enough to see the missing crust.
static V rollTop(float angle,float side,float r) {
    return (V){dfBreadArc.x+r*cosf(angle),dfBreadArc.y+r*sinf(angle),dfBreadArc.z+side};
}

static void cover(void) {
    int first=nv;
    for (int i=0;i<8;i++) {
        float a=i*.202f,b=a+.198f;
        V l=rollTop(a,-.46f,.348f),r=rollTop(a,.46f,.348f);
        V u=rollTop(b,-.46f,.348f),v=rollTop(b,.46f,.348f);
        quad(l,r,v,u,i%2 ? 0xba6531 : 0xcf773e);
        quad(u,v,rollTop(b,.46f,.329f),rollTop(b,-.46f,.329f),Nut);
        quad(rollTop(a,-.46f,.329f),rollTop(a,.46f,.329f),
             rollTop(b,.46f,.329f),rollTop(b,-.46f,.329f),0x6f3c2c);
    }
    box3(5.426f,1.662f,-1.8f,.026f,.049f,.461f,0xad4928);
    appleMaterial(first,DFBeam);
    for (int s=-1;s<=1;s+=2) {
        float z=.472f*s;
        first=nv;
        box3(5.45f,1.02f,-1.8f+z,.347f,.332f,.023f,Spruce);
        for (int i=0;i<12;i++) {
            float a=i*PI/12,b=(i+1)*PI/12;
            V inner=rollTop(a,z-.023f*s,.347f),outer=rollTop(a,z+.023f*s,.347f);
            V inner1=rollTop(b,z-.023f*s,.347f),outer1=rollTop(b,z+.023f*s,.347f);
            quad(inner,outer,outer1,inner1,0x44877c);
            tri(rollTop(0,z+.023f*s,0),outer,outer1,Spruce);
            tri(rollTop(0,z-.023f*s,0),inner,inner1,0x17494a);
            quad(rollTop(a,z+.025f*s,.281f),rollTop(b,z+.025f*s,.281f),
                 rollTop(b,z+.025f*s,.308f),rollTop(a,z+.025f*s,.308f),Butter);
        }
        appleMaterial(first,DFPost);
    }
    first=nv;
    for (int s=-1;s<=1;s+=2)
        box3(5.39f,1.675f,-1.8f+s*.12f,.026f,.032f,.014f,Gold);
    limb((V){5.36f,1.691f,-1.947f},(V){5.36f,1.691f,-1.653f},.021f,.021f,7,Gold);
    appleMaterial(first,DFBrass);
}

// A second little loaf is torn open on the side nearest the kitten.
// The pale middle follows the ragged edge, including two small bites.
static void tornLoaf(void) {
    static const Point crust[]={
        {-.121f,.014f},{-.105f,.007f},{-.063f,.041f},{-.028f,.019f},
        {.002f,.065f},{.039f,.036f},{.05f,.026f},{.084f,.017f},
        {.114f,.005f},{.122f,-.05f},{.092f,-.102f},{.045f,-.125f},
        {-.041f,-.122f},{-.104f,-.1f},{-.129f,-.051f}
    };
    V cap={5.302f,1.311f,-2.182f};
    V base[COUNT(crust)],top[COUNT(crust)];
    for (int i=0;i<COUNT(crust);i++) {
        Point p=crust[i];
        base[i]=(V){cap.x+p.x,1.147f,-2.09f+p.z};
        float h=i<9 ? 1.263f-.34f*fabsf(p.x)-.37f*p.z : 1.239f;
        top[i]=(V){cap.x+.95f*p.x,h,base[i].z-(i<9 ? .038f : -.003f)};
    }
    for (int i=0;i<COUNT(crust);i++) {
        int j=(i+1)%COUNT(crust);
        quad(base[i],base[j],top[j],top[i],i<8 ? (i%2 ? Cream : Butter) : Crust);
        tri(top[i],top[j],cap,i%4 ? 0xe79a49 : 0xd47b3b);
    }
}

void dfBreadBin(void) {
    pantry();
    int first=nv;
    box3(5.45f,.96f,-1.8f,.373f,.06f,.522f,0x71342b);
    box3(5.45f,1.019f,-1.8f,.346f,.121f,.459f,0xad5232);
    box3(5.777f,1.14f,-1.8f,.019f,.221f,.46f,Nut);
    box3(5.107f,1.016f,-1.8f,.027f,.185f,.49f,Spruce);
    box3(5.099f,1.195f,-1.8f,.037f,.023f,.51f,Butter);
    box3(5.077f,1.035f,-1.8f,.009f,.021f,.491f,Gold);
    appleMaterial(first,DFBeam);
    cover();
    first=nv;
    box3(5.408f,1.14f,-1.8f,.268f,.006f,.445f,0xf6ce8e);
    for (int i=0;i<7;i++)
        box3(5.407f,1.146f,-2.204f+.136f*i,.265f,.001f,.009f,0xc04832);
    appleMaterial(first,DFCloth);
    tornLoaf();
    bun(5.334f,1.147f,-1.469f,.112f,1);
    first=nv;
    box3(5.39f,.96f,-.523f,.307f,.046f,.56f,0xac572d);
    box3(5.39f,1.f,-.523f,.295f,.012f,.544f,0xf3af65);
    appleMaterial(first,DFBeam);
    bun(5.384f,1.012f,-.877f,.166f,2);
    bun(5.505f,1.012f,-.517f,.172f,3);
    bun(5.285f,1.012f,-.272f,.14f,4);
    // The crumbs make a trail from the board to the lip.
    static const Point trail[]={
        {5.177f,-.577f},{5.207f,-.615f},{5.02f,-.751f},
        {5.064f,-.977f},{5.094f,-1.123f},{5.021f,-1.22f},
        {5.05f,-1.288f},{5.027f,-1.485f},{5.082f,-1.569f},
        {5.086f,-1.694f},{5.11f,-1.826f},{5.223f,-1.722f}
    };
    for (int i=0;i<COUNT(trail);i++) {
        float r=.01f+.005f*(i%3);
        float y=i<2 ? 1.012f : i<8 ? .96f : i<11 ? 1.218f : 1.147f;
        taper(trail[i].x,y,trail[i].z,r,r*.48f,r*.98f,5,i%2 ? Butter : Crust);
    }
}

// Talla serves three different portions. All the bowls have the same
// ivory lining and a stripe just below the rolled rim.
static void place(float x,float y,float z,float r,Color glaze) {
    const DFLatheRing dish[]={
        {0,.46f,0xa46342,DFGlaze},{.094f,.51f,glaze,DFGlaze},
        {.192f,.74f,glaze,DFGlaze},{.395f,.926f,Butter,DFGlaze},
        {.455f,.962f,glaze,DFGlaze},{.592f,1,glaze,DFGlaze},
        {.62f,.962f,Cream,DFGlaze},{.539f,.912f,Cream,DFGlaze},
        {.287f,.685f,0xf3c997,DFGlaze},{.19f,.408f,Cream,DFGlaze},
        {.19f,0,0,0}
    };
    dfTurn(x,y,z,r,13,dish,COUNT(dish));
    int first=nv;
    x+=r+.069f;
    limb((V){x,y+.009f,z-.107f},(V){x,y+.011f,z+.061f},.014f,.008f,6,Gold);
    V center={x,y+.001f,z+.092f},a={x,y+.018f,z+.14f};
    for (int i=1;i<=8;i++) {
        float t=i*PI*.25f;
        V b={x+.03f*sinf(t),a.y,center.z+.048f*cosf(t)};
        tri(center,a,b,i<5 ? Gold : Butter);
        a=b;
    }
    appleMaterial(first,DFBrass);
}

static void kettle(void) {
    const DFLatheRing iron[]={
        {0,.193f,Ink,DFMetalwork},{.021f,.226f,0x223141,DFMetalwork},
        {.05f,.278f,0x2f465a,DFGlaze},{.103f,.321f,0x3c5265,DFGlaze},
        {.152f,.329f,Copper,DFBrass},{.168f,.33f,0x324058,DFGlaze},
        {.225f,.32f,0x263148,DFGlaze},{.263f,.297f,Copper,DFBrass},
        {.282f,.314f,0xf5af61,DFBrass},{.29f,.311f,Gold,DFBrass},
        {.29f,.281f,Ink,DFGlaze},{.232f,.272f,0,0}
    };
    dfTurn(DF_STEW_X,.821f,DF_STEW_Z,1,21,iron,COUNT(iron));
    int first=nv;
    for (int s=-1;s<=1;s+=2) {
        V a={3.7f+.29f*s,1.026f,-3.513f};
        for (int i=1;i<=8;i++) {
            float t=PI*i/8;
            V b={3.7f+(.29f+.166f*sinf(t))*s,1.026f+.039f*sinf(t),-3.4f-.113f*cosf(t)};
            limb(a,b,.021f,.021f,6,i>2 && i<7 ? 0xe59142 : Copper);
            a=b;
        }
        for (int j=-1;j<=1;j+=2) {
            float z=-3.4f+j*.113f;
            limb((V){3.7f+.285f*s,1.026f,z},(V){3.7f+.327f*s,1.026f,z},.041f,.03f,7,Gold);
        }
    }
    appleMaterial(first,DFBrass);
    // Give the stock its own surface. The room's default treatment for
    // a horizontal brown panel would give dinner a pronounced wood grain.
    const DFLatheRing stock[]={
        {0,.282f,0xb8441b,DFGlaze},{.012f,.264f,0xdf6322,DFGlaze},
        {.015f,.22f,0xf48635,DFGlaze},{.013f,0,0,0}
    };
    dfTurn(DF_STEW_X,1.066f,DF_STEW_Z,1,21,stock,COUNT(stock));
    for (int i=0;i<14;i++) {
        float t=i*2.37f,r=.074f+.011f*i;
        float x=3.7f+r*sinf(t),z=-3.4f+r*cosf(t);
        if (i%3==2) {
            tri((V){x-.037f,1.081f,z},(V){x,1.099f,z-.012f},(V){x+.035f,1.083f,z+.041f},0x547230);
            tri((V){x-.037f,1.081f,z},(V){x,1.085f,z+.03f},(V){x+.035f,1.083f,z+.041f},0x829637);
        } else if (i==12) {
            // Pip put one dumpling in when nobody was looking.
            const DFLatheRing dumpling[]={
                {0,.064f,0xe9a861,255},{.031f,.061f,0xffcd83,255},
                {.049f,.046f,Butter,255},{.059f,.02f,Cream,255},
                {.061f,0,0,0}
            };
            dfTurn(x,1.077f,z,1,9,dumpling,COUNT(dumpling));
        } else if (i%3) {
            taper(x,1.071f,z,.034f,.027f,.024f,6,0xe95118);
        } else {
            for (int j=0;j<3;j++) {
                float u=x+.026f*cosf(j*2.1f),v=z+.026f*sinf(j*2.1f);
                taper(u,1.073f,v,.016f,.009f,.015f,5,i%2 ? Butter : 0xf2ad51);
            }
        }
    }
    first=nv;
    limb(dfLadleBase,(V){3.96f,1.42f,-3.52f},.024f,.029f,9,0xdb8e4d);
    limb((V){3.96f,1.42f,-3.52f},dfLadleTip,.029f,.018f,9,0xa64f2a);
    appleMaterial(first,DFPost);
    first=nv;
    limb((V){3.921f,1.366f,-3.502f},(V){3.934f,1.384f,-3.508f},.03f,.031f,9,Gold);
    appleMaterial(first,DFBrass);
}

void dfStewTable(void) {
    int first=nv;
    box3(3.7f,.811f,-3.4f,.298f,.009f,.701f,0xb14045);
    for (int s=-1;s<=1;s+=2) {
        box3(3.7f+.263f*s,.82f,-3.4f,.009f,.002f,.701f,0xffc479);
        box3(3.7f+.238f*s,.82f,-3.4f,.003f,.002f,.701f,Butter);
    }
    appleMaterial(first,DFRug);
    kettle();
    place(2.9f,.81f,-3.2f,.189f,0xc04b46);
    place(3.7f,.82f,-2.902f,.143f,0x398b9c);
    place(4.51f,.81f,-3.4f,.13f,0x689e66);
}

// The six small jars keep their original shelf positions. Short and
// tall lids let Talla tell the rows apart from below.
void dfSpiceJar(V m,int index) {
    static const Color paint[]={0x367488,0xb3372d,0x408c8d,0x823242,0x315785,0xa54a26};
    Color glaze=paint[index];
    float neck=.173f+.026f*((index*5)%3);
    DFLatheRing jar[]={
        {0,.092f,Nut,DFGlaze},{.019f,.105f,glaze,DFGlaze},
        {.058f,.125f,Cream,DFGlaze},{.071f,.127f,glaze,DFGlaze},
        {neck-.024f,.129f,glaze,DFGlaze},{neck,.09f,Copper,DFBrass},
        {neck+.018f,.109f,Gold,DFBrass},{neck+.039f,.11f,Butter,DFBrass},
        {neck+.057f,.029f,Nut,DFPost},{neck+.091f,.037f,Crust,DFPost},
        {neck+.095f,0,0,0}
    };
    dfTurn(m.x,m.y,m.z,1,10,jar,COUNT(jar));
}
