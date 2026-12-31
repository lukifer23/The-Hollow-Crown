// Linked only into the host controller recorder. A may use magic, approach
// a different object on the same step, or open the story by holding L.
// Inspect the actual dispatch, independently of the previous HUD target.
#include "pilot.h"
#include "memories.h"

#if !defined(__APPLE__)
void __real_interact(Game *t, int site);
bool __real_askForStory(Game *t, int site);
#endif

static void picked(Game *t, int site) {
    if (pickedByPlayer && t == &g && t->page == PLAY) {
        // An unanswered L+A falls through to the same site's usual action.
        assert(*pickedByPlayer == -1 || *pickedByPlayer == site);
        *pickedByPlayer = site;
    }
}

#if !defined(__APPLE__)
void __wrap_interact(Game *t, int site) {
    picked(t, site);
    __real_interact(t, site);
}
bool __wrap_askForStory(Game *t, int site) {
    picked(t, site);
    return __real_askForStory(t, site);
}
#else
__attribute__((constructor)) static void registerRecorder(void) {
    crownPicked = picked;
}
#endif
