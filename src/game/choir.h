#pragma once
#include "breathlock.h"
#include "changes.h"
#include "glimmer.h"

// The drowned cathedral under the March, and whoever hung Osier's bell there.
// The water rises and falls as something below it breathes. Nobody can drown and
// a practice bout is only ever by invitation.
enum {
    PAID_FARE = 1,      // Joss took a tale and untied the boat.
    ENTERED_CHOIR = 2,
    FIRST_LOCK = 4,     // Three water doors, held shut on a full breath.
    SECOND_LOCK = 8,
    THIRD_LOCK = 16,
    MET_WARDEN = 32,
    RANG_WINDOWS = 64,  // Three changes, in the order the windows show.
    READ_WATERLIGHT = 128, // The wall that can only be read by light off the water.
    HEARD_ORDER = 256,  // The same words from the pipe, twice, to the breath.
    HEARD_BREATHER = 512,
    ASKED_MARCH = 1024, // What Sedge would do, and what Jory would.
    ASKED_OSIER = 2048,
    BELL_HOME = 4096,   // Exactly one of these two ends the story.
    BELL_STAYS = 8192,
    TOLD_JOSS = 16384,
    SPARRED = 32768,    // Never needed, never worth more than listening.
    CHOIR_BITS = (1 << 16) - 1,
    BELL_CHOSEN = BELL_HOME | BELL_STAYS
};
// Three channels cross the nave from wall to wall. A raft fills each one as soon
// as its lock is set, so nobody ever swims and nobody can be cut off.
enum { CHANNELS = 3 };
extern const float channels[CHANNELS]; // The middle of each, along z.
#define CHANNEL_HALF 1.3f
int choirGap(float z, float r); // The channel within r of a traveler, or -1
// Water doors and window ropes. Nothing is saved until a panel is finished.
typedef struct {
    int board, state, door, moves;
    float level[4]; // Eased for the picture. The breath outside comes first.
    bool help;
} LockPanel;
typedef struct {
    int round, state, rope, pulls, swing, wait;
    bool help;
} RopePanel;
typedef struct {
    int round, state, moves, wait, flash;
    float lamp, level, tilt; // Eased for the picture
    bool help;
} LightPanel;
// A friendly bout with padded oars. The Warden swings as slowly as a tide and
// waits for ever in the gentlest mode. A miss only means the same swing again.
enum { OAR_TURNS = 7, OAR_LIFT = 54, OAR_TIME = 100, OAR_LAND = 34 };
typedef struct {
    int turn, clock, land, missed; // land runs down after a tok or a soft bonk
    bool blocked;
    float swing, guard; // Eased for the picture
} OarBout;
int oarSide(int turn); // -1 left, 0 overhead, 1 right, as the traveler sees it
extern const char *const waterWords[GLIMMER_BOARDS][GLIMMER_WORDS];
bool validChoir(const Save *p);
bool choirOpen(const Save *p, int site);
