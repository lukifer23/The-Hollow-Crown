#pragma once

// One immutable corner contains the joint's original bind point, the
// smoothed normal and the shared bend of its outgoing triangle edge.
// Each Metal instance handles a short run of faces with the same rig.
enum { DFFigureBones=32, DFFigureDyes=32, DFBlockSize=16, DFVerticesPerFace=12 };
// The high count bit selects 64 authored triangles instead of 16 curved patches.
enum { DFLinearBlock=128, DFLinearFaces=DFBlockSize*DFVerticesPerFace/3 };
enum { DFPerson, DFPortrait, DFPelt, DFWing, DFCarved, DFHaircut };
// Keep the artist's two existing hair dyes in the interpolated palette.
enum { DFHairUndercoat=11, DFHairHighlight=12, DFHairShade=13 };
// The four root joints remain unchanged. Blend down each loose lock
// to a secondary joint in the unused tail of the human palette.
enum { DFHairRoot=14, DFHairEnd=24, DFHairJoints=4 };
// On the Knot, these ends share PLUME as their root. Other models
// (including animals) retain independent use of their entire palette.
enum { DFLockLeft=28, DFLockRight, DFRibbonLeft, DFRibbonRight };

#ifdef __METAL_VERSION__
struct DFFigurePoint {
    packed_short3 position;
    uchar joint, pigment;
    packed_char3 normal;
    uchar light; // low four bits shade, high four bits tip weight
    packed_char3 bend;
    uchar strand; // 0 for hard materials, 1..64 for shade, 65 base, 66..255 for highlight
};
struct DFFigureBone { packed_float3 origin, x, y, z; };
struct DFFigurePose {
    DFFigureBone bones[DFFigureBones];
    uchar4 colors[DFFigureDyes];
    float detail;
    ushort coverage, shadowCoverage;
    float curvature, clearance;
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
    uint8_t strand;
} DFFigurePoint;
typedef struct {
    float bones[DFFigureBones][12];
    uint8_t colors[DFFigureDyes][4];
    float detail;
    uint16_t coverage, shadowCoverage;
    float curvature, clearance;
} DFFigurePose;
typedef struct { uint32_t first; uint16_t rig; uint8_t count, shape; } DFFigureBlock;
#ifdef __cplusplus
extern "C" {
#endif
void dfFigureReset(void);
int dfMetalStoreFigure(const DFFigurePoint *points,unsigned count);
#ifdef DF_REPLAY_AUDIT
const DFFigurePoint *dfStoredFigure(unsigned first,unsigned count);
#endif
void dfMetalDrawFigures(const DFFigureBlock *blocks,unsigned count,const DFFigurePose *poses,
                        unsigned rigs,unsigned triangles,unsigned fading);
#ifdef __cplusplus
}
#endif
#endif
