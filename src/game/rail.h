#pragma once

// The two red rails use the same footing, fighter, bow and recovery.
// Each machine owns its target, warning, pressure and opening. This is
// the state of one attempt. No pose, cooldown or blow belongs in a save.
enum RailInput { RAIL_WAIT, RAIL_SHORT, RAIL_CAST, RAIL_STRIKE };
typedef struct {
    float x, z, dx, dz, heading, stride, pace, tx, tz;
    int tick, length, stage, beat, lives, broken, heat, cue, fade;
    int guard, evade, lash, delay, draw, spark, stun, bow;
    int spell, cast, recover, chill, flare, vine, ward;
    int helper, age, steam;
    bool spoiled, parried;
} RailFight;
