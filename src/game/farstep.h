#pragma once

// A ledge is always safe. Never save a root in motion or the state of
// either keeper. Two completed spans are enough to resume at the last gap.
enum { STEP_EAST = 26, STEP_NORTH = 29, ROOT_SPANS = 3, FIVE_TRACKS = 5 };
enum {
    FOUND_FARSTEP = 1,
    HESTER_MET = 2,
    HEEL_SKETCH = 4,
    WHORL_SKETCH = 8,
    NEST_SKETCH = 16,
    FOREST_MAP = HEEL_SKETCH | WHORL_SKETCH | NEST_SKETCH,
    HEARD_SMALL = 32,
    FORK_READY = HESTER_MET | FOREST_MAP | HEARD_SMALL,
    FIRST_LEDGE = 64,
    NEXT_LEDGE = 128,
    CALLED_ACROSS = 256,
    STRAPS_CUT = 512,
    TREE_ACROSS = CALLED_ACROSS | STRAPS_CUT,
    HEEL_TRAIL = 1024,
    HORN_TRAIL = 2048,
    STEP_CHART = HEEL_TRAIL | HORN_TRAIL,
    HESTER_HOME = 4096,
    PINDA_LEAF = 8192,
    QUIET_WALK = 16384,
    CLEAR_FORK = 32768,
    CALLED_AGAIN = 65536,
    CUT_AGAIN = 131072,
    FOUND_NUT = 262144,
    STEP_BITS = (FOUND_NUT << 1) - 1
};
enum ForestPage {
    STEP_OUT,
    STEP_BACK,
    STEP_TRACK,
    STEP_GATE,
    STEP_ATLAS,
    STEP_SONG,
    STEP_HELP,
    STEP_RULES,
    STEP_BOUT,
    STEP_PAUSE,
    STEP_LOST,
    STEP_WON,
    STEP_TRAIL,
    STEP_SIGN,
    STEP_CODA,
    STEP_NUT
};
enum RootResult {
    NO_CALL,
    CANNOT_STEP,
    NEW_BANK,
    NEW_ROOT,
    OTHER_ROOT,
    LITTLE_WAIT,
    FROM_LEDGE,
    LAST_CROSS
};
typedef struct {
    int mode, age, row, site, notes;
    int leg, place, beat[2], previous[2], move, calls, tip;
    bool marked, practice;
} Footpath;
enum WatchBeat { WATCH_FOLLOW, WATCH_SETTLE, WATCH_RUN, WATCH_REST };
enum StepReply {
    FORK_READY_NOW,
    WATCH_STEP,
    KEEP_WATCHING,
    BRACED,
    OVERHELD,
    GRAZED,
    RELEASED,
    CUT_RING,
    IN_WAY,
    BACKSHOT,
    HELD_FAST,
    IN_SHADE,
    SHORT_REACH,
    NO_OPENING,
    ROOT_MOVED,
    CHILL_WOOD,
    FIND_KNOT,
    LOW_HEDGE,
    COLD_HAND,
    REST_HAND,
    HOLD_AIM,
    SHARP_FRIEND,
    LEAN_IN
};
typedef struct {
    float x, z, face, dx, dz, stride, heading, pace;
    float shieldX, shieldZ, archX, fromX, fromZ, toX, toZ;
    float shotX, shotZ, vx, vz, aimX, aimZ;
    int clock, guards, cords, lives, wounds, watch, age, drawTime, shot, breath;
    int guard, delay, stun, dodge, swung, safe, draw, bolt, parry, flash, shock;
    int frost, glow, vine, cast, cool, cuff, pet, notice, reply, opening;
    int aim, school, hits;
    bool farPost;
} HedgeFight;

int rootTrack(int phase);
int shelterTrack(int leg);
int firstTrack(int leg, int who);
int nextTrack(int leg, int who, int signal, int phase);
int footTrack(const Footpath *f, int place);
int stepsLeft(const Footpath *f);
int callHint(const Footpath *f);
float walkingRoot(const HedgeFight *f);
float slidingRoot(const HedgeFight *f);
