#include "dungeon.h"
#include "interface.h"
#include <stdlib.h>

static float liftProgress(const Game *g) {
    float u = clamp(g->pilot.age / 13.f, 0, 1);
    return u * u * (3 - 2 * u);
}
static float poolY(const Game *g, int i) {
    int level = lockLevel(g->p.skiff, i);
    float y = level * .61f + .132f;
    if (g->page == LOCK_PILOT && g->pilot.motion == BOAT_LIFT && i == g->p.skiff % POOLS)
        y += (lockLevel(g->pilot.from, i) - level) * .61f * (1 - liftProgress(g));
    return y;
}

static void hull(V at, float scale) {
    // A folded school letter. A red wax seal holds the sail together.
    for (int k = -1; k <= 1; k += 2) {
        float x = at.x, y = at.y, z = at.z, s = scale;
        V left = {x - 1.23f * s, y + .61f * s, z}, right = {x + 1.23f * s, y + .61f * s, z};
        V tip = {x, y + 1.38f * s, z - .141f * s};
        V a = {x - .72f * s, y - .18f * s, z + k * .41f * s},
          b = {x + .72f * s, y - .18f * s, z + k * .41f * s};
        V edge = {x, y + .35f * s, z + k * .54f * s};
        tri(left, a, edge, 0xffe1a1);
        tri(right, edge, b, 0xfbc476);
        tri(edge, a, b, 0xde824d);
        tri(left, right, edge, PEARL);
        tri(edge, tip, (V){x - .81f * s, y + .36f * s, z}, 0xffefb5);
        tri(edge, tip, (V){x + .81f * s, y + .36f * s, z}, 0xffbd53);
    }
    taper(at.x, at.y + scale * 1.29f, at.z - .141f * scale, .22f * scale, .134f * scale,
          .22f * scale, 6, 0xd84631);
}

static void lockGate(const Game *g, int a, int b) {
    bool ns = b - a == 3, channel = basins[a].gates & (1 << b);
    float y = poolY(g, a), h = poolY(g, b), top = fmaxf(y, h);
    bool open = channel && fabsf(y - h) < .01f;
    Point p = basinCenter(a);
    float x = p.x + (ns ? 0 : 2), z = p.z + (ns ? 2 : 0);
    box3(x, 0, z, ns ? 2 : .12f, open ? top + .02f : top + .124f, ns ? .12f : 2,
         channel ? 0x89604b : 0x18203a);
    if (!channel)
        return;
    box3(x, top, z, ns ? 1 : .176f, open ? .076f : .21f, ns ? .176f : 1,
         open ? 0x76ffe1 : 0xd07738);
    for (int s = -1; s <= 1; s += 2)
        taper(x + (ns ? s : 0), top, z + (ns ? 0 : s), .24f, .15f, .48f, 5,
              open ? MOONLIT : SUNLIT);
}

void lockWaters(const Game *g, float t) {
    static const Color water[] = {0x295276, 0x228f99, 0x64c7ae};
    int state = g->p.skiff, which = state % POOLS;
    for (int i = 0; i < POOLS; i++) {
        Point p = basinCenter(i);
        int level = lockLevel(state, i);
        float y = poolY(g, i);
#if defined(__APPLE__)
        int waterStart = nv;
#endif
        box3(p.x, -.01f, p.z, 1.982f, y + .01f, 1.982f, water[level]);
#if defined(__APPLE__)
        appleWaterLevel(waterStart, y);
#endif
        for (int j = 0; j < 6; j++) {
            float x = p.x - 1.51f + .55f * j + .14f * sinf(2 * t + j),
                  z = p.z + 1.48f * cosf(.568f * t + 2.19f * j + i);
            tri((V){x - .36f, y + .024f, z}, (V){x + .33f, y + .029f, z},
                (V){x + .11f, y + .029f, z + .11f}, 0xacffed);
        }
        if (i % 3 != 2)
            lockGate(g, i, i + 1);
        if (i < 9)
            lockGate(g, i, i + 3);
        if (basins[i].lift) {
            dais(p.x, y + .041f, p.z, 1.67f, .22f, 12, 0x934932);
            dais(p.x, y + .05f, p.z, 1.61f, .139f, 12, SUNLIT);
        }
        if (i == POST_POOL) {
            dais(p.x, y + .055f, p.z, 1.47f, .18f, 12, PEARL);
            rune(RUNE_STAR, (V){p.x, y + .063f, p.z}, 1.03f, false, SUNLIT);
        }
        if (i == DEN_POOL && !(g->p.works & PURL_FREE)) {
            for (int k = -2; k <= 2; k++)
                box3(5.52f, 1.29f, 2 + k * .34f, .081f, .88f, .081f, 0x6c3833);
            box3(5.52f, 2.097f, 2, .112f, .098f, .92f, SUNLIT);
        }
    }
    Point c = basinCenter(which);
    if (g->page == LOCK_PILOT && g->pilot.motion != BOAT_LIFT) {
        Point first = basinCenter(g->pilot.from % POOLS);
        float v = 1 - liftProgress(g);
        c.x += (first.x - c.x) * v;
        c.z += (first.z - c.z) * v;
    }
    hull((V){c.x, poolY(g, which) + .084f + .059f * sinf(t * 2.15f), c.z}, 1.06f);
}

// Native text and icons follow the projected centre of the physical water
// surface. Keep the readable level number even when colour is unavailable.
// The number labels and the water must share a projection, including in fit checks.
void pilotView(void) {
    yaw = 0;
    pitch = 1.336f;
    eye = (V){0, 18.43f, -4.29f};
}
static Point labelAt(const Game *g, int i) {
    Point p = basinCenter(i);
    float dy = poolY(g, i) - eye.y, dz = p.z - eye.z;
    float k = 435.2f * lensScale / (dz * cosf(pitch) - dy * sinf(pitch));
    return (Point){PILOT_MID + p.x * k, 240 - (dy * cosf(pitch) + dz * sinf(pitch)) * k};
}
static const char *helpFor(int key) {
    switch (key) {
    case UP:
        return "Sail up";
    case DOWN:
        return "Sail down";
    case LEFT:
        return "Sail left";
    case RIGHT:
        return "Sail right";
    case A:
        return "Turn this lift";
    }
    return "Letter sent";
}

void pilotPanel(const Game *g) {
    const Helmsman *v = &g->pilot;
    int state = g->p.skiff, which = state % POOLS;
    bool done = which == POST_POOL;
    for (int i = 0; i < POOLS; i++) {
        Point p = labelAt(g, i);
        int x = roundf(p.x), y = roundf(p.z);
        Color c = i == which ? GOLD : TEAL;
        if (i == which || i == POST_POOL || (i == DEN_POOL && !(g->p.works & PURL_FREE))) {
            int img = i == which ? I_PIN : i == POST_POOL ? I_BOOK : I_PAW;
            rect(x - 14, y - 38, 28, 26, INK, 224);
            icon(x - 12, y - 37, 24, img, i == POST_POOL ? GOLD : CREAM);
        }
        int w = basins[i].lift ? 48 : 26;
        rect(x - w / 2, y + 8, w, 26, INK, 216);
        if (basins[i].lift) {
            if (TOUCH_UI)
                icon(x-22,y+10,21,I_UPDRAFT,GOLD);
            else
                label(x - 17, y + 9, 0, GOLD, "A");
        }
#if defined(__APPLE__)
        // These directions deliberately include shut gates and uneven
        // levels. The ordinary lock input explains why a move failed.
        int dx = i%3 - which%3, dz = i/3 - which/3;
        if (TOUCH_UI && !done && (i == which ? basins[i].lift != 0 :
                                  abs(dx)+abs(dz) == 1)) {
            int key = i == which ? A : dx < 0 ? LEFT : dx > 0 ? RIGHT : dz > 0 ? UP : DOWN;
            touchCell(x-39,y-35,78,70,TOUCH_ACTION,i,key);
            char name[64];
            snprintf(name,sizeof name,"%s %s",i == which ? "Lift at" : "Sail to",basins[i].name);
            touchName(name);
        }
#endif
        label(x + (basins[i].lift ? 4 : -6), y + 9, 0, c, "%d", 1 + lockLevel(state, i));
    }
    panel(375, 13, 253, 453);
    label(395, 29, 1, GOLD, "Paper Lock");
    icon(394, 78, 24, I_BOOK, CREAM);
    label(425, 78, 0, CREAM, "To school post");
    icon(394, 109, 24, g->p.works & PURL_FREE ? I_CHECK : I_PAW, TEAL);
    label(425, 109, 0, TEAL, "%s", g->p.works & PURL_FREE ? "Otter freed" : "Otter at Den");
    rect(395, TOUCH_UI ? 138:149, 213, 2, SELECTED, 255);
    label(395, TOUCH_UI ? 145:161, 0, GOLD, "%s   /   Level %d", basins[which].name, 1 + lockLevel(state, which));
    const char *msg = "Sail between equal numbers. A turns a gold lift.";
    if (TOUCH_UI)
        msg = "Tap a neighbor at the same level. Tap your gold ring to lift.";
    if (done)
        msg = TOUCH_UI ? "Letter delivered! The west seal is open." :
                         "Letter delivered! The west seal is open. A to leave.";
    else if (v->age < 155)
        switch (v->motion) {
        case PURL_SAVED:
            msg = "A latch slips! The otter swims into the mill stream.";
            break;
        case NO_LIFT:
            msg = "No lift here. Sail to a gold ring to change levels.";
            break;
        case UNEVEN:
            msg = "Uneven water! Match the number on the other side.";
            break;
        case NO_GATE:
            msg = "Solid wall. Look for gates between the pools.";
            break;
        }
    paragraph(msg, TOUCH_UI?389:395, TOUCH_UI?172:201, TOUCH_UI?226:214, CREAM);
#if defined(__APPLE__)
    if (TOUCH_UI) {
        if (done) {
            touchButton(389,330,225,60,"Replay",X);
            touchButton(389,395,225,60,"Leave",A);
        } else {
            if (v->help) {
                rect(389,265,225,60,SELECTED,237);
                drawText(398,283,0,GOLD,helpFor(lockHint(state)),143);
                touchButton(548,265,66,60,"Hide",Y);
            } else touchButton(389,265,225,60,"Show next move",Y);
            touchButton(389,330,108,60,"Lift",A);
            touchButton(504,330,110,60,"Reset",X);
            touchButton(389,395,225,60,"Leave",B);
        }
        return;
    }
#endif
    rect(388, 302, 226, 36, SELECTED, 250);
    label(-501, 307, 0, GOLD, "%s",
          done      ? "Post delivered"
          : v->help ? helpFor(lockHint(state))
                    : "Y    Show next move");
    label(395, 352, 0, CREAM, "D-pad   Sail");
    label(395, 386, 0, CREAM, "%s", done ? "A   Leave    X   Replay" : "A   Lift     X   Reset");
    label(395, 422, 0, TEAL, "B   Leave");
}

void chooseRiver(Game *g) {
    bool field = g->row == 0;
    if (TOUCH_UI) {
        panel(27,24,586,442);
        icon(53,45,34,I_COMPASS,TEAL);
        label(100,45,1,GOLD,"The river compass");
        label(54,98,0,CREAM,"Seven bookmarks turn one key. Send water to");
        for (int i=0;i<2;++i) {
            bool chosen=i==g->row;
            int y=139+i*76;
            const char *name=i ? "Osier School" : "Gannet Farm";
            touchBox(53,y,534,69,9,chosen ? TEAL : 0x43617a,250);
            touchBox(54,y+1,532,66,8,chosen ? SELECTED : 0x1b2f44,255);
            icon(73,y+18,32,i ? I_BOOK : I_LEAF,chosen ? GOLD : MUTED);
            label(124,y+23,0,chosen ? GOLD : CREAM,"%s",name);
            if (chosen) label(471,y+23,0,CREAM,"Selected");
            touchRegion(53,y,534,69,i,chosen ? 0 : i ? DOWN : UP,0);
            touchName(name);
            touchStatus("",chosen);
        }
        paragraph(field ? "Feed the fields. Gather two fresh starblooms every dawn beside the red windmill."
                        : "Clear the school landing. Fish for river trout at the old school in Osier.",
                  55,302,532,TEAL);
        if (g->pilot.confirm) label(-320,379,0,GOLD,"This choice is permanent.");
        label(-320,430,0,CREAM,"%s",g->pilot.confirm ? "A   Confirm      B   Go back" :
                                                       "A   Review       B   Leave");
        return;
    }
    panel(35, 82, 570, 335);
    icon(56, 99, 33, I_COMPASS, TEAL);
    label(103, 97, 1, GOLD, "The river compass");
    label(58, 151, 0, CREAM, "Seven bookmarks turn one key. Send water to");
    row(g, 0, 58, 190, 524, "Gannet Farm");
    row(g, 1, 58, 236, 524, "Osier School");
    paragraph(
        field ? "Feed the fields. Gather two fresh starblooms every dawn beside the red windmill."
              : "Clear the school landing. Fish for river trout at the old school in Osier.",
        61, 293, 508, TEAL);
    label(58, 372, 0, GOLD, "%s",
          g->pilot.confirm ? "Permanent choice!    A   Confirm      B   Go back"
                           : "Up / Down        A   Review        B   Leave");
}
