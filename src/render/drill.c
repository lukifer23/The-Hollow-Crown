#include "dungeon.h"
#include "humanoid.h"
#include "joinery.h"
#include <stdlib.h>

// The old timber yard is wider than the hall is high. The clerestory
// clears the whole floor, even when looking down the rafters during a bout.
enum { NIGHT_BEAM=0x432839, STONE_ROSE=0x89666a, PAD=0x994035, CLOTH=0x245168,
       MOON_BLUE=0x84f0e5, LAMPLIGHT=0xffcd5d, SNOW_DROP=0xfff6d4, VELVET=0xa4313c };
static void cornice(float x, float z, float y) {
    box3(x,0,z,.231f,y,.236f,NIGHT_BEAM);
    box3(x,0,z,.319f,.686f,.313f,STONE_ROSE);
    box3(x,.695f,z,.337f,.142f,.331f,BRASSY);
    box3(x,y-.833f,z,.342f,.45f,.336f,OAKDARK);
}
static void floorDiamond(float x,float y,float z,float w,float d,Color c) {
    quad((V){x-w,y,z},(V){x,y,z+d},(V){x+w,y,z},(V){x,y,z-d},c);
}
static void stableDoor(float middle,float z) {
    box3(middle,0,z,1.43f,3.54f,.142f,NIGHT_BEAM);
    for (int i=-3;i<=3;i++)
        box3(middle+i*.336f,.028f,z+.165f,.16f,2.95f,.031f,i%2?PAD:0xac503a);
    for (int k=-1;k<=1;k+=2) {
        box3(middle+1.32f*k,0,z+.1f,.147f,3.48f,.183f,HONEYPINE);
        limb((V){middle+1.39f*k,3.35f,z+.14f},(V){middle,4.04f,z+.14f},.156f,.15f,5,BRASSY);
    }
    for (int i=0;i<3;i++)
        box3(middle,i*1.17f+.38f,z+.22f,1.19f,.114f,.031f,NIGHT_BEAM);
    taper(middle+.77f,1.18f,z+.34f,.129f,.144f,.11f,7,BRASSY);
}
// The face of this one looks east over the old sledge marks. It is
// boarded over until the light has gone all the way to Bellbough.
void drillDoor(void) {
    const float z=7.12f;
    box3(-9.777f,0,z,.128f,3.25f,1.31f,NIGHT_BEAM);
    for (int i=-3;i<=3;i++)
        box3(-9.591f,.045f,z+.305f*i,.054f,3.069f,.144f,i%2?0x216478:0x23566e);
    for (int k=-1;k<=1;k+=2) {
        box3(-9.517f,0,z+1.231f*k,.121f,3.31f,.159f,HONEYPINE);
        limb((V){-9.533f,3.22f,z+k*1.363f},(V){-9.533f,3.96f,z},.152f,.144f,6,BRASSY);
        box3(-9.483f,1.492f+k*1.177f,z,.043f,.129f,1.094f,BRASSY);
        limb((V){-9.471f,1.4f,z+k*.563f},(V){-9.211f,1.74f,z+k*.5f},.065f,.063f,6,BRASSY);
        limb((V){-9.359f,2.851f,z+k*.53f},(V){-9.342f,3.542f,z+k*.718f},.071f,.044f,6,0xffab67);
    }
    // A lamp in two hands above the lintel.
#if defined(__APPLE__)
    dfInteriorFixture(-9.24f,3.16f,z,5.3f,LAMPLIGHT,.86f,.55f);
#endif
    box3(-9.456f,2.931f,z,.14f,.546f,.298f,LAMPLIGHT);
    box3(-9.313f,3.031f,z,.031f,.332f,.199f,SNOW_DROP);
    box3(-9.453f,3.484f,z,.213f,.086f,.422f,VELVET);
}
static void placeBell(void) {
    for (int k=-1;k<=1;k+=2) {
        float x=k*.92f;
        box3(x,0,8.16f,.181f,3.862f,.241f,NIGHT_BEAM);
        box3(x,0,8.16f,.22f,.74f,.288f,BRASSY);
        limb((V){x,2.75f,8.16f},(V){k*.26f,3.64f,8.16f},.1f,.1f,5,HONEYPINE);
        box3(x,2.57f,8.16f,.211f,.166f,.271f,PAD);
    }
    box3(0,3.633f,8.16f,1.233f,.241f,.251f,HONEYPINE);
    taper(0,3.067f,8.16f,.133f,.141f,.6f,8,NIGHT_BEAM);
}
static float bellSwing(int age) {
    return expf(-.018f*age)*sinf(age*.153f);
}
// Anchor the lower loops to the actual hands. The pair keep hold of
// them as the bell settles. Each worn grip has its own wrapping.
static void loopAt(int side, V hand, float swing) {
    V low={hand.x, hand.y+.32f, hand.z};
    V top={side*.532f,2.1f,7.93f+.187f*swing};
    limb(top,low,.034f,.031f,6,LINEN);
    V end[]={low,{low.x+.142f,low.y-.166f,low.z},hand,{low.x-.142f,low.y-.166f,low.z},low};
    for (int j=0;j<4;j++)
        limb(end[j],end[j+1],.045f,.043f,6,side<0?0x54ddd0:0xffdb53);
}
void heldRope(int side, V hand, int age) {
    loopAt(side, hand, bellSwing(age));
}
static void handles(float phase, bool ringing) {
    float z=8.16f+.187f*phase;
    taper(0,2.118f,z,.772f,.463f,.597f,16,0xbb6a32);
    taper(0,2.715f,z,.462f,.326f,.377f,16,BRASSY);
    taper(0,2.019f,z,.831f,.773f,.101f,16,LAMPLIGHT);
    taper(0,2.573f,z,.566f,.522f,.091f,16,LAMPLIGHT);
    taper(0,1.847f,z-.264f*phase,.13f,.102f,.274f,9,NIGHT_BEAM);
    for (int i=-1;i<=1;i+=2) {
        if (!ringing)
            loopAt(i,(V){i*.532f,1.0f-i*.111f,7.71f},0);
        box3(i*1.242f,0,7.093f,.288f,.39f,.312f,OAK);
        box3(i*1.242f,.39f,7.093f,.349f,.081f,.356f,HONEYPINE);
    }
}
static void forge(void) {
    for(int i=-1;i<=1;i+=2)
        for(int k=-1;k<=1;k+=2)
            box3(-7.81f+.539f*i,0,-.86f+k*1.689f,.13f,1.017f,.138f,NIGHT_BEAM);
    box3(-7.82f,.93f,-.86f,.78f,.129f,1.94f,HONEYPINE);
    box3(-7.69f,1.06f,-.39f,.556f,.038f,.708f,CLOTH);
    for(int i=0;i<9;i++)
        box3(-8.731f,1.286f,-2.459f+i*.42f,.089f,2.433f,.2f,OAKDARK);
    for(int i=0;i<3;i++) {
        float z=-.82f+1.048f*(i-1);
        limb((V){-8.38f,1.771f,z},(V){-8.38f,2.743f,z},.03f,.071f,6,BRASSY);
        limb((V){-8.38f,2.68f,z-.274f},(V){-8.38f,2.68f,z+.25f},.116f,.17f,6,i==1?BRASSY:0x70939c);
        box3(-8.5f,2.237f,z,.179f,.038f,.154f,NIGHT_BEAM);
    }
    taper(-7.836f,1.063f,-2.154f,.492f,.38f,.271f,9,NIGHT_BEAM);
    taper(-7.836f,1.332f,-2.154f,.343f,.32f,.041f,9,0xf26122);
    for (int i=0;i<9;i++) {
        float a=2*PI*i/9;
        taper(-7.79f+.141f*sinf(a),1.379f,-2.174f+.17f*cosf(a),.061f,.081f,.04f+.153f*(i%3),5,i%2?LAMPLIGHT:0xff8430);
    }
}
static void carvedWall(void) {
    box3(8.29f,0,1.84f,.262f,3.412f,1.513f,NIGHT_BEAM);
    for(int k=-1;k<=1;k+=2)
        box3(7.89f,.442f,1.84f+1.01f*k,.138f,2.642f,.033f,BRASSY);
    for(int i=0;i<6;i++) {
        float y=.624f+i*.4f;
        box3(7.93f,y,1.84f,.136f,.388f,1.151f,i%2?OAK:0x9b6740);
        for(int k=-1;k<=1;k+=2)
            for(int j=0;j<4+(i+k+2)%3;j++) {
                float z=1.84f+k*.506f-.298f+j*.143f;
                limb((V){7.782f,y+.074f,z},(V){7.781f,y+.277f,z+.09f*(j%2?1:-1)},.016f,.014f,4,LINEN);
            }
    }
}
static void windowAt(float x) {
#if defined(__APPLE__)
    dfInteriorWindow(x,1.36f,8.48f,0,-1,1.307f,5.35f,DFRectangular,0x91c5d6);
#endif
    box3(x,1.02f,8.781f,1.672f,6.139f,.178f,NIGHT_BEAM);
    box3(x,1.36f,8.565f,1.307f,5.35f,.064f,0x91c5d6);
    for(int j=0;j<3;j++)
        box3(x,2.193f+1.396f*j,8.414f,1.489f,.081f,.111f,OAKDARK);
    for(int k=-1;k<=1;k+=2) {
        box3(x+.562f*k,1.34f,8.412f,.083f,5.558f,.112f,OAKDARK);
        limb((V){x+k*1.592f,6.974f,8.252f},(V){x,7.918f,8.252f},.19f,.192f,5,LAMPLIGHT);
        for (int j=0;j<5;j++) {
            float base=x+k*(.279f+.2f*j);
            tri((V){base-.242f,1.36f,8.486f-.013f*j},(V){base,2.304f+.301f*(j%3),8.486f-.013f*j},
                (V){base+.242f,1.36f,8.486f-.013f*j},0x457885);
        }
    }
}
void drillRoom(void) {
    box3(0,-.201f,0,9,.176f,9,NIGHT_BEAM);
    for (int i=-10;i<=10;i++)
        box3(i*.854f,-.062f,0,.421f,.062f,9,shade(OAK,.89f+.051f*((i+11)%5)));
    for (int i=-1;i<=1;i+=2) {
        const float side=i*9.21f;
        box3(side,-.1f,0,.21f,11.32f,9.41f,i<0?STONE_ROSE:0xa5786d);
        box3(0,-.1f,side,9,11.33f,.21f,0x965e5a);
        box3(0,0,8.911f*i,9,1.06f,.083f,OAKDARK);
        box3(8.893f*i,0,0,.094f,1.04f,9,OAKDARK);
        windowAt(i*4.097f);
        for(int j=-2;j<=2;j++) {
            float z=4.27f*j;
            cornice(i*8.72f,z,10.78f);
            limb((V){i*8.76f,6.162f,z},(V){i*6.36f,10.59f,z},.176f,.213f,6,OAKDARK);
            if(i>0)
                box3(0,10.58f,z,9,.265f,.17f,NIGHT_BEAM);
        }
        for (int j=-1;j<=1;j++) {
            float x=i*8.569f, z=j*4.27f+2.14f;
            box3(x,4.72f,z,.065f,3.417f,1.023f,i>0?PAD:CLOTH);
            tri((V){x,4.72f,z-1.021f},(V){x,4.72f,z+1.021f},(V){x,3.82f,z},i>0?PAD:CLOTH);
            limb((V){x-i*.139f,5.1f,z},(V){x-i*.139f,6.601f,z},.256f,.132f,6,LAMPLIGHT);
            limb((V){x-i*.135f,6.61f,z},(V){x-i*.135f,7.11f,z},.181f,.231f,6,SNOW_DROP);
        }
    }
    box3(0,11.19f,0,9,.208f,9,NIGHT_BEAM);
    stableDoor(0,-8.746f);
    placeBell();
    forge();
    carvedWall();
    // Double-stitched edge. Keep the corners and the near border clear
    // of furniture so that nobody can vanish behind a post in a rush.
    box3(0,.002f,0,5.13f,.017f,4.269f,0x20374d);
    box3(0,.019f,0,5.032f,.009f,4.181f,0xda994d);
    box3(0,.028f,0,4.923f,.009f,4.093f,CLOTH);
    for(int i=-1;i<=1;i+=2) {
        for (int j=-7;j<=7;j++) {
            floorDiamond(j*.634f,.047f,i*3.982f,.106f,.07f,HONEYPINE);
            floorDiamond(i*4.816f,.046f,j*.526f,.067f,.106f,HONEYPINE);
        }
        for(int k=-1;k<=1;k+=2)
            floorDiamond(i*3.741f,.051f,k*2.88f,.412f,.398f,0x396e76);
    }
    floorDiamond(0,.051f,0,2.087f,1.82f,0x3b747b);
    floorDiamond(0,.065f,0,1.783f,1.549f,CLOTH);
    floorDiamond(0,.078f,0,.561f,.687f,0x38707a);
    floorDiamond(0,.023f,-4.814f,.662f,.467f,NIGHT_BEAM);
    floorDiamond(0,.034f,-4.814f,.51f,.313f,LAMPLIGHT);
}

static void frameYard(V from, V to) {
    eye = from;
    yaw = atan2f(to.x-eye.x,to.z-eye.z);
    pitch = atan2f(eye.y-to.y,dist(to.x-eye.x,to.z-eye.z));
    setSightline();
}
static void glass(float x,float z,Color c) {
    taper(x,1.064f,z,.13f,.081f,.213f,5,c);
    taper(x,1.277f,z,.081f,0,.112f,5,0xe0ffff);
}
static void bench(const Game *g, int fit) {
    glass(-7.338f,.628f,0x45babe);
    glass(-7.777f,.736f,0x348eb9);
    for(int i=0;i<3;++i)
        taper(-7.883f+.276f*i,1.06f,-1.46f,.115f,.111f,.037f*(i+1),9,LAMPLIGHT);
    fittingSample((V){-7.627f,1.229f,-.863f},fit,improved(&g->p,SWORD));
}
static void chalk(const Yard *y, int who, float x,float z, float r, Color c) {
    float height=who==3?.101f:.095f;
    // A continuous outer ring is the traveler. Dots mark an active mask.
    int n=who==2?20:12;
    Color ink=who==2 && y->safe ? LAMPLIGHT : c;
    for(int j=0;j<n;j++) {
        float a=j*2*PI/n, b=a+(who==2?1:.66f)*2*PI/n;
        float aX=cosf(a), aZ=sinf(a), bX=cosf(b), bZ=sinf(b);
        float t=r-.087f;
        quad((V){x+r*aX,height,z+r*aZ},(V){x+r*bX,height,z+r*bZ},(V){x+t*bX,height,z+t*bZ},
             (V){x+t*aX,height,z+t*aZ},ink);
    }
}
static void streak(const YardRival *r, float f, float w, float length, Color ink) {
    // A warning on the boards, cut short by the edge of the mat.
    float x=r->x+f*r->aimX, z=r->z+f*r->aimZ;
    if(fabsf(x)>4.8f-w || fabsf(z)>3.98f-w)
        return;
    float x1=x-r->aimX*length,z1=z-r->aimZ*length;
    tri((V){x,.111f,z},(V){x1+r->aimZ*w,.111f,z1-r->aimX*w},(V){x1-r->aimZ*w,.111f,z1+r->aimX*w},ink);
}
static void challenge(const Yard *y) {
    const YardRival *r=y->rival+y->active;
    if (r->mode!=LIFT_SHIELD && r->mode!=YARD_RUSH)
        return;
    int lock=y->protect?12:y->active==STAG_MASK?29:r->second?14:19;
    float length=y->protect?2.98f:y->active==STAG_MASK?6.48f:3.41f;
    bool set=r->mode==YARD_RUSH || r->length-r->age<=lock;
    for(float i=.9f;i<length;i+=.46f)
        streak(r,i,set?.173f:.094f,set?.278f:.181f,set?LAMPLIGHT:SNOW_DROP);
}
static V tileAt(int t) {
    return (V){(t%5-2)*1.768f,.323f,(t/5-2)*1.467f};
}
#if defined(__APPLE__)
void touchYardPlanks(const Yard *y) {
    // The bridge camera faces along +Z. Its projection is aligned to
    // the safe panel in gpu.c. Use the same centers as the wood below.
    float sp=sinf(pitch), cp=cosf(pitch);
    for (int i=0;i<GRID_CELLS;++i) {
        int key=touchPlankKey(y,i);
        if (!key) continue;
        V p=tileAt(i);
        float up=(p.z-eye.z)*sp+(p.y-eye.y)*cp;
        float depth=(p.z-eye.z)*cp-(p.y-eye.y)*sp;
        int x=lroundf(320+320*1.36f*lensScale*(p.x-eye.x)/depth);
        int v=lroundf(240-240*1.8133f*lensScale*up/depth);
        char label[80];
        char cell=yardTile(y->round,i);
        const char *at=cell=='m' ? "moon" : cell=='s' ? "sun" : cell=='o' ? "diamond" :
                       cell=='M' ? "moon bridge" : cell=='S' ? "sun bridge" : "plank";
        snprintf(label,sizeof label,"%s %s to %s",y->active ? "Dot" : "Step",
                 key==UP ? "up" : key==DOWN ? "down" : key==RIGHT ? "right" : "left",at);
        touchCell(x-30,v-30,60,60,TOUCH_PLANK,i,key);
        touchName(label);
    }
}
#endif
static void bridgeSymbol(V p,char token,Color ink) {
    float x=p.x,z=p.z, y=p.y+.012f;
    if (token=='o') {
        floorDiamond(x,y,z,.417f,.406f,SNOW_DROP);
        floorDiamond(x,y+.017f,z,.284f,.271f,CLOTH);
        floorDiamond(x,y+.027f,z,.143f,.136f,SNOW_DROP);
    } else if (token=='s' || token=='S') {
        for(int i=0;i<8;i++) {
            float a=i*.25f*PI;
            floorDiamond(x+.357f*sinf(a),y,z+.357f*cosf(a),.068f,.077f,ink);
        }
        taper(x,y,z,.203f,.218f,.02f,10,ink);
    } else if (token=='m' || token=='M') {
        // Open crescent with two pointed ends. No colour key needed.
        for(int i=0;i<12;i++) {
            float a=(i-6)*.325f,b=a+.325f;
            float r=.384f,t=r-.213f*sinf(PI*i/12),u=r-.213f*sinf(PI*(i+1)/12);
            quad((V){x+.084f-r*cosf(a),y,z+r*sinf(a)},(V){x+.084f-t*cosf(a),y,z+t*sinf(a)},
                 (V){x+.084f-u*cosf(b),y,z+u*sinf(b)},(V){x+.084f-r*cosf(b),y,z+r*sinf(b)},ink);
        }
    }
}
static void paths(const Yard *y) {
    for(int i=0;i<GRID_CELLS;i++) {
        char tile=yardTile(y->round,i);
        if(tile=='#')
            continue;
        bool moon=tile=='m'||tile=='M', sun=tile=='s'||tile=='S', gate=tile=='M'||tile=='S';
        bool down=gate && y->tile[0]!=i && y->tile[1]!=i;
        for(int k=0;k<2;k++) {
            char other=yardTile(y->round,y->tile[k]);
            if ((moon && other=='m')||(sun && other=='s'))
                down=false;
        }
        V at=tileAt(i);
        if (down)
            at.y-=.171f;
        float x=at.x,z=at.z;
        Color edge=moon?MOON_BLUE:sun?LAMPLIGHT:tile=='o'?SNOW_DROP:OAKDARK;
        Color oak=moon?0x216779:sun?0x924434:tile=='o'?0x478454:0x986448;
        box3(x,.091f,z,.833f,at.y-.117f,.696f,down?NIGHT_BEAM:edge);
        for(int j=-1;j<=1;j++)
            box3(x,at.y-.026f,z+j*.403f,.763f,.026f,.191f,shade(oak,1+.103f*j));
        bridgeSymbol(at,tile,edge);
#if defined(__APPLE__)
        if (TOUCH_UI && touchPlankKey(y,i)) {
            // Brass corner inlays leave the moon, sun and goal legible.
            for (int sx=-1;sx<=1;sx+=2) for (int sz=-1;sz<=1;sz+=2) {
                box3(x+sx*.531f,at.y+.014f,z+sz*.538f,.178f,.012f,.036f,0xffda72);
                box3(x+sx*.675f,at.y+.014f,z+sz*.422f,.034f,.012f,.140f,0xffda72);
            }
        }
#endif
        if (gate)
            for(int k=-1;k<=1;k+=2) {
                box3(x+.711f*k,at.y+.004f,z,.058f,down?.417f:.062f,.546f,edge);
                if (down)
                    for(int j=-1;j<=1;j+=2)
                        box3(x+.711f*k,at.y+.421f,z+.497f*j,.067f,.084f,.069f,NIGHT_BEAM);
            }
    }
}
static V piece(const Yard *y, int who, float *look) {
    V p=tileAt(y->tile[who]);
    *look=0;
    if(y->stepping && who==y->active) {
        V a=tileAt(y->from);
        float s=y->stepping*.1f;
        *look=atan2f(p.x-a.x,p.z-a.z);
        p.x+=(a.x-p.x)*s;
        p.z+=(a.z-p.z)*s;
    }
    if (who==y->active) {
        float tip=p.y+2.14f+.097f*sinf(y->time*.08f);
        // Tilt the signal toward the high camera, clear of the hat.
        tri((V){p.x-.296f,tip+.19f,p.z+.182f},(V){p.x+.296f,tip+.19f,p.z+.182f},
            (V){p.x,tip,p.z-.178f},NIGHT_BEAM);
        tri((V){p.x-.223f,tip+.179f,p.z+.108f},(V){p.x+.223f,tip+.179f,p.z+.108f},
            (V){p.x,tip+.046f,p.z-.152f},LAMPLIGHT);
        floorDiamond(p.x,p.y+.052f,p.z,.521f,.451f,LAMPLIGHT);
    }
    return p;
}
static void onTheFloor(const Game *g, int who,V pos,float face) {
    const Save *p=&g->p;
    ++stats.actors;
    if (g->yard.mode==YARD_RETURN)
        contact(DRILL_YARD,pos.x,pos.z,.289f,.238f,115);
    else if (g->yard.bout || g->page == ESCORT_PAGE)
        contact(DRILL_YARD,pos.x,pos.z,.46f,.38f,150);
    else
        floorDiamond(pos.x,pos.y+.071f,pos.z,.393f,.312f,NIGHT_BEAM);
    if (who==3) {
        villager(g,DOT,pos,face,3.2f);
        return;
    }
    static Game actor;
    bool own=who==2;
    actor.page=YARD_PAGE;
    actor.p=(Save){.area=DRILL_YARD,.hp=100,.x=pos.x,.z=pos.z,.yaw=face,
        .skin=own?p->skin:who?3:1,.hair=own?p->hair:who?1:3,.style=own?p->style:2,
        .features=own?p->features:4,.coat=own?p->coat:who?5:3,
        .outfit=own?p->outfit:who?MOTH_COAT:BERRY_COAT};
    if(own)
        actor.p.stitching=p->stitching;
    actor.yard=g->yard;
    if (g->page == ESCORT_PAGE) {
        const Escort *e = &g->escort;
        actor.yard = (Yard){.mode=YARD_FLOOR, .bout=true, .blocking=e->guard || e->propped,
                            .swing=e->swing, .stun=e->sting, .stride=e->moving ? .84f : .0f,
                            .pace=e->age*.44f, .fit=swordGrip(p), .time=g->poseTime};
        if (e->relief.time) {
            actor.yard.bout = e->armed;
            actor.yard.blocking = e->armed && e->relief.reach && !e->relief.slipped;
            if (!e->armed) {
                int remaining = e->relief.side * HANDLE_REACH - e->relief.step;
                actor.yard.stepping = abs(remaining) % HANDLE_REACH * 10 / HANDLE_REACH;
            }
            actor.yard.stride = e->relief.step == e->relief.side * HANDLE_REACH ? 0 : .84f;
            actor.yard.pace = e->relief.step * .44f;
        }
    }
    actor.yard.actor=who;
    actor.opt=g->opt;
    actor.poseTime=actor.yard.time;
    actor.tick=g->tick;
    traveler(&actor,pos,face);
}
void escortPerson(const Game *g, V pos, float face) {
    onTheFloor(g, 2, pos, face);
}

static void yardLight(V p, int age) {
    float t = .04f*sinf(age*.19f);
#if defined(__APPLE__)
    dfFXLight(p.x,p.y+.36f,p.z,3.66f,LAMPLIGHT,1.12f+t);
    dfFXFlare(p.x,p.y+.41f,p.z,.64f+t,LAMPLIGHT,.48f);
#endif
    taper(p.x,p.y,p.z,.26f,.29f,.07f,8,NIGHT_BEAM);
    taper(p.x,p.y+.07f,p.z,.22f,.25f,.27f,8,LAMPLIGHT);
    taper(p.x,p.y+.34f,p.z,.29f,.17f,.08f,8,0xfd8029);
    taper(p.x,p.y+.42f,p.z,.165f,.01f,.29f+t,6,SNOW_DROP);
}
static void carryLight(const Yard *y, V a, V b) {
    // A separate handle on each side. Interpolate the light along
    // with both feet. It's safe to switch walkers in either order.
    a.y+=.94f;
    b.y+=.94f;
    float tilt = y->brace ? 0 : .09f*y->load;
    a.y-=tilt;
    b.y+=tilt;
    V middle = {(a.x+b.x)*.5f, (a.y+b.y)*.5f, (a.z+b.z)*.5f};
    limb(a, middle, .052f, .052f, 5, MOON_BLUE);
    limb(middle, b, .052f, .052f, 5, LAMPLIGHT);
    limb(middle, (V){middle.x,middle.y-.25f,middle.z}, .025f, .025f, 4, NIGHT_BEAM);
    middle.y-=.77f;
    yardLight(middle, y->time);
}
static void mat(const Game *g) {
    const Yard *y=&g->yard;
    const YardRival *r=y->rival+y->active;
    challenge(y);
    if (y->lit) {
        // The two lamps stay put after the guard. Only the side that
        // Dot needs help with gets a ring.
        for (int sign=-1; sign<=1; sign+=2)
            yardLight((V){sign*1.7f,.11f,-1.38f},y->time+7*sign);
        if (y->traded || y->protect)
            chalk(y,3,lampSide(y),0,1.12f,catchTheWick(y) ? SNOW_DROP : LAMPLIGHT);
    }
    chalk(y,2,y->x,y->z,.617f,MOON_BLUE);
    chalk(y,y->active,r->x,r->z,.646f,r->mode==PINNED_STEP || r->mode==CATCH_BREATH?MOON_BLUE:LAMPLIGHT);
    for(int i=0;i<SPARRING_PARTS;i++) {
        const YardRival *other=y->rival+i;
        if (other->mode!=BENCHED)
            onTheFloor(g,i,(V){other->x,.067f,other->z},other->face);
    }
    onTheFloor(g,2,(V){y->x,.069f,y->z},y->face);
    const YardRival *side=y->rival+(y->active^1);
    if (side->mode!=GUARD_SWAP)
        side=r;
    onTheFloor(g,3,(V){y->dotX,.068f,y->dotZ},atan2f(side->x-y->dotX,side->z-y->dotZ));
}
void drillHall(const Game *g) {
    ++stats.actors;
    supperCart(7.66f, -4.1f, 0, 1);
    visitor(g,DOT,(V){-1.574f,.02f,-4.631f},.64f,3.11f,false);
    handles(0,false);
    bench(g,g->p.trials/FITTING & 3);
    if (hammerOpen(&g->p))
        hammerRail(g);
}
bool drillCamera(const Game *g) {
    if (g->page == ESCORT_PAGE && g->p.area == DRILL_YARD && !g->escort.portrait) {
        if (g->escort.mode >= CART_WALK && g->escort.mode <= CART_RESULT) {
            if (g->escort.relief.time)
                frameYard((V){0,4.77f,-5.8f},(V){0,.614f,-.53f});
            else if (g->escort.armed) {
                float z = cartPosition(&g->escort);
                frameYard((V){0,8.59f,z-5.97f},(V){0,.46f,z-.68f});
            } else
                frameYard((V){0,9.46f,-4.42f},(V){0,.26f,-.81f});
            escortScene(g);
        } else {
            frameYard((V){4.35f,2.717f,-6.02f},(V){7.6f,1.1f,-4.01f});
            supperCart(7.66f, -4.1f, 0, 1);
        }
        handles(0,false);
        bench(g, swordGrip(&g->p));
        return true;
    }
    if (g->page!=YARD_PAGE || g->p.area!=DRILL_YARD)
        return false;
    const Yard *y=&g->yard;
    bool floor=y->mode==YARD_FLOOR || y->mode==YARD_RESULT || y->mode==YARD_PAUSE;
    float swing=y->mode==YARD_RETURN?bellSwing(y->time):0;
    if (floor && y->bout) {
        frameYard((V){0,8.91f,-7.75f},(V){0,.376f,-.536f});
        mat(g);
    } else if (floor) {
        frameYard((V){0,9.936f,-4.914f},(V){0,.424f,-.151f});
        paths(y);
        V feet[2];
        for(int k=0;k<2;k++) {
            float look;
            feet[k]=piece(y,k,&look);
            onTheFloor(g,k+2,feet[k],look);
        }
        if (y->lit)
            carryLight(y, feet[0], feet[1]);
    } else if (y->mode==YARD_BENCH || y->mode==YARD_BUY)
        frameYard((V){-6.401f,2.713f,-.46f},(V){-7.402f,1.008f,-.485f});
    else if (y->mode==YARD_RETURN) {
        frameYard((V){0,1.826f,1.56f},(V){0,.539f,7.611f});
        onTheFloor(g,2,(V){-1.242f,.472f,7.093f},1.88f);
        onTheFloor(g,3,(V){1.242f,.472f,7.093f},-1.88f);
    } else
        frameYard((V){1.167f,3.366f,-7.148f},(V){-.94f,.945f,-.349f});
    handles(swing,y->mode==YARD_RETURN);
    bench(g,y->fit);
    return true;
}
