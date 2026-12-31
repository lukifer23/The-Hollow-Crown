#pragma once
// Included by mixer.h after the bank's Soundscape and voice limits.
enum DFEmitter {
    DFMain, DFHearth, DFMill, DFBrook, DFChimes, DFSignal, DFTrees,
    DFPerch, DFSpring, DFVanes, DFPanCount
};
typedef struct { float x,z,weight; } DFSource;
typedef struct { DFSource at[DFPanCount]; } DFPositions;
typedef struct { float pan; int follow; } DFPan;
enum { DFBlock = 64, DFHistory = 256 };
typedef struct {
    DFPositions positions;
    DFPan voices[VOICES];
    float aim[DFPanCount], pan, tail;
    int emitter;
    // One dry side sum per effect sample, plus early reflections of
    // the continuous ambience. Music and menu commands stay centered.
    float side[DFBlock], history[DFHistory], water;
    unsigned head;
    int16_t *destination;
} DFStereo;

Soundscape dfListenAt(const Game *g,DFPositions *positions);
void dfLocate(DFStereo *s,const Game *g);
float dfAzimuth(const Game *g,float x,float z);
void dfStereoStart(DFStereo *s,int voice,float last);
void dfStereoStep(DFStereo *s,int i,int16_t middle,float room,float wash,float water,float gain);
