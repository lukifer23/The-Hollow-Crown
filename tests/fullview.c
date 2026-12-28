// Link into a desktop reference renderer only. Compare against the same
// route with all static FIELD pages drawn even behind the camera.
#include "visibility.h"
#include "render.h"

void reviewScene(Game *g);
bool reviewStill(Still *s, unsigned look);
void __wrap_scene(Game *g) {
    reviewScene(g);
}
bool __wrap_stillAgain(Still *s, unsigned look) {
    return reviewStill(s, look);
}
bool __wrap_inFrustum(const Frustum *f, const Bounds *b) {
    (void)f;
    return b->lo.x <= b->hi.x;
}
