#pragma once

// The ink vertex stream packs a corner radius and a logical half-height.
enum { DFShapeUnit = 1024 };

// RGB in the opaque scene holds the game's own paint. The last byte
// identifies the surface. Codes 249..255 already carry lit panes,
// foliage bend weights, snow and plain geometry respectively.
enum {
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
