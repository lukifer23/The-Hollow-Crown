#pragma once
#include "humanoid.h"

// A separate rigid attachment on the post coat. The garment is drawn
// outside the hair pass and does not consume a strand joint there.
enum { DFMail=HUMAN_JOINTS };
_Static_assert((int)DFMail<MAX_JOINTS,"post coat joint limit");

void dfMountedTraveler(const Game *g,const Joint *saddle,const HartSpring *mount);
void dfSeatPose(Pose *p,const Game *g,HartSpring spring);
void dfSeatLeg(Joint *j,const Pose *p,int k,float drop);
void dfSeatWear(Joint *j,const Pose *p);
void dfSeatTack(const Rig *r,const Pose *p,int k,V grip,V stud);
