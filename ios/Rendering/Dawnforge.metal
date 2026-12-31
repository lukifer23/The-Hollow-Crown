#include <metal_stdlib>
using namespace metal;
#include "DFLighting.h"
struct U {
    float4 fog, lightScale, gain, mx, my, mz, mt;
    float4 early, late, frost, sward, opening, cam, rot, survey, mode;
    float4 fb;
    float back;
    float pad0, pad1, pad2;
};
struct WIn { float3 pos [[attribute(0)]]; float4 color [[attribute(1)]]; };
struct WSIn { float3 pos [[attribute(0)]]; float4 color [[attribute(1)]]; float2 pattern [[attribute(2)]]; };
struct QIn { float4 pos [[attribute(0)]]; float4 color [[attribute(1)]]; };
struct WOut { float4 position [[position]]; float4 tint; };
struct EarthOut { float4 position [[position]]; float4 tint; float4 haze; float2 uv; };
struct SnowEarthOut { float4 position [[position]]; float4 tint; float4 haze; float2 uv; };
struct LOut { float4 position [[position]]; float4 tint; float2 cover; };
struct FOut { float4 position [[position]]; float2 printed; float3 light; float3 skin; float4 haze; };
struct QOut { float4 position [[position]]; float2 uv; float4 tint; };

// Meadow blades carry bend weights in three otherwise unused material
// codes. Everything else, including emissive and snow-capped surfaces,
// retains its original material. The same bend runs in the shadow pass.
static inline float3 dfBend(float3 pos, float a, float t, float wind) {
    if (a >= 249.5/255.0 && a < 253.5/255.0) {
        float weight = saturate((a*255.0 - 250.0)/3.0);
        float wave = sin(dot(pos.xz,float2(.67,.41)) - t*1.97);
        float flutter = sin(dot(pos.xz,float2(1.17,-.53)) - t*3.31);
        pos.xz += float2(.089,.035) * weight * (.4+wind) * (.27+wave+.33*flutter);
    }
    return pos;
}

static inline float4 dfPlace(float3 pos, constant U &u, thread float &v) {
    float4 p = u.mx * pos.x + u.my * pos.y + u.mz * pos.z + u.mt;
    if (u.fb.z > .5) p.y = -p.y;
    p.z = (p.z + p.w) * 0.5;
    float t = clamp(p.w * u.fog.w - 0.333333, 0.0, 1.0);
    v = t * t * (3.0 - 2.0 * t);
    return p;
}
static inline float3 dfLit(float4 color, constant U &u) {
    float3 c = color.rgb;
    return c + c * u.gain.rgb * step(0.979, color.a);
}
static inline float3 dfSettled(float4 color, constant U &u) {
    float3 lit = dfLit(color, u);
    float3 c = lit;
    float leaf = clamp((color.g - max(color.r, color.b) - 0.075) * u.early.a, 0.0, 1.0);
    float lf = clamp((color.r - color.b) * u.late.a, 0.0, 1.0);
    c = mix(c, mix(u.late.rgb, u.early.rgb, lf) * c.g, leaf);
    return mix(c, u.frost.rgb * (0.74 + 0.44 * lit.g),
               u.frost.a * step(color.a, 0.998) * step(0.994, color.a));
}

vertex WOut worldV(WIn in [[stage_in]], constant U &u [[buffer(1)]]) {
    WOut o; float v;
    o.position = dfPlace(dfBend(in.pos,in.color.a,u.fb.w,u.gain.w), u, v);
    o.tint = float4(mix(dfLit(in.color, u), u.fog.rgb, v), in.color.a);
    return o;
}
fragment float4 tintF(WOut in [[stage_in]], constant U &u [[buffer(0)]]) { return in.tint; }

vertex WOut worldSnowV(WIn in [[stage_in]], constant U &u [[buffer(1)]]) {
    WOut o; float v;
    o.position = dfPlace(dfBend(in.pos,in.color.a,u.fb.w,u.gain.w), u, v);
    float3 c = dfSettled(in.color, u);
    o.tint = float4(mix(c, u.fog.rgb, v), in.color.a);
    return o;
}

vertex LOut leavesV(WIn in [[stage_in]], constant U &u [[buffer(1)]]) {
    LOut o; float v;
    o.position = dfPlace(in.pos, u, v);
    float3 c = dfSettled(in.color, u);
    o.tint = float4(mix(c, u.fog.rgb, v), 1.0);
    float2 p = in.pos.xz - u.cam.xz;
    float d = dot(p, u.rot.xy);
    o.cover = float2((d - u.opening.x - 0.78 * clamp(in.pos.y - u.opening.z, 0.0, 2.6)) * u.opening.y,
                     dot(p, float2(u.rot.y, -u.rot.x)) - u.opening.w * d);
    return o;
}
static inline float pairP(float2 p) {
    float2 b = fmod(floor(p), 2.0);
    return abs(b.x - b.y) * 2.0 + b.y;
}
fragment float4 leavesF(LOut in [[stage_in]], constant U &u [[buffer(0)]]) {
    float2 f = float2(in.position.x, u.fb.y - in.position.y);
    float visible = in.cover.x + clamp((abs(in.cover.y) - 0.703) * 1.68, 0.0, 1.9);
    if (visible * 16.0 < pairP(f) * 4.0 + pairP(f * 0.5) + 0.5) discard_fragment();
    return in.tint;
}

vertex EarthOut earthV(WIn in [[stage_in]], constant U &u [[buffer(1)]]) {
    EarthOut o; float v;
    o.position = dfPlace(in.pos, u, v);
    o.uv = (in.pos.xz + float2(64.0, 40.0)) / 128.0;
    o.haze = float4(u.fog.rgb, v);
    o.tint = float4(dfLit(in.color, u), in.color.a);
    return o;
}
fragment float4 soilF(EarthOut in [[stage_in]], texture2d<float> tex [[texture(0)]],
                      sampler smp [[sampler(0)]], constant U &u [[buffer(0)]]) {
    float3 c = tex.sample(smp, in.uv).rgb * in.tint.rgb;
    return float4(mix(c, in.haze.rgb, in.haze.a), 1.0);
}
fragment float4 meadowF(EarthOut in [[stage_in]], texture2d<float> tex [[texture(0)]],
                        texture2d<float> detail [[texture(1)]], sampler smp [[sampler(0)]],
                        sampler smp1 [[sampler(1)]], constant U &u [[buffer(0)]]) {
    float3 c = tex.sample(smp, in.uv * u.survey.x + u.survey.yz).rgb * in.tint.rgb;
    float3 grit = detail.sample(smp1, in.uv * 16.0).rgb;
    return float4(mix(c * (0.39 + grit * 0.83), in.haze.rgb, in.haze.a), 1.0);
}

vertex SnowEarthOut snowEarthV(WIn in [[stage_in]], constant U &u [[buffer(1)]]) {
    SnowEarthOut o; float v;
    o.position = dfPlace(in.pos, u, v);
    o.uv = (in.pos.xz + float2(64.0, 40.0)) / 128.0;
    float a = 1.0 - (1.0 - u.frost.a) * (1.0 - v);
    o.haze = float4(mix(u.frost.rgb, u.fog.rgb, v / max(a, 0.001)), a);
    o.tint = float4(dfLit(in.color, u) * u.sward.rgb, in.color.a);
    return o;
}
fragment float4 soilSnowF(SnowEarthOut in [[stage_in]], texture2d<float> tex [[texture(0)]],
                          sampler smp [[sampler(0)]], constant U &u [[buffer(0)]]) {
    float3 c = tex.sample(smp, in.uv).rgb * in.tint.rgb;
    return float4(mix(c, in.haze.rgb, in.haze.a), 1.0);
}
fragment float4 meadowSnowF(SnowEarthOut in [[stage_in]], texture2d<float> tex [[texture(0)]],
                            texture2d<float> detail [[texture(1)]], sampler smp [[sampler(0)]],
                            sampler smp1 [[sampler(1)]], constant U &u [[buffer(0)]]) {
    float3 c = tex.sample(smp, in.uv * u.survey.x + u.survey.yz).rgb * in.tint.rgb;
    float3 grit = detail.sample(smp1, in.uv * 16.0).rgb;
    return float4(mix(c * (0.39 + grit * 0.83), in.haze.rgb, in.haze.a), 1.0);
}

vertex FOut facesV(WSIn in [[stage_in]], constant U &u [[buffer(1)]]) {
    FOut o; float v;
    o.position = dfPlace(in.pos, u, v);
    o.printed = in.pattern;
    o.skin = in.color.rgb;
    o.light = u.lightScale.rgb * in.color.a * 1.25;
    o.haze = float4(u.fog.rgb, v);
    return o;
}
fragment float4 facesF(FOut in [[stage_in]], texture2d<float> tex [[texture(0)]],
                       sampler smp [[sampler(0)]], constant U &u [[buffer(0)]]) {
    float4 t = tex.sample(smp, in.printed);
    float3 c = mix(in.skin, t.rgb, t.a) * in.light;
    return float4(mix(c, in.haze.rgb, in.haze.a), 1.0);
}

vertex QOut quadV(QIn in [[stage_in]], constant U &u [[buffer(1)]]) {
    QOut o;
    o.position = float4(in.pos.x / 320.0 - 1.0, 1.0 - in.pos.y / 240.0,
                        (u.back + 1.0) * 0.5, 1.0);
    // The world attachment is sampled bottom-up, including the painted sky.
    if (u.fb.z > 0.5) o.position.y = -o.position.y;
    o.uv = in.pos.zw;
    o.tint = in.color;
    return o;
}
fragment float4 quadF(QOut in [[stage_in]], texture2d<float> tex [[texture(0)]],
                      sampler smp [[sampler(0)]], constant U &u [[buffer(0)]]) {
    float4 t = tex.sample(smp, in.uv);
    float3 rgb = mix(t.rgb, float3(1.0), u.mode.x);
    float coverage = mix(t.a, t.r, u.mode.x);
    return in.tint * float4(rgb, max(coverage, u.mode.y));
}

constexpr sampler depthPoint(coord::normalized, filter::nearest, address::clamp_to_edge);
// Scene lighting runs once between the world and the sharp, unlit interface.
// Reconstruct the pixel's world position from the same lens used to project it.
static inline float3 viewRay(float2 uv, constant DFLighting &s) {
    float2 ndc = uv * 2.0 - 1.0;
    return s.forward.xyz + s.right.xyz * ndc.x + s.up.xyz * ndc.y;
}
static inline float cameraDepth(float z, constant DFLighting &s) {
    return s.right.w / max(s.up.w - z, 0.0001);
}
// The scene may be shaded at a different size from the interface.
// Differentiating a nearest-depth sample at the output pixel frequency
// makes every repeated texel a false crease. Use one real scene texel on
// either side and select the continuous slope at depth discontinuities.
static inline float3 surfaceNormal(float2 uv, float d, float3 ray, depth2d<float> depth,
                                   constant DFLighting &s) {
    float2 pixel = 1.f / float2(depth.get_width(),depth.get_height());
    float2 dx = float2(pixel.x,0), dy = float2(0,pixel.y);
    float l = d - cameraDepth(depth.sample(depthPoint,uv-dx,level(0)),s);
    float r = cameraDepth(depth.sample(depthPoint,uv+dx,level(0)),s) - d;
    float b = d - cameraDepth(depth.sample(depthPoint,uv-dy,level(0)),s);
    float a = cameraDepth(depth.sample(depthPoint,uv+dy,level(0)),s) - d;
    float3 vx = ray * (abs(l) < abs(r) ? l : r) + (2.0*d*pixel.x) * s.right.xyz;
    float3 vy = ray * (abs(b) < abs(a) ? b : a) + (2.0*d*pixel.y) * s.up.xyz;
    float3 normal = cross(vx,vy);
    return -normal * rsqrt(max(dot(normal,normal),1.e-15f));
}
static inline float3 lightPosition(float3 p, constant DFLighting &s) {
    float4 v = float4(p,1.0);
    return float3(dot(s.lightX,v),dot(s.lightY,v),dot(s.lightZ,v));
}
vertex float4 shadowV(WIn in [[stage_in]], constant DFLighting &s [[buffer(1)]]) {
    float3 p = dfBend(in.pos, in.color.a, s.eye.w, s.forward.w);
    return float4(lightPosition(p,s),1.0);
}

constexpr sampler shadowCompare(coord::normalized, filter::linear, address::clamp_to_edge,
                                compare_func::less_equal);
static inline float occluded(float3 p, float ndl, depth2d<float> lightMap, constant DFLighting &s) {
    float3 light = lightPosition(p,s);
    float fade = 1.0 - smoothstep(0.73,0.99,max(abs(light.x),abs(light.y)));
    if (fade <= 0.0 || light.z <= 0.0 || light.z >= 1.0) return 0;
    float2 uv = light.xy * float2(.5,-.5) + .5;
    float compare = light.z - mix(.00049,.00017,ndl);
    float2 a = float2(.79,.35) * s.detail.y;
    float2 b = float2(-a.y, a.x);
    float lit = lightMap.sample_compare(shadowCompare,uv+a,compare,level(0)) +
                lightMap.sample_compare(shadowCompare,uv-a,compare,level(0)) +
                lightMap.sample_compare(shadowCompare,uv+b,compare,level(0)) +
                lightMap.sample_compare(shadowCompare,uv-b,compare,level(0));
    return fade * (1.0 - lit * .25);
}

// Project a short horizon around the surface. Distant background behind a
// silhouette is outside the radius, so it cannot outline a foreground object.
static inline float contactShade(float2 uv, float3 view, float3 normal, float distance,
                                  depth2d<float> depth, constant DFLighting &s) {
    constexpr float2 offsets[] = {float2(.72,.23),float2(-.72,-.23),float2(-.28,.82),float2(.28,-.82),
                                  float2(.33,-.2),float2(-.33,.2),float2(.16,.31),float2(-.16,-.31)};
    float2 scale = .17 / (float2(length(s.right.xyz),length(s.up.xyz)) * max(distance,1.4));
    float amount = 0.0;
    int count = s.detail.x > 2 ? 8 : 4;
    for (int i=0; i<count; ++i) {
        float2 size = float2(depth.get_width(),depth.get_height());
        float2 q = (floor((uv + offsets[i] * scale) * size) + .5) / size;
        float d = cameraDepth(depth.sample(depthPoint,q,level(0)),s);
        float3 v = viewRay(q,s) * d - view;
        float len2 = dot(v,v) + .00001;
        float above = saturate((dot(v,normal) - .012) * rsqrt(len2) - .08);
        amount += above * saturate(1.0 - len2 * 2.6);
    }
    return amount * (s.detail.z / float(count));
}

static inline half luma(half3 col) {
    return dot(col,half3(.25h,.62h,.13h));
}
// Apply edge filtering only to the world. Sparse diagonals keep their
// contrast and small UI text never goes through the reconstruction filter.
static inline half3 edgeFilter(float2 uv, half3 center, texture2d<float> scene, sampler smp) {
    float2 t = 1.f/float2(scene.get_width(),scene.get_height());
    half3 l = half3(scene.sample(smp,uv-float2(t.x,0),level(0)).rgb);
    half3 r = half3(scene.sample(smp,uv+float2(t.x,0),level(0)).rgb);
    half3 b = half3(scene.sample(smp,uv-float2(0,t.y),level(0)).rgb);
    half3 a = half3(scene.sample(smp,uv+float2(0,t.y),level(0)).rgb);
    half2 gradient = half2(luma(r-l),luma(a-b));
    half hi = max(abs(gradient.x),abs(gradient.y));
    if (hi < .11h) {
        half3 detail = center - (l+r+a+b)*.25h;
        return center + clamp(detail * .32h,half3(-.023h),half3(.023h));
    }
    float2 tangent = normalize(float2(-gradient.y,gradient.x)) * t * .74;
    half3 smooth = half3(scene.sample(smp,uv-tangent,level(0)).rgb +
                         scene.sample(smp,uv+tangent,level(0)).rgb)*.5h;
    return mix(center,smooth,.61h);
}

fragment half4 compositeF(QOut in [[stage_in]], texture2d<float> scene [[texture(0)]],
                          depth2d<float> depth [[texture(1)]], depth2d<float> lightMap [[texture(2)]],
                          sampler smp [[sampler(0)]], constant DFLighting &s [[buffer(1)]]) {
    float2 uv = in.uv;
    half4 source = half4(scene.sample(smp,uv,level(0)));
    float2 size = float2(depth.get_width(),depth.get_height());
    float2 pixelCenter = (floor(uv * size)+.5) / size;
    float z = depth.sample(depthPoint,pixelCenter,level(0));
    float distance = cameraDepth(z,s);
    half3 color = edgeFilter(uv,source.rgb,scene,smp);
    // Clear depth means sky. Zero alpha marks emission and unlit artwork.
    if (z < .999995 && source.a > .03h && distance < 64.0) {
        float3 ray = viewRay(pixelCenter,s);
        float3 view = ray * distance;
        float3 n = surfaceNormal(pixelCenter,distance,ray,depth,s);
        float visibility = 1.0 - smoothstep(21.0,64.0,distance);
        float ndl = saturate(dot(n,s.sun.xyz));
        float3 p = view + s.eye.xyz;
        float blocked = s.sun.w > 0 ? occluded(p,ndl,lightMap,s) : 0;
        float direct = (1.0 - blocked) * ndl;
        float ambient = (s.detail.x >= 2 && distance < 24.0) ?
            contactShade(pixelCenter,view,n,distance,depth,s) * (1.0 - smoothstep(14.f,24.f,distance)) : 0;
        float outdoor = s.ambience.w, day = s.ambience.x, clear = 1.0 - s.ambience.y;
        float strength = mix(.13, (.13+.13*day)*(.38+.62*clear), outdoor);
        float3 keyColor = float3(1.065,1.0,.91) + s.detail.w * float3(.07,-.012,-.08);
        float sky = .5 + .5*n.y;
        float3 light = 1.0 + strength * (direct*keyColor - .37);
        light += (.035 * (sky-.48)) * float3(.70,.87,1.2);
        light -= blocked * s.sun.w * float3(.82,.63,.35);
        float3 graded = float3(color)*light*(1.0-ambient);
        // A wet, sky-facing surface reflects the key at a grazing angle.
        if (s.ambience.z > .01 && outdoor > .5) {
            float3 h = normalize(s.sun.xyz-normalize(view));
            float gloss = powr(saturate(dot(n,h)),38.f) * saturate(n.y);
            graded += (.12 * s.ambience.z * gloss * (1.0-blocked)) * float3(.84,.92,1.0);
        }
        color = mix(color,half3(graded),half(visibility)*source.a);
    }
    return half4(color,1.0h);
}
