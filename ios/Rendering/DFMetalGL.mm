// Metal implementation of the fixed GLES2 subset used by the Dawnforge
// renderer. The game still submits the same vertices, textures, uniforms and
// state; this file translates them to Metal without changing scene code.
// Compiled without ARC (see project.yml) so static C tables can own objects.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#include "glapple.h"
#include "DFMetalGL.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

enum {
    K_WORLD, K_WORLD_SNOW, K_LEAVES, K_SOIL, K_MEADOW, K_SOIL_SNOW, K_MEADOW_SNOW, K_FACES, K_QUAD
};

typedef struct {
    float fog[4], lightScale[4], gain[4], mx[4], my[4], mz[4], mt[4];
    float early[4], late[4], frost[4], sward[4], opening[4], cam[4], rot[4], survey[4], mode[4];
    float fb[4];
    float back;
    float pad[3];
} U;

// Must match struct U in the MSL below.
static_assert(sizeof(U) == 17 * 16 + 16, "uniform layout");

enum {
    UN_FOG, UN_LIGHTSCALE, UN_GAIN, UN_MX, UN_MY, UN_MZ, UN_MT, UN_EARLY, UN_LATE, UN_FROST,
    UN_SWARD, UN_OPENING, UN_CAM, UN_ROT, UN_SURVEY, UN_MODE, UN_BACK, UN_TEX, UN_DETAIL,
    UN_COUNT
};
static const char *const uniformNames[UN_COUNT] = {
    "fog", "lightScale", "gain", "mx", "my", "mz", "mt", "early", "late", "frost", "sward",
    "opening", "cam", "rot", "survey", "mode", "back", "tex", "detail"
};

static const char *kMSL = R"MSL(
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
)MSL";

static id<MTLDevice> dev;
static id<MTLCommandQueue> queue;
static id<MTLLibrary> library;
static id<MTLRenderPipelineState> presentPipe;
static id<MTLTexture> defaultColor, defaultDepth;
static char lastError[512];
static int glReady;
static const char *rendererName = "Dawnforge Metal";

static void fail(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(lastError, sizeof lastError, fmt, ap);
    va_end(ap);
    fprintf(stderr, "DFMetalGL: %s\n", lastError);
}
const char *dfGLLastError(void) { return lastError; }
const char *dfGLRendererName(void) { return rendererName; }
void *dfGLDevice(void) { return (void *)dev; }

// ---------------------------------------------------------------------------
// Objects
#define MAX_TEX 2048
#define MAX_BUF 1024
#define MAX_SHADER 512
#define MAX_PROG 256
#define MAX_FBO 64
#define MAX_RBO 64

typedef struct {
    int used;
    id<MTLTexture> tex;
    int w, h;
    GLenum fmt;
    int minFilter, magFilter, wrapS, wrapT;
    int samplerKey;
    id<MTLSamplerState> sampler;
} Tex;

typedef struct {
    int used, kind;
    id<MTLTexture> tex;
} Rbo;

typedef struct {
    int used;
    int colorTex; // texture id
    int depthRbo;
} Fbo;

typedef struct {
    int used;
    GLenum target;
    uint8_t *data;
    size_t size;
} Buf;

typedef struct {
    int used;
    GLenum kind;
    char *src;
} Shader;

typedef struct {
    int used;
    int kind;
    char *vs, *fs;
    int attached[8], attachedCount;
    id<MTLRenderPipelineState> pipes[2][2][2][2];
    U u;
} Prog;

static Tex gTex[MAX_TEX];
static Rbo gRbo[MAX_RBO];
static Fbo gFbo[MAX_FBO];
static Buf gBuf[MAX_BUF];
static Shader gShader[MAX_SHADER];
static Prog gProg[MAX_PROG];

// state
static GLuint gBoundTex[2], gActiveUnit = GL_TEXTURE0;
static GLuint gBoundBuf[2]; // ARRAY, ELEMENT
static GLuint gUseProg, gCurFbo;
static GLuint gColorTex[2]; // unused placeholder
static int gBlend, gDepthTest, gDepthWrite = 1;
static GLenum gDepthFunc = GL_LESS;
static GLfloat gClearColor[4] = {0, 0, 0, 1};
static GLint gVpX, gVpY, gVpW = 640, gVpH = 480;
static GLint gUnpackAlign = 4;
static GLenum gError = GL_NO_ERROR;
static int gFboContent[MAX_FBO];

typedef struct {
    int enabled, size;
    GLenum type;
    GLboolean normalized;
    GLsizei stride;
    const uint8_t *ptr;
} Attr;
static Attr gAttr[3];

static id<MTLCommandBuffer> cmd;
static id<MTLRenderCommandEncoder> enc;
static id<MTLSamplerState> clampSmp, repeatSmp;
static id<MTLDepthStencilState> dsLessW, dsLessNoW, dsLequalW, dsLequalNoW, dsNone;

static id<MTLDepthStencilState> makeDepth(id<MTLDevice> d, MTLCompareFunction cmp, BOOL write) {
    MTLDepthStencilDescriptor *dd = [MTLDepthStencilDescriptor new];
    dd.depthCompareFunction = cmp;
    dd.depthWriteEnabled = write;
    id<MTLDepthStencilState> s = [d newDepthStencilStateWithDescriptor:dd];
    [dd release];
    return s;
}

static void endEncoder(void) {
    if (enc) {
        id<MTLRenderCommandEncoder> e = enc;
        enc = nil;
        [e endEncoding];
        [e release];
    }
}
static void commitWait(void) {
    endEncoder();
    if (cmd) {
        id<MTLCommandBuffer> c = cmd;
        cmd = nil;
        [c commit];
        [c waitUntilCompleted];
        if (c.status == MTLCommandBufferStatusError)
            fail("command buffer error: %s", [[c.error localizedDescription] UTF8String]);
        [c release];
    }
}
static id<MTLCommandBuffer> command(void) {
    if (!cmd)
        cmd = [[queue commandBuffer] retain]; // held across run-loop pools
    return cmd;
}

static id<MTLTexture> makeTexture(int w, int h, MTLPixelFormat fmt, BOOL mips,
                                  MTLTextureUsage usage, int levels) {
    MTLTextureDescriptor *d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:fmt
                                                                                 width:w
                                                                                height:h
                                                                             mipmapped:mips];
    if (mips)
        d.mipmapLevelCount = levels;
    d.usage = usage;
    d.storageMode = MTLStorageModeShared;
    return [dev newTextureWithDescriptor:d];
}
static int levelsFor(int w, int h) {
    int n = 1, m = w > h ? w : h;
    while (m > 1) {
        m >>= 1;
        n++;
    }
    return n;
}

static id<MTLSamplerState> samplerFor(Tex *t) {
    int key = (t->minFilter == GL_LINEAR ? 1 : 0) | (t->magFilter == GL_LINEAR ? 2 : 0) |
              (t->wrapS == GL_REPEAT ? 4 : 0) | (t->wrapT == GL_REPEAT ? 8 : 0) |
              (t->minFilter == GL_LINEAR_MIPMAP_NEAREST ||
                       t->minFilter == GL_LINEAR_MIPMAP_LINEAR
                   ? 16
                   : 0);
    if (t->sampler && t->samplerKey == key)
        return t->sampler;
    MTLSamplerDescriptor *d = [MTLSamplerDescriptor new];
    d.minFilter = (key & 1) ? MTLSamplerMinMagFilterLinear : MTLSamplerMinMagFilterNearest;
    d.magFilter = (key & 2) ? MTLSamplerMinMagFilterLinear : MTLSamplerMinMagFilterNearest;
    d.mipFilter = (key & 16) ? MTLSamplerMipFilterNearest : MTLSamplerMipFilterNotMipmapped;
    d.lodMaxClamp = (key & 16) ? 1000.0f : 0.0f;
    d.sAddressMode = (key & 4) ? MTLSamplerAddressModeRepeat : MTLSamplerAddressModeClampToEdge;
    d.tAddressMode = (key & 8) ? MTLSamplerAddressModeRepeat : MTLSamplerAddressModeClampToEdge;
    id<MTLSamplerState> s = [dev newSamplerStateWithDescriptor:d];
    [d release];
    if (t->sampler)
        [t->sampler release];
    t->sampler = s;
    t->samplerKey = key;
    return s;
}

static unsigned alignUp(unsigned v, unsigned a) { return a <= 1 ? v : (v + a - 1) / a * a; }

// Convert any GL pixel layout this engine uses into RGBA8 rows.
static void convertToRGBA(uint8_t *dst, const uint8_t *src, int w, int h, GLenum fmt, GLenum type,
                          int align) {
    int bpp = fmt == GL_RGBA ? 4 : fmt == GL_RGB ? (type == GL_UNSIGNED_SHORT_5_6_5 ? 2 : 3)
                                  : fmt == GL_ALPHA || fmt == GL_LUMINANCE ? 1
                                                                          : 4;
    unsigned rowBytes = alignUp((unsigned)(w * bpp), (unsigned)align);
    for (int y = 0; y < h; y++) {
        const uint8_t *s = src + (size_t)y * rowBytes;
        uint8_t *d = dst + (size_t)y * w * 4;
        for (int x = 0; x < w; x++) {
            if (fmt == GL_RGBA && type == GL_UNSIGNED_BYTE) {
                memcpy(d + x * 4, s + x * 4, 4);
            } else if (fmt == GL_RGB && type == GL_UNSIGNED_BYTE) {
                d[x * 4] = s[x * 3];
                d[x * 4 + 1] = s[x * 3 + 1];
                d[x * 4 + 2] = s[x * 3 + 2];
                d[x * 4 + 3] = 255;
            } else if (fmt == GL_RGB && type == GL_UNSIGNED_SHORT_5_6_5) {
                uint16_t v = (uint16_t)(s[x * 2] | (s[x * 2 + 1] << 8));
                unsigned r = (v >> 11) & 31, g = (v >> 5) & 63, b = v & 31;
                d[x * 4] = (uint8_t)((r * 255 + 15) / 31);
                d[x * 4 + 1] = (uint8_t)((g * 255 + 31) / 63);
                d[x * 4 + 2] = (uint8_t)((b * 255 + 15) / 31);
                d[x * 4 + 3] = 255;
            } else if ((fmt == GL_ALPHA || fmt == GL_LUMINANCE) && type == GL_UNSIGNED_BYTE) {
                uint8_t a = s[x];
                d[x * 4] = fmt == GL_LUMINANCE ? a : 0;
                d[x * 4 + 1] = fmt == GL_LUMINANCE ? a : 0;
                d[x * 4 + 2] = fmt == GL_LUMINANCE ? a : 0;
                d[x * 4 + 3] = fmt == GL_LUMINANCE ? 255 : a;
            } else {
                memset(d + x * 4, 0, 4);
            }
        }
    }
}

static void uploadLevel(Tex *t, int level, int x, int y, int w, int h, GLenum fmt, GLenum type,
                        const void *data) {
    if (!data || !t->tex)
        return;
    uint8_t *tmp = (uint8_t *)malloc((size_t)w * h * 4);
    if (!tmp)
        return;
    convertToRGBA(tmp, (const uint8_t *)data, w, h, fmt, type, gUnpackAlign);
    [t->tex replaceRegion:MTLRegionMake2D(x, y, w, h)
               mipmapLevel:(NSUInteger)level
                 withBytes:tmp
               bytesPerRow:(NSUInteger)w * 4];
    free(tmp);
}

static void bindTextureDefault(void) {}

void glGenTextures(GLsizei n, GLuint *ids) {
    for (GLsizei k = 0; k < n; k++) {
        GLuint id = 1;
        while (id < MAX_TEX && gTex[id].used)
            id++;
        if (id >= MAX_TEX) {
            ids[k] = 0;
            continue;
        }
        memset(&gTex[id], 0, sizeof gTex[id]);
        gTex[id].used = 1;
        gTex[id].minFilter = GL_LINEAR;
        gTex[id].magFilter = GL_LINEAR;
        gTex[id].wrapS = GL_CLAMP_TO_EDGE;
        gTex[id].wrapT = GL_CLAMP_TO_EDGE;
        ids[k] = id;
    }
}
void glBindTexture(GLenum target, GLuint id) {
    (void)target;
    int unit = gActiveUnit == GL_TEXTURE1 ? 1 : 0;
    gBoundTex[unit] = id;
}
void glActiveTexture(GLenum texture) {
    gActiveUnit = texture;
}
void glTexParameteri(GLenum target, GLenum pname, GLint value) {
    (void)target;
    GLuint id = gBoundTex[gActiveUnit == GL_TEXTURE1 ? 1 : 0];
    if (!id || id >= MAX_TEX || !gTex[id].used)
        return;
    Tex *t = &gTex[id];
    if (pname == GL_TEXTURE_MIN_FILTER)
        t->minFilter = value;
    else if (pname == GL_TEXTURE_MAG_FILTER)
        t->magFilter = value;
    else if (pname == GL_TEXTURE_WRAP_S)
        t->wrapS = value;
    else if (pname == GL_TEXTURE_WRAP_T)
        t->wrapT = value;
    t->samplerKey = -1;
}
void glDeleteTextures(GLsizei n, const GLuint *ids) {
    for (GLsizei k = 0; k < n; k++) {
        GLuint id = ids[k];
        if (!id || id >= MAX_TEX)
            continue;
        endEncoder();
        if (gTex[id].tex)
            [gTex[id].tex release];
        if (gTex[id].sampler)
            [gTex[id].sampler release];
        memset(&gTex[id], 0, sizeof gTex[id]);
    }
}
void glPixelStorei(GLenum pname, GLint value) {
    if (pname == GL_UNPACK_ALIGNMENT)
        gUnpackAlign = value < 1 ? 1 : value;
}
static void allocateTexture(Tex *t, int w, int h) {
    if (t->tex)
        [t->tex release];
    t->w = w;
    t->h = h;
    t->tex = makeTexture(w, h, MTLPixelFormatRGBA8Unorm, YES,
                         MTLTextureUsageShaderRead | MTLTextureUsageRenderTarget, levelsFor(w, h));
}
void glTexImage2D(GLenum target, GLint level, GLint internal, GLsizei w, GLsizei h, GLint border,
                  GLenum format, GLenum type, const void *data) {
    (void)target;
    (void)internal;
    (void)border;
    GLuint id = gBoundTex[gActiveUnit == GL_TEXTURE1 ? 1 : 0];
    if (!id || id >= MAX_TEX || !gTex[id].used)
        return;
    Tex *t = &gTex[id];
    if (t->tex && enc)
        endEncoder();
    if (level == 0 && (!t->tex || t->w != w || t->h != h)) {
        allocateTexture(t, w, h);
        t->fmt = format;
    }
    if (!t->tex) {
        allocateTexture(t, w, h);
        t->fmt = format;
    }
    if (data)
        uploadLevel(t, level, 0, 0, w, h, format, type, data);
    else if (level == 0) {
        // Uninitialised attachment: clear once so a missing upload is visible.
        uint8_t *z = (uint8_t *)calloc((size_t)w * h * 4, 1);
        if (z) {
            [t->tex replaceRegion:MTLRegionMake2D(0, 0, w, h)
                       mipmapLevel:0
                         withBytes:z
                       bytesPerRow:(NSUInteger)w * 4];
            free(z);
        }
    }
}
void glTexSubImage2D(GLenum target, GLint level, GLint x, GLint y, GLsizei w, GLsizei h,
                     GLenum format, GLenum type, const void *data) {
    (void)target;
    GLuint id = gBoundTex[gActiveUnit == GL_TEXTURE1 ? 1 : 0];
    if (!id || id >= MAX_TEX || !gTex[id].used || !gTex[id].tex || !data)
        return;
    if (enc)
        endEncoder();
    uploadLevel(&gTex[id], level, x, y, w, h, format, type, data);
}

// Buffers -------------------------------------------------------------------
void glGenBuffers(GLsizei n, GLuint *ids) {
    for (GLsizei k = 0; k < n; k++) {
        GLuint id = 1;
        while (id < MAX_BUF && gBuf[id].used)
            id++;
        if (id >= MAX_BUF) {
            ids[k] = 0;
            continue;
        }
        memset(&gBuf[id], 0, sizeof gBuf[id]);
        gBuf[id].used = 1;
        ids[k] = id;
    }
}
void glBindBuffer(GLenum target, GLuint id) {
    int slot = target == GL_ELEMENT_ARRAY_BUFFER ? 1 : 0;
    gBoundBuf[slot] = id;
}
void glBufferData(GLenum target, GLsizeiptr size, const void *data, GLenum usage) {
    (void)usage;
    int slot = target == GL_ELEMENT_ARRAY_BUFFER ? 1 : 0;
    GLuint id = gBoundBuf[slot];
    if (!id || id >= MAX_BUF || !gBuf[id].used)
        return;
    if (enc)
        endEncoder();
    free(gBuf[id].data);
    gBuf[id].data = NULL;
    gBuf[id].size = 0;
    if (size > 0) {
        gBuf[id].data = (uint8_t *)calloc(1, (size_t)size);
        if (!gBuf[id].data)
            return;
        if (data)
            memcpy(gBuf[id].data, data, (size_t)size);
        gBuf[id].size = (size_t)size;
    }
}
void glBufferSubData(GLenum target, GLintptr offset, GLsizeiptr size, const void *data) {
    int slot = target == GL_ELEMENT_ARRAY_BUFFER ? 1 : 0;
    GLuint id = gBoundBuf[slot];
    if (!id || id >= MAX_BUF || !gBuf[id].used || !data)
        return;
    if (offset < 0 || (size_t)offset + (size_t)size > gBuf[id].size)
        return;
    memcpy(gBuf[id].data + offset, data, (size_t)size);
}
void glDeleteBuffers(GLsizei n, const GLuint *ids) {
    for (GLsizei k = 0; k < n; k++) {
        GLuint id = ids[k];
        if (!id || id >= MAX_BUF)
            continue;
        free(gBuf[id].data);
        memset(&gBuf[id], 0, sizeof gBuf[id]);
    }
}

// Shaders/programs ----------------------------------------------------------
void glGenFramebuffers(GLsizei n, GLuint *ids) {
    for (GLsizei k = 0; k < n; k++) {
        GLuint id = 1;
        while (id < MAX_FBO && gFbo[id].used)
            id++;
        if (id >= MAX_FBO) {
            ids[k] = 0;
            continue;
        }
        memset(&gFbo[id], 0, sizeof gFbo[id]);
        gFbo[id].used = 1;
        gFbo[id].depthRbo = 0;
        ids[k] = id;
    }
}
void glBindFramebuffer(GLenum target, GLuint id) {
    (void)target;
    if (id >= MAX_FBO)
        return;
    if (id != gCurFbo) {
        endEncoder();
        gCurFbo = id;
    }
}
void glFramebufferTexture2D(GLenum target, GLenum attachment, GLenum textarget, GLuint texture,
                            GLint level) {
    (void)target;
    (void)attachment;
    (void)textarget;
    (void)level;
    if (gCurFbo && gCurFbo < MAX_FBO)
        gFbo[gCurFbo].colorTex = (int)texture;
}
void glGenRenderbuffers(GLsizei n, GLuint *ids) {
    for (GLsizei k = 0; k < n; k++) {
        GLuint id = 1;
        while (id < MAX_RBO && gRbo[id].used)
            id++;
        if (id >= MAX_RBO) {
            ids[k] = 0;
            continue;
        }
        memset(&gRbo[id], 0, sizeof gRbo[id]);
        gRbo[id].used = 1;
        ids[k] = id;
    }
}
void glBindRenderbuffer(GLenum target, GLuint id) {
    (void)target;
    (void)id;
}
void glRenderbufferStorage(GLenum target, GLenum fmt, GLsizei w, GLsizei h) {
    (void)target;
    (void)fmt;
    GLuint id = 1;
    // The engine creates one renderbuffer and attaches it immediately; track
    // the most recently generated one as the bound depth storage.
    for (int i = MAX_RBO - 1; i >= 1; i--)
        if (gRbo[i].used) {
            id = (GLuint)i;
            break;
        }
    if (id >= MAX_RBO)
        return;
    if (gRbo[id].tex)
        [gRbo[id].tex release];
    gRbo[id].tex = makeTexture(w, h, MTLPixelFormatDepth32Float, NO, MTLTextureUsageRenderTarget, 1);
    gRbo[id].kind = 1;
}
void glFramebufferRenderbuffer(GLenum target, GLenum attachment, GLenum rbTarget, GLuint rb) {
    (void)target;
    (void)attachment;
    (void)rbTarget;
    if (gCurFbo && gCurFbo < MAX_FBO)
        gFbo[gCurFbo].depthRbo = (int)rb;
}
GLenum glCheckFramebufferStatus(GLenum target) {
    (void)target;
    return GL_FRAMEBUFFER_COMPLETE;
}
void glDeleteFramebuffers(GLsizei n, const GLuint *ids) {
    for (GLsizei k = 0; k < n; k++) {
        GLuint id = ids[k];
        if (id && id < MAX_FBO && gCurFbo == id)
            gCurFbo = 0;
        if (id && id < MAX_FBO)
            memset(&gFbo[id], 0, sizeof gFbo[id]);
    }
}
void glDeleteRenderbuffers(GLsizei n, const GLuint *ids) {
    for (GLsizei k = 0; k < n; k++) {
        GLuint id = ids[k];
        if (!id || id >= MAX_RBO)
            continue;
        if (gRbo[id].tex)
            [gRbo[id].tex release];
        memset(&gRbo[id], 0, sizeof gRbo[id]);
    }
}

GLuint glCreateShader(GLenum kind) {
    GLuint id = 1;
    while (id < MAX_SHADER && gShader[id].used)
        id++;
    if (id >= MAX_SHADER)
        return 0;
    memset(&gShader[id], 0, sizeof gShader[id]);
    gShader[id].used = 1;
    gShader[id].kind = kind;
    return id;
}
void glShaderSource(GLuint shader, GLsizei count, const GLchar *const *src, const GLint *len) {
    if (!shader || shader >= MAX_SHADER || !gShader[shader].used)
        return;
    size_t total = 0;
    for (GLsizei i = 0; i < count; i++)
        total += len && len[i] >= 0 ? (size_t)len[i] : strlen(src[i]);
    char *s = (char *)malloc(total + 1);
    if (!s)
        return;
    size_t at = 0;
    for (GLsizei i = 0; i < count; i++) {
        size_t n = len && len[i] >= 0 ? (size_t)len[i] : strlen(src[i]);
        memcpy(s + at, src[i], n);
        at += n;
    }
    s[at] = 0;
    free(gShader[shader].src);
    gShader[shader].src = s;
}
void glCompileShader(GLuint shader) { (void)shader; }
void glGetShaderiv(GLuint shader, GLenum pname, GLint *out) {
    (void)shader;
    if (out)
        *out = pname == GL_COMPILE_STATUS ? GL_TRUE : 0;
}
void glGetShaderInfoLog(GLuint shader, GLsizei size, GLsizei *written, GLchar *out) {
    (void)shader;
    if (written)
        *written = 0;
    if (out && size > 0)
        out[0] = 0;
}
void glDeleteShader(GLuint shader) {
    if (!shader || shader >= MAX_SHADER)
        return;
    free(gShader[shader].src);
    memset(&gShader[shader], 0, sizeof gShader[shader]);
}
GLuint glCreateProgram(void) {
    GLuint id = 1;
    while (id < MAX_PROG && gProg[id].used)
        id++;
    if (id >= MAX_PROG)
        return 0;
    memset(&gProg[id], 0, sizeof gProg[id]);
    gProg[id].used = 1;
    gProg[id].kind = -1;
    return id;
}
void glAttachShader(GLuint program, GLuint shader) {
    if (!program || program >= MAX_PROG || !gProg[program].used)
        return;
    Prog *p = &gProg[program];
    if (p->attachedCount < 8)
        p->attached[p->attachedCount++] = (int)shader;
}
void glBindAttribLocation(GLuint program, GLuint index, const GLchar *name) {
    (void)program;
    (void)index;
    (void)name;
}
static int kindOf(const char *vs, const char *fs) {
    if (strstr(vs, "uniform float back"))
        return K_QUAD;
    if (strstr(vs, "attribute vec2 pattern"))
        return K_FACES;
    if (strstr(vs, "uniform vec4 opening"))
        return K_LEAVES;
    if (strstr(vs, "uniform vec4 frost,sward"))
        return strstr(fs, "detail") ? K_MEADOW_SNOW : K_SOIL_SNOW;
    if (strstr(vs, "uniform vec4 frost"))
        return K_WORLD_SNOW;
    if (strstr(fs, "sampler2D"))
        return strstr(fs, "detail") ? K_MEADOW : K_SOIL;
    return K_WORLD;
}
static int detectKind(char *vs, char *fs) {
    if (!vs || !fs)
        return -1;
    // Both worldP and a few others were built with macros that leave the
    // literal source we received; the markers above are stable in 1.106.
    if (strstr(vs, "uniform float back"))
        return K_QUAD;
    if (strstr(vs, "callback") || strstr(vs, "pattern;"))
        return K_FACES;
    if (strstr(vs, "opening"))
        return K_LEAVES;
    if (strstr(vs, "frost,sward"))
        return strstr(fs, "detail") ? K_MEADOW_SNOW : K_SOIL_SNOW;
    if (strstr(vs, "frost;") && !strstr(vs, "frost,sward"))
        return K_WORLD_SNOW;
    if (strstr(fs, "sampler2D"))
        return strstr(fs, "detail") ? K_MEADOW : K_SOIL;
    return K_WORLD;
}
static const char *vsNameOf(int kind) {
    switch (kind) {
    case K_WORLD: return "worldV";
    case K_WORLD_SNOW: return "worldSnowV";
    case K_LEAVES: return "leavesV";
    case K_SOIL: case K_MEADOW: return "earthV";
    case K_SOIL_SNOW: case K_MEADOW_SNOW: return "snowEarthV";
    case K_FACES: return "facesV";
    case K_QUAD: return "quadV";
    }
    return NULL;
}
static const char *fsNameOf(int kind) {
    switch (kind) {
    case K_WORLD: case K_WORLD_SNOW: return "tintF";
    case K_LEAVES: return "leavesF";
    case K_SOIL: return "soilF";
    case K_MEADOW: return "meadowF";
    case K_SOIL_SNOW: return "soilSnowF";
    case K_MEADOW_SNOW: return "meadowSnowF";
    case K_FACES: return "facesF";
    case K_QUAD: return "quadF";
    }
    return NULL;
}
static id<MTLRenderPipelineState> makePipeline(int kind, int blend, int depthTest, int depthWrite,
                                               int lequal) {
    const char *vn = vsNameOf(kind), *fn = fsNameOf(kind);
    id<MTLFunction> vf = [library newFunctionWithName:[NSString stringWithUTF8String:vn]];
    id<MTLFunction> ff = [library newFunctionWithName:[NSString stringWithUTF8String:fn]];
    if (!vf || !ff) {
        fail("missing Metal shader function %s/%s", vn, fn);
        if (vf) [vf release];
        if (ff) [ff release];
        return nil;
    }
    MTLRenderPipelineDescriptor *d = [MTLRenderPipelineDescriptor new];
    d.vertexFunction = vf;
    d.fragmentFunction = ff;
    d.colorAttachments[0].pixelFormat = MTLPixelFormatRGBA8Unorm;
    d.depthAttachmentPixelFormat = MTLPixelFormatDepth32Float;
    if (blend) {
        d.colorAttachments[0].blendingEnabled = YES;
        d.colorAttachments[0].sourceRGBBlendFactor = MTLBlendFactorSourceAlpha;
        d.colorAttachments[0].destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
        d.colorAttachments[0].rgbBlendOperation = MTLBlendOperationAdd;
        d.colorAttachments[0].sourceAlphaBlendFactor = MTLBlendFactorOne;
        d.colorAttachments[0].destinationAlphaBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
        d.colorAttachments[0].alphaBlendOperation = MTLBlendOperationAdd;
    }
    MTLVertexDescriptor *vd = [MTLVertexDescriptor vertexDescriptor];
    if (kind == K_QUAD) {
        vd.attributes[0].format = MTLVertexFormatFloat4;
        vd.attributes[0].offset = 0;
        vd.attributes[0].bufferIndex = 0;
        vd.attributes[1].format = MTLVertexFormatUChar4Normalized;
        vd.attributes[1].offset = 16;
        vd.attributes[1].bufferIndex = 0;
        vd.layouts[0].stride = 20;
    } else {
        vd.attributes[0].format = MTLVertexFormatFloat3;
        vd.attributes[0].offset = 0;
        vd.attributes[0].bufferIndex = 0;
        vd.attributes[1].format = MTLVertexFormatUChar4Normalized;
        vd.attributes[1].offset = 12;
        vd.attributes[1].bufferIndex = 0;
        if (kind == K_FACES) {
            vd.attributes[2].format = MTLVertexFormatUShort2Normalized;
            vd.attributes[2].offset = 16;
            vd.attributes[2].bufferIndex = 0;
            vd.layouts[0].stride = 20;
        } else {
            vd.layouts[0].stride = 16;
        }
    }
    d.vertexDescriptor = vd;
    NSError *err = nil;
    id<MTLRenderPipelineState> ps = [dev newRenderPipelineStateWithDescriptor:d error:&err];
    if (!ps)
        fail("pipeline %s failed: %s", fn, err ? [[err description] UTF8String] : "unknown");
    d.colorAttachments[0].blendingEnabled = NO;
    [d release];
    [vf release];
    [ff release];
    return ps;
}
static id<MTLRenderPipelineState> pipelineFor(Prog *p, int kind) {
    int b = gBlend != 0, d = gDepthTest != 0, w = gDepthWrite != 0;
    int l = gDepthTest && gDepthFunc == GL_LEQUAL;
    id<MTLRenderPipelineState> ps = p->pipes[b][d][w][l];
    if (!ps) {
        ps = makePipeline(kind, b, d, w, l);
        p->pipes[b][d][w][l] = ps;
    }
    return ps;
}
void glLinkProgram(GLuint program) {
    if (!program || program >= MAX_PROG || !gProg[program].used)
        return;
    Prog *p = &gProg[program];
    char *vs = NULL, *fs = NULL;
    for (int i = 0; i < p->attachedCount; i++) {
        int sid = p->attached[i];
        if (sid <= 0 || sid >= MAX_SHADER || !gShader[sid].used || !gShader[sid].src)
            continue;
        if (gShader[sid].kind == GL_VERTEX_SHADER)
            vs = gShader[sid].src;
        else if (gShader[sid].kind == GL_FRAGMENT_SHADER)
            fs = gShader[sid].src;
    }
    p->kind = detectKind(vs, fs);
    if (getenv("DFGL_DEBUG"))
        fprintf(stderr, "DFGL program %u kind %d\n", program, p->kind);
    if (getenv("DFGL_DEBUG_DUMP") && program == (GLuint)atoi(getenv("DFGL_DEBUG_DUMP"))) {
        fprintf(stderr, "VS: %s\nFS: %s\n", vs ? vs : "(null)", fs ? fs : "(null)");
    }
    p->attachedCount = 0;
}
void glGetProgramiv(GLuint program, GLenum pname, GLint *out) {
    if (!out)
        return;
    out[0] = 0;
    if (pname == GL_LINK_STATUS && program && program < MAX_PROG && gProg[program].used &&
        gProg[program].kind >= 0)
        out[0] = GL_TRUE;
}
void glUseProgram(GLuint program) {
    if (program < MAX_PROG)
        gUseProg = program;
}
void glDeleteProgram(GLuint program) {
    if (!program || program >= MAX_PROG)
        return;
    Prog *p = &gProg[program];
    for (int b = 0; b < 2; b++)
        for (int d = 0; d < 2; d++)
            for (int w = 0; w < 2; w++)
                for (int l = 0; l < 2; l++)
                    if (p->pipes[b][d][w][l]) {
                        [p->pipes[b][d][w][l] release];
                        p->pipes[b][d][w][l] = nil;
                    }
    free(p->vs);
    free(p->fs);
    memset(p, 0, sizeof *p);
}
GLint glGetUniformLocation(GLuint program, const GLchar *name) {
    (void)program;
    for (int i = 0; i < UN_COUNT; i++)
        if (!strcmp(name, uniformNames[i]))
            return i;
    return -1;
}
static void setUniformVec(GLint loc, GLfloat a, GLfloat b, GLfloat c, GLfloat d) {
    if (loc < 0 || loc >= UN_COUNT || !gUseProg || gUseProg >= MAX_PROG)
        return;
    U *u = &gProg[gUseProg].u;
    float *target = NULL;
    switch (loc) {
    case UN_FOG: target = u->fog; break;
    case UN_LIGHTSCALE: target = u->lightScale; break;
    case UN_GAIN: target = u->gain; break;
    case UN_MX: target = u->mx; break;
    case UN_MY: target = u->my; break;
    case UN_MZ: target = u->mz; break;
    case UN_MT: target = u->mt; break;
    case UN_EARLY: target = u->early; break;
    case UN_LATE: target = u->late; break;
    case UN_FROST: target = u->frost; break;
    case UN_SWARD: target = u->sward; break;
    case UN_OPENING: target = u->opening; break;
    case UN_CAM: target = u->cam; break;
    case UN_ROT: target = u->rot; break;
    case UN_SURVEY: target = u->survey; break;
    case UN_MODE: target = u->mode; break;
    }
    if (target) {
        target[0] = a;
        target[1] = b;
        target[2] = c;
        target[3] = d;
    }
}
void glUniform4f(GLint loc, GLfloat a, GLfloat b, GLfloat c, GLfloat d) {
    setUniformVec(loc, a, b, c, d);
}
void glUniform1f(GLint loc, GLfloat v) {
    if (loc == UN_BACK && gUseProg && gUseProg < MAX_PROG)
        gProg[gUseProg].u.back = v;
}
void glUniform1i(GLint loc, GLint v) {
    (void)loc;
    (void)v;
}
const GLubyte *glGetString(GLenum name) {
    switch (name) {
    case GL_VENDOR: return (const GLubyte *)"Dawnforge";
    case GL_RENDERER: return (const GLubyte *)rendererName;
    case GL_VERSION: return (const GLubyte *)"Metal";
    case GL_EXTENSIONS: return (const GLubyte *)"";
    }
    return (const GLubyte *)"";
}
void glGetIntegerv(GLenum name, GLint *out) {
    if (!out)
        return;
    if (name == GL_MAX_TEXTURE_SIZE)
        *out = 8192;
    else if (name == GL_ALPHA_BITS)
        *out = 8;
    else
        *out = 0;
}
void glGetShaderPrecisionFormat(GLenum kind, GLenum precision, GLint *range, GLint *bits) {
    (void)kind;
    (void)precision;
    if (range) {
        range[0] = 127;
        range[1] = 127;
    }
    if (bits)
        *bits = 23;
}
GLenum glGetError(void) {
    GLenum e = gError;
    gError = GL_NO_ERROR;
    return e;
}

// State ---------------------------------------------------------------------
void glDepthFunc(GLenum fn) { gDepthFunc = fn; }
void glDepthMask(GLboolean write) { gDepthWrite = write ? 1 : 0; }
void glViewport(GLint x, GLint y, GLsizei w, GLsizei h) {
    gVpX = x;
    gVpY = y;
    gVpW = w;
    gVpH = h;
}
void glClearColor(GLfloat r, GLfloat g, GLfloat b, GLfloat a) {
    gClearColor[0] = r;
    gClearColor[1] = g;
    gClearColor[2] = b;
    gClearColor[3] = a;
}
void glEnable(GLenum cap) {
    if (cap == GL_BLEND)
        gBlend = 1;
    else if (cap == GL_DEPTH_TEST)
        gDepthTest = 1;
}
void glDisable(GLenum cap) {
    if (cap == GL_BLEND)
        gBlend = 0;
    else if (cap == GL_DEPTH_TEST)
        gDepthTest = 0;
}
void glBlendFuncSeparate(GLenum srcRGB, GLenum dstRGB, GLenum srcA, GLenum dstA) {
    (void)srcRGB; (void)dstRGB; (void)srcA; (void)dstA;
}
void glEnableVertexAttribArray(GLuint index) {
    if (index < 3)
        gAttr[index].enabled = 1;
}
void glDisableVertexAttribArray(GLuint index) {
    if (index < 3)
        gAttr[index].enabled = 0;
}
void glVertexAttribPointer(GLuint index, GLint size, GLenum type, GLboolean normalized,
                           GLsizei stride, const void *pointer) {
    if (index >= 3)
        return;
    Attr *a = &gAttr[index];
    a->size = size;
    a->type = type;
    a->normalized = normalized;
    a->stride = stride;
    a->ptr = (const uint8_t *)pointer;
}

static void startEncoder(BOOL clearColor, BOOL clearDepth, BOOL store) {
    endEncoder();
    id<MTLTexture> color = NULL;
    id<MTLTexture> depth = NULL;
    if (gCurFbo == 0) {
        color = defaultColor;
        depth = defaultDepth;
    } else {
        int ct = gFbo[gCurFbo].colorTex;
        int dr = gFbo[gCurFbo].depthRbo;
        if (ct > 0 && ct < MAX_TEX)
            color = gTex[ct].tex;
        if (dr > 0 && dr < MAX_RBO)
            depth = gRbo[dr].tex;
    }
    if (!color) {
        fail("draw with no colour attachment on framebuffer %u", gCurFbo);
        return;
    }
    MTLRenderPassDescriptor *rp = [MTLRenderPassDescriptor renderPassDescriptor];
    rp.colorAttachments[0].texture = color;
    rp.colorAttachments[0].loadAction =
        clearColor ? MTLLoadActionClear : (gFboContent[gCurFbo] ? MTLLoadActionLoad : MTLLoadActionDontCare);
    rp.colorAttachments[0].storeAction = store ? MTLStoreActionStore : MTLStoreActionDontCare;
    rp.colorAttachments[0].clearColor = MTLClearColorMake(gClearColor[0], gClearColor[1],
                                                          gClearColor[2], gClearColor[3]);
    if (depth) {
        rp.depthAttachment.texture = depth;
        rp.depthAttachment.loadAction =
            clearDepth ? MTLLoadActionClear : (gFboContent[gCurFbo] ? MTLLoadActionLoad : MTLLoadActionDontCare);
        rp.depthAttachment.storeAction = MTLStoreActionStore;
        rp.depthAttachment.clearDepth = 1.0;
    }
    enc = [[command() renderCommandEncoderWithDescriptor:rp] retain];
    [enc setViewport:(MTLViewport){(double)gVpX, (double)gVpY, (double)gVpW, (double)gVpH, 0.0, 1.0}];
    [enc setCullMode:MTLCullModeNone];
    if (!enc)
        fail("could not create render encoder");
    gFboContent[gCurFbo] = 1;
}
void glClear(GLbitfield bits) {
    if (enc)
        endEncoder();
    BOOL cc = (bits & GL_COLOR_BUFFER_BIT) != 0;
    BOOL cd = (bits & GL_DEPTH_BUFFER_BIT) != 0;
    if (getenv("DFGL_DEBUG"))
        fprintf(stderr, "DFGL clear bits %x fbo %u vp %d,%d %dx%d\n", bits, gCurFbo, gVpX, gVpY, gVpW, gVpH);
    startEncoder(cc, cd, YES);
}

// Draw ----------------------------------------------------------------------
static const uint8_t *attrBase(int index) {
    const Attr *a = &gAttr[index];
    if (gBoundBuf[0]) {
        GLuint id = gBoundBuf[0];
        if (id < MAX_BUF && gBuf[id].used && gBuf[id].data)
            return gBuf[id].data + (uintptr_t)a->ptr;
        return NULL;
    }
    return a->ptr;
}
static int packedStride(int kind) { return kind == K_QUAD ? 20 : kind == K_FACES ? 20 : 16; }
static void packVertex(uint8_t *dst, int kind, uint32_t vertex) {
    const Attr *a0 = &gAttr[0], *a1 = &gAttr[1], *a2 = &gAttr[2];
    const uint8_t *p0 = attrBase(0);
    uint8_t *d = dst;
    if (kind == K_QUAD) {
        const float *f = (const float *)(p0 + (size_t)vertex * (a0->stride ? a0->stride : 16));
        memcpy(d, f, 16);
        d += 16;
    } else {
        const float *f = (const float *)(p0 + (size_t)vertex * (a0->stride ? a0->stride : 12));
        memcpy(d, f, 12);
        d += 12;
    }
    const uint8_t *p1 = attrBase(1);
    if (p1) {
        memcpy(d, p1 + (size_t)vertex * (a1->stride ? a1->stride : 4), 4);
    } else {
        d[0] = d[1] = d[2] = 0;
        d[3] = 255;
    }
    d += 4;
    if (kind == K_FACES) {
        const uint8_t *p2 = attrBase(2);
        if (p2 && a2->enabled)
            memcpy(d, p2 + (size_t)vertex * (a2->stride ? a2->stride : 4), 4);
        else
            memset(d, 0, 4);
    }
}

static void drawPrepared(int kind, id<MTLBuffer> vb, size_t vbytes, id<MTLBuffer> ib,
                         size_t icount, int indexType, GLenum mode) {
    (void)vbytes;
    (void)mode;
    if (!enc)
        startEncoder(NO, NO, YES);
    if (!enc)
        return;
    Prog *p = &gProg[gUseProg];
    id<MTLRenderPipelineState> ps = pipelineFor(p, kind);
    if (!ps)
        return;
    U u = p->u;
    if (gCurFbo == 0) {
        u.fb[0] = 640;
        u.fb[1] = 480;
    } else {
        int ct = gFbo[gCurFbo].colorTex;
        u.fb[0] = ct > 0 && ct < MAX_TEX ? gTex[ct].w : 0;
        u.fb[1] = ct > 0 && ct < MAX_TEX ? gTex[ct].h : 0;
    }
    [enc setRenderPipelineState:ps];
    id<MTLDepthStencilState> ds = dsNone;
    if (gDepthTest) {
        if (gDepthFunc == GL_LEQUAL)
            ds = gDepthWrite ? dsLequalW : dsLequalNoW;
        else
            ds = gDepthWrite ? dsLessW : dsLessNoW;
    }
    [enc setDepthStencilState:ds];
    [enc setVertexBuffer:vb offset:0 atIndex:0];
    [enc setVertexBytes:&u length:sizeof u atIndex:1];
    [enc setFragmentBytes:&u length:sizeof u atIndex:0];
    GLuint t0 = gBoundTex[0];
    if (t0 > 0 && t0 < MAX_TEX && gTex[t0].used && gTex[t0].tex) {
        [enc setFragmentTexture:gTex[t0].tex atIndex:0];
        [enc setFragmentSamplerState:samplerFor(&gTex[t0]) atIndex:0];
    }
    if (kind == K_MEADOW || kind == K_MEADOW_SNOW) {
        GLuint t1 = gBoundTex[1];
        if (t1 > 0 && t1 < MAX_TEX && gTex[t1].used && gTex[t1].tex) {
            [enc setFragmentTexture:gTex[t1].tex atIndex:1];
            [enc setFragmentSamplerState:samplerFor(&gTex[t1]) atIndex:1];
        }
    }
    if (ib)
        [enc drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                        indexCount:icount
                         indexType:indexType == 1 ? MTLIndexTypeUInt16 : MTLIndexTypeUInt32
                       indexBuffer:ib
                 indexBufferOffset:0];
    else
        [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:vbytes];
}

static long dbgDraws, dbgVerts;
static void drawRange(int kind, uint32_t firstVertex, uint32_t vertexCount, const uint8_t *elements,
                      size_t indexCount, int indexBytes) {
    dbgDraws++;
    dbgVerts += vertexCount;
    if (getenv("DFGL_DEBUG") && (dbgDraws <= 12 || gCurFbo == 0 || dbgDraws % 100 == 0))
        fprintf(stderr, "DFGL draw %ld kind %d first %u verts %u indices %zu fbo %u prog %u\n",
                dbgDraws, kind, firstVertex, vertexCount, indexCount, gCurFbo, gUseProg);
    size_t vstride = (size_t)packedStride(kind);
    size_t vbytes = (size_t)vertexCount * vstride;
    id<MTLBuffer> vb = [dev newBufferWithLength:vbytes options:MTLResourceStorageModeShared];
    uint8_t *vd = (uint8_t *)vb.contents;
    for (uint32_t i = 0; i < vertexCount; i++)
        packVertex(vd + (size_t)i * vstride, kind, firstVertex + i);
    id<MTLBuffer> ib = nil;
    if (elements) {
        size_t ibytes = indexCount * 2;
        ib = [dev newBufferWithLength:ibytes options:MTLResourceStorageModeShared];
        uint16_t *out = (uint16_t *)ib.contents;
        for (size_t i = 0; i < indexCount; i++) {
            uint32_t idx = indexBytes == 1 ? elements[i] : ((const uint16_t *)elements)[i];
            out[i] = (uint16_t)(idx - firstVertex);
        }
    }
    drawPrepared(kind, vb, vertexCount, ib, indexCount, 1, GL_TRIANGLES);
    [vb release];
    if (ib)
        [ib release];
}
void glDrawArrays(GLenum mode, GLint first, GLsizei count) {
    if (!gUseProg || gUseProg >= MAX_PROG || !gProg[gUseProg].used || count <= 0)
        return;
    int kind = gProg[gUseProg].kind;
    if (kind < 0)
        return;
    drawRange(kind, (uint32_t)first, (uint32_t)count, NULL, 0, 2);
}
void glDrawElements(GLenum mode, GLsizei count, GLenum type, const void *indices) {
    (void)mode;
    if (!gUseProg || gUseProg >= MAX_PROG || !gProg[gUseProg].used || count <= 0)
        return;
    int kind = gProg[gUseProg].kind;
    if (kind < 0)
        return;
    const uint8_t *el = NULL;
    if (gBoundBuf[1]) {
        GLuint id = gBoundBuf[1];
        if (id < MAX_BUF && gBuf[id].used && gBuf[id].data)
            el = gBuf[id].data + (uintptr_t)indices;
    } else {
        el = (const uint8_t *)indices;
    }
    if (!el)
        return;
    int bytes = type == GL_UNSIGNED_BYTE ? 1 : 2;
    uint32_t mn = 0xffffffffu, mx = 0;
    for (GLsizei i = 0; i < count; i++) {
        uint32_t v = bytes == 1 ? el[i] : ((const uint16_t *)el)[i];
        if (v < mn) mn = v;
        if (v > mx) mx = v;
    }
    if (mn == 0xffffffffu)
        return;
    drawRange(kind, mn, mx - mn + 1, el, (size_t)count, bytes);
}

// Readback and frame ---------------------------------------------------------
void glReadPixels(GLint x, GLint y, GLsizei w, GLsizei h, GLenum format, GLenum type, void *data) {
    if (format != GL_RGBA || type != GL_UNSIGNED_BYTE || !data)
        return;
    commitWait();
    id<MTLTexture> src = NULL;
    int tw = 0, th = 0, flip = 0;
    if (gCurFbo == 0) {
        src = defaultColor;
        tw = 640;
        th = 480;
        flip = 1;
    } else if (gFbo[gCurFbo].colorTex > 0) {
        int ct = gFbo[gCurFbo].colorTex;
        if (ct < MAX_TEX && gTex[ct].tex) {
            src = gTex[ct].tex;
            tw = gTex[ct].w;
            th = gTex[ct].h;
        }
    }
    if (!src)
        return;
    uint8_t *raw = (uint8_t *)malloc((size_t)tw * th * 4);
    if (!raw)
        return;
    [src getBytes:raw
          bytesPerRow:(NSUInteger)tw * 4
           fromRegion:MTLRegionMake2D(0, 0, tw, th)
          mipmapLevel:0];
    if (getenv("DFGL_DEBUG")) {
        unsigned long sum = 0;
        for (int q = 0; q < tw * th * 4; q += 4)
            sum += raw[q] + raw[q + 1] + raw[q + 2];
        fprintf(stderr, "DFGL read fbo %u %dx%d sample %d,%d,%d avg %lu\n", gCurFbo, tw, th,
                raw[0], raw[1], raw[2], sum / (tw * th));
    }
    uint8_t *out = (uint8_t *)data;
    for (int r = 0; r < h; r++) {
        int rawRow;
        if (flip)
            rawRow = th - 1 - (y + r);
        else
            rawRow = y + r;
        if (rawRow < 0 || rawRow >= th) {
            memset(out + (size_t)r * w * 4, 0, (size_t)w * 4);
            continue;
        }
        memcpy(out + (size_t)r * w * 4, raw + ((size_t)rawRow * tw + x) * 4, (size_t)w * 4);
    }
    free(raw);
}
void glFinish(void) { commitWait(); }
void glFlush(void) { commitWait(); }
void glDiscardFramebufferEXT(GLenum target, GLsizei n, const GLenum *attachments) {
    (void)target; (void)n; (void)attachments;
}

// Initialization and presentation -------------------------------------------
int dfGLInit(void) {
    if (glReady)
        return 1;
    lastError[0] = 0;
    dev = MTLCreateSystemDefaultDevice();
    if (!dev) {
        fail("no Metal device available");
        return 0;
    }
    queue = [dev newCommandQueue];
    NSError *err = nil;
    library = [dev newLibraryWithSource:[NSString stringWithUTF8String:kMSL]
                                 options:nil
                                   error:&err];
    if (!library) {
        fail("Metal shader library failed: %s", err ? [[err description] UTF8String] : "unknown");
        return 0;
    }
    defaultColor = makeTexture(640, 480, MTLPixelFormatRGBA8Unorm, NO, MTLTextureUsageRenderTarget, 1);
    defaultDepth = makeTexture(640, 480, MTLPixelFormatDepth32Float, NO, MTLTextureUsageRenderTarget, 1);
    if (!defaultColor || !defaultDepth) {
        fail("could not allocate the default render target");
        return 0;
    }
    dsLessW = makeDepth(dev, MTLCompareFunctionLess, YES);
    dsLessNoW = makeDepth(dev, MTLCompareFunctionLess, NO);
    dsLequalW = makeDepth(dev, MTLCompareFunctionLessEqual, YES);
    dsLequalNoW = makeDepth(dev, MTLCompareFunctionLessEqual, NO);
    dsNone = makeDepth(dev, MTLCompareFunctionAlways, NO);
    const char *name = [[dev name] UTF8String];
    if (name) {
        static char buf[128];
        snprintf(buf, sizeof buf, "Metal (%s)", name);
        rendererName = buf;
    }
    glReady = 1;
    return 1;
}
void dfGLShutdown(void) {
    commitWait();
    // The renderer deletes its own programs and resources first.
    for (int i = 0; i < MAX_TEX; i++)
        if (gTex[i].used) {
            if (gTex[i].tex) [gTex[i].tex release];
            if (gTex[i].sampler) [gTex[i].sampler release];
            memset(&gTex[i], 0, sizeof gTex[i]);
        }
    for (int i = 0; i < MAX_BUF; i++)
        if (gBuf[i].used) {
            free(gBuf[i].data);
            memset(&gBuf[i], 0, sizeof gBuf[i]);
        }
    for (int i = 0; i < MAX_RBO; i++)
        if (gRbo[i].used) {
            if (gRbo[i].tex) [gRbo[i].tex release];
            memset(&gRbo[i], 0, sizeof gRbo[i]);
        }
    if (defaultColor) [defaultColor release];
    if (defaultDepth) [defaultDepth release];
    if (dsLessW) [dsLessW release];
    if (dsLessNoW) [dsLessNoW release];
    if (dsLequalW) [dsLequalW release];
    if (dsLequalNoW) [dsLequalNoW release];
    if (dsNone) [dsNone release];
    dsLessW = dsLessNoW = dsLequalW = dsLequalNoW = dsNone = nil;
    if (presentPipe) [presentPipe release];
    if (library) [library release];
    if (queue) [queue release];
    if (dev) [dev release];
    defaultColor = defaultDepth = nil;
    presentPipe = nil;
    library = nil;
    queue = nil;
    dev = nil;
    glReady = 0;
}
extern "C" int dfGLPresent(void *layer, int dw, int dh) {
    if (!glReady || !layer || dw <= 0 || dh <= 0)
        return 0;
    commitWait();
    CAMetalLayer *ml = (CAMetalLayer *)layer;
    ml.drawableSize = CGSizeMake(dw, dh);
    id<CAMetalDrawable> drawable = [ml nextDrawable];
    if (!drawable)
        return 0;
    if (!presentPipe) {
        id<MTLFunction> vf = [library newFunctionWithName:@"presentV"];
        id<MTLFunction> ff = [library newFunctionWithName:@"presentF"];
        MTLRenderPipelineDescriptor *d = [MTLRenderPipelineDescriptor new];
        d.vertexFunction = vf;
        d.fragmentFunction = ff;
        d.colorAttachments[0].pixelFormat = ml.pixelFormat;
        NSError *err = nil;
        presentPipe = [dev newRenderPipelineStateWithDescriptor:d error:&err];
        [d release];
        [vf release];
        [ff release];
        if (!presentPipe) {
            fail("present pipeline failed: %s", err ? [[err description] UTF8String] : "unknown");
            return 0;
        }
    }
    id<MTLCommandBuffer> c = [queue commandBuffer];
    MTLRenderPassDescriptor *rp = [MTLRenderPassDescriptor renderPassDescriptor];
    rp.colorAttachments[0].texture = drawable.texture;
    rp.colorAttachments[0].loadAction = MTLLoadActionClear;
    rp.colorAttachments[0].storeAction = MTLStoreActionStore;
    rp.colorAttachments[0].clearColor = MTLClearColorMake(0, 0, 0, 1);
    id<MTLRenderCommandEncoder> e = [c renderCommandEncoderWithDescriptor:rp];
    [e setRenderPipelineState:presentPipe];
    double scale = fmin((double)dw / 640.0, (double)dh / 480.0);
    if (!ml.contentsScale) scale = fmin((double)dw / 640.0, (double)dh / 480.0);
    int w = (int)(640 * scale + 0.5), h = (int)(480 * scale + 0.5);
    int vx = (dw - w) / 2, vy = (dh - h) / 2;
    [e setViewport:(MTLViewport){(double)vx, (double)vy, (double)w, (double)h, 0.0, 1.0}];
    [e setFragmentTexture:defaultColor atIndex:0];
    if (!clampSmp) {
        MTLSamplerDescriptor *sd = [MTLSamplerDescriptor new];
        sd.minFilter = MTLSamplerMinMagFilterLinear;
        sd.magFilter = MTLSamplerMinMagFilterLinear;
        sd.sAddressMode = MTLSamplerAddressModeClampToEdge;
        sd.tAddressMode = MTLSamplerAddressModeClampToEdge;
        clampSmp = [dev newSamplerStateWithDescriptor:sd];
        [sd release];
    }
    [e setFragmentSamplerState:clampSmp atIndex:0];
    [e drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4];
    [e endEncoding];
    [c presentDrawable:drawable];
    [c commit];
    [c waitUntilCompleted];
    return 1;
}
