#pragma once
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game.h"
#include <assert.h>

// Real fixed-step commands only. These helpers do not edit the player.
extern Game g;
void consistencyChecks(void);
void checkDirections(const Game *here);
void cmd(Cmd input);
void press(int button);
void fight(int a);
void mark(const char *name);
void wearReward(int id,const char *front,const char *back);
void markHeld(const char *name, Cmd c);
void go(float x, float z);
void use(int site);
void look(float x, float z, float pitch);
void returnWalk(bool continued);
void fromLastSun(bool after);
void osierChecks(void);
void fromLongRoad(bool after);
void regionalChecks(void);
void runVillage(void);
void viewSwitch(void);
void marketChecks(void);
void fishingChecks(void);
void landFish(void);
void marketWalk(void);
void throughTheWell(bool reverse);
void hushChecks(void);
void friendsChecks(void);
void movementChecks(void);
void outfitChecks(void);
void markChecks(void);
void combatChecks(void);
void fencingChecks(void);
void stringChecks(void);
void wildWalk(void);
void countWalk(void);
void riverWalk(void);
void snowWalk(void);
void sparWalk(void);
void earnFeathers(bool preview);
void lessonChecks(void);
void inscribeWalk(void);
void paradeWalk(void);
void foundryWalk(void);
void wakeCourier(void);
void kiteWalk(void);
void flightChecks(void);
void trailWalk(void);
void quiltWalk(void);
void weaveWalk(void);
void forestWalk(void);
void forestChecks(void);
void glideWalk(void);
void glideChecks(void);
void kestrelWalk(void);
void longWalk(void);
void enduranceWalk(void);
void recordLap(int index);
void pauseSteps(int n);
void stroll(float x,float z,unsigned held);
void inspectMark(int id,const char *frame);
void ridgeWalk(void);
void toSmith(void);
void climbEast(unsigned held);
void resumeTrip(void);
void crossingWalk(void);
void livingDay(void);
void itineraryChecks(void);
void secondChance(void);
void unmarkedWalk(void);
void rideWalk(void);
void learnPostRoad(void);
void roadsWalk(void);
void recitalWalk(void);
void recitalChecks(void);
void huntWalk(void);
void lampWalk(void);
bool startRecording(const char *filename);
void stopRecording(void);
