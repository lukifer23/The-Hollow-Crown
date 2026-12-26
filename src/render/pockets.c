#include "dungeon.h"
#include "pelt.h"
#include "joinery.h"

// Bobbin made him out of a coat with a pocket in it. The foot with a sole is
// the only one which doesn't make a round track.
enum { FOX_FELT=0xd04924, APRICOT=0xf5832a, TOE=0x492033, MUSLIN=0xffedbd, KEY=0xffb535,
       BUTTON=0x2e1927, RAG=0xa72f3e };

static void clockFox(const Game *g, V at, float yaw_, float t, bool tail) {
    const Braid *b=&g->braid;
    unsigned k=g->p.braid;
    bool call=g->page==BRAID_PAGE && b->mode==RACK_CALL && !b->moves && b->answer<FOX_BEAT*FOX_TAPS;
    float lift=call ? sinf(PI*(b->answer%FOX_BEAT)/FOX_BEAT) : 0;
    lift*=lift;
    int ear=call ? foxCall(hidAgain(k), b->answer/FOX_BEAT) : 0;
    float bob=.024f*sinf(t*2.3f);
    Frame f=stood(at,yaw_,1);
    float old=detail;
    detail=1;
    bead(&f,(V){0,.355f+bob,0},(V){.243f,.286f,.241f},9,FOX_FELT);
    bead(&f,(V){0,.31f+bob,.141f},(V){.202f,.206f,.137f},8,MUSLIN);
    for(int i=-1;i<=1;i+=2) {
        float x=.14f*i;
        bead(&f,(V){x,.12f,-.037f},(V){.167f,.118f,.19f},7,APRICOT);
        rod(&f,(V){x*.91f,.372f+bob,.121f},(V){x,.093f,.266f},.067f,.054f,6,FOX_FELT);
        if (i>0) {
            rod(&f,(V){x,.006f,.283f},(V){x,.141f,.28f},.108f,.095f,4,TOE);
            rod(&f,(V){x,.11f,.28f},(V){x,.136f,.28f},.106f,.106f,4,KEY);
        } else
            bead(&f,(V){x,.064f,.294f},(V){.083f,.066f,.104f},6,TOE);
    }
    // A patched blue pocket and a short line of running stitch.
    bead(&f,(V){0,.28f+bob,.261f},(V){.116f,.09f,.03f},7,0x397288);
    rod(&f,(V){-.117f,.333f+bob,.282f},(V){.117f,.333f+bob,.282f},.021f,.021f,6,0x83d8dc);
    for(int i=-2;i<=2;i++)
        bead(&f,(V){i*.04f,.287f+bob,.291f},(V){.013f,.006f,.006f},4,MUSLIN);
    if (tail) {
        Color dye=loopDye(k)==2?0x77aaff:loopDye(k)==3?KEY:0x8aeddf;
        rod(&f,(V){-.235f,.494f+bob,.101f},(V){0,.436f+bob,.252f},.031f,.037f,6,dye);
        rod(&f,(V){0,.436f+bob,.252f},(V){.235f,.494f+bob,.101f},.037f,.031f,6,dye);
        bead(&f,(V){0,.427f+bob,.271f},(V){.052f,.053f,.032f},7,KEY);
    }
    if(k & FOX_STAR) {
        for(int j=0;j<5;j++) {
            float a=j*PI*.4f;
            rod(&f,(V){0,.277f+bob,.313f},(V){.09f*sinf(a),.277f+bob+.089f*cosf(a),.319f},.039f,.003f,5,KEY);
        }
    }
    Frame h=joint(&f,(V){0,.702f+bob,.062f},.24f*sinf(t*.84f),.04f*sinf(t*2),.092f*sinf(t*1.68f)+lift*(ear==LEFT?.135f:ear==RIGHT?-.135f:0));
    for(int i=-1;i<=1;i+=2) {
        float perk=ear==UP || ear==(i<0?LEFT:RIGHT) ? lift : 0;
        V a={i*.202f,.121f,0}, b={i*(.337f-.14f*perk),.464f+.13f*perk+.018f*sinf(4*t+i),-.043f};
        rod(&h,a,b,.156f,.022f,5,FOX_FELT);
        rod(&h,(V){i*.21f,.145f,.112f},(V){b.x*.963f,b.y-.056f,.005f},.085f,.006f,5,TOE);
    }
    bead(&h,(V){0,0,0},(V){.347f,.246f,.24f},11,APRICOT);
    float shut=clamp((cosf(1.59f*t)-.979f)*55,0,1);
    for(int i=-1;i<=1;i+=2) {
        rod(&h,(V){i*.061f,-.112f,.162f},(V){i*.378f,-.046f,.04f},.136f,.013f,6,MUSLIN);
        float x=i*.155f, y=.02f, r=.06f-.049f*shut;
        bead(&h,(V){x,y,.219f},(V){.058f,r,.032f},8,BUTTON);
        if (shut<.5f) {
            bead(&h,(V){x-.012f,y+.015f,.25f},(V){.015f,.015f,.01f},5,0xffffff);
            bead(&h,(V){x+.017f,y-.018f,.249f},(V){.008f,.008f,.006f},4,KEY);
        }
        rod(&h,(V){x-.033f,.118f,.206f},(V){x+.034f,.105f,.206f},.011f,.01f,5,TOE);
    }
    rod(&h,(V){0,-.077f,.127f},(V){0,-.105f,.326f},.139f,.066f,8,MUSLIN);
    bead(&h,(V){0,-.092f,.343f},(V){.063f,.044f,.042f},7,BUTTON);
    if(tail) {
        float z=-.17f+.078f*sinf(t*1.83f);
        V a={-.12f,.18f,-.11f}, b={-.437f,.209f,z}, c={-.603f,.456f,z}, d={-.492f,.694f,z};
        rod(&f,a,b,.065f,.127f,7,FOX_FELT);
        rod(&f,b,c,.13f,.121f,7,APRICOT);
        rod(&f,c,d,.13f,.012f,7,MUSLIN);
    } else {
        // A brass key, easier to see and hear once it's turning.
        float u=t*.92f+lift*1.18f;
        rod(&f,(V){.15f,.4f,0},(V){.447f,.4f,0},.032f,.032f,6,KEY);
        for(int j=-1;j<=1;j+=2) {
            V p={.445f,.4f+.064f*j*cosf(u),.064f*j*sinf(u)};
            bead(&f,p,(V){.037f,.069f,.065f},6,KEY);
        }
    }
    detail=old;
    stats.actors++;
}

static void frameFinder(V from, V at) {
    eye=from;
    yaw=atan2f(at.x-eye.x,at.z-eye.z);
    pitch=atan2f(eye.y-at.y,dist(at.x-eye.x,at.z-eye.z));
    setSightline();
}
bool pocketsCamera(const Game *g) {
    const Braid *b=&g->braid;
    if (g->page != BRAID_PAGE || b->mode == RACK_PACK)
        return false;
    if (b->mode == RACK_CALL) {
        int den=hidAgain(g->p.braid);
        const Site *s=sites+(den ? FOX_CURL+den-1 : FOX_DEN);
        frameFinder((V){s->x+.47f,1.61f,s->z-3.32f},(V){s->x,.048f,s->z});
    } else {
        bool home=(g->p.braid & FOX_HOME) && !hidAgain(g->p.braid);
        frameFinder((V){-3.18f,2.03f,home?-3.36f:-3.22f},(V){-3.18f,home?.807f:.962f,-.26f});
    }
    // As with the forge, a close-up replaces the general actor pass.
    drawPockets(g);
    return true;
}
static void spindle(float x,float z,Color c) {
    taper(x,.82f,z,.125f,.125f,.043f,8,KEY);
    taper(x,.863f,z,.091f,.091f,.203f,8,c);
    taper(x,1.066f,z,.12f,.12f,.043f,8,KEY);
    taper(x,1.109f,z,.04f,.04f,.074f,6,TOE);
}
static void loom(const Game *g,float t) {
    float x=-3.18f,z=-.15f;
    const Braid *b=&g->braid;
    int mode=g->page==BRAID_PAGE ? b->mode : -1;
    int dye=loopDye(g->p.braid);
    if (!dye && mode>=RACK_CHOICE && mode<=RACK_ASK)
        dye=b->row+1;
    Color cord[]={APRICOT,0x8aeddf,dye==2?0x77aaff:dye==3?KEY:MUSLIN};
    box3(x,.73f,z,1.78f,.09f,.94f,0x995542);
    box3(x,.687f,z,1.73f,.043f,.86f,KEY);
    box3(x,.823f,z,1.49f,.012f,.82f,0x496984);
    for(int i=-1;i<=1;i+=2) {
        for(int j=-1;j<=1;j+=2)
            taper(x+i*.757f,0,z+j*.333f,.063f,.088f,.69f,6,0x57324b);
        spindle(x+i*.69f,z-.14f,cord[i+1]);
    }
    if ((g->p.braid & FOX_HOME) && !hidAgain(g->p.braid)) {
        clockFox(g,(V){x,.843f,z+.04f},PI-.18f,t,true);
        return;
    }
    box3(x,.84f,z+.21f,1.09f,1.01f,.14f,0x482334);
    box3(x,.95f,z+.122f,.975f,.82f,.048f,0x17344a);
    for(int i=-1;i<=1;i+=2) {
        box3(x+i*.55f,.84f,z+.19f,.077f,1.08f,.23f,0xb76f39);
        ball((V){x+i*.55f,1.96f,z+.19f},.077f,KEY);
    }
    int count=mode==RACK_WEAVE || mode==RACK_ASK ? b->moves : dye ? LOOP_TURNS : 0;
    for(int i=0;i<3;i++) {
        int at=i;
        ball((V){x+(at-1)*.28f,1.835f,z+.046f},.062f,cord[i]);
        for(int n=0;n<LOOP_TURNS;n++) {
            int over=n<count ? (braidMove(dye-1,n)==LEFT?0:2) : -1;
            int next=over<0 ? at : at==over ? 1 : at==1 ? over : at;
            V a={x+(at-1)*.28f,1.813f-.153f*n,z+.025f};
            V c={x+(next-1)*.28f,a.y-.153f,z+.025f};
            V mid=between3(a,c,.5f);
            if (at==over)
                mid.z-=.081f;
            limb(a,mid,.027f,.029f,5,cord[i]);
            limb(mid,c,.029f,.027f,5,cord[i]);
            at=next;
        }
        ball((V){x+(at-1)*.28f,1.031f,z+.017f},.048f,cord[i]);
    }
    // The tip ticks against the wood until the fox comes home.
    V tip={x+.357f+.038f*sinf(6*t),.904f,z-.271f};
    limb((V){x-.29f,.92f,z-.24f},(V){x+.137f,.951f,z-.26f},.04f,.125f,7,FOX_FELT);
    limb((V){x+.137f,.951f,z-.26f},tip,.126f,.018f,7,MUSLIN);
}
void drawPockets(const Game *g) {
    const Save *p=&g->p;
    if (!braidOpen(p))
        return;
    float t=g->poseTime*DT;
    if (p->area==SHED_ROOM) {
        loom(g,t);
        return;
    }
    for (int i=MITTEN_TUFT;i<=FOX_DEN;i++) {
        if (!braidSite(p,i))
            continue;
        float x=sites[i].x, z=sites[i].z;
        if (i==FOX_DEN || hidAgain(p->braid))
            clockFox(g,(V){x,surface(p->area,x,z),z},PI-.4f,t,false);
        else if (i==FOX_SOLE) {
            for (int k=0;k<8;k++) {
                float dx=x+.157f*(k%2?1:-1),dz=z+.273f*(k-4);
                taper(dx,.016f,dz,.131f,.103f,.026f,k%4==0?4:8,k%4==0?RAG:0x64618c);
            }
        } else {
            Color c=i==MITTEN_TUFT ? 0x447fa0 : RAG;
            ball((V){x,.204f,z},.21f,c);
            ball((V){x+.151f,.142f,z-.081f},.126f,c);
            for(int j=0;j<3;j++) {
                float dx=x+.196f*j;
                limb((V){dx,.074f,z},(V){dx+.196f,.08f,z-.051f},.034f,.028f,5,RAG);
            }
            limb((V){x-.06f,.079f,z-.186f},(V){x,.331f,z-.161f},.027f,.027f,5,MUSLIN);
        }
        contact(p->area,x,z,.49f,.375f,132);
        if (g->page!=BRAID_PAGE)
            sparkle((V){x,.64f,z},t,.64f,KEY);
    }
}
