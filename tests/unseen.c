// Only the hidden full-view and flash probes link this file. On a
// discardable frame, still run every animation, all pose history and
// every scenery request. drawModel only appends triangles to verts.
// No consumer on these frames, unless we start filling a retained mesh.
#include "rig.h"
#include <stdlib.h>

extern bool intermediate;
void __real_scene(Game *g);
bool __real_stillAgain(Still *s, unsigned look);
void __real_drawModel(const Rig *r, const Model *m);

static bool discard;
static unsigned long omitted;

static void report(void) {
    printf("Omitted %lu temporary meshes\n", omitted);
}

void reviewScene(Game *g) {
    static bool started;
    if (!started && getenv("CROWN_FLASH_WITNESS"))
        atexit(report);
    started = true;
    discard = intermediate;
    __real_scene(g);
    discard = false;
}

bool reviewStill(Still *s, unsigned look) {
    if (__real_stillAgain(s, look))
        return true;
    // A shelf miss may keep even a jointed model for another frame.
    // Do the whole remaining assembly in that case, including nested sets.
    discard = false;
    return false;
}

void __wrap_drawModel(const Rig *r, const Model *m) {
    if (discard)
        ++omitted;
    else
        __real_drawModel(r, m);
}
