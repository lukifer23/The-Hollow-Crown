#include "DFEffects.h"
#include <algorithm>
#include <cmath>

using P = simd_float3;
static_assert(sizeof(DFParticle) == 64 && sizeof(DFLocalLight) == 32);
static_assert(DFLightLimit == 6);

namespace {
struct Source {
    P center;
    float size;
    P tint;
    float t;
    DFKind kind;
};
struct Light {
    P center;
    float radius;
    P tint;
};
template<class T, unsigned N>
struct Frame {
    unsigned count;
    T data[N];
    void append(T entry) {
        if (count < N)
            data[count++] = entry;
    }
};

Frame<Source,192> sources;
Frame<Light,192> lights;
DFEffectBatch batch;
struct Camera {
    P eye, ahead, x, y, forward;
    float scaleX, scaleY;
    int quality;
} camera;

P rgb(unsigned c) {
    return P{float((c>>16)&255),float((c>>8)&255),float(c&255)}*(1.f/255.f);
}
float unit(float x) { return std::clamp(x,0.f,1.f); }

// Keep world dimensions while the render scale and off-centre lens vary.
// Soft silhouettes are composited at drawable resolution against scene depth.
void sprite(P at, float r, P tint, float alpha, DFKind kind,
            float phase=0, float stretch=1, float angle=0) {
    if (batch.count == DFEffectCapacity || alpha < .003f || r <= 0) return;
    P view = at-camera.eye;
    float depth = simd_dot(view,camera.ahead);
    if (depth <= .23f || depth >= 46) return;
    P ray = view/depth - camera.forward;
    float x = simd_dot(ray,camera.x), y = simd_dot(ray,camera.y);
    float w = r*camera.scaleX/depth, h = r*camera.scaleY/depth;
    if (fabsf(x) > 1.f+w*stretch || fabsf(y) > 1.f+h*stretch) return;
    float c = cosf(angle), s = sinf(angle);
    alpha *= unit((46.f-depth)/13.f)*unit((depth-.23f)/(.4f+r));
    if (alpha < .003f) return;
    batch.sprites[batch.count++] = {
        {x,y,w,h}, simd_make_float4(tint,unit(alpha)), {depth,r,phase,float(kind)},
        {c,s,-s*stretch,c*stretch}};
}

void plume(const Source &src, const DFLighting &frame) {
    int n = 5+camera.quality*3;
    float seed = src.center.x*.74f + src.center.z*.23f;
    float wind = frame.forward.w;
    P color = src.tint * (P{.57f,.65f,.83f}+P{.46f,.40f,.26f}*frame.ambience.x);
    for (int i=0; i<n; ++i) {
        float a = src.t*.213f + float(i)/n;
        float age = a-floorf(a), phase = i*2.4f + seed;
        float r = (.32f+.96f*age)*src.size;
        float wobble = sinf(5.7f*age+phase);
        P position = src.center + src.size * P{
            (.67f+wind*1.82f)*age*age + .32f*age + .24f*age*wobble,
            4.52f*age + .05f*sinf(phase),
            age*(.17f+.25f*cosf(4*age+phase))};
        float opacity = unit(age*11.f)*powf(1.f-age,1.24f)*(3.36f/n);
        sprite(position,r,color*(.98f+.045f*wobble),opacity,DFSmoke,age+phase,1.21f,.36f*wobble);
    }
}

void flame(const Source &src, const DFLighting &frame) {
    float t = src.t, r = src.size;
    float wind = frame.forward.w * frame.ambience.w;
    float pulse = sinf(t*8.4f)*.07f + sinf(t*19.1f)*.048f;
    sprite(src.center,r*1.51f,src.tint,.39f+pulse,DFHalo);
    int jets = 3+2*camera.quality;
    for (int i=0; i<jets; ++i) {
        float a = float(i)/(jets-1)-.5f;
        float lean = .115f*sinf(7.19f*t+i*1.3f)+.22f*wind;
        float h = 1.f - .55f*fabsf(a) + .18f*sinf(10.1f*t+i*2.8f);
        P p = src.center + P{a+.21f*lean,.18f*h,.126f*sinf(i*3.88f)}*r;
        sprite(p,r*.25f*h,src.tint,.71f,DFFire,3.f*t+i*1.85f,2.18f,-lean);
    }
    int sparks = 4+4*camera.quality;
    for (int i=0; i<sparks; ++i) {
        float phase = i*2.617f;
        float a = t*(.65f+.19f*sinf(phase)) + float(i)/sparks;
        float u = a-floorf(a);
        P q = src.center + r*P{.43f*cosf(phase+u*1.75f)+.47f*u*u*wind,
                               .33f+u*(1.36f+.34f*cosf(phase)),
                               .33f*sinf(phase+u)};
        sprite(q,.026f*r, P{1,.84f,.33f},(1.f-u)*.97f,DFEmber,0,2.f,.47f*sinf(phase+u));
    }
}

void impact(const Source &src) {
    float t = unit(src.t), k = (1-t)*(1-t);
    sprite(src.center,src.size*(.68f+t),src.tint,.76f*k,DFHalo);
    int n = 5+camera.quality*4;
    for (int i=0; i<n; ++i) {
        float angle = i*2.39996f;
        float speed = .56f+.29f*cosf(i*1.76f);
        P velocity = P{sinf(angle)*speed,.72f+.6f*sinf(i*4.1f),cosf(angle)*speed} * src.size;
        P origin = src.center + velocity*(t+.04f) - P{0,.62f*t*t,0};
        velocity.y -= 1.24f*t;
        float axis = atan2f(-simd_dot(velocity,camera.x)*camera.scaleY,
                             simd_dot(velocity,camera.y)*camera.scaleX);
        sprite(origin,.027f*src.size*(1-.48f*t),simd_mix(src.tint,P{1,1,1},.42f*k),
               (1-t)*.98f,DFEmber,0,3.4f-1.6f*t,axis);
    }
}

// The small per-pixel list favors bright, nearby lights that reach the
// view. Fade far sources before they compete for a slot. Retain stable
// source order when lights have equal influence.
void gather(DFLighting &frame) {
    int slots = camera.quality*2, used = 0;
    frame.local = {};
    if (!slots) return;
    for (unsigned i=0; i<lights.count; ++i) {
        const Light &light = lights.data[i];
        P v = light.center - camera.eye;
        float z = simd_dot(camera.ahead,v), r = light.radius;
        if (z < -r || z > 36.f) continue;
        P projected = v - camera.forward*z;
        if (fabsf(simd_dot(projected,camera.x)) > z + r*(camera.scaleX+1) ||
            fabsf(simd_dot(projected,camera.y)) > z + r*(camera.scaleY+1)) continue;
        P color = light.tint * unit((36-z)*.125f);
        float score = simd_reduce_max(color)*r*r/(1.f+simd_length_squared(v));
        int at = used;
        while (at && score > frame.lights[at-1].tint.w) --at;
        if (at >= slots || score < .0001f) continue;
        used = std::min(used+1,slots);
        for (int k=used-1; k>at; --k) frame.lights[k] = frame.lights[k-1];
        frame.lights[at] = {simd_make_float4(light.center,1.f/(r*r)),simd_make_float4(color,score)};
    }
    for (int i=0; i<used; ++i)
        frame.lights[i].tint.w = simd_dot(camera.ahead,frame.lights[i].center.xyz-camera.eye);
    frame.local.x = float(used);
}
} // namespace

void dfFXClear(void) {
    sources.count = lights.count = batch.count = 0;
}
void dfFXLight(float x,float y,float z,float radius,unsigned color,float energy) {
    if (radius > 0 && energy > 0)
        lights.append({{x,y,z},radius,rgb(color)*energy});
}
void dfFXSmoke(float x,float y,float z,float size,float time,unsigned color) {
    sources.append({{x,y,z},size,rgb(color),time,DFSmoke});
}
void dfFXFlame(float x,float y,float z,float size,unsigned color,float time) {
    sources.append({{x,y,z},size,rgb(color),time,DFFire});
    dfFXLight(x,y+.14f,z,size*3.84f,color,.93f+.079f*sinf(8.4f*time)+.057f*sinf(19.1f*time));
}
void dfFXFlare(float x,float y,float z,float size,unsigned color,float opacity) {
    sources.append({{x,y,z},size,rgb(color),opacity,DFHalo});
}
void dfFXImpact(float x,float y,float z,float power,unsigned color,float life) {
    float age = 1.f-unit(life);
    sources.append({{x,y,z},power,rgb(color),age,DFImpact});
    dfFXLight(x,y,z,power*2.47f,color,1.34f*unit(life)*unit(life));
}
const DFEffectBatch &dfFXPrepare(DFLighting &frame) {
    P x = frame.right.xyz, y = frame.up.xyz;
    camera = {frame.eye.xyz,simd_normalize(simd_cross(x,y)),
              x/simd_length_squared(x),y/simd_length_squared(y),frame.forward.xyz,
              1.f/simd_length(x),1.f/simd_length(y),
              std::clamp(int(frame.detail.x),0,int(DFLightLimit/2))};
    gather(frame);
    batch.count = 0;
    for (unsigned i=0; i<sources.count; ++i) {
        const Source &e = sources.data[i];
        switch (e.kind) {
        case DFSmoke: plume(e,frame); break;
        case DFFire: flame(e,frame); break;
        case DFHalo: sprite(e.center,e.size,e.tint,e.t,DFHalo); break;
        case DFImpact: impact(e); break;
        case DFEmber: break;
        }
    }
    std::sort(batch.sprites,batch.sprites+batch.count,
              [](const DFParticle &a, const DFParticle &b) { return a.shape.x > b.shape.x; });
    return batch;
}
