#pragma once
#include "rig.h"

void dfWolvesAdvance(const Game *game);
bool dfCubAtHome(const Game *game,int cub);
bool dfDrawWolf(const Game *game,int cub);
bool dfDrawAshWolf(const Game *game,const Enemy *enemy);

#ifdef DF_MEASURE_JOURNEY
typedef struct { unsigned actors,triangles; } DFWolfFrame;
extern DFWolfFrame dfWolfFrame;
#endif

#ifdef DF_REPLAY_AUDIT
enum { DFWolfSlots=6+CRYPT_FOES-ASH_WOLVES };
typedef struct {
    V center,neck,nose,chin,tail,eyes[2],ears[2];
    V socket[4],hip[4],knee[4],hock[4],ankle[4],paw[4],toe[4];
    float lift[4],scale,yaw,phase,drive,trot,bound,leap,wind,lie,sit,awake,joy,blink;
    unsigned faces,crest;
    int attacks,pounce,windup,retreat;
} DFWolfTrace;
extern DFWolfTrace dfWolfTrace[DFWolfSlots];
#endif
