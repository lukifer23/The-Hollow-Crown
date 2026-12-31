#pragma once
#include "duels.h"
#include "warning.h"

// The navigator and the scorer may inspect the world. The decision
// about a blow only receives this delayed reading of the screen.
typedef struct {
    int bar, ice;
    bool counter, glide, spark, caller, sheltered, mirror;
} Cue;
typedef struct {
    int kit, policy, seed;
    int warnings, guards, attempts, casts, rolls, follow, waited, exposures;
    unsigned last;
    Cue seen[28], display;
    int since, lead, swing, holds;
    bool stand;
    bool raised, tried, prepared, opening;
    bool renew; // Casts again when the last one's used up. Off in the Low Crypt's table.
} Practice;

enum { EARLY, MEASURED, LATE, RUSH, ROLL, WRONG, LEARNED, FIXED, HABITS };
void nextOpponent(Practice *p, bool opening);
unsigned buttons(Practice *p, Cue cue, bool captain);
void practiceCrypt(int kit, int mode, int policy, int seed);
void reportPractice(int fell);
void approachChoir(void);
