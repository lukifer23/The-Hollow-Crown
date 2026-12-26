#include "dungeon.h"
#include "humanoid.h"

static const Guest painter = {1, 3, 4, 5, 1, PATCHWORK};
enum { PINEWOOD = 0x86472f, WALNUT = 0x512f3a, PLANK_TOP = 0xeab265,
       CASE_BRASS = 0xffbc4f, SKYBLUE = 0x3686a4, FOAM = 0xffefca, DOCK = 0x315679 };
static V spot(int id) {
    const Site *s = sites + id;
    return (V){s->x, ground(s->x,s->z), s->z};
}
static void aimAt(V from,V to) {
    eye = from;
    yaw = atan2f(to.x-eye.x, to.z-eye.z);
    pitch = atan2f(eye.y-to.y,dist(to.x-eye.x,to.z-eye.z));
    setSightline();
}
static void sword(V base,V tip, Color cap) {
    V along = {tip.x-base.x, tip.y-base.y, tip.z-base.z};
    V guard = addV(base,scaleV(along,.23f));
    limb(base, guard, .032f,.037f,6,WALNUT);
    limb(guard, addV(base,scaleV(along,.28f)), .124f,.127f,8,cap);
    limb(addV(base,scaleV(along,.28f)), tip,.066f,.05f,8,FOAM);
    limb(tip,addV(tip,scaleV(along,.08f)),.059f,.027f,7,cap);
}
// Both players borrow the same pair of swords. Place the blade in
// the closed palm after the normal elbow and shoulder solver has run.
void practiceSword(const Rig *r, const Pose *p, bool dace) {
    V hand = grip(r,1), shaftDir = vector(r->pose+WAIST,shaft(p->arms));
    sword(addV(hand,scaleV(shaftDir,-.165f)),addV(hand,scaleV(shaftDir,.859f)),dace ? CASE_BRASS : 0x54dbd4);
}
static float swing(float a, float span) {
    return sinf(PI * clamp(a / span,0,1));
}
static float thrust(const FileView *f, bool dancer) {
    if (f->slow || f->mode != FILE_DUEL)
        return 0;
    if (!dancer)
        return f->wind && f->text == 1 ? swing(42-f->wind,32) : 0;
    int gap = plankTime(f) - f->age;
    if (f->wind)
        return f->text == 0 ? .98f*clamp((f->wind-34)/21.f,0,1) : 0;
    if (f->counter)
        return f->counter > 43 ? (f->counter - 43)/16.f : 0;
    if (f->second && f->age < 13)
        return 1 - f->age/13.f;
    if (plankMove(f) == FALSE_TAP && f->age <= 51)
        return .46f*swing(f->age-18,33);
    return clamp(1-gap/22.f,0,1);
}
void plankPose(const Game *g, Pose *p) {
    const FileView *f = &g->file;
    bool dace = f->first == -2;
    *p = (Pose){.role=-1,.elapsed=g->poseTime*DT,.breath=sinf(g->poseTime*.043f)};
    float effort = thrust(f,dace);
    float drift = dace ? f->there : f->here;
    int beat = f->age + f->counter + f->wind;
    if (f->slow) {
        p->phase = g->walk;
        p->stride = f->wind ? .31f : .8f;
        p->speed = 2.1f;
        p->lean = .12f;
        p->roll = .13f*drift;
        return;
    }
    float guard = !dace && f->parry ? fminf(1,f->parry*.28f) : 0;
    float cock = dace && f->mode==FILE_DUEL && !f->wind && !f->counter ?
        swing(plankTime(f)-f->age-7,49) : 0;
    p->weapon = SWORD;
    p->ready = 1;
    p->plant = .46f;
    p->phase = .71f + .08f*cosf(beat*.11f);
    p->stride = .28f;
    p->lean = .054f + .25f*effort;
    p->roll = -.097f * drift;
    p->turn = .28f - .57f*effort;
    p->lift = -.052f*effort;
    p->arms = (GuardPose){
        .right={.38f-.145f*effort-.26f*guard, 1.04f+.31f*cock+.18f*guard, .37f+.34f*effort},
        .left={-.5f, 1.1f-.18f*effort, -.044f-.33f*effort},
        .yaw=-.32f+.2f*effort + .6f*cock*drift - .78f*guard,
        .bend=-.76f-.48f*cock+.73f*effort+.53f*guard,.roll=-.67f};
}
static void fencingScene(const Game *g) {
    const FileView *f = &g->file;
    float run = f->slow && f->mode == FILE_CHASE ? (f->point + clamp((float)f->age/plankTime(f),0,1))*.37f : 0;
    float z = f->slow ? 26.25f+run : 28;
    float side = f->slow ? -.58f : -2.23f;
    aimAt((V){side,3.06f,z-4.96f}, (V){0,.553f,z});
    // Each chalk dash lies on a board. Leave the water visible between boards.
    for (int j=0; j<16; ++j)
        for (int i=-1;i<=1;++i)
            box3(i*.97f,.093f,24.25f+.5f*j,.049f,.009f,.159f,i ? 0xf7d682 : FOAM);
    static Game actor;
    for (int i=0;i<2;++i) {
        // Just the costume and the pose. Never move a real traveler or carry
        // their adventure gear, pet or mounted state into a borrowed exercise.
        const Save *p = &g->p;
        V at = {.97f*(i ? f->there : f->here),.08f,
                z + (i ? 1 : -1) * (f->slow ? .86f : 1.07f-.41f*thrust(f,i))};
        float facing = i && !f->slow ? PI : 0;
        actor.page = CASE_PAGE;
        actor.p = (Save){.area=FIELD, .x=at.x, .z=at.z, .yaw=facing, .hp=100,
            .skin=i?painter.skin:p->skin,.hair=i?painter.hair:p->hair,.style=i?painter.style:p->style,
            .coat=i?painter.coat:p->coat,.features=i?painter.features:p->features,
            .outfit=i?painter.outfit:p->outfit};
        if (!i)
            actor.p.stitching = p->stitching;
        actor.opt = g->opt;
        actor.file = *f;
        actor.file.first = i ? -2 : -1;
        actor.walk = f->age * .197f + .75f*i;
        actor.poseTime = g->poseTime;
        actor.tick = g->tick;
        contact(FIELD,at.x,at.z,.48f,.38f,150);
        traveler(&actor,at,facing);
    }
}
// The three wheels are cut to the same pitch. The little one turns
// backwards. A strip of brass on the rim lets you see them turning.
static void brassWheel(V center, float turn, int teeth) {
    float r=.0071f*teeth;
    limb(center,addV(center,(V){0,0,-.014f}),r*.86f,r*.86f,teeth,CASE_BRASS);
    V hub = addV(center,(V){0,0,-.015f});
    limb(hub,addV(hub,(V){0,0,-.004f}),.61f*r,.61f*r,teeth,WALNUT);
    for (int i=0; i<teeth; ++i) {
        float a=turn+i*2*PI/teeth;
        V dir={sinf(a),cosf(a),0};
        V rim=addV(center,(V){0,0,-.007f});
        limb(addV(rim,scaleV(dir,r*.78f)),addV(rim,scaleV(dir,r+.004f)),.014f,.009f,4,CASE_BRASS);
        if (i%3==0) {
            V axis=addV(hub,(V){0,0,-.008f});
            limb(axis,addV(axis,scaleV(dir,r*.67f)),.006f,.007f,4,i?CASE_BRASS:FOAM);
        }
    }
    limb(hub,addV(hub,(V){0,0,-.019f}),.013f,.012f,6,PLANK_TOP);
}

static void toy(float x, float y, float z, int age, bool close) {
    // Six full turns of the brass wheels in a full trip of the belt.
    float turn=age*(12*PI/348);
    box3(x,y,z,.72f,.046f,.268f,DOCK);
    box3(x,y+.046f,z,.506f,.037f,.237f,0x26b5c9);
    for (int i=-1;i<=1;i+=2) {
        float bank=x+.55f*i;
        box3(x+.566f*i,y+.045f,z,.154f,.112f,.256f,0x739644);
        box3(bank,y+.158f,z,.092f,.16f,.09f,FOAM);
        taper(bank,y+.316f,z,.16f,.032f,.103f,4,0xc44c31);
        box3(x+.32f*i,y+.082f,z,.038f,.115f,.082f,PINEWOOD);
        if (!close)
            continue;
        box3(bank+.059f*i,y+.349f,z+.023f,.015f,.091f,.021f,PINEWOOD);
        box3(bank,y+.159f,z-.093f,.028f,.087f,.005f,DOCK);
        for (int k=-1;k<=1;k+=2)
            box3(bank+.05f*k,y+.25f,z-.094f,.016f,.04f,.005f,SKYBLUE);
        for (int k=0;k<2;k++) {
            float px=x+i*(.512f+.133f*k), pz=z-.161f;
            box3(px,y+.152f,pz,.008f,.089f,.008f,WALNUT);
            taper(px,y+.19f,pz,.043f,.002f,.122f,6,0x276754);
        }
    }
    for (int j=0;j<9;j++)
        box3(x+(j-4)*.112f,y+.195f,z,.054f,.03f,.101f,PLANK_TOP);
    if (close) {
        box3(x,y+.265f,z+.087f,.461f,.014f,.009f,PINEWOOD);
        for (int j=-3; j<=3; ++j)
            box3(x+.126f*j,y+.221f,z+.087f,.006f,.049f,.006f,PINEWOOD);
        for (int i=0; i<9; ++i)
            box3(x+.097f*(i-4)+.024f*sinf(turn+i),y+.084f,z-.156f+.037f*(i%3),
                 .023f+.012f*cosf(turn+i),.004f,.008f,0xb1f2e1);
        box3(x,y+.002f,z-.239f,.23f,.119f,.023f,WALNUT);
        for (int i=-1; i<=1; ++i)
            brassWheel((V){x+.126f*i,y+.073f,z-.267f},i?turn:(PI/9-turn*4/3),i?12:9);
    }
    // Five people ride the same belt. When the missing tooth comes
    // round, they keep their places, turn and lean out over the water.
    float phase=fmodf(age/348.f,1);
    float along=phase < .38f ? phase/.76f : phase > .62f ? .5f+(phase-.62f)/.76f : .5f;
    float rest=clamp(fminf((phase-.38f)*26,(.62f-phase)*26),0,1);
    for (int i=-2;i<=2;++i) {
        float u=along*1.48f-.74f+.107f*i;
        if (fabsf(u)>.482f)
            continue;
        float px=x+u;
        float depth=z-.024f;
        Color coat=(Color[]){0xa52e45,0x489c87,0x7953a1,0xd7731d,0x2565aa}[i+2];
        float hop=.008f*(1-rest)*fabsf(sinf(79*u));
        taper(px,y+.226f,depth,.036f,.022f,.072f+hop,6,coat);
        float h=y+.294f+hop-.009f*rest, look=depth-.026f*rest;
        taper(px,h,look,.025f,.02f,.043f,6,FOAM);
        if (close) {
            taper(px,h+.034f,look,.038f,.026f,.021f,7,shade(coat,.62f));
            if (i%2==0)
                taper(px,h+.05f,look,.024f,.005f,.031f,6,coat);
            float hand=px+.033f-.049f*rest;
            limb((V){px-.028f,h-.017f,depth},(V){hand,h-.047f,depth-.048f},.013f,.009f,5,coat);
        }
    }
    for (int i=-1;i<=1;i+=2) {
        float px=x+i*(.26f+.112f*sinf(turn+i)), pz=z-.081f;
        limb((V){px-.046f,y+.095f,pz},(V){px+.039f,y+.095f,pz},.008f,.022f,5,0xf08020);
        limb((V){px-.046f,y+.095f,pz},(V){px-.068f,y+.096f,pz},.004f,.022f,4,0xda5533);
    }
}
static void inkSun(float x,float y,float z) {
    taper(x,y,z,.042f,.042f,.005f,10,DOCK);
    for (int i=0; i<10; ++i) {
        float a=i*PI*.2f;
        V ray={sinf(a),0,cosf(a)};
        V p={x,y+.004f,z};
        limb(addV(p,scaleV(ray,.049f)),addV(p,scaleV(ray,.078f)),.008f,.003f,4,DOCK);
    }
}
static void standAt(const Game *g, bool close) {
    V s = spot(RIVER_CASE);
    float x=s.x, y=s.y, z=s.z;
    if (!close && (!inView(x,z,2.2f) || dist(x-eye.x,z-eye.z)>33 || behindHouse(FIELD,s,1.12f,2.68f)))
        return;
    for (int i=-1; i<=1; i+=2) {
        for (int j=-1; j<=1; j+=2)
            box3(x+i*.67f,y-.037f,z+j*.22f,.049f,.739f,.051f,PINEWOOD);
        box3(x+i*.783f,y+.08f,z+.315f,.044f,2.25f,.043f,WALNUT);
        taper(x+i*.783f,y+2.32f,z+.315f,.089f,.009f,.175f,6,CASE_BRASS);
    }
    box3(x,y+.68f,z,.851f,.129f,.377f,PINEWOOD);
    box3(x,y+.787f,z,.867f,.046f,.384f,CASE_BRASS);
    box3(x,y+.833f,z,.771f,.05f,.339f,DOCK);
    for (int i=-4; i<=4; ++i) {
        Color ink = i%2 ? DOCK : SKYBLUE;
        float a=x+.211f*i;
        box3(a,y+2.22f,z,.103f,.056f,.48f,ink);
        box3(a,y+2.083f,z-.471f,.102f,.16f,.018f,ink);
        box3(a,y+2.043f,z-.472f,.077f,.045f,.02f,FOAM);
    }
    for (int i=-1;i<=1;i+=2)
        box3(x+.739f*i,y+.872f,z+.277f,.021f,.59f,.022f,PLANK_TOP);
    box3(x,y+1.455f,z+.276f,.762f,.031f,.024f,FOAM);
    if (g->p.riverCase & CASE_CART) {
        toy(x,y+.89f,z,close?g->file.age:g->poseTime,close);
        for (int i=-1;i<=1;i+=2) {
            V center = {x+i*.596f,y+.226f,z-.313f};
            limb(center,addV(center,(V){0,0,-.062f}),.226f,.229f,12,WALNUT);
            limb(center,addV(center,(V){0,0,-.089f}),.106f,.11f,8,PLANK_TOP);
        }
    } else {
        box3(x,y+.884f,z,.274f,.023f,.155f,FOAM);
        if (close || dist(x-eye.x,z-eye.z)<7)
            inkSun(x,y+.909f,z);
        for (int i=-1; i<=1; i+=2)
            box3(x+.175f*i,y+.908f,z,.074f,.004f,.009f,DOCK);
    }
}
static void showFriends(const Game *g) {
    // The same clothes as their shop, stool and workshop. They've come
    // down to the water, on this side of the glass.
    V s = spot(RIVER_CASE);
    aimAt((V){s.x,1.76f,s.z-5.39f},(V){s.x,.75f,s.z-1.3f});
    static const Guest towns[] = {{1,1,4,4,2,SMITH_APRON},{4,1,5,4,2,FERRY_COAT},{0,1,6,2,5,POST_RIDER}};
    for(int i=0;i<4;++i) {
        float x=s.x+(i-1.5f)*1.031f;
        float z=s.z-1.35f+.14f*fabsf(i-1.5f);
        float y = ground(x,z);
        Guest who = i==2 ? painter : towns[i==3?2:i];
        if (i == 2) {
            who.outfit |= SITTING_DOWN;
            box3(x,y+.393f,z,.314f,.087f,.292f,PLANK_TOP);
            for (int j=-1; j<=1; j+=2) {
                box3(x+.251f*j,y,z-.226f,.041f,.421f,.043f,PINEWOOD);
                box3(x+.251f*j,y,z+.222f,.041f,1.07f,.043f,PINEWOOD);
            }
            box3(x,y+.918f,z+.226f,.299f,.126f,.054f,PINEWOOD);
        }
        figure(g,who,(V){x,y+(i==2?.02f:0),z},PI+.16f*(i-1.5f),0,168+i);
    }
}
static void littleKey(V s, Color color) {
    box3(s.x,s.y+.037f,s.z,.145f,.04f,.026f,color);
    for (int i=0;i<2;i++)
        box3(s.x+.12f-.069f*i,s.y+.043f,s.z-.056f,.017f,.047f,.036f,color);
    for (int j=0; j<8; ++j) {
        float a=j*PI*.25f,b=a+PI*.25f;
        limb((V){s.x-.187f+.059f*sinf(a),s.y+.057f,s.z+.059f*cosf(a)},
             (V){s.x-.187f+.059f*sinf(b),s.y+.057f,s.z+.059f*cosf(b)},.017f,.017f,5,color);
    }
}
static void tray(const Game *g, int id, bool close) {
    V s=spot(id);
    if (!close && (!inView(s.x,s.z,1.2f) || dist(s.x-eye.x,s.z-eye.z)>23))
        return;
    if (!close && behindHouse(FIELD,s,.86f,1.6f))
        return;
    bool sweets=id==SWEET_TRAY;
    float z=s.z;
    for(int i=-1;i<=1;i+=2) {
        box3(s.x+i*.48f,s.y-.019f,z,.042f,.824f,.116f,PINEWOOD);
        box3(s.x+i*.486f,s.y+.793f,z,.128f,.118f,.297f,sweets?0xdf5c66:DOCK);
    }
    box3(s.x,s.y+.79f,z,.733f,.064f,.283f,WALNUT);
    if (!sweets && (g->p.riverCase & CASE_SOLVED) && !(g->p.riverCase & CASE_CART))
        toy(s.x,s.y+.867f,z,close?g->file.age:g->poseTime,close);
    else if (!close && dist(eye.x-s.x,eye.z-z)>5) {
        box3(s.x,s.y+.855f,z,.349f,.031f,.24f,FOAM);
        box3(s.x,s.y+.888f,z,.184f,.035f,.028f,sweets?0xdb264f:CASE_BRASS);
        box3(s.x-.152f,s.y+.889f,z,.051f,.04f,.077f,sweets?0xdb264f:CASE_BRASS);
    } else {
        for (int i=-3; i<=3; ++i)
            box3(s.x+.1f*i,s.y+.855f,z,.049f,.021f,.24f,sweets && i%2 ? 0xef8191 : FOAM);
        box3(s.x,s.y+.877f,z,.291f,.012f,.162f,FOAM);
        littleKey((V){s.x+.042f,s.y+.853f,z+.026f},sweets?0xdb264f:CASE_BRASS);
        if (sweets) {
            box3(s.x-.289f,s.y+.892f,z+.026f,.088f,.025f,.016f,PLANK_TOP);
            box3(s.x+.127f,s.y+.905f,z-.051f,.032f,.029f,.029f,0xe84752);
            taper(s.x+.211f,s.y+.893f,z-.095f,.014f,.019f,.017f,7,0xfd8291);
        } else
            inkSun(s.x-.011f,s.y+.89f,z-.069f);
    }
}
static void waterMark(float x,float y,float z,float w,float d,Color c) {
    // Thin films on wood. A flat octagon has no buried sides or bottom.
    const float a=.41f*w, b=.41f*d;
    quad((V){x+a,y,z-d},(V){x-a,y,z-d},(V){x-w,y,z-b},(V){x+w,y,z-b},c);
    quad((V){x+w,y,z-b},(V){x-w,y,z-b},(V){x-w,y,z+b},(V){x+w,y,z+b},c);
    quad((V){x+w,y,z+b},(V){x-w,y,z+b},(V){x-a,y,z+d},(V){x+a,y,z+d},c);
}

static void wetBoots(void) {
    V p=spot(WET_STEPS);
    if (!inView(p.x,25.9f,2.2f) || dist(p.x-eye.x,25.9f-eye.z)>16)
        return;
    for(int i=0;i<8;i++) {
        // Walking toward the village (-z), left is +x. Keep every
        // impression on a plank, including both tips of the mended heel.
        float foot=i%2 ? -1 : 1;
        float x=p.x+.13f*foot,z=24.25f+.5f*i;
        float y=surface(FIELD,x,z)+.009f;
        waterMark(x+.014f*foot,y,z-.066f,.076f,.109f,0x303859);
        waterMark(x,y+.001f,z+.114f,.062f,.058f,0x31395d);
        if(dist(x-eye.x,z-eye.z)>6)
            continue;
        waterMark(x-.115f*foot,y,z+.028f,.012f,.018f,0x394768);
        waterMark(x+.086f*foot,y,z-.145f,.008f,.011f,0x394768);
        if(i%2==0) {
            waterMark(x,y+.002f,z+.115f,.049f,.049f,0xf7cc77);
            waterMark(x,y+.003f,z+.09f,.045f,.039f,0x31395d);
        }
    }
}
void bankDetails(const Game *g) {
    if (!riverOpen(&g->p))
        return;
    standAt(g,false);
    V at = spot(DACE);
    if (inView(at.x,at.z,2) && dist(eye.x-at.x,eye.z-at.z)<26 && !behindHouse(FIELD,at,1.37f,2.46f)) {
        figure(g,painter,at,.48f,5,167);
        for (int i=-1;i<=1;i+=2)
            if (dist(eye.x-at.x,eye.z-at.z)>9)
                limb((V){at.x+.93f+i*.19f,at.y+.94f,at.z+.23f},
                     (V){at.x+.92f-i*.21f,at.y+.072f,at.z+.19f+i*.034f},.034f,.06f,4,FOAM);
            else
                sword((V){at.x+.93f+i*.19f,at.y+.94f,at.z+.23f},
                  (V){at.x+.92f-i*.21f,at.y+.072f,at.z+.19f+i*.034f},i<0?CASE_BRASS:SKYBLUE);
    }
    if (!g->p.riverCase)
        return;
    tray(g,DRY_KEY,false);
    tray(g,SWEET_TRAY,false);
    wetBoots();
}
// Give the little figures their own close view and leave space for
// subtitles. The view of the crossing uses the real bridge at z=28.
bool caseScene(const Game *g) {
    if (g->p.area!=FIELD)
        return false;
    if (g->page == TALK && g->dialog == WET_STEPS) {
        V p=spot(WET_STEPS);
        aimAt(addV(p,(V){.041f,1.34f,.22f}),addV(p,(V){0,.09f,.499f}));
        wetBoots();
        return true;
    }
    if (g->page == TALK && (g->dialog == DRY_KEY || g->dialog == SWEET_TRAY)) {
        V p=spot(g->dialog);
        aimAt(addV(p,(V){.053f,1.57f,-.379f}),addV(p,(V){0,.841f,-.09f}));
        tray(g,g->dialog,true);
        return true;
    }
    if (g->page!=CASE_PAGE || g->file.kind!=RIVER_FILE || g->file.fromBook)
        return false;
    if (onPlank(g)) {
        fencingScene(g);
        return true;
    }
    if(g->file.mode==FILE_PIER) {
        V s=spot(DACE);
        aimAt(addV(s,(V){.27f,1.51f,2.35f}),addV(s,(V){0,.835f,0}));
        return false;
    }
    if (!g->file.byBridge && g->file.mode!=FILE_EXHIBIT)
        return false;
    if (g->file.mode==FILE_MEET || g->file.mode==FILE_NAME || g->file.mode==FILE_END ||
        (g->file.mode==FILE_REASON && !torsDrawing(g))) {
        showFriends(g);
        standAt(g,true);
        return true;
    }
    bool atCase = g->file.byBridge;
    V s=spot(atCase?RIVER_CASE:DRY_KEY);
    aimAt(addV(s,(V){.051f,1.595f,-1.373f}),addV(s,(V){0,g->file.mode==FILE_EXHIBIT?.91f:.73f,0}));
    if(atCase)
        standAt(g,true);
    else
        tray(g,DRY_KEY,true);
    return true;
}
