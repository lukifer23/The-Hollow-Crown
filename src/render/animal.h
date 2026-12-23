#pragma once

#include "rig.h"
#include "hoofbeat.h"

enum AnimalBone {
    BODY,
    SKULL,
    JAW,
    FAN0,
    FAN1,
    LEG0,
    LEG1,
    LEG2,
    LEG3,
    SAIL0,
    SAIL1,
    TIP0,
    TIP1,
    TENDRIL0,
    TENDRIL1,
    TENDRIL2,
    FOOT0,
    FOOT1,
    FOOT2,
    FOOT3,
    LIDS,
    EAR0,
    EAR1,
    HOOF0,
    HOOF1,
    HOOF2,
    HOOF3,
    NECK_RUFF,
    THIGH0,
    THIGH1
};
_Static_assert((int)THIGH1 < MAX_JOINTS, "Sunhart leg joints exceed rig capacity");
enum Paint { HIDE, RIDGE, BELLY, CREST, SAFFRON, MEMBRANE, AMBER, ONYX, GLINT, TAWNY };

void animalFeet(Joint *j, const Joint *root, StepKind kind, float phase, float effort, Point grade,
                HartSpring spring);
void hartPose(Joint *j, V origin, float angle, float t, float phase, float speed, float size,
              float graze, Point grade, HartSpring spring);
typedef struct {
    float speed, alert, bank;
    Point grade;
    bool nest;
} HareMotion;
void harePose(Joint *p, V at, float angle, float size, float t, float phase, HareMotion motion);
void trailHare(const Buddy *b, int area, float height, float t, int worn);
void bellwingFold(Joint *tip,const Joint *arm,int side,float angle);
void suppingCrab(V at, float size, float angle, float t, Color shell, float fit, V leap, float call,
                 float tuck);
void valleyAnimal(int kind, V origin, float angle, float t, float stride, float pace, float size,
                  Point grade, float flight, float forage);
