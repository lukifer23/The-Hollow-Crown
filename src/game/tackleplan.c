#include "game.h"

// Where the stools are. The map tools read these too.
const FishingSpot fishingSpots[SPOTS] = {
    {FISH_SPOT, BELLWATER, 5.1f, -6, -PI / 2, -.05f},
    {FISH_SPOT + 1, FIELD, 0, -546.2f, PI, BRINE_LEVEL},
    {FISH_SPOT + 2, SPINE, -14.3f, 30, PI / 2, 4.92f},
    {FISH_SPOT + 3, EMBERFALL, SPRING_X, SPRING_Z + SPRING_R + .7f, PI, .14f},
    {FISH_SPOT + 4, UNDERDEEP, -LAKE_R - .6f, LAKE_Z, PI / 2, .08f},
    {FISH_SPOT + 5, GLASS_COAST, 9.8f, SHORE_Z - .5f, 0, .05f}};
