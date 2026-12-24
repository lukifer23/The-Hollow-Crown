#pragma once

// Everybody who lives along the wardens' road. Seven animals beyond the original
// guide, what the March's anglers bring home, and the trail that Dot's log
// lost. Nothing here can be fought.
enum { TOAST_MOTH, LANTERN_OWL, STAIR_OTTER, CURTSEY_BIRD, HUSHFIN, WICK_SNAIL, PANE_FISH, ROAD_KINDS };
// A creature's place is worked out from the clock. It has no slot and no save.
typedef struct {
    Point at;
    float height, yaw;
} Roost;
bool roadHome(const Save *p, int kind);
extern const uint16_t roadDistricts[ROAD_KINDS];

// Two waters in the March. Index zero stays the river trout.
enum { RIVER, QUAY_WATER, STEP_WATER, BELL_WATER, SALT_WATER, ICE_WATER, HOT_WATER, QUIET_WATER, GLASS_WATER, WATERS };
typedef struct {
    int item, low, high; // Goods, then centimetres.
    const char *place, *name, *plural, *miss, *landed;
} Water;
extern const Water waters[WATERS];
int catchCount(const Save *p, int water);
int catchBest(const Save *p, int water);

// Stable facts of the 39th story, each one after the one before it.
enum {
    READ_GAP = 1,
    READ_POST = 2,
    READ_BEND = 4,
    READ_HALL = 8,
    READ_ROW = 16,
    READ_STAIR = 32,
    FOUND_HOLT = 64,
    HUNG_LOW = 128, // A lamp of their own. Without this bit they kept Dot's three.
    BEEN_KIND = 256,
    JUNIOR = 512,
    TRACK_BITS = (1 << 10) - 1
};
enum { PRINTS_READ = 5, ASKED = 2, TOES = 3 };
enum { ASK_WHO, ASK_WAY, ASK_AGE, ASK_COUNT };
enum { WOLF_PAW, WEB_FOOT, BIRD_TOES, SMALL_BOOT };
enum { WAY_NORTH, WAY_EAST, WAY_SOUTH, WAY_WEST };
enum { JUST_NOW, LAST_NIGHT, DAYS_AGO };
typedef struct {
    int kind, answer;
    int8_t pick[TOES]; // Drawings, or how many walked here.
    const char *ask, *right, *wrong;
} TrackQuestion;
typedef struct {
    int site, fact;
    int heading, age, walkers;
    TrackQuestion question[ASKED];
    const char *found;
} TrackPage;
extern const TrackPage trackPages[PRINTS_READ];
int trackChoices(const TrackQuestion *q);
// Nothing on the page is saved until both questions are answered.
typedef struct {
    int print, step, pick, wait, errors;
    bool help, right, gift;
} TrackPanel;
// Prints on the ground lead from one page to the next.
typedef struct {
    int area, after, count; // `after` is the fact that brings them out.
    Point at[6];
} PrintLine;
enum { PRINT_LINES = 6 };
extern const PrintLine printLines[PRINT_LINES];
int nextPrint(const Save *p); // -1 before the log and after the last page
bool trackSiteOpen(const Save *p, int site);
bool validTracks(const Save *p);
