#pragma once
enum { FLOCK_TICKS = 660, PASS_TICKS = 34, PASS_REST = 72 };
#define LANE_HALF_WIDTH .64f
#define WATCH_MARGIN .28f
// The Tooth Gate, west of Len. The herd can go round the watch.
#define DROVE_LINE (-9.5f)
#define DROVE_REFUGE (-14.6f)
#define DROVE_GATE_X (-27.4f)
#define DROVE_GATE_Z 18.2f
#define DROVE_STONE_X 5.25f
#define DROVE_STONE_Z (-1.4f)
// The two sheaves have the same footprints in the simulation and the view.
#define BARLEY_X 3.52f
#define BARLEY_Z (-5.45f)
#define BARLEY_RADIUS 1.25f
enum { RUSTLE_TICKS = 146 };
enum {
    DROVE_HEARD = 1,    // read the warning at the red gate
    DROVE_REED = 2,     // the noise comes from the wind, not a wolf
    DROVE_PIN = 4,      // restored the pipes from the near bank
    DROVE_SILENT = 8,   // broke the line in a fight
    DROVE_OPEN = 16,    // swung the gate
    DROVE_LOWER = 32,   // chose the spring path instead of the ridge
    DROVE_RECORD = 63
};
// Everything here is discarded at the lamp. No attack survives a reload.
typedef struct {
    int next, previous, breath, offer, sheep;
    int rustle; // Remaining steps to an empty patch. Sign selects a side.
    bool alerted, calling, turn, trodden;
} Watch;
