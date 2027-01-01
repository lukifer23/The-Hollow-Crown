#pragma once

// The ink vertex stream packs a corner radius and a logical half-height.
enum { DFShapeUnit = 1024 };
enum { DFBootPrint, DFWetStep, DFGravel, DFGrassStep, DFPowder };

// RGB in the opaque scene holds the game's own paint. The last byte
// identifies the surface. Codes 249..255 already carry lit panes,
// foliage bend weights, snow and plain geometry respectively.
enum {
    DFKiteLight = 1, // unlit and non-casting, including the flight guide
    DFLoam = 205, DFStraw = 206,
    DFPolishedIce = 207, DFShale = 208, DFWindSnow = 209,
    DFBlownGlass = 210, // Small colored panes whose lead bars are already modeled
    DFFleece = 211, DFFlightFeather = 212, DFScute = 213,
    DFStainedGlass = 214, DFCaseVelvet = 215, DFParquet = 216, DFSlateFloor = 217, DFMarbleFloor = 218,
    DFVaultStone = 219, DFMetalwork = 220, DFCarving = 221,
    DFEarthSurface = 222, DFTapestry = 223, DFGlaze = 224, DFLeadedGlass = 225,
    DFWetRoad = 226,
    DFCloth = 227, DFHide = 228, DFHair = 229,
    DFSteel = 230, DFBrass = 231, DFJewel = 232,
    DFFloor = 233, DFRug = 234, DFStonePath = 235,
    DFLeaves = 236, DFLeavesSnow = 237,
    DFFir = 238, DFFirSnow = 239,
    DFPost = 240, DFBeam = 241, DFPlaster = 242, DFStone = 243,
    DFRoofX = 244, DFRoofXSnow = 245,
    DFRoofZ = 246, DFRoofZSnow = 247,
    DFWaterSurface = 248,
    DFWindow = 249,
    DFGrassRoot = 250,
    DFGrassTip = 253,
    DFSnowCap = 254
};

// Shared joinery dimensions in metres. The glass backing lies behind
// the projection plane, so only objects inside the room can cast.
#define DFWindowX 3.57f
#define DFWindowY 2.5895f
#define DFWindowZ 4.696f
#define DFPaneOffset .376f
#define DFPanePitch .759f
#define DFPaneHalfX .326f
#define DFPaneHalfY .3405f
