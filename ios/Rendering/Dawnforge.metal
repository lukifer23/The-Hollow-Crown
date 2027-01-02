#include <metal_stdlib>
using namespace metal;
#include "DFLighting.h"
#include "DFSky.h"
#include "DFMaterials.h"
#include "DFFigureData.h"
struct U {
    float4 fog, lightScale, gain, mx, my, mz, mt;
    float4 early, late, frost, sward, opening, cam, rot, survey, mode;
    float4 fb;
    float back;
    float highAir, pad1, pad2;
};
struct WIn { float3 pos [[attribute(0)]]; float4 color [[attribute(1)]]; };
struct WSIn { float3 pos [[attribute(0)]]; float4 color [[attribute(1)]]; float2 pattern [[attribute(2)]]; };
struct QIn { float4 pos [[attribute(0)]]; float4 color [[attribute(1)]]; };
struct WOut { float4 position [[position]]; float4 tint; float4 coord; };
struct EarthOut { float4 position [[position]]; float4 tint; float4 haze; float3 uv; half2 face; };
struct EarthFrag {
    float4 position [[position]];
    float4 tint, haze;
    interpolant<float3,interpolation::perspective> uv;
    half2 face;
};
struct Footprint {
    float2 uv, x, y;
    float height, hx, hy;
};
// Measure both axes within this pixel. At the edge of a foreshortened
// triangle a neighbouring lane can be outside the visible face. Using
// symmetric quarter-pixel offsets keeps the mip and anisotropy choices
// local, including where the horizon runs behind fences and branches.
template<class T>
static inline T spanAcross(interpolant<T,interpolation::perspective> value,float2 offset) {
    return 2.*(value.interpolate_at_offset(offset)-value.interpolate_at_offset(-offset));
}
static inline Footprint footprint(EarthFrag in) {
    float3 uv = in.uv.interpolate_at_center();
    float3 x = spanAcross(in.uv,float2(.25,0)), y = spanAcross(in.uv,float2(0,.25));
    return {uv.xy,x.xy,y.xy,uv.z,x.z,y.z};
}
using Pattern = interpolant<float4,interpolation::perspective>;
struct CraftFrag { float4 position [[position]]; float4 tint; Pattern coord; };
struct LeafFrag { float4 position [[position]]; float4 tint; float2 cover; float3 sight; Pattern coord; };
static inline float2 grainDirection(float2 p) {
    return float2(p.x*.8+p.y*.6,p.y*.8-p.x*.6)*1.73;
}
struct LOut { float4 position [[position]]; float4 tint; float2 cover; float3 sight; float4 coord; };
struct FOut { float4 position [[position]]; float2 printed; float3 light; float3 skin; float4 haze; };
struct QOut {
    float4 position [[position]];
    float2 uv;
    float4 tint;
    float3 box [[flat]];
};

// Meadow blades carry bend weights in three otherwise unused material
// codes. Everything else, including emissive and snow-capped surfaces,
// retains its original material. The same bend runs in the shadow pass.
static inline float3 dfBend(float3 pos, float a, float t, float wind) {
    float tag = a*255.0;
    if (tag >= DFGrassRoot-.5 && tag < DFGrassTip+.5) {
        float weight = saturate((tag - float(DFGrassRoot))/3.0);
        float wave = sin(dot(pos.xz,float2(.67,.41)) - t*1.97);
        float flutter = sin(dot(pos.xz,float2(1.17,-.53)) - t*3.31);
        pos.xz += float2(.089,.035) * weight * (.4+wind) * (.27+wave+.33*flutter);
    } else if (tag >= DFLeaves-.5 && tag < DFFirSnow+.5) {
        float sway = sin(t*1.61 - dot(pos.xz,float2(.36,.24)) + pos.y*.27);
        float gust = sin(t*3.16 + dot(pos.xz,float2(.56,-.38)) - pos.y*.71);
        float flex = (tag < DFFir-.5 ? .068 : .043) * (.31 + wind);
        pos.xz += flex * float2(sway + gust*.27, .41*sway-.21*gust);
        pos.y += flex * .17*gust;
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
static inline float3 ridgeAir(float elevation, float fog, constant U &u) {
    // High shoulders sit above the layer of mist that blankets the plain.
    float air = u.highAir*smoothstep(9.,71.,elevation)*fog;
    return u.fog.rgb*(1.-air*float3(.226,.145,.059));
}
static inline float3 dfLit(float4 color, constant U &u) {
    float3 c = color.rgb;
    float tag = color.a*255.0;
    // Glazed surfaces share the sun and weather with scales and skin.
    // The wick, stained glass and the velvet case keep their own light.
    float lit = ((tag >= DFCloth-.5 && abs(tag-float(DFWindow)) > .5) ||
                 (tag >= DFParquet-.5 && tag <= DFCarving+.5) ||
                 (tag >= DFLoam-.5 && tag <= DFWindSnow+.5) ||
                 (tag >= DFFleece-.5 && tag <= DFScute+.5) ||
                 abs(tag-float(DFGlaze)) < .5) ? 1.0 : 0.0;
    return c + c * u.gain.rgb * lit;
}
static inline float3 dfSettled(float4 color, constant U &u) {
    float3 lit = dfLit(color, u);
    float3 c = lit;
    float leaf = clamp((color.g - max(color.r, color.b) - 0.075) * u.early.a, 0.0, 1.0);
    float lf = clamp((color.r - color.b) * u.late.a, 0.0, 1.0);
    c = mix(c, mix(u.late.rgb, u.early.rgb, lf) * c.g, leaf);
    int tag = int(color.a*255.0+.5);
    bool snow = tag == DFSnowCap || tag == DFLeavesSnow || tag == DFFirSnow ||
                tag == DFRoofXSnow || tag == DFRoofZSnow;
    return mix(c, u.frost.rgb * (0.74 + 0.44 * lit.g), snow ? u.frost.a : 0.0);
}

// Project the drawings in metres on the unbent mesh. Long fibres follow
// beams and posts, slate courses follow the ridge, and branch tips carry
// the drawing with them as they move. Keep the distant painted silhouette.
static inline float4 craftUV(float3 p, float a, float depth, constant U &u) {
    int tag = int(a*255.0+.5);
    if ((tag == DFStainedGlass || tag == DFBlownGlass) && u.mode.w>0)
        return float4((p.x+p.z)*1.53,p.y*1.14,0,1.-smoothstep(13.,40.,depth));
    if (tag == DFTapestry && u.mode.w > 0) return float4(p.x+p.z,-p.y,0,1);
    if (tag >= DFParquet && tag <= DFCarving && u.mode.w>0) {
        float reach = u.mode.w>=3 ? 42 : u.mode.w>=2 ? 28 : 16;
        float density = 1.-smoothstep(.33*reach,reach,depth);
        if (tag == DFParquet) return float4(p.xz*float2(.72,.34),0,density);
        if (tag == DFSlateFloor || tag == DFMarbleFloor)
            return float4(p.xz*float2(.331,.303),0,density);
        if (tag == DFVaultStone)
            return float4((p.x+p.z)*.186,-p.y*.243,0,density);
        return float4((p.x+p.z)*.71,(p.z-p.x-p.y)*.45,0,density);
    }
    if (tag < DFFloor || tag > DFRoofZSnow || u.mode.w <= 0) return 0;
    float2 q = float2(p.x+p.z,-p.y);
    float reach = u.mode.w >= 3 ? 39 : u.mode.w >= 2 ? 29 : 17;
    float density = 1.0-smoothstep(.28*reach,reach,depth);
    if (tag == DFFloor) q = p.zx * float2(.58,.32);
    else if (tag == DFRug) q = p.xz;
    else if (tag == DFStonePath) q = p.xz*.39;
    else if (tag <= DFFirSnow) {
        // The canopy folds in every direction. Carry all three rest
        // coordinates to avoid smearing a design across a steep fold.
        float3 scale = tag >= DFFir ? float3(.57,.32,.57) : float3(.411);
        if (u.mode.w >= 2)
            density = 1.0-smoothstep(22.f,u.mode.w >= 3 ? 92.f : 72.f,depth);
        if (tag == DFLeavesSnow || tag == DFFirSnow)
            density *= 1.0-u.frost.a*.76;
        return float4(p*scale,density);
    } else if (tag == DFPost) q *= float2(.73,.39);
    else if (tag == DFBeam) q = q.yx*float2(.73,.39);
    else if (tag == DFPlaster) q *= .36;
    else if (tag == DFStone) q *= float2(.194,.228);
    else q = float2(tag <= DFRoofXSnow ? p.x : p.z,-p.y) * float2(.25,.397);
    bool snow = tag == DFRoofXSnow || tag == DFRoofZSnow;
    return float4(q,0,density*(snow ? 1.0-u.frost.a*.76 : 1.0));
}

static inline float4 craftColor(float4 tint, Pattern pattern, texture2d<half> craft, sampler tile) {
    float4 coord = pattern.interpolate_at_center();
    if (coord.w <= 0.0) return tint;
    float3 dx = spanAcross(pattern,float2(.25,0)).xyz;
    float3 dy = spanAcross(pattern,float2(0,.25)).xyz;
    int tag = int(tint.a*255.0+.5);
    half3 ink;
    if (tag >= DFLeaves && tag <= DFFirSnow) {
        float3 n = cross(dx,dy);
        float3 weight = n*n;
        weight *= weight;
        weight /= max(1.e-32f, dot(weight,float3(1)));
        float2 flip = float2(1,-1);
        half4 side = craft.sample(tile,coord.zy*flip,gradient2d(dx.zy*flip,dy.zy*flip));
        half4 top = craft.sample(tile,coord.xz,gradient2d(dx.xz,dy.xz));
        half4 front = craft.sample(tile,coord.xy*flip,gradient2d(dx.xy*flip,dy.xy*flip));
        half4 value = side*half(weight.x)+top*half(weight.y)+front*half(weight.z)-half(128.0/255.0);
        ink = (value.a-.012h)*half3(1.37h,1.19h,.72h) + value.g*.17h;
    } else {
        half4 value = craft.sample(tile,coord.xy,gradient2d(dx.xy,dy.xy)) - half(128.0/255.0);
        if (tag==DFStainedGlass) {
            // Rippled pieces of glass held by narrow strips of lead.
            // Integrate across the pixel footprint as a pane turns away.
            float2 lines=coord.x+float2(1,-1)*coord.y;
            float2 gap=abs(fract(lines+.5)-.5);
            float2 fw=max(float2(.002),.5*(abs(dx.x+float2(1,-1)*dx.y)+abs(dy.x+float2(1,-1)*dy.y)));
            float2 border=(1.-smoothstep(.026-fw,.026+fw,gap))*(1.-smoothstep(.16,.49,fw));
            float seam=max(border.x,border.y);
            float2 chip=floor(lines);
            float tone=fract(dot(chip,float2(.371,.164)))-.5;
            float2 sheen=1.-smoothstep(.022+fw,.061+fw,gap);
            ink=half3(1.28h*value.g+value.r*.38h)+half(tone)*half3(.15h,.05h,-.08h);
            ink+=half(.126*max(sheen.x,sheen.y)-.76*seam);
        } else if (tag==DFBlownGlass) {
            // Ripple the tint only. The joiner supplies the actual spokes.
            ink=half3(value.g*1.16h+value.r*.32h);
        } else if (tag == DFRug || tag==DFTapestry) {
            float2 threads = coord.xy*float2(29,36);
            float2 pitch = (abs(dx.xy)+abs(dy.xy))*float2(29,36);
            float2 wave = sin(6.283185f*threads)*(1-smoothstep(.18f,.48f,pitch));
            ink = half3(.055h*half(wave.x+wave.y)+value.g*.95h);
        } else if (tag==DFSlateFloor)
            ink=value.g*half3(1.63h,1.68h,1.6h)+value.b*.21h;
        else if (tag==DFMarbleFloor)
            ink=value.g*half3(1.07h,1.19h,1.26h)+value.r*.36h;
        else if (tag==DFVaultStone)
            ink=value.b*half3(1.14h,1.18h,1.07h)+value.g*.62h;
        else if (tag==DFMetalwork)
            ink=value.g*half3(1.04h,.86h,.59h)+value.r*.24h;
        else if (tag==DFCarving)
            ink=value.g*half3(.86h,.86h,.76h)+value.r*.38h;
        else if (tag==DFParquet || tag == DFFloor || tag == DFPost || tag == DFBeam)
            ink = value.r*half3(1.28h,1.09h,.86h);
        else if (tag == DFPlaster)
            ink = value.g*half3(.79h,.92h,1.04h);
        else if (tag == DFStonePath)
            ink = value.g*half3(1.4h,1.28h,1.18h)+value.b*.16h;
        else
            ink = half3((value.b-.009h) * (tag >= DFRoofX ? .74h : 1.06h) + value.g*.26h);
    }
    return float4(tint.rgb*(1.0+float3(ink)*coord.w),tint.a);
}

vertex WOut worldV(WIn in [[stage_in]], constant U &u [[buffer(1)]]) {
    WOut o; float v;
    o.position = dfPlace(dfBend(in.pos,in.color.a,u.fb.w,u.gain.w), u, v);
    o.coord = craftUV(in.pos,in.color.a,o.position.w,u);
    float3 tint = dfLit(in.color,u);
    // Glass normally receives light in the room composite. Low keeps
    // the same sky color in the vertex pass, with the bars left opaque.
    int tag = int(in.color.a*255.+.5);
    if (u.mode.x>.5 && (tag==DFBlownGlass || tag==DFStainedGlass))
        tint*=1.+u.gain.rgb;
    o.tint = float4(mix(tint, ridgeAir(in.pos.y,v,u), v), in.color.a);
    return o;
}
fragment float4 tintF(CraftFrag in [[stage_in]],texture2d<half> craft [[texture(3)]],
                      sampler tile [[sampler(3)]]) {
    return craftColor(in.tint,in.coord,craft,tile);
}

// Displacement and shadowing use the posed positions. Yarn coordinates
// come from the original pattern and follow each hinge and fold.
vertex WOut garmentV(WIn in [[stage_in]], constant U &u [[buffer(1)]],
                     const device short2 *pattern [[buffer(2)]], uint i [[vertex_id]]) {
    WOut o;
    float fog;
    o.position = dfPlace(in.pos,u,fog);
    o.tint = float4(mix(dfLit(in.color,u),u.fog.rgb,fog),in.color.a);
    float2 bind = float2(pattern[i])*(1.0/8192.0);
    o.coord = float4(bind/.32,1-fog,0);
    return o;
}
fragment half4 garmentF(CraftFrag in [[stage_in]], texture2d<half> threadMap [[texture(3)]],
                        sampler tile [[sampler(3)]]) {
    float4 coord = in.coord.interpolate_at_center();
    float2 dx = spanAcross(in.coord,float2(.25,0)).xy;
    float2 dy = spanAcross(in.coord,float2(0,.25)).xy;
    half4 fiber = threadMap.sample(tile,coord.xy,gradient2d(dx,dy))-.5h;
    int tag = int(in.tint.a*255+.5);
    half ink = tag==DFCloth ? .53h*fiber.r : tag==DFHide ? .62h*fiber.g :
               tag==DFFleece ? .29h*fiber.b+.23h*fiber.g :
               tag==DFScute ? .48h*fiber.a : 0.h;
    if (tag==DFFlightFeather) {
        // The shaft follows the moving center of a feather. Suppress
        // vanes narrower than a pixel to keep the wing stable in motion.
        float span=max(abs(dx.y)+abs(dy.y),abs(dx.x)+abs(dy.x));
        half rachis=half(1-smoothstep(.004f,.026f+span,abs(coord.x)));
        half barbs=half(sin(142.f*(coord.y-.37f*abs(coord.x))));
        ink=.16h*fiber.b+half(saturate(1-52*span))*(.084h*barbs+.14h*rachis);
    }
    return half4(half3(in.tint.rgb)*(1.h+ink*half(coord.z)),half(in.tint.a));
}

vertex WOut worldSnowV(WIn in [[stage_in]], constant U &u [[buffer(1)]]) {
    WOut o; float v;
    o.position = dfPlace(dfBend(in.pos,in.color.a,u.fb.w,u.gain.w), u, v);
    o.coord = craftUV(in.pos,in.color.a,o.position.w,u);
    float3 c = dfSettled(in.color, u);
    o.tint = float4(mix(c, ridgeAir(in.pos.y,v,u), v), in.color.a);
    return o;
}

static inline float3 sightOffset(float3 pos, constant U &u) {
    float3 p=pos-u.cam.xyz;
    float d=dot(p.xz,u.rot.xy);
    float side=dot(p.xz,float2(u.rot.y,-u.rot.x));
    return float3(side-u.survey.x*d,p.y-u.survey.y*d,u.survey.w-d);
}
vertex LOut leavesV(WIn in [[stage_in]], constant U &u [[buffer(1)]]) {
    LOut o; float v;
    float3 branch=dfBend(in.pos,in.color.a,u.fb.w,u.gain.w);
    o.position = dfPlace(branch,u,v);
    o.coord = craftUV(in.pos,in.color.a,o.position.w,u);
    float3 c = dfSettled(in.color, u);
    o.tint = float4(mix(c, ridgeAir(in.pos.y,v,u), v), in.color.a);
    float2 p = in.pos.xz - u.cam.xz;
    float d = dot(p, u.rot.xy);
    // The leaves program uses the survey vector for a second, bounded
    // opening. Project the branch against the ray to the engaged foe.
    float side=dot(p,float2(u.rot.y,-u.rot.x));
    o.sight=sightOffset(branch,u);
    o.cover = u.opening.y==0 ? float2(1,0) : float2((d - u.opening.x - 0.78 * clamp(in.pos.y - u.opening.z, 0.0, 2.6)) * u.opening.y,
                     side - u.opening.w * d);
    return o;
}
static inline float pairP(float2 p) {
    float2 b = fmod(floor(p), 2.0);
    return abs(b.x - b.y) * 2.0 + b.y;
}
// Residents and rollable scenery remain opaque in both shadow maps.
// Reuse the foliage's screen lattice while they pass across the lens.
struct Crossing {
    float4 position [[position]];
    float4 tint;
    uint level [[flat]];
};
vertex Crossing crossingV(WIn in [[stage_in]],constant U &u [[buffer(1)]]) {
    Crossing o;
    float fog;
    o.position=dfPlace(in.pos,u,fog);
    uint token=uint(in.color.a*255+.5);
    o.level=token>>3;
    uint surface=token&7;
    float4 c=float4(in.color.rgb,surface ? (surface+DFCloth-1)*(1.f/255.f) : 1.f);
    o.tint=float4(mix(dfLit(c,u),u.fog.rgb,fog),c.a);
    return o;
}
fragment float4 crossingF(Crossing in [[stage_in]]) {
    float2 p=in.position.xy;
    if (float(in.level)<pairP(p)*4+pairP(p*.5)+.5) discard_fragment();
    return in.tint;
}
fragment float4 leavesF(LeafFrag in [[stage_in]], constant U &u [[buffer(0)]],
                        texture2d<half> craft [[texture(3)]], sampler tile [[sampler(3)]]) {
    float2 f = float2(in.position.x, u.fb.y - in.position.y);
    float visible = in.cover.x + clamp((abs(in.cover.y) - 0.703) * 1.68, 0.0, 1.9);
    if (u.survey.z>0. && in.sight.z>0.) {
        float width=.16+.96*saturate(1.-in.sight.z/u.survey.w);
        float2 offset=in.sight.xy*float2(1.,.80);
        float edge=1.-smoothstep(.37,1.47,dot(offset,offset)/(width*width));
        visible=min(visible,1.-u.survey.z*edge*smoothstep(.04,.69,in.sight.z));
    }
    if (visible * 16.0 < pairP(f) * 4.0 + pairP(f * 0.5) + 0.5) discard_fragment();
    return craftColor(in.tint,in.coord,craft,tile);
}

static inline EarthOut earthVertex(WIn in,constant U &u) {
    EarthOut o; float v;
    o.position = dfPlace(in.pos, u, v);
    o.uv = float3((in.pos.xz + float2(64.0, 40.0)) / 128.0,in.pos.y);
    o.haze = float4(ridgeAir(in.pos.y,v,u), v);
    // dfCliff packs the horizontal normal in GB on the Watch sheet.
    // The original shade in R remains available to all four profiles.
    o.face = half2((in.color.gb*255.-128.)/127.);
    float4 earth = u.survey.w > .5 ? in.color.rrra : in.color;
    o.tint = float4(dfLit(earth,u),earth.r);
    return o;
}
vertex EarthOut earthV(WIn in [[stage_in]], constant U &u [[buffer(1)]]) {
    return earthVertex(in,u);
}
// The survey supplies landmarks, roads and the larger painted shapes.
// Detail is locked to metres, independent of page size and camera. Keep
// the water and distant haze smooth. Two scales break up visible repeats.
static inline float4 groundColor(float3 paint, float4 haze, Footprint area, float invDepth,
                                 texture2d<half> ground, sampler repeatSampler, constant U &u) {
    float3 base = mix(paint,haze.rgb,haze.a);
    if (u.mode.w <= 0.0) return float4(base,1);
    float depth = 1.0 / max(.001,invDepth);
    float reach = u.mode.w > 2.5 ? 31.0 : (u.mode.w > 1.5 ? 23.0 : 14.0);
    float blend = 1.0-smoothstep(.30*reach,reach,depth);
    float2 p = area.uv*(128./6.);
    float2 dx = area.x*(128./6.), dy = area.y*(128./6.);
    half4 maps = ground.sample(repeatSampler,p,gradient2d(dx,dy)) - half(128.0/255.0);
    float turf = smoothstep(-.023,.085,paint.g-paint.r) * smoothstep(.005,.095,paint.g-paint.b);
    float covered = 1.0-smoothstep(.01,.16,paint.b-paint.g);
    float2 key = u.mode.xy;
    half2 values = maps.rg;
    half2 slope = maps.ba;
    if (u.mode.w > 1.5) {
        float2 q = grainDirection(p)+float2(.34,.79);
        half4 fine = ground.sample(repeatSampler,q,gradient2d(grainDirection(dx),grainDirection(dy))) -
                     half(128.0/255.0);
        values += fine.rg*.55h;
        slope += half2(.8h*fine.b-.6h*fine.a,.6h*fine.b+.8h*fine.a)*.38h;
    }
    float relief = dot(float2(slope),key);
    float stone = float(values.r)*.85 + relief*.41;
    float leaf = float(values.g)*.73;
    float value = mix(stone,leaf,turf);
    float snow = saturate(u.frost.a);
    value = mix(value,stone*.24+relief*.10,snow);
    float wet = saturate(u.mode.z);
    value *= 1.0-.18*wet;
    float3 variation = value * mix(float3(1.05,.97,.82),float3(.98,1.06,.68),turf);
    float code = u.mode.w>=2 ? float(DFEarthSurface)/255. : 1.;
    if (u.mode.w >= 2 && wet > .01 && snow < .08) {
        // Gravel darkens as its pores fill. Only the low-lying parts of
        // exposed ground can then carry a glossy reflection.
        float road = (1.-turf)*covered*smoothstep(.023,.083,paint.r-paint.b);
        base *= 1.-wet*(.058+.182*road)*blend;
        if (road>.63 && depth<23.) code = float(DFWetRoad)/255.;
    }
    return float4(saturate(base*(1.0+variation*blend*covered)),code);
}

fragment float4 soilF(EarthFrag in [[stage_in]], texture2d<float> tex [[texture(0)]],
                      sampler smp [[sampler(0)]], texture2d<half> ground [[texture(3)]],
                        sampler repeatSampler [[sampler(3)]], constant U &u [[buffer(0)]]) {
    Footprint area = footprint(in);
    float3 c = tex.sample(smp,area.uv,gradient2d(area.x,area.y)).rgb * in.tint.rgb;
    return groundColor(c,in.haze,area,in.position.w,ground,repeatSampler,u);
}

// The two rock faces share an up axis. Reuse the local footprint for
// the thin warm limestone seams and the much smaller chips in the slate.
static inline float4 rockFace(float3 p,float3 dx,float3 dy,float2 scale,half weight,
                              texture2d<half> slate,sampler tile) {
    half4 east = slate.sample(tile,p.yz*scale,gradient2d(dx.yz*scale,dy.yz*scale));
    half4 south = slate.sample(tile,p.xz*scale,gradient2d(dx.xz*scale,dy.xz*scale));
    return float4(mix(east,south,weight)-half(128./255.));
}
static inline float3 ridgePaint(Footprint a,float2 face,float steep,texture2d<half> slate,
                                sampler tile,constant U &u) {
    float3 p = float3(a.uv*128.-float2(64,40),a.height);
    float3 dx = float3(a.x*128.,a.hx), dy = float3(a.y*128.,a.hy);
    float3 dip = float3(.16,-.093,.99);
    p.z = dot(p,dip);
    dx.z = dot(dx,dip);
    dy.z = dot(dy,dip);
    half weight = half(face.y*face.y/steep);
    float4 vein = rockFace(p,dx,dy,float2(.0066,.0113),weight,slate,tile);
    float4 chips = rockFace(p,dx,dy,float2(.046,.072),weight,slate,tile);
    float line = p.z*.80+1.54*sin(dot(p.xy,float2(.148,.17)))+.83*cos(dot(p.xy,float2(.29,-.211)))
                 +vein.g*11.+vein.a*.78;
    float grain = sin(line)-.57*cos(.42*line)+vein.r*3.4;
    float layer = smoothstep(.18,.92,grain);
    float seam = 1.-smoothstep(.06,.43,abs(grain-.66));
    float top = smoothstep(25.,76.,a.height+vein.g*11.);
    float up = sqrt(saturate(1.-steep));
    float shelf = smoothstep(.46,.90,up+vein.g*.74);
    float3 rock = mix(float3(.348,.308,.382),float3(.631,.487,.399),layer*.46+.27*top);
    rock += float3(.073,.064,.039)*seam+float3(.146,.163,.112)*shelf;
    float relief = dot(vein,float4(1.17,.51,.27,.52))+dot(chips,float4(1.39,.63,.29,.32));
    float sun = dot(face,u.mode.xy);
    return rock*max(.32,.949+.28*up+.448*sun+relief-.12*saturate(u.mode.z));
}

fragment float4 meadowF(EarthFrag in [[stage_in]], texture2d<float> tex [[texture(0)]],
                        texture2d<float> detail [[texture(1)]], sampler smp [[sampler(0)]],
                        sampler smp1 [[sampler(1)]], texture2d<half> ground [[texture(3)]],
                        texture2d<half> strata [[texture(4)]],
                        sampler repeatSampler [[sampler(3)]], constant U &u [[buffer(0)]]) {
    Footprint area = footprint(in);
    float2 face = float2(in.face);
    float steep = dot(face,face);
    float exposure = u.survey.w > .5 && u.mode.w >= 2 ? smoothstep(.148,.63,steep) : 0.;
    float3 ridge = 0;
    if (exposure > 0.) {
        // Replace the baked face shade on cut stone. Preserve the
        // weather and season tint, then skip all turf work above the lip.
        float3 rock = ridgePaint(area,face,steep,strata,repeatSampler,u);
        ridge = saturate(mix(rock*in.tint.rgb/max(.52,in.tint.a),in.haze.rgb,in.haze.a));
        if (exposure >= 1.)
            return float4(ridge,float(DFEarthSurface)/255.);
    }
    float3 c = tex.sample(smp,area.uv*u.survey.x+u.survey.yz,
                          gradient2d(area.x*u.survey.x,area.y*u.survey.x)).rgb * in.tint.rgb;
    float grit = detail.sample(smp1,area.uv*16.,gradient2d(area.x*16.,area.y*16.)).r;
    c *= 0.39 + grit * 0.83;
    if (exposure>0.) {
        float lip = .94+.22*dot(face,u.mode.xy);
        c *= mix(1.,lip/max(.52,in.tint.a),smoothstep(.148,.36,steep));
    }
    float4 turf = groundColor(c,in.haze,area,in.position.w,ground,repeatSampler,u);
    if (exposure<=0.) return turf;
    // A sheen on the road must end where the limestone breaks through.
    return float4(mix(turf.rgb,ridge,exposure),exposure<.5 ? turf.a : float(DFEarthSurface)/255.);
}

vertex EarthOut snowEarthV(WIn in [[stage_in]], constant U &u [[buffer(1)]]) {
    EarthOut o = earthVertex(in,u);
    float v = o.haze.a;
    float a = 1.0 - (1.0 - u.frost.a) * (1.0 - v);
    o.haze = float4(mix(u.frost.rgb, o.haze.rgb, v / max(a, 0.001)), a);
    o.tint.rgb *= u.sward.rgb;
    return o;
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
    float2 p=in.position.xy;
    if (u.mode.w>0 && 16-u.mode.w<pairP(p)*4+pairP(p*.5)+.5) discard_fragment();
    // Premultiplied portrait ink or an opaque RGB wall print.
    float3 c = (in.skin*(1-t.a)+t.rgb) * in.light;
    return float4(mix(c, in.haze.rgb, in.haze.a), 1.0);
}

vertex QOut quadV(QIn in [[stage_in]], constant U &u [[buffer(1)]]) {
    QOut o;
    o.position = float4(in.pos.x / max(320.f,u.mode.z) - 1.0, 1.0 - in.pos.y / 240.0,
                        (u.back + 1.0) * 0.5, 1.0);
    // The world attachment is sampled bottom-up, including the painted sky.
    if (u.fb.z > 0.5) o.position.y = -o.position.y;
    o.uv = in.pos.zw;
    o.tint = in.color;
    o.box = 0;
    if (u.mode.x > .5 && abs(o.uv.y) >= DFShapeUnit) {
        float radius = floor(abs(o.uv.y)/DFShapeUnit);
        o.uv.y -= sign(o.uv.y)*radius*DFShapeUnit;
        float2 halfSize = abs(o.uv);
        o.box = float3(halfSize,min(radius,min(halfSize.x,halfSize.y)));
    }
    return o;
}
// The window keeps its aspect and follows the same optical center as
// the live model. Extend its woven wall into the unsheltered part of a
// landscape display. Only the fitting-room pipeline pays for this pass.
fragment float4 studioF(QOut in [[stage_in]],texture2d<float> tex [[texture(0)]],
                        sampler smp [[sampler(0)]],constant U &u [[buffer(0)]]) {
    float4 window = tex.sample(smp,in.uv);
    float2 p = in.uv*float2(288,480)-float2(8,0);
    float2 q = p-float2(132,205);
    float2 lattice = float2((p.x+q.y*.75)/48,(p.x-q.y*.75)/48);
    float2 seam = abs(fract(lattice+.5)-.5);
    float edge = min(seam.x,seam.y)*38.4;
    float weave = 1-smoothstep(.15,.55+max(.1f,fwidth(edge)),edge);
    float2 bead = float2((seam.x-seam.y)*24,(seam.x+seam.y)*32);
    float shine = 1-smoothstep(.8f,3.2f,length(bead));
    float rim = exp2(-dot(q,q)/56000.f);
    float3 wall = mix(float3(.040,.064,.129),float3(.105,.168,.263),saturate(1-p.y/510));
    wall += weave*float3(.037,.042,.052)+shine*float3(.27,.195,.097);
    wall += float3(.092,.048,.019)*rim;
    float3 result = mix(wall,window.rgb,window.a);
    float2 sun = (p-float2(132,188))*float2(.012,.010);
    result += float3(.048,.023,.008)*exp2(-dot(sun,sun))*window.a;
    return float4(result,1);
}

fragment float4 quadF(QOut in [[stage_in]], texture2d<float> tex [[texture(0)]],
                      sampler smp [[sampler(0)]], constant U &u [[buffer(0)]]) {
    if (in.box.z > 0) {
        float2 d = abs(in.uv)-in.box.xy+in.box.z;
        float edge = length(max(d,0.f))+min(max(d.x,d.y),0.f)-in.box.z;
        float coverage = saturate(.5-edge/max(.001f,fwidth(edge)));
        float highlight = 1-.064*in.uv.y/in.box.y;
        return float4(in.tint.rgb*highlight,in.tint.a*coverage);
    }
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
struct SkyOut {
    float4 position [[position]];
    float2 coord;
};
vertex SkyOut skyV(uint id [[vertex_id]]) {
    float2 v = float2((id << 1) & 2, id & 2);
    return {float4(v*2.-1.,1.,1.),float2(v.x,1.-v.y)};
}

// Story palettes use the original 480-unit horizon so the silhouettes,
// steam rings, constellations and explicitly placed stars stay registered.
// The field is evaluated per pixel. Wind and cloud relief follow the view
// ray, keeping the atmosphere steady on camera turns.
static inline half4 islandSky(SkyOut in, float3 ray, constant DFLighting &s,
                              texture2d<half> clouds, sampler tile) {
    uint kind=uint(s.sky.w);
    float level=s.sky.x;
    float y=(1.-in.coord.y)*480.;
    float along=saturate((level+60.-y)/440.);
    float restored=saturate(s.sky.y);
    float3 paint;
    if (kind==DFStarlessSky) {
        float fade=1.-saturate((level+40.-y)/420.);
        paint=float3(24,19,58)+float3(54,42,72)*fade*fade;
    } else if (kind==DFSeaCeiling) {
        paint=float3(168,206,214)-float3(104,82,54)*along;
    } else if (kind==DFUndersea) {
        paint=float3(74,172,194)-float3(52,84,62)*along;
    } else if (kind==DFPlaytimeSky) {
        paint=float3(232,238,246)-float3(118,54,6)*along;
    } else if (kind==DFPaperSky) {
        float h=saturate((level+50.-y)/430.);
        float wash=224.-26.*h;
        paint=mix(float3(wash,wash,wash+3.),float3(252,226,222)+float3(-124,-30,26)*h,restored);
    } else if (kind==DFCupboardSky) {
        paint=float3(26,18,24)+float3(22,15,14)*saturate(y/480.);
    } else {
        float high=kind==DFInvertedDusk ? y-level+210. : level+40.-y;
        along=saturate(high/420.);
        float h=3.*along;
        // The inverted sky sees the same colour stops below the player.
        paint=mix(float3(255,186,122),float3(226,116,122),saturate(h));
        paint=mix(paint,float3(110,77,128),saturate(h-1.));
        paint=mix(paint,float3(44,37,82),saturate(h-2.));
    }
    if (s.detail.x>=2. && kind!=DFCupboardSky) {
        float2 wind=s.eye.w*float2(.0029,.00115);
        float2 sheet=ray.xz/(.56+abs(ray.y));
        float2 p=sheet*float2(.42,.33)-wind;
        float2 a=float2(clouds.sample(tile,p).rg);
        float2 b=float2(clouds.sample(tile,p*float2(1.73,2.61)+wind*1.7).rg);
        float haze=.68*a.r+.2*b.g+.12*a.g;
        if (kind==DFStarlessSky) {
            // No point lights or artificial stars before the story reveal.
            float dust=smoothstep(.41,.73,haze)*(.35+.65*b.r);
            paint+=float3(14,6,23)*(dust-.21)+float3(1,3,6)*(a.g-.5);
        } else if (kind==DFUndersea) {
            float shafts=smoothstep(.35,.69,a.g*.6+b.r*.4);
            paint+=float3(12,28,24)*(shafts-.36)*(.24+.76*along);
        } else {
            float sunward=saturate(.5+.5*dot(ray,float3(.75,.19,-.63)));
            float cloud=smoothstep(.49,.69,haze)*(.65+.35*b.r);
            float rim=smoothstep(.445,.53,haze)*(1.-smoothstep(.53,.668,haze));
            bool evening=kind==DFDuskSky || kind==DFInvertedDusk;
            float3 tint=evening ? mix(float3(216,126,137),float3(90,67,126),along) :
                        kind==DFSeaCeiling ? float3(191,222,225) : float3(255,249,238);
            float fade=kind==DFPaperSky ? restored : 1.;
            paint=mix(paint,tint,cloud*(.12+.35*along)*fade);
            paint+=(evening ? float3(28,13,9):float3(23,21,17))*rim*sunward*fade;
        }
    }
    // Static sub-LSB dithering survives 8-bit conversion without shimmer.
    float dither=fract(52.982*fract(dot(in.position.xy,float2(.06711056,.00583715))))-.5;
    return half4(half3(saturate((paint+dither)/255.)),1);
}

// Rime's mail route. The ring of peaks is fixed in the world. The
// camera can pass through due south or look almost vertically down.
static inline float3 spineHorizon(float3 ray, float3 rx, float3 ry, float2 wind,
                                  float3 mist, float warm, texture2d<half> ridge,
                                  texture2d<half> cloud, sampler tile) {
    float up=ray.y;
    float2 az=float2(ray.z,-ray.x)*(.159154943/max(.015,dot(ray.xz,ray.xz)));
    float sector=atan2(ray.x,ray.z)*.159154943;
    float edge=clamp(.634-2.18*up,.02,.98);
    float2 dx=float2(dot(az,rx.xz),-2.18*rx.y);
    float2 dy=float2(dot(az,ry.xz),-2.18*ry.y);

    float3 apricot=float3(1.,.753,.691);
    float3 paint=mix(apricot,float3(1.,.883,.709),smoothstep(-.014,.153,up));
    paint=mix(paint,float3(.411,.785,.857),smoothstep(.136,.365,up));
    paint=mix(paint,float3(.177,.24,.52),smoothstep(.34,.77,up));
    // A warm disc with the two open rings painted into the original
    // panorama. Resolve the arc edges in drawable pixels.
    float3 sun=normalize(float3(-.294,.19,.937));
    float radius=distance(ray,sun);
    float aa=max(.0006,.69*(length(rx)+length(ry)));
    float glow=exp2(-radius*6.68);
    paint=mix(paint,float3(1.,.87,.61),.81*glow);
    float disc=1.-smoothstep(.055-aa,.055+aa,radius);
    paint=mix(paint,float3(1.,.995,.844),disc);
    float arc=min(abs(radius-.089),abs(radius-.138));
    float gap=smoothstep(-.73,-.54,((sun.x-ray.x)+.258*(sun.y-ray.y))/max(.001,radius));
    paint=mix(paint,float3(1.,.955,.803),gap*(1.-smoothstep(.00087,.00152+aa,arc)));
    // High streamers, then cold and warm rock planes under the snow.
    float2 veil=float2(3.*sector-wind.x*.78,up*6.+ray.x*.083);
    float high=float(cloud.sample(tile,veil,gradient2d(dx*float2(3.,-2.752),dy*float2(3.,-2.752))).a);
    float streak=smoothstep(.67,.923,high)*smoothstep(.19,.318,up);
    paint=mix(paint,float3(.97,.95,.883),.23*streak);
    float curlHeight=.453+.036*sin(25.13274*sector)+.073*cos(12.56637*sector);
    float ribbon=abs(up-curlHeight+.025*(high-.54));
    paint+=float3(.016,.077,.056)*(1.-smoothstep(.004,.067,ribbon))*(.46+.54*high);
    if (up>.3) {
        // Fixed stars. The first and last grid lines coincide at the
        // azimuth seam and the subpixel cores fade at lower resolution.
        float2 coords=float2(84.*(.5+sector),18.*up);
        float3 hash=fract(floor(coords).xyx*float3(.171,.737,.453));
        hash+=dot(hash,hash.zxy+18.38);
        hash=fract((hash.xxy+hash.yzz)*hash.zyx);
        float2 at=(fract(coords)-.18-hash.xy*.64)*float2(.0748,.0556);
        float point=1.-smoothstep(.00048,.00163+aa*.55,length(at));
        float strength=point*step(.776,hash.z)*smoothstep(.3,.48,up);
        paint=mix(paint,float3(1.,.977,.86),strength*.68);
        return paint;
    }
    float2 fold=float2(ridge.sample(tile,float2(.5+sector,edge),gradient2d(dx,dy)).rg);
    float value=saturate(fold.x/max(.001,fold.y));
    float3 rock=mix(float3(.175,.273,.476),float3(.707,.686,.805),smoothstep(.03,.66,value));
    float3 snow=mix(float3(.743,.807,.932),float3(1.,.889,.749),smoothstep(.744,.966,value));
    rock=mix(rock,snow,smoothstep(.696,.729,value));
    rock+=float3(.102,.054,.044)*warm*warm;
    paint=mix(paint,rock,fold.y);
    // Two staggered banks hide the foot of the mountains. Derivatives
    // follow the angle across the atlas seam even during a steep bank.
    float2 band=float2(6.*sector,.35-up*.565)-wind*.19;
    float2 bx=dx*float2(6.,.26), by=dy*float2(6.,.26);
    float4 back=float4(cloud.sample(tile,band,gradient2d(bx,by)));
    float4 front=float4(cloud.sample(tile,band+float2(.086,.43),gradient2d(bx,by)));
    float arc0=up-.064*back.r+.004-.015*front.a;
    float arc1=up-.072*front.r+.041-.02*back.a;

    float3 reflected=mix(float3(.839,.865,.944),float3(1.,.876,.749),warm);
    float3 setting=mix(float3(.616,.72,.896),reflected,smoothstep(-.046,.017,arc0));
    paint=mix(paint,setting,1.-smoothstep(-.004,.001,arc0));
    paint=mix(paint,mix(mist,reflected,smoothstep(-.071,.013,arc1)),1.-smoothstep(-.004,.001,arc1));
    return mix(paint,mist,1.-smoothstep(-.151,-.053,up));
}

// Project the tops nearer the camera than the overlapping blue undersides.
static inline float3 cloudSea(float3 eye, float2 view, float2 dx, float2 dy, float2 wind,
                              float warm, bool fine, texture2d<half> cloud, sampler tile) {
    float2 floorUV=(eye.xz+(eye.y+22.)*view)/184.-wind*1.47+float2(.18,.51);
    float2 roots=(eye.xz+(eye.y+13.4)*view)/242.-wind;
    float2 caps=roots-view*.022;
    float lower=(eye.y+22.)/184., upper=(eye.y+13.4)/242.;
    float4 base=float4(cloud.sample(tile,floorUV,gradient2d(dx*lower,dy*lower)));
    float4 low=float4(cloud.sample(tile,roots,gradient2d(dx*upper,dy*upper)));
    float4 top=float4(cloud.sample(tile,caps,gradient2d(dx*(upper-.022),dy*(upper-.022))));
    float small=(upper-.022)*2.83;
    float4 curl=fine ? float4(cloud.sample(tile,caps*2.83+wind*.53,gradient2d(dx*small,dy*small))) : top;
    float4 head=mix(low,top,smoothstep(.32,.63,top.r));
    float2 slope=mix(head.gb,curl.gb,.119)*2.-1.;
    float lift=sqrt(saturate(1.-dot(slope,slope)));
    float shade=.617*lift+dot(slope,float2(-.314,.698));
    float lit=saturate(.388*shade+.336*head.a+.303*head.r+.133*curl.a);
    float3 under=mix(float3(.485,.618,.796),float3(.767,.848,.942),base.a);
    float3 puff=mix(float3(.555,.685,.863),float3(.841,.907,.978),smoothstep(.038,.833,lit));
    puff=mix(puff,float3(1.,.937,.874),smoothstep(.727,1.,lit)*(.698+.302*warm));
    return mix(under,puff,smoothstep(.047,.228,head.r));
}

static inline half4 kiteSky(SkyOut in, float3 ray, constant DFLighting &s,
                            texture2d<half> ridge, texture2d<half> cloud, sampler tile) {
    float time=s.eye.w;
    bool fine=s.detail.x>=2.;
    float hour=s.sky.x;
    float up=ray.y;
    float warm=saturate(dot(ray,float3(-.294,.19,.937)));
    // Take derivatives before the horizon split. Downward rays can
    // miss the entire sky, and upward rays never touch the floor.
    float3 rx=dfdx(ray), ry=dfdy(ray);
    float2 view=ray.xz/max(.071,-up);
    float2 dx=dfdx(view), dy=dfdy(view);
    float2 wind=float2(.00161,.00047)*time;
    float3 paint=float3(.737,.848,.952);
    if (up>-.151)
        paint=spineHorizon(ray,rx,ry,wind,paint,warm,ridge,cloud,tile);
    if (up<-.064) {
        float3 sea=cloudSea(s.eye.xyz,view,dx,dy,wind,warm,fine,cloud,tile);
        paint=mix(paint,sea,smoothstep(.064,.27,-up));
    }
    float dither=fract(52.982*fract(dot(in.position.xy,float2(.06711056,.00583715))))-.5;
    return half4(half3(saturate(paint*(.32+.68*hour)+dither/255.)),1);
}

// The panorama wraps around the world. Only its silhouette and folded
// relief are baked. Day, cloud fronts, mist and snowfall drive the colour.
// Pass analytic gradients across the azimuth seam to avoid a blurred line.
fragment half4 skyF(SkyOut in [[stage_in]], constant DFLighting &s [[buffer(1)]],
                    texture2d<half> ridges [[texture(0)]],
                    texture2d<half> clouds [[texture(1)]], sampler tile [[sampler(0)]]) {
    float3 ray = normalize(viewRay(in.coord,s));
    if (s.sky.w==DFKiteSky) return kiteSky(in,ray,s,ridges,clouds,tile);
    if (s.sky.w>=2.) return islandSky(in,ray,s,clouds,tile);
    float3 sun = s.sky.xyz;
    float day = s.ambience.x, storm = s.ambience.y, clear = 1.-storm;
    float twilight = 4.*day*(1.-day);
    float mist = saturate(s.weather.x*.6 + .41*s.weather.y+.34*storm);
    float up = ray.y;
    float forward = saturate(dot(ray,sun));
    float low = 1.-smoothstep(.02,.58,up);
    float warm = twilight*(.48+.52*forward)*clear;
    float3 zenith = mix(float3(.037,.057,.158),float3(.176,.407,.715),day);
    float3 horizon = mix(float3(.216,.196,.363),float3(.79,.895,.879),day);
    horizon = mix(horizon,float3(1.,.599,.409),warm);
    zenith = mix(zenith,float3(.369,.318,.546),warm*.63);
    float3 blue = mix(zenith,horizon,low);
    float3 stormTint = mix(float3(.128,.162,.276),float3(.49,.61,.712),day);
    blue = mix(blue,stormTint*(.8+.24*low),storm*.85);
    float3 sunlight = mix(float3(1.,.974,.796),float3(1.,.658,.376),twilight);
    float glow = (.37*powr(forward,12.) + .76*powr(forward,81.))*day*clear;
    blue = mix(blue,sunlight,saturate(glow));
    float disc = smoothstep(.99918,.99938,forward) * day * clear;
    blue = mix(blue,float3(1.,.995,.884),disc);
    float opposite = saturate(dot(ray,-sun));
    float moon = smoothstep(.99934,.99946,opposite) + .32*powr(opposite,95.);
    blue = mix(blue,float3(.874,.905,1.),saturate(moon)*(1.-day)*clear);

    // Two advecting sheets. The upper wisps move slowly, the lower
    // banks have broad shaded faces, bright rims and a darker underside.
    float3 sheet = ray / max(.115,up+.044);
    float2 slide = s.eye.w*float2(.0036,.00145);
    float2 tc = sheet.xz*float2(.158,.188)+s.eye.xz*.00039-slide;
    float2 base = float2(clouds.sample(tile,tc).rg);
    float2 fold = float2(clouds.sample(tile,tc*2.63+slide*.58).rg);
    float high = float(clouds.sample(tile,sheet.xz*float2(.26,.083)-slide*.55).g);
    float density = base.x + (fold.x-.5)*.28 + (base.y-.5)*.29;
    float threshold = .565-.25*storm;
    float edge = smoothstep(threshold-.013,threshold+.036,density);
    float body = smoothstep(threshold+.016,threshold+.185,density);
    float altitude = smoothstep(.061,.258,up);
    float3 white = mix(float3(.226,.263,.421),float3(1.,.993,.946),day);
    white = mix(white,sunlight,twilight*.58);
    blue = mix(blue,white,.34*altitude*smoothstep(.5,.72,high)*clear);
    float silver = powr(forward,5.)*(1.-body)*clear;
    float3 shadow = mix(float3(.11,.14,.253),float3(.673,.78,.871), day);
    shadow = mix(shadow,stormTint*.69,storm*.85);
    float3 tint = mix(white,shadow,saturate(body*.57+storm*.35+.19*fold.y));
    tint += sunlight*(silver*.37*day);
    float cover = edge*altitude*mix(.92,.98,storm);
    blue = mix(blue,tint,cover);

    // At an elevated perch a distant line of peaks sits lower in the
    // view. Taper the offset to zero overhead and retain the wrap at south.
    float dip = s.air.w*clamp((s.eye.y-5.)/687.,0.,.18);
    float looking = up + dip*(1.-smoothstep(0.,.51,up));
    float2 uv = float2(.5+atan2(ray.x,ray.z)*.159154943,.61-1.28*looking);
    uv.y = clamp(uv.y,.012,.988);
    float2 az = float2(ray.z,-ray.x)*(.159154943/max(.015,dot(ray.xz,ray.xz)));
    float2 dx = float2(dot(az,dfdx(ray.xz)),dfdx(uv.y));
    float2 dy = float2(dot(az,dfdy(ray.xz)),dfdy(uv.y));
    float2 ridge = float2(ridges.sample(tile,uv,gradient2d(dx,dy)).rg);
    float value = saturate(ridge.x/max(.001,ridge.y));
    float3 hills = mix(float3(.16,.32,.423),float3(.596,.654,.778),smoothstep(.12,.68,value));
    float snow = smoothstep(.745-.21*s.weather.w,.916-.15*s.weather.w,value);
    hills = mix(hills,float3(.965,.933,.921),snow);
    hills *= mix(float3(.242,.25,.395),float3(1),day);
    hills = mix(hills,float3(.605,.399,.489),warm*.36);
    hills = mix(hills,stormTint,.35*storm);
    float3 sky = mix(blue,hills,ridge.y);
    sky = mix(sky,mix(horizon,stormTint,storm),mist*(.48*low+.23*ridge.y));
    // Continue the valley's distant haze below the painted tree line.
    // A downward view from the pass otherwise shows the panorama's base.
    float mistLine = up + .73*dip + .038*(density-.49);
    float weight = smoothstep(-.129,.109,mistLine);
    float treeLine = .54+.21*smoothstep(.15,.72,value);
    sky = mix(sky,s.air.rgb,s.air.w*(1.-mix(weight*treeLine,1.,smoothstep(.039,.228,mistLine))));
    return half4(half3(sky),1);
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
static inline float3 lightPosition(float3 p, constant DFShadowView &s) {
    float4 v = float4(p,1.0);
    return float3(dot(s.x,v),dot(s.y,v),dot(s.z,v));
}
static inline float4 casterPosition(WIn in, constant DFShadowView &s) {
    // Each light triangle has the same tag on all three corners. Collapse
    // it outside the depth volume in either submission mode.
    if (abs(in.color.a*255.0-float(DFKiteLight)) < .5) return float4(0,0,-1,1);
    float3 p = dfBend(in.pos, in.color.a, s.motion.x, s.motion.y);
    return float4(lightPosition(p,s),1.0);
}
vertex float4 shadowV(WIn in [[stage_in]], constant DFShadowView &s [[buffer(1)]]) {
    return casterPosition(in,s);
}

struct ShadowOut {
    float4 position [[position]];
    uint layer [[render_target_array_index]];
};
vertex ShadowOut layeredShadowV(WIn in [[stage_in]], uint i [[instance_id]],
                                constant DFShadowView *views [[buffer(1)]]) {
    constant DFShadowView &s = views[i];
    return {casterPosition(in,s),i};
}
// Four triangles for each source face. A shared edge is evaluated from
// the same two bones in both windings. A hinge can bend without splitting
// the surface or casting a different silhouette into either shadow map.
static_assert(sizeof(DFFigurePoint)==16 && sizeof(DFFigurePose)==1680 && sizeof(DFFigureBlock)==8,
              "character layout");
struct FigureVertex {
    float3 position;
    float3 tint;
    float2 uv;
    float material;
    uint textureKind;
    float3 normal, across;
};
struct FigureOut {
    float4 position [[position]];
    float4 tint;
    float4 coord;
    uint2 kind [[flat]];
};
struct FigureFrag {
    float4 position [[position]];
    float4 tint;
    Pattern coord;
    uint2 kind [[flat]];
};

static inline DFFigureBone figureJoint(DFFigurePoint a,const device DFFigurePose &pose,uint shape) {
    bool loose=shape==DFHaircut && a.joint>=DFLockLeft;
    DFFigureBone joint=pose.bones[loose ? uint(DFHairRoot) : uint(a.joint)];
    if (shape==DFHaircut && a.light>15) {
        const device DFFigureBone &end=pose.bones[loose ? uint(a.joint) : DFHairEnd+(a.joint-DFHairRoot)];
        float weight=float(a.light>>4)*(1.f/15.f)*pose.detail;
        joint.origin=mix(float3(joint.origin),float3(end.origin),weight);
        joint.x=mix(float3(joint.x),float3(end.x),weight);
        joint.y=mix(float3(joint.y),float3(end.y),weight);
        joint.z=mix(float3(joint.z),float3(end.z),weight);
    }
    return joint;
}
static inline float3 figureAxis(thread const DFFigureBone &frame,float3 p) {
    return float3(frame.x)*p.x+float3(frame.y)*p.y+float3(frame.z)*p.z;
}
static inline FigureVertex figurePoint(uint v, DFFigureBlock block,
                                      const device DFFigurePoint *points,
                                      const device DFFigurePose &pose,bool casting) {
    // One instance always issues 192 vertices. At travel distance fit
    // four times as many authored faces into the same batch.
    bool linear=bool(block.count & DFLinearBlock);
    uint triangle=linear ? v/3 : v/DFVerticesPerFace;
    if (triangle>=uint(block.count & (DFLinearBlock-1))) return {};
    // Thin the shadow by authored face as an actor leaves. Keep the
    // mask stable across motion and both cascades, and keep depth-only
    // rendering. Camera-only fades leave shadowCoverage at 16.
    if (casting && pose.shadowCoverage<16) {
        uint rank=((block.first+triangle*3u)*2654435761u)>>28;
        if (rank>=pose.shadowCoverage) return {};
    }
    // Corners 0..2, then midpoints of AB, BC and CA.
    constexpr uchar sequence[] = {0,3,5, 3,1,4, 5,4,2, 3,4,5};
    uint corner=linear ? v%3 : sequence[v%DFVerticesPerFace];
    uint base=block.first+triangle*3;
    DFFigurePoint a=points[base+corner%3];
    DFFigureBone bone=figureJoint(a,pose,block.shape);
    float3 bind=float3(a.position)*(1.f/1024.f);
    float3 n=float3(a.normal)*(1.f/127.f);
    float3 p=float3(bone.origin)+figureAxis(bone,bind);
    float3 normal=figureAxis(bone,n);
    float detail=pose.detail;
    float streak=float(a.strand);
    float ink=a.strand ? .97f : block.shape==DFPortrait ? 0 : block.shape==DFCarved ? .37f :
              (block.shape==DFPerson || block.shape==DFHaircut) ? .48f : .81f;
    if (corner>=3) {
        DFFigurePoint b=points[base+(corner+1)%3];
        DFFigureBone other=figureJoint(b,pose,block.shape);
        streak=.5f*(streak+float(b.strand));
        float3 adjacent=float3(b.position)*(1.f/1024.f);
        float3 n2=float3(b.normal)*(1.f/127.f);
        float3 curve=float3(a.bend)*(detail*ink*pose.curvature/4096.f);
        float3 endpoint=float3(other.origin)+figureAxis(other,adjacent);
        p=.5f*(p+endpoint)+
          .5f*(figureAxis(bone,curve)+figureAxis(other,curve));
        normal+=figureAxis(other,n2);
        n+=n2;
        bind=.5f*(bind+adjacent)+curve;
    }
    n*=rsqrt(max(.00001f,dot(n,n)));
    normal*=rsqrt(max(.00001f,dot(normal,normal)));
    float4 paint=float4(pose.colors[a.pigment])*(1.f/255.f);
    float baked=.63f+float(a.light&15)*(1.f/22.f);
    float sky=.83f+.16f*n.y+.26f*saturate(dot(n,float3(-.60,.70,.39)))+.05f*n.z;
    // A wolf's upper and lower legs are sculpted along a unit Y
    // axis. Account for that axis shortening when they bend. Light
    // the fleece across the moving surface, including adjacent facets.
    bool fur=linear && block.shape==DFPelt && (a.pigment<=3 || a.pigment==9);
    if (fur) {
        float3 x=float3(bone.x), y=float3(bone.y);
        normal=figureAxis(bone,float3(n.x,n.y*dot(x,x)/max(.0001f,dot(y,y)),n.z));
        normal*=rsqrt(max(.00001f,dot(normal,normal)));
        float3 soft=mix(n,normal,.38f);
        sky=.836f+.146f*soft.y+.261f*saturate(dot(soft,float3(-.60,.70,.39)))+.048f*soft.z;
    }
    float light=mix(baked,sky,(a.strand ? .96f : fur ? .955f : .68f)*detail);
    if (a.strand) {
        float3 root=float3(pose.colors[DFHairUndercoat].rgb)*(1.f/255.f);
        float3 glint=float3(pose.colors[DFHairHighlight].rgb)*(1.f/255.f);
        float3 dark=float3(pose.colors[DFHairShade].rgb)*(1.f/255.f);
        float3 lock=root+(glint-root)*saturate((streak-65.f)*(1.f/190.f))
                        +(dark-root)*saturate((65.f-streak)*(1.f/64.f));
        paint.rgb=mix(paint.rgb,lock,.94f*detail);
    }
    float rim=saturate(dot(normal,float3(.61f,.62f,-.46f)));
    light+=detail*(.034f*rim*rim+.031f*(normal.y-n.y));
    int tag=int(paint.a*255.f+.5f);
    bool coat=a.pigment<=3 || a.pigment==9;
    uint dye=block.shape==DFPelt && coat && tag==255 ? 4u : block.shape==DFWing && coat ? 5u :
             tag==DFCloth ? 1u : tag==DFHide ? 2u : tag==DFHair ? 3u : 0u;
    float2 uv=float2(bind.x+.57f*bind.z,bind.y-.33f*bind.z);
    if (dye==3) uv*=float2(1.72f,1.05f);
    else if (dye==4) {
        // Short fleece follows the cheek and turns down the body. Use
        // the base pose so the pattern stays fixed while the coat bends.
        uv=float2(bind.x+.58f*bind.z+.29f*bind.x*bind.y,
                  bind.y-.74f*bind.z+.21f*bind.x*bind.x)*float2(4.63f,6.12f);
    }
    else if (dye==5) uv*=1.56f;
    else uv*=2.9f;
    return {p,paint.rgb*light,uv,paint.a,dye,normal,
            figureAxis(bone,float3(1.f,0.f,.57f))};
}

vertex FigureOut figureV(uint id [[vertex_id]],uint i [[instance_id]],
                         const device DFFigurePoint *points [[buffer(0)]],
                         constant U &u [[buffer(1)]],
                         const device DFFigureBlock *blocks [[buffer(2)]],
                         const device DFFigurePose *poses [[buffer(3)]]) {
    DFFigureBlock block=blocks[i];
    const device DFFigurePose &rig=poses[block.rig];
    if (!rig.coverage) return {float4(2,2,2,1),float4(0),float4(0),uint2(0)};
    FigureVertex v=figurePoint(id,block,points,rig,false);
    float fog;
    float4 position=dfPlace(v.position,u,fog);
    if (v.textureKind==3u) {
        // The first texture coordinate crosses the strands. Intersect
        // its constant planes with the lock to get a direction along
        // each fiber. The highlight then moves around a turning head.
        float3 tangent=cross(v.normal,v.across);
        float len=dot(tangent,tangent);
        tangent*=rsqrt(max(.001f,len));
        float3 sight=u.cam.xyz-v.position;
        float3 eye=sight*rsqrt(max(.0001f,dot(sight,sight)));
        float3 halfVec=eye+u.mode.xyz;
        halfVec*=rsqrt(max(.001f,dot(halfVec,halfVec)));
        float facing=saturate(dot(v.normal,halfVec));
        float h=dot(halfVec,tangent);
        float band=saturate(1.f-h*h);
        band*=band;
        band*=band;
        band*=band;
        float width=band*band;
        float glint=width*(.54f+.46f*width*width)*facing*rig.detail*saturate(12.f*len);
        v.tint+=glint*(float3(.061f,.046f,.054f)+.085f*v.tint);
    }
    float3 tint=mix(dfLit(float4(v.tint,v.material),u),u.fog.rgb,fog);
    // An extended wing can reach the lens while its owner is still
    // beside the traveler. Interpolate depth over the actual bent wing.
    float coverage=rig.clearance>0 ? position.w/rig.clearance : 2.f;
    return {position,float4(tint,v.material),float4(v.uv,(1-fog)*rig.detail,coverage),
            uint2(v.textureKind,rig.coverage|(rig.clearance>0 ? 32u : 0u))};
}

fragment half4 figureF(FigureFrag in [[stage_in]],
                       texture2d<half> yarn [[texture(3)]],sampler tile [[sampler(3)]]) {
    if (in.kind.y!=16) {
        float2 p=in.position.xy;
        float coverage=float(in.kind.y&31u);
        if (in.kind.y&32u)
            coverage*=smoothstep(.50f,1.f,in.coord.interpolate_at_center().w);
        if (coverage<pairP(p)*4+pairP(p*.5)+.5) discard_fragment();
    }
    uint dye=in.kind.x;
    half ink=0;
    if (dye) {
        float4 coord=in.coord.interpolate_at_center();
        float2 dx=spanAcross(in.coord,float2(.25,0)).xy;
        float2 dy=spanAcross(in.coord,float2(0,.25)).xy;
        half4 weave=yarn.sample(tile,coord.xy,gradient2d(dx,dy))-.5h;
        ink=half(coord.z)*(dye==1 ? weave.r*.28h : dye==2 ? weave.g*.49h :
             dye==3 ? weave.b*.34h : dye==4 ? weave.b*.116h+weave.g*.196h : weave.a*.52h);
    }
    return half4(half3(in.tint.rgb)*(1.h+ink),half(in.tint.a));
}

vertex float4 figureDepthV(uint id [[vertex_id]],uint i [[instance_id]],
                           const device DFFigurePoint *points [[buffer(0)]],
                           constant DFShadowView &s [[buffer(1)]],
                           const device DFFigureBlock *blocks [[buffer(2)]],
                           const device DFFigurePose *poses [[buffer(3)]]) {
    DFFigureBlock b=blocks[i];
    return float4(lightPosition(figurePoint(id,b,points,poses[b.rig],true).position,s),1.f);
}
vertex ShadowOut figureLayersV(uint id [[vertex_id]],uint i [[instance_id]],
                               const device DFFigurePoint *points [[buffer(0)]],
                               constant DFShadowView *views [[buffer(1)]],
                               const device DFFigureBlock *blocks [[buffer(2)]],
                               const device DFFigurePose *poses [[buffer(3)]]) {
    uint layer=i%DFShadowLevels;
    DFFigureBlock b=blocks[i/DFShadowLevels];
    float3 p=figurePoint(id,b,points,poses[b.rig],true).position;
    return {float4(lightPosition(p,views[layer]),1.f),layer};
}

// Points in the shared mesh are local to the stem. Rotate before
// wind and contact displacement so the root is stationary. The exact
// same function projects each member of the batch into the light.
static inline float3 boughRest(float3 p, const device DFGroundPlant &plant) {
    float2 lateral = p.x*plant.pose.xy + p.z*float2(-plant.pose.y,plant.pose.x);
    return plant.root.xyz+float3(lateral.x,p.y*plant.root.w,lateral.y);
}
// Match the rest coordinates and bark-side wind of the parent tree.
// Creases carry the snow. The pattern stays fixed while the tree bends.
static inline WOut bough(WIn in,float3 rest,float4 tint,constant U &u,thread float3 &branch) {
    WOut o; float v;
    float tag=-tint.w/255.;
    branch=dfBend(rest,tag,u.fb.w,u.gain.w);
    o.position=dfPlace(branch,u,v);
    o.coord=craftUV(rest,tag,o.position.w,u);
    float3 color=in.color.rgb*tint.rgb;
    float3 lit=dfSettled(float4(color,tag),u);
    float frost=u.frost.w*smoothstep(.38,.86,in.color.a);
    o.coord.w*=1.-frost*.76;
    lit=mix(lit,u.frost.rgb*(.74+.44*lit.g),frost);
    o.tint=float4(mix(lit,u.fog.rgb,v),tag);
    return o;
}
vertex WOut boughV(WIn in [[stage_in]], uint i [[instance_id]],
                   constant U &u [[buffer(1)]], const device DFGroundPlant *plants [[buffer(2)]]) {
    float3 branch;
    return bough(in,boughRest(in.pos,plants[i]),plants[i].tint,u,branch);
}
// Keep the ordinary bough path free of discard. In combat the sprays
// use the same moving aperture as their parent, with no second draw.
vertex LOut openBoughV(WIn in [[stage_in]], uint i [[instance_id]],
                       constant U &u [[buffer(1)]], const device DFGroundPlant *plants [[buffer(2)]]) {
    float3 rest=boughRest(in.pos,plants[i]);
    float3 branch;
    WOut p=bough(in,rest,plants[i].tint,u,branch);
    return {p.position,p.tint,float2(1.,0.),sightOffset(branch,u),p.coord};
}
static inline float3 sprig(WIn in, const device DFGroundPlant &plant, float t, float wind) {
    if (plant.tint.w<0.) return dfBend(boughRest(in.pos,plant),-plant.tint.w/255.,t,wind);
    float4 pose = plant.pose;
    float2 lateral = in.pos.x*pose.xy + in.pos.z*float2(-pose.y,pose.x);
    float2 root = plant.root.xz;
    float sway = sin(dot(root,float2(.67,.41)) - t*1.97);
    float gust = sin(dot(root,float2(1.19,-.54)) - t*3.31);
    float2 wave = float2(.089,.035) * plant.tint.w * (.4+wind) * (.27+sway+.33*gust);
    float2 xz = root + lateral + (wave + pose.zw)*in.color.a;
    return float3(xz.x,plant.root.y+in.pos.y*plant.root.w,xz.y);
}
vertex WOut sprigV(WIn in [[stage_in]], uint i [[instance_id]],
                   constant U &u [[buffer(1)]], const device DFGroundPlant *plants [[buffer(2)]]) {
    WOut o; float v;
    float3 p = sprig(in,plants[i],u.fb.w,u.gain.w);
    o.position = dfPlace(p,u,v);
    float3 shade = in.color.rgb;
    float3 color = shade.g > shade.r ? shade*plants[i].tint.rgb : shade;
    float3 lit = dfSettled(float4(color,1.),u);
    float frost = u.frost.w*smoothstep(.38,.86,in.color.a);
    lit = mix(lit,u.frost.rgb*(.73+.31*lit.g),frost);
    o.tint = float4(mix(lit,u.fog.rgb,v),float(DFGrassTip)/255.);
    o.coord = 0;
    return o;
}
fragment float4 sprigF(WOut in [[stage_in]]) { return in.tint; }
vertex float4 sprigDepthV(WIn in [[stage_in]], uint i [[instance_id]],
                          constant DFShadowView &s [[buffer(1)]],
                          const device DFGroundPlant *plants [[buffer(2)]]) {
    float3 p = sprig(in,plants[i],s.motion.x,s.motion.y);
    return float4(lightPosition(p,s),1.);
}
vertex ShadowOut sprigLayersV(WIn in [[stage_in]], uint i [[instance_id]],
                              constant DFShadowView *views [[buffer(1)]],
                              const device DFGroundPlant *plants [[buffer(2)]]) {
    uint layer = i % DFShadowLevels;
    constant DFShadowView &s = views[layer];
    float3 p = sprig(in,plants[i/DFShadowLevels],s.motion.x,s.motion.y);
    return {float4(lightPosition(p,s),1.),layer};
}
constexpr sampler shadowCompare(coord::normalized, filter::linear, address::clamp_to_edge,
                                compare_func::less_equal);
// Reconstruct a separable 1,2,1 tent from four bilinear comparisons.
// As the receiver crosses a texel the weights transfer to its neighbour.
// Tilt each comparison towards the local receiver plane on steep slopes.
static inline float shadowTent(float3 light, float3 normal, float nl,
                               depth2d<float> map, constant DFShadowView &s) {
    float2 uv = light.xy * float2(.5,-.5) + .5;
    float2 f = fract(uv*s.scale.x-.5);
    float2 lo = 3.-2.*f, hi = 1.+2.*f;
    float2 start = -1.+(2.-f)/lo-f, end = 1.+f/hi-f;
    float step = s.scale.w / s.motion.z;
    float2 slope = float2(dot(normal,s.x.xyz),-dot(normal,s.y.xyz))*s.scale.z;
    if (s.motion.w > 0.) slope = normal.xy*float2(1,-1)*s.motion.w;
    if (s.motion.w < 0.) {
        // Remove the shear component to recover the two wall/floor axes.
        float3 inward = s.z.xyz*s.motion.z;
        float3 along = normal-inward*dot(normal,inward);
        slope=float2(dot(along,s.x.xyz),-dot(along,s.y.xyz))*s.scale.z*(-s.motion.w);
    }
    slope *= step*nl/max(.12,nl*nl);
    float ref = light.z - step*mix(.86,.23,abs(nl));
    float2 a = float2(end.x,start.y), b = float2(start.x,end.y);
    float k = s.scale.y;
    float lit = lo.x*lo.y*map.sample_compare(shadowCompare,uv+k*start,ref+dot(slope,start),level(0))
              + hi.x*lo.y*map.sample_compare(shadowCompare,uv+k*a,ref+dot(slope,a),level(0))
              + lo.x*hi.y*map.sample_compare(shadowCompare,uv+k*b,ref+dot(slope,b),level(0))
              + hi.x*hi.y*map.sample_compare(shadowCompare,uv+k*end,ref+dot(slope,end),level(0));
    return saturate(1.-lit*(1./16.));
}
// Large display cases can extend beyond the portrait shadow map. An
// edge texel clamped outside the key would shade a stripe across the lid.
static inline float portraitOcclusion(float3 p,float3 n,float facing,depth2d<float> depth,
                                      constant DFShadowView &s) {
    float edge=max(abs(p.x),abs(p.y));
    if (edge>=1. || p.z<=0. || p.z>=1.) return 0.;
    return (1.-smoothstep(.86,1.,edge))*shadowTent(p,n,facing,depth,s);
}
static inline float occluded(float3 p, float3 normal, depth2d<float> focus,
                              depth2d<float> landscape, constant DFLighting &s) {
    float nl = clamp(dot(normal,s.sun.xyz),-1.,1.);
    float3 close = lightPosition(p,s.shadow[0]);
    if (s.local.y > .5)
        return portraitOcclusion(close,normal,nl,focus,s.shadow[0]);
    if (s.chamber.z > .5)
        return close.z>0 && close.z<1 ? shadowTent(close,normal,nl,focus,s.shadow[0]) : 0;
    float blend = smoothstep(.72,.98,max(abs(close.x),abs(close.y)));
    float detail = 0;
    if (blend < 1. && close.z > 0. && close.z < 1.)
        detail = shadowTent(close,normal,nl,focus,s.shadow[0]);
    if (blend <= 0.) return detail;
    float3 far = lightPosition(p,s.shadow[1]);
    float limit = 1.-smoothstep(.74,.995,max(abs(far.x),abs(far.y)));
    float broad = 0;
    if (limit > 0. && far.z > 0. && far.z < 1.)
        broad = limit*shadowTent(far,normal,nl,landscape,s.shadow[1]);
    return mix(detail,broad,blend);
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

// Convert a world-space offset to a homogeneous UV increment. Dividing
// after adding it to (uv * distance) preserves perspective and the
// off-centre lens in both grips.
static inline float2 screenOffset(float3 delta, float dz, constant DFLighting &s) {
    float3 lateral = delta-s.forward.xyz*dz;
    float2 offset = float2(dot(lateral,s.right.xyz)/dot(s.right.xyz,s.right.xyz),
                           dot(lateral,s.up.xyz)/dot(s.up.xyz,s.up.xyz));
    return .5*(offset+dz);
}

// Sample the scene already rendered from this lens. The projection is
// affine in camera space including an off-center lens. March a short ray
// above the water and accept only a visible, close depth crossing. The
// analytic sky takes over at silhouettes, screen edges and distant shores.
static inline float3 reflectedShore(float2 uv, float distance, float3 reflected, float3 sky,
                                     texture2d<float> scene, depth2d<float> depth,
                                     constant DFLighting &s) {
    if (s.detail.x < 2.0 || distance >= 29.0 || reflected.y < .035) return sky;
    float3 ahead = normalize(cross(s.right.xyz,s.up.xyz));
    float dz = dot(reflected,ahead);
    float2 projected = screenOffset(reflected,dz,s);
    float stride = .067 + .027 * distance;
    float t = stride;
    bool ultra = s.detail.x >= 3.0;
    int steps = ultra ? 11 : 8;
    for (int i=0; i<steps; ++i) {
        float z = distance + t * dz;
        if (z <= .32) break;
        float2 q = (uv*distance + projected*t) / z;
        float edge = min(.5-abs(q.x-.5),.5-abs(q.y-.5));
        if (edge <= 0.0) break;
        float hit = cameraDepth(depth.sample(depthPoint,q,level(0)),s);
        float crossed = z - hit;
        if (crossed > 0.0) {
            float confidence = 1.0-smoothstep(.12, .31+stride, crossed);
            if (confidence <= 0.0) break;
            float4 material = scene.sample(depthPoint,q,level(0));
            if (abs(material.a*255.0 - float(DFWaterSurface)) < .45) break;
            // The sampled point must be above the bank of the mirrored ray.
            float height = hit * viewRay(q,s).y - distance * viewRay(uv,s).y;
            float fade = smoothstep(.016,.17,height) * smoothstep(.0,.085,edge) *
                         (1.0 - smoothstep(14.0,29.0,distance));
            return mix(sky,material.rgb,.89*confidence*fade);
        }
        stride *= ultra ? 1.35 : 1.55;
        t += stride;
    }
    return sky;
}

// World-space ripples. Large swells and small cross-currents advect at
// independent rates. Suppress subpixel crests at grazing views. No
// displacement of the actual banks, boat hulls or fishing intersections.
static inline float3 waterLight(float3 base, float2 uv, float3 p, float3 view, float distance,
                                float blocked, texture2d<float> scene, depth2d<float> depth,
                                constant DFLighting &s) {
    float t = s.eye.w, wind = s.forward.w, rain = s.ambience.z;
    float3 incident = normalize(view);
    float day = s.ambience.x, clear = 1.0-s.ambience.y;
    float2 x = p.xz;
    float2 swell = sin(float2(dot(x,float2(.87,1.76)),dot(x,float2(-1.88,.63))) +
                       float2(-1.41,.89)*t);
    float4 u = float4(dot(x,float2(1.72,7.49)),dot(x,float2(-5.2,5.14)),
                      dot(x,float2(5.57,13.73)),dot(x,float2(-2.18,21.6)));
    float4 wave = sin(u + float4(2.4,-2.06,-3.23,3.71)*t + swell.xyxy*1.57);
    float aperture = abs(incident.y) / max(.001,distance) * depth.get_height();
    float sharp = smoothstep(18.0,75.0,aperture);
    float2 slope = float2(.4*wave.x - .89*wave.y + .4*wave.z, wave.x + .42*wave.y + .93*wave.z);
    slope += swell*.8 + wave.w * float2(-.14,.78);
    float flecks = 0.0;
    if (s.detail.x > 0.0 && sharp > .001) {
        float3 bands = float3(dot(x,float2(8.73,47.69)),dot(x,float2(-17.13,30.52)),
                              dot(x,float2(7.34,72.71)));
        float3 crests = sin(bands + float3(5.74,-4.37,6.87)*t + wave.yzx*2.03 + swell.x);
        slope += sharp * float2(.37*crests.x-.43*crests.y, .55*crests.y+.71*crests.x+.43*crests.z);
        flecks = sharp * (.84-.54*rain) * smoothstep(2.54,3.24,crests.x+.76*crests.y+wave.z+.67*wave.w);
    }
    // Short-lived rain impacts in a stationary, jittered grid.
    if (rain > .025 && s.detail.x >= 2.0 && sharp > .001) {
        float2 cell = floor(x*1.92);
        float3 seed = fract(float3(cell.xyx)*float3(.1031,.1030,.0973));
        seed += dot(seed,seed.yzx+33.33);
        float3 jitter = fract((seed.xxy+seed.yzz)*seed.zyx);
        float2 local = fract(x*1.92)-.5-(jitter.xy-.5)*.44;
        float age = min(1.0,fract(t*.89 + jitter.z)*1.96);
        float radius = length(local);
        float ring = (1.0-smoothstep(.0,.027,abs(radius-age*.27)))*(1.0-age)*smoothstep(.0,.16,age);
        slope += rain*sharp*ring*local*9.0;
        flecks += rain*sharp*ring*.63;
    }
    float roughness = .033 + .014*wind + .010*rain;
    float3 n = normalize(float3(slope.x*roughness,1.0,slope.y*roughness));
    float3 reflected = reflect(incident,n);
    float elevation = saturate(reflected.y);
    float facing = saturate(-dot(n,incident));
    float fresnel = .155 + .57*powr(1.0-facing,3.6);
    float3 zenith = mix(float3(.080,.132,.24),float3(.34,.73,.94),day);
    float3 mist = mix(float3(.20,.27,.37),float3(.91,.949,.93),day);
    float3 sky = mix(mist,zenith,elevation*(.35+.65*clear));
    sky += s.detail.w * float3(.15,.01,-.14) * (1.0-elevation);
    if (s.sky.w>0)
        sky = mix(sky,mix(float3(.157,.21,.308),float3(.59,.705,.797),day),.78*(1.-clear));
    sky = mix(base*.67,sky,s.ambience.w);
    float3 reflection = reflectedShore(uv,distance,reflected,sky,scene,depth,s);
    float broad = .028*(swell.x+swell.y)+.018*(wave.x+wave.y)+.021*slope.y;
    float3 deep = base * (float3(.56,.78,.88)+broad);
    float3 surface = mix(deep,reflection,fresnel);
    float sun = saturate(dot(reflected,s.sun.xyz));
    float sheen = .135*powr(sun,24.0) + .59*powr(sun,256.0);
    float light = (.21+.79*day) * (1.0-.88*blocked);
    surface += light * (.47*flecks*float3(.71,.98,1.0) +
                         clear*sheen*float3(1.0,.98-.14*s.detail.w,.84-.21*s.detail.w));
    return surface;
}

// Screen rectangles come from a short list of real ground contacts.
// Reconstruct the visible position from depth. Working in ground metres
// lets a moving camera, slope or cutout change without sliding a print.
struct ImprintOut {
    float4 position [[position]];
    float2 screen;
    float4 point [[flat]], slope [[flat]], form [[flat]];
};
vertex ImprintOut impressionV(const device DFImpression *marks [[buffer(0)]],
                              uint corner [[vertex_id]],uint i [[instance_id]]) {
    DFImpression m = marks[i];
    float2 cornerXY = float2(corner&1,(corner>>1)&1)*2.-1.;
    float2 ndc = m.frame.xy + cornerXY*m.frame.zw;
    return {float4(ndc,0,1),ndc*.5+.5,m.point,m.slope,m.form};
}
static inline float treadShape(float2 q) {
    // A wider toe, a narrow arch and a separate rounded heel.
    float2 toe = (q-float2(.005,.059))*float2(1, .72);
    float sole = length(toe)-.079;
    float2 heel = abs(q-float2(0,-.098))-float2(.039,.025);
    float base = length(max(heel,0.))+min(max(heel.x,heel.y),0.)-.028;
    return min(sole,base);
}
fragment half4 impressionF(ImprintOut in [[stage_in]], constant DFLighting &s [[buffer(1)]],
                           texture2d<float> scene [[texture(0)]], depth2d<float> depth [[texture(1)]]) {
    float2 size = float2(depth.get_width(),depth.get_height());
    float2 uv = (floor(in.screen*size)+.5)/size;
    float z = cameraDepth(depth.sample(depthPoint,uv,level(0)),s);
    float3 delta = s.eye.xyz-in.point.xyz+viewRay(uv,s)*z;
    float height = abs(delta.y-dot(delta.xz,in.slope.zw));
    float visibility = 1.-smoothstep(.018,.076,height);
    if (visibility<=0) discard_fragment();
    float2 q = float2(dot(delta.xz,float2(in.slope.y,-in.slope.x)),dot(delta.xz,in.slope.xy));
    float px = max(.0016,z*length(s.up.xyz)*2.52/size.y);
    float4 ground = scene.sample(depthPoint,uv,level(0));
    int tag = int(ground.a*255.+.5);
    float gain = visibility*in.point.w;
    float day = .52+.48*s.ambience.x;
    if (int(in.form.x)==DFWetStep) {
        if (tag!=DFWetRoad && tag!=DFWaterSurface) discard_fragment();
        // Two crests behind a splash. The leading lip catches the sky.
        float t = in.form.y;
        float radius = length(q);
        float wave = radius-(in.form.w-.054);
        float band = .012+.012*t+px;
        float edge = 1.-smoothstep(.0,band,abs(wave));
        float echo = 1.-smoothstep(.0,band,abs(wave+.092));
        float arc = saturate(.71+.38*sin(atan2(q.y,q.x)*3.4+t*2.17));
        float bright = smoothstep(-band*.38,band*.24,wave);
        float3 sky = mix(float3(.113,.194,.237),float3(.804,.901,1.),bright);
        return half4(half3(sky*day),half(gain*arc*(.814*edge+.34*echo)*(1.-t)*saturate(t*14.)));
    }
    if (tag!=DFEarthSurface) discard_fragment();
    q.x *= in.form.z;
    float d = treadShape(q);
    float fill = 1.-smoothstep(-px,px,d);
    float rim = 1.-smoothstep(px,.014+px,abs(d-.006));
    float toes = q.y-.46*abs(q.x);
    float grip = .5+.5*cos(toes*137.);
    float relief = smoothstep(.28,.8,grip)*(1.-smoothstep(.004,.017,px));
    float light = smoothstep(-.013,.009,d-treadShape(q+float2(.008,.009)));
    float3 snow = mix(float3(.316,.436,.645),float3(.494,.638,.833),relief);
    snow = mix(snow,mix(float3(.322,.475,.646),float3(1.,.995,.932),light),rim);
    // The snow pass has exposed ochre tracks. Use the visible paint
    // under every tread so a mark can cross the edge of a snow bank.
    float powder = smoothstep(-.115,.046,ground.b-ground.r);
    float3 gravel = ground.rgb*mix(.57,.723,relief)+.041*light*rim;
    float3 color = mix(gravel,snow*day,powder);
    float alpha = max((.34+.46*powder)*rim,.648*fill);
    return half4(half3(color),half(gain*alpha));
}

// Particle coverage is resolved by the fixed-function blend unit
// over the lit scene. Keep the depth test soft at a plume's intersection
// with a chimney, roof, hand or branch.
struct ParticleOut {
    float4 position [[position]];
    float2 corner;
    float2 screen;
    half4 tint [[flat]];
    float4 shape [[flat]];
};
vertex ParticleOut particleV(const device DFParticle *sprites [[buffer(0)]],
                             uint cornerIndex [[vertex_id]], uint index [[instance_id]]) {
    DFParticle p = sprites[index];
    float2 corner = float2(cornerIndex & 1, (cornerIndex>>1)&1)*2.0-1.0;
    float2 ndc = p.frame.xy + (p.axis.xy*corner.x + p.axis.zw*corner.y)*p.frame.zw;
    return {float4(ndc,0,1),corner,.5+.5*ndc,half4(p.tint),p.shape};
}
static inline float archMask(float2 p, float4 aperture, float soft, float rise);
static inline float3 paneLight(float2 q, float soft, int pane, constant DFLighting &s);
fragment half4 particleF(ParticleOut in [[stage_in]], constant DFLighting &s [[buffer(1)]],
                         depth2d<float> depth [[texture(1)]],
                         depth2d<float> west [[texture(2)]], depth2d<float> east [[texture(4)]],
                         texture2d<half> grain [[texture(3)]], sampler tile [[sampler(3)]]) {
    float scene = cameraDepth(depth.sample(depthPoint,in.screen,level(0)),s);
    float z = in.shape.x, radius = in.shape.y;
    float softness = smoothstep(-.16f,.44f,(scene-z)/radius);
    if (softness <= 0.0) discard_fragment();
    int kind = int(in.shape.w);
    float2 p = in.corner;
    float phase = in.shape.z;
    float r2 = dot(p,p);
    float mask;
    half3 tint = in.tint.rgb;
    if (kind == DFRain) {
        float taper = smoothstep(-1.,-.68,p.y)*(1.-smoothstep(-.63,1.,p.y));
        mask = taper*(1.-smoothstep(.12,.96,abs(p.x)));
    } else if (kind == DFSnow) {
        // Minimum distance to three crossing spines, without angular
        // discontinuities as the crystal rotates through the wind.
        float2 a = abs(p);
        float d = min(a.x,abs(.5*a.x-.8660254*a.y));
        float core = 1.-smoothstep(.08,.69,r2);
        float branches = (1.-smoothstep(.044,.17,d))*(1.-smoothstep(.55,.98,r2));
        float crystal = mix(.84*core,branches+.43*core,.29+.68*phase);
        mask = saturate(crystal+.17*(1.-smoothstep(.15,1.,r2)));
        mask = mix(mask,.63*core,1.-smoothstep(.9,2.3,z));
    } else if (kind == DFSplash) {
        float2 q = float2(abs(p.x)-.77*phase,p.y+.39-3.98*phase*(1.-phase));
        float spray = 1.-smoothstep(.07,.278,length(q*float2(1,.73)));
        float ring = length(float2(p.x,(p.y+.38)*3));
        float ripple = 1.-smoothstep(.04,.21,abs(ring-.21-.66*phase));
        mask = max(ripple,spray);
    } else if (kind==DFGrain || kind==DFClod || kind==DFFlake) {
        float facet = max(abs(p.x)+.32*abs(p.y),abs(p.y)+.27*abs(p.x));
        if (kind==DFClod) facet = abs(p.x+.31*p.y*p.y)+.83*abs(p.y);
        mask = 1.-smoothstep(.45,.96,facet);
        tint *= half(.94+.22*p.x-.23*p.y);
        if (kind==DFFlake) mask = .76*mask+.24*saturate(1.-r2);
    } else if (kind == DFWindowDust) {
        // The second layer sees the inside of the glass. The camera
        // depth above masks the foreground independently of sunlight.
        float3 at=s.eye.xyz+viewRay(in.screen,s)*z;
        float3 q=lightPosition(at,s.shadow[1]);
        float2 uv=q.xy*float2(.5,-.5)+.5;
        float2 glass=q.xy*s.shadow[1].scale.z;
        int pane=int(phase);
        float open=archMask(glass,s.arch[pane],.071,s.shaft.w);
        float lit=east.sample_compare(shadowCompare,uv,q.z,level(0));
        float3 dye=paneLight(glass,.043,pane,s);
        float3 hue=dye/max(.15,max(dye.x,max(dye.y,dye.z)));
        tint=half3(.19+.81*hue);
        mask=open*lit*saturate(dot(dye,float3(1.36)))*saturate(1.-r2)*saturate(1.-r2);
    } else if (kind == DFDust) {
        float3 at = s.eye.xyz+viewRay(in.screen,s)*z;
        float3 q = lightPosition(at,s.shadow[int(phase)]);
        float2 uv = q.xy*float2(.5,-.5)+.5;
        float lit = phase < .5 ? west.sample_compare(shadowCompare,uv,q.z,level(0))
                                : east.sample_compare(shadowCompare,uv,q.z,level(0));
        mask = lit*saturate(1.-r2)*saturate(1.-r2);
    } else if (kind == DFSteam) {
        // Bending the center line keeps the wisps narrow at the spout.
        // Spread the edges gradually as the air above the pot cools.
        float u = p.x + phase*(.37*p.y*p.y-.105);
        float radius2 = u*u*(1.52-.45*p.y)+p.y*p.y;
        mask = saturate(1.-radius2);
        mask *= mask*saturate((1.-r2)*2.7);
    } else if (kind == DFSmoke) {
        // Eddies are sampled in the puff's own moving coordinates.
        float2 uv = p*.138 + float2(.31*phase,-.27*phase);
        float coarse = float(grain.sample(tile,uv,level(3.0)).g)-.5;
        float fine = float(grain.sample(tile,uv*1.86,level(1.5)).g)-.5;
        float density = .77-r2 + coarse*3.18 + fine*.91;
        mask = smoothstep(.0,.76,density)*saturate(1-r2);
        tint *= half(.98+.16*p.y+coarse*.9);
    } else if (kind == DFHalo) {
        mask = exp2(-6.7*r2)*saturate(1-r2);
    } else if (kind == DFFire) {
        float h = .5+.5*p.y;
        p.x += .25*h*sin(7*h+phase*3.3);
        float radial = length(float2(p.x*(.87+h*h*.93),p.y));
        float taper = smoothstep(-1.f,-.6f,in.corner.y);
        mask = (1-smoothstep(.35f,.99f,radial))*taper;
        float hot = saturate((1.04-radial)*1.54-.76*h);
        tint = mix(tint,half3(1.0h,.975h,.60h),half(hot));
    } else {
        mask = max(0.f,1.f-r2);
        mask *= mask;
    }
    return half4(tint,in.tint.a*half(softness*mask));
}

// Project the segment between a visible surface and a local light.
// Only nearby blockers should shadow a lamp. A remote object in front
// of the segment is an occluder for the camera, not for the flame.
static inline float localVisibility(float2 uv, float distance, float3 delta,
                                    float lightDepth, float radius,
                                    depth2d<float> depth, constant DFLighting &s) {
    float dz = lightDepth-distance;
    float2 step = screenOffset(delta,dz,s);
    int samples = s.detail.x>2 ? 4 : 2;
    float shade = 0.0;
    for (int j=1; j<=samples; ++j) {
        float t = float(j)/float(samples+1);
        float z = distance+t*dz;
        if (z <= .29) break;
        float2 coord = (uv*distance+step*t)/z;
        if (any(coord<=.0) || any(coord>=1.)) break;
        float surface = cameraDepth(depth.sample(depthPoint,coord,level(0)),s);
        float gap = z-surface;
        shade = max(shade,smoothstep(.048f,.19f,gap)*(1-smoothstep(.65f,1.f,gap/radius)));
    }
    return 1-.82*shade;
}

// The camera depth test can see moving limbs and doors, but loses a
// chair or column behind the eye. Test the same light segment against
// the room's stationary surfaces. Each height layer is independently
// filtered in XZ, then interpolated through height above the local floor.
static inline float roomBlock(float3 p, float2 shape, texture2d<half> field,
                              constant DFLighting &s) {
    float height=p.y-clamp(dot(p.xz,s.grade.xy)+s.grade.z,0.f,s.grade.w);
    float z=(height-.083)*(100.f/float(DFRoomSliceCm))-.5;
    float2 uv=p.xz*s.floorField.xy+.5;
    if (z<=-1. || z>=DFRoomLevels || any(uv<0.) || any(uv>1.)) return 0.;
    // One gather returns all eight height bands in four adjacent columns.
    // The first pair spans y+1 and the last pair y, in reverse order.
    constexpr sampler nearest(coord::normalized,address::clamp_to_edge,filter::nearest);
    ushort4 bits=ushort4(field.gather(nearest,uv)*255.h+.5h);
    ushort layer=ushort(clamp(floor(z),0.f,float(DFRoomLevels-1)));
    ushort4 slab=bits>>layer;
    half4 low=half4(slab&1);
    half4 high=half4((slab>>1)&1);
    half4 coverage=mix(low,high,half(saturate(z-float(layer))));
    half2 f=half2(fract(uv*shape-.5));
    half2 pair=mix(coverage.wx,coverage.zy,f.x);
    return float(mix(pair.x,pair.y,f.y))*saturate(z+1.);
}
static inline float roomLamp(float3 p,float3 n,float3 delta,float d2,
                             texture2d<half> field,constant DFLighting &s) {
    if (d2<.16) return 1.;
    float2 shape=float2(field.get_width(),field.get_height());
    // Start in front of the receiving surface and stop short of the
    // wick, particularly for lights inside glass or a wrought cage.
    float bias=s.floorField.w;
    float3 start=p+bias*n;
    float3 span=delta-bias*n;
    float reach=saturate((length(span)-.37)*1.81);
    if (reach<=0.) return 1.;
    int count=s.detail.x>2 ? 5 : 3;
    float3 step=span/float(count+1);
    float block=0.;
    for (int i=1;i<=count;++i)
        block=max(block,roomBlock(start+step*float(i),shape,field,s));
    return 1.-.81*reach*smoothstep(.075,.92,block);
}

static inline float3 bounce(float3 color, float3 p, float3 normal, float2 uv,
                            float distance, depth2d<float> depth, texture2d<half> field,
                            constant DFLighting &s, float4 sheen) {
    float3 energy = 0, shine = 0;
    for (int i=0; i<int(s.local.x); ++i) {
        DFLocalLight light = s.lights[i];
        float3 delta = light.center.xyz-p;
        float d2 = dot(delta,delta)+.0001;
        float relative = d2*light.center.w;
        bool polished = sheen.w > 0. && relative < 4.;
        if (relative >= 1 && !polished) continue;
        float facing = saturate(dot(normal,delta)*rsqrt(d2));
        float edge = saturate(1-relative);
        float falloff = edge*edge/(1+5*relative);
        float exposure = (.125+.875*facing)*falloff;
        float gleam = 0;
        if (polished && facing>0.) {
            // The image of a lamp reaches beyond its pool of diffuse
            // light. Share the blocker test with the diffuse component.
            float angle = saturate(dot(sheen.xyz,delta)*rsqrt(d2));
            float reach = 1.-.25*relative;
            float lobe = angle*angle;
            lobe *= lobe;
            lobe *= lobe;
            lobe *= lobe;
            gleam = 1.18*sheen.w*lobe*lobe*reach*reach/(1.+.64*relative);
        }
        if (s.detail.x>=2 && max(exposure,gleam)>.012) {
            float open = localVisibility(uv,distance,delta,light.tint.w,
                                         rsqrt(light.center.w),depth,s);
            // The strongest extra obstruction is bounded by the .19
            // indirect floor in roomLamp. Avoid a volume trace when it
            // cannot change any channel by even one level in the target.
            if (s.floorField.w>0.) {
                float3 bound=((.077+color*.96)*exposure+gleam)*light.tint.rgb;
                if (max(bound.r,max(bound.g,bound.b))*(open-.19)>1./255.)
                    open=min(open,roomLamp(p,normal,delta,d2,field,s));
            }
            exposure *= open;
            gleam *= open;
        }
        energy += exposure*light.tint.rgb;
        shine += gleam*light.tint.rgb;
    }
    return color + (.077+color*.96)*energy + shine;
}

// View-dependent highlights move across the actual posed facets. Preserve
// the dye under the highlight and keep the shape legible out of sunlight.
static inline float3 finishGear(int tag, float3 color, float3 normal, float3 view,
                                float blocked, constant DFLighting &s) {
    float3 eye = -normalize(view);
    float rim = 1-saturate(dot(eye,normal));
    float3 mirrored = reflect(-eye,normal);
    float sun = saturate(dot(mirrored,s.sun.xyz));
    float brightness = mix(.64,.34+.66*s.ambience.x,s.ambience.w);
    float key = brightness*(1-.8*blocked)*(1-.61*s.ambience.y);
    float sky = smoothstep(-.24,.67,mirrored.y);
    float wet = s.ambience.w*s.ambience.z;
    float3 day = float3(.98,.96,.91);
    float3 fill = mix(float3(.77,.65,.71),float3(.66,.83,1),sky);
    if (tag >= DFSteel) {
        // A bright upper hemisphere and a narrow reflection along the
        // horizon help a turning blade read against both grass and sky.
        float horizon = 1-smoothstep(.02,.22,abs(mirrored.y-.23));
        float highlight = powr(sun,tag == DFJewel ? 38.f : 19.f);
        float3 metal = tag == DFBrass ? float3(1,.73,.33) : float3(.81,.92,1);
        if (tag == DFJewel) metal = mix(metal,color,.57);
        float energy = .052+.134*sky+.166*horizon+.15*rim*rim;
        return color*(.88+.13*sky) + metal*(energy*brightness*fill + .69*key*highlight);
    }
    if (tag == DFHair) {
        float sheen = .112*powr(sun,4.1) + (.046+.05*wet)*powr(sun,13.f);
        return color*(1+.14*rim*rim) + (key*sheen+.059*rim*rim*brightness)*mix(fill,color,.31);
    }
    if (tag == DFHide)
        return color*(1+.097*sky*rim) + day*key*(.105+.12*wet)*powr(sun,8.f);
    return color + (.049*fill+.18*color)*brightness*rim*rim +
           (.013+.069*wet)*key*day*powr(sun,3.f);
}

// The same camera-space ray query used by the rivers is short-circuited
// on dry gravel. Reflections fade on sloping roads and at puddle edges.
static inline float3 wetPath(float3 base, float3 p, float3 n, float3 view, float2 uv,
                             float distance, float blocked, texture2d<float> scene,
                             depth2d<float> depth, texture2d<half> fields, sampler tile,
                             constant DFLighting &s) {
    float level = smoothstep(.936,.996,n.y);
    if (level<.01) return base;
    float2 q = p.xz*float2(.097,.174);
    float2 hollows = float2(fields.sample(tile,q,metal::level(1.5f)).rg);
    float2 erosion = float2(fields.sample(tile,q*3.57,metal::level(2.f)).rg);
    float rain = s.ambience.z;
    float wetness = hollows.x + (hollows.y-.5)*.51 + (erosion.x-.5)*.4;
    float cover = smoothstep(.73-.18*rain,.816-.18*rain,wetness);
    float amount = level*rain*cover*(1.-smoothstep(11.,22.,distance));
    if (amount < .012) return base;
    float3 incident = normalize(view);
    float2 ripple = sin(p.xz*float2(25.6,19.78)+s.eye.w*float2(9.17,5.82)+erosion*7.);
    float2 gradient = n.xz*.17 + .016*ripple + .038*(erosion-.5);
    float3 normal = normalize(float3(gradient.x,1,gradient.y));
    float3 ray = reflect(incident,normal);
    float fresnel = powr(saturate(1.+dot(normal,incident)),2.2);
    float3 sky = mix(float3(.178,.24,.345),float3(.627,.723,.806),s.ambience.x);
    float3 reflection = reflectedShore(uv,distance,ray,sky,scene,depth,s);
    reflection *= (1.-.29*blocked);
    float3 puddle = mix(base*.85,reflection,.34+.53*fresnel);
    return mix(base,puddle,amount);
}

// Both shelters use the same old mill windows. Sample the valley through
// slightly uneven glass. Perspective belongs to the eye and the leaded
// border belongs to the pane, so they move independently as the player turns.
static inline float3 throughGlass(float3 p, float3 view, constant DFLighting &s,
                                 texture2d<half> ridges, texture2d<half> clouds, sampler tile) {
    float day = s.local.w, storm = s.ambience.y, warm = s.detail.w;
    bool door = p.z < 0;
    float2 square = door ? float2(abs(p.x)-.18, abs(p.y-2.134)-.1775)
                         : float2(abs(abs(p.x)-DFWindowX)-DFPaneOffset,
                                  p.y-DFWindowY-DFPanePitch*clamp(round((p.y-DFWindowY)/DFPanePitch),-1.,1.));
    float2 ratio = abs(square)/(door ? float2(.158,.1565) : float2(DFPaneHalfX,DFPaneHalfY));
    float edge = smoothstep(.86,1.,max(ratio.x,ratio.y));
    float3 ray = normalize(view);
    float up = ray.y;
    float horizon = 1.-smoothstep(.015,.57,up);
    float3 tint = mix(float3(.46,.727,.928),float3(1.,.936,.731),horizon);
    tint = mix(tint,float3(1.,.621,.35),warm*.56);
    float3 sky = mix(float3(.075,.135,.331)+.12*horizon,tint,day);
    sky = mix(sky,float3(.207,.235,.356)+day*float3(.465,.536,.525),storm*.8);
    if (s.detail.x >= 2.) {
        float2 wobble = float2(clouds.sample(tile,p.xy*.69,level(1.5)).rg)-.5;
        up += wobble.y*.026;
        float2 az = float2(.5+atan2(ray.x,ray.z)*.159154943+.003*wobble.x,
                            clamp(.61-1.28*up,.015,.985));
        float2 ridge = float2(ridges.sample(tile,az,level(1.35)).rg);
        float height = saturate(ridge.x/max(.001,ridge.y));
        float3 hills = mix(float3(.21,.325,.396),float3(.703,.762,.914),height);
        hills = mix(hills,float3(1,.967,.903),smoothstep(.77-.23*s.weather.w,.9,height));
        hills *= .28+.72*day;
        float2 cloudUV = ray.xz/max(.115,up+.044)*float2(.158,.188)-s.eye.w*float2(.0036,.00145);
        float cloud = float(clouds.sample(tile,cloudUV,level(1.5)).r);
        sky += float3(.21,.15,.09)*smoothstep(.52,.69,cloud)*day;
        sky = mix(sky,hills,ridge.y*.66);
        sky += float3(1.,.81,.49)*powr(saturate(dot(ray,s.sun.xyz)),12.)*day*(1.-storm)*.6;
        sky += .062*wobble.x;
    }
    float reflection = smoothstep(.83,.96,abs(ratio.x-.26*ratio.y));
    float3 glass = sky+day*float3(.069,.068,.043)+float3(.032,.035,.04);
    return glass*(1.-.23*edge)+float3(1.,.807,.491)*(.127*reflection+.044*(1.-day));
}

static inline float leadedOpening(float2 offset, float soft) {
    float2 q = float2(abs(offset.x)-DFPaneOffset,
                      offset.y-DFPanePitch*clamp(round(offset.y/DFPanePitch),-1.,1.));
    float2 d = abs(q)-float2(DFPaneHalfX,DFPaneHalfY);
    return 1.-smoothstep(-soft,soft,max(d.x,d.y));
}

static inline float paneLight(float3 p, float3 n, float facing, depth2d<float> west,
                               depth2d<float> east, constant DFLighting &s) {
    if (facing <= 0. || p.z > DFWindowZ) return 0;
    float3 light = lightPosition(p,s.shadow[0]);
    bool left = light.x*s.shadow[0].scale.z < DFWindowX;
    if (!left) light = lightPosition(p,s.shadow[1]);
    float2 metric = light.xy*s.shadow[0].scale.z;
    if (abs(metric.x) > .81 || abs(metric.y) > 1.2) return 0;
    float openness = leadedOpening(metric,.012+.091*light.z);
    if (openness <= 0.) return 0;
    float shade = left ? shadowTent(light,n,facing,west,s.shadow[0])
                       : shadowTent(light,n,facing,east,s.shadow[1]);
    return openness*(1.-shade)*facing;
}

// Clip the eye-to-surface segment against the actual window shaft first.
// Only its short in-beam interval needs visibility samples. Furniture,
// the player and the sill all use the same shadow depth as the receiver.
static inline float airborne(float3 p, float3 eye, depth2d<float> lightMap,
                             constant DFShadowView &window, int taps) {
    float3 origin = lightPosition(eye,window);
    float3 ray = lightPosition(p,window)-origin;
    float3 inv = 1./(select(float3(.000001),ray,abs(ray)>.000001));
    float2 extent = float2(.735,1.119)/window.scale.z;
    float3 a = (float3(-extent,0.)-origin)*inv, b = (float3(extent,.93)-origin)*inv;
    float3 far = max(a,b), near = min(a,b);
    float lo = max(0.,max(max(near.x,near.y),near.z));
    float hi = min(1.,min(min(far.x,far.y),far.z));
    if (lo >= hi) return 0;
    float step = (hi-lo)/float(taps);
    float3 q = origin + ray*(lo+.5*step);
    float sum = 0;
    for (int k=0; k<taps; ++k, q+=ray*step) {
        float2 uv = q.xy*float2(.5,-.5)+.5;
        float lit = lightMap.sample_compare(shadowCompare,uv,q.z,level(0));
        float density = leadedOpening(q.xy*window.scale.z,.155);
        sum += lit*density*saturate(1.-1.59*q.z);
    }
    return step*sum;
}
// A thin slip of enamel with a brighter edge at grazing angles. Let
// bounce() share the lamp's color, range and occlusion with the body.
static inline float4 glazeReflection(float3 view,float3 n,float distance) {
    float3 ray=normalize(view);
    float edge=saturate(1.+dot(ray,n));
    float strength=(.32+.26*edge*edge)*(1.-smoothstep(9.,16.,distance));
    return float4(reflect(ray,n),strength);
}

static inline float3 shelterLight(float3 color, float3 p, float3 n, float3 view, bool glazed,
                                 depth2d<float> west, depth2d<float> east,
                                 constant DFLighting &s) {
    float direct = s.sun.w;
    float3 room = color * mix(float3(.635,.675,.859),float3(.857,.879,.955),s.local.w);
    if (direct <= 0.) return room;
    float nl = saturate(dot(s.sun.xyz,n));
    float light = paneLight(p,n,nl,west,east,s);
    float3 sun = mix(float3(1.,.851,.582),float3(1.,.612,.311),s.detail.w);
    float3 along = normalize(view);
    float sheen = powr(saturate(dot(reflect(along,n),s.sun.xyz)),14.);
    // A high, narrow reflection can only appear inside the window beam.
    float porcelain = glazed ? .58*sheen*sheen : 0.;
    float3 lit = (color*.44+(.41+.23*sheen+porcelain)) * light;
    int taps = s.detail.x>2.5 ? 5 : 3;
    float air = airborne(p,s.eye.xyz,west,s.shadow[0],taps) + airborne(p,s.eye.xyz,east,s.shadow[1],taps);
    float shaft = air*length(view)*(.051+.108*powr(saturate(dot(along,s.sun.xyz)),3.));
    return room + (lit+shaft)*direct*sun*(1.-.47*saturate(room));
}

// Keep the shelter's oblique shadows and volumetric beam out of the
// field shader. This variant needs neither open-air reflections nor fog.
// A soft exposure term for indirect floor light. The two radii were
// integrated at room build time. Keep the camera's fine contact shadow
// and the directional lighting for moving hands and feet. The window
// beams, local lights and emitted highlights are added afterwards.
static inline float roomVisibility(float3 p,float3 normal,constant DFLighting &s,
                                   texture2d<half> field) {
    float ramp=dot(p.xz,s.grade.xy)+s.grade.z;
    p.y-=clamp(ramp,0.f,s.grade.w);
    if (s.floorField.z<=0. || p.y>.39 || p.y<-.28) return 1.;
    constexpr sampler linear(coord::normalized, address::clamp_to_edge, filter::linear);
    float2 uv=(p.xz+.064*normal.xz)*s.floorField.xy+.5;
    if (any(uv<0.) || any(uv>1.)) return 1.;
    float blocked=float(field.sample(linear,uv,level(0)).r);
    float floor=smoothstep(-.28,-.05,p.y)*(1.-smoothstep(.028,.39,p.y));
    return 1.-s.floorField.z*floor*blocked*mix(.56,1.,saturate(normal.y));
}

// Flagstones in Osier are cut in rows of fifteen by twenty. Pooling
// follows the stone grain, with a wet bevel at the edge of each slab.
// Filter the joints in metres so they stay put when the lens changes.
static inline float tideStone(thread float3 &paint,thread float3 &n,float3 p,float3 view,
                              float distance,float pixel,texture2d<half> strata,sampler tile) {
    float2 span=float2(2.133,2.2);
    float2 stone=(p.xz+float2(14.93,20.9))/span;
    float2 q=(fract(stone+.5)-.5)*span;
    float2 bounds=float2(1.05,1.08)-abs(q);
    float edge=min(bounds.x,bounds.y);
    float facing=saturate(dot(-normalize(view),n));
    float footprint=pixel*distance/max(.21,facing);
    float mip=log2(max(1.,footprint*142.));
    float4 salt=float4(strata.sample(tile,p.xz*.139,level(mip)))-128./255.;
    float lip=edge-.018*salt.g;
    float wet=1.-smoothstep(.0,.71,lip+1.9*salt.r);
    float weather=smoothstep(-.115,.125,1.61*salt.r-.54*salt.g+.057*salt.b);
    wet=max(wet,.91*weather);
    wet=mix(wet*.47,wet,smoothstep(-14.1,-12.5,p.z));
    float bevel=1.-smoothstep(.009-footprint,.059+footprint,lip);
    float2 side=bounds.x<bounds.y ? float2(sign(q.x),0.) : float2(0.,sign(q.y));
    n=normalize(n+float3(side.x,0,side.y)*bevel*.33);
    paint*=1.-float3(.251,.169,.104)*wet-.21*bevel;
    paint+=float3(.008,.021,.022)*weather*(1.-bevel);
    return wet;
}

// A short reflection of the room on polished floors. Project with
// the off-centre lens of the primary view. Accept objects above
// the receiving plane and fade out near the image boundary.
static inline float3 reflectedFloor(float3 base, float2 uv, float3 view, float distance,
                                 float3 n, int tag, texture2d<float> scene,
                                 depth2d<float> depth, sampler smp, constant DFLighting &s,
                                 thread float4 &sheen,float wet) {
    if (s.detail.x<2 || distance>=17.) return base;
    float3 p=view+s.eye.xyz;
    float ramp=dot(p.xz,s.grade.xy)+s.grade.z;
    float y=p.y-clamp(ramp,0.f,s.grade.w);
    if (y<-.36 || y>.05) return base;
    float3 plane=float3(0,1,0);
    if (ramp>0 && ramp<s.grade.w) plane=normalize(float3(-s.grade.x,1,-s.grade.y));
    if (dot(n,plane)<.93 || dot(view,plane)>-.08) return base;
    bool marble=tag==DFMarbleFloor, stone=tag==DFSlateFloor;
    if (!marble && !stone && tag!=DFParquet && tag!=DFFloor) return base;
    float strength=marble ? .34 : stone ? .135+.267*wet : .091;
    float3 polish=normalize(mix(plane,n,marble ? .44 : .16));
    float3 ray=reflect(normalize(view),polish);
    float cosine=dot(ray,plane);
    if (cosine<.03) return base;
    float fresnel=.52+.68*(1.-saturate(cosine));
    float reach=1.-smoothstep(9.,17.,distance);
    sheen=float4(ray,strength*fresnel*reach);
    float3 ahead=normalize(cross(s.right.xyz,s.up.xyz));
    float dz=dot(ray,ahead);
    float2 screen=screenOffset(ray,dz,s);
    bool ultra=s.detail.x>=3;
    int count=ultra ? 10 : 7;
    float stride=.058+.023*distance;
    float t=stride;
    for (int i=0;i<count;++i) {
        float z=distance+t*dz;
        if (z<.24) break;
        float2 q=(uv*distance+screen*t)/z;
        float edge=.5-max(abs(q.x-.5),abs(q.y-.5));
        if (edge<=0.) break;
        float found=cameraDepth(depth.sample(depthPoint,q,level(0)),s);
        if (found<z) {
            // Bracket the first crossing. A foreground silhouette that
            // overshoots the whole interval cannot be our reflection.
            float span=z-found;
            if (span>.22+stride) break;
            float width=stride;
            for (int k=0;k<2;++k) {
                width*=.5;
                float r=t-width;
                float mid=distance+r*dz;
                float2 m=(uv*distance+screen*r)/max(.24,mid);
                float other=cameraDepth(depth.sample(depthPoint,m,level(0)),s);
                if (other<mid) {
                    t=r;
                    found=other;
                    span=mid-other;
                }
            }
            // A straight wall can be between samples. Resolve its depth
            // within the last bracket to avoid steps along the reflection.
            float at=t-clamp(span/max(.07,dz),0.,width);
            q=(uv*distance+screen*at)/max(.24,distance+at*dz);
            float confidence=1.-smoothstep(.024+width,.104+width*1.56,span);
            float lift=dot(found*viewRay(q,s)-view,plane);
            float fade=confidence*smoothstep(.004,.066,lift)*smoothstep(.0,.065,edge);
            fade*=1.-smoothstep(1.8,6.8,t);
            if (fade<=0.) break;
            // A rough reflection spreads with the object's height.
            float blur=(marble ? .0032 : .0073-.0031*wet)*min(1.,lift);
            float2 skew=float2(blur,.29*blur);
            float3 hit=scene.sample(smp,q,level(0)).rgb*.46;
            hit+=scene.sample(smp,q+skew,level(0)).rgb*.27;
            hit+=scene.sample(smp,q-skew,level(0)).rgb*.27;
            return mix(base,hit*(.77+.4*base),fade*sheen.w);
        }
        stride*=ultra ? 1.39 : 1.74;
        t+=stride;
    }
    return base;
}

// On the hearth rug the eye is 3.3 m from the sitter. Keep the front
// floor, tips of beating wings and the whole turning animal in focus.
// Reject near taps so a pale coat cannot bleed onto a dark wall.
static inline half3 hearthFocus(half3 color,float2 uv,float2 size,float blur,
                               texture2d<float> scene,depth2d<float> depth,
                               sampler smp,constant DFLighting &s) {
    if (blur<=0 || s.detail.x<2) return color;
    constexpr float2 disk[]={{.264,.103},{-.367,.257},{.021,-.567},{.441,.492},
                             {-.757,-.104},{.692,-.465},{-.24,.873},{-.442,-.864}};
    float2 scale=blur*clamp(size.y*.005,2.2,8.)/size;
    half3 sum=color;
    half total=1;
    for (int k=0;k<8;++k) {
        float2 q=uv+scale*disk[k];
        half w=half(smoothstep(4.12,4.65,cameraDepth(depth.sample(depthPoint,q,level(0)),s)));
        sum+=w*half3(scene.sample(smp,q,level(0)).rgb);
        total+=w;
    }
    return mix(color,sum/total,half(blur));
}

fragment half4 shelterF(QOut in [[stage_in]], texture2d<float> scene [[texture(0)]],
                        depth2d<float> depth [[texture(1)]], depth2d<float> west [[texture(2)]],
                        depth2d<float> east [[texture(3)]], texture2d<half> clouds [[texture(4)]],
                        texture2d<half> ridges [[texture(5)]], sampler tile [[sampler(4)]],
                        texture2d<half> field [[texture(6)]], texture2d<half> blockers [[texture(7)]],
                        sampler smp [[sampler(0)]], constant DFLighting &s [[buffer(1)]]) {
    float2 size = float2(depth.get_width(),depth.get_height());
    float2 uv = (floor(in.uv*size)+.5)/size;
    float z = depth.sample(depthPoint,uv,level(0));
    half4 source = half4(scene.sample(smp,in.uv,level(0)));
    half3 color = edgeFilter(in.uv,source.rgb,scene,smp);
    if (z >= .999995 || source.a <= .03h) return half4(color,1);
    float distance = cameraDepth(z,s);
    float3 ray = viewRay(uv,s), view = ray*distance, p = view+s.eye.xyz;
    int tag = int(scene.sample(depthPoint,uv,level(0)).a*255.+.5);
    bool sitting=s.local.z>1.5;
    float blur=sitting ? smoothstep(4.12,6.25,distance) : 0.;
    if (tag==DFLeadedGlass) {
        half3 viewOut=half3(throughGlass(p,view,s,ridges,clouds,tile));
        return half4(viewOut*(1.h-.35h*half(blur)),1);
    }
    if (sitting) color=hearthFocus(color,uv,size,blur,scene,depth,smp,s);
    float3 n = surfaceNormal(uv,distance,ray,depth,s);
    float occ = s.detail.x>=2 ? contactShade(uv,view,n,distance,depth,s) : 0;
    float3 graded = float3(color)*(1.-occ)*(.965+.047*n.y);
    float4 sheen=0;
    graded = reflectedFloor(graded,uv,view,distance,n,tag,scene,depth,smp,s,sheen,0.);
    graded *= roomVisibility(p,n,s,field);
    if (tag>=DFCloth && tag<=DFJewel)
        graded = finishGear(tag,graded,n,view,0,s);
    if (tag==DFGlaze) {
        sheen=glazeReflection(view,n,distance);
        // Broad, cool skylight above the shoulder of the jar. The
        // narrow warm reflection belongs to the real pane below.
        float sky=smoothstep(.06,.74,sheen.y)*sheen.w*s.local.w;
        graded+=float3(.21,.27,.32)*sky*(1.-.48*s.ambience.y);
    }
    graded = shelterLight(graded,p,n,view,tag==DFGlaze,west,east,s);
    if (s.local.x>0)
        graded = bounce(graded,p,n,uv,distance,depth,blockers,s,sheen);
    if (sitting) {
        float3 soft=mix(graded,float3(dot(graded,float3(.26,.65,.09))),.28);
        graded=mix(graded,soft*.68+float3(.025,.034,.056),blur);
    }
    return half4(mix(color,half3(graded),source.a),1);
}

static inline float archMask(float2 p, float4 aperture, float soft, float rise) {
    float2 offset=p-aperture.xy;
    if (rise<0.) {
        float radius=aperture.z;
        return 1.-smoothstep(-soft,soft,length(offset-float2(0.,radius))-radius);
    }
    float h=max(0.,offset.y-abs(aperture.w));
    float x=abs(offset.x);
    // The straight sided opening continues into a circular or a lancet head.
    float d=rise==0 ? max(x-aperture.z,offset.y-aperture.w) :
        aperture.w>0 ? length(float2(x,h))-aperture.z :
        max(x-aperture.z,length(float2(x+aperture.z*.345,h))-1.345*aperture.z);
    return 1.-smoothstep(-soft,soft,max(d,-offset.y));
}

// Clip the scattering integral separately for each shaft. Three samples
// across an opening can cover a narrow window many metres from the eye.
static inline float archDust(float3 origin, float3 ray, float3 inv,
                             float4 f, depth2d<float> map, constant DFLighting &s) {
    constant DFShadowView &w=s.shadow[1];
    float2 base=f.xy/w.scale.z;
    float side=(f.z+.035)/w.scale.z;
    float height=(abs(f.w)+f.z*max(0.,s.shaft.w))/w.scale.z;
    float3 a=(float3(base-float2(side,0.),0.)-origin)*inv;
    float3 b=(float3(base+float2(side,height),.79)-origin)*inv;
    float3 enter=min(a,b), leave=max(a,b);
    float lo=max(0.,max(enter.x,max(enter.y,enter.z)));
    float hi=min(1.,min(leave.x,min(leave.y,leave.z)));
    if (hi<=lo) return 0;
    int taps=s.detail.x>2 ? 6 : 3;
    float dt=(hi-lo)/taps;
    float3 q=origin+ray*(lo+.5*dt);
    float sum=0;
    for (int i=0;i<taps;++i,q+=ray*dt) {
        float2 uv=q.xy*float2(.5,-.5)+.5;
        float transmission=map.sample_compare(shadowCompare,uv,q.z,level(0));
        sum+=transmission*archMask(q.xy*w.scale.z,f,.115,s.shaft.w)*saturate(1.-q.z*1.52);
    }
    return sum*dt;
}

// Match the colored panes and lead strips in the choir. The local
// horizontal axis reverses on the opposite wall. A soft edge on either
// side of each strip keeps its silhouette stable as the light rotates.
static inline float3 paneLight(float2 q, float soft, int pane, constant DFLighting &s) {
    float4 glass=s.glass[pane];
    if (glass.w==0.) return glass.rgb;
    float4 opening=s.arch[pane];
    float2 size=float2(2.*opening.z/3.,opening.w/5.);
    float2 uv=(q-opening.xy)*float2(glass.w,1.)+float2(opening.z,0.);
    float2 tile=clamp(uv/size,float2(0.),float2(2.99999,4.99999));
    int column=int(tile.x),row=int(tile.y);
    int color=(row*2+column+row*column)%3;
    float2 edge=(.5-abs(fract(tile)-.5))*size;
    float strip=max(.035,soft);
    float lead=smoothstep(strip-soft,strip+soft,min(edge.x,edge.y));
    float3 transmission=s.dyes[pane][color].rgb;
    return mix(.19*glass.rgb,1.48*transmission,lead);
}

static inline float3 hallLighting(float3 color, float3 p, float3 n, float3 view, float distance,
                                  float material, float shadow, depth2d<float> wall,
                                  constant DFLighting &s) {
    float facing=saturate(dot(n,s.sun.xyz));
    float warmth=s.chamber.x;
    float3 key=float3(1.+.23*warmth,1.+.036*warmth,1.-.25*warmth);
    float glow=(1.-shadow)*facing;
    float3 toEye=-normalize(view);
    // Retain cool indirect light under a table or a raised arm. A
    // ceiling-facing floor receives more fill than the underside of a beam.
    float3 fill=float3(.823,.839,.907)+.042*n.y-.047*shadow;
    fill+=s.skyFill.rgb*(.76+.24*facing);
    fill-=s.air.w*float3(.129,.093,.056)*(.61+.39*shadow);
    color*=fill+key*(.133+(.134+.048*s.air.w)*glow);
    float3 reflection=reflect(-toEye,n);
    float rim=1.-saturate(dot(toEye,n));
    if (material>DFParquet-.45 && material<DFCarving+.45) {
        int kind=int(material+.5);
        float polished=kind==DFMetalwork ? .21 : kind==DFMarbleFloor ? .119 :
                       kind==DFParquet ? .064 : kind==DFSlateFloor ? .045 : .021;
        float gloss=powr(saturate(dot(reflection,s.sun.xyz)),kind==DFMetalwork ? 45. : 20.);
        color+=key*polished*(1.-shadow)*(gloss+.36*rim*rim);
    }
    if (s.chamber.z>0.) {
        constant DFShadowView &w=s.shadow[1];
        float3 pos=lightPosition(p,w);
        float nl=dot(n,s.shaft.xyz);
        if (nl>.0 && pos.z>.0 && pos.z<1.) {
            float2 q=pos.xy*w.scale.z;
            float soft=.013+.077*pos.z;
            float amount=0.;
            int pane=0;
            for (int i=0;i<int(s.chamber.z);++i) {
                float pass=archMask(q,s.arch[i],soft,s.shaft.w);
                if (pass>amount) { pane=i; amount=pass; }
            }
            if (amount>.0) {
                float3 transmitted=paneLight(q,soft,pane,s)*s.chamber.w;
                float open=1.-shadowTent(pos,n,nl,wall,w);
                float gloss=powr(saturate(dot(reflection,s.shaft.xyz)),21.);
                color+=transmitted*amount*open*(nl*(.126+.39*color)+.185*gloss);
            }
        }
        if (s.chamber.w>.19) {
            float3 origin=lightPosition(s.eye.xyz,w);
            float3 ray=pos-origin;
            float3 inv=1./select(float3(.000001),ray,abs(ray)>.000001);
            float total=0.;
            float3 dust=0.;
            for (int i=0;i<int(s.chamber.z);++i) {
                float d=archDust(origin,ray,inv,s.arch[i],wall,s);
                total+=d;
                dust+=s.glass[i].rgb*d;
            }
            // Limit total scatter before tinting to retain the hue in long shafts.
            float scatter=s.chamber.w*smoothstep(.19,.37,s.chamber.w);
            color+=scatter*dust*min(.132/max(.00001,total),length(view)*.033);
        }
    }
    float mist=smoothstep(4.,25.,distance)*s.chamber.y;
    return mix(color,s.air.rgb,mist);
}

// The peeled faces of a furrow carry coarse soil. A hayrick takes a much
// finer vertical comb. Use the stone sheet's filtered channels so neither
// layer needs a new texture or a high-frequency pattern on distant edges.
static inline float3 harvest(float3 color,thread float3 &n,float3 p,float3 view,
                             float distance,float pixel,bool straw,
                             texture2d<half> strata,sampler tile) {
    float3 across=straw ? float3(.88,.061,.59) : float3(.44,0.,.037);
    float3 along=straw ? float3(-.15,.26,.14) : float3(-.059,0.,.331);
    float grazing=max(.16,saturate(dot(n,-normalize(view))));
    float mip=log2(max(1.,pixel*distance*(straw ? 1060. : 470.)/grazing));
    float2 uv=float2(dot(across,p),dot(along,p));
    float4 grain=float4(strata.sample(tile,uv,level(mip)))-128./255.;
    float fade=1.-smoothstep(6.,26.,distance);
    float3 slope=grain.b*across+grain.a*along;
    n=normalize(n+(slope-n*dot(n,slope))*fade*(straw ? .63 : 1.28));
    float3 tint=straw ? float3(1.42,1.65,1.57) : float3(1.27,1.15,1.01);
    return color*(1.+fade*tint*(grain.r+.49*grain.g));
}

// The original triangle remains the receiver for shadow bias and horizon
// tests. Only the reflected light follows the grain. An explicit footprint
// keeps mip choice stable across polygon edges and divergent materials.
// Follow the slant of the shale across adjoining faces. A lighter
// treatment in the snow leaves tracks and the safe line distinct.
// Reuse the filtered mineral sheet already bound in the world pass.
static inline float3 outcrop(float3 color,thread float3 &n,float3 p,float3 view,
                             float distance,float pixel,float material,
                             texture2d<half> strata,sampler tile) {
    bool polish=material<DFShale-.5;
    bool snow=polish || material>DFWindSnow-.5;
    float3 across=snow ? float3(.18,0.,.071) : float3(.216,.046,.186);
    float3 along=snow ? float3(-.092,.09,.33) : float3(.077,-.398,.039);
    float2 uv=float2(dot(p,across),dot(p,along));
    float grazing=max(.18,saturate(dot(-normalize(view),n)));
    float mip=log2(max(1.,pixel*distance*(snow ? 336. : 428.)/grazing));
    float4 fleck=float4(strata.sample(tile,uv,level(mip)))-128./255.;
    float amount=1.-smoothstep(9.,30.,distance);
    float3 slope=fleck.b*across+fleck.a*along;
    n=normalize(n+(slope-n*dot(n,slope))*(amount*(snow ? .52 : 1.58)));
    float3 pigment=snow ? fleck.r*float3(.46,.43,.32)+fleck.g*.14 :
                          fleck.r*float3(1.39,1.28,1.13)+fleck.g*float3(.38,.33,.26);
    if (polish) {
        // Frost collects at the edge of the Corrie. Only the swept
        // middle picks up a passing sheen of reflected skylight.
        float2 basin=p.xz-float2(0.,4.);
        float ice=1.-smoothstep(46.,84.,dot(basin,basin)+13.*fleck.g);
        float rim=1.-saturate(dot(n,-normalize(view)));
        float shine=amount*ice*rim*rim*(.24+.09*fleck.r);
        color=mix(color,float3(.74,.89,.99),shine);
    }
    return color*(1.+amount*pigment);
}

static inline float3 chiseled(float3 color, thread float3 &n, float3 p, float3 view,
                              float distance, float pixel, int tag,
                              texture2d<half> strata, sampler tile) {
    bool wall=tag==DFVaultStone;
    bool metal=tag==DFMetalwork;
    bool marble=tag==DFMarbleFloor;
    float density=metal ? 1.28 : wall ? .41 : .293;
    float2 surface=p.xz;
    if (wall || metal) surface=float2(p.x+p.z,-p.y);
    float facing=saturate(dot(-normalize(view),n));
    float footprint=pixel*distance*density*1024./max(.22,facing);
    float mip=log2(max(1.,footprint));
    float4 relief=float4(strata.sample(tile,surface*density,level(mip)))-float(128./255.);
    float3 slope=float3(relief.b,0,relief.a);
    if (wall || metal) slope=float3(relief.b,-relief.a,relief.b);
    float reach=1.-smoothstep(12.,26.,distance);
    float amount=marble ? .087 : metal ? .27 : wall ? .42 : .54;
    n=normalize(n+slope*(amount*reach));
    float3 tint=marble ? relief.g*float3(1.69,1.42,1.31)+relief.r*.35 :
                metal ? relief.r*float3(.42,.64,.91)+relief.g*.29 :
                relief.r*float3(1.06,1.,.86)+relief.g*.21;
    return color*(1.+reach*tint);
}

fragment half4 compositeF(QOut in [[stage_in]], texture2d<float> scene [[texture(0)]],
                          depth2d<float> depth [[texture(1)]], depth2d<float> lightMap [[texture(2)]],
                          depth2d<float> landscape [[texture(3)]],
                          texture2d<half> fields [[texture(4)]], sampler tile [[sampler(4)]],
                          texture2d<half> strata [[texture(5)]],
                          texture2d<half> field [[texture(6)]], texture2d<half> blockers [[texture(7)]],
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
        float3 p = view + s.eye.xyz;
        // A filtered material ID could turn a silhouette into a different surface.
        float material = scene.sample(depthPoint,pixelCenter,level(0)).a * 255.0;
        if (s.chamber.y>0. && (abs(material-float(DFStainedGlass))<.45 ||
                              abs(material-float(DFBlownGlass))<.45)) {
            // The sky through the glass follows the room clock. The
            // leaded edges stay attached to the window as the eye moves.
            float rim=1.-abs(dot(n,normalize(view)));
            float sky=s.local.w*(1.-.31*s.ambience.y);
            float3 transmission=mix(float3(.55,.64,.83),float3(1.11,1.14,1.16),sky);
            float3 glass=float3(color)*transmission+float3(.084,.117,.183)*rim*rim;
            return half4(mix(half3(glass),half3(s.air.rgb),half(.59*s.chamber.y*smoothstep(4.,28.,distance))),1);
        }
        float3 geometric=n, paint=float3(color);
        if (s.detail.x>=2 && distance<26. && material>DFLoam-.45 && material<DFStraw+.45)
            paint=harvest(paint,n,p,view,distance,2.*length(s.up.xyz)/size.y,
                          material>DFStraw-.5,strata,tile);
        if (s.detail.x>=2 && distance<30. && material>DFPolishedIce-.45 && material<DFWindSnow+.45)
            paint=outcrop(paint,n,p,view,distance,2.*length(s.up.xyz)/size.y,
                          material,strata,tile);
        if (s.chamber.y>0. && s.detail.x>=2 && distance<26. &&
            material>DFSlateFloor-.45 && material<DFMetalwork+.45)
            paint=chiseled(paint,n,p,view,distance,2.*length(s.up.xyz)/size.y,
                           int(material+.5),strata,tile);
        float wet=0.;
        if (s.air.w>0. && s.detail.x>=2 && abs(material-float(DFSlateFloor))<.45 &&
            p.y<.024 && p.y>-.066 && geometric.y>.96 && distance<24.)
            wet=tideStone(paint,n,p,view,distance,2.*length(s.up.xyz)/size.y,strata,tile);
        float ndl = saturate(dot(n,s.sun.xyz));
        float blocked = s.sun.w > 0 ? occluded(p,geometric,lightMap,landscape,s) : 0;
        float cloudShade = 0;
        if (s.sky.w>0 && s.ambience.x>.07 && s.ambience.y<.94) {
            float2 slide = s.eye.w*float2(.0036,.00145);
            float2 tc = s.sky.xz/max(.115,s.sky.y+.044)*float2(.158,.188) + p.xz*.00039-slide;
            float2 front = float2(fields.sample(tile,tc,level(1)).rg);
            float density = front.x+(front.y-.5)*.29;
            float threshold = .53-.25*s.ambience.y;
            cloudShade = smoothstep(threshold,threshold+.15,density)*s.ambience.x*(1.-s.ambience.y);
        }
        float direct = (1.0 - blocked) * ndl*(1.-.42*cloudShade);
        float ambient = (s.detail.x >= 2 && distance < 24.0) ?
            contactShade(pixelCenter,view,geometric,distance,depth,s) * (1.0 - smoothstep(14.f,24.f,distance)) : 0;
        float outdoor = s.ambience.w, day = s.ambience.x, clear = 1.0 - s.ambience.y;
        float strength = mix(.13, (.13+.13*day)*(.38+.62*clear), outdoor);
        float3 keyColor = float3(1.065,1.0,.91) + s.detail.w * float3(.07,-.012,-.08);
        float sky = .5 + .5*n.y;
        float3 light = 1.0 + strength * (direct*keyColor - .37);
        light += (.035 * (sky-.48)) * float3(.70,.87,1.2);
        light -= blocked * s.sun.w * float3(.82,.63,.35)*(1.-.36*cloudShade);
        light -= cloudShade*float3(.053,.032,.014);
        float3 graded = paint*light*(1.0-ambient);
        if (abs(material-float(DFWaterSurface)) < .45 && view.y < 0.0) {
            graded = waterLight(graded,pixelCenter,p,view,distance,blocked,scene,depth,s);
        }
        else if (abs(material-float(DFWetRoad))<.45 && view.y<0.0) {
            graded = wetPath(graded,p,n,view,pixelCenter,distance,blocked,scene,depth,fields,tile,s);
        }
        else if (abs(material-float(DFCaseVelvet))<.45) {
            // Padded velvet in the display case. Keep the nap in object
            // space and limit the stitch density by the pixel footprint.
            float3 at=p-float3(-.341,.65,0);
            bool shelf=abs(n.y)>.7;
            float2 uv=shelf ? at.xz : p.xy-float2(-.85,.83);
            float radius=length(uv);
            float pool=1.-smoothstep(.8,5.8,radius);
            float seam=exp2(-14.*abs(p.z-1.27));
            float edge=exp2(-9.*max(0.,p.y));
            float contact=shelf ? exp2(-9.*max(0.,radius-.69)) : edge;
            float fiber=0;
            if (s.detail.x>0.) {
                float pitch=min(62.,size.y*.096);
                float2 threads=sin(float2(uv.x+uv.y,uv.x-uv.y)*pitch);
                fiber=.028*threads.x*threads.y;
            }
            float sheen=powr(1.-saturate(-dot(n,normalize(view))),3.);
            graded*=.62+.53*pool+fiber-.22*contact-.12*(shelf ? seam : edge);
            graded+=float3(.055,.066,.091)*sheen*pool;
        }
        else if (material >= DFCloth-.45 && material <= DFJewel+.45 && distance < 20.f) {
            float3 finish = finishGear(int(material+.5),graded,n,view,blocked,s);
            graded = mix(finish,graded,smoothstep(11.f,20.f,distance));
        }
        // A wet, sky-facing surface reflects the key at a grazing angle.
        else if (s.ambience.z > .01 && outdoor > .5) {
            float3 h = normalize(s.sun.xyz-normalize(view));
            float gloss = powr(saturate(dot(n,h)),38.f) * saturate(n.y);
            graded += (.12 * s.ambience.z * gloss * (1.0-blocked)) * float3(.84,.92,1.0);
        }
        if (s.local.y > .5 && s.sun.w > 0) {
            // The warm arch glances off hair, hems and exposed metal.
            // A hat brim or raised collar masks the light on the wearer.
            constant DFShadowView &window = s.shadow[1];
            float3 back = -normalize(window.z.xyz);
            float facing = dot(back,n);
            float rim = saturate(1. + dot(n,normalize(view)));
            if (facing > .01) {
                float shade = portraitOcclusion(lightPosition(p,window),n,facing,landscape,window);
                float glow = facing*(1.-shade)*(.24 + .76*rim);
                graded += float3(.49,.308,.128)*glow*(1.-.52*saturate(graded));
            }
            graded += (.044*ndl*(1.-blocked))*float3(.65,.8,1.);
        }
        float4 sheen=0;
        if (s.chamber.y>0.) {
            graded=reflectedFloor(graded,pixelCenter,view,distance,n,int(material+.5),scene,depth,smp,s,sheen,wet);
            graded*=roomVisibility(p,geometric,s,field);
            graded=hallLighting(graded,p,n,view,distance,material,blocked,landscape,s);
        }
        if (abs(material-float(DFGlaze))<.45 && distance<16.) {
            sheen=glazeReflection(view,n,distance);
            float glint=powr(saturate(dot(sheen.xyz,s.sun.xyz)),28.);
            graded+=keyColor*(glint*sheen.w*s.sun.w*direct);
        }
        if (s.local.x > 0)
            graded = bounce(graded,p,n,pixelCenter,distance,depth,blockers,s,sheen);
        if (s.sky.w>0 && distance>5.) {
            float fog = saturate(s.weather.x*.52+s.weather.y*.92+s.ambience.z*.41+s.weather.z*.36);
            float low = 1.-smoothstep(.0,12.,p.y-s.eye.y);
            float veil = fog*low*smoothstep(5.,47.,distance);
            float3 air = mix(float3(.217,.242,.38),float3(.739,.796,.841),s.ambience.x);
            graded = mix(graded,air,.43*veil);
        }
        half opacity = abs(material-float(DFEarthSurface))<.45 ? 1.h : source.a;
        color = mix(color,half3(graded),half(visibility)*opacity);
    }
    return half4(color,1.0h);
}
