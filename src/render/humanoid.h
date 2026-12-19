#pragma once
#include "rig.h"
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
    HUMAN_JOINTS
};

_Static_assert((int)HUMAN_JOINTS <= (int)MAX_JOINTS, "pose capacity");

typedef struct {
    float height, breadth;
    Color hair, skin, scarf;
} Look;

typedef struct {
    float stride, phase, speed, lift, roll, lean, turn, look, breath;
    float turnSpeed, push, direction, vertical, land, elapsed, nod, tilt;
    float attack, gesture;
    int weapon, role;
    Point grade;
    bool guard, seated, skating, airborne, display, talking, evading;
} Pose;

static inline V grip(const Rig *r, int hand) {
    return transform(r->pose + PALM_L + hand, (V){hand ? .285f : -.285f, .677f, .094f});
}

void skeleton(Rig *r, const Look *a, V feet, float angle, Pose pose);
void twoBones(Joint *upper, Joint *lower, const Joint *base, V hinge, V mid, V target, V pole,
              float length);
void reachHand(Joint *j, int k, V target, V pole, float wrist);
void poseArms(Joint *j, const Pose *p, float step);
void dressHands(const Rig *r, Pose pose, bool sharp);
