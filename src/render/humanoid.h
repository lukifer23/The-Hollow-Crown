#pragma once
#include "rig.h"
#ifdef DF_IOS_PORT
#include "DFStride.h"
#endif
#include <string.h>
enum JointID {
    WAIST,
    RIBS,
    NECK,
    THIGH_L,
    THIGH_R,
    SHIN_L,
    SHIN_R,
    ARM_L,
    ARM_R,
    ELBOW_L,
    ELBOW_R,
    BOOT_L,
    BOOT_R,
    CAPE,
    PLUME,
    MANE,
    BRAID_L,
    BRAID_R,
    PALM_L,
    PALM_R,
    HEM_L,
    HEM_R,
    SIGNING,
    CROOK,
    HUMAN_JOINTS
};

_Static_assert((int)HUMAN_JOINTS <= (int)MAX_JOINTS, "pose capacity");

typedef struct {
    float height, breadth;
    Color hair, skin, scarf;
} Look;
Look residentLook(int site);

// Hand goals in pelvis space keep the grip and the opposing hand in
// agreement as the chest turns through the arc of a strike.
typedef struct {
    V right, left;
    float turn, lean, sink;
    float yaw, bend, roll, charge;
} GuardPose;
#define MAUL_SPACING .3125f
static inline V shaft(GuardPose a) {
    return (V){sinf(a.yaw) * cosf(a.bend), -sinf(a.bend), cosf(a.yaw) * cosf(a.bend)};
}
typedef struct {
    float stride, phase, speed, lift, roll, lean, turn, look, breath;
    float turnSpeed, push, direction, vertical, land, elapsed, nod, tilt;
    float gesture, evadeAge, work, welcome, swing;
    int beat, cue, hand;
    float pivot, foot, sway, habitWeight, habitAge; // Standing about. See manners.c
    int habit, carry; // Whose movements to carry on with, plus one
    float brace, ready, link, plant, closeGuard;
    float gather, previous, soar, spring, wing, trail;
#if defined(__APPLE__)
    int form;
    float age, crosswind, guardTransfer;
    bool fineKit;
#ifdef DF_IOS_PORT
    bool sailback,rime,postBag;
    const DFWalkPose *walk;
    DFPivotPose turnSteps;
#endif
#else
    int form, age;
#endif
    bool attacking, firstPerson, parrying;
    float fold, recover, tension;
    int carryForm, carryAge;
    GuardPose arms;
    const StarPath *stars;
    int weapon, role, cut;
    Point grade, drape;
    const GroundStep *steps;
    const HillCart *brakes;
    const Joint *saddle;
    bool released, clearNote;
    Dive dive;
    bool surfing, handrail, reading, offDuty, laden, leading, coolPail;
    int activity;
    bool longwatch; // The third. See longwatch.h
    int kept; // Blows it has stored
    bool other; // The second of a pair. See trove.h
    int limb;
    bool firefly;
    int fitting; // Sunsteel only. The ribbons stay on with either guard.
    int grips; // Ribbon round the handle. See snowfair.h
    bool fisher, mirror, guard, seated, riding, atTable, skating, airborne, display, talking,
        evading;
} Pose;

// At a run the front foot reaches full extension during the flight
// before contact. Let the opposite hand follow that same change of phase.
static inline float armDrive(const Pose *p) {
    float run = clamp((p->speed - 1.6f) / 5.7f, 0, 1);
    return cosf(p->phase + .59f * run - .184f) * p->stride;
}

static inline V grip(const Rig *r, int hand) {
    return transform(r->pose + PALM_L + hand, (V){hand ? .285f : -.285f, .677f, .094f});
}

// The arrow from the drawing fingers passes over the shelf beside the grip.
static inline V bowLine(const Joint *bow, V nock) {
    V at = transform(bow, (V){.061, .049, .004});
    return addV(at, scaleV(nock, -1));
}
static inline V bowArrowTip(V d, V nock) {
    return addV(nock, scaleV(d, .886f / fmaxf(.16f, dist(d.x, dist(d.y, d.z)))));
}

typedef struct {
    int id;
    const Model *road, *detail;
    Color metal, fire, lining, piping, bright;
} Pattern;
const Pattern *design(int id);
void sunDisk(Joint *shield, const Rig *body, const Pose *p);
GuardPose closeGrip(const Pose *p, GuardPose a);
void evadePose(Pose *p, float age, float direction);
void skeleton(Rig *r, const Look *a, V feet, float angle, Pose pose);
V localVector(const Joint *basis, V direction);
void twoBones(Joint *upper, Joint *lower, const Joint *base, V hinge, V mid, V target, V pole,
              float length);
void reachHand(Joint *j, int k, V target, V pole, float wrist);
enum { OPEN_HAND, FINGER_POINT, PALM_UP, PROMISE, SALUTE, SPECTACLES };
void storytelling(const Game *g, Pose *p);
// The pause after a guest's own words can belong to the room or the king.
static inline size_t voiceLength(const Game *g) {
    return g->roomVoice ? (size_t)g->roomVoice - 1 : strlen(g->msg);
}
// From the returned letter until the clerk puts away the stamp.
static inline bool quillTroubled(const Game *g) {
    return (g->dialog == QUILL && (g->p.city & GAVE_LETTER) && !(g->p.city & TOLD_QUILL)) ||
           (g->dialog == QUILL_STAND && g->roomVoice > 1);
}
void guestTalk(const Game *g, Pose *p, int seed);
bool speakingHand(Joint *j, const Pose *p, int k);
int glanceAt(const Game *g, int role);
void occupation(const Game *g, Pose *pose);
bool workHand(Joint *j, const Pose *p, int side);
void toolsInHand(const Rig *r, const Pose *p, bool detailed);
void poseArms(Joint *j, const Pose *p, float step);
void carryWeapon(Pose *p, const Game *g);
void wield(Pose *pose);
void practiceSword(const Rig *r, const Pose *p, bool dace);
void plankPose(const Game *g, Pose *p);
void drillPose(const Game *g, Pose *p, int who);
void drillKit(const Rig *r, const Pose *p, int who, const Yard *y);
void gripFitting(const Joint *h, int fitting);
void fittingSample(V hand, int fit, bool forged);
V glassPoint(const Joint *hand, const Pose *p);
GuardPose sampleStrike(int form, float t);
void leafMantle(const Rig *r,const Pose *p,const Save *s);
void dressHands(const Rig *r, const Pose *pose, bool improved);
