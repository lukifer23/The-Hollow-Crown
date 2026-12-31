#pragma once
// Three post boxes, the crown's first hearth and the door back to the pass.
// Bits 0..2 identify permanent addresses, independent of their map order.
enum { PEAR_WATCH, TWIN_MILLS, GOLD_ROOST, SKY_HEARTH, WIND_DOOR, PERCHES };
enum { POST_BAG = 3, ALL_SENT = 7, PLUMES = 12, ALL_PLUMES = 4095 };
enum { CALL_HOME = 60, RIME_ASKS = 60 * 90, FLIGHT_TOP = 53, FLIGHT_LIMIT = 96 };
enum { WIND_READY, MAIL_CHOOSER, MAIL_READ, MAIL_REPLY, FIRST_LIGHT, GATE_RETURN };
typedef struct {
    float x, y, z;
} SkyPoint;
typedef struct {
    SkyPoint sky;
    const char *name;
    Color paint;
} Perch;
typedef struct {
    const char *seal, *letter, *reply;
    int to;
} Letter;
typedef struct {
    float altitude, climb, speed, turn, bank, angle, orbit, beat, overlook;
    int goal, card, paper, recall, burst, petals, takeoff, looking;
    int aimless;           // Ticks since a letter or a feather. Rime notices
    bool steer, reveal, wrong;
} Flight;

extern const Perch perches[PERCHES];
extern const SkyPoint plumes[PLUMES];
extern const Letter letters[POST_BAG];

float cloudFloor(float x, float z);
bool skyValid(const Save *p);
int postAt(const Save *p);
int blueFeathers(const Save *p);
const Chapter *skyChapter(const Save *p);
