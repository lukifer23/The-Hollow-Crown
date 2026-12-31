#pragma once
#include "render.h"
#if defined(__APPLE__)
#include "glapple.h"
#else
#include <SDL_timer.h>
#endif

// Opt-in timings for a synthetic recording. The subgroups are part of
// assembly. Submission times include any driver wait, not GPU execution.
typedef struct {
    Uint64 assembly, sky, terrain, moving, ui;
    Uint64 walker, sites, wildlife, party;
    int walkerTris, siteTris, partyTris;
} SceneCosts;
extern bool timeScenes;
extern SceneCosts costs;

typedef struct { Uint64 start; int vertices; } SceneMark;
static inline SceneMark markScene(void) {
    return timeScenes ? (SceneMark){SDL_GetPerformanceCounter(), nv} : (SceneMark){0};
}
static inline void finishPart(SceneMark mark, Uint64 *ticks, int *tris) {
    if (timeScenes) {
        *ticks = SDL_GetPerformanceCounter() - mark.start;
        if (tris)
            *tris = (nv - mark.vertices) / 3;
    }
}
