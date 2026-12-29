#pragma once

// Two ways through each trial. Crossings, bouts and clean bouts are
// separate marks. First credit is per trial, even if you do both.
enum {
    YARD_ENTERED = 1, BRIDGE_MARK = 2, BOUT_MARK = 16, CLEAN_MARK = 128,
    HALL_SIGNED = 1 << 10, FITTING_PAID = 1 << 11, FITTING = 1 << 12,
    YARD_READ = 1 << 14, YARD_MASK = (1u << 15) - 1
};
enum { ORIGINAL_GRIP, QUICK_GRIP, HEAVY_GRIP, FITTINGS, FIT_COST = 6 };
enum { YARD_WELCOME, YARD_BOARD, YARD_BRIEF, YARD_BENCH, YARD_BUY, YARD_FLOOR,
       YARD_PAUSE, YARD_RESULT, YARD_RETURN, YARD_LOG };
enum { STAG_MASK, HARE_MASK, SPARRING_PARTS };
enum { FOLLOW_STEP, LIFT_SHIELD, YARD_RUSH, CATCH_BREATH, PINNED_STEP, GUARD_SWAP, BENCHED };
enum { GRID_CELLS = 25, YARD_ROUNDS = 3 };
enum {
    SAY_NONE, SAY_OFF, SAY_MOON, SAY_SUN, SAY_TOGETHER, SAY_STAND, SAY_LATE,
    SAY_BLOCK, SAY_PARRY, SAY_SPENT, SAY_DODGE, SAY_HIT, SAY_OTHER, SAY_SWAP,
    SAY_DEFLECT, SAY_CLOSER, SAY_WAIT, SAY_TURN, SAY_SHORT,
    SAY_WEIGHT, SAY_BRACE, SAY_LIGHT, SAY_EARLY, SAY_LOST, SAY_BRIGHT
};

typedef struct {
    float x, z, face, aimX, aimZ;
    int mode, age, length, hits, run, flash;
    bool checked, second;
} YardRival;
typedef struct {
    int mode, round, fit, actor, time, message, timeout;
    bool bout, won, newMark, stick, sample;
    // The puzzle uses explicit tile numbers. During a crossing the two
    // pieces may move in either order. Nobody ever falls between tiles.
    int tile[2], from, stepping, turns, active;
    // During a bout the camera covers the whole mat in world coordinates.
    float x, z, face, dx, dz, dotX, dotZ, stride, pace;
    int guard, lapse, dash, tired, swing, cool, stun, safe, lives, partners, buffer;
    bool blocking, traded;
    // Dot's lit crossing is a choice at the rail. Only the original
    // trial stamps travel home. No extra credit for carrying a flame.
    bool lit, protect, brace, helped;
    int load; // Steps on the same handle. Positive for you, negative for Dot.
    YardRival rival[SPARRING_PARTS];
} Yard;

int yardDelay(int fit);
int yardParry(int fit);
int yardScores(unsigned flags);
int yardRound(unsigned flags);
const char *gripName(int fit);
const char *yardName(int round);
const char *yardMessage(int id);
char yardTile(int round, int cell);
int yardStep(int round, int a, int b, int step);
int yardGoal(int a, int b);
void startBout(Yard *y);
float lampSide(const Yard *y);
bool coversLamp(const Yard *y);
bool catchTheWick(const Yard *y);
bool needsHand(const Yard *y);
