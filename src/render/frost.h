#pragma once
#include "rig.h"

// Bind-space keys shared by Rime's curled coat and flight feathers.
enum CourierBone {
    DRAGON_CHEST,
    HAUNCH,
    RUDDER,
    THROAT,
    RIME_HEAD,
    LIP,
    CHIN,
    EAR_L,
    EAR_R,
    BELL_L,
    SAIL_L,
    SAIL_R,
    FORE_L,
    FORE_R,
    HIND_L,
    HIND_R,
    WRIST_L,
    WRIST_R,
    TAIL_MID,
    TAIL_FIN,
    PINION_L,
    PINION_R,
    TALON_L,
    TALON_R,
    HOCK_L,
    HOCK_R,
    FAN_L,
    FAN_R,
    RIME_LID,
    RIME_BROW_L,
    RIME_BROW_R,
    COURIER_BONES
};

float courierPose(Joint *j, const Game *g);
