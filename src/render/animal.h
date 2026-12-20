#pragma once

#include "rig.h"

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
    LIDS
};
enum Paint { HIDE, RIDGE, BELLY, CREST, SAFFRON, MEMBRANE, AMBER, ONYX, GLINT };

void bellwingFold(Joint *tip,const Joint *arm,int side,float angle);
void suppingCrab(V at, float size, float angle, float t, Color shell, float fit, V leap, float call,
                 float tuck);
void valleyAnimal(int kind, V origin, float angle, float t, float stride, float pace, float size,
                  Point grade, float flight, float forage);
