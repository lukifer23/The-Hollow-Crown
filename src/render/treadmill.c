#include "dungeon.h"
#include "humanoid.h"
#include "joinery.h"
#include "petlook.h"
#ifdef DF_IOS_PORT
#include "DFYard.h"
#endif

static float boardHeight(const Workshop *b,int lane) {
#ifdef DF_IOS_PORT
    (void)b;
    return dfYard.height[lane];
#else
    return treadHeight(b,lane);
#endif
}

// The treads replace the training mat for the duration of the exercise.
// Keep the handle above the projected danger line. The heavy head hangs
// from a pair of blocks so it can come back up without a second blow.
enum {
    BLACK_IRON = 0x32263a,
    VERDIGRIS = 0x258888,
    LIT_GEAR = 0xffde75,
    WARN_TREAD = 0xbf4234,
    PALE_LINK = 0xc8fced,
    BRAKE_INK = 0x274159
};

static void tooth(float x, float y, float z, float a, float r, Color c) {
    float co = cosf(a), si = sinf(a);
    V t = {x + co * r, y, z + si * r};
    V l = {x - si * r * .47f, y, z + co * r * .47f};
    V q = {x + si * r * .47f, y, z - co * r * .47f};
    tri(l, t, q, c);
    V end = {x - co * r * .79f, y, z - si * r * .79f};
    limb(end, (V){x, y, z}, r * .141f, r * .141f, 4, c);
}
static void spring(V at, float turn, float length, Color c) {
    V last = at;
    for (int i = 0; i <= 25; i++) {
        float a = turn + .923f * i;
        V p = {at.x + .194f * cosf(a), at.y + length * i * .04f, at.z + .194f * sinf(a)};
        limb(last, p, .051f, .051f, 5, c);
        last = p;
    }
}
// A forked head catches the two iron rails of a tread. A solid
// mallet obscured a whole traveler beneath a frozen arm.
static void pressFork(float x, float y, float z, float width, Color rim) {
    float half = .84f * width;
    for (int i = -1; i <= 1; i += 2) {
        float at = x + i * half;
        box3(at, y - .338f, z, .159f, .645f, .34f, BLACK_IRON);
        box3(at, y - .367f, z, .184f, .147f, .383f, BRASSY);
        box3(at, y + .172f, z, .17f, .207f, .37f, rim);
        taper(at, y + .377f, z, .123f, .083f, .105f, 6, BRASSY);
        for (int k = -1; k <= 1; k += 2)
            limb((V){at, y + .11f, z + .233f * k}, (V){at - .295f * i, y + .11f, z + .312f * k},
                 .058f, .043f, 5, rim);
    }
    limb((V){x - half, y + .11f, z - .312f}, (V){x + half, y + .11f, z - .312f}, .043f, .043f, 6,
         BRASSY);
}
static void mallet(V at, float w, Color metal) {
    box3(at.x, at.y - .293f * w, at.z, .608f * w, .586f * w, .374f * w, BLACK_IRON);
    for (int i = -1; i <= 1; i += 2) {
        box3(at.x + i * .418f * w, at.y - .314f * w, at.z, .073f * w, .628f * w, .397f * w, BRASSY);
        box3(at.x + i * .632f * w, at.y - .334f * w, at.z, .072f * w, .668f * w, .434f * w, metal);
        limb((V){at.x + i * .172f * w, at.y, at.z - .384f * w},
             (V){at.x + i * .172f * w, at.y, at.z + .384f * w}, .072f * w, .072f * w, 5, HONEYPINE);
    }
}
void hammerRail(const Game *g) {
    // Floor plates and a suspended demonstration piece. Nothing new
    // at standing height, even for an older save next to this wall.
    bool fixed = g->p.hammer & MEND_HAMMER;
    const Site *spot = sites + HAMMER_TREAD;
    float z = spot->z;
    float h = fixed ? 2.91f : 2.92f + .12f * sinf(3.5f * g->poseTime * DT);
    box3(-7.97f, 4.19f, z, .97f, .158f, .259f, OAKDARK);
    for (int i = -1; i <= 1; i += 2) {
        float x = -7.68f + i * .42f;
        limb((V){x, 4.21f, z}, (V){x, h + .231f, z}, .041f, .052f, 6, BRASSY);
        box3(-7.084f, .01f, z + .731f * i, 1.79f, .024f, .064f, BRASSY);
    }
    mallet((V){-7.68f, h, z}, 1.07f, fixed ? VERDIGRIS : WARN_TREAD);
    for (int i = 0; i < 3; ++i)
        tooth(-7.384f + i * .82f, .066f, z, 0, .373f, fixed ? PALE_LINK : LIT_GEAR);
    taper(spot->x, .056f, z, .52f, .49f, .027f, 10, BLACK_IRON);
    taper(spot->x, .084f, z, .39f, .38f, .021f, 10, fixed ? VERDIGRIS : BRASSY);
}
static void plank(const Workshop *b, int lane) {
    float h = boardHeight(b, lane), x = treadDot(lane);
    bool active = b->fighting && (b->lane == lane || b->step == 1) &&
                  (b->phase == TREAD_WARN || b->phase == TREAD_FALL);
    bool sweep = active && b->step == 1;
    bool next = b->fighting && b->step == 2 && !b->side && (b->lane + 2) % 3 == lane &&
                (b->phase == TREAD_WARN || b->phase == TREAD_FALL);
    Color rail = active && !sweep ? WARN_TREAD : next ? HONEYPINE : VERDIGRIS;
    box3(x, .043f, -.239f, 1.195f, h - .043f, 3.24f, BLACK_IRON);
    for (int i = 0; i < 6; i++)
        box3(x - .91f + i * .364f, h, -.239f, .175f, .026f, 3.22f,
             active && !sweep ? i & 1 ? 0xad3c30 : 0xaa382b
             : i & 1          ? 0x8b5849
                              : 0x99654f);
    for (int i = -1; i <= 1; i += 2) {
        box3(x + i * 1.119f, h, -.239f, .064f, .057f, 3.233f, rail);
        for (int j = 0; j < 5; j++)
            taper(x + i * 1.12f, h + .057f, -3.29f + j * 1.5f, .058f, .052f, .037f, 6, BRASSY);
    }
    if (sweep)
        box3(x, h + .029f, -.43f, 1.184f, .039f, 1.1f, WARN_TREAD);
    if (active || next) {
        int n = sweep ? 3 : 7;
        for (int j = 0; j < n; ++j) {
            float z = sweep ? -1.373f + .707f * j : -3.2f + .79f * j;
            float size = next ? .038f : .094f;
            limb((V){x - .97f, h + .091f, z}, (V){x + .97f, h + .091f, z + .43f}, size, size, 4,
                 next                     ? BRASSY
                 : b->phase == TREAD_FALL ? LINEN
                                          : LIT_GEAR);
        }
    }
    if (b->fighting)
        box3(x, h + .034f, TREAD_RAIL, 1.064f, .032f, .043f, PALE_LINK);
}
static void dial(const Workshop *b, int lane) {
    const float x = treadDot(lane), z = TREAD_LATCH + .08f, h = boardHeight(b, lane) + .038f;
    int index = treadGear(b, lane);
#ifdef DF_IOS_PORT
    float a=dfYard.turn[lane];
#else
    float a = index * PI * .5f;
    if (b->spark && b->bolt == lane)
        a -= 1.571f * b->spark / 14;
#endif
    bool powered = b->brake && !(b->cog & ((1 << (2 * lane)) - 1));
    Color c = powered && !index ? PALE_LINK : b->brake ? LIT_GEAR : HONEYPINE;
    taper(x, h, z, .694f, .63f, .149f, 12, BLACK_IRON);
    for (int j = 0; j < 8; ++j) {
        float t = a + j * PI * .25f;
        limb((V){x + .51f * cosf(t), h + .192f, z + .51f * sinf(t)},
             (V){x + .731f * cosf(t), h + .192f, z + .731f * sinf(t)}, .121f, .094f, 4, BRASSY);
    }
    taper(x, h + .149f, z, .619f, .583f, .123f, 12, c);
    taper(x, h + .271f, z, .514f, .514f, .029f, 12, index == 0 && powered ? VERDIGRIS : BRAKE_INK);
    tooth(x, h + .35f, z, a, .455f, c);
    if (powered)
        limb((V){x - 1.7f, .303f, z}, (V){x - .605f, h + .162f, z}, .075f, .086f, 6, LIT_GEAR);
    if (!index && powered)
        limb((V){x + .589f, h + .195f, z}, (V){x + 1.176f, .308f, z}, .071f, .071f, 6, PALE_LINK);
    if (b->brake && b->cog && treadReady(b, lane))
        tooth(x, h + .174f, 1.381f, PI / 2, .32f, LINEN);
}
static void service(const Game *g) {
    const Workshop *b = &g->bench;
    float x = treadDot(0), z = TREAD_RAIL;
    float low = boardHeight(b, 1) + .06f;
    for (int i = 0; i < 3; ++i)
        dial(b, i);
    box3(0, low, z, .772f, .034f, .55f, b->brake ? VERDIGRIS : BRAKE_INK);
    for (int i = -1; i <= 1; ++i)
        box3(i * .37f, low + .036f, z, .098f, .025f, .418f,
             b->brake     ? PALE_LINK
             : low < .21f ? LINEN
                          : BRASSY);
    box3(x, boardHeight(b, 0) + .045f, z, .71f, .052f, .558f, BLACK_IRON);
    spring((V){x - .49f, boardHeight(b, 0) + .1f, z}, 1, b->cog ? .395f : .85f,
           b->cog ? BRASSY : PALE_LINK);
    if (g->p.pets & WALKIES) {
        V at = {4.08f, .069f, -1.98f};
        stats.actors++;
        bigDog(&(Sitter){.at = at,
                         .size = .81f,
                         .turn = -1.84f,
                         .t = renderTravel(b->time) * DT,
                         .look = NOWHERE,
                         .mood = b->brake == 2 ? SIT_DOG : AT_HEEL,
                         .who = OUT_WITH_YOU});
        limb((V){.68f, low + .11f, z}, (V){at.x, .115f, at.z}, .047f, .041f, 5, LINEN);
    }
    if (!b->cog) {
        for (int i = 0; i < 4; ++i)
            tooth(x, .54f, 1.17f - i * .84f, -PI / 2, .31f, PALE_LINK);
    }
}
static void pressHead(const Game *g) {
    const Workshop *b=&g->bench;
    const float x = treadDot(b->lane), z = TREAD_LATCH, h = boardHeight(b, b->lane) + .061f;
    bool gap = b->phase == TREAD_OPEN || b->stop;
    bool sweep = b->step == 1;
#ifdef DF_IOS_PORT
    float rise=dfYard.rise;
#else
    float rise=treadHead(b);
#endif
    // The guide rails stay out of the player's reach. See the head
    // moving even with the player standing directly on the line.
    float y = .795f + rise * 2.49f;
    float hx = sweep ? x * rise : x;
    float hz = sweep ? -.43f : -.573f - .51f * rise;
    for (int i = -1; i <= 1; i += 2) {
        float edge = i * 3.996f;
        box3(edge, .07f, hz, .133f, 3.249f, .139f, BLACK_IRON);
        box3(edge, 3.15f, hz, .189f, .23f, .201f, BRASSY);
    }
    Color c = b->stop ? PALE_LINK : b->phase == TREAD_LOCK ? LIT_GEAR : WARN_TREAD;
    if (sweep) {
        limb((V){-3.94f, y, hz}, (V){3.94f, y, hz}, .124f, .124f, 8, BLACK_IRON);
        for (int i = 0; i < 3; ++i)
            pressFork(treadDot(i), y, hz, .99f, c);
    } else {
        limb((V){-3.94f, 3.27f, hz}, (V){3.94f, 3.27f, hz}, .052f, .052f, 6, BLACK_IRON);
        for (int s = -1; s <= 1; s += 2) {
            float f = hx + s * .84f;
            limb((V){f, 3.31f, hz}, (V){f, y + .199f, hz}, .073f, .061f, 6, BRASSY);
        }
        pressFork(hx, y, hz, 1, c);
    }
    for (int i = 0; i < 3; i++) {
        float px = treadDot(i);
        taper(px, boardHeight(b, i) + .04f, z, .411f, .388f, .159f, 8, BLACK_IRON);
        if (i != b->lane || b->blank)
            continue;
        float lift = gap ? .625f : .216f;
        taper(px, h + .131f, z, .22f, .203f, lift, 8, gap ? LIT_GEAR : HONEYPINE);
        taper(px, h + .131f + lift, z, .347f, .318f, .137f, 8, gap ? PALE_LINK : BRASSY);
        if (gap)
            tooth(x, h + 1.226f, z, -PI / 2, .294f, LINEN);
    }
    if (b->spark) {
#ifdef DF_IOS_PORT
        float flash=dfYard.flash;
#else
        float flash=b->spark;
#endif
        for (int j = 0; j < 7; ++j) {
            float t = (21 - flash) / 21.f, a = 2 * PI * j / 7;
            V p = {x + 1.21f * t * cosf(a), h + .47f + 1.22f * sinf(PI * t),
                   z + 1.21f * t * sinf(a)};
            taper(p.x, p.y, p.z, .065f, 0, .183f, 4, j & 1 ? LIT_GEAR : LINEN);
        }
    }
#ifdef DF_IOS_PORT
    DFYardArrow shot;
    if (dfYardFlight(g,&shot)) {
        bool flash=b->latch==2 || (!b->arrow && b->note==WORK_FLASH);
        broadhead(shot.tail,shot.tip,1.113f,flash ? LIT_GEAR : 0xdf3b32);
        if (flash) limb(shot.tail,shot.tip,.004f,.037f,5,0x49fcff);
    }
#else
    if (b->arrow) {
        float t = 1 - b->arrow / (float)TREAD_FLIGHT, ez = b->az + (z - b->az) * t;
        float ax = b->ax + (b->latch ? x - b->ax : 0) * t;
        limb((V){ax, 1.173f, ez}, (V){ax, 1.18f, ez + .593f}, .042f, .03f, 5,
             b->latch == 2 ? LIT_GEAR : LINEN);
    }
#endif
}
bool workCamera(const Game *g) {
    if (g->page != WORKSHOP || g->p.area != DRILL_YARD || g->bench.mode < FLOOR_FIGHT)
        return false;
    const Workshop *b = &g->bench;
    eye = (V){0, 10.78f, -4.43f};
    yaw = 0;
    pitch = atan2f(10.22f, 4.30f);
    setSightline();
#ifdef DF_IOS_PORT
    dfYardSample(g,appleDisplay.poseBack);
#endif
    for (int i = 0; i < TREAD_POSTS; i++)
        plank(b, i);
    if (b->fighting)
        pressHead(g);
    else
        service(g);
#ifdef DF_IOS_PORT
    V feet=dfYard.feet;
    taper(feet.x,feet.y-.011f,feet.z,.34f,.344f,.009f,10,BLACK_IRON);
    traveler(g,feet,dfYard.yaw);
#else
    int lane = b->x < -TREAD_WIDTH * .5f ? 0 : b->x > TREAD_WIDTH * .5f ? 2 : 1;
    float h = boardHeight(b, lane) + .06f;
    if (!b->fighting && b->z < -2 && lane != 2)
        h += .074f;
    taper(b->x, h - .011f, b->z, .34f, .344f, .009f, 10, BLACK_IRON);
    traveler(g, (V){b->x, h, b->z}, b->yaw);
#endif
    return true;
}
