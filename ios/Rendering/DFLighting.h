#pragma once
#include "DFInterior.h"

// Shared CPU/Metal layout. All axes are in the game's metre-based coordinates.
// The world attachment stores the original scene upside down until composition.
#if defined(__METAL_VERSION__)
typedef float4 DFLightVector;
#else
#include <simd/simd.h>
typedef simd_float4 DFLightVector;
#endif

enum { DFLightLimit = 6, DFEffectCapacity = 384, DFWeatherCapacity = 768, DFPrintCapacity = 48, DFShadowLevels = 2 };
typedef struct {
    DFLightVector x, y, z;  // orthographic light basis, snapped in the XY plane
    DFLightVector scale;    // map width, reciprocal width, radius, metres per texel
    DFLightVector motion;   // time and wind for shared motion, z depth range, w oblique projection cosine
} DFShadowView;
enum DFKind { DFSmoke, DFHalo, DFFire, DFEmber, DFImpact, DFRain, DFSnow, DFSplash, DFDust, DFGrain, DFClod, DFFlake, DFWindowDust, DFSteam };
typedef struct {
    DFLightVector center; // xyz centre in metres, w inverse squared range
    DFLightVector tint;   // rgb radiance, w camera depth
} DFLocalLight;
typedef struct {
    DFLightVector frame; // xy centre and zw scale in the final clip space
    DFLightVector tint;
    DFLightVector shape; // positive view depth, radius, animation phase, kind
    DFLightVector axis;  // oriented local axes
} DFParticle;

typedef struct {
    DFLightVector frame;   // projected screen bounds, like DFParticle
    DFLightVector point;   // ground position and strength
    DFLightVector slope;   // facing sine, cosine and ground gradient
    DFLightVector form;    // material, phase, left or right, radius
} DFImpression;

// An instanced plant occupies 48 bytes. Rotate, scale and bend around a
// world-space anchor. Both visible and shadow shaders read this stream.
typedef struct {
    DFLightVector root;  // xyz anchor, w height multiplier
    DFLightVector pose;  // scaled cosine/sine, horizontal pressure
    DFLightVector tint;  // RGB variation, w wind response or negative tree material
} DFGroundPlant;

typedef struct {
    DFLightVector eye;          // xyz camera, w animation seconds
    DFLightVector right;        // per unit of clip x, w depth numerator
    DFLightVector up;           // per unit of clip y, w depth offset
    DFLightVector forward;      // includes the off-center lens, w wind
    DFLightVector sun;          // toward the key, w direct shadow strength
    DFShadowView shadow[DFShadowLevels];
    DFLightVector ambience;     // daylight, cloud cover, wetness, outdoor
    DFLightVector sky;          // solar direction, w sky pass active
    DFLightVector weather;      // morning mist, fog, snowfall, settled snow
    DFLightVector detail;       // quality, inverse shadow size, AO scale, daylight warmth
    DFLightVector local;        // x light count, y fitting room, z shelter (2 for Friends), w outside daylight
    DFLightVector chamber;      // warmth, haze (zero outdoors), glazed arches, window intensity
    DFLightVector grade;        // floor slopes along x and z, offset, upper landing
    DFLightVector floorField;   // inverse floor spans, field strength, lamp bias
    DFLightVector air;          // room air tint, wet flagstones
    DFLightVector skyFill;      // RGB reflected daylight, w twilight warmth
    DFLightVector shaft;        // toward the wall, w window head height / radius
    DFLightVector glass[DFPaneLimit];     // daylight tint, w horizontal orientation of a stained panel
    DFLightVector dyes[DFPaneLimit][3];   // RGB per glass color in a Drowned Choir panel
    DFLightVector arch[DFPaneLimit];      // projected u, sill, radius, spring height (negative for pointed)
    DFLocalLight lights[DFLightLimit];
} DFLighting;
