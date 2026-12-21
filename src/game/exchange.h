#pragma once

// Stable facts at Bellbough. Only the first trial leaves a punched ticket.
// Zero-valued tunes (three low knocks) are legal once the ticket exists.
enum {
    ENTERED_BOUGH = 1,
    MET_TANSY = 2,
    DRUM_LIVE = 4,
    REED_LIVE = 8,
    FALSE_RECEIPT = 16,
    HEARD_SEDGE = 32,
    RETURN_WIRE = 64,
    MET_JOSS = 128,
    READ_SPLICE = 256,
    SEEN_SHRINE = 512,
    MEASURED_RAIN = 1024,
    FLOOD_STEPS = 2048,
    BRIDGE_NOTE = 4096,
    SENT_SUPPER = 8192,
    TUNE_SHIFT = 14,
    TRIAL_NOTES = 7 << TUNE_SHIFT,
    KNOCK_BITS = (1 << 17) - 1,
    BOTH_LINES = DRUM_LIVE | REED_LIVE,
    VALVE_BITS = (1u << 24) - 1
};
enum { VALVE_N = 1, VALVE_E = 2, VALVE_S = 4, VALVE_W = 8 };
enum { ON_GLASS, ON_REED, ON_CROWN, STATIONS };
enum { TURN_VALVES, KNOCK_THREE, PUNCHED, CHOOSE_CALL };
typedef struct {
    const char *name;
    int columns, rows, start, finish;
    // Clockwise socket masks at rest and under the original paint.
    uint8_t path[12], offset[12];
} Wiring;
extern const Wiring boughLines[STATIONS];
typedef struct {
    int station, cell, mode, turns, wait, errors, tune, length;
    bool help, meal;
} Switchboard;
bool validKnock(const Save *p);
int exitsAt(const Save *p, int board, int cell);
unsigned connectedPipe(const Save *p, int board, bool back, bool *open);
int valveTurns(const Save *p, int board, int cell);
int nextBend(const Save *p, int board);
