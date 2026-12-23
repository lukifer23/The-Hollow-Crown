#pragma once
#include <stdbool.h>

// The Glass Coast, through the gap the sleeper left. The palace had the biggest
// window in the world here. The sea has been handing it back a bit at a time.
enum {
    ENTERED_COAST = 1,
    MET_MARRAM = 2,
    PIECE_RIVER = 4, // Blue, in a rock pool. Only when the tide is out.
    PIECE_WING = 8,  // White, under a gull who will move if nobody rushes
    PIECE_GLASS = 16, // Green, blown by Marram
    PIECE_LAMP = 32, // Yellow, at the back of the caves
    PIECE_HAMMER = 64, // Red, in the net. Only when the tide is in.
    ALL_PIECES = 124,
    WINDOW_WHOLE = 128,
    SAW_OBSERVATORY = 256,
    TURNED_SUN = 512,
    SAW_PICTURE = 1024, // Five chairs, and a sixth one, small and empty
    TOLD_MARRAM = 2048,
    ENTERED_CAVES = 1 << 12,
    READ_LOOK = 1 << 13, // The sign comes first. The second try goes in.
    ENTERED_LOOK = 1 << 14,
    SAW_BOTTLER = 1 << 15,
    SAW_GLIMMER = 1 << 16,
    SAW_LOOKING = 1 << 17,
    BEAT_BOTTLER = 1 << 18,
    BEAT_GLIMMER = 1 << 19,
    BEAT_LOOKING = 1 << 20,
    SHELL_HOARD = 1 << 21,
    FRAME_HOARD = 1 << 22,
    HAND_MIRROR = 1 << 23, // A well-timed shield sends more back.
    READ_TIDEMARKS = 1 << 24,
    SAW_KINGS_REST = 1 << 25, // Across the water, under a round shadow
    SEA_OUT = 1 << 26,
    MET_BOOM = 1 << 27,
    COAST_BITS = (1 << 28) - 1
};
// South of the shore is always dry. The flats are dry when the tide is out.
// The channel beyond them never is, and the island always is.
enum { LOOK_LINE = -13 };
#define SHORE_Z 2.f
#define CHANNEL_Z 11.4f
#define ISLE_Z 18.f
#define ISLE_R 4.8f
extern const CryptWall coastWalls[], caveWalls[], starWalls[], lookWalls[];
extern const int coastWallCount, caveWallCount, starWallCount, lookWallCount;

// Blowholes. A hiss, then a whoosh. All it does is put you back where you were.
enum { SPOUTS = 5, SPOUT_ROUND = 260, SPOUT_HISS = 70, SPOUT_WET = 44 };
extern const Point spouts[SPOUTS];
#define SPOUT_R 1.35f
int spoutClock(int tick, int i); // 0 while quiet, 1 hissing, 2 whooshing

// Three mirrors on stands, each with eight notches. The sun does the rest.
enum { SUN_MIRRORS = 3, NOTCHES = 8 };
typedef struct {
    int turn[SUN_MIRRORS];
} SunPanel;
extern const Point sunMirrors[SUN_MIRRORS], sunIn, sunWindow;
float sunAim(int mirror, int turn);
int sunNotch(int mirror);                                  // The one that passes the light on
int sunPath(const int turn[SUN_MIRRORS], Point *way, int most); // Points along the beam
bool sunHome(const int turn[SUN_MIRRORS]);

bool validCoast(const Save *p);
bool coastOpen(const Save *p, int site);
bool seaAt(float x, float z, float r, bool out);
bool seaStops(const Save *p, float x, float z, float r);
int piecesFound(const Save *p);
