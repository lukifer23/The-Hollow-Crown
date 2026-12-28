#pragma once
#define TERN_REST 1.93f
enum { NORMAL_WORK, SERVE_TEA, TURN_KITE, RAKE_SALT, SIFT_SALT, TRIM_WICK,
       BRING_ONIONS, OPEN_BOOK, KETTLE_BREAK };
enum { CUP_SUN = 1, CUP_STARS = 2 };
// Permanent changes describe lights along the path. The individual flap,
// direction of travel and position of the bird are local to this visit.
enum { LAMP_RUMOR = 1, TERN_SENT, REEDS_LIT, KITES_LIT, LOFT_LIT, LAMPS_KEPT };
typedef struct {
    Point at;
    float yaw, distance, height, bank, beat, spread;
    int call, leg;
    bool waiting;
} FlightPath;

const Chapter *lampChapter(const Save *p);
bool validTern(const Save *p);
bool metWriter(const Save *p);
