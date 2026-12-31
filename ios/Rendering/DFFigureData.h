#pragma once

// One immutable corner contains the joint's original bind point, the
// smoothed normal and the shared bend of its outgoing triangle edge.
// Each Metal instance handles a short run of faces with the same rig.
enum { DFFigureBones=32, DFFigureDyes=32, DFBlockSize=16, DFVerticesPerFace=12 };
enum { DFPerson, DFPortrait, DFPelt, DFWing, DFCarved };

#ifdef __METAL_VERSION__
struct DFFigurePoint {
    packed_short3 position;
    uchar joint, pigment;
    packed_char3 normal;
    uchar light;
    packed_char3 bend;
    uchar pad;
};
struct DFFigureBone { packed_float3 origin, x, y, z; };
struct DFFigurePose {
    DFFigureBone bones[DFFigureBones];
    uchar4 colors[DFFigureDyes];
    float detail;
    uint coverage, kind;
    float clearance;
};
struct DFFigureBlock { uint first; ushort rig; uchar count, shape; };
#else
#include <stdint.h>
typedef struct {
    int16_t position[3];
    uint8_t joint, pigment;
    int8_t normal[3];
    uint8_t light;
    int8_t bend[3];
    uint8_t pad;
} DFFigurePoint;
typedef struct {
    float bones[DFFigureBones][12];
    uint8_t colors[DFFigureDyes][4];
    float detail;
    uint32_t coverage, kind;
    float clearance;
} DFFigurePose;
typedef struct { uint32_t first; uint16_t rig; uint8_t count, shape; } DFFigureBlock;
#ifdef __cplusplus
extern "C" {
#endif
void dfFigureReset(void);
int dfMetalStoreFigure(const DFFigurePoint *points,unsigned count);
void dfMetalDrawFigures(const DFFigureBlock *blocks,unsigned count,const DFFigurePose *poses,
                        unsigned rigs,unsigned triangles,unsigned fading);
#ifdef __cplusplus
}
#endif
#endif
