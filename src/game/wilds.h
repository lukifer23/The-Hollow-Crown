#pragma once

// Eight neighbors that aren't in anybody's book yet. Every one of them keeps
// to a few favorite spots and gets on with its day whether or not anybody is
// looking. A place, a pose and a bad case of shyness are all worked out from
// the clock. Only the first sighting is kept, and Ivi's empty frames.
enum { BROOM_BADGER, PUDDLE_FROG, MITTEN_FOX, TRUFFLE_PIG, BUTTON_SQUIRREL, CINDER_MOUSE, SAND_SEAL, CROWN_PIGEON, WILD_KINDS };
enum { READ_FRAMES = 1, FRAMES_FULL = 2, FRAMES_BITS = 3 };
enum { HAUNTS = 33, HERD = 5 };
enum { WILD_PIN = -6144, NEIGHBOR_TARGET = -27 };
typedef struct {
    uint8_t kind, area, district, count;
    Point at;
    float yaw; // The way they look, with their front door behind them
} Haunt;
extern const Haunt haunts[HAUNTS];
typedef struct {
    float shy[HAUNTS]; // From 0, at home to visitors, to 1, gone behind something
    float act;         // How far the one being watched has got with its favorite trick
    int looking;       // The spot being watched, plus one
    bool glass;        // And whether it's with L1
} Neighbors;
typedef struct {
    Point at;
    float yaw, up, pace, phase; // Walking is worked out from the places, a moment apart
    float throat, splash; // One call, one landing. Drawn, never saved.
    float crouch, dive;   // Anticipation and depth in the snow.
} Beast;
