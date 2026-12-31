#pragma once
#ifdef __cplusplus
extern "C" {
#endif

// Metres in the room's own coordinates. (tx,tz) is the inward normal
// of an arched window. Both arches in a pair lie in the same wall.
typedef struct {
    float x,z,base,radius,height,arch;
} DFArch;
typedef struct {
    int active, windows, lamps, textured;
    float tx,tz,roof,extent;
    float keyX,keyZ,temperature,haze;
    unsigned air,glassColor;
    DFArch glass[2];
} DFInterior;

typedef struct {
    unsigned texture;
    int bytes;
    float scaleX,scaleZ;
} DFRoomShade;

DFRoomShade dfBakeRoomShade(int area, int budget);
DFRoomShade dfActiveRoomShade(int area);
enum { DFRectangular=-1, DFRoundHead=0, DFPointed=1 };
void dfInteriorBegin(int area);
void dfInteriorFixture(float x,float y,float z,float range,unsigned color,float power,float halo);
void dfInteriorWindow(float x,float y,float z,float nx,float nz,float radius,float height,int arch,unsigned color);
void dfInteriorEnd(void);
void dfInteriorSconce(float x,float y,float z,int side,unsigned glow);
void dfVaultPlinth(float x,float z);
void dfVaultSigil(float x,float z,int index,int puzzle,int cleared,unsigned color,
                  float time,float ticks);
void dfInteriorPier(float x,float z,float radius);
void dfInteriorJoint(float x,float z,float w,float d,unsigned stone);
const DFInterior *dfInteriorInfo(int area);
const DFInterior *dfInteriorLight(int area,float seconds);
#ifdef __cplusplus
}
#endif
