// Link into a desktop reference renderer only. Compare against the same
// route with all static FIELD pages drawn even behind the camera.
#include "visibility.h"
bool __wrap_inFrustum(const Frustum *f, const Bounds *b) {
    (void)f;
    return b->lo.x <= b->hi.x;
}
