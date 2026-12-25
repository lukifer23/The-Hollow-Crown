#pragma once
#include <stdbool.h>

// Four new friends. Stellum, a blue and gold macaw. Claude, a cat with a very
// flat face. Sasha, a dog about the size of a sofa. And Andarna, a small dragon
// with a large beard, who lives a long way off and knows things.
//
// Nobody in here is ever hungry, lonely or cross because you were away.
enum { STELLUM_PET, CLAUDE_PET, SASHA_PET, HOUSE_PETS, ANDARNA_PET = HOUSE_PETS, ALL_PETS };
enum {
    MET_PET = 1,       // One bit each
    TREATED = 1 << 4,  // One for each of the three at home. Cleared at sunrise.
    CUDDLED = 1 << 7,  // One each. For Andarna, it's having heard what she has to say today.
    BOND = 11,         // Three bits for each of the three at home
    ON_SHOULDER = 1 << 20,
    WALKIES = 1 << 21,
    LESSONS = 22,      // Two bits: how many of three
    SAW_BIG_ROOM = 1 << 24,
    PETS_BITS = (1 << 25) - 1
};
enum { BEST_OF_FRIENDS = 4, ALL_LESSONS = 3, STELLUM_PERCHES = 5, CLAUDE_SPOTS = 5, CRUMBS = 24 };
// The four of them come after Reed, Cinder and the quilt in the Friends pages,
// but you meet them before the quilt when you're going down.
enum { FIRST_LODGER = 3, FRIEND_PAGES = FIRST_LODGER + ALL_PETS };
enum { BIG_WIDE = 8, BIG_DEEP = 7, YARD_WIDE = 11, YARD_DEEP = 10 };
typedef struct {
    float x, y, z, yaw;
} PetSpot;
extern const PetSpot stellumPerches[STELLUM_PERCHES], claudeSpots[CLAUDE_SPOTS];
typedef struct {
    float x, z, w, d, h; // Zero for d means round
} Lump;
extern const Lump bigLumps[], yardLumps[];
extern const int bigLumpCount, yardLumpCount;
extern const struct SunnyRock {
    float x, z;
} sunnyRock;

// How Sasha gets along the ground, for whoever moves her and whoever draws her.
// Her paws reach this far each way in every step, and stay down this much of it.
typedef struct {
    float amble, run, reach, down;
} DogGait;
DogGait dogGait(float pace);
float dogPhase(float pace, float moved); // How much of a step that is, so that no paw ever slides

// What they're up to at the moment. None of it is saved.
enum { LEAP_TICKS = 26, FLIGHT_TICKS = 66 };
enum { SIT, TALKING, PREEN, DANCE, STRETCH, NIBBLING, UPSIDE_DOWN, BIRD_NAP, RUFFLE, BLUSHING, BOWING, BIRD_MOODS };
enum { LOAF, KNEAD, FLOP, WALKING_CAT, WASH, SIT_CAT, NAP, LONG_STRETCH, SNEEZE, SLOW_BLINK, HIGH_PAW, CAT_MOODS };
enum { LIE, STROLL, FETCHING, BRINGING, EATING_DOG, TUMMY, AT_HEEL, SIT_DOG, DOG_NAP, PLAY_BOW, SHAKE_DOG, GIVE_PAW, THUMP, GREETING, DOG_MOODS };
typedef struct {
    int area;      // Where all this was set up
    unsigned seed;
    int line;      // The last thing Stellum said
    struct {
        int perch, was, mood, left, flying; // Flying counts down
        int then;                           // What comes after the talking
    } bird;
    struct {
        float x, y, z, yaw, step;
        int spot, mood, left, brushed;
        bool down; // On his way to the rug
        int leap;  // In the air, counting down
        float fromX, fromY, fromZ;
    } cat;
    struct {
        float x, z, yaw, step, pace;
        int mood, left, happy;
        float ballX, ballZ, ballY, ballVX, ballVY, ballVZ;
        bool ball, carrying, moving;
    } dog;
    struct {
        int still, hops, wave, puff;
        bool air;
        float x, z;
    } sage;
    float trail[CRUMBS][2]; // Where you've been, for somebody who's coming too
    int crumb, chatter;
    float look; // Which side of them you're on while you're talking
} PetsNow;
