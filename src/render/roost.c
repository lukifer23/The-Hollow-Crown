#include "animal.h"
#include "dungeon.h"
#include "interface.h"
#include "joinery.h"
#include "rig.h"
#include "thicket.h"

// The slates from the mill outside, Nan's little flame inside. Stay within
// the edge of the clearing. The eastern end sits higher than the threshold.
enum { HONEYCOMB = 0xffbb58, FIRELIGHT = 0xffdf91, SANDSTONE = 0xce9a68,
       CEDARBEAM = 0x754538, DEEPER = 0x442e38, MILL_BLUE = 0x3c6385, ASH = 0x555267 };
static Color fabric(const Save *p) {
    return (Color[]){0xac3c37, 0x648a51, 0x277794, 0x764367}[p->roostRoom / ROOST_LIGHT & 3];
}
static void lit(int first) {
    for (int i = first; i < nv; ++i)
        verts[i].a = 0;
}
static void coachLight(float x, float y, float z, float r, Color col, bool on) {
    taper(x, y, z, 1.17f*r, r, r*.37f, 6, CEDARBEAM);
    taper(x, y+2*r, z, 1.42f*r, .36f*r, r*.93f, 6, col);
    int start = nv;
    taper(x, y+.3f*r, z, .82f*r, .96f*r, 1.78f*r, 6, on ? FIRELIGHT : 0x7d7680);
    if (on)
        lit(start);
}
// The cottage bed keeps its woven cover and the eight ends of Mabel's
// wool. Each new overnight guest leaves a little key on the headboard.
void cottageKeys(const Save *p) {
    if (!roostBuilt(p))
        return;
    Color cloth = fabric(p);
    for (int side = -1; side <= 1; side += 2)
        coachLight(-3 + .929f*side, 1.55f, 3.523f, .148f, cloth, true);
    box3(-3,1.26f,3.444f,.855f,.091f,.045f,cloth);
    for (int i = 0; i < ROOST_GUESTS; ++i) {
        float x = -3 + (i-2.5f)*.262f;
        ball((V){x,1.32f,3.367f},.038f,postCoat(i)[0]);
        if (roostStays(p) & (1<<i)) {
            box3(x,1.127f,3.324f,.019f,.165f,.019f,BRASSY);
            box3(x+.025f,1.134f,3.323f,.043f,.031f,.02f,BRASSY);
            for (int j = 0; j < 8; ++j) {
                float a = j*PI/4, b = (j+1)*PI/4;
                limb((V){x+.067f*cosf(a),1.288f+.067f*sinf(a),3.324f},
                     (V){x+.067f*cosf(b),1.288f+.067f*sinf(b),3.324f},.016f,.016f,4,BRASSY);
            }
        }
    }
    glowPool(HOME,-3,2.84f,1.86f,93,0xffc16b);
}

void roostOutside(const Save *p) {
    const float x = ROOST_X, z = ROOST_Z, w = ROOST_W, d = ROOST_D;
    const float y = ground(x-w, z) + .24f;
    const Face west = {x-w,z,-1,0};
    const unsigned work = p->roost;
    if (!(work & ROOST_POSTS)) {
        for (int s = -1; s <= 1; s += 2) {
            const float end = z + s*d;
            for (int k = -1; k <= 1; k += 2)
                taper(x+k*w, ground(x+k*w,end)-.08f, end, .057f,.047f,.84f,5,OAK);
            for (int j = 0; j < 8; ++j) {
                float a = x - w + j*.25f*w, b = a + .23f*w;
                limb((V){a,ground(a,end)+.04f,end},(V){b,ground(b,end)+.04f,end},.033f,.033f,4,LINEN);
            }
        }
        box3(x-w, y-.27f, z, .068f, 1.44f, .058f, OAK);
        slab(&west,0,y+.51f,0,.69f,.7f,.08f,CEDARBEAM);
        facing(&west,0,y+.57f,.1f,.58f,.57f,LINEN);
        for (int j = 0; j < 6; j++)
            facing(&west,.31f*(j%3-1),y+.64f+j/3*.24f,.12f,.12f,.14f,MILL_BLUE);
        return;
    }
    box3(x,y-.57f,z,w,.57f,d,ASH);
    box3(x-w-.16f,y-.31f,z,.21f,.17f,1.14f,SANDSTONE);
    for (int k = -1; k <= 1; k += 2) {
        for (int j = -1; j <= 1; j++)
            box3(x+j*(w-.08f),y-.02f,z+k*(d-.08f),.11f,3.13f,.11f,CEDARBEAM);
        for (int j = -1; j <= 1; j += 2)
            limb((V){x+k*(w-.08f),y+3.04f,z+j*d},(V){x+k*(w-.08f),y+4.27f,z},.085f,.085f,5,HONEYPINE);
        box3(x, y+2.91f, z+k*d, w+.08f, .17f, .11f, CEDARBEAM);
    }
    box3(x,y+4.17f,z,w+.13f,.14f,.1f,HONEYPINE);
    if (work & ROOST_SLATES) {
        box3(x,y,z,w-.07f,2.99f,d-.07f,0xf5d597);
        gable(&west,0,y+3.02f,d,1.41f,2*w,0xf8d995,MILL_BLUE,CEDARBEAM);
        for (int k = -1; k <= 1; k += 2) {
            const Face side = {x,z+k*(d-.07f),0,k};
            const Glazing glass = {CEDARBEAM, HONEYPINE, work & ROOST_FIRE ? FIRELIGHT : 0x84b1bb, OAKDARK, work & ROOST_FIRE};
            for (int j = -1; j <= 1; j += 2)
                window(&side,1.08f*j,y+1,.43f,1.03f,false,&glass);
        }
        const int start = nv;
        doorway(&west,0,1,1.79f,0x8c5539,0x3d8581,BRASSY);
        for (int i = start; i < nv; ++i)
            verts[i].y += y;
        for (int i = 0; i < 6; i++) {
            int first = nv;
            V at = upon(&west, (i-2.5f)*.35f,y+3.3f,.04f);
            ball(at,.091f,work & ROOST_FIRE ? FIRELIGHT : MILL_BLUE);
            if (work & ROOST_FIRE)
                lit(first);
        }
    } else {
        limb((V){x-w,y+.6f,z-d}, (V){x-w,y+2.8f,z+d}, .085f,.085f,5,OAK);
        for (int i = 0; i < 4; i++)
            box3(x, y+.1f*i,z-.73f,1.86f,.088f,.16f,HONEYPINE);
    }
    if (work & ROOST_FIRE) {
        box3(x+1.49f,y,z+.83f,.395f,4.59f,.44f,0xb45642);
        box3(x+1.49f,y+4.55f,z+.83f,.49f,.17f,.52f,ASH);
        box3(x+1.49f,y+4.72f,z+.83f,.29f,.03f,.31f,INKY);
        coachLight(x-w-.19f,y+1.44f,z+1.31f,.224f,fabric(p),true);
    }
}

static void hearth(void) {
    // Sink the two stone foundations through the floorboards. Their
    // undersides must not share a plane with the top of the planks.
    box3(0,-.08f,8.62f,1.65f,2.50f,.92f,0xb55544);
    box3(0,2.38f,8.68f,1.10f,2.49f,.71f,0xc87051);
    box3(0,-.04f,7.52f,1.7f,.23f,.49f,ASH);
    box3(0,.18f,7.62f,1.21f,1.48f,.11f,DEEPER);
    for (int s = -1; s <= 1; s += 2)
        for (int k = 0; k < 4; k++)
            box3(s*1.43f,.19f+.415f*k,7.63f,.225f,.39f,.27f, k%2 ? SANDSTONE : HONEYPINE);
    box3(0,1.84f,7.69f,1.74f,.22f,.42f,OAKDARK);
    box3(0,2.07f,7.62f,1.86f,.12f,.47f,HONEYPINE);
    for (int i = 0; i < 3; i++)
        limb((V){-.91f,.33f+i*.14f,7.12f+i*.14f},(V){.93f,.37f+i*.09f,7.38f-i*.1f},.12f,.115f,7,CEDARBEAM);
    // A little lectern on the right pier, clear of the fire.
    taper(1.39f,.19f,7.26f,.094f,.067f,1,7,OAKDARK);
    box3(1.39f,1.12f,7.26f,.51f,.096f,.33f,HONEYPINE);

}

static void counter(float x, float z, float w, float d) {
    legs(x,z,w-.16f,d-.15f,.88f,OAKDARK);
    box3(x,.53f,z,w-.05f,.22f,d-.05f,OAK);
    box3(x,.87f,z,w,.10f,d,HONEYPINE);
}
static void volume(float x, float y, float z, Color cover) {
    box3(x,y,z,.23f,.14f,.31f,cover);
    box3(x+.019f,y+.033f,z,.224f,.079f,.304f,LINEN);
}
void roostRoom(void) {
    const Decor decor = {0xe9be88,0x427a77,0x59363a,0x9d603c};
    roomShell(&decor,ROOST_WIDTH,ROOST_DEPTH);
    hearth();
    for (int s = -1; s <= 1; s += 2) {
        const Face wall = {s*ROOST_WIDTH,0,-s,0};
        const Glazing glass = {0xa36c52,BRASSY,0x95cee1,0x59363a,true};
        for (int k = -1; k <= 1; k++) {
            window(&wall,5*k,1.57f,1.16f,1.33f,false,&glass);
            for (int j = -1; j <= 1; j += 2) {
                limb((V){s*10.26f,3.96f,5*k+j*1.5f},(V){s*8.87f,4.6f,5*k+j*1.5f},
                     .094f,.13f,5,OAKDARK);
                box3(10.38f*s,.2f,5*k+j*1.92f,.13f,4.63f,.09f,CEDARBEAM);
            }
            // A low carved rail. Leave the side facing the aisle open.
            const float x = s*8, z = k*5;
            box3(x,.03f,z,2.04f,.17f,1.77f,CEDARBEAM);
            box3(x,.19f,z,1.96f,.09f,1.73f,HONEYPINE);
            for (int edge = -1; edge <= 1; edge += 2) {
                box3(x,.11f,z+edge*1.77f,2.06f,.32f,.08f,OAK);
                for (int end = -1; end <= 1; end += 2) {
                    const float at = x+end*1.93f;
                    taper(at,0,z+edge*1.72f,.125f,.099f,.67f,6,OAKDARK);
                    ball((V){at,.68f,z+edge*1.72f},.135f,BRASSY);
                }
            }
        }
        // The guest book and the two choices for decorating are by the door.
        counter(s*2.7f,-8.77f,1.5f,.39f);
        counter(s*3.5f,8.1f,1.1f,.56f);
        const Face back = {0,ROOST_DEPTH,0,-1};
        window(&back,s*6.57f,1.27f,1.58f,1.6f,false,&glass);
        ledge(&back,s*3.5f,2.52f,1.15f,OAKDARK);
        for (int i = -1; i <= 1; i++)
            jar((V){s*3.5f+.6f*i,2.59f,9.19f},.19f,.38f,i ? MILL_BLUE : SANDSTONE);
    }
    volume(1.9f,.975f,-8.76f,0x873738);
    volume(1.99f,1.121f,-8.72f,0x3b8583);
    // A little model bench and the brass bell for the open sky.
    for (int i = 0; i < 4; i++)
        box3(-1.9f+(i&1 ? .23f : -.23f),.97f,-8.74f+(i&2 ? .12f : -.12f),.03f,.16f,.03f,CEDARBEAM);
    box3(-1.9f,1.12f,-8.74f,.3f,.065f,.16f,OAK);
    box3(-1.9f,1.18f,-8.87f,.3f,.18f,.04f,OAKDARK);
    taper(3.52f,1.08f,-8.75f,.26f,.105f,.31f,9,BRASSY);
    ball((V){3.52f,1.06f,-8.75f},.084f,INKY);
    taper(3.52f,1.38f,-8.75f,.042f,.05f,.31f,6,OAK);
}
static void seating(const Save *p, Color color) {
    const Point at = roostSeat(p);
    const float x = at.x, z = at.z, sign = z < 0 ? -1 : 1;
    switch (p->roostRoom / ROOST_STYLE & 3) {
    case 0:
        legs(x,z,.68f,.29f,.49f,OAKDARK);
        box3(x,.45f,z,.86f,.14f,.41f,HONEYPINE);
        for (int i = -1; i <= 1; i++)
            box3(x+.58f*i,.56f,z+sign*.37f,.086f,.47f,.06f,OAKDARK);
        box3(x,.89f,z+sign*.385f,.83f,.18f,.068f,color);
        break;
    case 1:
        box3(x,.06f,z,.81f,.5f,.39f,OAK);
        box3(x,.55f,z,.85f,.09f,.41f,OAKDARK);
        box3(x,.65f,z,.79f,.13f,.38f,color);
        box3(x,.37f,z-sign*.395f,.083f,.22f,.027f,BRASSY);
        break;
    case 2:
        for (int i = -1; i <= 1; i++)
            ball((V){x+i*.49f,.21f,z}, i ? .32f : .41f, i ? LINEN : color);
        break;
    case 3:
        stool(x,z,.42f,color);
        break;
    }
    contact(DRAGON_HOUSE,x,z,.95f,.49f,120);
}

void roostVisitor(const Game *g, int i, V pillow, float t) {
    const Save *p = &g->p;
    const float side = ROOST_SIDE(i), x = pillow.x, z = pillow.z;
    float sleep = p->roost & ROOST_READ ? 1 - g->household.settling / (float)TUCK_IN_TICKS : 0;
    sleep = sleep * sleep * (3 - 2 * sleep);
    const float size = (float[]){1.03f,1.19f,1.22f,1.08f,1.01f,1.12f}[i];
    const bool close = dist(p->x-x,p->z-z) < 4.25f;
    const bool serving = g->page == TALK && g->dialog == ROOST_BED+i;
    float look = close ? clamp((p->z-z)*.11f,-.3f,.3f) : .12f*sinf(t*.88f);
    float turn = -side*(PI*.5f-look);
    float call = serving ? .43f+.23f*sinf(9*t) : .06f;
    if (i == KIND_PARCEL)
        turn -= .18f*sinf(t*2.6f);
    else if (i == KIND_RUSTY)
        turn += .24f*sinf(t*1.55f);
    else if (i == KIND_BLUEBELL)
        call *= .42f;
    drakeCoat(postCoat(i));
    bellwingGrown(true);
    turn += (-side*1.73f - turn)*sleep;
    restingDrake(pillow, turn, t + i*4, size, call, sleep);
    bellwingGrown(cinderGrown(p));
    drakeCoat(NULL);
}

static void settleIn(const Game *g, int i, float t, Color color) {
    const Save *p = &g->p;
    const int side = ROOST_SIDE(i), bed = roostBed(p,i);
    const float x = 8*side, z = ROOST_ROW(i);
    const bool here = i == roostGuest(p) &&
                      !(g->page == WING_PAGE && i == g->winds.pick);
    const Color coat = postCoat(i)[0];
    const Color bedding[] = {HONEYPINE,0xe6b958,LINEN,0x92585c};
    if (bed) {
        box3(x,.28f,z,1.88f,.16f,1.66f,bedding[bed]);
        if (bed == STRAW_BED) {
            for (int j = 0; j < 25; j++) {
                float u = (j*11 % 25-.5f)*.113f-1.35f, v = (j*9 % 25)*.114f-1.36f;
                limb((V){x+u,.444f,z+v},(V){x+u+.34f,.474f,z+v+.17f*sinf(j)},
                     .03f,.016f,3,j%2 ? FIRELIGHT : HONEYPINE);
            }
        } else if (bed == WOOL_BED) {
            for (int j = -3; j <= 3; j++)
                box3(x+j*.51f,.435f,z,.116f,.02f,1.66f,j%2 ? color : coat);
        } else {
            for (int j = -1; j <= 1; j++)
                for (int k = -1; k <= 1; k++)
                    box3(x+j*1.25f,.429f,z+k*1.1f,.603f,.04f,.527f,(k-j)%2 ? ASH : 0x6d606a);
        }
    }
    // A thin strip of their own colour on the rail, whether home or away.
    box3(side*5.946f,.21f,z,.04f,.075f,1.48f,coat);
    coachLight(side*6.15f,.74f,z-1.72f,.192f,color,here);
    if (!here)
        return;

    glowPool(DRAGON_HOUSE,side*5.55f,z-1.19f,1.68f,135,HONEYCOMB);
    const float y = bed ? .46f : .28f;
    roostVisitor(g, i, (V){x,y,z}, t);
    // Nan can toast a stone in her sleep. A little breath of winter hangs
    // over Sleet's bed. Fizz's bubbles catch the light on the rail.
    if (i == KIND_NAN)
        glowPool(DRAGON_HOUSE,x,z,2.46f,106,0xff742a);
    if (i == KIND_SLEET || i == KIND_FIZZ) {
        for (int j = 0; j < 4; j++) {
            float u = fmodf(t*.32f+j*.25f,1);
            V q = {x-side*(1.32f+.32f*u),y+1.18f+u*.91f,z+.29f*sinf(4*u+j)};
            if (i == KIND_FIZZ)
                ball(q,.086f*sinf(PI*u)+.009f,0xbee7f2);
            else
                limb(q, addV(q,(V){.18f,.075f,-.03f}),.032f,.006f,4,0xbde4fc);
        }
    }
    if (p->roost & ROOST_FED) {
        taper(5.72f*side,.02f,z+1.12f,.21f,.34f,.24f,9,color);
        taper(5.72f*side,.242f,z+1.12f,.31f,.31f,.014f,9,OAKDARK);
    }
}

// Build these small objects in the horizontal plane between the two
// skinned palms. Turn with the grip and keep the honey in the jug.
void roostCarry(int what, V left, V right) {
    int first = nv;
    box3(0,-.039f,0,.242f,.044f,.16f,OAK);
    for (int k = -1; k <= 1; k += 2)
        box3(0,.001f,k*.149f,.239f,.021f,.012f,HONEYPINE);
    if (what == ROOST_BREAKFAST) {
        taper(-.067f,.006f,0,.108f,.121f,.022f,8,LINEN);
        for (int j = -1; j <= 1; j++)
            ball((V){-.067f+j*.063f,.063f,j ? -.041f : .047f},.057f,HONEYPINE);
        jar((V){.131f,.005f,0},.061f,.104f,MILL_BLUE);
    } else if (what == SOFT_BRUSH) {
        box3(-.091f,.005f,0,.093f,.075f,.062f,HONEYPINE);
        box3(-.091f,.078f,0,.087f,.065f,.058f,LINEN);
        limb((V){-.03f,.04f,0},(V){.187f,.04f,.057f},.024f,.037f,6,OAKDARK);
    } else {
        box3(0,.005f,0,.172f,.088f,.119f,MILL_BLUE);
        box3(0,.024f,-.01f,.171f,.05f,.115f,LINEN);
        box3(0,.094f,0,.053f,.011f,.054f,BRASSY);
    }
    V at = scaleV(addV(left,right),.5f);
    float a = atan2f(right.z - left.z, right.x - left.x), c = cosf(a), t = sinf(a);
    for (int i = first; i < nv; ++i) {
        Vertex *v = verts+i;
        float x = v->x, z = v->z;
        v->x = at.x + c*x - t*z;
        v->z = at.z + t*x + c*z;
        v->y += at.y;
    }
}

static void meal(const Save *p) {
    if (roostTray(p) != GOOD_BOOK)
        volume(1.39f,1.218f,7.25f,MILL_BLUE);
    if (roostTray(p) != ROOST_BREAKFAST) {
        box3(-3.5f,.977f,8.08f,.69f,.07f,.42f,OAKDARK);
        taper(-3.68f,1.05f,8.09f,.32f,.29f,.05f,9,LINEN);
        for (int j = -1; j <= 1; j++)
            ball((V){-3.65f+j*.16f,1.18f,8.08f+(j ? -.1f : .11f)},.13f,HONEYPINE);
        jar((V){-3.06f,1.05f,8.27f},.13f,.21f,MILL_BLUE);
    }
    taper(3.46f,.98f,8.1f,.29f,.51f,.44f,12,MILL_BLUE);
    taper(3.46f,1.41f,8.1f,.48f,.43f,.022f,12,0x78c8cc);
    if (roostTray(p) != SOFT_BRUSH) {
        limb((V){3.77f,1.46f,8.32f}, (V){3.15f,1.48f,7.72f}, .07f, .048f, 6, HONEYPINE);
        box3(3.13f,1.47f,7.72f,.14f,.064f,.16f,OAK);
        box3(3.13f,1.54f,7.72f,.13f,.116f,.145f,LINEN);
    }
}

void roostScene(const Game *g) {
    const Save *p = &g->p;
    const Color color = fabric(p);
    const float t = g->poseTime * DT;
    rug(0,0,2.52f,color,0xe7b779);
    for (int side = -1; side <= 1; side += 2) {
        rug(0,4.52f*side,1.36f,color,0xe7b779);
        for (int j = -1; j <= 1; j++) {
            float x = side*3.41f, z = j*5;
            taper(x,3.93f,z,.031f,.034f,1.06f,4,INKY);
            coachLight(x,3.17f,z,.33f,color,true);
            glowPool(DRAGON_HOUSE,x,z,2.85f,79,0xffc57a);
        }
    }
    coachLight(-3.4f,.98f,-8.77f,.245f,color,true);
    for (int i = 0; i < ROOST_GUESTS; ++i) {
        coachLight((i-2.5f)*.51f,2.21f,7.66f,.14f,postCoat(i)[0],roostStays(p) & (1 << i));
        settleIn(g,i,t,color);
    }
    int start = nv;
    for (int i = -3; i <= 3; ++i) {
        const float y = (1-.156f*fabsf((float)i))*(.93f+.11f*sinf(t*5+i));
        limb((V){i*.21f,.49f,7.36f},(V){i*.21f+.087f*sinf(i+t*5),.51f+y,7.43f},.171f,.017f,5,
             i%2 ? 0xff8a33 : FIRELIGHT);
    }
    lit(start);
    glowPool(DRAGON_HOUSE,0,6.27f,3.1f,135,0xff9654);
    seating(p,color);
    meal(p);
    if (g->page == WING_PAGE && flyerAsks(p, g->winds.pick)) {
        // At the bell, the chosen flyer steps onto the round rug.
        const int who = g->winds.pick;
        if (who != ON_CINDER)
            drakeCoat(postCoat(who));
        bellwingGrown(true);
        drake((V){0, .02f, 0}, -2.3f + .1f*sinf(t*.7f), t*.8f, 1.3f, 0, 0,
              who == ON_CINDER ? finerOn(p, BELLWING_PLACE) : -1);
        bellwingGrown(cinderGrown(p));
        drakeCoat(NULL);
        contact(DRAGON_HOUSE,0,0,1.3f,1.1f,140);
    }
}

bool roostCamera(const Game *g) {
    if (g->p.area == DRAGON_HOUSE && g->page == WING_PAGE) {
        eye = (V){-4.2f,2.3f,-4};
        yaw = atan2f(3,4.2f);
        pitch = .1f;
        return true;
    }
    if (g->page != TALK)
        return false;
    if (g->p.area == HOME && g->dialog == BED && roostBuilt(&g->p)) {
        eye = (V){-1.78f,2.06f,1.02f};
        yaw = atan2f(-1.22f,2.38f);
        pitch = .467f;
        return true;
    }
    if (g->p.area == FIELD && g->dialog == ROOST_DOOR) {
        eye = (V){ROOST_X-7.64f,ground(ROOST_X,ROOST_Z)+3.85f,ROOST_Z-2.58f};
        yaw = atan2f(ROOST_X-eye.x,ROOST_Z-eye.z);
        pitch = .311f;
        return true;
    }
    if (g->p.area != DRAGON_HOUSE)
        return false;
    if (g->dialog >= ROOST_BED && g->dialog < ROOST_BED + ROOST_GUESTS) {
        const int i = g->dialog - ROOST_BED;
        const float s = ROOST_SIDE(i), z = ROOST_ROW(i);
        // Look over the open end of the rail, from the side the traveler
        // isn't standing on. Keep the eyes clear of the lower caption.
        const float end = g->p.z > z ? -1 : 1;
        eye = (V){4.26f*s,2.31f,z+end*2.18f};
        yaw = atan2f(7.7f*s-eye.x,z-eye.z);
        pitch = .433f;
        return true;
    }
    if (g->dialog == ROOST_SEAT || g->dialog == ROOST_LAMP) {
        Point at = roostSeat(&g->p);
        eye = (V){.25f,2.46f,at.z*.44f};
        yaw = atan2f(at.x-eye.x,at.z-eye.z);
        pitch = .47f;
        return true;
    }
    if (g->dialog == ROOST_GUESTBOOK) {
        eye = (V){0,2.69f,-.88f};
        yaw = atan2f(8*ROOST_SIDE(roostGuest(&g->p)),ROOST_ROW(roostGuest(&g->p))-eye.z);
        pitch = .21f;
        return true;
    }
    return false;
}
