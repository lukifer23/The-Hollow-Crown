#pragma once
// Shared with the Metal uniform layout. Keep SIMD types out of the
// room builders, whose vector names include single-letter identifiers.
enum { DFPaneLimit=4 };
// Layout shared by the room rasterizer, the lamp shader and the replay audit.
enum { DFRoomLevels=8, DFRoomSliceCm=40, DFRoomEdge=256, DFBlockerEdge=96,
       DFRoomFieldLimit=DFRoomEdge*DFRoomEdge+DFBlockerEdge*DFBlockerEdge };

#if !defined(__METAL_VERSION__)
#ifdef __cplusplus
extern "C" {
#endif

// Metres in the room's own coordinates. (tx,tz) is the inward normal
// of the wall shared by the selected openings.
typedef struct {
    float x,z,base,radius,height,arch;
    unsigned color[3]; // Colored glass repeats a three-color pattern. Plain glass uses the first entry.
} DFArch;
// Relative floor height in the room coordinates. Low and high
// landings are horizontal and the plane between them has this grade.
typedef struct { float dx,dz,bias,top; } DFFloorGrade;
static inline float dfFloorHeight(DFFloorGrade g,float x,float z) {
    float y=x*g.dx+z*g.dz+g.bias;
    return y<0 ? 0 : y>g.top ? g.top : y;
}

typedef struct {
    int active, area, windows, lamps, textured;
    float tx,tz,roof,extent;
    float keyX,keyZ,temperature,haze,tide;
    unsigned air;
    DFFloorGrade grade;
    DFArch glass[DFPaneLimit];
} DFInterior;

typedef struct {
    unsigned texture, blockers;
    int bytes, blockerBytes;
    float scaleX,scaleZ,bias;
} DFRoomShade;

DFRoomShade dfBakeRoomShade(int area, int budget);
DFRoomShade dfActiveRoomShade(int area);
enum { DFCircular=-2, DFRectangular=-1, DFRoundHead=0, DFPointed=1 };
float dfHallHorizon(int area);
void dfWinterWall(int area,float x,float z,int nx,int nz,float span,float top,int bays,unsigned stone,unsigned doors);
void dfCasement(int area,float x,float y,float z,int nx,int nz,float radius,float height,unsigned color);
void dfInteriorBegin(int area);
void dfInteriorFixture(float x,float y,float z,float range,unsigned color,float power,float halo);
void dfDoorLight(float y,float z,unsigned color);
void dfInteriorWindow(float x,float y,float z,float nx,float nz,float radius,float height,int arch,unsigned color);
void dfChoirGlass(float x,float y,float z,float nx,float radius,float height,const unsigned colors[3]);
void dfInteriorEnd(void);
void dfInteriorSconce(float x,float y,float z,int side,unsigned glow);
void dfVaultPlinth(float x,float z);
void dfVaultSigil(int site,int index,int puzzle,int cleared,unsigned color,
                  float time,float ticks);
void dfCryptArch(float x,float z,float w,int index);
void dfCryptLamp(float x,float z,unsigned light);
void dfCryptPier(float x,float z,int seed);
void dfInteriorPier(float x,float z,float radius);
void dfInteriorJoint(float x,float z,float w,float d,unsigned stone);
const DFInterior *dfInteriorInfo(int area);
void dfInteriorLamps(const DFInterior *plan,float seconds,float sky);
#ifdef __cplusplus
}
#endif
#endif // !__METAL_VERSION__
