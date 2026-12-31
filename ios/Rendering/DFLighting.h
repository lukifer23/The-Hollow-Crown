#pragma once

// Shared CPU/Metal layout. All axes are in the game's metre-based coordinates.
// The world attachment stores the original scene upside down until composition.
#if defined(__METAL_VERSION__)
typedef float4 DFLightVector;
#else
#include <simd/simd.h>
typedef simd_float4 DFLightVector;
#endif

typedef struct {
    DFLightVector eye;          // xyz camera, w animation seconds
    DFLightVector right;        // per unit of clip x, w depth numerator
    DFLightVector up;           // per unit of clip y, w depth offset
    DFLightVector forward;      // includes the off-center lens, w wind
    DFLightVector sun;          // toward the key, w direct shadow strength
    DFLightVector lightX;       // texel-stabilized orthographic light basis
    DFLightVector lightY;
    DFLightVector lightZ;
    DFLightVector ambience;     // daylight, cloud cover, wetness, outdoor
    DFLightVector detail;       // quality, inverse shadow size, AO scale, daylight warmth
} DFLighting;
