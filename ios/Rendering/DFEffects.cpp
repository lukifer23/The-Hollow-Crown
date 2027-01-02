#include "DFEffects.h"
#include "DFMaterials.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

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
Frame<DFStepSource,DFPrintCapacity> steps;
DFEffectBatch batch;
unsigned capacity;
struct Shower {
    int area;
    bool fishing;
    DFRainFloor height;
} shower;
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
    if (batch.count >= capacity || alpha < .003f || r <= 0) return;
    P view = at-camera.eye;
    float depth = simd_dot(view,camera.ahead);
    if (depth <= .23f || depth >= 46) return;
    P ray = view/depth - camera.forward;
    float x = simd_dot(ray,camera.x), y = simd_dot(ray,camera.y);
    float w = r*camera.scaleX/depth, h = r*camera.scaleY/depth;
    float reach = std::max(stretch,1.f); // pool wisps are wider than they are tall
    if (fabsf(x) > 1.f+w*reach || fabsf(y) > 1.f+h*reach) return;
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

// Small pots give off a pair of curling threads. A spring spreads
// lower and wider. Follow the moving air only in an exterior.
void vapor(const Source &src, const DFLighting &frame) {
    float r=src.size;
    float spread=unit((r-.24f)*2.1f);
    // Three vents share the pool at Emberfall. Viewed from the steps
    // their axes nearly coincide. A thin layer should drift across the
    // water there without stacking up to a white pillar.
    float pool=unit((r-.5f)*5.f);
    float height=std::min(1.86f,.10f+3.97f*r)-.83f*pool;
    float wind=frame.forward.w*frame.ambience.w;
    int n=6+camera.quality*2;
    float seed=.62f*src.center.x+.13f*src.center.z;
    float time=src.t*(.49f-.18f*spread)+.22f*seed;
    P color=src.tint*(.76f+.24f*frame.ambience.x);
    for (int i=0;i<n;++i) {
        float t=time+float(i)/n;
        float age=t-floorf(t),side=i%2 ? -1.f : 1.f;
        float drift=seed+age*5.1f+time*2.4f+side;
        float curl=sinf(drift),bend=cosf(drift);
        float width=r*(.355f+.76f*age+.34f*spread+.71f*pool);
        P pos=src.center+P{
            r*(side*(.27f+spread*.45f)+.46f*age*curl+1.35f*wind*age*age),
            height*(age*.74f+age*age*.26f),
            r*(.13f*side+.28f*bend*age+pool*(.76f*side+.81f*curl))};
        // The ends of each cycle are transparent, even after a long
        // pause. Normalise density across all four graphics settings.
        float rise=unit(9*age),fall=1-age;
        float opacity=rise*rise*(3-2*rise)*fall*fall*(1+1.6f*age)*(4.03f-1.43f*spread-1.41f*pool)/n;
        sprite(pos,width,color,opacity,DFSteam,curl,1.92f-.7f*spread-.52f*pool,.24f*bend);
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

// The shower is a field of world-space columns. Each has a fixed
// impact point on terrain, water, a crossing or a roof. A camera pan
// never restarts a falling particle. A distinct period per column keeps
// the pattern from moving as a sheet.
uint32_t weatherSeed(int x, int z, int layer) {
    uint32_t a = uint32_t(x)*374761393u + uint32_t(z)*668265263u + uint32_t(layer+1)*0x94036ba9u;
    a = (a ^ (a>>13))*1274126177u;
    return a ^ (a>>16);
}
// Project a small screen rectangle at a mark's world position. Depth
// clips it around a blocking leg, the terrain and the edge of a bridge.
void impression(const DFStepSource &step,float phase,float radius) {
    P center = {step.x,step.y,step.z};
    P view = center-camera.eye;
    float z = simd_dot(view,camera.ahead);
    if (z<=.16f || z>=16.4f || step.strength<.01f) return;
    P q = view/z-camera.forward;
    float x=simd_dot(q,camera.x), y=simd_dot(q,camera.y);
    float pad = radius*1.29f/std::max(.18f,z-radius);
    float w=pad*camera.scaleX, h=pad*camera.scaleY;
    if (fabsf(x)>1+w || fabsf(y)>1+h) return;
    batch.impressions[batch.prints++] = {
        {x,y,w,h},simd_make_float4(center,step.strength),
        {sinf(step.yaw),cosf(step.yaw),step.gx,step.gz},
        {float(step.material),phase,(step.seed&1) ? 1.f : -1.f,radius}
    };
}

// Scatter only when the supporting foot changes or a jump lands. Compute
// each trajectory in metres and use the local grade for its landing.
void tread(const DFStepSource &step,const DFLighting &frame) {
    if (step.material==DFBootPrint) {
        impression(step,0,.247f);
        return;
    }
    float t=step.age, energy=step.strength;
    bool wet = step.material==DFWetStep, snow = step.material==DFPowder;
    bool grass = step.material==DFGrassStep;
    if (wet && t<.46f) {
        float f=t/.46f;
        impression(step,f,.103f+.348f*f);
    }
    if (t>=.43f) return;
    P back={-sinf(step.heading),0,-cosf(step.heading)};
    P start={step.x,step.y+.034f,step.z};
    float day=.63f+.37f*frame.ambience.x;
    P tint = wet ? P{.71f,.89f,1} : snow ? P{.95f,.986f,1} :
             grass ? P{.588f,.731f,.249f} : P{.843f,.617f,.377f};
    tint *= day;
    int n = (camera.quality>2 ? 13 : 8) + (grass ? -3 : snow ? 4 : 0);
    for (int i=0;i<n;i++) {
        uint32_t rand = weatherSeed(int(step.seed),i,9);
        float u=(rand&1023)/1023.f, side=((rand>>10)&1023)/1023.f, v=(rand>>20)/4095.f;
        float age = t-v*.058f;
        float speed = (.59f+u*1.19f+energy*.28f)*(grass?.77f:1.f);
        if (age<0 || 4.905f*age>=speed) continue;
        float high = age*(speed-4.905f*age);
        float yaw = side*6.2831853f;
        P d = (back*(.22f+.68f*v)+P{sinf(yaw),0,cosf(yaw)}*(.414f+.612f*u))*age;
        d.y = high+step.gx*d.x+step.gz*d.z;
        float scale = (.013f+.018f*v)*(snow?1.09f:grass?.688f:.86f);
        float alpha = (.274f+.621f*energy)*unit(high*31.f);
        sprite(start+d,scale,tint*(.82f+.25f*v),alpha,grass ? DFClod : snow ? DFFlake : DFGrain,
               age,grass?2.25f:wet?1.514f:1.f,yaw+age*(7.f+v*13.f));
    }
    if (grass || wet) return;
    for (int i=0;i<2;i++) {
        float age = t*(i ? 2.85f : 2.38f);
        if (age>=1.f) continue;
        float a = (step.seed&1 ? 1.f : -1.f)*(i ? 1.f : -1.f);
        P d = (back*(.14f+age*.18f) + P{back.z,0,-back.x}*(a*.094f))*age;
        d.y = .014f+age*.133f+step.gx*d.x+step.gz*d.z;
        float opacity = unit(age*7.f)*(1-age)*energy*(snow?.47f:.325f);
        sprite(start+d,.056f+age*.264f,tint,opacity,DFSmoke,age+a,1.22f,age*a);
    }
}

// Motes drift in room coordinates, never in the observer's screen or
// the moving pool of sunlight. Fade them against each actual aperture.
// The particle fragment checks the window depth for indoor occluders.
void motes(const DFLighting &frame) {
    if (frame.local.z<.5f || frame.sun.w<.01f) return;
    const float t = frame.eye.w;
    const auto slope = frame.sun.xy/frame.sun.z;
    const int count = camera.quality > 2 ? 960 : 552;
    for (int i=0; i<count; ++i) {
        uint32_t h = weatherSeed(i,7,17);
        float speed = (h>>24)/255.f;
        float z = 4.35f-7.75f*((h>>12)&4095)/4095.f;
        float dx = (h&4095)/4095.f*9.46f-4.73f;
        float phase = speed*43.68f;
        float down = t*(.0101f+.012f*speed)+float(i)*.618034f;
        float y = 3.77f*(1.f-(down-floorf(down)));
        float height = y+(DFWindowZ-z)*slope.y-DFWindowY;
        if (height>1.13f || height< -1.13f) continue;
        float drift = dx+(DFWindowZ-z)*slope.x;
        if (fabsf(fabsf(drift)-DFWindowX)>.9f) continue;
        float a = phase+t*(.411f+.435f*speed);
        float x = dx+.143f*sinf(a), hit = x+(DFWindowZ-z)*slope.x;
        float px = fabsf(fabsf(hit)-DFWindowX)-DFPaneOffset;
        float py = height-DFPanePitch*roundf(height/DFPanePitch);
        float rim = std::min(DFPaneHalfX-fabsf(px),DFPaneHalfY-fabsf(py));
        float fade = unit(rim*11.f)*unit(y*4.f)*unit((3.68f-y)*4.f);
        if (fade<=0) continue;
        float shine = .44f+.29f*sinf(phase*.82f+t*2.11f);
        sprite(P{x,y,z},.009f+.012f*speed,P{1.f,.914f,.664f},fade*frame.sun.w*shine,
               DFDust,hit>0 ? 1.f : 0.f);
    }
}

// Sample a fixed volume at each window. The grains keep their room
// positions as the sun turns. Projecting them back onto the glass
// rejects grains outside the shaft before they reach the GPU.
void hallMotes(const DFLighting &s, const DFInterior &hall) {
    if (camera.quality<2 || s.chamber.z<1 || s.chamber.w<=.19f) return;
    const DFShadowView &w=s.shadow[1];
    const P inward={hall.tx,0,hall.tz}, side={-hall.tz,0,hall.tx};
    const float t=s.eye.w;
    const float sun=unit((s.chamber.w-.19f)/.26f)*s.chamber.w;
    const unsigned perWindow=(camera.quality>2 ? 248u : 156u)/hall.windows;
    for (int k=0; k<hall.windows; ++k) {
        const unsigned limit=std::min(capacity,batch.count+perWindow);
        const DFArch &a=hall.glass[k];
        const float top=a.base+a.height+a.radius*std::max(0.f,a.arch);
        const float reach=std::min(7.8f,top*1.78f);
        // The afternoon shaft can shift by almost half a metre
        // across the wall for every metre of travel into the room.
        const P wall={a.x,0,a.z};
        const int n=camera.quality>2 ? 300 : 180;
        for (int i=0; i<n && batch.count<limit; ++i) {
            uint32_t h=weatherSeed(i,k+17*hall.area,23);
            float speed=(h>>24)*(1.f/255.f);
            float d=.15f+(reach-.15f)*float((h>>12)&4095)*(1.f/4095.f);
            float phase=float(h&4095)*(1.f/4096.f);
            float age=t*(.011f+.013f*speed)+i*.618034f;
            float y=top*(1.f-(age-floorf(age)));
            // Reject above the window before the trigonometry.
            if (y+.37f*d>top) continue;
            float drift=phase*6.2831853f+t*(.48f+.38f*speed);
            float u=(2*phase-1)*(a.radius+.49f*d)+.132f*sinf(drift);
            P p=wall+inward*d+side*u;
            p.y=y;
            float x=(simd_dot(p,w.x.xyz)+w.x.w)*w.scale.z-s.arch[k].x;
            float v=(simd_dot(p,w.y.xyz)+w.y.w)*w.scale.z-s.arch[k].y;
            if (fabsf(x)>=a.radius || v<0 || v>top-a.base) continue;
            float floor=dfFloorHeight(hall.grade,p.x,p.z);
            float fade=unit((y-floor)*3.f)*unit((top-y)*5.f)*unit((reach-d)*.93f);
            float shine=.48f+.27f*sinf(phase*12.74f+t*1.93f);
            sprite(p,.010f+.012f*speed,P{1,1,1},sun*fade*shine,DFWindowDust,float(k));
        }
    }
}

// A column's three impact coordinates are fixed by its integer address.
// Cache heights across camera motion. The 40 m window covers the largest
// storm diameter. Positions are checked in full even across area changes.
float impactHeight(int i, int j, int layer, float x, float z) {
    struct Column { int i,j,area; unsigned mask; float value[3]; };
    static Column floorCache[40][40];
    Column &slot = floorCache[(j%40+40)%40][(i%40+40)%40];
    if (slot.i!=i || slot.j!=j || slot.area!=shower.area)
        slot = {i,j,shower.area,0,{}};
    if (!(slot.mask & (1u<<layer))) {
        slot.value[layer] = shower.height(shower.area,x,z);
        slot.mask |= 1u<<layer;
    }
    return slot.value[layer];
}

void precipitation(const DFLighting &frame) {
    if (!shower.height || camera.quality < 2 || frame.ambience.w < .5f) return;
    const bool flakes = frame.weather.z > 0;
    const float density = unit(frame.weather.z+frame.ambience.z);
    const float time = frame.eye.w, gale = unit(frame.forward.w);
    const float reach = camera.quality==3 ? 19.f : 15.f;
    const int range = int(reach)+3, layers = flakes ? 2 : 3;
    const int cx = int(floorf(camera.eye.x)), cz = int(floorf(camera.eye.z));
    P right = simd_normalize(camera.x), up = simd_normalize(camera.y);
    const float daylight = .58f + .42f*frame.ambience.x;
    const float gain = (shower.fishing ? .57f : 1.f)*daylight;
    for (int j=cz-range; j<=cz+range; ++j) for (int i=cx-range; i<=cx+range; ++i) {
        float dx = i+.5f-camera.eye.x, dz = j+.5f-camera.eye.z;
        if (dx*dx+dz*dz > (reach+3)*(reach+3)) continue;
        for (int k=0; k<layers; ++k) {
            uint32_t seed = weatherSeed(i,j,k);
            float select = unit((density - (seed & 255)/264.f)*7.f+.09f);
            if (select <= .001f) continue;
            float x = i+((seed>>8)&255)*.00390625f, z = j+((seed>>16)&255)*.00390625f;
            float dist2 = (x-camera.eye.x)*(x-camera.eye.x)+(z-camera.eye.z)*(z-camera.eye.z);
            if (dist2 > reach*reach) continue;
            float distance = sqrtf(dist2);
            float fade = unit((reach-distance)*.25f)*unit((distance-.85f)*.81f)*select;
            if (fade <= .005f) continue;
            // Cull using a generous horizontal footprint before asking for
            // ground height. A slanted drop may enter the frame from either side.
            float side = (x-camera.eye.x)*right.x+(z-camera.eye.z)*right.z;
            if (fabsf(side)>distance*.94f+2.f) continue;
            float variation = ((seed>>24)&255)/255.f;
            float phase = ((seed>>9)^seed)*(1.f/4294967296.f);
            float age = time*((flakes ? .162f : 1.072f)*(.79f+.37f*variation)) + phase;
            age -= floorf(age);
            float floor = impactHeight(i,j,k,x,z);
            if (flakes) {
                float flutter = (time*1.73f+phase*18.f);
                float y = (1.f-age)*8.6f;
                P at = {x+.43f*sinf(flutter)+y*.24f*gale, floor+y, z+.27f*cosf(flutter*.63f)};
                float depth = simd_dot(at-camera.eye,camera.ahead);
                if (depth <= .28f) continue;
                float size = .016f+.018f*variation+.00148f*depth;
                float opacity = (.56f+.38f*variation)*fade*unit(y*4.f)*unit(age*6.f);
                sprite(at,size,P{.935f,.974f,1},opacity,DFSnow,variation,1,flutter*.52f);
            } else if (age < .896f) {
                float y = (1.f-age/.896f)*10.64f;
                P fall = {(.091f+.144f*gale),1,.042f*gale};
                P at = P{x,floor,z}+fall*y;
                float depth = simd_dot(at-camera.eye,camera.ahead);
                if (depth <= .36f) continue;
                float radius = .00153f+.00115f*depth;
                float length = (.102f+.057f*variation)*unit(y*5.f);
                float alpha = (.35f+.26f*variation)*gain*fade*unit(age*9.f);
                // Project the tail as well as the centre so the streak
                // turns with camera yaw and pitch during a full pan.
                P axis = fall - (at-camera.eye)*(simd_dot(fall,camera.ahead)/depth);
                float ax = simd_dot(axis,right), ay = simd_dot(axis,up);
                float stretch = length*sqrtf(ax*ax+ay*ay)/radius;
                sprite(at,radius,P{.801f,.92f,1},alpha,DFRain,variation,std::max(stretch,1.f),atan2f(-ax,ay));
            } else if (distance < 10.f && !shower.fishing) {
                float u = unit((age-.896f)/.104f);
                float alpha = .74f*gain*fade*(1-u)*unit(10.f-distance);
                P at = {x,floor+.037f,z};
                sprite(at,.068f+.024f*variation,P{.833f,.944f,1},alpha,DFSplash,u);
            }
        }
    }
}

// The small per-pixel list favors bright, nearby lights that reach the
// view. Fade far sources before they compete for a slot. Retain stable
// source order when lights have equal influence.
void gather(DFLighting &frame) {
    int slots = camera.quality*2, used = 0;
    frame.local.x = 0;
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
    sources.count = lights.count = steps.count = batch.count = batch.precipitation = 0;
    shower = {};
}
void dfFXFoot(DFStepSource step) { steps.append(step); }
void dfFXWeather(int area, int fishing, DFRainFloor floorHeight) {
    shower = {area,fishing != 0,floorHeight};
}
void dfFXLight(float x,float y,float z,float radius,unsigned color,float energy) {
    if (radius > 0 && energy > 0)
        lights.append({{x,y,z},radius,rgb(color)*energy});
}
void dfFXSteam(float x,float y,float z,float size,float time) {
    sources.append({{x,y,z},size,P{1.f,.964f,.914f},time,DFSteam});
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
#ifdef DF_REPLAY_AUDIT
static bool cold;
void dfFXColdFrame(void) { cold=true; }
#endif
const DFEffectBatch &dfFXPrepare(DFLighting &frame, const DFInterior *hall) {
    P x = frame.right.xyz, y = frame.up.xyz;
    camera = {frame.eye.xyz,simd_normalize(simd_cross(x,y)),
              x/simd_length_squared(x),y/simd_length_squared(y),frame.forward.xyz,
              1.f/simd_length(x),1.f/simd_length(y),
              std::clamp(int(frame.detail.x),0,int(DFLightLimit/2))};
    gather(frame);
    batch.count = 0;
    capacity = DFEffectCapacity;
    for (unsigned i=0; i<sources.count; ++i) {
        const Source &e = sources.data[i];
#ifdef DF_REPLAY_AUDIT
        if (cold && e.kind==DFSteam) continue;
#endif
        switch (e.kind) {
        case DFSmoke: plume(e,frame); break;
        case DFSteam: vapor(e,frame); break;
        case DFFire: flame(e,frame); break;
        case DFHalo: sprite(e.center,e.size,e.tint,e.t,DFHalo); break;
        case DFImpact: impact(e); break;
        case DFGrain: case DFClod: case DFFlake:
        case DFDust: case DFWindowDust: case DFEmber: case DFRain: case DFSnow: case DFSplash: break;
        }
    }
#ifdef DF_REPLAY_AUDIT
    cold=false;
#endif
    motes(frame);
    batch.prints = 0;
    unsigned before = batch.count;
    for (unsigned i=0; i<steps.count; ++i) tread(steps.data[i],frame);
    batch.scuffs = batch.count-before;
    before = batch.count;
    if (hall) hallMotes(frame,*hall);
    batch.windowDust = batch.count-before;
    unsigned start = batch.count;
    capacity = start+DFWeatherCapacity;
    precipitation(frame);
    batch.precipitation = batch.count-start;
    std::sort(batch.sprites,batch.sprites+batch.count,
              [](const DFParticle &a, const DFParticle &b) { return a.shape.x > b.shape.x; });
    return batch;
}
