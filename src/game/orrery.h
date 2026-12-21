#pragma once

// The Skyworks records evidence and mechanism detents. Everything from
// footsteps on the glass to a spark in flight belongs to the current room.
enum {
    SAW_ORRERY = 1,
    SAW_CISTERN = 2,
    SAW_RISE = 4,
    FIRED_GLASS = 8,
    FIRED_RIVER = 16,
    CATS_EYE = 32,
    FIRED_SMITH = 64,
    FIRED_LAMP = 128,
    STORED_WIND = 256,
    SAW_LOFT = 512,
    POST_OPEN = 1024,
    READ_CRADLE = 2048,
    READ_SKY = 4096,
    READ_TIDE = 8192,
    FIRED_POST = 16384,
    BOTH_WEST = FIRED_GLASS | FIRED_RIVER,
    BOTH_EAST = FIRED_SMITH | FIRED_LAMP,
    SKY_FOUR = BOTH_WEST | BOTH_EAST,
    SKY_FIVE = SKY_FOUR | FIRED_POST,
    SKY_COL = 16,
    SKY_ROW = 19,
    SKY_HAND = 22,
    SKY_BITE = 25,
    SKY_RECORDS = 0xfff7fff
};
enum { WELL_TICKS = 28 };
typedef struct {
    int x, z, fire;
    const char *name;
} StarWell;
typedef struct {
    int touch, coal, gust, chime, lit;
    int ring, hand, bite, wrong;
    bool help;
} SkyWork;
static inline bool inSkyworks(int a) {
    return a >= ORRERY && a <= HOURWELL;
}
static inline float vaultRoof(int area) {
    return area == MERIDIAN     ? 19.2f
           : area == HOURWELL   ? 13.5f
           : area == ORRERY     ? 16.6f
           : area == EMBER_RISE ? 14.8f
           : area == POST_LOFT  ? 8.4f
                                : 11.9f;
}
static inline int skyWheel(unsigned w, int shift) {
    return (int)(w >> shift) & 7;
}
static inline float starX(int col) {
    return 2.5f * (col - 2);
}
static inline float starZ(int row) {
    return 2.5f * (row - 2) + 1;
}
extern const StarWell starWells[3];
int beamFire(unsigned w);
bool onAnvil(float x, float z);
bool skyBridge(unsigned w);
bool validSky(const Save *p);
const Chapter *orbitChapter(const Save *p);
