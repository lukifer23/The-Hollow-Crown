#include "humanoid.h"

// Shared socket for the staff mesh, orbiting flecks and the world-space
// spell. Separate the moving figure from the frozen hit positions.
V glassPoint(const Joint *hand, const Pose *p) {
    float h =
        .987f + .028f * (1 - p->arms.charge) * sinf(3.6f * p->elapsed) + .083f * p->arms.charge;
    return transform(hand, (V){0, h, 0});
}
static V cross(V a, V b) {
    return (V){a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}
static float square(V a) {
    return a.x * a.x + a.y * a.y + a.z * a.z;
}
static V unit(V a) {
    return scaleV(a, 1.f / sqrtf(fmaxf(1.e-8f, square(a))));
}

// Braided silk, spun around the line of flight. Only two ribbons with
// ten sections each, regardless of distance. The gold center catches
// light at the start of each note. No screen tint or additive pass.
static void thread(V a, V b, RenderAge age, int link) {
    V delta = addV(b, scaleV(a, -1));
    float length = sqrtf(square(delta));
    if (length < .047f || age < 0 || age > 18)
        return;
    V axis = unit(delta);
    V right = cross(axis, addV(eye, scaleV(a, -1)));
    if (square(right) < .0001f)
        right = cross(axis, (V){0, 1, 0});
    if (square(right) < .0001f)
        right = (V){1, 0, 0};
    right = unit(right);
    V up = unit(cross(right, axis));
    float strength = clamp((18 - age) * .097f, 0, 1);
#if defined(__APPLE__)
    float pulse = clamp(1-age/12.f,0,1);
    if (pulse>0) {
        Color glint = link==1 ? 0x91eaff : 0xff94d7;
        dfFXFlare(b.x,b.y,b.z,.57f,glint,.83f*pulse);
        dfFXLight(b.x,b.y,b.z,1.38f,glint,.84f*pulse);
    }
#endif
    float width = (.057f + .004f * link) * strength * clamp(.244f * length, .43f, 1);
    V low[2] = {0}, high[2] = {0};
#if defined(__APPLE__)
    V prior = a;
#endif
    float step = clamp(.168f * length, .279f, .84f);
    float turnC = cosf(step), turnS = sinf(step);
    float roll = .332f * age + link * .759f;
    float c = cosf(roll), s = sinf(roll);
    for (int k = 0; k <= 10; ++k) {
        float u = .1f * k, curve = u * (1 - u) * 4;
        V pt = addV(a, scaleV(delta, u));
        pt.y += fminf(.359f, length * .087f) * curve;
        V braid = addV(scaleV(right, c), scaleV(up, s));
        V bias = scaleV(braid, curve * width * 2.68f);
        V edge = scaleV(right, width * (1.21f - .46f * curve));
        for (int z = 0; z < 2; z++) {
            V center = addV(pt, scaleV(bias, z ? 1 : -1));
            V lo = addV(center, scaleV(edge, -1)), hi = addV(center, edge);
            if (k) {
                Color silk = z ? (k == (int)age % 10 + 1 ? 0xffffad : 0xffb859)
                               : (k > age - 3 && k <= age + 2 ? 0xfffeee : 0x9b9cff);
                quad(low[z], high[z], hi, lo, silk);
            }
            low[z] = lo;
            high[z] = hi;
        }
        // A small four-pointed glint travels down the braid on each
        // downbeat, giving it a direction even when seen side on.
#if defined(__APPLE__)
        V knot = addV(pt,bias);
        if (age>0 && age<=9 && age>k-1 && age<=k) {
            float f = k-age;
            V flare = addV(scaleV(prior,f),scaleV(knot,1-f));
#else
        if (age > 0 && age <= 9 && age == k) {
            V flare = addV(pt, bias);
#endif
            V across = scaleV(right, width * 1.87f);
            V highPoint = scaleV(up, width * 2.82f);
            V ray = scaleV(axis, width * 2.14f);
            V mid = addV(flare, scaleV(right, .32f * width));
            V opp = addV(flare, scaleV(right, -.32f * width));
            quad(opp, addV(flare, highPoint), mid, addV(flare, scaleV(highPoint, -1)), 0xfffae1);
            quad(addV(flare, across), addV(flare, ray), addV(flare, scaleV(across, -1)),
                 addV(flare, scaleV(ray, -1)), 0xffea9d);
        }
#if defined(__APPLE__)
        prior = knot;
#endif
        float old = c;
        c = old * turnC - s * turnS;
        s = old * turnS + s * turnC;
    }
}
void lightThreads(V source, const StarPath *stars, RenderAge age) {
    if (!stars)
        return;
    for (int i = 0; i < stars->count; ++i) {
        RayEnd end = stars->end[i];
        V next = {end.x, end.y, end.z};
        thread(source, next, age - WEAVE_CAST - i * LINK_BEATS, i);
        source = next;
    }
}
