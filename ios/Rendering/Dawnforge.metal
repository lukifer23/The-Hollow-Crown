#include <metal_stdlib>
using namespace metal;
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

static inline float4 dfPlace(float3 pos, constant U &u, thread float &v) {
    float4 p = u.mx * pos.x + u.my * pos.y + u.mz * pos.z + u.mt;
    p.y = -p.y;
    p.z = (p.z + p.w) * 0.5;
    float t = clamp(p.w * u.fog.w - 0.333333, 0.0, 1.0);
    v = t * t * (3.0 - 2.0 * t);
    return p;
}
static inline float3 dfLit(float4 color, constant U &u) {
    float3 c = color.rgb;
    return c + c * u.gain.rgb * step(0.996, color.a);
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
    o.position = dfPlace(in.pos, u, v);
    o.tint = float4(mix(dfLit(in.color, u), u.fog.rgb, v), in.color.a);
    return o;
}
fragment float4 tintF(WOut in [[stage_in]], constant U &u [[buffer(0)]]) { return in.tint; }

vertex WOut worldSnowV(WIn in [[stage_in]], constant U &u [[buffer(1)]]) {
    WOut o; float v;
    o.position = dfPlace(in.pos, u, v);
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
    return in.tint * float4(rgb, max(t.a, u.mode.y));
}

struct PresentOut { float4 position [[position]]; float2 uv; };
vertex PresentOut presentV(uint vid [[vertex_id]]) {
    const float2 pos[4] = { float2(-1, 1), float2(1, 1), float2(-1, -1), float2(1, -1) };
    const float2 uv[4] = { float2(0, 0), float2(1, 0), float2(0, 1), float2(1, 1) };
    PresentOut o;
    o.position = float4(pos[vid], 0.0, 1.0);
    o.uv = uv[vid];
    return o;
}
fragment float4 presentF(PresentOut in [[stage_in]], texture2d<float> tex [[texture(0)]],
                         sampler smp [[sampler(0)]]) {
    return float4(tex.sample(smp, in.uv).rgb, 1.0);
}
