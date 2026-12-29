#pragma once
#include "game.h"

// A choice to follow persists even where a friend has to wait outside.
typedef enum {
    NOT_INTRODUCED,
    GUARDING_BELL,
    PET_IN_BED,
    PET_AT_HOME,
    PET_AT_BURROW,
    PET_AT_BELL,
    PET_WITH_YOU,
    PET_WAITING
} FriendPlace;
FriendPlace friendPlace(const Save *p, int kind);
const char *friendWhere(const Save *p, int kind);
const char *friendDetail(const Save *p, int kind);
const char *beforeTreat(const Save *p, int kind);
const char *lenWithBloom(const Game *g);
bool friendKnown(const Save *p, int row);
int trickOnPage(const Game *g);
int nextOnPage(const Game *g);
typedef struct {
    const char *title, *memory, *next;
} FriendNote;
FriendNote friendNote(const Save *p, int row);
