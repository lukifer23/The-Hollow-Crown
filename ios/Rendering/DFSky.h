#pragma once

// Shared by the game, the Metal pass and the shader. Value one is
// reserved for the daylight panorama and its reflections on the ground.
enum DFIslandSky {
    DFNoIslandSky=0, DFStarlessSky=2, DFSeaCeiling, DFUndersea, DFPlaytimeSky,
    DFPaperSky, DFCupboardSky, DFDuskSky, DFInvertedDusk, DFKiteSky
};
