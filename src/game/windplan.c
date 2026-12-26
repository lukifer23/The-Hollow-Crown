#include "game.h"

// The Weather Round, and who you can fly it with.
const WindSpot windStart = {0, 14, -78}, windGate = {-26, 15, -46};
const WindSpot windRings[RACE_RINGS] = {{-44, 17, -28}, {-62, 21, -6}, {-60, 26, 20}, {-42, 24, 40}, {-18, 17, 46}, {4, 13, 34}, {14, 17, 10}, {6, 21, -14}, {-10, 17, -34}};
const WindSpot windGoals[WIND_GOALS] = {{-26, 15, -46}, {46, 12, -18}, {66, 28, 30}, {34, 19, 58}, {0, 20, 77.4f}, {0, 10, -92}, {-56, 18, 76},
                                         {28, 14, -52}, {43, 36, 64}, {75, 13, -15}, {-58, 15, -57}};
// From the loom, over the high bar, down under two rails, then the long
// climb to the bell. Catch the wind on the way back, or turn under it.
const WindSpot shuttle[SHUTTLES + 1] = {
    {28, 14, -52}, {51, 26, -33}, {54, 14, -3}, {32, 9, 18},
    {38, 25, 43}, {63, 36, 36}, {73, 30, 7}, {56, 15, -32}};
const WindSpot leePosts[2] = {{20, 19, 47}, {23, 14, -10}};
// Where, how high the top is, and how wide. The fifth has a door in it
const float cloudHeaps[CLOUD_HEAPS][4] = {{66, 26, 30, 11}, {-84, 18, -30, 12}, {-34, 9, 10, 10}, {28, 8, -52, 11}, {0, 32, 92, 15}, {-24, 22, 88, 11}, {25, 24, 88, 11}, {84, 12, -14, 10}, {-74, 14, 56, 12}, {-60, 8, -70, 11}, {62, 10, -66, 10}};
const Flyer flyers[WIND_FLYERS] = {
    {"Parcel", "Never late twice. Nice and steady, and leaves a trail of stamps.", 12, .034f, 8.5f, {2, 3, 3}},
    {"Nan Scorch", "Hold on, dear. Goes like a poker, and turns when she's ready.", 15, .029f, 9, {4, 2, 3}},
    {"Bluebell", "Hasn't been up in three hundred years. Floats. Rather likes it.", 11, .038f, 11, {2, 3, 5}},
    {"Rusty", "Very, very quick, until he sees a pear. Mind the leaves.", 16, .032f, 8, {5, 3, 2}},
    {"Fizz", "Turns on a button. Bubbles all the way round.", 13, .046f, 9, {3, 5, 3}},
    {"Sleet", "Straight up, like smoke. Counts everything on the way past.", 12.5f, .036f, 13, {3, 3, 5}},
    {"Cinder", "She's big enough now. She's been practicing on the hill.", 14, .042f, 10, {4, 4, 4}}};
