#pragma once
#include <stdbool.h>

// The last meeting. Five neighbors, one very old table, and somebody who
// said he would get up when it was warm.
enum {
    ASKED_CHAIRS = 1, // They've all said yes. Now where do they sit?
    ENTERED_ROUND = 2,
    MET_GUEST = 4, // Five of them. River, wing, glass, lamp, hammer.
    ALL_GUESTS = 31 << 2,
    TABLE_SET = 1 << 7,
    TOOK_CHAIR = 1 << 8, // Out of the middle of a much bigger one
    SIXTH_SET = 1 << 9,
    KING_WOKE = 1 << 10,
    ANSWERED = 1 << 11, // Three times, by the right person
    ALL_ANSWERED = 7 << 11,
    KING_UP = 1 << 14, // It's warm. He can get up now.
    ENTERED_STORE = 1 << 15,
    HEARD_SHARED = 1 << 16,
    HEARD_RETURNED = 1 << 17,
    SHARED_DAWN = 1 << 18, // One of these, for good
    RETURNED_HOURS = 1 << 19,
    DAWN_CAME = SHARED_DAWN | RETURNED_HOURS,
    RANG_HOME = 1 << 20,
    READ_WINTER = 1 << 21, // The sign comes first. The second try goes in.
    ENTERED_WINTER = 1 << 22,
    SAW_SNOWLING = 1 << 23,
    SAW_FLURRY = 1 << 24,
    SAW_WINTER = 1 << 25,
    BEAT_SNOWLING = 1 << 26,
    BEAT_FLURRY = 1 << 27,
    BEAT_WINTER = 1 << 28,
    SLEDGE_HOARD = 1 << 29,
    LAST_ICICLE = 1 << 30, // Frost holds on a little longer.
    TABLE_BITS = 0x7fffffff
};
enum { WINTER_LINE = -12, FIRES = 5, STOVES = 4 };
// At sixty ticks per second. Leave time for the King to ask who will help.
enum { YARA_FINISHES = 188, NOD_OFFERS = 324, OFFER_TICKS = 90 };
enum { RIVER_SEAT, WING_SEAT, GLASS_SEAT, LAMP_SEAT, HAMMER_SEAT };

// The five households and the baker. Quill counts the votes.
enum { BAKER_VOTE = FIRES, TABLE_VOTES };
typedef struct {
    bool share;
    const char *name, *note, *speech;
} DawnVote;
extern const DawnVote dawnVotes[TABLE_VOTES];
extern const CryptWall winterWalls[];
extern const int winterWallCount;
extern const Point tableHeart, sunTanks[FIRES], stoves[STOVES];

// Whose chair is at which place. They go round the way the pipe does.
typedef struct {
    int at[FIRES];
} Seating;
void muddle(Seating *s);
bool swapChair(Seating *s, int place); // True once the right one is there
bool seatedWell(const Seating *s);

bool validTable(const Save *p);
bool tableOpen(const Save *p, int site);
bool atTable(const Save *p); // Quill and Bettany have come downstairs
// West of the bandstand. The small chair faces the table, with
// its approach in the lane between the two circles.
#define GREEN_TABLE_X (-3.0f)
#define GREEN_TABLE_Z 9.16f
#define GREEN_CHAIR_ANGLE (PI / 3)
#define GREEN_TABLE_RADIUS 2.35f
bool companyAt(const Save *p, int area, float x, float z, float r); // Somebody's standing there
bool tableSolid(int area, float x, float z, float r, float height);
