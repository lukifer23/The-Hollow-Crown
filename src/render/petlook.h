#pragma once
#include "pelt.h"

// How the four of them are drawn, wherever they happen to be.
enum { WHERE_THEY_LIVE, OUT_WITH_YOU, IN_A_FRAME, ON_THE_PAGE, SITTINGS };
typedef struct {
    V at;
    float turn, t, size;
    int mood, who; // Who is which one of them this is, so that moving is remembered
    float look;    // Which way you are, from in front of them. 9 means nowhere special
    float step, pace, happy, flying, sink, wave, puff;
    int leap;      // In the air, counting down
    bool ball;
} Sitter;
enum { NOWHERE = 9 };
void macaw(const Sitter *s);
void flatCat(const Sitter *s);
void bigDog(const Sitter *s);
void beardedSage(const Sitter *s);

enum { BACKBONE = 7, TAIL = 6 };
typedef struct { // Nothing in here but numbers, so one can always turn into another
    Hoop back[BACKBONE];
    V head;
    float yaw, nod, cock;            // The head
    V leg[4][4];                     // Shoulder, elbow, wrist, paw. Left and right in front, then behind
    V tail[TAIL];
    float rear;                      // How far up on end
    float tip, lean, rise, pivot;    // All of them at once: over sideways, nose up, and off the ground
    float shut, gape, pant, prick;   // Eyes, mouth, tongue, ears
} Bones;
typedef struct {
    int mood;
    float since, last;
    bool ready;
    Bones from, now;
} Kept;
// From however they were to however they are now, without a jump.
const Bones *settle(Kept *k, const Bones *want, int mood, float t, float over);
float blink(float t, float every, float slow);
float easeLook(float *kept, float want, float t, float *last);
float towards(const Game *g, float x, float z, float face, float far);
