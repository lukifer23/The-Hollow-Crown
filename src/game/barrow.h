#pragma once
#include "game.h"

// Burdock's materials. A gift is indexed by the trail where it was found.
enum { CLUB_CROP, CLUB_STOCK, CLUB_GIFT };
typedef struct {
    int id, count;
    const char *label;
} ClubPart;
typedef struct {
    int source;
    ClubPart part[2];
} ClubPlan;
extern const ClubPlan clubPlans[MAKES];
bool changeCrop(Save *p, int crop, int amount);
int partsHeld(const Save *p, int make, int part);
void clubCost(const Save *have, int make, char *line, int size);
void clubKeys(const Save *p, int mode, int row, char *line, int size);
