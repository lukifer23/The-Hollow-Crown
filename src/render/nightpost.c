#include "animal.h"
#include "dungeon.h"
#include "interface.h"
#include "joinery.h"
#include "rig.h"
#include "thicket.h"
#include <stdlib.h>

// High above the lamps, the night run is still dark even in the middle
// of the day. Colour returns gradually when the last line goes in.
static const float MAIL_HEIGHT = 70;
enum {
    TIN = 0x405377, VIOLET = 0x49406c, DUSK_SLATE = 0x34304e, CLOUD = 0x44426c,
    LIGHT = 0xffe5a9, RED_COPPER = 0xda774a, OLD_BRONZE = 0x9d5038, PATINA = 0x367178,
    WINDOW = 0xffc15b, PEWTER = 0x7f90ac, PAPER = 0xffefc6
};
static float rise(const Game *g) {
    const NightRun *n = &g->winds.night;
    float u = n->stage == NIGHT_MORNING ? clamp(n->age/150.f,0,1) : 0;
    return u*u*(3-2*u);
}
Color nightAir(const Game *g) {
    return blend(0x383867,0xf1ac80,rise(g));
}
void nightSky(const Game *g) {
    const float u = rise(g);
    Color top = blend(0x151932,0x495581,u);
    Color edge = blend(0x756195,0xffc481,u);
    // A steady, sparse field of stars. No twinkling over the route.
    for (int i = 0; i < 40; ++i)
        rect(0,i*12,640,12,blend(top,edge,clamp(i/22.f,0,1)),255);
    for (int j = 0; j < 150; ++j) {
        int x = ((int)(j*137 - yaw*420) + 1280)%640;
        int y = (j*113 + j*j/19)%246;
        int w = 1 + !(j%4);
        rect(x,y,w,w,0xffedc9,(int)((165+50*(j%2))*(1-u)));
        if (j%27 == 0) {
            rect(x-2,y,6,1,0xffedc9,(int)(121*(1-u)));
            rect(x,y-3,1,8,0xffedc9,(int)(121*(1-u)));
        }
    }
    if (u > 0)
        for (int i = -32; i <= 32; i += 2) {
            int half = sqrtf(32*32 - i*i);
            if (half)
                rect(416-half,203-107*u+i,2*half,2,0xffecd0,(int)(255*u));
        }
}
static void glow(V p, float r, Color col) {
    int first = nv;
    ball(p,r,col);
    aglow(first);
}
static void lamp(V base, float s, bool on, float t) {
    float x = base.x, y = base.y, z = base.z;
    taper(x,y,z,.36f*s,.27f*s,.14f*s,6,OLD_BRONZE);
    for (int i = -1; i <= 1; i += 2)
        limb((V){x+i*.24f*s,y+.1f*s,z},(V){x+i*.33f*s,y+.7f*s,z},
             .034f*s,.038f*s,5,OLD_BRONZE);
    taper(x,y+.69f*s,z,.44f*s,.09f*s,.26f*s,6,PATINA);
    ball((V){x,y+.99f*s,z},.073f*s,OLD_BRONZE);
    if (on) {
        int first = nv;
        taper(x,y+.16f*s,z,.18f*s,.22f*s,.5f*s,6,WINDOW);
        limb((V){x,y+.2f*s,z-.17f*s},(V){x+.027f*s*sinf(t*6),y+.6f*s,z-.2f*s},
             .124f*s,.017f*s,6,0xffffdf);
        aglow(first);
    } else
        taper(x,y+.16f*s,z,.18f*s,.22f*s,.5f*s,6,PEWTER);
}
static void valley(float u) {
    // Each bank follows the whole length of the road, so the rider
    // can judge speed even while the next lamp is above the screen.
    const Color rock = blend(DUSK_SLATE,0x7b5570,u);
    const Color crest = blend(0x56557d,0xd18071,u);
    int first = nv;
    quad((V){-240,MAIL_HEIGHT-7,-145},(V){240,MAIL_HEIGHT-7,-145},(V){240,MAIL_HEIGHT-7,286},
         (V){-240,MAIL_HEIGHT-7,286},blend(0x394477,0xd38c82,u));
    for (int i = 0; i < 30; ++i) {
        int side = (i & 1) ? -1 : 1;
        float x = side * (43 + (i*11 % 24)), z = -88 + i/2*19;
        float height = 19 + (i*13 % 26);
        taper(x,MAIL_HEIGHT-8,z,29,2,height,7,rock);
        taper(x,MAIL_HEIGHT+height-11,z,5,.4f,5,7,crest);
        taper(side*(34+(i*7%9)),MAIL_HEIGHT-6,z,17,5,11+i*23%12,7,rock);
    }
    for (int i = 0; i < 11; ++i)
        taper((i-5)*22,MAIL_HEIGHT-7,173-i%4*9,29,.6f,31+(i*13)%18,7,crest);
    aglow(first);
    for (int i = 0; i < 28; ++i) {
        float x = (i%2 ? 1 : -1)*(17 + i*7%9), z = i/2*13 - 79;
        int edge = nv;
        taper(x,MAIL_HEIGHT-7,z,9,3,7 + (i*7%5),6,i%2 ? TIN : VIOLET);
        aglow(edge);
        for (int j = 0; j < 3; ++j)
            glow((V){x+j-1, MAIL_HEIGHT+.65f+(i*7%5), z+.64f*j},.21f,WINDOW);
    }
}
// A different shore at every exchange. The tallest landmark stands to
// one side of the path. The feathers and the glass remain in the clear.
static void cottage(float x, float y, float z, float s, bool on) {
    box3(x,y,z,1.25f*s,2*s,s,VIOLET);
    taper(x,y+1.9f*s,z,2.11f*s,.1f*s,1.58f*s,5,OLD_BRONZE);
    box3(x+.61f*s,y+2*s,z,.22f*s,1.41f*s,.21f*s,RED_COPPER);
    box3(x,y+.02f,z-1.004f*s,.28f*s,1.26f*s,.043f*s,INK);
    int first = nv;
    for (int j = -1; j <= 1; j+=2) {
        box3(x+j*.77f*s,y+.8f*s,z-s*1.022f,.248f*s,.6f*s,.038f*s,on ? WINDOW : TIN);
        box3(x+j*.77f*s,y+.8f*s,z-s*1.069f,.022f*s,.6f*s,.018f*s,DUSK_SLATE);
    }
    if (on)
        aglow(first);
}
static void shore(int stop, float t, bool circling) {
    // Leave open sky behind the brass hawk. In the side view the
    // ferry sail used to be the same size and colour as his wings.
    V base = {circling ? -40 : -17, MAIL_HEIGHT+(circling ? 6 : 11), circling ? 78 : 94};
    float x = base.x, y = base.y, z = base.z;
    taper(x,MAIL_HEIGHT-5,z,18,13,y-MAIL_HEIGHT+5,10,DUSK_SLATE);
    switch (stop) {
    case 0: // A red sail
        taper(x,y,z,5,7,2,8,OLD_BRONZE);
        limb(base,(V){x,y+23,z},.48f,.23f,6,TIN);
        tri((V){x+.4f,y+5,z},(V){x+.4f,y+22,z},(V){x+10,y+5,z+.84f},RED_COPPER);
        tri((V){x-.4f,y+6,z},(V){x-.4f,y+18,z},(V){x-9,y+6,z-.84f},PAPER);
        lamp((V){x,y+23,z},2,true,t);
        break;
    case 1:
        for (int i = -1; i <= 1; ++i) {
            float h = 9 + 6*(i==0);
            V crown = {x+i*7,y+h,z+2*i};
            limb((V){crown.x,y,crown.z},crown,1,.5f,6,OLD_BRONZE);
            ball(crown,5.5f,PATINA);
            for (int j = -1; j <= 1; ++j)
                glow((V){crown.x+2*j,crown.y-1-j*j,crown.z-4.8f},.53f,WINDOW);
        }
        break;
    case 2:
        cottage(x,y,z,4,true);
        for (int i = 0; i < 8; ++i)
            ball((V){x+3+i*.53f,y+14+i*1.84f,z+.81f*sinf(i+t)},.96f+.18f*i,PEWTER);
        break;
    case 3:
        for (int i = 0; i < 3; ++i) {
            float m = x+i*14;
            taper(m,y-12,z,2.1f,1,28,6,TIN);
            lamp((V){m,y+16,z},2,true,t);
            if (i < 2)
                for (int j = -1; j <= 1; j+=2)
                    limb((V){m+(j+1)*3.5f,y+12-3*(j==1),z},(V){m+7+(j+1)*3.5f,y+12-3*(j==-1),z},
                         .23f,.23f,5,RED_COPPER);
        }
        break;
    case 4:
        taper(x,y,z,4,2,21,9,OLD_BRONZE);
        for (int i = 0; i < 13; ++i) {
            float a = i*.55f;
            box3(x+3.6f*sinf(a),y+i*1.52f,z+3.6f*cosf(a),1.3f,.76f,1.1f,TIN);
        }
        lamp((V){x,y+21,z},5,true,t);
        break;
    default:
        taper(x,y,z,9,7,9,8,RED_COPPER);
        ball((V){x,y+8,z},7,OLD_BRONZE);
        glow((V){x,y+4,z-7},3.1f,WINDOW);
        cottage(x+8,y,z+4,2,true);
    }
}

static V centre(int stop, int i) {
    WindSpot p = nightMark(stop,i);
    return (V){p.x,MAIL_HEIGHT+p.y,p.z};
}
static void spanAt(const WindTrip *w, int i, float t) {
    const NightRun *n = &w->night;
    const V a = centre(n->stop,i);
    const float r = nightWidth(n);
    bool near = n->span == i;
    const Color stone = near ? PATINA : TIN;
    const float height = a.y - MAIL_HEIGHT - r;
    taper(a.x,MAIL_HEIGHT-5,a.z,4,1.21f,height+4,7,DUSK_SLATE);
    taper(a.x,a.y-r-1,a.z,1.22f,r+.62f,.83f,7,stone);
    // A light on two hooked arms. Their tips do not meet overhead.
    // The pale glass between them shows where to pass.
    for (int k = -1; k <= 1; k += 2) {
        V b = {a.x+k*(r+.34f),a.y,a.z};
        limb((V){a.x+k*r*.59f,a.y-r-.38f,a.z},b,.35f,.19f,6,stone);
        V c = {a.x+k*r*.76f,a.y+r*.81f,a.z};
        limb(b,c,.19f,.088f,6,RED_COPPER);
        lamp(c,near ? 1.63f : .97f,near,t);
    }
    int first = nv;
    for (int j = 0; j < 18; ++j) {
        float s = 2*PI*j/18;
        float v = s + .26f;
        limb((V){a.x+sinf(s)*r,a.y+cosf(s)*r,a.z},
             (V){a.x+sinf(v)*r,a.y+cosf(v)*r,a.z},
             .094f, .066f, 4, near ? LIGHT : PEWTER);
    }
    if (near) {
        const float breeze = nightWind(n);
        for (int j = 0; j < 5; ++j) {
            float x = a.x+(j-2)*.28f;
            float q = a.y+.23f-.11f*abs(j-2);
            limb((V){x,q,a.z}, (V){x+.051f*breeze,q+.29f,a.z},.026f,.068f,4,WINDOW);
        }
    }
    aglow(first);
    // Long pennants point downwind. In a calm, the two ends hang down.
    if (near) {
        float sign = nightWind(n);
        V p = {a.x,a.y-r-.29f,a.z-.35f};
        for (int j = 0; j < 6; ++j) {
            float f = (j+1)*.18f;
            V q = {a.x+sign*f*2.23f,p.y-.32f+.165f*sinf(3*t-j),p.z};
            limb(p,q,.16f,.13f,4,j%2 ? PAPER : RED_COPPER);
            p = q;
        }
    }
}
static void lanterns(const NightRun *n, float t) {
    // Down, level, up. A lit lamp carries a visible fan of rays as
    // well as a change of colour, and its handle moves with its hood.
    box3(0,MAIL_HEIGHT+13.6f,0,9,.46f,1.3f,OLD_BRONZE);
    for (int i = 0; i < MAIL_LAMPS; ++i) {
        const float x = (i-1)*4.82f, y = MAIL_HEIGHT+16;
        bool lit = litForMail(n,i);
        bool highlight = n->stage == NIGHT_RELAY && n->lamp == i;
        taper(x,y-2,0,1.12f,.65f,2,7,highlight ? RED_COPPER : TIN);
        lamp((V){x,y,0},2.55f,lit,t);
        V p = {x,y+1,-1.05f};
        float turn = (n->hood[i]-1)*1.07f;
        V q = {p.x+1.45f*cosf(turn),p.y+1.45f*sinf(turn),p.z};
        limb(p,q,.123f,.11f,5,PATINA);
        ball(q,.22f,highlight ? WINDOW : PEWTER);
        if (!lit)
            continue;
        int start = nv;
        for (int j = 0; j < 5; ++j) {
            float a = .58f*(j-2);
            V m = {x+1.42f*sinf(a),y+1.39f+1.42f*cosf(a),0};
            limb(m,addV(m,(V){.4f*sinf(a),.4f*cosf(a),0}),.064f,.021f,4,LIGHT);
        }
        aglow(start);
    }
}
static void shield(V at, float r, Color col) {
    int first = nv;
    V p = {at.x,at.y+r,at.z};
    for (int i = 1; i <= 12; ++i) {
        const float a = PI*i/6;
        V q = {at.x+r*sinf(a),at.y+r*cosf(a),at.z};
        limb(p,q,.064f,.064f,4,col);
        p = q;
    }
    aglow(first);
}
static void hawk(const WindTrip *w, float t) {
    const NightRun *n = &w->night;
    const int attack = nightAttack(n), warning = nightWarning(n);
    RenderAge age = n->age - warning, fire = n->fire;
#if defined(__APPLE__)
    age -= appleDisplay.air.night;
    fire += appleDisplay.air.fire;
#endif
    const float side = attack == HOOK_LEFT || attack == LOW_SWEEP ? -1 : 1;
    // Bank round, commit to a single line, then hang from the spring
    // while it rewinds. The line is fixed well before the last 36 ticks.
    float windup = clamp((float)-age/warning,0,1);
    float climb = clamp(age/27.f,0,1);
    float away = clamp((age-HAWK_LIFT-counterFor(n)) / 36.f,0,1);
    V defended = {3.8f,MAIL_HEIGHT+18.3f,w->z+2.19f};
    V m = {1.6f + side*(1.9f + 9.4f*windup*windup + 6*away),
           MAIL_HEIGHT+18.7f+6*windup+5*climb-2.3f*away,
           w->z+4+17*windup+8*climb+8*away};
    if (attack == LOW_SWEEP)
        m.y -= 1.1f*(1-climb);
    if (attack == BRASS_FEINT)
        m.y -= 4.8f*sinf(PI*windup);
    float scale = 1.37f + .09f*cosf(t*3);
    if (n->hit)
        m.y += .024f*(BOLT_TICKS-fire);
    const Stand bird = {m,0,1,scale,1};
    V chest = in(&bird,0,0,.3f);
    limb(in(&bird,0,.2f,1.3f),chest,.36f,.78f,7,PATINA);
    limb(chest,in(&bird,0,.22f,-.83f),.77f,.39f,7,RED_COPPER);
    ball(in(&bird,0,.61f,-.48f),.558f*scale,TIN);
    limb(in(&bird,0,.53f,-.8f),in(&bird,0,.3f,-1.57f),.28f,.047f,5,WINDOW);
    limb(in(&bird,0,.3f,-1.57f),in(&bird,0,.073f,-1.44f),.096f,.02f,5,WINDOW);
    // Slotted brass feathers on two articulated arms. Lift the inside
    // wing as he rolls into the hook, fold both during the stoop.
    for (int j = -1; j <= 1; j+=2) {
        glow(in(&bird,j*.322f,.69f,-.934f),.113f,LIGHT);
        const float h = .78f+.55f*sinf(t*5)+j*side*windup;
        V elbow = in(&bird,j*1.8f,h,-.26f);
        V point = in(&bird,j*(3.62f-.89f*(1-windup)*(1-climb)),h-.46f+.54f*cosf(t*5),.29f);
        limb(in(&bird,j*.49f,.26f,0),elbow,.3f,.19f,6,OLD_BRONZE);
        ball(elbow,.26f,WINDOW);
        limb(elbow,point,.164f,.087f,5,RED_COPPER);
        for (int k = 0; k < 7; ++k) {
            V a = k < 3 ? in(&bird,j*(.56f+.41f*k),.26f+(h-.26f)*k/3,0)
                        : addV(elbow,scaleV(addV(point,scaleV(elbow,-1)),(k-3)*.25f));
            limb(a,addV(a,(V){j*(.04f+.1f*k),-.47f,1.85f-.11f*k}),
                 .22f,.035f,5,k%2 ? RED_COPPER : WINDOW);
        }
        part(&bird,(V){.24f*j,0,1},(V){j*.83f,.61f,2.26f},.22f,.06f,5,TIN);
        part(&bird,(V){.29f*j,-.42f,.13f},(V){j*.44f,-.86f,-.33f},.14f,.12f,5,OLD_BRONZE);
    }
    if (age >= -DEFLECT_TICKS && age <= 7) {
        V q = defended;
        if (attack == HOOK_LEFT || attack == HOOK_RIGHT)
            q.x += side*4;
        if (attack == LOW_SWEEP)
            q.y += .65f;
        int first = nv;
        limb(m,q,age >= 0 ? .21f : .044f,.04f,5,RUST);
        aglow(first);
    }
    lamp(defended,1.4f,n->flame > 0,t);
    if (n->guard > DEFLECT_REST)
        shield(addV(defended,(V){0,.65f,0}),1.33f,TEAL);
    if (n->braced && age >= HAWK_LIFT && age < HAWK_LIFT+counterFor(n) && !n->hit)
        shield(m,2.08f,TEAL);
    if (n->fire) {
        V start = {w->x,MAIL_HEIGHT+w->y+1.65f,w->z+1.73f};
        V end = n->hit ? m : addV(start,(V){0,2,9});
        float f = clamp((BOLT_TICKS - fire)/12.f,0,1);
        if (f < 1)
            glow(addV(scaleV(start,1-f),scaleV(end,f)),.38f,0xffef90);
        else if (n->hit)
            for (int j = 0; j < 6; ++j) {
                float r = 3.1f-.086f*fire;
                glow(addV(m,(V){r*sinf(j*PI/3),r*cosf(j*PI/3),0}),.09f,LIGHT);
            }
    }
}

static void underThePost(const Game *g, float t) {
    const NightRun *n = &g->winds.night;
    int k = n->stage == NIGHT_READ ? n->seen : n->stop;
    int who = n->stage == NIGHT_PLAN ? g->winds.pick : mailLegs[k].dragon;
    // The parcel bag is tied to the landing, clear of the courier's feet.
    float y = MAIL_HEIGHT+16, x = n->stage == NIGHT_PLAN ? 1.97f : 0;
    taper(x,MAIL_HEIGHT-7,0,2.1f,3.35f,22.68f,9,DUSK_SLATE);
    taper(x,y-.32f,0,3.45f,3.46f,.24f,9,OLD_BRONZE);
    taper(x,y-.08f,0,3.41f,3.4f,.08f,9,RED_COPPER);
    for (int j = -1; j <= 1; j+=2) {
        limb((V){x+j*2.64f,y,1},(V){x+j*2.64f,y+1.2f,1},.145f,.113f,5,TIN);
        lamp((V){x+j*2.64f,y+1.2f,1},.98f,true,t);
    }
    box3(x-1.36f,y,-1.13f,.33f,.41f,.24f,OLD_BRONZE);
    box3(x-1.36f,y+.24f,-1.13f,.267f,.37f,.07f,PAPER);
    ball((V){x-1.36f,y+.51f,-1.218f},.071f,RUST);
    drakeCoat(who == ON_CINDER ? NULL : postCoat(who));
    bellwingGrown(true);
    restingDrake((V){x+.05f,y,.15f}, PI+.54f+.125f*sinf(t*1.5f),t,1.36f,
                 n->stage == NIGHT_LETTER ? .29f+.21f*sinf(6*t) : .04f,0);
    bellwingGrown(cinderGrown(&g->p));
    drakeCoat(NULL);
}
// Small painted figures, like the two in the print. The lamp changes
// hands at the same height as the tide mark on the ferry steps.
static void onFoot(float x, float y, float z, float size, int side, float walk, bool small) {
    Color coat = small ? RED_COPPER : PATINA;
    float stride = .2f*sinf(walk);
    for (int j = -1; j <= 1; j+=2) {
        float q = x+j*.18f*size;
        limb((V){q,y+.76f*size,z},(V){q,y+.074f*size,z+stride*j*size},.09f*size,.127f*size,5,DUSK_SLATE);
    }
    taper(x,y+.43f*size,z,.47f*size,.276f*size,.871f*size,7,coat);
    ball((V){x,y+1.49f*size,z},.3f*size,OLD_BRONZE);
    taper(x,y+1.48f*size,z,.38f*size,.12f*size,.38f*size,7,small ? WINDOW : TIN);
    V hand = {x+side*.62f,y+1.06f,z-.06f};
    limb((V){x+side*.25f*size,y+1.12f*size,z},hand,.18f*size,.095f*size,5,coat);
    ball(hand,.089f,LIGHT);
    taper(x,y+1.19f*size,z,.33f*size,.38f*size,.12f*size,7,small ? CREAM : RED_COPPER);
}
static void winterLane(float x, float y, float z, int i, bool lit, float sun) {
    const float size = 1.08f + (i*7%4)*.117f;
    static const Color walls[] = {0x78536c,0x544e74,0x487280,0x895561,0x745475,0x61648b};
    static const Color roof[] = {PATINA,OLD_BRONZE,0x614663,PATINA,0x875449,OLD_BRONZE};
    Color plaster = blend(walls[i], i%2 ? 0xc0836b : 0xf1b882, sun);
    float h = size*2;
    box3(x,y+.228f,z,1.63f,h-.228f,1.27f,plaster);
    box3(x,y-.093f,z+.17f,1.71f,.373f,1.59f,TIN);
    // Lower the roof on two of the houses, put a round window in two more.
    if (i%3 == 1)
        taper(x,y+h-.01f,z,2.67f,.1f,1.65f*size,7,roof[i]);
    else {
        V a = {x-1.98f,y+h-.05f,z-1.61f}, b = {x+1.98f,a.y,a.z};
        V c = {x,a.y+size*1.51f,a.z}, d = {x,a.y+size*1.51f,z+1.61f};
        tri(a,c,b,plaster);
        quad(a,(V){a.x,a.y,d.z},d,c,roof[i]);
        quad(b,c,d,(V){b.x,b.y,d.z},shade(roof[i],.83f));
        limb(a,c,.084f,.068f,5,RED_COPPER);
        limb(b,c,.084f,.068f,5,RED_COPPER);
    }
    float stack = x+(i%2 ? 1 : -1)*.87f;
    box3(stack,y+h-.04f,z,.24f,1.86f,.23f,OLD_BRONZE);
    box3(stack,y+h+1.81f,z,.31f,.15f,.28f,RED_COPPER);
    box3(x,y+.182f,z-1.36f,.39f,1.378f,.132f,DUSK_SLATE);
    ball((V){x-.24f,y+.82f,z-1.507f},.054f,WINDOW);
    for (int j = -1; j <= 1; j+=2) {
        float px = x+j*1.03f;
        box3(px,y+.66f,z-1.32f,.41f,1.01f,.13f,DUSK_SLATE);
        int first = nv;
        box3(px,y+.76f,z-1.47f,.337f,.82f,.03f,lit ? WINDOW : TIN);
        if (lit)
            aglow(first);
        box3(px,y+.76f,z-1.515f,.036f,.82f,.027f,OLD_BRONZE);
        box3(px,y+1.14f,z-1.523f,.337f,.064f,.03f,OLD_BRONZE);
    }
    if (i%3 == 2)
        ball((V){x,y+h+.52f,z-1.62f},.31f,lit ? PAPER : TIN);
}
static void lastEvening(const Game *g, float t) {
    const NightRun *n = &g->winds.night;
    float y = MAIL_HEIGHT+14;
    const float sun = rise(g);
    const bool end = n->stage != NIGHT_LOG;
    // At first, six hooks against the sky. The lamps reappear one
    // storey lower, then at arm's length, then in the six windows.
    float down = end || n->page > 1 ? 1 :
                 !n->page ? 0 : clamp(n->age/54.f,0,1);
    down = down*down*(3-2*down);
    float home = end || n->page > 2 ? 1 :
                 n->page < 2 ? 0 : clamp(n->age/54.f,0,1);
    taper(0,y-12,8,28,26,12,15,blend(TIN,0x997577,sun));
    // The lane curves away towards the mountains on either side.
    for (int i = 0; i < 28; ++i) {
        float x = (i-13.5f)*1.17f;
        float z = .055f*x*x-1.73f;
        box3(x,y+.023f,z,.581f,.021f+(i%3)*.003f,1.67f,blend(0x56557e,0xdc9c80,sun));
        if (i%3 == 1)
            for (int k = 0; k < 3; ++k) {
                float h = 2.36f + (k*17+i*13)%8;
                taper(x+k*1.64f,y,13+.037f*x*x+k,2.89f,.05f,h,6,blend(k%2 ? TIN : DUSK_SLATE,PATINA,sun));
            }
    }
    for (int i = 0; i < 6; ++i) {
        float x = (i-2.5f)*4.55f;
        float z = 6+.055f*x*x;
        winterLane(x,y,z+.5f,i,home > .7f+i*.04f,sun);
        float pole = x-1.83f;
        limb((V){pole,y,z-5},(V){pole,y+6.73f,z-5},.16f,.12f,6,DUSK_SLATE);
        limb((V){pole,y+6.42f,z-5},(V){x+.02f,y+6.42f,z-5},.091f,.077f,6,OLD_BRONZE);
        limb((V){pole,y+5.61f,z-5},(V){pole+.86f,y+6.4f,z-5},.063f,.074f,5,PATINA);
        limb((V){x-.28f,y+6.42f,z-5},(V){x-.28f,y+6.12f,z-5},.044f,.053f,5,OLD_BRONZE);
        V a = {x-.28f,y+5.1f-4.66f*down+.021f*sinf(i+t*3),z-5+home*3.11f};
        lamp(a,1.06f,end || n->page != 0,t);
        if (down > 0 && !end && n->page < 3) {
            // Pair of travelers walking towards a different door.
            float b = clamp(down*3,0,1);
            float here = a.z + (1-b)*-1.5f - .75f*home;
            onFoot(x-.92f,y,here,1.14f,1,home*11,false);
            onFoot(x+.36f,y,here,.75f,-1,home*11,true);
        }
        for (int j = 0; j < 8*home; ++j)
            box3(x-.62f+(j%2)*.43f,y+.04f,z-5.05f+.39f*j,.104f,.021f,.115f,GOLD);
    }
    // A page on its lectern fills the foreground for the signature.
    if (!end)
        return;
    box3(0,y-.125f,-5.9f,1.9f,1.385f,.86f,OLD_BRONZE);
    for (int j = -1; j <= 1; j+=2) {
        box3(j*.77f,y+1.26f,-5.9f,.768f,.12f,.76f,PAPER);
        for (int i = 0; i < 5; ++i)
            box3(j*.77f,y+1.39f,-5.35f-i*.17f,.49f+.048f*(i%3),.012f,.018f,OLD_BRONZE);
    }
    if (g->p.night & MAIL_WROTE)
        box3(.77f,y+1.39f,-6.34f,.46f,.012f,.038f,PATINA);
    lamp((V){-1.67f,y+1.26f,-5.32f},.79f,true,t);
}
void mailScene(const Game *g, float t) {
    const WindTrip *w = &g->winds;
    const NightRun *n = &w->night;
    valley(rise(g));
    if (n->stage == NIGHT_LOG || n->stage == NIGHT_SIGN || n->stage == NIGHT_MORNING) {
        lastEvening(g,t);
        return;
    }
    shore(n->stage == NIGHT_READ ? n->seen : n->stop,t,n->stage == NIGHT_FIGHT);
    if (n->stage == NIGHT_FLY || (n->stage == NIGHT_PERCH && !n->relay)) {
        for (int i = n->span; i < MAIL_SPANS; ++i)
            spanAt(w,i,t);
        if (n->span >= MAIL_SPANS - 1) {
            V m = centre(n->stop,MAIL_SPANS-1);
            taper(m.x,MAIL_HEIGHT-1,89,7,4.2f,m.y-MAIL_HEIGHT-1.23f,9,DUSK_SLATE);
            taper(m.x,m.y-2.23f,89,4.26f,4.26f,.35f,9,RED_COPPER);
            lamp((V){m.x+3.23f,m.y-1.88f,88},1.46f,true,t);
            lamp((V){m.x-3.23f,m.y-1.88f,88},1.46f,true,t);
        }
    } else if (n->stage == NIGHT_FIGHT)
        hawk(w,t);
    else if (n->stage == NIGHT_RELAY || n->stage == NIGHT_SIGNAL || n->stage == NIGHT_PERCH)
        lanterns(n,t);
    else
        underThePost(g,t);
}
void mailCamera(const Game *g) {
    const WindTrip *w = &g->winds;
    const NightRun *n = &w->night;
    yaw = 0;
    pitch = .142f;
    if (n->stage == NIGHT_FLY || n->stage == NIGHT_FIGHT || (n->stage == NIGHT_PERCH && !n->relay)) {
        if (n->stage == NIGHT_FIGHT) {
            // Keep a diving dragon above the panel and leave room on
            // the right to see the lamp and the counterweight.
            eye = (V){w->x*.37f+5,MAIL_HEIGHT+21.2f+(w->y-18)*.47f,w->z-15.9f};
            yaw = -.122f;
            pitch = .103f;
        } else {
            eye = (V){w->x*.87f+2.74f,MAIL_HEIGHT+w->y+4.47f,w->z-10.2f};
            yaw = -.087f+.138f*w->yaw;
            pitch = .169f+.118f*w->dive;
        }
    } else if (n->stage == NIGHT_RELAY || n->stage == NIGHT_SIGNAL || n->stage == NIGHT_PERCH)
        eye = (V){0,MAIL_HEIGHT+18.32f,-11.63f};
    else if (n->stage == NIGHT_LOG || n->stage == NIGHT_SIGN || n->stage == NIGHT_MORNING) {
        eye = (V){0,MAIL_HEIGHT+19.23f,-14.1f};
        if (n->stage == NIGHT_SIGN) {
            eye = (V){0,MAIL_HEIGHT+19.86f,-11.25f};
            pitch = .68f;
        } else
            pitch = n->stage == NIGHT_MORNING ? .24f : .291f;
    } else if (n->stage == NIGHT_PLAN) {
        eye = (V){0,MAIL_HEIGHT+17.44f,-5.55f};
        pitch = .136f;
    } else {
        eye = (V){.17f,MAIL_HEIGHT+18.3f,-5.54f};
        pitch = .29f;
    }
}
