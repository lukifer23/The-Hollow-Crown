#include "interface.h"
#include "rig.h"

static V side(Branch v, float x, float y) {
    return (V){v.x + cosf(v.yaw) * x, v.y + y, v.z - sinf(v.yaw) * x};
}
static V barkEdge(Branch v, float x) {
    return side(v, x, .021f * x * x);
}
// One ribbon of bark unfolds under the leaf. Its copper edges mark the
// full steering width. Each vein follows the simulation's swept curve.
static void bough(int door, float u) {
    enum { INTERVALS = 60 };
    int first = (int)fmaxf(-4, u * INTERVALS - 11);
    Branch a = branchAt(door, (float)first / INTERVALS);
    for (int i = first; i < INTERVALS; i++) {
        Branch b = branchAt(door, (i + 1.f) / INTERVALS);
        for (int sign = -1; sign <= 1; sign += 2) {
            V u0 = side(a, 0, 0), v0 = side(b, 0, 0);
            V u1 = barkEdge(a, 1.09f * sign), v1 = barkEdge(b, 1.09f * sign);
            V u2 = barkEdge(a, 2.56f * sign), v2 = barkEdge(b, 2.56f * sign);
            V u3 = barkEdge(a, 2.72f * sign), v3 = barkEdge(b, 2.72f * sign);
            quad(u0, u1, v1, v0, i % 2 ? 0x2d8593 : 0x2f8d90);
            quad(u1, u2, v2, v1, i % 2 ? 0x24616d : 0x285e77);
            quad(u2, u3, v3, v2, i % 4 ? 0xf8ae54 : 0xfff3ba);
            V lo = side(a, sign * 1.7f, -.67f), hi = side(b, sign * 1.7f, -.67f);
            quad(u3, v3, hi, lo, 0x713546);
            if (i % 3 == 1) {
                V mid = side(b, sign * .28f, .041f);
                tri(side(a, sign * 1.936f, .137f), mid, side(b, sign * .82f, .052f), 0x60bfad);
            }
            if (i > 0 && i % 6 == 0) {
                V tip = side(b, sign * 3.6f, .588f);
                V edge = side(b, sign * 3.29f, .08f);
                tri(u3, tip, edge, 0x339475);
                tri(u3, tip, v3, 0x81c855);
            }
        }
        a = b;
    }
}
static void lantern(Branch b, int i, int door, float t) {
    bool jump = i == HIGH_LIGHT;
    float x = pipLane(door, i), h = jump ? 1.96f : 1.033f;
    float bob = .055f * sinf(3.12f * t + i * 1.66f);
    V at = side(b, x, h + bob);
    // On the branch, a pool of light and two fins mark the lane and
    // give the rider a depth cue for the high spark.
    Color flash = jump ? 0x8effff : 0xffcb49;
    V left = side(b, x - .67f, h + .026f), right = side(b, x + .67f, h + .026f);
    V lo = addV(at, (V){0, -.514f, 0}), hi = addV(at, (V){0, .587f, 0});
    float spin = .787f * t;
    for (int j = 0; j < 6; j++) {
        float a = spin + j * PI / 3;
        V p = addV(at, (V){.368f * sinf(a), 0, .368f * cosf(a)});
        V q = addV(at, (V){.368f * sinf(a + PI / 3), 0, .368f * cosf(a + PI / 3)});
        tri(lo, p, q, j % 2 ? flash : (jump ? 0x187cc9 : 0xe65621));
        tri(hi, p, q, j % 2 ? 0xfffde7 : flash);
    }
    tri(lo, left, hi, flash);
    tri(lo, right, hi, flash);
    V core = addV(at, (V){-.391f * sinf(b.yaw), 0, -.391f * cosf(b.yaw)});
    tri(left, hi, core, jump ? 0x38e0ff : 0xfffeae);
    tri(core, hi, right, jump ? 0xdeffff : 0xfffcdb);
    float y = .13f + .021f * x * x;
    V pad = side(b, x, y);
    taper(pad.x, pad.y, pad.z, .634f, .478f, .045f, 8, flash);
    if (jump) {
        for (int k = 0; k < 2; k++) {
            float h = .481f + .321f * k;
            V point = side(b, x, h + .274f);
            for (int sign = -1; sign <= 1; sign += 2)
                limb(point, side(b, x + sign * .316f, h), .081f, .039f, 4, 0x77fff4);
        }
    }
}
static V petal(const Joint *leaf, float x, float y, float z) {
    return transform(leaf, (V){x, y, z});
}
static void board(V root, Branch track, const LeafRun *r) {
    // Two folded blades are bound along a bowed midrib. Angle the deck
    // with the heels. The crosswise veins all point toward the nose.
    Joint j;
    rootJoint(&j, root, track.yaw, 1);
    rotateJoint(&j, &j, (V){0}, .873f * track.slope - .116f * r->lift, 0, -.168f * r->lean);
    for (int s = -1; s <= 1; s += 2) {
        V inside = {0}, edge = {0}, rim = {0};
        for (int k = 0; k <= 10; k++) {
            float u = k * .1f;
            float z = -1.16f + 2.63f * u, h = .422f * powf(fabsf(z * .69f), 3);
            float w = .716f * s * powf(fmaxf(.001f, sinf(PI * u)), .694f);
            V a = petal(&j, 0, h - .06f, z), b = petal(&j, w, h + .089f, z),
              c = petal(&j, w * 1.149f, h + .147f, z);
            if (k) {
                quad(inside, edge, b, a, k % 2 ? 0x8cc947 : 0x509945);
                quad(edge, rim, c, b, 0xffbb38);
                tri(b, addV(a, (V){0, .085f, 0}), addV(inside, (V){0, .071f, 0}), 0xddd73f);
                limb(inside, a, .052f, .049f, 4, 0xffe467);
            }
            inside = a;
            edge = b;
            rim = c;
        }
        V tail = petal(&j, .096f * s, .132f, -1.06f);
        for (int jx = 0; jx < 7; jx++) {
            float w = 1 - jx / 7.f;
            V back = petal(&j, s * (.183f + .124f * jx + .106f * sinf(jx + renderTravel(r->tick) * .22f)), .087f,
                           -1.4f - jx * .297f);
            tri(tail, addV(tail, (V){0, .13f * w, 0}), back, jx % 2 ? 0xffcf53 : 0xc3ff94);
            tail = back;
        }
    }
}
static void finishFlash(const LeafRun *r, float u) {
    float t = 1 - renderFlash(r->flash) / 25.f;
    Branch node = branchAt(r->door, u);
    float x = r->lane;
    for (int i = 0; i < 17; i++) {
        float a = i * 2.364f;
        V col = side(node, x + cosf(a) * (.44f + t * 1.56f),
                     1 + r->lift + sinf(a) * (.49f + t * .973f));
        float d = .079f * (1 - t);
        taper(col.x, col.y, col.z, d, 0, d * 2.571f, 4, i % 2 ? 0xfff286 : 0x93ffff);
    }
}
void leafScene(const Game *g) {
    const LeafRun *r = &g->leaf;
    if (r->state == MAP_OF_MARCH) {
        streetMap(g);
        return;
    }
    int door = r->door;
    float age = renderTravel(r->tick);
    float u = age / rideLength(g->opt.mode), t = age * DT;
    Branch track = branchAt(door, u);
    Branch ahead = branchAt(door, fminf(1, u + .043f));
    yaw = track.yaw + .515f * remainderf(ahead.yaw - track.yaw, 2 * PI);
    float d = 5.11f;
    V follow = side(track, r->lane * .496f, 0);
    float loft = clamp(1 - u * 13, 0, 1);
    float h = 4.18f + 4.39f * track.slope + .29f * r->lift + .45f * loft;
    pitch = atan2f(h - 1.12f, d) - .177f + .218f * loft;
    eye = (V){follow.x - d * sinf(yaw), follow.y + h, follow.z - d * cosf(yaw)};
    if (r->state == LANDED_LEAF) {
        eye = (V){track.x - 2.31f, track.y + 2.18f, track.z + 5.42f};
        yaw = PI - .422f;
        pitch = .128f;
        livingWood(g);
        // The leaf folds away under the threshold. Stand on the path
        // in exactly the same place as the step-down command.
        Game landed = *g;
        landed.page = PLAY;
        landed.stride = landed.walk = landed.moving = 0;
        landed.p.riding = 0;
        landed.p.weapon = 0;
        traveler(&landed, (V){track.x, track.y - .127f, track.z}, PI);
        stats.actors = 1;
        return;
    }
    livingWood(g);
    bough(door, u);
    for (int i = 0; i < ROOT_LIGHTS; i++)
        if (!(r->caught & (1 << i)) && pipT(i) > u - .033f)
            lantern(branchAt(door, pipT(i)), i, door, t);
    // Contact ellipse tethered to the curved floor. It stays on
    // the branch when the leaf jumps clear of it.
    V mid = side(track, r->lane, .02f + .021f * r->lane * r->lane);
    V prev = {0};
    for (int j = 0; j <= 12; j++) {
        float a = j * PI / 6;
        float x = r->lane + cosf(a) * .656f, z = sinf(a) * 1.025f;
        V edge = side(track, x, .033f + .021f * x * x - z * tanf(track.slope));
        edge.x += sinf(track.yaw) * z;
        edge.z += cosf(track.yaw) * z;
        if (j)
            tri(mid, prev, edge, 0x17425c);
        prev = edge;
    }
    V feet = side(track, r->lane, .274f + r->lift + .021f * r->lane * r->lane);
    if (renderFlash(r->flash))
        finishFlash(r, u);
    board(feet, track, r);
    traveler(g, feet, track.yaw);
    stats.actors = 1;
}

void leafPanel(const Game *g) {
    const LeafRun *r = &g->leaf;
    const char *name = sites[BAKER + r->door].name;
    if (r->state == MAP_OF_MARCH) {
        panel(116, 18, 408, 56);
        label(-320, 27, 1, GOLD, "The Drowned March");
#if defined(__APPLE__)
        if (TOUCH_UI) {
            int side=TOUCH_MOVE_RIGHT ? 177 : 16;
            touchBox(16,363,608,43,9,INK,236);
            label(-320,372,0,TEAL,"%s",roadOpen(&g->p) ?
                  "Three lamps lead from Osier to the bell." : "Four towers guard the sunken bell.");
            touchBox(side,412,447,60,9,INK,236);
            label(-side-224,430,0,CREAM,"%s",TOUCH_MOVE_RIGHT ?
                  "Drag on the right to turn the city" : "Drag on the left to turn the city");
            touchButton(TOUCH_MOVE_RIGHT ? 16 : 469,412,155,60,"Return",A);
            return;
        }
#endif
        panel(47, 386, 546, 76);
        label(-320, 394, 0, TEAL, "%s", roadOpen(&g->p)
              ? "Three lamps lead from Osier to the bell."
              : "Four towers guard the sunken bell.");
        label(-320, 426, 0, CREAM, "Left / Right   Turn the city       A   Return");
        return;
    }
    if (r->state == LOFT) {
        panel(41, 20, 558, 84);
        label(-320, 27, 1, GOLD, "A Light at Every Door");
        label(-320, 68, 0, CREAM, "Choose a bough     /     Catch %d sparks to light a house",
              lightsNeeded(g->opt.mode));
#if defined(__APPLE__)
        if (TOUCH_UI) {
            for (int i=0;i<ROOT_HOUSES;++i) {
                int x=16+i*154;
                bool on=i==r->door, lit=g->p.windows&(1<<i);
                touchBox(x,343,146,60,9,on?GOLD:0x486780,245);
                touchBox(x+2,345,142,56,7,on?SELECTED:INK,244);
                icon(x+18,357,32,g->p.lanterns&(1<<i) ? I_SPARK : I_LAMP,lit?GOLD:MUTED);
                label(x+65,361,0,on?GOLD:CREAM,"%d",i+1);
                if (lit) icon(x+101,360,24,I_CHECK,TEAL);
                touchCell(x,343,146,60,TOUCH_BOUGH,i,0);
                touchName(sites[BAKER+i].name);
            }
            touchBox(16,410,286,60,9,INK,236);
            drawText(-159,428,0,GOLD,name,268);
            touchButton(309,410,147,60,"Ride",A);
            touchButton(463,410,161,60,"Step down",B);
            return;
        }
#endif
        panel(41, 351, 558, 109);
        for (int i = 0; i < ROOT_HOUSES; i++) {
            int x = 199 + 64 * i;
            Color col = g->p.windows & (1 << i) ? GOLD : MUTED;
            if (i == r->door)
                rect(x - 3, 359, 54, 34, SELECTED, 255);
            icon(x, 363, 24, g->p.lanterns & (1 << i) ? I_SPARK : I_LAMP, col);
            label(x + 26, 364, 0, col, "%d", i + 1);
        }
        label(-320, 397, 0, GOLD, "<    %s    >", name);
        label(-320, 427, 0, CREAM, "Left / Right     Choose      A   Ride      B   Step down");
    } else if (r->state == LANDED_LEAF) {
        panel(65, 25, 510, 83);
        label(-320, 34, 1, GOLD, "%s", name);
        const char *result = r->newLight ? (g->p.xp == MAX_XP ? "Window lit    XP full" : "Window lit    +10 XP")
                             : r->lit    ? "Home again"
                                         : "A little more light";
        if (r->newStar && r->coins)
            label(-320, 73, 0, CREAM, "%d / 5    %s    +%d coin%s", r->points, result,
                  r->coins, r->coins == 1 ? "" : "s");
        else
            label(-320, 73, 0, CREAM, "%d / 5    %s%s", r->points, result,
                  r->newStar ? "    Purse full" : "");
        panel(32, 374, 576, 86);
        label(-320, 383, 0, TEAL, "%s",
              !r->lit ? "Try steering into the gold sparks."
              : g->p.windows == EVERY_DOOR && !g->p.secondFire
                  ? "Four lights! Tell Wick by the west road."
              : r->newStar ? "Every spark! A star for this house."
                           : "Jump with Y to reach the high blue spark.");
        label(-320, 421, 0, CREAM, "A   Choose a bough    X   Again    B   Visit the door");
        if (g->saved) {
            rect(533, 113, 82, 30, INK, 212);
            label(542, 116, 0, TEAL, "Saved");
        }
    } else if (r->state == FOLDED) {
        panel(99, 164, 442, 135);
        label(-320, 188, 1, GOLD, "Leaf ride paused");
        if (TOUCH_UI) {
            touchButton(112,227,148,60,"Resume",A);
            touchButton(267,227,261,60,"Return to the tree",B);
        } else label(-320, 247, 0, CREAM, "A   Resume       B   Return to the tree");
    } else {
        touchButton(270,15,100,63,"Pause",START);
        touchButton(TOUCH_MOVE_RIGHT ? 17:514,340,109,68,"Jump",Y);
        panel(16, 15, 237, 63);
        label(33, 22, 0, CREAM, "%s", name);
        rect(33, 54, 202, 9, 0x364c5a, 255);
        rect(33, 54, (int)(202.f * r->tick / rideLength(g->opt.mode)), 9, TEAL, 255);
        panel(426, 15, 198, 63);
        for (int j = 0; j < ROOT_LIGHTS; j++)
            icon(441 + j * 34, 24, 27, I_SPARK,
                 r->caught & (1 << j) ? GOLD
                 : j == HIGH_LIGHT    ? TEAL
                                      : 0x625b6e);
        int need = lightsNeeded(g->opt.mode) - r->points;
        if (need > 0)
            label(-525, 50, 0, CREAM, "%d more to light", need);
        else
            label(-525, 50, 0, GOLD, "%d / 5    Lit!", r->points);
        if (!storyGuide(g))
            return;
        int length = rideLength(g->opt.mode);
        int next = 0;
        while (next < ROOT_LIGHTS &&
               ((r->caught & (1 << next)) || r->tick >= (pipT(next) + .025f) * length))
            next++;
        if (next < ROOT_LIGHTS) {
            bool high = next == HIGH_LIGHT;
            // The lane indicator projects onto the moving branch, so
            // the steering direction stays clear even through an S bend.
            int target = 320 + (int)roundf(pipLane(r->door, next) * 31);
            int rider = 320 + (int)roundf(r->lane * 31);
            rect(226, 382, 188, 28, INK, 189);
            rect(240, 395, 160, 2, MUTED, 194);
            icon(target - 11, 385, 22, I_SPARK, high ? 0x54ecff : GOLD);
            rect(rider - 2, 382, 5, 7, CREAM, 255);
            rect(rider - 2, 403, 5, 7, CREAM, 255);
            if (next == 0 || high) {
                bool now = high && pipT(next) * length - r->tick < 34;
                rect(126, 422, 388, 40, INK, 218);
                label(-320, 430, 0, now ? TEAL : CREAM, "%s",
                      !high ? (TOUCH_UI ? (TOUCH_MOVE_RIGHT ? "Drag on the right to steer" : "Drag on the left to steer") : "Steer with the stick or Left / Right")
                      : now ? (TOUCH_UI ? "Jump now!" : "Y    Jump now!")
                            : "Blue spark ahead    /    Get ready");
            }
        }
    }
}
