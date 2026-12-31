#include "rig.h"

// A pair of fans opens out from the front boot. The bright facets split
// into smaller feathers. All points fall to the same ground as the soles.
static V plumePoint(int area, V root, float a, float r, float h) {
    V p = {root.x + sinf(a) * r, 0, root.z + cosf(a) * r};
    p.y = surface(area, p.x, p.z) + h;
    return p;
}

void divePlume(int area, V root, float bearing, RenderAge age, bool crest) {
    RenderAge after = age - DIVE_LAND;
    if (after < 0 || after > 16)
        return;
    Color inner = crest ? 0xc2ffff : 0xffdf9c, tip = crest ? 0x4fbfe7 : 0xf77639;
    int count = crest ? 6 : 4;
#if defined(__APPLE__)
    dfFXImpact(root.x,root.y+.11f,root.z,crest ? .91f : .75f,tip,1-after/16.f);
#endif
    for (int i = -1; i <= 1; i += 2) {
        for (int j = 0; j < count; j++) {
            float t = clamp((after + .79f - .61f * j) / (12.f + .34f * j), 0, 1);
            if (t <= 0 || t >= 1)
                continue;
            float a = bearing + i * (.497f + j * .251f + .289f * t);
            float flare = sinf(PI * t);
            float r = .156f + (1.24f + .69f * sinf(2.09f * j + .62f)) * (t * (2 - t));
            float high = .043f + flare * (j % 2 ? .278f : .477f);
            float w = .104f * flare;
            V low = plumePoint(area, root, a, r - .447f * flare, .039f + .02f * j);
            V side = plumePoint(area, root, a + w, r, high * .72f);
            V far = plumePoint(area, root, a + .012f, r + .362f * flare, high);
            V fold = plumePoint(area, root, a - w, r, high * .38f);
            tri(low, side, far, inner);
            tri(low, fold, far, tip);
            if (!crest)
                continue;
            V mote = plumePoint(area, root, a - .053f, r + .533f * flare, high * 1.48f);
            taper(mote.x, mote.y, mote.z, .057f * flare, 0, .147f * flare, 4,
                  j % 2 ? 0xffdd7f : inner);
        }
    }
}
