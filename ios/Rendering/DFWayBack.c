// Dot marks each way home with the clue from the far side.
// A recessed wicket, painted boards and a different crown for each route.
#include "DFHollows.h"
#include "DFSight.h"
#include "DFWorldTap.h"
#include "thicket.h"
#include <stdlib.h>

static const float arch=-17.7f;
enum {
    Recess=0x251f38, Timber=0x784231, Rim=0xe5a557, Bronze=0x995135,
    Glint=0xffdb86, Iron=0x483d4f, Grain=0xf5bd53, Thatch=0xc57933
};

// The front face is the same plane tested for a tap. The sill and
// jambs stand proud and leave the original exit marker in front.
static void wicket(int k) {
    static const Color paint[HOLLOWS]={0x477e67,0x406e94,0xb14632,0x86516b};
    float z=arch-.252f;
    int first=nv;
    box3(0,0,z-.05f,1.23f,2.41f,.054f,Recess);
    for (int s=-1;s<=1;s+=2) {
        for (int i=0;i<5;i++) {
            float x=s*(.122f+.226f*i);
            Color wood=shade(paint[k],1.f+.065f*((i*3+k+s+1)%5-2));
            box3(x,.06f,z+.016f,.106f,2.25f,.017f,wood);
            box3(x-.094f*s,.069f,z+.036f,.009f,2.23f,.005f,shade(wood,1.36f));
        }
        box3(.08f*s,.055f,z+.052f,.072f,2.27f,.027f,shade(paint[k],.8f));
    }
    appleMaterial(first,DFPost);
    first=nv;
    for (int s=-1;s<=1;s+=2) {
        for (int j=0;j<2;j++) {
            float y=.31f+1.53f*j;
            box3(.62f*s,y,z+.052f,.464f,.16f,.021f,shade(paint[k],.74f));
            box3(.62f*s,y+.027f,z+.073f,.464f,.114f,.012f,shade(paint[k],1.14f));
        }
        box3(s*1.13f,0,arch-.031f,.08f,2.37f,.24f,Timber);
        box3(s*1.06f,0,arch+.19f,.016f,2.31f,.026f,Rim);
    }
    appleMaterial(first,DFBeam);
    first=nv;
    for (int s=-1;s<=1;s+=2) {
        float x=.23f*s;
        for (int j=0;j<2;j++) {
            float y=.398f+1.53f*j;
            limb((V){1.145f*s,y,z+.086f},(V){.57f*s,y,z+.086f},.086f,.038f,5,Iron);
            limb((V){.59f*s,y,z+.081f},(V){.59f*s,y,z+.115f},.062f,.048f,6,Rim);
        }
        limb((V){x,1.17f,z+.037f},(V){x,1.17f,z+.105f},.138f,.105f,8,Bronze);
        limb((V){x,1.17f,z+.101f},(V){x,1.17f,z+.18f},.051f,.066f,8,Glint);
        for (int j=0;j<10;j++) {
            float a=.2f*PI*j,b=a+.2f*PI;
            linkBeam((V){x+.113f*sinf(a),1.075f+.113f*cosf(a),z+.161f},
                     (V){x+.113f*sinf(b),1.075f+.113f*cosf(b),z+.161f},.023f,.023f,4,j<5 ? Rim : Glint);
        }
    }
    appleMaterial(first,DFMetalwork);
    first=nv;
    box3(0,.014f,arch,1.52f,.052f,.314f,k==THE_DRAUGHT ? 0xbacddd : 0x83736e);
    appleMaterial(first,DFStone);
}

// Sheaves overlap down the pitch of the eaves. Pegs pin the two
// scarf joints and the straw hangs below the lower binding.
static void fieldGate(void) {
    float z=arch;
    int first=nv;
    for (int s=-1;s<=1;s+=2) {
        float x=s*1.311f;
        box3(x,0,z,.168f,2.51f,.222f,Timber);
        box3(x,.18f,z+.225f,.119f,2.08f,.014f,0x9e603d);
        box3(x,0,z,.207f,.4f,.263f,Iron);
        box3(x,.38f,z,.221f,.046f,.264f,Rim);
    }
    appleMaterial(first,DFPost);
    first=nv;
    box3(0,2.23f,z,1.67f,.235f,.259f,0x754030);
    box3(0,2.249f,z+.261f,1.62f,.042f,.019f,Rim);
    for (int s=-1;s<=1;s+=2) {
        limb((V){s*1.33f,1.69f,z+.268f},(V){s*.7f,2.385f,z+.268f},.094f,.112f,5,0xb96b39);
        for (int i=0;i<2;i++) {
            float x=(1.283f-.54f*i)*s,y=1.751f+.593f*i;
            limb((V){x,y,z+.302f},(V){x,y,z+.394f},.042f,.035f,6,Iron);
        }
        limb((V){s*.012f,3.036f,z},(V){1.769f*s,2.382f,z},.147f,.138f,5,Timber);
    }
    appleMaterial(first,DFBeam);
    first=nv;
    for (int s=-1;s<=1;s+=2) {
        for (int j=0;j<3;j++) {
            float y=3.323f-.162f*j;
            limb((V){0,y,z-.015f+j*.097f},(V){s*(1.59f+.106f*j),y-.606f,z-.016f+j*.097f},
                 .191f,.211f,7,j==2 ? Thatch : j ? Grain : Glint);
        }
        for (int j=0;j<12;j++) {
            float x=.093f+j*.147f,y=3.09f-.34f*x,d=.308f+.013f*((j*5+s+2)%4);
            limb((V){s*x,y,z+d},(V){s*(x+.046f),y-.23f-.023f*(j%3),z+d+.071f},
                 .083f,.087f,5,(j%3 ? Grain : Rim));
        }
    }
    appleMaterial(first,DFStraw);
    first=nv;
    for (int s=-1;s<=1;s+=2)
        limb((V){0,3.052f,z+.443f},(V){s*1.783f,2.442f,z+.461f},.046f,.047f,6,Bronze);
    limb((V){0,2.655f,z+.237f},(V){0,2.655f,z+.482f},.487f,.46f,10,Bronze);
    limb((V){0,2.655f,z+.48f},(V){0,2.655f,z+.493f},.415f,.407f,10,0x264646);
    for (int j=-1;j<=1;j++) {
        float top=j ? 2.775f : 2.886f;
        limb((V){-.066f*j,2.32f,z+.512f},(V){.235f*j,top,z+.52f},.02f,.013f,5,Glint);
        for (int i=0;i<4;i++) {
            float x=.235f*j-.048f*j*i,y=top-.092f*i;
            limb((V){x,y,z+.529f},(V){x+(i%2 ? -.068f : .068f),y+.132f,z+.55f},
                 .062f,.009f,6,Glint);
        }
    }
    appleMaterial(first,DFCarving);
}

// Cut stone in Bellwater, split slate on the Spine. Small breaks in
// the face of each pier let the course below catch the light.
static void pier(int side,bool frozen) {
    const float z=arch,x=1.34f*side;
    Color stone=frozen ? 0x7989a9 : 0xb19a80;
    int first=nv;
    box3(x,0,z,.187f,2.44f,.202f,0x4a4556);
    for (int i=0;i<6;i++) {
        float scale=.019f*((i*5+side+1)%3-1);
        box3(x,.355f+i*.311f,z,.21f+scale,.299f,.244f+scale,shade(stone,.91f+.058f*((i+side+1)%4)));
    }
    box3(x,0,z,.261f,.323f,.303f,shade(stone,.72f));
    box3(x,.291f,z,.249f,.089f,.296f,shade(stone,1.16f));
    box3(x,2.152f,z,.266f,.257f,.297f,stone);
    box3(x,2.068f,z,.248f,.093f,.285f,shade(stone,.72f));
    box3(x,2.361f,z,.306f,.082f,.32f,shade(stone,1.26f));
    appleMaterial(first,frozen ? DFShale : DFStone);
}

static void wheelGate(void) {
    const float z=arch;
    int first=nv;
    box3(0,2.208f,z,1.573f,.25f,.254f,0x736566);
    for (int i=-4;i<=4;i++) {
        float x=.317f*i,y=2.242f+.288f*(1-.25f*abs(i));
        box3(x,2.229f,z,.156f,y-1.994f,.29f,shade(0xb6a48d,1+.071f*(i%2)));
        box3(x,y+.156f,z,.166f,.095f,.327f,0xe3c293);
    }
    appleMaterial(first,DFStone);
    for (int s=-1;s<=1;s+=2) {
        pier(s,false);
        first=nv;
        box3(1.334f*s,.446f,z+.269f,.085f,1.568f,.016f,0x254b66);
        for (int i=0;i<5;i++) {
            float y=.519f+.313f*i;
            limb((V){s*1.334f,y,z+.288f},(V){s*1.334f,y+.136f,z+.292f},.067f,.004f,7,0x7dd9d2);
        }
        appleMaterial(first,DFGlaze);
    }
    first=nv;
    limb((V){0,2.754f,z+.236f},(V){0,2.754f,z+.356f},.659f,.625f,24,0x293952);
    // Rim in two bands, turned brass on the axle, broad copper paddles.
    for (int i=0;i<24;i++) {
        float a=i*PI/12,b=(i+1)*PI/12;
        for (int band=0;band<2;band++) {
            float r=band ? .607f : .425f;
            linkBeam((V){r*sinf(a),2.754f+r*cosf(a),z+.365f},
                     (V){r*sinf(b),2.754f+r*cosf(b),z+.365f},
                     .034f,.034f,5,band ? Rim : 0x53bfcd);
        }
        if (i%3) continue;
        limb((V){0,2.754f,z+.38f},(V){.564f*sinf(a),2.754f+.564f*cosf(a),z+.38f},
             .047f,.053f,5,0xb6e6eb);
        limb((V){.316f*sinf(a),2.754f+.316f*cosf(a),z+.389f},
             (V){.547f*sinf(a+.12f),2.754f+.547f*cosf(a+.12f),z+.406f},.06f,.111f,5,0x47aece);
    }
    limb((V){0,2.754f,z+.355f},(V){0,2.754f,z+.486f},.205f,.145f,12,Bronze);
    limb((V){0,2.754f,z+.481f},(V){0,2.754f,z+.528f},.141f,.111f,8,Glint);
    appleMaterial(first,DFMetalwork);
}

static void iceGate(void) {
    const float z=arch;
    int first=nv;
    box3(0,2.24f,z,1.73f,.257f,.296f,0x576482);
    box3(0,2.242f,z+.302f,1.714f,.049f,.023f,0xbbcfe0);
    appleMaterial(first,DFShale);
    for (int s=-1;s<=1;s+=2) {
        pier(s,true);
        first=nv;
        limb((V){0,2.748f,z},(V){1.764f*s,2.509f,z},.372f,.31f,10,0xeaf3ff);
        for (int i=0;i<7;i++) {
            float x=.198f+i*.243f,y=2.731f-.134f*x;
            limb((V){s*x,y,z+.08f},(V){s*x,y-.11f,z+.37f},
                 .256f,.171f+.024f*(i%3),7,0xf0f7ff);
        }
        taper(1.47f*s,.027f,z+.178f,.478f,.076f,.285f,9,0xe5f3ff);
        appleMaterial(first,DFWindSnow);
        first=nv;
        for (int i=0;i<5;i++) {
            float x=.62f+.244f*i,y=2.661f-.129f*x,drop=.272f+.116f*((5*i+s+1)%7);
            taper(s*x,y-drop,z+.347f,.008f,.061f+.054f*drop,drop,7,i%2 ? 0xc3e5f6 : 0x8fc0e9);
        }
        appleMaterial(first,DFPolishedIce);
    }
    first=nv;
    limb((V){0,2.603f,z+.346f},(V){0,2.603f,z+.494f},.488f,.435f,12,0x345981);
    for (int i=0;i<6;i++) {
        float a=i*PI/3,u=sinf(a),v=cosf(a);
        limb((V){0,2.603f,z+.506f},(V){.38f*u,2.603f+.38f*v,z+.506f},.039f,.024f,5,0xe3fcff);
        for (int s=-1;s<=1;s+=2)
            linkBeam((V){.192f*u,2.603f+.192f*v,z+.504f},
                     (V){.277f*u+.076f*s*v,2.603f+.277f*v-.076f*s*u,z+.504f},.027f,.014f,4,0xe3fcff);
    }
    appleMaterial(first,DFMetalwork);
}

// Fan gills under each cap, with a cream seam that catches the lamplight.
static void mushroom(float x,float y,float z,float r,int side,Color top) {
    float u=x+side*.136f*r;
    limb((V){x,y,z},(V){u,y+.74f*r,z},.105f*r,.084f*r,7,0xffddac);
    taper(u,y+.608f*r,z,.109f*r,.49f*r,.07f*r,14,0xffc28b);
    taper(u,y+.678f*r,z,.496f*r,.482f*r,.061f*r,14,0xffdb9b);
    taper(u,y+.739f*r,z,.497f*r,.358f*r,.174f*r,14,top);
    taper(u,y+.913f*r,z,.358f*r,.126f*r,.094f*r,14,shade(top,1.21f));
    for (int i=-2;i<=2;i++) {
        float a=.647f*i,b=.427f*r*sinf(a);
        linkBeam((V){u,y+.591f*r,z},(V){u+b,y+.663f*r,z+.431f*r*cosf(a)},.018f*r,.02f*r,4,0xffedce);
        limb((V){u+.91f*b,y+.821f*r,z+.371f*r*cosf(a)},
             (V){u+.94f*b,y+.868f*r,z+.416f*r*cosf(a)},.053f*r,.043f*r,5,0xffdbb4);
    }
}

static void musicGate(void) {
    const float z=arch;
    int first=nv;
    box3(0,2.244f,z,1.36f,.214f,.149f,Timber);
    for (int s=-1;s<=1;s+=2) {
        float x=s*1.34f;
        limb((V){x,.01f,z},(V){s*1.295f,1.53f,z},.264f,.189f,9,0x623537);
        limb((V){s*1.295f,1.42f,z},(V){1.585f*s,2.41f,z},.181f,.13f,7,0x834440);
        limb((V){x,1.31f,z},(V){.927f*s,2.391f,z},.197f,.149f,7,0x965643);
        limb((V){1.612f*s,2.302f,z},(V){0,2.52f,z+.032f},.148f,.173f,8,0x905039);
        for (int i=-1;i<=1;i++)
            limb((V){x,.569f,z+.04f},(V){x+.33f*i,.054f,z+.453f-.093f*abs(i)},.068f,.107f,6,Timber);
    }
    appleMaterial(first,DFPost);
    first=nv;
    for (int s=-1;s<=1;s+=2) {
        mushroom(1.34f*s,2.366f,z,s>0 ? 1.098f : .771f,s,0xe64b69);
        mushroom(.817f*s,2.44f,z+.107f,s>0 ? .536f : .681f,-s,0xf19c3e);
        mushroom(1.474f*s,.085f,z+.319f,.442f,s,0xd54565);
    }
    appleMaterial(first,DFGlaze);
    first=nv;
    limb((V){0,2.522f,z+.118f},(V){0,2.522f,z+.264f},.415f,.394f,12,0x384458);
    for (int side=-1;side<=1;side+=2) {
        float x=.146f*side,y=2.391f+.052f*side;
        limb((V){x-.05f,y,z+.267f},(V){x-.05f,y,z+.337f},.097f,.082f,8,Glint);
        box3(x+.025f,y,z+.302f,.022f,.342f,.031f,Glint);
    }
    limb((V){-.134f,2.649f,z+.3f},(V){.185f,2.757f,z+.3f},.05f,.053f,5,Rim);
    appleMaterial(first,DFCarving);
}

// Keep the standard and the lamp on one screen mask. The light still
// reaches the grass while the lens looks through the brass cage.
static void campLamp(const Game *g,int k) {
    int site=HOLLOW_LAMP+k;
    const Site *rest=sites+site;
    float x=rest->x+1.08f,z=rest->z-.8f,post=x+.43f;
    DFSight sight=dfSightGroup();
    if (!g->opt.firstPerson)
        sight.level=dfSightVolume(g,(V){x+.126f,3.04f,z},.47f,.71f);
    static Still lantern={.keepShadow=true};
    if (sight.level<16 || !stillAgain(&lantern,0)) {
        int first=nv;
        box3(post,0,z,.081f,2.949f,.081f,0x824430);
        box3(post,.018f,z,.128f,.382f,.126f,Timber);
        box3(x+.15f,2.823f,z,.464f,.125f,.086f,0xa66336);
        limb((V){post,2.349f,z},(V){x-.143f,2.86f,z},.053f,.046f,5,Timber);
        appleMaterial(first,DFPost);
        first=nv;
        box3(post,.32f,z,.135f,.072f,.133f,Iron);
        box3(post,2.796f,z,.106f,.188f,.102f,Iron);
        box3(post,2.83f,z,.111f,.044f,.106f,Rim);
        taper(post,2.984f,z,.147f,.018f,.121f,6,Bronze);
        linkBeam((V){x,2.685f,z},(V){x,2.832f,z},.043f,.036f,6,Iron);
        taper(x,2.018f,z,.066f,.263f,.104f,8,Bronze);
        taper(x,2.11f,z,.266f,.258f,.063f,8,Iron);
        taper(x,2.56f,z,.32f,.287f,.046f,8,Iron);
        taper(x,2.605f,z,.304f,.089f,.136f,8,0xb5572f);
        taper(x,2.728f,z,.097f,.06f,.047f,8,Glint);
        for (int i=0;i<8;i++) {
            float a=i*.25f*PI,u=sinf(a),v=cosf(a);
            linkBeam((V){x+.203f*u,2.17f,z+.203f*v},(V){x+.244f*u,2.565f,z+.244f*v},.016f,.021f,4,Bronze);
        }
        appleMaterial(first,DFMetalwork);
        first=nv;
        taper(x,2.17f,z,.194f,.205f,.096f,8,0xffbf62);
        taper(x,2.266f,z,.205f,.234f,.298f,8,0xffe8a8);
        aglow(first);
        if (sight.level==16) stillKeep(&lantern);
    }
#ifdef DF_REPLAY_AUDIT
    dfLampCoverage=sight.level;
#endif
    dfSightEnd(sight);
    if (sight.level==16 && site==g->target)
        dfWorldLamp(site,(V){post,0,z});
}

void dfWayBack(const Game *g,int k) {
    DFSight group=dfSightGroup();
    if (!g->opt.firstPerson)
        group.level=dfSightVolume(g,(V){0,3.48f,arch},1.94f,1.f);
    static Still gate={.keepShadow=true};
    if (group.level<16 || !stillAgain(&gate,k)) {
        wicket(k);
        switch (k) {
            case OLD_HARROW: fieldGate(); break;
            case THE_SPOUT: wheelGate(); break;
            case THE_DRAUGHT: iceGate(); break;
            case TANGLE_HARP: musicGate(); break;
        }
        if (group.level==16) stillKeep(&gate);
    }
#ifdef DF_REPLAY_AUDIT
    dfBackCoverage=group.level;
#endif
    dfSightEnd(group);
    if (group.level==16 && g->target==HOLLOW_OUT+k)
        dfWorldDoor(HOLLOW_OUT+k,(V){0,.056f,arch-.237f},(Point){1,0},2.21f,.08f,2.214f);
    campLamp(g,k);
}
