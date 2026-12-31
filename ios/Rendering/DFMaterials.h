#pragma once

// RGB in the opaque scene holds the game's own paint. The last byte
// identifies the surface. Codes 249..255 already carry lit panes,
// foliage bend weights, snow and plain geometry respectively.
enum {
    DFWaterSurface = 248,
    DFWindow = 249,
    DFGrassRoot = 250,
    DFGrassTip = 253,
    DFSnowCap = 254
};
