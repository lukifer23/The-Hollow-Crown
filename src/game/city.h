#pragma once
#include <stdbool.h>

// Quill works behind the stamp. The A prompt is on the visitor's side.
#define CLERK_COUNTER 5
#define QUILL_DESK_Z (-3.1f)

// King's Rest, over the water and under a lid. Everybody in it is warm, and
// everybody is a bit worried about what happens if they ever aren't.
enum {
    ENTERED_CITY = 1,
    MET_POSY = 2,     // Keeps one window lit, in case anybody comes
    FELT_PIPE = 4,    // Five marks on it. River, wing, glass, lamp, hammer.
    MET_BETTANY = 8,  // Has a very good reason to be frightened of the cold
    ENTERED_HALL = 16,
    MET_QUILL = 32,   // The clerk with the stamp
    GAVE_LETTER = 64, // Number forty-two, into somebody's hand
    HEARD_VOICE = 128,
    SAME_COUGH = 256, // Twice, in the same place. An echo repeats.
    ENTERED_LOFT = 512,
    LID_OPEN = 1024,
    SAW_THRONE = 2048, // A small wooden chair with a big gold one built round it
    TOLD_QUILL = 4096,
    READ_CLOCK = 1 << 13,
    READ_HOLES = 1 << 14,
    SAW_HOMEWARD = 1 << 15,
    READ_ARMORY = 1 << 16, // The sign comes first. The second try goes in.
    ENTERED_ARMORY = 1 << 17,
    SAW_GUARD = 1 << 18,
    SAW_MOTHLIGHT = 1 << 19,
    SAW_EMPTY = 1 << 20,
    BEAT_GUARD = 1 << 21,
    BEAT_MOTH = 1 << 22,
    BEAT_ARMOR = 1 << 23,
    POLISH_HOARD = 1 << 24,
    HELMET_HOARD = 1 << 25,
    SPARE_STRAP = 1 << 26, // Blocking takes a little less out of you.
    MET_CAT = 1 << 27,
    CITY_BITS = (1 << 28) - 1
};
enum { ARMORY_LINE = -12 };
extern const CryptWall cityWalls[], hallWalls[], armoryWalls[];
extern const int cityWallCount, hallWallCount, armoryWallCount;

// The lid is three rings with a gap in each. Every handle turns its own ring
// and nudges the next one in, so start with the big one.
enum { LID_RINGS = 3, RING_STEPS = 8 };
typedef struct {
    int turned[LID_RINGS];
} LidPanel;
int lidStep(const LidPanel *lid, int ring); // Nought is lined up.
void turnRing(LidPanel *lid, int handle);
bool lidClear(const LidPanel *lid);

bool validCity(const Save *p);
bool cityOpen(const Save *p, int site);
bool citySolid(int area, float x, float z, float r, float height, bool lens);
