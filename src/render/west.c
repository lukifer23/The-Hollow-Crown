#if defined(__APPLE__)
#include "DFInterior.h"
#endif
#include "city.h"
#include "dungeon.h"
#include "joinery.h"
#include "thicket.h"

// The west window looks back across the roofs towards the still clock.
// A miniature skyline is set into the deep reveal. Its panes light up
// separately, including the lamp which can be seen from the square.
enum { NIGHT_BLUE = 0x233755, BERRY_RED = 0xb74847, TEA_BLUE = 0x447481,
       CREAM_WAX = 0xffe8a1, PARCHMENT = 0xffe0a6, DESK_EDGE = 0x5d3540,
       MARIGOLD = 0xffb248, JADE_TILE = 0x356663 };
static const Color lamps[] = {0xffab40, 0x92f5e4, 0xff94aa};
static const Color bolts[] = {0xa33246, 0x216b7f, 0x4d793d};
static void writeOn(float x, float y, float z, float width) {
    box3(x,y,z,width,.021f,.28f,PARCHMENT);
    for (int i = 0; i < 5; ++i)
        box3(x,y+.024f,z+.173f-.064f*i,width*(i==4?.48f:.75f),.01f,.009f,DESK_EDGE);
    taper(x+.6f*width,y+.024f,z-.19f,.06f,.066f,.024f,8,BERRY_RED);
}
static void chest(float x, float z, float w, float d) {
    legs(x,z,w-.14f,d-.15f,.82f,OAKDARK);
    box3(x,.53f,z,w-.051f,.32f,d-.05f,OAK);
    box3(x,.85f,z,w,.092f,d,HONEYPINE);
    for (int i = -1; i <= 1; ++i)
        box3(x+.6f*w*i,.563f,z-d,.26f*w,.226f,.023f,DESK_EDGE);
}
static void cup(float x, float y, float z, Color c) {
    taper(x,y,z,.186f,.2f,.028f,9,c);
    taper(x,y+.03f,z,.108f,.15f,.19f,10,LINEN);
    taper(x,y+.22f,z,.114f,.119f,.008f,10,0x743721);
    limb((V){x+.145f,y+.161f,z},(V){x+.214f,y+.135f,z},.024f,.023f,5,BRASSY);
    limb((V){x+.214f,y+.135f,z},(V){x+.109f,y+.075f,z},.023f,.024f,5,BRASSY);
}
static void star(V c, float r, Color tone) {
    // A five-pointed star with a real hole. The light comes through it.
    V a = {c.x,c.y+r,c.z};
    for (int i=1;i<=10;i++) {
        float angle=i*PI/5.f, l=(i&1)?.57f:1.f;
        V b={c.x+r*l*sinf(angle),c.y+r*l*cosf(angle),c.z};
        V aa={c.x+(a.x-c.x)*.52f,c.y+(a.y-c.y)*.52f,c.z};
        V bb={c.x+(b.x-c.x)*.52f,c.y+(b.y-c.y)*.52f,c.z};
        quad(a,b,bb,aa,tone);
        a=b;
    }
}
static void shelfClock(float x,float z) {
    box3(x,0,z,.705f,.192f,.546f,DESK_EDGE);
    box3(x,.19f,z,.64f,1.51f,.484f,OAK);
    box3(x,.36f,z-.475f,.523f,1.19f,.023f,NIGHT_BLUE);
    box3(x,1.52f,z,.779f,.14f,.57f,BRASSY);
    box3(x,1.66f,z,.747f,1.329f,.53f,DESK_EDGE);
    box3(x,2.993f,z,.813f,.11f,.583f,HONEYPINE);
    box3(x,3.101f,z,.664f,.08f,.526f,DESK_EDGE);
    for (int side=-1;side<=1;side+=2) {
        taper(x+side*.603f,.233f,z-.454f,.074f,.088f,1.275f,6,HONEYPINE);
        taper(x+side*.62f,3.18f,z,.11f,.031f,.28f,6,BRASSY);
    }
    limb((V){x,2.317f,z-.52f},(V){x,2.317f,z-.582f},.671f,.655f,32,BRASSY);
    limb((V){x,2.317f,z-.585f},(V){x,2.317f,z-.612f},.624f,.623f,32,NIGHT_BLUE);
    for(int i=0;i<12;i++) {
        float a=i*PI/6, u=sinf(a), v=cosf(a);
        limb((V){x+u*.508f,2.317f+v*.508f,z-.625f},(V){x+u*.58f,2.317f+v*.58f,z-.625f},
             i%3?.013f:.026f,i%3?.021f:.039f,4,CREAM_WAX);
    }
}
static void kitchen(void) {
    box3(6.28f,0,-2.75f,.607f,4.84f,1.16f,0x914639);
    box3(5.976f,.036f,-2.75f,.836f,.24f,1.227f,NIGHT_BLUE);
    box3(5.666f,.28f,-2.75f,.053f,1.496f,1.f,0x381c29);
    for (int i=0;i<6;i++)
        for (int j=-1;j<=1;j+=2)
            box3(5.598f,.28f+.3f*i,-2.75f+j,.213f,.274f,.188f,i%2?JADE_TILE:0x60897b);
    box3(5.71f,1.93f,-2.75f,.41f,.146f,1.279f,HONEYPINE);
    for (int i=-1;i<=1;i++)
        jar((V){5.55f,2.077f,-2.75f+i*.687f},.175f,i?.427f:.309f,i?TEA_BLUE:BRASSY);
    for (int i=0;i<5;i++)
        box3(5.43f,.302f,-3.269f+i*.258f,.176f,.174f,.093f,OAKDARK);
    taper(5.491f,1.033f,-2.707f,.31f,.23f,.39f,10,0x576c70);
    taper(5.491f,1.426f,-2.707f,.265f,.06f,.093f,9,HONEYPINE);
    limb((V){5.32f,1.18f,-2.67f},(V){5.038f,1.4f,-2.468f},.14f,.096f,6,BRASSY);
    for(int s=-1;s<=1;s+=2)
        limb((V){5.491f,1.32f,-2.707f+s*.242f},(V){5.49f,1.69f,-2.707f},.033f,.047f,5,INKY);
}
static void highWindow(void) {
    float z=6.83f;
#if defined(__APPLE__)
    // Between the sky panel and the distant roofs in cityLights.
    dfInteriorWindow(0,1.26f,z-.124f,0,-1,2.08f,2.72f,DFRectangular,0x97bee5);
#endif
    box3(0,1.24f,z,2.227f,2.736f,.059f,NIGHT_BLUE);
    for(int k=-1;k<=1;k+=2) {
        box3(k*2.21f,1.205f,z-.19f,.126f,2.88f,.135f,OAKDARK);
        for(int j=0;j<4;j++) {
            float r=2.357f+j*.098f;
            box3(k*r,1.18f,z-.08f,.071f,2.874f,.12f,j%2?BERRY_RED:0x8a2637);
        }
        box3(k*2.475f,2.28f,z-.085f,.234f,.086f,.128f,BRASSY);
    }
    box3(0,1.12f,z-.17f,2.516f,.139f,.294f,HONEYPINE);
    box3(0,4.08f,z-.13f,2.806f,.174f,.226f,DESK_EDGE);
    for(int i=-1;i<=1;i++)
        box3(i*1.114f,1.24f,z-.33f,.054f,2.912f,.044f,OAKDARK);
    box3(0,3.106f,z-.334f,2.273f,.069f,.048f,OAKDARK);
    chest(0,5.62f,1.46f,.643f);
    box3(.014f,.945f,5.56f,.64f,.036f,.414f,TEA_BLUE);
    writeOn(.027f,.987f,5.524f,.326f);
    jar((V){.917f,.944f,5.705f},.106f,.179f,INKY);
    limb((V){.917f,1.068f,5.705f},(V){1.227f,1.628f,5.766f},.018f,.051f,5,LINEN);
}
void westRoom(void) {
    Decor decor={0xf0c791,0x427274,DESK_EDGE,0xa65e3c};
    roomShell(&decor,7,7);
    doorway2(7,7,WEST_ROOM);
    Face way=inside(SOUTH_WALL,7,7);
    painting(&way,-3.1f,1.72f,.58f,.74f,1,HONEYPINE);
    painting(&way,-4.75f,1.86f,.44f,.56f,2,BRASSY);
    painting(&way,4.55f,1.78f,.62f,.78f,0,DESK_EDGE);
    highWindow();
    shelfClock(4.23f,5.35f);
    kitchen();
    // A narrow built-in bed under a peaked canopy.
    box3(-5.21f,0,2.84f,.927f,.532f,1.849f,OAKDARK);
    box3(-5.21f,.528f,2.84f,.903f,.193f,1.834f,LINEN);
    box3(-5.21f,.72f,4.162f,.66f,.171f,.327f,PARCHMENT);
    for(int s=-1;s<=1;s+=2){
        for(int t=-1;t<=1;t+=2) {
            taper(-5.21f+s*.92f,0,2.84f+t*1.84f,.079f,.074f,2.36f,6,HONEYPINE);
            ball((V){-5.21f+s*.92f,2.425f,2.84f+t*1.84f},.102f,BRASSY);
        }
        box3(-5.21f+s*.915f,2.224f,2.84f,.095f,.133f,1.84f,DESK_EDGE);
        box3(-5.21f,2.227f,2.84f+s*1.84f,.91f,.127f,.092f,DESK_EDGE);
    }
    box3(-5.967f,0,-3.35f,.629f,1.067f,1.203f,OAK);
    box3(-5.967f,1.068f,-3.35f,.692f,.141f,1.235f,BRASSY);
    for(int i=0;i<3;i++){
        box3(-5.29f,.091f+i*.31f,-3.35f,.054f,.26f,1.09f,DESK_EDGE);
        ball((V){-5.225f,.211f+i*.31f,-3.35f},.066f,BRASSY);
        box3(-5.914f,1.212f+.164f*i,-3.638f,.396f,.157f,.672f,bolts[i]);
    }
    rug(0,-.283f,2.38f,TEA_BLUE,CREAM_WAX);
    taper(.13f,.062f,-.28f,.393f,.214f,.75f,8,OAKDARK);
    taper(.13f,.815f,-.28f,.854f,.914f,.123f,16,HONEYPINE);
    cup(.616f,.942f,-.516f,TEA_BLUE);
    legs(-1.65f,-.306f,.29f,.263f,.452f,OAKDARK);
    box3(-1.65f,.424f,-.306f,.397f,.105f,.349f,OAK);
    box3(-1.996f,.51f,-.306f,.05f,.68f,.344f,DESK_EDGE);
    box3(-1.936f,.91f,-.306f,.067f,.215f,.31f,HONEYPINE);
}

static void cityLights(const Save *p, Color lamp) {
    const float z=6.733f;
    float daytime = .51f+.49f*cosf((localMinute(p)-720)*PI/720);
    if (!(p->table & DAWN_CAME))
        daytime *= .44f;
    Color evening=blend(0x51528c,0x91d2db,daytime);
    int first=nv;
    box3(0,1.257f,z,2.142f,2.723f,.013f,evening);
    aglow(first);
    for (int i=-4;i<=4;i++) {
        float x=.47f*i,y=1.728f+.7f*speck(20+i);
        float rise=.361f+.52f*speck(30+i);
        Color tone=i%2?0x796279:0x58536c;
        quad((V){x-.231f,1.27f,z-.042f},(V){x+.231f,1.27f,z-.042f},
             (V){x+.231f,y,z-.042f},(V){x-.231f,y,z-.042f},tone);
        tri((V){x-.251f,y,z-.056f}, (V){x+.251f,y,z-.056f}, (V){x,y+rise,z-.056f},i%2?0x373856:0x49344b);
        first=nv;
        for(int j=-1;j<=1;j+=2)
            box3(x+j*.096f,y-.196f,z-.076f,.047f,.137f,.009f,(i+j)%3?CREAM_WAX:evening);
        aglow(first);
    }
    // From upstairs, the roof with the crooked chimney and the clock face.
    box3(.617f,1.3f,6.629f,.281f,1.332f,.036f,NIGHT_BLUE);
    tri((V){.26f,2.632f,6.573f},(V){.96f,2.632f,6.573f},(V){.573f,3.768f,6.573f},DESK_EDGE);
    first=nv;
    limb((V){.613f,2.36f,6.584f},(V){.613f,2.36f,6.549f},.2f,.19f,12,CREAM_WAX);
    aglow(first);
    limb((V){.613f,2.36f,6.53f},(V){.542f,2.49f,6.53f},.021f,.015f,5,NIGHT_BLUE);
    limb((V){.613f,2.36f,6.516f},(V){.604f,2.463f,6.516f},.021f,.015f,5,NIGHT_BLUE);
    // A lantern fixed to the sill. Its shape changes with the shade.
    taper(-1.049f,1.26f,6.365f,.243f,.165f,.111f,7,DESK_EDGE);
    first=nv;
    taper(-1.049f,1.378f,6.365f,lamp==lamps[1]?.138f:.233f,lamp==lamps[0]?.153f:.241f,.468f,
          lamp==lamps[2]?5:8,lamp);
    aglow(first);
    taper(-1.049f,1.85f,6.365f,.257f,.068f,.173f,7,BRASSY);
}
static void quilt(int choice) {
    const float x=-5.21f,z=2.413f;
    Color cloth=bolts[choice];
    box3(x,.726f,z,.899f,.119f,1.29f,cloth);
    box3(x,.846f,z+1.153f,.882f,.035f,.134f,LINEN);
    box3(x+.875f,.409f,z,.064f,.378f,1.29f,cloth);
    box3(x+.908f,.451f,z,.034f,.079f,1.28f,LINEN);
    for(int j=-1;j<=1;j++) {
        float c=z+.674f*j;
        for(int i=-1;i<=1;i++) {
            float u=x+i*.52f;
            float r=choice==2?.211f:.173f;
            Color stitch=(i+j)%2?PARCHMENT:MARIGOLD;
            if (choice==0) {
                quad((V){u-r,.86f,c},(V){u,.86f,c+r},(V){u+r,.86f,c},(V){u,.86f,c-r},stitch);
            } else if(choice==1) {
                tri((V){u-r,.86f,c-r},(V){u,.86f,c+r},(V){u+r,.86f,c-r},stitch);
            } else {
                for(int k=-1;k<=1;k+=2)
                    tri((V){u,.86f,c-r},(V){u+k*r,.86f,c},(V){u+k*.061f,.86f,c+r},stitch);
            }
        }
        box3(x,.862f,c-.329f,.882f,.018f,.023f,DESK_EDGE);
    }
    for (int k=-1;k<=1;k+=2)
        box3(x+.916f*k,1.087f,4.36f,.078f,1.132f,.334f,cloth);
}
static void movingClock(const Game *g) {
    const FileView *f=&g->file;
    const Save *p=&g->p;
    float x=4.23f,t=g->poseTime*DT;
    bool set=(g->page==CASE_PAGE && f->kind==PALACE_FILE && f->mode==FILE_DIAL);
    bool open=(p->minuteCase & (CASE_NOTE<<BRASS_STAR))!=0;
    float m=localMinute(p);
    float hour=open?m/60.f:set?f->point: (int)(p->minuteCase/MINUTE_HOUR&15);
    float hand=open?m/5.f:set?f->step: (int)(p->minuteCase/MINUTE_HAND&15);
    for(int i=0;i<2;i++) {
        float a=(i?hand:hour)*PI/6, r=i?.494f:.346f;
        float z=4.682f-i*.072f;
        V end={x+r*sinf(a),2.317f+r*cosf(a),z};
        int first=nv;
        Color c=i?0x8af8f5:MARIGOLD;
        limb((V){x,2.317f,z},end,i?.019f:.061f,i?.011f:.044f,5,c);
        if(i)
            ball(end,.043f,c);
        if(set && f->row==i && !open)
            aglow(first);
    }
    ball((V){x,2.317f,4.55f},.074f,BRASSY);
    float swing=open?.273f*sinf(t*3.14f):0;
    limb((V){x,1.57f,4.77f},(V){x+swing,.732f,4.77f},.036f,.034f,6,HONEYPINE);
    limb((V){x+swing,.735f,4.763f},(V){x+swing,.735f,4.636f},.175f,.172f,12,BRASSY);
    star((V){x,2.828f,4.687f},.109f,BRASSY);
}
static void key(V at) {
    star(at,.247f,BRASSY);
    limb((V){at.x+.161f,at.y,at.z},(V){at.x+.978f,at.y,at.z},.043f,.054f,7,BRASSY);
    for(int i=0;i<3;i++)
        box3(at.x+.683f+i*.117f,at.y-(i==1?.102f:.177f),at.z,.037f,i==1?.092f:.174f,.032f,BRASSY);
}
// Upright on the kitchen chair, tracking the long hand with one paw.
// Same grey coat, white toes and white tail tip as the cat on the quay.
static void clockWatcher(float t) {
    const Color fur=0x8d90a6, white=0xe7e5ef, dark=0x373348;
    const float turn=2.29f;
    Stand q={{-1.622f,.534f,-.275f},sinf(turn),cosf(turn),.91f,1};
    float lift=fmaxf(0,sinf(.78f*t));
    lift=lift*lift*lift;
    part(&q,(V){0,.041f,-.08f},(V){0,.294f,-.049f},.227f,.245f,9,fur);
    part(&q,(V){0,.267f,-.042f},(V){0,.516f,.046f},.226f,.158f,9,fur);
    part(&q,(V){0,.32f,.101f},(V){0,.48f,.169f},.096f,.097f,7,white);
    for (int s=-1; s<=1; s+=2) {
        float paw=s>0 ? lift : 0;
        V foot={s*.113f,.055f+.31f*paw,.208f+.172f*paw};
        part(&q,(V){s*.131f,.404f,.066f},foot,.077f,.064f,7,fur);
        part(&q,foot,(V){foot.x,foot.y+.019f*paw,foot.z+.081f},.067f,.045f,7,white);
    }
    float angle=turn+.14f*sinf(3.14f*t);
    Stand head={in(&q,0,.573f+.017f*cosf(1.57f*t),.091f),sinf(angle),cosf(angle),q.k,1};
    part(&head,(V){0,0,-.147f},(V){0,.012f,.085f},.164f,.201f,9,fur);
    part(&head,(V){0,.012f,.085f},(V){0,-.018f,.176f},.201f,.123f,9,fur);
    for (int s=-1;s<=1;s+=2) {
        part(&head,(V){s*.119f,.125f,.028f},(V){s*.181f,.297f,.016f},.092f,.009f,4,fur);
        part(&head,(V){s*.139f,.167f,.096f},(V){s*.173f,.263f,.049f},.042f,.006f,4,0xca8378);
        part(&head,(V){s*.05f,-.061f,.162f},(V){s*.044f,-.047f,.214f},.068f,.042f,6,white);
    }
    eyes(&head,.092f,.045f,.169f,.036f,0xe8c663);
    eyes(&head,.092f,.044f,.199f,.017f,dark);
    part(&head,(V){0,-.023f,.189f},(V){0,-.028f,.237f},.044f,.021f,4,dark);
    V tip={-.139f,.112f,-.146f};
    for (int i=1;i<=9;i++) {
        float a=2.79f+i*.294f;
        V next={.318f*sinf(a),.08f+(i>6?.024f*(i-6)*fabsf(sinf(t)):0),.322f*cosf(a)};
        part(&q,tip,next,.052f,.049f,6,i>7 ? white : fur);
        tip=next;
    }
}
static void tea(const Game *g) {
    int id=westGuest(&g->p);
    float t=g->poseTime*DT;
    if(id) {
        cup(-.326f,.942f,-.239f,BERRY_RED);
        if (id==4)
            clockWatcher(t);
        else {
            static const Guest guests[]={{4,1,3,5,2,LAMP_CAPE|SITTING_DOWN},
                {1,3,2,2,3,SMITH_APRON|SITTING_DOWN},{3,2,1,1,4,WARDEN_SASH|SITTING_DOWN}};
            figure(g,guests[id-1],(V){-1.644f,.049f,-.306f},PI/2,0, (int[]){51,53,57}[id-1]);
        }
    }
    if(g->page==CASE_PAGE && g->file.kind==PALACE_FILE && g->file.mode==FILE_VISIT) {
        const Save *p=&g->p;
        Guest traveler={p->hair,p->skin,p->style,p->coat,p->features,p->outfit|SITTING_DOWN};
        box3(1.894f,.391f,-.264f,.431f,.09f,.375f,HONEYPINE);
        legs(1.894f,-.264f,.364f,.305f,.399f,OAKDARK);
        figure(g,traveler,(V){1.894f,0,-.264f},-PI/2,0,27);
    }
    for(int i=0;i<3;i++)
        taper(.129f,.946f+.062f*i,-.18f+i*.032f,.153f,.138f,.056f,6,i==1?DESK_EDGE:MARIGOLD);
    steam(.616f,1.154f,-.513f,t,.123f);
}
void westScene(const Game *g) {
    const FileView *f=&g->file;
    bool preview=g->page==CASE_PAGE && f->kind==PALACE_FILE && f->mode==FILE_ROOM;
    Color lamp=lamps[preview?f->point:westLamp(&g->p)];
    cityLights(&g->p,lamp);
    quilt(preview?f->step:westCloth(&g->p));
    movingClock(g);
    if(g->p.minuteCase & (CASE_NOTE<<BRASS_STAR))
    {
        box3(.133f,.946f,5.997f,.761f,.092f,.164f,DESK_EDGE);
        for (int i=-1;i<=1;i+=2)
            taper(.13f+i*.275f,1.038f,5.979f,.039f,.03f,.245f,6,HONEYPINE);
        key((V){-.247f,1.275f,5.967f});
    }
    tea(g);
    for(int i=0;i<5;i++) {
        int first=nv;
        float x=5.445f,z=-3.262f+.257f*i;
        taper(x,.447f,z,.141f,.018f,.332f+.117f*sinf(g->poseTime*.132f+i),6,i%2?0xff8936:MARIGOLD);
        aglow(first);
    }
    steam(5.016f,1.411f,-2.453f,g->poseTime*DT,.268f);
    glowPool(WEST_ROOM,4.726f,-2.746f,2.563f,138,MARIGOLD);
    glowPool(WEST_ROOM,-1.073f,4.657f,2.234f,115,lamp);
}

// The four samples each have a physical address. Keep the approach clear.
// Wall pieces sit behind the point where the visitor stands.
static void evidence(int site) {
    if(site==WEST_CUFF) {
        V at={-11.187f,1.314f,-12.26f};
        box3(at.x-.16f,.773f,at.z,.116f,1.233f,.651f,OAKDARK);
        box3(at.x,1.102f,at.z,.076f,.755f,.569f,NIGHT_BLUE);
        box3(at.x+.04f,1.039f,at.z,.091f,.125f,.567f,BERRY_RED);
        for(int i=-2;i<=2;i++) {
            float z=at.z+.195f*i;
            limb((V){at.x+.089f,1.415f,z},(V){at.x+.159f,1.415f,z},.072f,.067f,8,BRASSY);
        }
    } else if(site==BALLOON_TAG) {
        float x=5.4f,z=8.31f;
        box3(x,.946f,z,.388f,.547f,.036f,PARCHMENT);
        for(int i=0;i<3;i++)
            box3(x,1.031f+i*.084f,z+.039f,.276f,.018f,.014f,DESK_EDGE);
        box3(x,1.05f,z-.054f,.425f,.493f,.031f,OAKDARK);
        ball((V){x,1.362f,z+.041f},.094f,BERRY_RED);
        limb((V){x,1.348f,z+.058f},(V){x-.055f,1.214f,z+.053f},.015f,.012f,4,DESK_EDGE);
    } else if(site==SHIFT_SLATE) {
        // The backboard is fixed to the first right-hand pillar.
        float z = -10.441f;
        box3(7.4f,.711f,z-.12f,.31f,1.228f,.115f,OAKDARK);
        box3(7.4f,.711f,z,.654f,1.228f,.065f,DESK_EDGE);
        box3(7.4f,.795f,z+.071f,.593f,1.031f,.023f,NIGHT_BLUE);
        for(int i=0;i<3;i++) {
            float y=1.54f-.284f*i;
            box3(7.277f,y,z+.103f,.268f+.043f*i,.031f,.018f,LINEN);
            int marks = (int[]){2,7,9}[i];
            for (int k=0; k<marks; ++k)
                box3(7.849f-.051f*(k%3),y+.061f-.051f*(k/3),z+.112f,.017f,.034f,.021f,BRASSY);
        }
    } else {
        // The mint used to leave a receipt on top of every deposit.
        // A brass letter tray on the north face of the left pillar.
        float x=-7.4f,z=5.56f;
        box3(x,.673f,z-.121f,.362f,.237f,.076f,DESK_EDGE);
        box3(x,.843f,z,.49f,.094f,.188f,BRASSY);
        for(int i=-1; i<=1; i+=2) {
            box3(x+.464f*i,.928f,z,.029f,.166f,.182f,BRASSY);
            limb((V){x+.327f*i,.669f,z-.17f},(V){x+.327f*i,.86f,z+.128f},.031f,.031f,5,BRASSY);
        }
        for (int i=0; i<3; ++i) {
            float y=.94f+i*.032f, mid=x+.049f*(i%2);
            box3(mid,y,z,.354f,.019f,.168f,PARCHMENT);
            for(int j=0;j<4;++j)
                box3(mid+.028f,y+.02f,z-.085f+.052f*j,.214f-j*.028f,.008f,.009f,DESK_EDGE);
            taper(mid-.255f,y+.019f,z+.036f,.045f,.049f,.014f,8,BERRY_RED);
        }
        box3(x,.942f,z+.18f,.443f,.051f,.018f,BRASSY);
    }
}
static void entrance(const Game *g) {
    unsigned k=g->p.minuteCase;
    Color color=lamps[westLamp(&g->p)];
    const Face wall={-13.436f,.4f,1,0};
    int first=nv;
    lancet(&wall,0,3.235f,.147f,.41f,.797f,true,color);
    aglow(first);
    plate(&wall,0,3.206f,.192f,.041f,1.176f,DESK_EDGE);
    plate(&wall,0,3.655f,.184f,.416f,.059f,DESK_EDGE);
    glowPool(KINGS_REST,-12.845f,.4f,2.083f,102,color);
    V c={-13.23f,1.329f,.4f};
    for(int i=0;i<5;i++) {
        float a=i*2*PI/5;
        tri(c,(V){c.x,c.y+.245f*cosf(a),c.z+.245f*sinf(a)},
            (V){c.x,c.y+.151f*cosf(a+2.33f),c.z+.151f*sinf(a+2.33f)},BRASSY);
    }
    if (!(k&MINUTE_DONE))
        return;
    slab(&wall,0,2.075f,.237f,.807f,.284f,.049f,DESK_EDGE);
    plate(&wall,0,2.097f,.29f,.773f,.244f,BRASSY);
    if(k&SIGN_BY_NAME) {
        V end={-13.066f,2.884f,.76f+.129f*sinf(g->poseTime*.033f)};
        limb((V){-13.15f,2.193f,.84f},end,.012f,.009f,4,LINEN);
        ball(end,.228f,0xcf3843);
        ball((V){end.x+.135f,end.y+.134f,end.z+.092f},.044f,0xffc5a6);
        for(int i=-2;i<=2;i++)
            plate(&wall,.162f*i,2.151f,.312f,.044f,.149f,DESK_EDGE);
    } else {
        for(int i=-1;i<=1;i++) {
            float z=.4f+i*.445f;
            box3(-13.203f,3.06f,z,.175f,.06f,.225f,OAK);
            cup(-13.16f,3.123f,z,TEA_BLUE);
            plate(&wall,i*.351f,2.174f,.307f,.137f,.071f,DESK_EDGE);
        }
    }
}
void westSquare(const Game *g) {
    if(!minuteOpen(&g->p))
        return;
    if(inView(-13.4f,.4f,4))
        entrance(g);
    if(g->p.minuteCase) {
        if(inView(-11.187f,-12.26f,2))
            evidence(WEST_CUFF);
        if(inView(5.4f,8.31f,2))
            evidence(BALLOON_TAG);
    }
}
void westHall(const Game *g) {
    if(g->p.minuteCase) {
        if(inView(-7.4f,5.56f,2))
            evidence(MINT_TRAY);
        if(inView(7.4f,-10.44f,2))
            evidence(SHIFT_SLATE);
    }
}

static void lookFrom(V from,V to) {
    eye=from;
    yaw=atan2f(to.x-from.x,to.z-from.z);
    pitch=atan2f(from.y-to.y,dist(to.x-from.x,to.z-from.z));
    setSightline();
}
bool westCamera(const Game *g) {
    if(g->page==TALK && g->dialog>=MINT_TRAY && g->dialog<=BALLOON_TAG) {
        switch(g->dialog) {
        case MINT_TRAY:
            lookFrom((V){-7.323f,2.231f,6.62f},(V){-7.4f,.881f,5.556f});
            break;
        case SHIFT_SLATE:
            lookFrom((V){7.233f,1.54f,-8.489f},(V){7.4f,1.061f,-10.339f});
            break;
        case BALLOON_TAG:
            lookFrom((V){5.458f,1.55f,9.648f},(V){5.401f,1.088f,8.31f});
            break;
        default:
            lookFrom((V){-9.488f,1.545f,-12.43f},(V){-11.102f,1.192f,-12.26f});
            break;
        }
        evidence(g->dialog);
        return true;
    }
    if(g->p.area!=WEST_ROOM || g->page!=CASE_PAGE || g->file.kind!=PALACE_FILE || g->file.fromBook)
        return false;
    switch(g->file.mode) {
    case FILE_DIAL:
        lookFrom((V){4.939f,2.317f,2.101f},(V){4.939f,2.317f,4.732f});
        break;
    case FILE_ROOM:
        lookFrom((V){-2.109f,2.423f,-1.986f},(V){-3.169f,.634f,4.375f});
        break;
    case FILE_VISIT: case FILE_TEA:
        lookFrom((V){.21f,1.823f,-4.62f},(V){-.031f,.292f,-.312f});
        break;
    case FILE_START:
        lookFrom((V){-.796f,2.034f,-4.757f},(V){-.26f,.62f,5.112f});
        break;
    default:
        lookFrom((V){-.183f,2.061f,3.456f},(V){.015f,.721f,5.89f});
        break;
    }
    westScene(g);
    return true;
}
