#pragma once

// The three low bits are the three lamps at the Toll House. Each
// inscription or tool is a fact already stored in placesRead.
enum {
    BEARINGS = 3,
    TOWPATH_LIT = 7,
    VEIL_TOLD = 8,
    ROAD_PASS = 16,
    INSCRIPTION = 1,
    SPYGLASS = 2,
    MOORING = 4,
    LANTERNS = 8,
    ROAD_TARGET = -16
};
typedef struct {
    int bit, place;
    float height;
    const char *name, *riddle, *hint;
} Bearing;
typedef struct {
    float yaw;
    int lamp, hold, result;
    bool help;
} SurveyView;

typedef struct {
    Point position;
    float yaw;
} Courier;

bool courierAt(const Save *p, Courier *out);
bool canTradeOutside(const Save *p);

extern const Bearing bearings[BEARINGS];
int roadClues(const Save *p);
bool roadKnown(const Save *p);
bool roadOpen(const Save *p);
int roadLead(const Save *p);
int journalCount(const Save *p);
int journalId(const Save *p, int row);
int journalRow(const Save *p, int id);
const char *loosePage(const Save *p);
bool roadValid(const Save *p);
const Chapter *towpathChapter(const Save *p);
const char *inscription(const Save *p, int mark);
bool cluePlace(int mark);
const char *wayAction(const Save *p, int mark);
float bearingAngle(int i);
float bearingError(const SurveyView *s);
bool linedUp(const SurveyView *s);
int nextBearing(int mask, int selected, int delta);
bool relitLane(int i);
