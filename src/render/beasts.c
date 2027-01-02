#include "animal.h"
#include "bestiary.h"
#if defined(__APPLE__)
#include "DFFigures.h"
#include "DFClockwork.h"
#include "DFCompanions.h"
#include "DFUndertow.h"
#include "DFPatrol.h"
#include "DFUnlit.h"
#include "DFWolves.h"
#include "DFRowan.h"
#include "DFPoseClock.h"
#endif

// Eye discs share the skull's bind space. Closing along local Y keeps
// both lower edges attached through every nod and roll.
static void eyelids(Joint *p, float y, float t, float sleepy) {
    Joint lid = p[SKULL];
    float blink = clamp(84 * (sinf(t * 1.39f) - .989f), 0, .94f);
    float closed = fmaxf(blink, .941f * sleepy);
    lid.pos = addV(lid.pos, scaleV(lid.y, closed * y));
    lid.y = scaleV(lid.y, 1 - closed);
    p[LIDS] = lid;
}

// Rotate the outer panel *around the spar*. A roll about the elbow
// alone opens a slit in the membrane. Use the two quantized edge points
// from bestiary.py, including the handedness of the left wing.
void bellwingFold(Joint *tip, const Joint *arm, int side, float angle) {
    V edge = {side * 869 / 1024.f, 1503 / 1024.f, 126 / 1024.f};
    float x = -.14138102f * side, y = -.64511637f, z = -.75089032f;
    float c = cosf(angle), s = side * sinf(angle), d = 1 - c;
    tip->x = vector(arm, (V){c + d * x * x, d * x * y + s * z, d * x * z - s * y});
    tip->y = vector(arm, (V){d * x * y - s * z, c + d * y * y, d * y * z + s * x});
    tip->z = vector(arm, (V){d * x * z + s * y, d * y * z - s * x, c + d * z * z});
    tip->pos = addV(transform(arm, edge), scaleV(vector(tip, edge), -1));
}

// Grown up, on the same bones. A longer neck and longer legs, a good deal more
// wing, and the head stays the size it always was. That's how you know who it is.
static bool grownUp;
static float loopOver; // All the way round, if they feel like it
static Joint drakeBack;
void drakePitch(float angle) {
    loopOver = angle;
}
const Joint *drakeSaddle(void) {
    return &drakeBack;
}
static const Color *borrowed; // Six colors, for anybody who isn't Cinder. HIDE to MEMBRANE
void drakeCoat(const Color *coat) {
    borrowed = coat;
}
void bellwingGrown(bool on) {
    grownUp = on;
}
static void swell(Joint *j, V hinge, float x, float y, float z) {
    const V pivot = transform(j, hinge);
    j->x = scaleV(j->x, x), j->y = scaleV(j->y, y), j->z = scaleV(j->z, z);
    j->pos = addV(pivot, scaleV(vector(j, hinge), -1));
}
static void grownBits(const Joint *p, float t) {
    const Color hide = borrowed ? borrowed[HIDE] : 0x22a8ad, ridge = borrowed ? borrowed[RIDGE] : 0x20687f, horn = borrowed ? borrowed[CREST] : 0xffe1a1, belly = borrowed ? borrowed[BELLY] : 0xffd68d;
    const float k = sqrtf(p[BODY].x.x * p[BODY].x.x + p[BODY].x.y * p[BODY].x.y + p[BODY].x.z * p[BODY].x.z);
    const V low = transform(p + BODY, (V){0, .98f, .3f}), high = transform(p + SKULL, (V){0, 1.2f, .42f}), mid = addV(scaleV(addV(low, high), .5f), scaleV(p[BODY].z, -.1f));
    linkBeam(low, mid, .31f * k, .225f * k, 9, hide);
    linkBeam(mid, high, .225f * k, .2f * k, 9, hide);
    for (int i = 0; i < 4; i++) { // Down the front, like the little one's
        const float u = .12f + .24f * i;
        const V m = addV(addV(scaleV(low, 1 - u), scaleV(high, u)), scaleV(p[BODY].z, .17f - .05f * u - .1f * sinf(PI * u)));
        linkBeam(m, addV(m, scaleV(p[BODY].y, .11f)), .16f * k, .14f * k, 7, belly);
    }
    for (int i = 0; i < 4; i++) { // And the crest, down the back of it
        const float u = .1f + .27f * i;
        const V m = addV(addV(scaleV(low, 1 - u), scaleV(high, u)), scaleV(p[BODY].z, -.2f - .09f * sinf(PI * u)));
        linkBeam(m, addV(m, addV(scaleV(p[BODY].y, .16f), scaleV(p[BODY].z, -.17f))), .075f * k, .012f * k, 5, i % 2 ? (borrowed ? borrowed[SAFFRON] : 0xffac36) : ridge);
    }
    for (int s = -1; s <= 1; s += 2) { // Horns. They ring, very slightly
        const V a = transform(p + SKULL, (V){.2f * s, 1.72f, .4f}), b = transform(p + SKULL, (V){.3f * s, 1.98f, .1f}), c = transform(p + SKULL, (V){.27f * s, 2.16f + .01f * sinf(t), -.3f});
        linkBeam(a, b, .085f * k * .8f, .06f * k * .8f, 7, horn);
        linkBeam(b, c, .06f * k * .8f, .012f * k * .8f, 7, horn);
    }
}
#if defined(__APPLE__)
// Keep the head, tail, blinks and breathing on world time. A flap is one
// power stroke with a slower recovery. The spar follows the shoulder
// under load and the tip trails the spar, including when a bank reverses.
typedef struct { float stroke, twist, fold, brake; } DFWingSweep;
static void poseDrake(const DFWingSweep *sweep,V origin,float angle,float t,float size,
                      float flight,float call,bool nest,float sleep,float bank,
                      Point grade,bool traveling,int worn);
static void drawDrake(V origin, float angle, float t, float size, float flight, float call,
                      bool nest, float sleep, float bank, Point grade, bool traveling, int worn) {
    poseDrake(NULL,origin,angle,t,size,flight,call,nest,sleep,bank,grade,traveling,worn);
}

void dfDrakeCruise(V origin,float angle,float t,float size,float flap,float bank,float climb,
                   float dive,float landing,int worn) {
    float phase=clamp(1-flap,0,1);
    float load=sinf(phase*PI);
    load*=load;
    float ascent=clamp(climb/11.f,0,1);
    float effort=.115f+.52f*ascent;
    float rhythm=t*6.16f;
    float gust=.09f*sinf(t*1.42f);
    float push=2*PI*(phase+.064f*sinf(2*PI*(phase-.28f)))+1.42f;
    float coast=1-load, contact=landing*landing*(3-2*landing);
    float stop=4*contact*(1-contact);
    DFWingSweep sweep={
        coast*(effort*sinf(rhythm)+gust) + load*sinf(push),
        coast*(effort*cosf(rhythm)+.38f*gust) + load*cosf(push),
        coast*(effort*sinf(rhythm-1.18f)+.088f*sinf(t*2.6f)) + load*sinf(push-1.06f),
        stop-.29f*clamp(dive*2,0,1)
    };
    origin.y-=.204f*size*contact;
    poseDrake(&sweep,origin,angle,t,size,1-contact,0,false,0,bank,(Point){0},true,worn);
}

static void poseDrake(const DFWingSweep *sweep,V origin,float angle,float t,float size,
                      float flight,float call,bool nest,float sleep,float bank,
                      Point grade,bool traveling,int worn) {
#else
static void drawDrake(V origin, float angle, float t, float size, float flight, float call,
                      bool nest, float sleep, float bank, Point grade, bool traveling, int worn) {
#endif
    Color colors[] = {[HIDE] = 0x22a8ad,  [RIDGE] = 0x20687f,   [BELLY] = 0xffd68d,
                      [CREST] = 0xffe1a1, [SAFFRON] = 0xffac36, [MEMBRANE] = 0xf57531,
                      [AMBER] = 0xffad30, [ONYX] = 0x15122b,    [GLINT] = 0xffffff};
    if (borrowed)
        for (int i = HIDE; i <= MEMBRANE; i++)
            colors[i] = borrowed[i];
    Rig r;
    paintRig(&r, colors, COUNT(colors));
    Joint *p = r.pose;
    float stroke = sinf(t * 6.16f), breathe = sinf(t * 2.21f);
    float twist = cosf(t * 6.16f), trailing = sinf(t * 6.16f - 1.18f);
#if defined(__APPLE__)
    if (sweep) stroke=sweep->stroke, twist=sweep->twist, trailing=sweep->fold;
#endif
    float perch = traveling ? (1 - flight) : 0;
    float brace = 4 * flight * perch;
    if (grownUp && !nest)
        origin.y += .112f * size;
    // A visiting post dragon can stay asleep through the whole story.
    // Cinder still dozes and wakes at her own pace.
    const bool visiting = nest && sleep >= 0;
    float nap = visiting ? sleep : nest ? clamp(.91f + .974f * sinf(t * .773f + 1.38f), 0, 1) : 0;
    float curl = visiting ? nap : 0;
    // The bind-space feet start 0.197 above zero. Tuck in until belly
    // and paws meet the quilt, leaving the lantern tail over the rim.
    // The couriers have longer shins. Leave the extra room underneath
    // and fold the outer panels without driving the tips into the bed.
    float lift = nest ? (visiting ? -.139f : -.287f)
                      : (1 - perch) * .034f * breathe - .105f * flight * stroke;
    origin.y += size * lift;
    Joint base;
    rootJoint(&base, origin, angle, size);
    rotateJoint(p + BODY, &base, (V){0, .21f, 0},
                .079f * bank * bank - .15f * brace - grade.z * perch + loopOver, 0,
                bank * flight + grade.x * perch);
    drakeBack = p[BODY];
    if (nest) {
        p[BODY].y = scaleV(p[BODY].y, .862f + .024f * breathe);
        if (!visiting)
            call = clamp(7 * (sinf(t * .773f - .824f) - .859f), 0, 1);
    }
    rotateJoint(p + SKULL, p + BODY, (V){0, 1.124, .441},
                .401f * nap - .124f * call + .081f * breathe + .104f * perch * sinf(t * 1.6f),
                .213f * sinf(t * 1.68f) + .393f * nap - .537f * bank,
                .089f * sinf(t * 1.87f) + .108f * nap - .47f * bank);
    if (grownUp) {
        const V reach = nest ? (V){.16f+.14f*curl, .06f-.19f*curl, .2f-.07f*curl} : (V){0, .37f, .17f};
        p[SKULL].pos = addV(p[SKULL].pos, vector(p + BODY, reach));
        swell(p + SKULL, (V){0, 1.124f, .441f}, .8f, .8f, .8f);
    }
    eyelids(p, 1.383f, t, nap);
    rotateJoint(p + JAW, p + SKULL, (V){0, 1.171, .623}, .289f * call, 0, 0);
    for (int i = 0; i < 2; i++) {
        float j = i ? 1 : -1;
        rotateJoint(p + FAN0 + i, p + SKULL, (V){.344f * j, 1.394, .487}, 0,
                    .19f * j * sinf(t * 3.87f + i),
                    j * (.217f * call - .26f * nap +
                         .235f * perch * clamp(6 * (sinf(t * 2.63f + i) - .832f), 0, 1)));
        float swing = nest ? .277f + .021f * breathe
                           : flight * .495f * stroke + (1 - flight) * (.063f * breathe - .23f);
#if defined(__APPLE__)
        if (sweep) swing+=flight*(.088f*sweep->brake-.136f*j*bank);
#endif
        // The shoulders sink first. Then the tips slip back along the
        // flanks and the snout comes to rest between the front paws.
        swing += perch * (.435f - .048f * breathe) + .315f * brace - .076f * curl;
        rotateJoint(
            p + SAIL0 + i, p + BODY, (V){.211f * j, .896, .149}, .143f * flight * twist,
            j * (nest ? .564f + .28f * curl : (1 - flight) * .361f + .243f * perch) - .223f * bank * flight,
            j * swing - .25f * bank * flight);
        if (grownUp)
            swell(p + SAIL0 + i, (V){.211f * j, .896f, .149f}, 1.26f, 1.26f, 1.26f);
        float fold = nest ? 1.9f + .057f * nap
                          : .356f * (1 - flight) - flight * .412f * trailing;
#if defined(__APPLE__)
        if (sweep) fold+=flight*(.184f*j*bank-.196f*sweep->brake);
#endif
        fold += 1.451f * perch * perch - .187f * brace + .15f * curl * curl;
        bellwingFold(p + TIP0 + i, p + SAIL0 + i, i ? 1 : -1, fold);
        for (int k = 0; k < 2; k++) {
            float tuck = flight * (.622f + k * .252f + .148f * j * sinf(t * 3.42f));
            if (nest)
                tuck = k ? .81f : -.861f;
            rotateJoint(p + LEG0 + i + 2 * k, p + BODY,
                        (V){(.219f + .02f * k) * j, .641, .243f - .572f * k}, tuck, 0,
                        .082f * j * flight);
            if (grownUp)
                swell(p + LEG0 + i + 2 * k, (V){(.219f + .02f * k) * j, .641f, .243f - .572f * k}, 1.08f, 1.26f, 1.08f);
            float flex = (k ? -.424f : .475f) * flight + .122f * brace;
            rotateJoint(p + FOOT0 + i + 2 * k, p + LEG0 + i + 2 * k,
                        (V){(.219f + .02f * k) * 1.164f * j, .341f, .171f - .572f * k}, flex, 0, 0);
        }
    }
    const V tail[] = {{0, .67, -.443}, {0, .644, -.881}, {0, .75, -1.237}};
    for (int i = 0; i < 3; i++)
        rotateJoint(p + TENDRIL0 + i, p + (i ? TENDRIL0 + i - 1 : BODY), tail[i],
                    .124f * sinf(t * 3.11f - .61f * i) - .08f * flight,
                    nest ? 1.13f + .05f * sinf(t * 1.96f - i)
                         : .286f * sinf(t * 2.94f - .711f * i) + .291f * bank + .457f * perch,
                    0);
    if (grownUp)
        for (int i = 0; i < 3; i++)
            swell(p + TENDRIL0 + i, tail[i], 1.1f, 1.1f, 1.1f);
#if defined(__APPLE__)
#ifdef DF_REPLAY_AUDIT
    if (sweep && size>1.2f) {
        appleDisplay.flight.type=1;
        for (int i=0;i<2;++i)
            appleDisplay.flight.wing[i]=transform(p+TIP0+i,(V){i ? 1.927f : -1.927f,1.366f,-.327f});
    }
#endif
    dfBellwing(&r,origin,grownUp ? fmaxf(1,size*1.47f) : 1,&bellwing);
#else
    drawModel(&r, &bellwing);
#endif
    if (grownUp)
        grownBits(p, t);
    drawBellwing(p, worn, t);
}
// Wings out, and hardly moving them. A flap's from one down to nothing.
void drakeAloft(V origin, float angle, float t, float size, float flap, float bank, float dive, int worn) {
#if defined(__APPLE__)
    dfDrakeCruise(origin,angle,t,size,flap,bank,-dive*5,dive,0,worn);
#else
    const float beat = flap > 0 ? (PI / 2 + 4 * PI * (1 - flap)) / 6.16f : .1f * sinf(t * 1.1f);
    drawDrake(origin, angle, beat, size, 1, 0, false, 0, bank, (Point){0, -dive}, true, worn);
#endif
}

void drakeTouchdown(V origin, float angle, float t, float size, float bank, float settled) {
    // Brake with both wings, unfold the feet, then let the rider's
    // weight settle through the same joints used at a traveling halt.
    float u = settled * settled * (3 - 2 * settled);
    origin.y -= .204f * size * u;
    drawDrake(origin, angle, t, size, 1-u, 0, false, 0, bank, (Point){0}, true, -1);
}
void restingDrake(V pillow, float angle, float t, float size, float call, float sleep) {
    drawDrake(pillow, angle, t, size, 0, (1 - sleep) * call, true, sleep, 0, (Point){0}, false, -1);
}

void drake(V origin, float angle, float t, float size, float flight, float call, int worn) {
    drawDrake(origin, angle, t, size, flight, call, false, 0, 0, (Point){0}, false, worn);
}

// Flat indoor displays use a traveling halt. Sampling the ground below
// these coordinates would pick up the slope of the last outdoor scene.
void perchedDrake(V at, float angle, float t, float size, int worn) {
    at.y -= .204f * size;
    drawDrake(at, angle, t, size, 0, 0, false, 0, 0, (Point){0}, true, worn);
}

void trailDrake(const Buddy *b, int area, float height, float t, float size, bool bell, int worn) {
    float settle = b->settled * b->settled * (3 - 2 * b->settled);
    float hover = (bell ? 5.989f : 1.108f) + .109f * sinf(t * 3.92f);
    Point slope = settle > 0 ? footing(area, b->x, b->z, b->yaw, size) : (Point){0};
    V pos = {b->x, height + (1 - settle) * hover - settle * .204f * size, b->z};
    drawDrake(pos, b->yaw, t, size, 1 - settle, 0, false, 0, b->bank, slope, true, worn);
}

// Wild ones go white when the wheel says it's winter. Pets have more sense.
static bool snowCoats;
void winterCoats(bool on) {
    snowCoats = on;
}
// The same bones across a field, with a tenth of the corners.
static void smallHare(const Joint *p) {
    const Color coat = snowCoats ? 0xf2f6fb : 0xf0b878, face = snowCoats ? 0xfafcff : 0xf7c485, belly = snowCoats ? 0xffffff : 0xffe9c7, ear = snowCoats ? 0x8c98ab : 0xc57947;
    static const V stand[] = {{-.1f, .02f, .1f}, {.1f, .02f, .1f}, {-.184f, .02f, -.17f}, {.184f, .02f, -.17f}};
    limb(transform(p + BODY, (V){0, .27f, -.33f}), transform(p + BODY, (V){0, .33f, .17f}), .185f, .125f, 6, coat);
    limb(transform(p + SKULL, (V){0, .42f, .16f}), transform(p + SKULL, (V){0, .37f, .43f}), .125f, .05f, 6, face);
    limb(transform(p + TENDRIL0, (V){0, .29f, -.32f}), transform(p + TENDRIL0, (V){0, .36f, -.43f}), .085f, .03f, 5, belly);
    for (int i = 0; i < 2; i++) {
        float s = i ? 1 : -1;
        limb(transform(p + FAN0 + i, (V){.08f * s, .44f, .2f}), transform(p + FAN0 + i, (V){.14f * s, .85f, .13f}), .05f, .02f, 3, ear);
    }
    for (int i = 0; i < 4; i++)
        limb(transform(p + FOOT0 + i, stand[i]), transform(p + BODY, (V){stand[i].x * .8f, .24f, stand[i].z}), .045f, .06f, 3, i < 2 ? belly : ear);
}
static void drawHare(V origin, float angle, float t, float size, float phase, bool tame,
                     HareMotion motion, int worn) {
    const bool white = snowCoats && !tame && !motion.nest;
    const Color colors[] = {[HIDE] = white ? 0xf6f9fe : 0xf7c485, [RIDGE] = 0x159e9e, [BELLY] = white ? 0xffffff : 0xffe9c7,
                            [CREST] = 0x9b4f2f, [SAFFRON] = 0xffb851, [MEMBRANE] = 0xeb7e70,
                            [AMBER] = 0xffbe36, [ONYX] = 0x231b2e,    [GLINT] = 0xffffff,
                            [TAWNY] = white ? 0xa9b6c9 : 0xc57947};
    Rig r;
    paintRig(&r, colors, COUNT(colors));
    Joint *p = r.pose;
    harePose(p, origin, angle, size, t, phase, motion);
    if (!tame && !motion.nest && dist(eye.x - origin.x, eye.z - origin.z) > 9 * lensScale) {
        smallHare(p);
        return;
    }
    eyelids(p, .406f, t, motion.nest ? clamp(.94f + 1.08f * sinf(t * .887f), 0, 1) : 0);
#if defined(__APPLE__)
    dfRiverHare(&r,origin,t,phase,&motion,&riverHare,tame ? &hareCollar : NULL);
#else
    drawModel(&r, &riverHare);
    if (tame)
        drawModel(&r, &hareCollar);
#endif
    drawRabbit(p, worn, t);
}

void hare(V origin, float angle, float t, float size, float phase, float hop, int worn) {
    drawHare(origin, angle, t, size, phase, true, (HareMotion){.speed = 1.51f * hop}, worn);
}

void trailHare(const Buddy *b, int area, float height, float t, int worn) {
    Point grade = footing(area, b->x, b->z, b->yaw, REED_SIZE);
    drawHare((V){b->x, height + .004f, b->z}, b->yaw, t, REED_SIZE, b->phase, true,
             (HareMotion){b->speed, b->settled, b->bank, grade, false, noticing((V){b->x, height, b->z}, b->yaw, t)}, worn);
}

void restingFriend(V cushion, float angle, float t, float size, int kind, int worn) {
    if (kind == HARE)
        drawHare(cushion, angle, t * .887f, size, 0, true, (HareMotion){.nest = true}, worn);
    else
        drawDrake(cushion, angle, t * .84f, size, 0, 0, true, -1, 0, (Point){0}, false, worn);
}

static void buckle(Rig *r, const Enemy *e, int kind) {
    static const Color palettes[][9] = {
        [HOUND] = {0x4c536e, 0x38354d, 0x262441, 0xffc163, 0x7fc9a4, 0xbd6652, 0xd78438, 0x142433,
                   0x7ffff8},
        [WARDEN] = {0xc97833, 0x66404a, 0xed9146, 0xffdb78, 0xfa7b51, 0xb04339, 0xfac468, 0x2a2942,
                    0x7df8ff},
        [COBBLE] = {0x737e86, 0x4b4a64, 0x344254, 0xe9c766, 0x9eb942, 0x62ac4b, 0xe3864a, 0x1d2841,
                    0xffdb59},
        [LANTERN_MOTH] = {0xe56da7, 0x593466, 0xd74b78, 0xa78bf3, 0x71d8ff, 0xae55d8, 0xfba756,
                          0x31234a, 0xe1ffe4}};
    Color colors[9];
    memcpy(colors, palettes[kind], sizeof colors);
    if (ashWolf(e->toy)) {
        const Color ash[] = {0xa9a7ae, 0x6d6673, 0xe9dccb, 0xd9cdbd, 0x8d8791,
                             0x7b6f7c, 0xc6b7a8, 0x1c1a28, 0xffd97a};
        memcpy(colors, ash, sizeof colors);
    }
    if (e->toy == BOLT) {
        const Color bronze[] = {0xdb6425, 0xc53b30, 0xffdb7a, 0xffb831, 0x36abd1,
                                0x963653, 0xf6e677, 0x211933, 0x8ffffc};
        memcpy(colors, bronze, sizeof colors);
    } else if (e->toy == PEAL || e->toy == CHIME_KITE) {
        bool left = e->toy == PEAL;
        const Color silk[] = {0xdc7114,
                              0x252750,
                              0xffc461,
                              0xffcb3f,
                              left ? 0xfa4073 : 0x32b9ec,
                              left ? 0x7a285a : 0x353892,
                              0xfbedc8,
                              0x272045,
                              0x93ffef};
        memcpy(colors, silk, sizeof colors);
    }
    if (e->wind) {
        colors[GLINT] = 0xff8058;
        colors[CREST] = 0xf86b39;
    }
    if (e->stun)
        colors[GLINT] = 0xfffbaf;
    if (e->flash)
        for (int i = 0; i < COUNT(colors); i++) {
#if defined(DF_IOS_PORT)
            // The brass also catches local lights from the attack.
            float gain = kind == WARDEN ? .061f : .119f;
            colors[i] = shade(colors[i], 1 + gain * e->flash);
#else
            colors[i] = shade(colors[i], 1 + .119f * e->flash);
#endif
        }
    paintRig(r, colors, COUNT(colors));
}

static void dogPose(Rig *r, const Enemy *e, const Joint *base, Point grade, float t, float stride,
                    float raise, float hit) {
    Joint *p = r->pose;
    // Watch the collar drop between the front feet and the ear plates
    // fold. Snap back up on release. The simulation owns range and damage.
    float rush = animalEffort(HOUND_STEP, stride);
    float charge = e->wind ? clamp(1 - e->wind / 11.f, 0, 1) : 0;
    bool spring = e->toy == BOLT;
    float leap = 0;
    if (!spring && !e->fading)
        leap = e->wind ? gaitMix(1 - e->wind / 6.f) : gaitMix((float)e->pounce / HOUND_LANDING);
    // Bolt commits to a single long bound along the painted lane.
    float sail = spring && e->drive ? sinf(PI * e->drive / RUSH_LENGTH) : 0;
    float crouch = .117f * raise + .039f * hit;
    float slope = .077f * stride * sinf(e->walk) + .154f * raise;
    float strike = .583f * leap - .079f * raise;
    Joint road = *base;
    road.pos = addV(road.pos, scaleV(base->z, strike));
    road.pos.y += .129f * leap + .329f * sail + grade.z * strike;
    p[BODY].pos = addV(p[BODY].pos, addV(road.pos, scaleV(base->pos, -1)));
    p[BODY].pos.y += .012f * sinf(4.32f * t) - crouch - .069f * stride * sinf(e->walk);
    rotateJoint(p + BODY, p + BODY, (V){0, .742f, 0}, slope - atanf(grade.z), 0, atanf(grade.x));
    rotateJoint(p + SKULL, p + BODY, (V){0, 1.196f, .539f},
                -.224f * raise + .137f * hit + .107f * leap + .049f * sinf(t * 3.93f),
                .086f * sinf(t * 3), 0);
    rotateJoint(p + JAW, p + SKULL, (V){0, 1.108f, .892f},
                .337f * raise + .245f * charge + .261f * leap + .065f, 0, 0);
    rotateJoint(p + NECK_RUFF, p + BODY, (V){0, 1.079f, .12f}, .183f * raise, 0, 0);
    for (int i = 0; i < 2; i++) {
        int side = i ? 1 : -1;
        rotateJoint(p + EAR0 + i, p + SKULL, (V){side * .228f, 1.478f, .549f},
                    -.244f * stride - .552f * raise, 0, side * .059f * sinf(4.56f * t + side));
    }
    animalFeet(p, &road, HOUND_STEP, e->walk, rush, grade,
               (HartSpring){.tuck = .284f * leap + .454f * sail, .arc = -.223f * leap});
    rotateJoint(p + TENDRIL0, p + BODY, (V){0, .852, -.581}, -.426f * raise, .284f * sinf(t * 4),
                0);
    rotateJoint(p + TENDRIL1, p + TENDRIL0, (V){0, 1.146, -1.076}, -.373f * stride,
                .325f * sinf(t * 4 - .418f), 0);
    bool wolf = ashWolf(e->toy);
#if defined(__APPLE__)
    dfFigureBegin(r,base->pos,DFPelt);
#endif
    drawEmbers(r, &quarryHound, wolf && e->fading > 36 ? 0 : e->fading, 2);
#if defined(__APPLE__)
    dfFigureEnd();
#endif
    if (e->toy == BOLT && !e->fading) {
        V base = transform(p + BODY, (V){0, 1.19f, -.206f});
        V tip = transform(p + BODY, (V){0, 1.78f, -.206f});
        limb(base, tip, .076f, .044f, 6, 0xeeba47);
        float a = t * 2.57f + 6 * PI * (float)e->drive / RUSH_LENGTH;
        for (int s = -1; s <= 1; s += 2) {
            V prev = tip;
            for (int i = 1; i <= 8; i++) {
                float theta = i * PI / 4;
                float off = s * .153f * (1 - cosf(theta));
                V next = addV(
                    tip, vector(p + BODY, (V){cosf(a) * off, .147f * sinf(theta), sinf(a) * off}));
                limb(prev, next, .044f, .044f, 4, 0xffca4a);
                prev = next;
            }
        }
    }
}

static void clockPose(Rig *r, const Enemy *e, float t, float stride, float raise, float hit,
                      float floorY) {
    Joint *p = r->pose;
    rotateJoint(p + SKULL, p + BODY, (V){0, 2.298, 0}, .126f + (e->stun ? .393f : -.291f * raise),
                .126f * sinf(t * 1.716f), 0);
    for (int i = 0; i < 2; i++) {
        float j = i ? 1 : -1;
        float swing = j * .526f * stride * sinf(e->walk);
        rotateJoint(p + LEG0 + i, p + BODY, (V){.332f * j, 1.035, 0}, swing, 0, 0);
        rotateJoint(p + FOOT0 + i, p + LEG0 + i, (V){.426f * j, .436, .153},
                    -.731f * swing + .479f * stride * fmaxf(0, j * cosf(e->walk)), 0, 0);
        // The long bronze toes can tip through the floor during a windup.
        Joint *shoe = p + FOOT0 + i;
        float base = transform(shoe, (V){.47f * j, .017f, .13f}).y - .347f * fabsf(shoe->x.y) -
                     .466f * fabsf(shoe->z.y);
        shoe->pos.y += fmaxf(0, floorY - base);
#if defined(DF_IOS_PORT)
        // The counter changes on contact. Keep the same hand through the downswing.
        float weight = (e->pulse || (e->attacks + i + (hit > 0 && !e->wind)) % 2 == 0) ? 1 : .114f;
#else
        float weight = (e->pulse || (e->attacks + i + (hit > 0)) % 2 == 0) ? 1 : .114f;
#endif
        rotateJoint(p + SAIL0 + i, p + BODY, (V){j * .813f, 2.143f, -.014f},
                    -swing * .51f - weight * (raise * 2.143f + hit * 1.132f), 0, j * .196f * raise);
        rotateJoint(p + TIP0 + i, p + SAIL0 + i, (V){j * 1.098f, 1.623f, .053f},
                    -.097f + .38f * weight * (raise - hit), -.132f * j, -.218f * j * hit);
    }
#if defined(DF_IOS_PORT)
    dfKeeper(r,e,&brassFrame,&brassHands,t,raise,hit);
#else
    drawEmbers(r, &brassFrame, e->fading, 3.56f);
    drawEmbers(r, &brassHands, e->fading, 3.56f);
#endif
}

// Dumpling and her pups. The hill's hound without its forge: soft coat, cream
// chest, gold eyes that close. Paws stay planted through every change of pose.
void denWolf(V at, const WolfPose *q, float t, float size, Point grade, int pup) {
    static const Color coats[][10] = {
        {0x8d88a8, 0x67628a, 0xe9dfdc, 0xaaa5be, 0xd9cfd8, 0xb77f82, 0xd6cbd6, 0x272338, 0xffd66e, 0x8d88a8},
        {0xb08e72, 0x8b6a58, 0xf0e2cd, 0xc6a788, 0xe0cdb4, 0xb77f82, 0xe6d3b8, 0x272338, 0xffd66e, 0xb08e72},
        {0x9a93b0, 0x736d92, 0xefe6e2, 0xb5afc6, 0xddd4dc, 0xb77f82, 0xded4dc, 0x272338, 0xffd66e, 0x9a93b0}};
    Rig r;
    Color coat[10];
    memcpy(coat, coats[pup ? 1 + pup % 2 : 0], sizeof coat);
    paintRig(&r, coat, COUNT(coat));
    Joint *p = r.pose, base;
    float still = 1 - clamp(q->pace * 4, 0, 1), low = gaitMix(q->lie), sit = gaitMix(q->sit);
    // Two speeds, one fading into the other. Changing the speed itself makes
    // everything jump, because t is already a very big number.
    float breath = (1 - q->awake) * sinf(t * 1.4f) + q->awake * sinf(t * 2.5f);
    rootJoint(&base, at, q->yaw, size);
    rotateJoint(p + BODY, &base, (V){0, .74f, 0},
                -.52f * sit + .06f * q->pace * sinf(q->stride) - atanf(grade.z), 0,
                atanf(grade.x) + .02f * still * breath);
    p[BODY].pos.y += size * (.011f * breath - .4f * low - .2f * sit -
                             .05f * q->pace * sinf(q->stride));
    float doze = low * (1 - q->awake);
    rotateJoint(p + NECK_RUFF, p + BODY, (V){0, 1.079f, .12f}, .05f * breath, 0, 0);
    rotateJoint(p + SKULL, p + BODY, (V){0, 1.196f, .539f},
                .46f * sit + .5f * doze - .1f * q->joy + .03f * breath, q->look * (1 - .5f * doze),
                .13f * q->joy * sinf(t * 2.3f) + .16f * doze);
    // Chin on her paws when she sleeps.
    p[SKULL].pos.y -= .3f * size * doze;
    // A puppy is mostly head and ears.
    if (pup) {
        V pivot = transform(p + SKULL, (V){0, 1.196f, .539f});
        p[SKULL].pos = addV(pivot, scaleV(addV(p[SKULL].pos, scaleV(pivot, -1)), 1.32f));
        p[SKULL].x = scaleV(p[SKULL].x, 1.32f);
        p[SKULL].y = scaleV(p[SKULL].y, 1.32f);
        p[SKULL].z = scaleV(p[SKULL].z, 1.32f);
    }
    eyelids(p, 1.39f, t, 1 - q->awake);
    rotateJoint(p + JAW, p + SKULL, (V){0, 1.108f, .892f}, .04f + .16f * q->joy * q->awake, 0, 0);
    for (int i = 0; i < 2; i++) {
        int side = i ? 1 : -1;
        float flick = fmaxf(0, sinf(t * 1.9f + side * 1.3f) - .94f) * 9;
        rotateJoint(p + EAR0 + i, p + SKULL, (V){side * .228f, 1.478f, .549f},
                    -.2f * q->pace - .35f * doze - .3f * q->joy, 0, side * (.28f * doze + .3f * flick));
    }
    animalFeet(p, &base, HOUND_STEP, q->stride, animalEffort(HOUND_STEP, q->pace), grade,
               (HartSpring){0});
    float slow = q->awake * .12f * (1 - q->joy), glad = q->awake * .62f * q->joy;
    rotateJoint(p + TENDRIL0, p + BODY, (V){0, .852f, -.581f}, .5f * sit - .4f * low, slow * sinf(t * 3) + glad * sinf(t * 11) + .7f * doze, 0);
    rotateJoint(p + TENDRIL1, p + TENDRIL0, (V){0, 1.146f, -1.076f}, -.25f * low,
                slow * sinf(t * 3 - .5f) + glad * sinf(t * 11 - .5f) + .9f * doze, 0);
#if defined(__APPLE__)
    dfFigureBegin(&r,at,DFPelt);
#endif
    drawModel(&r, &denMother);
#if defined(__APPLE__)
    dfFigureEnd();
#endif
}

#if defined(DF_IOS_PORT)
static void poseOpponent(const Enemy *e,int kind,V pos,float t,Point grade,const Enemy *prior,const Game *sample);

void dfFieldOpponent(const Game *g,int id,V pos,Point grade) {
    const Game *last=dfPriorPlay(g);
    const Enemy *prior=last && last->enemy[id].hp>0 ? last->enemy+id : NULL;
#ifdef DF_REPLAY_AUDIT
    dfUndertowTrace=(DFUndertowTrace){0};
#endif
    poseOpponent(g->enemy+id,encounters[id].kind,pos,renderPose(g)*DT,grade,prior,g);
#ifdef DF_REPLAY_AUDIT
    if (id>=CRYPT_FOES && id<CRYPT_END) dfCryptTrace[id-CRYPT_FOES]=dfUndertowTrace;
#endif
}

void opponent(const Enemy *e,int kind,V pos,float t,Point grade) {
    poseOpponent(e,kind,pos,t,grade,NULL,NULL);
}

static void poseOpponent(const Enemy *e,int kind,V pos,float t,Point grade,const Enemy *prior,const Game *sample) {
#else
void opponent(const Enemy *e, int kind, V pos, float t, Point grade) {
#endif
    if (kind == CROWN_ROOK) {
        rook(e, pos, t);
        return;
    }
    if (kind == BRASS_OWL) {
        coach(e, pos, t);
        return;
    }
    if (kind >= CLINKER && kind <= COLOSSUS) {
        slagBody(e, kind, pos, t);
        return;
    }
    if (kind >= DIMLING && kind <= BIG_DIM) {
#if defined(DF_IOS_PORT)
        if (dfUnlitDraw(NULL,-1,e,kind,pos,t,true)) return;
#endif
        dimBody(e, kind, pos, t, true);
        return;
    }
    if (kind >= BOTTLER && kind <= LOOKING) {
        mirrorBody(e, kind, pos, t);
        return;
    }
    if (kind >= SNOWLING && kind <= BAD_WINTER_FOE) {
        winterBody(e, kind, pos, t, 1); // Full-sized in the book
        return;
    }
    if (kind == BRASS_HARE) {
        brassHare(e, pos, t);
        return;
    }
    if (kind == TOLL_RAM || kind == TOLL_BELL) {
        tollBody(e, kind, pos, t);
        return;
    }
    if (kind >= WATTLE && kind <= BILLHOOK) {
        ironBody(e, kind, pos, t);
        return;
    }
    if (kind == PSST || kind == SHUSH) {
        hushBody(e, kind, pos, t);
        return;
    }
    if (kind == DUST_FLUFF || kind == DUST_BUNNY) {
        dustBody(e, kind, pos, t);
        return;
    }
    if (kind == CANDLEWICK || kind == CHANDELIER) {
        ballBody(e, kind, pos, t);
        return;
    }
    if (kind == PAPER_DART || kind == HEADWIND) {
        hallBody(e, kind, pos, t);
        return;
    }
    if (kind == SPLOT || kind == PLUG) {
        seaBody(e, kind, pos, t);
        return;
    }
    if (kind >= HARROW && kind <= HARP) {
        hollowBody(e, kind, pos, t);
        return;
    }
    if (kind >= SNAFFLER && kind <= MA_SNAFFLE) {
        gullyBody(e, kind, pos, t);
        return;
    }
    if (kind >= TIN_GUARD && kind <= EMPTY_ARMOR) {
        armorBody(e, kind, pos, t);
        return;
    }
    if (kind >= POTLING && kind <= BIG_COPPER) {
        cellarBody(e, kind, pos, t);
        return;
    }
    if (kind >= HEDGEBACK && kind <= OLD_CORD) {
        briarBody(e, kind, pos, t);
        return;
    }
    if (kind == SENTINEL || kind == DROWNED_CAPTAIN || kind == WISP) {
#if defined(DF_IOS_PORT)
        if (dfCryptOpponent(e,kind,pos,t,sample)) return;
#endif
        cryptBody(e, kind, pos, t);
        return;
    }
    // Room-scale guardians draw in their own pass and have no field rig.
    if ((unsigned)kind > LANTERN_MOTH)
        return;
#if defined(DF_IOS_PORT)
    if (kind==HOUND && dfDrawHound(sample,e)) return;
    if (kind==COBBLE && dfPatrolDraw(sample,e,kind,pos,t)) return;
    if (kind==LANTERN_MOTH && dfGlassDraw(sample,e,pos,t)) return;
#endif
    Rig r;
    buckle(&r, e, kind);
    Joint *p = r.pose;
    float stride = clamp(e->speed / species[kind].speed, 0, 1);
    float w = (float)e->wind / (e->windLength ? e->windLength
                                : e->pulse    ? 72
                                              : species[kind].windup);
    float raise = e->wind ? clamp(1.74f * (1 - w), 0, 1) * clamp(w * 6.72f, 0, 1) : 0;
    int rest = e->pulse ? 83 : species[kind].rest;
    float hit = e->state == RECOVER ? clamp(1 - (rest - e->wait) / 16.f, 0, 1) : 0;
#if defined(DF_IOS_PORT)
    if (kind==WARDEN) dfKeeperBeat(e,prior,&raise,&hit);
#endif
    // A wolf keeps running. Only its last few steps turn to dust.
    float still = e->fading && !ashWolf(e->toy) ? clamp((STILL_TICKS - e->fading) * .083f, 0, 1) : 0;
    stride *= 1 - still;
    if (still) {
        // Crouch into the first step back, then lift the face into the light.
        hit = .58f * sinf(PI * still);
        raise = .53f * still * still;
        pos.y += (kind == WARDEN ? .087f : .252f) * sinf(PI * still);
    }
    if (kind != HOUND)
        pos.y += .043f * stride * fabsf(sinf(e->walk));
    if (kind == LANTERN_MOTH)
        pos.y += .146f * sinf(t * 3);
    if (kind == COBBLE)
        pos.y += .313f * raise + .21f * stride * fabsf(sinf(e->walk));
    Joint base;
    rootJoint(&base, pos, e->yaw, 1);
    float impact = .089f * hit - e->flash * .009f;
#if defined(DF_IOS_PORT)
    if (prior) impact-=.009f*(prior->flash-e->flash)*appleDisplay.poseBack;
#endif
    rotateJoint(p + BODY, &base, (V){0, kind == WARDEN ? 1.435f : .731f, 0}, impact, 0,
                e->stun ? .149f * sinf(t * 9) : .035f * sinf(t * 4));
    if (kind == HOUND)
        dogPose(&r, e, &base, grade, t, stride, raise, hit);
    else if (kind == WARDEN)
        clockPose(&r, e, t, stride, raise, hit, pos.y);
    else if (kind == COBBLE) {
        for (int i = 0; i < 2; i++) {
            float j = i ? 1 : -1;
            rotateJoint(p + LEG0 + i, p + BODY, (V){.26f * j, .239f, 0},
                        .54f * j * sinf(e->walk) * stride, 0, 0);
            rotateJoint(p + SAIL0 + i, p + BODY, (V){.61f * j, .917f, .014f}, -hit * 1.31f, 0,
                        j * 1.97f * raise);
        }
#if defined(__APPLE__)
        dfFigureBegin(&r,pos,DFCarved);
#endif
        drawEmbers(&r, &millImp, e->fading, 1.91f);
#if defined(__APPLE__)
        dfFigureEnd();
#endif
    } else {
        rotateJoint(p + SKULL, p + BODY, (V){0, 1.343f, 0}, -.384f * raise, 0, 0);
        for (int i = 0; i < 2; i++) {
            float j = i ? 1 : -1;
            rotateJoint(p + SAIL0 + i, p + BODY, (V){.11f * j, 1.296f, .021f}, 0,
                        j * (.413f + .786f * sinf(t * 10.56f)), j * .181f * raise);
        }
#if defined(__APPLE__)
        dfFigureBegin(&r,pos,DFWing);
#endif
        drawEmbers(&r, &glassWings, e->fading, 2.2f);
#if defined(__APPLE__)
        dfFigureEnd();
#endif
        if (!e->fading && (e->toy == PEAL || e->toy == CHIME_KITE))
            for (int i = 0; i < 2; i++) {
                float side = i ? 1 : -1;
                V prev = transform(p + SAIL0 + i, (V){side * .312f, .935f, 0});
                for (int j = 0; j < 5; j++) {
                    V next =
                        transform(p + SAIL0 + i,
                                  (V){side * (.39f + .079f * j + .156f * sinf(t * 6 - .86f * j)),
                                      .871f - .13f * j, -.154f * j - .08f});
                    limb(prev, next, .069f, .055f, 3,
                         j % 2            ? 0xffdc67
                         : e->toy == PEAL ? 0xff7263
                                          : 0x61e5fa);
                    prev = next;
                }
            }
    }
}
Joint sunhart(V origin, float angle, float t, float phase, float speed, float size, int post,
              float graze, Point grade, HartSpring spring) {
    bool socks = post & SOCKED;
    post &= ~SOCKED;
    int antlers = (post >> POST_FINERY) - 1;
    post &= (1 << POST_FINERY) - 1;
    static const Color fur[] = {0xcf7137, 0x158b95, 0xffebbd, 0xffc348, 0xffbb39,
                                0x66343b, 0xf2a03e, 0x291f35, 0xffffe9};
    Rig r;
    static const Color snow[] = {0xe1edf7,0x086476,0xfff1d5,0xffb441,0xe64762,
                                 0xb55a2c,0x19c2cb,0x262349,0xffffff};
    static const Color chalk[] = {0xd5e8ef, 0x105951, 0xffefd5, 0xf3ab37, 0x85efa7,
                                  0x387584, 0xffb546, 0x20223b, 0xffffed};
    paintRig(&r, post == LISTENING_STAG ? chalk : post == WEDDING_POST ? snow : fur, COUNT(fur));
    hartPose(r.pose, origin, angle, t, phase, speed, size, graze, grade, spring);
#if defined(DF_IOS_PORT)
    if (spring.studs)
        for (int i=0;i<2;i++)
            spring.studs[i]=transform(r.pose+NECK_RUFF,(V){i ? .306f : -.306f,1.423f,.641f});
#endif
    bool fawn = post == WILD_HART;
    bool far = dist(eye.x - origin.x, eye.z - origin.z) > 26 * size;
    if (fawn) {
        pigment(&r, HIDE, 0xba5c38);
        pigment(&r, MEMBRANE, 0x603039);
        // The fawn keeps a larger head. Carry its ears, rack and lids
        // along with the skull instead of scaling the face alone.
        V pivot = transform(r.pose + SKULL, (V){0, 1.757f, .868f});
        const int bones[] = {SKULL, EAR0, EAR1};
        for (int i = 0; i < COUNT(bones); ++i) {
            Joint *bone = r.pose + bones[i];
            bone->pos = addV(pivot, scaleV(addV(bone->pos, scaleV(pivot, -1)), 1.075f));
            bone->x = scaleV(bone->x, 1.075f);
            bone->y = scaleV(bone->y, 1.075f);
            bone->z = scaleV(bone->z, 1.075f);
        }
    }
    int sculpt=0;
#if defined(__APPLE__)
    // Leave the rider's blink timing alone. Offset the independent
    // animals by their own gait phase and their place in the herd.
    float glance=t+(fawn ? 1.2f+.065f*sinf(phase) : post==LISTENING_STAG ? 2.87f :
                    post==WEDDING_POST ? 3.43f : 0);
    eyelids(r.pose,1.945f,glance,0);
    if (!far) sculpt=dfSunhartLook(&r,origin,post,size,t,phase,speed,spring);
#if defined(DF_REPLAY_AUDIT)
    dfRecordHart(r.pose,spring,sculpt);
#endif
    if (!sculpt) dfFigureBegin(&r,origin,DFPelt);
#else
    eyelids(r.pose,1.945f,t,0);
#endif
    if (!sculpt) {
        drawModel(&r, far ? &hartFar : &sunhartModel);
        drawModel(&r, post == LISTENING_STAG ? &listeningBough : fawn ? &reedAntlers : &courtAntlers);
    }
#if defined(__APPLE__)
    dfFigureEnd();
#endif
    if (post == LISTENING_STAG && dist(eye.x - origin.x, eye.z - origin.z) < 15)
        roostOnTines(r.pose + SKULL, t, speed);
    drawAntlers(r.pose + SKULL, antlers, t, speed);
    if (post == HILL_BLANKET || post == CLOUD_POST || post == STAR_POST) {
        pigment(&r, RIDGE, post == CLOUD_POST ? 0x6db4ea : post == STAR_POST ? 0x2a3678 : 0xdb4977);
        pigment(&r, SAFFRON, post == CLOUD_POST ? 0xffffff : 0xffcd66);
        drawModel(&r,&roseWool);
    }
    if (post == WEDDING_POST || (!sculpt && post && post != LISTENING_STAG))
        drawModel(&r, post==WEDDING_POST ? &bridalBells : &postBags);
    if (socks)
        drawSocks(r.pose + FOOT0);
    if (!far)
        drawBlanket(r.pose + BODY, post == CLOUD_POST ? CLOUD_BLANKET : post == STAR_POST ? STAR_BLANKET : -1, t);
    return r.pose[BODY];
}

void hillSheep(V origin, float angle, float t, float phase, float pace, float size, Point grade,
               int id, float pink, float forage) {
    Color wool[] = {0xffefc7, 0x238789, 0xe4c495, 0xffcb47, 0xda8278,
                    0x55404c, 0xffce69, 0x19162a, 0xffffff};
    if(id>=0) {
        wool[HIDE] -= ((unsigned)(pink*132) << 8) + (unsigned)(pink*38);
        wool[RIDGE] = gannetEwes[id].ribbon;
        wool[BELLY] = 0xefa97b;
    }
    Rig r;
    paintRig(&r,wool,COUNT(wool));
    Joint *p=r.pose;
    float look=.146f*sinf(t*3.1f)+.611f*fmaxf(0,sinf(t*1.64f))*(1-pace);
    Joint bed;
    rootJoint(&bed,origin,angle,size);
    float bounce = .009f * sinf(3.28f * t) - pace * (.013f + .032f * cosf(2 * phase));
    // All the way from the nose to the tail, and it feels much better afterwards
    float shake = fidget(t, 13.7f, 1.2f) * (1 - pace) * sinf(t * 31), care = noticing(origin, angle, t);
    rotateJoint(p + BODY, &bed, (V){0, .455f, 0}, -atanf(grade.z), 0, atanf(grade.x) + .075f * shake);
    p[BODY].pos.y += size * bounce;
    float nibble = (1 - pace) * forage * (id >= 0 ? gaitMix((sinf(t * 1.64f) + .14f) * 1.3f) : 1);
    rotateJoint(p + NECK_RUFF, p + BODY, (V){0, .536f, .246f}, 1.323f * nibble, 0, 0);
    rotateJoint(p + SKULL, p + NECK_RUFF, (V){0, .653, .285}, look * .52f, .24f * sinf(t * 2.39f) * (1 - fabsf(care)) + .8f * care * (1 - nibble),
                .053f * sinf(t * 3.7f) + .17f * shake);
    for (int i = 0; i < 2; i++) {
        int side = i ? 1 : -1;
        float flick = fmaxf(0, sinf(t * 4.15f + side * 1.46f) - .893f);
        rotateJoint(p + EAR0 + i, p + SKULL, (V){side * .183f, .835f, .515f}, 0, 0,
                    side * (.263f * pace * cosf(phase * 2) + flick * 2.62f + .5f * shake));
    }
    rotateJoint(p + TENDRIL0, p + BODY, (V){0, .55f, -.439f}, .336f * pace, .441f * sinf(t * 6.38f),
                0);
    eyelids(p, .752f, t, 0);
    animalFeet(p, &bed, EWE_STEP, phase, animalEffort(EWE_STEP, pace), grade, (HartSpring){0});
#if defined(__APPLE__)
    dfFigureBegin(&r,origin,DFPelt);
#endif
    drawModel(&r,&cloudLamb);
    if(id>=0) drawModel(&r,&hillHorns);
#if defined(__APPLE__)
    dfFigureEnd();
#endif
}

void wildModel(int kind, V origin, float angle, float t, float phase, float pace, float size,
               Point grade, float forage) {
    if (kind >= BARLEY_GOOSE) {
        valleyAnimal(kind,origin,angle,t,phase,pace,size,grade,0,0);
        return;
    }
    if (kind == MEADOW_HARE) {
        drawHare(origin, angle, t, size, phase, false,
                 (HareMotion){.speed = pace * kinds[MEADOW_HARE].speed, .grade = grade,
                              .alert = (1 - clamp(1.5f * pace, 0, 1)) * fminf(1, 1.4f * fidget(t, 9.4f, 3.1f)), .watch = noticing(origin, angle, t)}, -1);
        return;
    }
    if (kind == WIND_FAWN) {
        sunhart(origin, angle, t, phase, beastSpeed(kind, pace, size), size, WILD_HART,
                (1 - pace) * forage * (.937f + .061f * sinf(t * 3.66f)), grade, (HartSpring){0});
        return;
    }
    if (kind == FOLD_LAMB) {
        hillSheep(origin, angle, t, phase, pace, size, grade, -1, 0, forage);
    } else {
        static const Color wing[] = {0x2ebbd4, 0x245aa8, 0xfffcd1, 0x7bf7f1, 0xf69323,
                                     0x245886, 0xed9145, 0x14243d, 0xffffff};
        Rig r;
        paintRig(&r, wing, COUNT(wing));
        Joint *p = r.pose;
        float flap = t * (11.65f);
        origin.y += .091f * size * sinf(t * 4.184f);
        rootJoint(p + BODY, origin, angle, size);
        rotateJoint(p + SKULL, p + BODY, (V){0, .1, .132}, .151f * sinf(t * 3.6f),
                    .235f * sinf(t * 2.7f), .097f * sinf(t * 6));
        for (int i = 0; i < 2; i++) {
            float k = i ? 1 : -1;
            rotateJoint(p + SAIL0 + i, p + BODY, (V){k * .139f, .1, 0}, 0, 0,
                        k * .746f * sinf(flap));
            rotateJoint(p + TIP0 + i, p + SAIL0 + i, (V){k * .548f, .1, 0}, 0, 0,
                        k * .451f * sinf(flap - 1.14f));
        }
        rotateJoint(p + TENDRIL0, p + BODY, (V){0, 0, -.218f}, -.213f + .186f * sinf(t * 3.34f),
                    .083f * sinf(t * 4.17f), 0);
        drawModel(&r, &riverKite);
    }
}

void fireTern(V foot, const FlightPath *f, float t) {
    static const Color colors[] = {[HIDE] = 0xeb5628,  [RIDGE] = 0x8b2639,   [BELLY] = 0xffebbb,
                                   [CREST] = 0xffac16, [SAFFRON] = 0xffde42, [MEMBRANE] = 0x296f83,
                                   [AMBER] = 0xff7830, [ONYX] = 0x261e3e,    [GLINT] = 0xfff9e1};
    float lift = f->call > 38 && f->call < 80 ? sinf((f->call - 38) * PI / 42) : 0;
    float open = fmaxf(f->spread, .86f * lift);
    float strike = f->call >= 19 && f->call < 43 ? sinf((f->call - 19) * PI / 24) : 0;
    float bob = cosf(2.74f * t);
    Rig r;
    Joint *j = r.pose;
    paintRig(&r, colors, COUNT(colors));
    foot.y += .054f * f->spread * cosf(f->beat);
    rootJoint(j + BODY, foot, f->yaw, 1.14f);
    rotateJoint(j + BODY, j + BODY, (V){0, .244f, .01f}, -.032f * bob - .131f * f->spread, 0,
                -f->bank);
    rotateJoint(j + SKULL, j + BODY, (V){0, .289f, .141f}, .087f * bob + .74f * strike,
                .26f * (1 - open) * sinf(3.17f * t), .11f * (1 - open) * sinf(t * 1.57f));
    rotateJoint(j + JAW, j + SKULL, (V){0, .371f, .301f}, f->call > 10 && f->call < 27 ? .364f : 0,
                0, 0);
    for (int i = 0; i < 2; i++) {
        float s = i ? 1 : -1, fold = 1 - open;
        rotateJoint(j + LEG0 + i, j + BODY, (V){s * .073f, .148f, .051f}, .9f * f->spread, 0, 0);
        rotateJoint(j + TENDRIL0 + i, j + BODY, (V){s * .059f, .347f, -.283f},
                    .14f * bob - .29f * fold, s * (.027f + .128f * open), .12f * s * fold);
        rotateJoint(j + SAIL0 + i, j + BODY, (V){.127f * s, .331f, .086f}, 0, s * 1.15f * fold,
                    s * ((.55f * lift + .4f * lift * sinf(f->beat)) +
                         .795f * f->spread * sinf(f->beat) - .35f * fold));
        rotateJoint(j + TIP0 + i, j + SAIL0 + i, (V){.401f * s, .366f, .107f}, 0, .216f * s * fold,
                    s * (.38f * open * sinf(f->beat - 1.19f) - .11f * fold));
    }
    drawModel(&r, &brassTern);
    if (f->spread > .02f || (f->call > 18 && f->call < 39)) {
        V flame = transform(j + SKULL, (V){0, .34, .494});
        taper(flame.x, flame.y - .065f, flame.z, .027f, .068f, .094f, 5, 0xffae36);
        taper(flame.x, flame.y + .024f, flame.z, .071f, .008f, .077f, 5, 0xfffb92);
    }
}
