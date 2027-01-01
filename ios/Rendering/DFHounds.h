#pragma once
#include "DFPaws.h"

// The pack, road sentry and clockwork pup share the same four leg
// chains. Their chest, skull, jaw, ears and tail have different rigs
// in bind space. The pup uses WEye1 for the winding key.
enum {
    WHip,WWaist,WChest,WNeck,WSkull,WJaw,WEye0,WEye1,WBrow0,WBrow1,WEar0,WEar1,
    WTail0,WTail1,WTail2,WTail3,WUpper0,WUpper1,WUpper2,WUpper3,
    WLower0,WLower1,WLower2,WLower3,WCuff0,WCuff1,WCuff2,WCuff3,WPad0,WPad1,WPad2,WPad3
};

typedef struct {
    float lie,sit,look,awake,joy,wind,leap,hurt,retreat;
    float spring,fold,impact,key,shut,brace,near,offset;
} Mood;

typedef struct {
    const Game *g;
    int id;
    Joint root;
    Point grade;
    float t,size;
    bool cub,hunting;
    DFStride step;
    Mood m;
} AnimalPose;

enum { DFCanineParts=9, DFHoundSparks=60 };
typedef const Model *DFCaninePart[2];
extern const DFCaninePart dfCarved[DFCanineParts],dfClockDog[DFCanineParts];

Mood dfHoundMood(const Game *g,const Enemy *e,Mood previous,bool linked);
void dfHoundPaint(Rig *r,const Enemy *e,int slot);
void dfHoundEmbers(const Rig *r,const DFCaninePart *parts,bool close,float age,float ground,int slot);
void dfHoundSpine(Joint *p,const AnimalPose *a,bool clock);
void dfHoundHeadAndTail(Joint *p,const AnimalPose *a,bool clock);
