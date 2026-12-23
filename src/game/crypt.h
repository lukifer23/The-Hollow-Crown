#pragma once

// The low crypt, under the choir. Nobody has to come here, the main story never
// asks, and the lamp by the stairs is safe. Everything past the brass line in
// the floor will swing at a visitor and can be properly beaten.
enum {
    READ_WARNING = 1, // The sign comes first. The second try opens the door.
    ENTERED_CRYPT = 2,
    SAW_SENTINEL = 4,
    SAW_WISP = 8,
    SAW_UNDERTOW = 16,
    BEAT_SENTINEL = 32,
    BEAT_WISP = 64,
    READ_SHELF = 128, // What the people of Osier left to be kept dry
    READ_TIDES = 256, // What the water did when the bell was away
    DREW_BOLT = 512,  // The short way back to the lamp
    WEST_HOARD = 1024,
    EAST_HOARD = 2048,
    BEAT_UNDERTOW = 4096,
    TIDE_CLASP = 8192, // Guarding costs half as much stamina.
    CRYPT_BITS = (1 << 14) - 1
};
enum { CRYPT_LINE = -13 }; // Nothing hostile crosses it, or looks over it.
typedef struct {
    float x, z, wide, deep; // Half extents
} CryptWall;
extern const CryptWall cryptWalls[];
extern const int cryptWallCount;
extern const Point cryptPillars[], cryptLamps[];
extern const int cryptLampCount;
extern const int cryptPillarCount;
