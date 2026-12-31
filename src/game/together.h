#pragma once
#include <stdbool.h>
#include <stdint.h>

// Whoever shares the cottage comes for a walk, and the three pets at home learn
// three tricks each. There are six good places for two, and one small thing to
// bring home from every one of them for the chime on the porch.
enum { TWO_PLACES = 6, TRICKS_EACH = 3, ALL_TRICKS = 9, HAND_SIGNS = 3, STEPS_BEHIND = 24, CIRCUS_ACTS = 6 };
enum {
    ALONG = 1,           // They're out with you
    SAT_AT = 1 << 1,     // One bit for each of the six places
    KNOWS = 1 << 7,      // One for each trick: Stellum's three, Claude's, then Sasha's
    CIRCUS_DONE = 1 << 16,
    TOGETHER_BITS = (1 << 17) - 1
};
typedef struct {
    const char *name;
    unsigned signal[HAND_SIGNS]; // Three buttons, in order
    int mood;                 // What it looks like. See pets.h
    const char *nearly, *done;
} Trick;
extern const Trick petTricks[ALL_TRICKS];
// None of this is saved
typedef struct {
    int area;
    float x, z, yaw, pace, phase; // Whoever's walking with you, and where their legs have got to
    float trail[STEPS_BEHIND][2];
    float wasX, wasZ;            // Where you were a moment ago, and how long you've been there
    int still;
    int step, chat;
    bool moving;
    uint8_t walkXP;              // Actual award, held until the conversation closes
    int row, at, showing, tried; // The tricks page
    int act, acting;             // The circus, counting from one, and how long this bit has been going
    int brought;                 // Something for the chime, once you've read what they said
} Together;
