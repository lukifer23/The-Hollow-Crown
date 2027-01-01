#pragma once
#include "humanoid.h"

// How somebody stands about. Only drawing knows any of this: nothing here is
// saved, and nobody's day goes any differently because of it.
enum { AT_EASE, WAVING, ON_HIPS, HANDS_TOGETHER, HEAD_SCRATCH, FAR_LOOK, BIG_STRETCH, CHIN_REST, AT_LIPS, OFFER_HELP };
typedef struct Manners {
    float face;        // Where they've got to, turning round
    float pivot, foot; // Little steps on the way, and which foot is up
    float look, nod, sway;
    float weight, age; // Of what the hands are doing
    int habit, who, carry; // Carry is one plus the history index, or zero for scripted poses.
    bool talking, asleep;
#ifdef DF_IOS_PORT
    DFPivotPose turnSteps;
#endif
} Manners;
// goal is where they'd like to face. A turn of their own is used just as it is.
Manners mannersOf(const Game *g, int key, V at, float goal, bool turns, bool near);
#if defined(__APPLE__)
#if defined(DF_IOS_PORT)
bool dfTravelerDue(const Game *g);
bool dfResidentDue(const Game *g, int key, float x, float z);
void dfFinishManners(const Game *g);
#endif
void appleMannersSample(const Game *g);
void appleResetManners(void);
#endif
// For everybody with four legs, or wings. Key is anything that's only theirs.
float turnTo(const Game *g, int key, float goal);
float easeTo(const Game *g, int key, float goal, float rate);
// How far round to look for you, from where an animal is standing
float noticing(V at, float angle, float t);
extern V beholder;
Manners idleManners(const Game *g, V at, float face); // You, when you've stopped for a bit
bool speakingFrom(const Game *g, V at);
void withManners(Pose *p, const Manners *m);
// Nobody's hands or head can be in one place and then another. When something
// changes all at once, what they were doing runs on into what they do next.
void softenPose(Pose *p);
void softenHands(Joint *j, const Pose *p);
// Which hand is up saying hello, or -1. Nobody waves with a fist.
int helloHand(const Pose *p);
void helloPalm(Joint *j, int k, float swing);
void mannerHand(Joint *j, const Pose *p, int k);
