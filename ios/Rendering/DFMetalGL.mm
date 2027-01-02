// Metal implementation of the fixed GLES2 subset used by the Dawnforge
// renderer. The game still submits the same vertices, textures, uniforms and
// state; this file translates them to Metal without changing scene code.
// Compiled without ARC (see project.yml) so static C tables can own objects.
#import <Foundation/Foundation.h>
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#ifdef DF_REPLAY_AUDIT
#include <mach/mach.h>
#endif
#include "glapple.h"
#include "DFMetalGL.h"
#include "DFLighting.h"
#include "DFMaterials.h"
#include "DFEffects.h"
#include "DFMeadow.h"
#include "DFCharts.h"
#include "DFFigureData.h"
extern "C" {
#include "art.h"
}
#include <algorithm>
#include <mutex>
#include <QuartzCore/CABase.h>
#include <stdarg.h>
#include <vector>
#include <stdio.h>
#include <string.h>



typedef struct {
    float fog[4], lightScale[4], gain[4], mx[4], my[4], mz[4], mt[4];
    float early[4], late[4], frost[4], sward[4], opening[4], cam[4], rot[4], survey[4], mode[4];
    float fb[4];
    float back;
    float highAir, pad[2];
} U;

// Keep in sync with U in Dawnforge.metal.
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


static id<MTLDevice> dev;
static id<MTLCommandQueue> queue;
static id<MTLTexture> ground, craft, strata, yarn, ridges, cloudbanks;
static id<MTLSamplerState> materialSampler;
static id<MTLLibrary> library;
static CAMetalLayer *displayLayer;
static id<CAMetalDrawable> frameDrawable;
static bool requestedDrawable;
static id<MTLTexture> defaultColor, defaultDepth;
static char lastError[512];
static int glReady;
static bool debugDraws;
static bool tileDepth, memoryPressure, packedTerrain;
static const char *rendererName = "Dawnforge Metal";

static void fail(const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(lastError, sizeof lastError, fmt, ap);
    va_end(ap);
    fprintf(stderr, "DFMetalGL: %s\n", lastError);
}
const char *dfGLLastError(void) { return lastError; }
int dfMetalMemoryPressure(void) { return memoryPressure; }
int dfMetalTileDepth(void) { return tileDepth; }
const char *dfGLRendererName(void) { return rendererName; }
void *dfGLDevice(void) { return (void *)dev; }

// ---------------------------------------------------------------------------
// Objects
#define MAX_TEX 2048
#define MAX_BUF 1024
#define MAX_PROG 256
#define MAX_FBO 64
#define MAX_RBO 64

typedef struct {
    int used;
    id<MTLTexture> tex;
    int w, h;
    GLenum fmt;
    int minFilter, magFilter, wrapS, wrapT;
    bool sampled;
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
    id<MTLBuffer> metal;
    uint8_t *data;
    size_t size;
} Buf;

typedef struct {
    int used;
    int kind;
    id<MTLRenderPipelineState> pipes[2];
    U u;
} Prog;

static Tex gTex[MAX_TEX];
static Rbo gRbo[MAX_RBO];
static Fbo gFbo[MAX_FBO];
static Buf gBuf[MAX_BUF];
static Prog gProg[MAX_PROG];

// state
static GLuint gBoundTex[2], gActiveUnit = GL_TEXTURE0;
static GLuint gBoundBuf[2]; // ARRAY, ELEMENT
static GLuint gUseProg, gCurFbo, gCurDepth;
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
static DFMetalMetrics metrics;
// Snapshot at submission. A display failure can surface three frames
// later, after the size, pass count and upload ring have changed.
struct Submission {
    unsigned sequence, draws, passes, uploadBytes, width, height;
    unsigned triangles, shadowTriangles, shadowSize, shadowDraws, blits, allocatedKiB;
    unsigned stagingBytes;
    bool layered;
};
// Private material sources are separate from geometry and the stream ring.
static unsigned sequence, blitCount, stagingBytes;
static bool traceGPU, interrupted, disableTileDepth;
#ifdef DF_REPLAY_AUDIT
static bool traceStartup, traceFirstFrame;
static double startupBegan;
// The working set while an upload is pending is different from the one
// visible on the first title frame. Measure at the same boundaries even
// if the renderer changes how many commands it records.
static void startupFootprint(const char *stage) {
    if (!traceFirstFrame) return;
    const double elapsed=(CACurrentMediaTime()-startupBegan)*1000.;
    task_vm_info_data_t v={};
    mach_msg_type_number_t count=TASK_VM_INFO_COUNT;
    if (task_info(mach_task_self(),TASK_VM_INFO,(task_info_t)&v,&count)!=KERN_SUCCESS ||
        count<TASK_VM_INFO_REV1_COUNT) {
        fprintf(stderr,"Startup %s footprint unavailable\n",stage);
        return;
    }
    fprintf(stderr,"Startup sample %s %.4f ms, %llu KiB Metal, %llu KiB resident, "
            "%llu KiB footprint, %llu KiB peak resident\n",stage,elapsed,
            (unsigned long long)(dev.currentAllocatedSize/1024),
            (unsigned long long)(v.resident_size/1024),(unsigned long long)(v.phys_footprint/1024),
            (unsigned long long)(v.resident_size_peak/1024));
}
#endif
static bool layeredShadows, avoidLayeredShadows;
static MTLCommandBufferDescriptor *checkedCommands;
static Submission submitted() {
    return {++sequence,metrics.draws,metrics.passes,metrics.uploadBytes,
            (unsigned)defaultDepth.width,(unsigned)defaultDepth.height,
            metrics.triangles,metrics.shadowTriangles,metrics.shadowSize,metrics.shadowDraws,
            blitCount,traceGPU ? (unsigned)(dev.currentAllocatedSize/1024) : 0,
            stagingBytes,layeredShadows && metrics.shadowDraws>0};
}
int dfMetalInterrupted(void) { return interrupted; }
static const char *encoderStatus(MTLCommandEncoderErrorState state) {
    switch (state) {
        case MTLCommandEncoderErrorStateUnknown: return "unknown";
        case MTLCommandEncoderErrorStateCompleted: return "completed";
        case MTLCommandEncoderErrorStateAffected: return "affected";
        case MTLCommandEncoderErrorStatePending: return "pending";
        case MTLCommandEncoderErrorStateFaulted: return "faulted";
        default: return "unrecognized";
    }
}
static void commandFailure(id<MTLCommandBuffer> buffer, const Submission &s) {
    NSError *e=buffer.error;
    // Even a blit earlier in the same command buffer may be incomplete.
    // Don't use any resident cache again until the renderer is rebuilt.
    interrupted=true;
    if ([e.domain isEqualToString:MTLCommandBufferErrorDomain]) {
        if (e.code==MTLCommandBufferErrorOutOfMemory || e.code==MTLCommandBufferErrorMemoryless)
            memoryPressure=true;
        if (e.code==MTLCommandBufferErrorMemoryless) disableTileDepth=true;
        // A failed command can have several pending encoders. A rebuild
        // keeps both depth maps but lowers the simultaneous target count
        // if that particular submission used a layered shadow pass.
        if (s.layered && e.code==MTLCommandBufferErrorOutOfMemory)
            avoidLayeredShadows=true;
    }
    fail("command %u failed (%s %ld) at %ux%u, %u passes, %u draws, %u upload bytes, "
         "%lu KiB Metal, %llu KiB recommended working set. %s",s.sequence,
         e.domain.UTF8String ?: "unknown",(long)e.code,s.width,s.height,s.passes,s.draws,
         s.uploadBytes,(unsigned long)(dev.currentAllocatedSize/1024),
         (unsigned long long)(dev.recommendedMaxWorkingSetSize/1024),
         e.localizedDescription.UTF8String ?: "No description");
    if (traceGPU) {
        fprintf(stderr,"DFMetalGL command %u, %u KiB at submission, %u blits, "
                "frame %u triangles, %u shadow draws, %u shadow triangles, %u staged texture bytes, %u square, %s\n",
                s.sequence,s.allocatedKiB,s.blits,s.triangles,s.shadowDraws,s.shadowTriangles,
                s.stagingBytes,s.shadowSize,!s.shadowDraws ? "no shadows" : s.layered ? "layered" : "separate");
        for (id<MTLCommandBufferEncoderInfo> info in e.userInfo[MTLCommandBufferEncoderInfoErrorKey])
            fprintf(stderr,"DFMetalGL command %u, encoder %s, state %s (%ld)\n",
                    s.sequence,info.label.UTF8String ?: "unlabeled",encoderStatus(info.errorState),
                    (long)info.errorState);
    }
}


// The simulator SDK omits both presentedTime and addPresentedHandler:.
// Leave the display columns unreported there. GPU completion on its
// own cannot establish that a drawable reached the screen.
#if !TARGET_OS_SIMULATOR
// Drawable callbacks run on Metal's queues. They only deposit timings in
// this bounded ring, never touching the game, renderer resources or CSV.
// Delay collection by eight callbacks to avoid waiting on the display.
struct DisplayStamp {
    int frame = -1;
    double time = 0, delay = 0;
};
static std::mutex displayLock;
static const int history = 32, delayFrames = 8;
static DisplayStamp timing[history];
static unsigned profileGeneration;

static void trackDrawable(id<CAMetalDrawable> drawable, int frame) {
    if (frame < 0) return;
    unsigned generation = profileGeneration;
    double queued = CACurrentMediaTime();
    [drawable addPresentedHandler:^(id<MTLDrawable> shown) {
        double time = shown.presentedTime;
        std::lock_guard<std::mutex> guard(displayLock);
        DisplayStamp &slot = timing[frame % history];
        if (generation == profileGeneration && frame > slot.frame)
            slot = {frame,time,time > 0 ? (time - queued)*1000. : 0};
    }];
    if (frame >= delayFrames) {
        std::lock_guard<std::mutex> guard(displayLock);
        int index = frame - delayFrames;
        const DisplayStamp &sample = timing[index % history];
        if (sample.frame == index) {
            metrics.displayFrame = sample.frame;
            metrics.displaySeconds = sample.time;
            metrics.displayDelayMs = sample.delay;
        }
    }
}
#endif
// The private maps need their source buffers only until the last
// blit. Let the GPU copy those while the CPU builds the landscape.
// Keep this command separate from the three frame fences. An upload
// failure still invalidates the whole renderer at the same boundary
// as a failed terrain draw, including in a recovery or shutdown.
static id<MTLCommandBuffer> paintFence;
static Submission paintWork;
void dfMetalSubmitPaint(void) {
    if (!cmd) return;
    assert(!paintFence && !enc && !metrics.passes && !metrics.draws);
    paintFence=cmd;
    cmd=nil;
    paintWork=submitted();
#ifdef DF_REPLAY_AUDIT
    startupFootprint("paint");
#endif
    [paintFence commit];
    metrics={};
}

static bool finishWork(id<MTLCommandBuffer> c,const Submission &work) {
    [c waitUntilCompleted];
#ifdef DF_REPLAY_AUDIT
    if (c.GPUEndTime > c.GPUStartTime) metrics.gpuMs += (c.GPUEndTime-c.GPUStartTime)*1000.;
    if (traceFirstFrame && work.width && work.draws) {
        startupFootprint("title");
        traceFirstFrame=false;
    }
    if (traceStartup && work.sequence<=5)
        fprintf(stderr,"Startup command %u status %ld, %u KiB, %u bytes, %u passes, %u blits, "
                "%u draws, %u triangles, %u staged texture bytes, %.4f ms GPU\n",work.sequence,(long)c.status,
                work.allocatedKiB,work.uploadBytes,work.passes,work.blits,work.draws,
                work.triangles,work.stagingBytes,(c.GPUEndTime-c.GPUStartTime)*1000.);
#endif
    bool ok=c.status!=MTLCommandBufferStatusError;
    if (!ok) commandFailure(c,work);
    [c release];
    return ok;
}
static void commitWait(void) {
    endEncoder();
    if (paintFence) {
        bool ok=finishWork(paintFence,paintWork);
        paintFence=nil;
        if (!ok) {
            [cmd release];
            cmd=nil;
            return;
        }
    }
    if (cmd) {
        id<MTLCommandBuffer> c=cmd;
        cmd=nil;
        Submission work=submitted();
        [c commit];
        finishWork(c,work);
    }
}
static id<MTLCommandBuffer> command(void) {
    if (!cmd) {
        blitCount=stagingBytes=0;
        // Held across run-loop pools. Encoder state reporting is opt-in.
        cmd = [(checkedCommands ? [queue commandBufferWithDescriptor:checkedCommands]
                                : [queue commandBuffer]) retain];
        if (!cmd) {
            interrupted=true;
            fail("Metal returned no command buffer");
        }
    }
    return cmd;
}

// A missing encoder can otherwise silently leave a partial hill, type
// sheet or shadow map in a cache that the next frame considers current.
// Preserve the first error and let the host rebuild at the frozen tick.
static void missingEncoder(NSString *name) {
    if (interrupted) return;
    interrupted=true;
    fail("Metal returned no encoder for %s",name.UTF8String);
}
static id<MTLBlitCommandEncoder> beginUpload(NSString *name) {
    auto blit=[command() blitCommandEncoder];
    if (!blit) missingEncoder(name);
    else {
        ++blitCount;
        if (traceGPU) blit.label=name;
    }
    return blit;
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
    // The final pass clears depth, draws first-person hands and then the
    // HUD. No subsequent pass samples that depth. Lighting still samples
    // the separate private world depth and both shadow layers.
    if (tileDepth && fmt==MTLPixelFormatDepth32Float && usage==MTLTextureUsageRenderTarget) {
        d.storageMode=MTLStorageModeMemoryless;
        id<MTLTexture> texture=[dev newTextureWithDescriptor:d];
        if (texture) return texture;
        tileDepth=false;
    }
    d.storageMode = fmt == MTLPixelFormatDepth32Float ? MTLStorageModePrivate : MTLStorageModeShared;
    return [dev newTextureWithDescriptor:d];
}
// Private materials use a staging buffer retained to command completion.
// Switching cloud maps on unified memory can fill the new base level
// directly, before any draw samples it. Keep the mip generation on Metal.
static bool loadMaterial(id<MTLTexture> &texture, const unsigned char *data, NSString *name,
                         NSUInteger width = DF_GROUND_EDGE, NSUInteger levels = 0,
                         NSUInteger height = 0, MTLPixelFormat format = MTLPixelFormatRGBA8Unorm,
                         bool sky = false) {
    if (!height) height = width;
    const NSUInteger row = width*(format == MTLPixelFormatRG8Unorm ? 2 : 4);
    if (!data) {
        fail("Missing material %s", name.UTF8String);
        return false;
    }
    MTLTextureDescriptor *td =
        [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format
                                                         width:width height:height mipmapped:YES];
    if (levels) td.mipmapLevelCount = levels;
    bool direct = sky && dev.hasUnifiedMemory;
    td.storageMode = direct ? MTLStorageModeShared : MTLStorageModePrivate;
    td.usage = MTLTextureUsageShaderRead;
    texture = [dev newTextureWithDescriptor:td];
    texture.label = name;
    id<MTLBuffer> upload = nil;
    if (direct)
        [texture replaceRegion:MTLRegionMake2D(0,0,width,height) mipmapLevel:0 withBytes:data bytesPerRow:row];
    else
        upload = [dev newBufferWithBytes:data length:height*row options:MTLResourceStorageModeShared];
    if (!texture || (!direct && !upload)) {
        memoryPressure=true;
        [upload release];
        fail("Unable to allocate %s", name.UTF8String);
        return false;
    }
    auto blit = beginUpload(name);
    if (!blit) {
        [upload release];
        return false;
    }
    if (upload) {
        stagingBytes+=(unsigned)(height*row);
        [blit copyFromBuffer:upload sourceOffset:0 sourceBytesPerRow:row sourceBytesPerImage:row*height
                  sourceSize:MTLSizeMake(width,height,1) toTexture:texture destinationSlice:0
            destinationLevel:0 destinationOrigin:MTLOriginMake(0,0,0)];
    }
    [blit generateMipmapsForTexture:texture];
    [blit endEncoding];
    [upload release];
    return true;
}
static bool loadMaterials(void) {
    MTLSamplerDescriptor *sd = [MTLSamplerDescriptor new];
    sd.sAddressMode = sd.tAddressMode = MTLSamplerAddressModeRepeat;
    sd.minFilter = sd.magFilter = MTLSamplerMinMagFilterLinear;
    sd.mipFilter = MTLSamplerMipFilterLinear;
    sd.maxAnisotropy = 4;
    materialSampler = [dev newSamplerStateWithDescriptor:sd];
    [sd release];
    if (!materialSampler) {
        fail("No surface sampler available");
        return false;
    }
    return loadMaterial(ground,groundSurface,@"Trail gravel, meadow strokes and relief") &&
           loadMaterial(craft,craftSurface,@"Timber, lime plaster, masonry and leaves") &&
           loadMaterial(yarn,yarnSurface,@"Wool, leather, fibers and scales",DF_YARN_EDGE);
}
enum Atmosphere { Clear, Valley, SmallSpine, Spine };
static Atmosphere atmosphere;
static void releaseAtmosphere() {
    [ridges release]; ridges = nil;
    [cloudbanks release]; cloudbanks = nil;
    atmosphere = Clear;
}
// Prepare before any scene clear so the blit cannot split a tile pass.
// At most one pair of maps is kept. The Kite Sea's cloud floor is
// visible from every altitude, including on the two lower settings.
int dfMetalPrepareSky(int quality, int kite) {
    const Atmosphere next = kite ? (quality<2 ? SmallSpine : Spine) : (quality<2 ? Clear : Valley);
    if (next!=atmosphere) {
        releaseAtmosphere();
        bool ready = true;
        if (next==Valley) {
            ready = loadMaterial(ridges,ridgeSurface,@"Mountain and forest silhouette",
                                 DF_RIDGE_WIDTH,0,DF_RIDGE_HEIGHT,MTLPixelFormatRG8Unorm,true) &&
                    loadMaterial(cloudbanks,cloudSurface,@"High and low clouds",
                                 DF_CLOUD_EDGE,0,DF_CLOUD_EDGE,MTLPixelFormatRG8Unorm,true);
        } else if (kite) {
            // Both files contain a box-filtered half-size version
            // immediately after their full-resolution base level.
            const bool low = next==SmallSpine;
            const unsigned fold = low ? DF_SPINE_WIDTH*DF_SPINE_HEIGHT*2 : 0;
            const unsigned bank = low ? DF_CLOUD_EDGE*DF_CLOUD_EDGE*4 : 0;
            ready = spineSurface && cloudSeaSurface &&
                    loadMaterial(ridges,spineSurface+fold,@"White Spine from the mail route",
                                 DF_SPINE_WIDTH>>low,6,DF_SPINE_HEIGHT>>low,MTLPixelFormatRG8Unorm,true) &&
                    loadMaterial(cloudbanks,cloudSeaSurface+bank,@"Kite Sea cloud relief",
                                 DF_CLOUD_EDGE>>low,0,0,MTLPixelFormatRGBA8Unorm,true);
        }
        if (!ready) {
            releaseAtmosphere();
            return 0;
        }
        atmosphere=next;
    }
    metrics.skyTextures = atmosphere==Clear ? 0 : 2;
    return 1;
}
// Reuse upload pages only after Metal has finished their last submission.
// Large draws spill into additional pages, without invalidating earlier offsets.
struct Stream {
    std::vector<id<MTLBuffer>> pages;
    size_t page, offset;
    id<MTLCommandBuffer> fence;
    int profileFrame = -1;
    Submission work;
};
static Stream streams[3];
static unsigned current;
static bool profileWaits;
void dfMetalResetProfile(int enabled) {
    profileWaits = enabled;
#if !TARGET_OS_SIMULATOR
    std::lock_guard<std::mutex> guard(displayLock);
    profileGeneration++;
    for (auto &stamp : timing) stamp = {};
#endif
    for (auto &stream : streams) stream.profileFrame = -1;
}
DFMetalMetrics dfMetalMetrics(void) {
    DFMetalMetrics m = metrics;
    m.allocatedKiB = (unsigned)(dev.currentAllocatedSize/1024);
    return m;
}
static bool waitFor(Stream &s) {
    if (!s.fence) return true;
    if (s.fence.status < MTLCommandBufferStatusCompleted) {
        double start = profileWaits ? CACurrentMediaTime() : 0;
        [s.fence waitUntilCompleted];
        if (profileWaits) metrics.streamWaitMs += (CACurrentMediaTime()-start)*1000.;
    }
    bool ok = s.fence.status != MTLCommandBufferStatusError;
    metrics.gpuFrame = s.profileFrame;
    if (ok && s.fence.GPUEndTime > s.fence.GPUStartTime)
        metrics.gpuMs = (s.fence.GPUEndTime - s.fence.GPUStartTime) * 1000.;
    if (!ok) commandFailure(s.fence,s.work);
    [s.fence release];
    s.fence = nil;
    return ok;
}
static id<MTLBuffer> reserveBytes(size_t bytes, size_t *offset) {
    Stream &s = streams[current];
    while (s.page < s.pages.size() && s.offset + bytes > s.pages[s.page].length) {
        s.page++;
        s.offset = 0;
    }
    if (s.page == s.pages.size()) {
        size_t capacity = std::max(bytes, size_t(2 * 1024 * 1024));
        id<MTLBuffer> buf = [dev newBufferWithLength:capacity options:MTLResourceStorageModeShared];
        if (!buf) {
            // The page may hold an atlas or resident geometry update.
            memoryPressure=interrupted=true;
            gError=GL_OUT_OF_MEMORY;
            fail("Could not allocate %zu Metal upload bytes", capacity);
            return nil;
        }
        s.pages.push_back(buf);
    }
    metrics.uploadBytes += (unsigned)bytes;
    *offset = s.offset;
    s.offset += (bytes + 255) & ~size_t(255);
    return s.pages[s.page];
}
// A world pass owns the exact vertex/index ranges submitted for opaque
// geometry. The command buffer retains those buffers through both passes.
struct Caster {
    id<MTLBuffer> vertices, indices;
    size_t vertexOffset, vertexCount, indexOffset, indexCount;
    unsigned maps;
};
static std::vector<Caster> casters;
static_assert(sizeof(DFPlantPoint)==16 && sizeof(DFGroundPlant)==48);
struct MeadowForm {
    id<MTLBuffer> vertices, indices;
    unsigned count;
};
struct MeadowRange {
    id<MTLBuffer> plants;
    size_t offset;
    unsigned form, count;
};
static MeadowForm meadow[DFPlantForms];
static std::vector<MeadowRange> plantRanges;
static id<MTLRenderPipelineState> meadowPipe, boughPipe, openBoughPipe, meadowShadowPipe, skyPipe;
static id<MTLRenderPipelineState> figurePipe, figureShadowPipe;
static id<MTLBuffer> figureStore;
static size_t storedPoints;
static struct {
    id<MTLBuffer> frame;
    size_t blocks, poses;
    unsigned instances;
} figures;

// Mesh data never changes once published. Appending to this buffer
// cannot race an earlier frame. Command buffers retain the old store
// across a growth, just like the resident terrain buffers.
#ifdef DF_REPLAY_AUDIT
const DFFigurePoint *dfStoredFigure(unsigned first,unsigned count) {
    if (!figureStore || first>storedPoints || count>storedPoints-first) return nullptr;
    return (const DFFigurePoint *)figureStore.contents+first;
}
#endif
int dfMetalStoreFigure(const DFFigurePoint *points,unsigned n) {
    if (!dev || !n) return -1;
    size_t needed=(storedPoints+n)*sizeof *points;
    if (needed>16*1024*1024) return -1;
    if (needed>figureStore.length) {
        size_t size=256*1024;
        while (size<needed) size*=2;
        id<MTLBuffer> buf=[dev newBufferWithLength:size options:MTLResourceStorageModeShared];
        if (!buf) return -1;
        buf.label=@"Character meshes in bind space";
        if (storedPoints) memcpy(buf.contents,figureStore.contents,storedPoints*sizeof *points);
        [figureStore release];
        figureStore=buf;
    }
    int start=(int)storedPoints;
    memcpy((DFFigurePoint *)figureStore.contents+start,points,n*sizeof *points);
    storedPoints+=n;
    metrics.uploadBytes+=n*sizeof *points;
    return start;
}
static void issueFigures(id<MTLRenderCommandEncoder> encoder,unsigned layers) {
    [encoder setVertexBuffer:figureStore offset:0 atIndex:0];
    [encoder setVertexBuffer:figures.frame offset:figures.blocks atIndex:2];
    [encoder setVertexBuffer:figures.frame offset:figures.poses atIndex:3];
    [encoder drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0
                vertexCount:DFBlockSize*DFVerticesPerFace instanceCount:figures.instances*layers];
}
static bool loadMeadow() {
    for (unsigned k=0;k<DFPlantForms;++k) {
        DFPlantMesh mesh;
        dfMeadowMesh(k,&mesh);
        auto &form = meadow[k];
        form.vertices = [dev newBufferWithBytes:mesh.point length:mesh.points*sizeof *mesh.point
                                        options:MTLResourceStorageModeShared];
        form.indices = [dev newBufferWithBytes:mesh.index length:mesh.indices*sizeof *mesh.index
                                       options:MTLResourceStorageModeShared];
        form.count = mesh.indices;
        if (!form.vertices || !form.indices) {
            fail("Could not allocate meadow mesh %u",k);
            return false;
        }
    }
    return true;
}
static void drawPlants(id<MTLRenderCommandEncoder> encoder, const MeadowRange &range, unsigned layers) {
    const auto &form = meadow[range.form];
    [encoder setVertexBuffer:form.vertices offset:0 atIndex:0];
    [encoder setVertexBuffer:range.plants offset:range.offset atIndex:2];
    [encoder drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:form.count indexType:MTLIndexTypeUInt16
                      indexBuffer:form.indices indexBufferOffset:0 instanceCount:range.count*layers];
}
static DFLighting frameLight;
#ifdef DF_REPLAY_AUDIT
static int darkLamps;
void dfMetalDarkLamps(int keepPositions) { darkLamps=keepPositions ? 1 : -1; }
#endif
static unsigned floorField, roomBlockers;
static bool lightingWorld, compositePending;
static float highAir;
static id<MTLTexture> shadowLayers, lightDepth[DFShadowLevels], worldDepth, worldSurface;
#ifdef DF_REPLAY_AUDIT
static bool compareTerrainShadows;
static id<MTLBuffer> shadowCheck;
#endif
static id<MTLRenderPipelineState> shadowPipe, compositePipe, shelterPipe, particlePipe, impressionPipe, studioPipe, fabricPipe, crossingPipe;
static const DFEffectBatch *effectBatch;

static void releaseShadowMaps() {
#ifdef DF_REPLAY_AUDIT
    [shadowCheck release];
    shadowCheck=nil;
#endif
    for (auto &map : lightDepth) { [map release]; map = nil; }
    [shadowLayers release];
    shadowLayers = nil;
}
static bool prepareShadowMaps(unsigned size) {
    if (shadowLayers && shadowLayers.width == size) return true;
    releaseShadowMaps();
    constexpr MTLPixelFormat format = MTLPixelFormatDepth16Unorm;
    auto desc = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format
                     width:size height:size mipmapped:NO];
    desc.storageMode = MTLStorageModePrivate;
    desc.usage = MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead;
    desc.textureType = MTLTextureType2DArray;
    desc.arrayLength = DFShadowLevels;
    shadowLayers = [dev newTextureWithDescriptor:desc];
    shadowLayers.label = @"Character and landscape shadows";
    // These are references to the layers, no copies. Each is also a
    // render target on GPUs without layered depth rendering.
    for (int i=0; i<DFShadowLevels; ++i) {
        lightDepth[i] = [shadowLayers newTextureViewWithPixelFormat:format
                            textureType:MTLTextureType2D levels:NSMakeRange(0,1)
                            slices:NSMakeRange(i,1)];
        lightDepth[i].label = i == 0 ? @"Character shadows" : @"Landscape shadows";
        if (!lightDepth[i]) {
            fail("Unable to allocate %u-square shadow cascade %d",size,i);
            memoryPressure=true;
            gError = GL_OUT_OF_MEMORY;
            releaseShadowMaps();
            return false;
        }
    }
    return true;
}

static simd_float4 axisWithOffset(simd_float3 axis, float offset) {
    return simd_make_float4(axis, offset);
}
// Project a second depth layer onto the physical wall just inside its
// glass, in front of the opaque backing but behind the mullions. A chair,
// a character or a shutter can interrupt either shaft independently.
static void archProjection(const DFInterior &h, DFShadowView &v,
                           float phase, float daylight, float resolution) {
    const simd_float3 inward={h.tx,0,h.tz}, along={-h.tz,0,h.tx}, up={0,1,0};
    const float shear=.49f*cosf(phase);
    const float drop=.37f+.46f*std::max(0.f,sinf(phase));
    const simd_float3 dir=simd_normalize(-inward-shear*along+drop*up);
    const DFArch &one=h.glass[0], &two=h.glass[h.windows-1];
    const simd_float3 mid={.5f*(one.x+two.x),one.base+.56f*one.height,.5f*(one.z+two.z)};
    float radius=1.23f;
    for (int i=0;i<h.windows;++i) {
        const DFArch &f=h.glass[i];
        float center=simd_dot(along,simd_float3{f.x,f.base,f.z}-mid);
        float y=f.base-mid.y;
        auto rgb=[](unsigned c) {
            return simd_float3{float(c>>16),float((c>>8)&255),float(c&255)}/255.f;
        };
        bool stained=f.color[1]!=0;
        simd_float3 tint=rgb(f.color[0]);
        if (stained) {
            tint=(tint+rgb(f.color[1])+rgb(f.color[2]))/3.f;
            for (int j=0;j<3;++j) {
                simd_float3 c=rgb(f.color[j]);
                frameLight.dyes[i][j]=axisWithOffset(c*c,0);
            }
        }
        float transmission=.73f-.33f*frameLight.skyFill.w;
        frameLight.glass[i]=axisWithOffset(simd_mix(simd_float3{1,.853f,.65f},tint,transmission),
                                            stained ? h.tx : 0.f);
        frameLight.arch[i]={center,y,f.radius,f.arch>1.f ? -f.height : f.height};
        radius=std::max(radius,.16f+std::max(std::abs(center)+f.radius,
                     std::max(-y,y+f.height+f.radius*std::max(0.f,f.arch))));
    }
    const simd_float3 x=along-shear*inward, y=up+drop*inward;
    float span=std::max(12.f,2.f*h.extent);
    v.x=axisWithOffset(x,-simd_dot(mid,x))/radius;
    v.y=axisWithOffset(y,-simd_dot(mid,y))/radius;
    v.z=axisWithOffset(inward,-simd_dot(mid,inward))/span;
    v.scale={resolution,1.f/resolution,radius,2*radius/resolution};
    v.motion.z=span;
    v.motion.w=simd_dot(dir,inward);
    frameLight.shaft=axisWithOffset(dir,one.arch);
    frameLight.chamber.z=float(h.windows);
    frameLight.chamber.w=daylight;
}

// Use height as depth, so the near plane excludes the opaque ceiling
// while rafters, arches and beams below that plane cast real shadows.
static void hallProjection(const DFInterior &h, DFShadowView &v, simd_float3 eye,
                           simd_float3 ahead, float resolution, bool far) {
    const float whole=h.extent+.82f*h.roof+.55f;
    const float radius=h.windows ? whole : far ? std::min(whole,24.f) : 6.1f;
    const float spacing=2.f*radius/resolution;
    const simd_float3 target=eye+ahead*(far ? 8.4f : 3.78f);
    float x=0,z=0;
    if (radius<whole) {
        x=roundf(target.x/spacing)*spacing;
        z=roundf(target.z/spacing)*spacing;
    }
    float span=h.roof+6.f;
    v.x=simd_float4{1,-h.keyX,0,-x}/radius;
    v.y=simd_float4{0,-h.keyZ,1,-z}/radius;
    v.z=simd_float4{0,-1,0,h.roof}/span;
    v.scale={resolution,1.f/resolution,radius,spacing};
    v.motion.z=span;
    v.motion.w=-frameLight.sun.y;
}

void dfMetalBeginWorld(const DFEnvironment *env) {
    figures={};
    casters.clear();
    plantRanges.clear();
    lightingWorld = true;
    highAir = env->valley && env->quality>=2 ?
        std::max(0.f,1.f-.79f*env->mist-.94f*env->fog-.61f*env->cloud) : 0.f;
    compositePending = false;
    worldDepth = gRbo[gFbo[gCurFbo].depthRbo].tex;
    worldSurface = gTex[gFbo[gCurFbo].colorTex].tex;
    const DFRoomShade &field=env->roomShade;
    floorField=env->quality>0 ? field.texture : 0;
    roomBlockers=env->quality>=2 ? field.blockers : 0;
    metrics.floorBytes=floorField ? field.bytes-field.blockerBytes : 0;
    metrics.blockerBytes=roomBlockers ? field.blockerBytes : 0;
    frameLight.grade={};
    frameLight.floorField={field.scaleX,field.scaleZ,floorField ? .41f : 0.f,roomBlockers ? field.bias : 0.f};
    const float s = sinf(env->yaw), c = cosf(env->yaw);
    const float sp = sinf(env->pitch), cp = cosf(env->pitch);
    simd_float3 eye = {env->x,env->y,env->z};
    simd_float3 right = {c,0,-s}, up = {s*sp,cp,c*sp}, ahead = {s*cp,-sp,c*cp};
    const float sx = 1.f / (1.36f * env->lens);
    frameLight.eye = axisWithOffset(eye, env->seconds);
    frameLight.right = axisWithOffset(right * sx * env->wide, env->clipOffset * .5f);
    frameLight.up = axisWithOffset(up / (1.8133f * env->lens), (1.f + env->clipScale) * .5f);
    frameLight.forward = axisWithOffset(ahead - right * sx * env->shift -
                                       up * (env->verticalShift / (1.8133f * env->lens)), env->wind);

    // The sun travels east to west. Below the horizon the diffuse sky and
    // reflected light take over, with a softer moonlit key for visibility.
    float phase = (env->minute - 360.f) * (float(M_PI) / 720.f);
    float sunHeight = std::max(0.f, sinf(phase));
    float day = std::clamp(env->day,0.f,1.f);
    float cloud = std::clamp(env->cloud,0.f,1.f);
    float warm = 4.f * day * (1.f-day) * (1.f-cloud);
    bool exterior = env->exterior;
    simd_float3 key = exterior ? simd_float3{cosf(phase), .49f + .94f*sunHeight, -.45f}
                               : simd_float3{-.58f, .82f, -.61f};
    // Match the azimuth of the painted dawn over the White Spine.
    // Lift the broad key above the ridge to keep the landing in light.
    const bool kite=env->kite && env->quality>=2;
    if (kite) key={-.294f,.68f,.937f};
    bool cabinet=env->studio==DFKeepsakeStudio;
    bool studio = env->studio && env->quality>=2;
    if (studio) key = {-.68f,.71f,-1.f};
    // The cottage and the inn share a facade. Slide the sunlit panes
    // across the room with the clock and dim them under the real front
    // at the door. The time and weather in the room itself stay intact.
    bool room = env->shelter;
    float beam = day*std::max(0.f,1.f-.87f*cloud-.48f*env->fog-.36f*env->rain);
    if (room) key = {.91f*cosf(phase),.30f+.427f*sunHeight,1.f};
    const DFInterior *hall=env->interior;
    frameLight.chamber=frameLight.air=frameLight.shaft=frameLight.skyFill=simd_float4{};
    if (hall) {
        // Reflected skylight remains at the lower qualities. Only the
        // projection itself needs the second shadow map. Warm fixtures
        // keep their independent power when the sun drops below the sill.
        float h=sinf(phase);
        float sky=std::clamp((h+.17365f)/.605f,0.f,1.f);
        sky=sky*sky*(3.f-2.f*sky);
        float dusk=4.f*sky*(1.f-sky);
        dfInteriorLamps(hall,env->seconds,sky);
        if (hall->windows) {
            simd_float3 fill=simd_mix(simd_float3{-.302f,-.216f,-.096f},
                                       simd_float3{.012f,.018f,.023f},sky);
            fill+=simd_float3{.153f,.052f,-.031f}*dusk;
            frameLight.skyFill=axisWithOffset(fill,dusk);
        }
        key={hall->keyX,1.f,hall->keyZ};
        frameLight.chamber={hall->temperature,hall->haze,0,0};
        auto g=hall->grade;
        frameLight.grade={g.dx,g.dz,g.bias,g.top};
        unsigned ink=hall->air;
        frameLight.air=simd_float4{float(ink>>16),float((ink>>8)&255),float(ink&255),0}/255.f;
        frameLight.air.w=hall->tide;
    }
    simd_float3 sun = simd_normalize(key);
    bool cast = (exterior || studio || kite) && env->quality>=2;
    float strength = studio ? .22f : cast ? (.09f + .25f*day) * (1.f - .78f*cloud) : 0.f;
    if (kite) strength=.245f*day;
    if (room) {
        cast = env->quality>=2 && beam>.015f;
        strength = cast ? beam : 0.f;
    }
    if (hall) {
        cast=env->quality>=2;
        strength=cast ? .22f : 0.f;
    }
    frameLight.sun = axisWithOffset(sun, strength);
    frameLight.ambience = {day, cloud, env->rain, exterior ? 1.f : 0.f};
    const simd_float3 solar = {cosf(phase),.16f+1.32f*sinf(phase),-.45f};
    frameLight.sky = axisWithOffset(simd_normalize(solar),0);
    frameLight.weather = {env->mist,env->fog,env->snow,env->lying};
    const unsigned resolution = env->quality >= 3 ? 1536 : 1024;
    frameLight.detail = {float(env->quality), 1.f/resolution, exterior ? .36f : .50f, warm};
    frameLight.local = {0,float(studio),float(env->shelter),day};

    if (!cast) {
        if (env->quality < 2 && shadowLayers) releaseShadowMaps();
    } else if (!prepareShadowMaps(resolution)) {
        frameLight.sun.w = 0;
        cast = false;
    }
    // Two 16-bit orthographic maps have the same storage as the former
    // single 32-bit texture. A 96 m span resolves about 1.47 mm of depth.
    // The fitting room is small enough to use the second layer for
    // light through the window. Keep both anchored to the dais when
    // zooming. The same casters, texture and pipeline serve both lights.
    const float range = studio ? 8.f : 96.f;
    for (int i=0; cast && i<DFShadowLevels; ++i) {
        if (hall) {
            auto &v=frameLight.shadow[i];
            v.motion={env->seconds,0,0,0};
            if (i && hall->windows)
                archProjection(*hall,v,phase,.07f+.93f*std::min(1.f,2.46f*sunHeight),resolution);
            else
                hallProjection(*hall,v,eye,ahead,resolution,i!=0);
            continue;
        }
        if (room) {
            // Each layer is an oblique orthographic projection onto one
            // opening. Clip the exterior wall and the opaque glass backing
            // at the near plane. Keep both maps fixed to their frames.
            constexpr float radius = 1.26f, span = 10.5f;
            auto &view = frameLight.shadow[i];
            float center = i ? DFWindowX : -DFWindowX;
            view.x = simd_float4{1,0,-key.x,key.x*DFWindowZ-center}/radius;
            view.y = simd_float4{0,1,-key.y,key.y*DFWindowZ-DFWindowY}/radius;
            view.z = simd_float4{0,0,-1,DFWindowZ}/span;
            view.scale = {float(resolution),1.f/resolution,radius,2.f*radius/resolution};
            view.motion = {env->seconds,env->wind,span,sun.z};
            continue;
        }
        // The keepsake case is closed at the back. Aim its rim light
        // across the open front so the velvet lid cannot mask the lamp.
        simd_float3 dir = studio && i ? simd_normalize(cabinet ? simd_float3{.97f,.56f,.10f} :
                                                                simd_float3{.75f,.58f,.82f}) : sun;
        const simd_float3 u = simd_normalize(simd_cross(simd_float3{0,1,0},dir));
        const simd_float3 v = simd_cross(dir,u);
        // Rime is 14 m down the chase camera. In the high turn the
        // island needs to stay in the outer map as the wings bank.
        const float radius = cabinet ? 2.68f : studio ? 2.07f :
                             kite ? (i == 0 ? 10.5f : 32.f) : i == 0 ? 6.6f : 22.f;
        const simd_float3 center = cabinet ? simd_float3{-.34f,.90f,0} :
                                   studio ? simd_float3{0,1.32f,0} :
                                   kite ? eye + ahead * (i == 0 ? 14.f : 25.f) :
                                   eye + ahead * (i == 0 ? 4.25f : 10.5f);
        const float metres = 2.f*radius/resolution;
        auto axis = [&](simd_float3 a) {
            float offset = -roundf(simd_dot(a,center)/metres) * metres;
            return axisWithOffset(a/radius,offset/radius);
        };
        auto &view = frameLight.shadow[i];
        view.x = axis(u);
        view.y = axis(v);
        view.z = axisWithOffset(-dir / range,.5f + simd_dot(center,dir)/range);
        view.scale = {float(resolution),1.f/resolution,radius,metres};
        view.motion = {env->seconds,env->wind,range,0};
    }
    // Dust needs the current room's projected glass and shadow axes.
    effectBatch = &dfFXPrepare(frameLight,hall);
#ifdef DF_REPLAY_AUDIT
    if (darkLamps && !displayLayer) {
        if (darkLamps<0) frameLight.local.x=0;
        else for (int i=0;i<int(frameLight.local.x);i++)
            frameLight.lights[i].tint.xyz=simd_float3{0,0,0};
    }
    darkLamps=0;
#endif
    metrics.localLights = (unsigned)frameLight.local.x;
}

// Matrices are the exact snapped orthographic views used by casterPosition.
// Reject only if the entire expanded block is outside a single clip plane.
// Each axis is affine, so dot(abs(axis),halfSize) bounds every corner.
static bool reachesMap(const DFShadowView &view,simd_float3 center,simd_float3 extent) {
    // dfBend: the strongest grass bend is .089*(.4+wind)*1.6.
    // Cover gusts, leaf lift, and rounding at a shared edge as well.
    extent += .25f*(1.f+fabsf(view.motion.y));
    auto beyond=[&](simd_float4 axis,float lo,float hi) {
        float x=simd_dot(axis.xyz,center)+axis.w;
        float r=simd_dot(simd_abs(axis.xyz),extent);
        return x-r>hi || x+r<lo;
    };
    return !beyond(view.x,-1,1) && !beyond(view.y,-1,1) && !beyond(view.z,0,1);
}

#ifdef DF_REPLAY_AUDIT
static bool allTerrainShadows;
#endif
unsigned dfMetalCasterMark(void) {
    return (unsigned)casters.size();
}
unsigned dfMetalShadowMask(float x0,float y0,float z0,float x1,float y1,float z1) {
    constexpr unsigned all=(1u<<DFShadowLevels)-1;
    if (!lightingWorld || frameLight.sun.w<=0 || x1<x0 || y1<y0 || z1<z0) return all;
#ifdef DF_REPLAY_AUDIT
    if (allTerrainShadows) return all;
#endif
    simd_float3 lo={x0,y0,z0}, hi={x1,y1,z1};
    unsigned maps=0;
    for (int i=0;i<DFShadowLevels;++i)
        if (reachesMap(frameLight.shadow[i],(lo+hi)*.5f,(hi-lo)*.5f)) maps |= 1u<<i;
    return maps;
}
void dfMetalBoundCasters(unsigned first,unsigned maps) {
    if (first>=casters.size()) return;
    for (size_t k=first;k<casters.size();++k) casters[k].maps &= maps;
}

static bool encodeShadows(bool includeAll) {
    unsigned layers = layeredShadows ? DFShadowLevels : 1;
    for (int i=0; i<DFShadowLevels; i+=layers) {
        MTLRenderPassDescriptor *pass = [MTLRenderPassDescriptor renderPassDescriptor];
        pass.renderTargetArrayLength = layers;
        pass.depthAttachment.texture = layeredShadows ? shadowLayers : lightDepth[i];
        pass.depthAttachment.loadAction = MTLLoadActionClear;
        pass.depthAttachment.storeAction = MTLStoreActionStore;
        pass.depthAttachment.clearDepth = 1;
        auto shadow = [command() renderCommandEncoderWithDescriptor:pass];
        if (!shadow) {
            missingEncoder(pass.depthAttachment.texture.label);
            return false;
        }
        shadow.label = pass.depthAttachment.texture.label;
        [shadow setRenderPipelineState:shadowPipe];
        [shadow setDepthStencilState:dsLessW];
        [shadow setDepthBias:1.f slopeScale:.68f clamp:.001f];
        [shadow setVertexBytes:&frameLight.shadow[i] length:sizeof(DFShadowView)*layers atIndex:1];
        metrics.passes++;
        // A layered draw submits both instances together.
        unsigned views=layeredShadows ? (1u<<DFShadowLevels)-1 : 1u<<i;
        for (const auto &draw : casters) {
            if (!includeAll && !(draw.maps & views)) continue;
            [shadow setVertexBuffer:draw.vertices offset:draw.vertexOffset atIndex:0];
            if (draw.indices)
                [shadow drawIndexedPrimitives:MTLPrimitiveTypeTriangle indexCount:draw.indexCount
                                    indexType:MTLIndexTypeUInt16 indexBuffer:draw.indices
                            indexBufferOffset:draw.indexOffset instanceCount:layers];
            else
                [shadow drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:draw.vertexCount instanceCount:layers];
            metrics.shadowDraws++;
            metrics.shadowTriangles += layers*(unsigned)(draw.indices ? draw.indexCount : draw.vertexCount)/3;
        }
        if (figures.instances) {
            [shadow setRenderPipelineState:figureShadowPipe];
            issueFigures(shadow,layers);
            metrics.shadowDraws++;
            metrics.shadowTriangles+=layers*metrics.figureTriangles;
        }
        if (!plantRanges.empty()) {
            [shadow setRenderPipelineState:meadowShadowPipe];
            for (const auto &range : plantRanges) {
                drawPlants(shadow,range,layers);
                metrics.shadowDraws++;
                metrics.shadowTriangles += layers*range.count*meadow[range.form].count/3;
            }
        }
        [shadow endEncoding];
    }
    return true;
}

#ifdef DF_REPLAY_AUDIT
// Offscreen qualification only. Render the same casters, in the same
// order, with unchanged camera, wind, clothing and poses. Read all the
// stored D16 samples, including shadows hidden behind other geometry.
// These commands and their forced wait must stay out of timing runs.
static void checkTerrainShadows(void) {
    const NSUInteger side=shadowLayers.width;
    const NSUInteger layer=side*side*sizeof(uint16_t), bytes=layer*DFShadowLevels;
    if (!shadowCheck) {
        shadowCheck=[dev newBufferWithLength:bytes*2 options:MTLResourceStorageModeShared];
        shadowCheck.label=@"Terrain shadow comparison";
    }
    if (!shadowCheck || shadowCheck.length!=bytes*2) {
        fail("Missing storage for shadow comparison");
        return;
    }
    unsigned triangles[2],draws[2];
    for (int k=0;k<2;++k) {
        unsigned t=metrics.shadowTriangles, d=metrics.shadowDraws;
        if (!encodeShadows(k==0)) return;
        triangles[k]=metrics.shadowTriangles-t;
        draws[k]=metrics.shadowDraws-d;
        auto blit=beginUpload(k ? @"Bounded shadows" : @"Reference shadows");
        if (!blit) return;
        for (NSUInteger i=0;i<DFShadowLevels;++i) {
            [blit copyFromTexture:shadowLayers sourceSlice:i sourceLevel:0
                     sourceOrigin:MTLOriginMake(0,0,0) sourceSize:MTLSizeMake(side,side,1)
                         toBuffer:shadowCheck destinationOffset:k*bytes+i*layer
             destinationBytesPerRow:side*sizeof(uint16_t) destinationBytesPerImage:layer];
        }
        [blit endEncoding];
    }
    commitWait();
    if (*lastError || interrupted) return;
    const uint16_t *a=(const uint16_t *)shadowCheck.contents;
    const uint16_t *b=a+bytes/sizeof(*a);
    if (memcmp(a,b,bytes)) {
        NSUInteger i=0;
        while (a[i]==b[i]) ++i;
        fail("Shadow map %u differs at %u,%u: %u to %u",
             unsigned(i/(side*side)),unsigned(i%side),unsigned(i/side%side),a[i],b[i]);
        return;
    }
    assert(draws[0]>=draws[1] && triangles[0]>=triangles[1]);
    fprintf(stderr,"Depth check %u %s %u to %u draws %u to %u triangles\n",
            unsigned(side),layeredShadows ? "layered" : "separate",draws[0],draws[1],triangles[0],triangles[1]);
}
#endif

void dfMetalFinishWorld(void) {
    if (!lightingWorld) {
        if (enc) [enc setDepthStoreAction:MTLStoreActionDontCare];
        return;
    }
    lightingWorld = false;
    endEncoder();
    compositePending = frameLight.detail.x > 0;
    if ((casters.empty() && plantRanges.empty() && !figures.instances) || frameLight.sun.w <= 0) {
        frameLight.sun.w = 0;
        return;
    }
    metrics.shadowSize = (unsigned)shadowLayers.width;
    metrics.shadowLevels = DFShadowLevels;
#ifdef DF_REPLAY_AUDIT
    if (compareTerrainShadows && !displayLayer)
        checkTerrainShadows();
    else
#endif
        encodeShadows(false);
    casters.clear();
}

// Stay in the drawable's existing pass, after opaque composition and
// before first-person hands and the UI. One instanced, depth-aware draw.
void dfMetalDrawEffects(void) {
    if (!effectBatch || (!effectBatch->count && !effectBatch->prints)) return;
    if (!enc || gCurFbo || !worldDepth) {
        fail("No composite surface for scene particles");
        return;
    }
    if (effectBatch->prints) {
        unsigned n = effectBatch->prints;
        size_t length = n*sizeof(DFImpression), at;
        id<MTLBuffer> impressions = reserveBytes(length,&at);
        if (!impressions) return;
        memcpy((unsigned char *)impressions.contents+at,effectBatch->impressions,length);
        [enc setRenderPipelineState:impressionPipe];
        [enc setDepthStencilState:dsNone];
        [enc setVertexBuffer:impressions offset:at atIndex:0];
        [enc setFragmentBytes:&frameLight length:sizeof frameLight atIndex:1];
        [enc setFragmentTexture:worldDepth atIndex:1];
        [enc setFragmentTexture:worldSurface atIndex:0];
        [enc drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:n];
        ++metrics.draws;
        metrics.triangles += n*2;
        metrics.impressions = n;
    }
    if (!effectBatch->count) return;
    metrics.scuffs = effectBatch->scuffs;
    unsigned count = effectBatch->count;
    size_t bytes = count*sizeof(DFParticle), offset;
    id<MTLBuffer> vertices = reserveBytes(bytes,&offset);
    if (!vertices) return;
    memcpy((unsigned char *)vertices.contents+offset,effectBatch->sprites,bytes);
    [enc setRenderPipelineState:particlePipe];
    [enc setDepthStencilState:dsNone];
    [enc setVertexBuffer:vertices offset:offset atIndex:0];
    [enc setFragmentBytes:&frameLight length:sizeof frameLight atIndex:1];
    [enc setFragmentTexture:worldDepth atIndex:1];
    [enc setFragmentTexture:frameLight.sun.w>0 ? lightDepth[0] : worldDepth atIndex:2];
    [enc setFragmentTexture:craft atIndex:3];
    [enc setFragmentTexture:frameLight.sun.w>0 ? lightDepth[1] : worldDepth atIndex:4];
    [enc setFragmentSamplerState:materialSampler atIndex:3];
    [enc drawPrimitives:MTLPrimitiveTypeTriangleStrip vertexStart:0 vertexCount:4 instanceCount:count];
    ++metrics.draws;
    metrics.triangles += 2*count;
    metrics.particles += count;
    metrics.windowDust += effectBatch->windowDust;
    metrics.precipitation += effectBatch->precipitation;
}
void dfGLDrain(void) {
    commitWait();
    for (auto &s : streams) waitFor(s);
}
// CAMetalDisplayLink supplies the sole drawable for this update.
// Take ownership until present just as for the layer acquisition path.
void dfGLUseDrawable(void *drawable) {
    assert(displayLayer && drawable && !requestedDrawable && !frameDrawable);
    frameDrawable = [(id<CAMetalDrawable>)drawable retain];
    requestedDrawable = true;
}

int dfGLBeginFrame(int w, int h, void *layer) {
    if (!glReady || w <= 0 || h <= 0) return 0;
    // Warm-up and explicit offline frames have no presentation fence.
#ifdef DF_REPLAY_AUDIT
    startupFootprint("terrain");
#endif
    if (cmd || paintFence) commitWait();
#ifdef DF_REPLAY_AUDIT
    startupFootprint("ready");
#endif
    if (interrupted) return 0;
    Stream &s = streams[current];
    metrics = {};
    metrics.gpuFrame = metrics.displayFrame = -1;
    casters.clear();
    lightingWorld = compositePending = false;
    worldDepth = worldSurface = nil;
    if (!waitFor(s)) return 0;
    s.offset = s.page = 0;
    displayLayer = (CAMetalLayer *)layer;
    [frameDrawable release];
    frameDrawable = nil;
    requestedDrawable = false;
    if (defaultDepth.width == (NSUInteger)w && defaultDepth.height == (NSUInteger)h &&
        (displayLayer || (defaultColor.width == (NSUInteger)w && defaultColor.height == (NSUInteger)h)))
        return 1;
    id<MTLTexture> color = nil;
    if (!displayLayer)
        color = makeTexture(w, h, MTLPixelFormatBGRA8Unorm, NO, MTLTextureUsageRenderTarget, 1);
    auto depth = makeTexture(w, h, MTLPixelFormatDepth32Float, NO, MTLTextureUsageRenderTarget, 1);
    if ((!displayLayer && !color) || !depth) {
        [color release]; [depth release];
        memoryPressure=true;
        fail("Unable to allocate %dx%d surface", w, h);
        return 0;
    }
    [defaultColor release]; [defaultDepth release];
    defaultColor = color;
    defaultDepth = depth;
    gFboContent[0] = 0;
    return 1;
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
    int key = (t->minFilter == GL_LINEAR || t->minFilter == GL_LINEAR_MIPMAP_NEAREST ||
               t->minFilter == GL_LINEAR_MIPMAP_LINEAR ? 1 : 0) | (t->magFilter == GL_LINEAR ? 2 : 0) |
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
    d.mipFilter = (key & 16) ? MTLSamplerMipFilterLinear : MTLSamplerMipFilterNotMipmapped;
    d.maxAnisotropy = (key & 16) ? 4 : 1;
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

// Expand the multi-channel paint sources into RGBA8 rows.
static void convertToRGBA(uint8_t *dst, const uint8_t *src, int w, int h, GLenum fmt, GLenum type,
                          int align) {
    int bpp = fmt == GL_RGBA ? 4 : fmt == GL_RGB ? (type == GL_UNSIGNED_SHORT_5_6_5 ? 2 : 3)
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
    if (fmt == GL_ALPHA || fmt == GL_LUMINANCE) {
        // The ground grain and type sheets are immutable R8 textures.
        // The grain already has its own paint-authored mip chain.
        [t->tex replaceRegion:MTLRegionMake2D(x,y,w,h) mipmapLevel:level
                    withBytes:data bytesPerRow:alignUp(w,gUnpackAlign)];
        if (fmt == GL_ALPHA && !level && t->tex.mipmapLevelCount > 1) {
            endEncoder();
            auto blit = beginUpload(@"Type sheet mipmaps");
            if (!blit) return;
            [blit generateMipmapsForTexture:t->tex];
            [blit endEncoding];
        }
        return;
    }
    // The offline RGB565 mip chains put blue in the low five bits.
    // Metal can sample them directly. District textures can also be
    // reassigned after use and must still update on the command queue.
    bool packed=t->tex.pixelFormat==MTLPixelFormatB5G6R5Unorm;
    if (packed && (fmt!=GL_RGB || type!=GL_UNSIGNED_SHORT_5_6_5)) {
        fail("Wrong source format for a packed terrain upload");
        gError=GL_INVALID_OPERATION;
        return;
    }
    if (t->sampled) {
        // replaceRegion is a CPU write. Order updates to previously sampled
        // atlas pages on the same GPU queue as the draws using those pages.
        endEncoder();
        unsigned pitch=(unsigned)w*(packed ? 2u : 4u);
        size_t start, bytes = (size_t)pitch * h;
        id<MTLBuffer> staging = reserveBytes(bytes, &start);
        if (!staging) return;
        uint8_t *dst=(uint8_t *)staging.contents+start;
        if (packed) {
            unsigned sourcePitch=alignUp(pitch,gUnpackAlign);
            if (sourcePitch==pitch) memcpy(dst,data,bytes);
            else for (int row=0;row<h;row++)
                memcpy(dst+row*pitch,(const uint8_t *)data+row*sourcePitch,pitch);
        } else convertToRGBA(dst,(const uint8_t *)data,w,h,fmt,type,gUnpackAlign);
        auto blit = beginUpload(@"Atlas update");
        if (!blit) return;
        [blit copyFromBuffer:staging sourceOffset:start sourceBytesPerRow:pitch
          sourceBytesPerImage:bytes sourceSize:MTLSizeMake(w,h,1)
                    toTexture:t->tex destinationSlice:0 destinationLevel:level
            destinationOrigin:MTLOriginMake(x,y,0)];
        [blit endEncoding];
        return;
    }
    if (packed) {
        [t->tex replaceRegion:MTLRegionMake2D(x,y,w,h) mipmapLevel:level
                    withBytes:data bytesPerRow:alignUp(w*2,gUnpackAlign)];
        return;
    }
    uint8_t *tmp = (uint8_t *)malloc((size_t)w * h * 4);
    if (!tmp) {
        memoryPressure=interrupted=true;
        gError=GL_OUT_OF_MEMORY;
        fail("Could not convert a %dx%d texture upload", w, h);
        return;
    }
    convertToRGBA(tmp, (const uint8_t *)data, w, h, fmt, type, gUnpackAlign);
    [t->tex replaceRegion:MTLRegionMake2D(x, y, w, h)
               mipmapLevel:(NSUInteger)level
                 withBytes:tmp
               bytesPerRow:(NSUInteger)w * 4];
    free(tmp);
}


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
// ASTC blocks and their filtered levels are produced once during the
// asset build. Copy full mip rectangles, including partial edge blocks.
static bool loadBlockTexture(id<MTLTexture> &texture,const unsigned char *data,NSString *name,
                             int width,int height,int block,int levels) {
    if (!data || (block!=6 && block!=4)) {
        fail("Invalid block data for %s",name.UTF8String);
        return false;
    }
    MTLPixelFormat format = block==6 ? MTLPixelFormatASTC_6x6_LDR : MTLPixelFormatASTC_4x4_LDR;
    if (!levels) levels = levelsFor(width,height);
    MTLTextureDescriptor *d = [MTLTextureDescriptor texture2DDescriptorWithPixelFormat:format
        width:width height:height mipmapped:YES];
    d.storageMode = MTLStorageModePrivate;
    d.usage = MTLTextureUsageShaderRead;
    d.mipmapLevelCount = levels;
    texture = [dev newTextureWithDescriptor:d];
    texture.label = name;
    NSUInteger bytes = dfASTCBytes(width,height,block,levels);
    id<MTLBuffer> staging = [dev newBufferWithBytes:data length:bytes options:MTLResourceStorageModeShared];
    if (!texture || !staging) {
        memoryPressure=true;
        [staging release];
        fail("Could not allocate %s",name.UTF8String);
        return false;
    }
    auto blit = beginUpload(name);
    if (!blit) {
        [staging release];
        return false;
    }
    stagingBytes+=(unsigned)bytes;
    NSUInteger offset = 0;
    for (int i=0; i<levels; ++i) {
        NSUInteger row = 16*((width+block-1)/block);
        NSUInteger image = row*((height+block-1)/block);
        [blit copyFromBuffer:staging sourceOffset:offset sourceBytesPerRow:row
         sourceBytesPerImage:image sourceSize:MTLSizeMake(width,height,1) toTexture:texture
           destinationSlice:0 destinationLevel:i destinationOrigin:MTLOriginMake(0,0,0)];
        offset += image;
        width = std::max(1,width/2);
        height = std::max(1,height/2);
    }
    [blit endEncoding];
    [staging release];
    return true;
}
static GLuint paintedTexture(const unsigned char *data,NSString *label,int w,int h,int block,int levels) {
    GLuint name;
    glGenTextures(1,&name);
    if (!name) {
        fail("No texture slot for %s",label.UTF8String);
        return 0;
    }
    Tex &page = gTex[name];
    page.w = w;
    page.h = h;
    page.fmt = GL_RGBA;
    page.minFilter = GL_LINEAR_MIPMAP_LINEAR;
    if (!loadBlockTexture(page.tex,data,label,w,h,block,levels)) {
        glDeleteTextures(1,&name);
        return 0;
    }
    return name;
}
unsigned dfMetalNightSheet(void) {
    return paintedTexture(nightPaper,@"Night roads",DF_NIGHT_WIDTH,DF_NIGHT_HEIGHT,6,0);
}
unsigned dfMetalWorldSheet(void) {
    return paintedTexture(worldPaper,@"Chart of the world",DF_WORLD_WIDTH,DF_WORLD_HEIGHT,6,0);
}
unsigned dfMetalChartSheet(int index) {
    if ((unsigned)index>=DF_CHARTS || !valleyPaper) return 0;
    DFChartTile tile = dfChartTiles[index];
    NSString *label = index==0 ? @"Hearthvale" : index==1 ? @"Bellcut and Saltwake" : @"The pass";
    return paintedTexture(valleyPaper+dfChartBytes(index),label,dfChartPixels(tile.width),
                          dfChartPixels(tile.height),6,0);
}
// Four levels keep the thinnest iris strokes legible without sampling
// the next expression. Ink is premultiplied before constructing the mips.
unsigned dfMetalPortraitSheet(void) {
    return paintedTexture(pigments,@"Expressions and speech",DF_PORTRAIT_WIDTH,DF_PORTRAIT_HEIGHT,4,4);
}
unsigned dfMetalStudioSheet(void) {
    return paintedTexture(windowView,@"The pass at dawn",DF_STUDIO_WIDTH*DF_STUDIO_SCALE,
                          DF_STUDIO_HEIGHT*DF_STUDIO_SCALE,4,4);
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
static void allocateTexture(Tex *t, int w, int h, GLenum fmt, GLenum type, bool scene) {
    [t->tex release];
    t->sampled = false;
    t->w = w;
    t->h = h;
    t->fmt = fmt;
    bool coverage = fmt == GL_ALPHA;
    bool chain = type == GL_UNSIGNED_SHORT_5_6_5 || fmt == GL_LUMINANCE;
    int levels = chain ? levelsFor(w,h) : coverage && w >= 1024 ? 3 : 1;
    MTLTextureUsage usage = MTLTextureUsageShaderRead;
    if (scene) usage |= MTLTextureUsageRenderTarget;
    bool packed=packedTerrain && fmt==GL_RGB && type==GL_UNSIGNED_SHORT_5_6_5;
    MTLPixelFormat storage = scene ? MTLPixelFormatBGRA8Unorm :
                             (coverage || fmt==GL_LUMINANCE) ? MTLPixelFormatR8Unorm :
                             packed ? MTLPixelFormatB5G6R5Unorm : MTLPixelFormatRGBA8Unorm;
    t->tex = makeTexture(w,h,storage,levels>1,usage,levels);
    if (!t->tex) {
        memoryPressure=true;
        fail("Could not allocate a %dx%d Metal texture",w,h);
        gError = GL_OUT_OF_MEMORY;
    }
}
// Use an immutable R8 texture for each room, independent of whichever
// atlas is bound by the previous draw. The existing texture table handles
// lifetime and the shutdown path, including aborted entries.
unsigned dfMetalRoomShade(const unsigned char *field,int w,int h,int blockers) {
    GLuint name=0;
    glGenTextures(1,&name);
    if (!name) return 0;
    Tex *t=gTex+name;
    allocateTexture(t,w,h,GL_ALPHA,GL_UNSIGNED_BYTE,false);
    if (!t->tex) {
        glDeleteTextures(1,&name);
        return 0;
    }
    t->tex.label=blockers ? @"Obstructions between fixtures and surfaces" : @"Room floor visibility";
    [t->tex replaceRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0 withBytes:field bytesPerRow:w];
    metrics.uploadBytes+=w*h;
    return name;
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
    bool scene = !data && format == GL_RGBA;
    if (!level && (!t->tex || t->w != w || t->h != h || t->fmt != format))
        allocateTexture(t, w, h, format, type, scene);
    if (!t->tex) return;
    if (level < 0 || (NSUInteger)level >= t->tex.mipmapLevelCount) {
        fail("Texture level %d outside %dx%d mip chain", level, t->w, t->h);
        return;
    }
    if (data)
        uploadLevel(t, level, 0, 0, w, h, format, type, data);
    // Scene color starts with a render-pass clear. Allocating a zeroed
    // full-size temporary and uploading it defeats tile-based rendering.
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
    Buf &buffer = gBuf[id];
    // Replacing a tile assigns it new storage. Metal owns any old storage
    // for as long as prior command buffers still refer to that tile.
    [buffer.metal release];
    buffer.metal = nil;
    buffer.data = NULL;
    buffer.size = 0;
    if (size <= 0) return;
    if (data) {
        buffer.metal = [dev newBufferWithBytes:data length:size options:MTLResourceStorageModeShared];
        metrics.uploadBytes += (unsigned)size;
    } else {
        buffer.metal = [dev newBufferWithLength:size options:MTLResourceStorageModeShared];
    }
    if (!buffer.metal) {
        memoryPressure=true;
        fail("Unable to allocate %zu bytes of geometry", (size_t)size);
        gError = GL_OUT_OF_MEMORY;
        return;
    }
    buffer.data = (uint8_t *)buffer.metal.contents;
    buffer.size = (size_t)size;
}
void glBufferSubData(GLenum target, GLintptr offset, GLsizeiptr size, const void *data) {
    int slot = target == GL_ELEMENT_ARRAY_BUFFER ? 1 : 0;
    GLuint id = gBoundBuf[slot];
    if (!id || id >= MAX_BUF || !gBuf[id].metal || !data || size <= 0)
        return;
    if (offset < 0 || (size_t)offset + (size_t)size > gBuf[id].size) {
        fail("Geometry update exceeds the destination buffer");
        return;
    }
    // The still-life and distant terrain caches refill ranges in place.
    // Stage those writes on the same queue as the draws consuming them.
    endEncoder();
    size_t start;
    auto upload = reserveBytes((size_t)size, &start);
    if (!upload) return;
    memcpy((uint8_t *)upload.contents + start, data, (size_t)size);
    auto copy = beginUpload(@"Resident geometry update");
    if (!copy) return;
    [copy copyFromBuffer:upload sourceOffset:start toBuffer:gBuf[id].metal
       destinationOffset:(NSUInteger)offset size:(NSUInteger)size];
    [copy endEncoding];
}
void glDeleteBuffers(GLsizei n, const GLuint *ids) {
    for (GLsizei k = 0; k < n; k++) {
        GLuint id = ids[k];
        if (!id || id >= MAX_BUF)
            continue;
        if (gBoundBuf[0] == id) gBoundBuf[0] = 0;
        if (gBoundBuf[1] == id) gBoundBuf[1] = 0;
        [gBuf[id].metal release];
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
    if (id < MAX_RBO && (!id || gRbo[id].used)) gCurDepth = id;
}
void glRenderbufferStorage(GLenum target, GLenum fmt, GLsizei w, GLsizei h) {
    (void)target;
    (void)fmt;
    GLuint id = gCurDepth;
    if (!id || w <= 0 || h <= 0) return;
    if (gRbo[id].tex)
        [gRbo[id].tex release];
    gRbo[id].tex = makeTexture(w, h, MTLPixelFormatDepth32Float, NO,
                                   MTLTextureUsageRenderTarget | MTLTextureUsageShaderRead, 1);
    if (!gRbo[id].tex) {
        memoryPressure=true;
        gError=GL_OUT_OF_MEMORY;
    }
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
    id<MTLTexture> color = defaultColor, depth = defaultDepth;
    if (gCurFbo) {
        const Fbo &target = gFbo[gCurFbo];
        if (!target.used || (unsigned)target.colorTex >= MAX_TEX ||
            (unsigned)target.depthRbo >= MAX_RBO) return GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT;
        color = gTex[target.colorTex].tex;
        depth = gRbo[target.depthRbo].tex;
    }
    return color && depth && color.width == depth.width && color.height == depth.height &&
           (color.usage & MTLTextureUsageRenderTarget) && (depth.usage & MTLTextureUsageRenderTarget)
        ? GL_FRAMEBUFFER_COMPLETE : GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT;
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
        if (id == gCurDepth) gCurDepth = 0;
        if (gRbo[id].tex)
            [gRbo[id].tex release];
        memset(&gRbo[id], 0, sizeof gRbo[id]);
    }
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
    case K_SOIL: case K_SOIL_SNOW: return "soilF";
    case K_MEADOW: case K_MEADOW_SNOW: return "meadowF";
    case K_FACES: return "facesF";
    case K_QUAD: return "quadF";
    }
    return NULL;
}
enum PipelinePass { SurfacePass, ShadowPass, CompositePass, ShelterPass, ParticlePass, ImpressionPass, MeadowPass, BoughPass, OpenBoughPass, MeadowShadowPass, SkyPass, StudioPass, FabricPass, CrossingPass, FigurePass, FigureShadowPass };
static id<MTLRenderPipelineState> makePipeline(int kind, int blend, PipelinePass pass = SurfacePass) {
    const bool depthOnly = pass == ShadowPass || pass == MeadowShadowPass || pass == FigureShadowPass;
    const char *vn = pass == FigurePass ? "figureV" :
                     pass == FigureShadowPass ? (layeredShadows ? "figureLayersV" : "figureDepthV") :
                     pass == CrossingPass ? "crossingV" :
                     pass == FabricPass ? "garmentV" : pass == SkyPass ? "skyV" : pass == MeadowPass ? "sprigV" :
                     pass == BoughPass ? "boughV" : pass == OpenBoughPass ? "openBoughV" :
                     pass == MeadowShadowPass ? (layeredShadows ? "sprigLayersV" : "sprigDepthV") :
                     pass == ImpressionPass ? "impressionV" : pass == ParticlePass ? "particleV" :
                     depthOnly ? (layeredShadows ? "layeredShadowV" : "shadowV") : vsNameOf(kind);
    const char *fn = pass == FigurePass ? "figureF" :
                     pass == CrossingPass ? "crossingF" :
                     pass == FabricPass ? "garmentF" : pass == SkyPass ? "skyF" : pass == MeadowPass ? "sprigF" :
                     pass == ImpressionPass ? "impressionF" : pass == ParticlePass ? "particleF" : pass == StudioPass ? "studioF" :
                     pass == ShelterPass ? "shelterF" : pass == CompositePass ? "compositeF" : depthOnly ? "shadow depth" : fsNameOf(kind);
    id<MTLFunction> vf = [library newFunctionWithName:[NSString stringWithUTF8String:vn]];
    id<MTLFunction> ff = depthOnly ? nil : [library newFunctionWithName:[NSString stringWithUTF8String:fn]];
    if (!vf || (!ff && !depthOnly)) {
        fail("missing Metal shader function %s/%s", vn, fn);
        if (vf) [vf release];
        if (ff) [ff release];
        return nil;
    }
    MTLRenderPipelineDescriptor *d = [MTLRenderPipelineDescriptor new];
    d.inputPrimitiveTopology = MTLPrimitiveTopologyClassTriangle;
    d.vertexFunction = vf;
    d.fragmentFunction = ff;
    if (!depthOnly) d.colorAttachments[0].pixelFormat = MTLPixelFormatBGRA8Unorm;
    d.depthAttachmentPixelFormat = depthOnly ? MTLPixelFormatDepth16Unorm : MTLPixelFormatDepth32Float;
    if (blend) {
        d.colorAttachments[0].blendingEnabled = YES;
        d.colorAttachments[0].sourceRGBBlendFactor = MTLBlendFactorSourceAlpha;
        d.colorAttachments[0].destinationRGBBlendFactor = MTLBlendFactorOneMinusSourceAlpha;
        d.colorAttachments[0].rgbBlendOperation = MTLBlendOperationAdd;
        // Weather and lamp pools blend over the visible surface without
        // replacing its material byte. Quads also draw into the final
        // drawable, where destination alpha has its ordinary meaning.
        bool preserve = kind == K_WORLD || kind == K_WORLD_SNOW;
        d.colorAttachments[0].sourceAlphaBlendFactor = preserve ? MTLBlendFactorZero : MTLBlendFactorOne;
        d.colorAttachments[0].destinationAlphaBlendFactor = preserve ? MTLBlendFactorOne : MTLBlendFactorOneMinusSourceAlpha;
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
    if (pass != ParticlePass && pass != ImpressionPass && pass != SkyPass &&
        pass != FigurePass && pass != FigureShadowPass) d.vertexDescriptor = vd;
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
GLuint dfMetalProgram(enum DFMetalSurface surface) {
    if (surface < K_WORLD || surface > K_QUAD) return 0;
    GLuint id = (GLuint)surface + 1;
    Prog *p = &gProg[id];
    if (p->used) return id;
    p->kind = surface;
    // The normal opaque and source-over variants are real pipeline states.
    // Depth test and write masks belong to MTLDepthStencilState instead.
    for (int blend = 0; blend <= 1; blend++) {
        p->pipes[blend] = makePipeline(surface, blend);
        if (!p->pipes[blend]) {
            [p->pipes[0] release];
            memset(p, 0, sizeof *p);
            return 0;
        }
    }
    p->used = 1;
    return id;
}
void glUseProgram(GLuint program) {
    if (program < MAX_PROG)
        gUseProg = program;
}
void glDeleteProgram(GLuint program) {
    if (!program || program >= MAX_PROG)
        return;
    Prog *p = &gProg[program];
    for (id<MTLRenderPipelineState> pipeline : p->pipes) [pipeline release];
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
    if (enc) [enc setViewport:(MTLViewport){(double)x, (double)y, (double)w, (double)h, 0, 1}];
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
        if (displayLayer) {
            // Acquire as late as possible. The world is already encoded.
            // Compose the scene and paint UIKit-aligned panels directly
            // into the native drawable, eliminating an extra full-screen pass.
            if (!requestedDrawable) {
                double start = profileWaits ? CACurrentMediaTime() : 0;
                frameDrawable = [[displayLayer nextDrawable] retain];
                if (profileWaits) metrics.drawableWaitMs = (CACurrentMediaTime()-start)*1000.;
                requestedDrawable = true;
            }
            if (!frameDrawable) return;
            color = frameDrawable.texture;
            if (color.width != defaultDepth.width || color.height != defaultDepth.height) {
                // A resize landed between layout and acquisition. Retry on
                // the next callback with the new drawable geometry.
                [frameDrawable release];
                frameDrawable = nil;
                return;
            }
        } else color = defaultColor;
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
        bool temporary=depth.storageMode==MTLStorageModeMemoryless;
        rp.depthAttachment.loadAction = clearDepth || temporary ? MTLLoadActionClear :
            (gFboContent[gCurFbo] ? MTLLoadActionLoad : MTLLoadActionDontCare);
        rp.depthAttachment.storeAction = temporary ? MTLStoreActionDontCare : MTLStoreActionStore;
        rp.depthAttachment.clearDepth = 1.0;
    }
    metrics.passes++;
    enc = [[command() renderCommandEncoderWithDescriptor:rp] retain];
    if (!enc) {
        missingEncoder(gCurFbo ? @"Scene" : @"Presentation");
        return;
    }
    if (traceGPU) {
        // The initial surveys can open several passes on the same
        // surface. Error reports list encoders in no particular order.
        // Reuse literal labels for ordinary single-scene frames.
        if (!gCurFbo) enc.label=@"Presentation";
        else if (metrics.passes==1 && defaultDepth) enc.label=@"Scene 1";
        else enc.label=[NSString stringWithFormat:@"Scene %u fbo %u %lux%lu viewport %dx%d after %u draws",
                        metrics.passes,gCurFbo,(unsigned long)color.width,(unsigned long)color.height,
                        gVpW,gVpH,metrics.draws];
#ifdef DF_REPLAY_AUDIT
        if (traceFirstFrame)
            fprintf(stderr,"Startup encoder %s\n",enc.label.UTF8String);
#endif
    }
    [enc setViewport:(MTLViewport){(double)gVpX, (double)gVpY, (double)gVpW, (double)gVpH, 0.0, 1.0}];
    [enc setCullMode:MTLCullModeNone];
    gFboContent[gCurFbo] = 1;
}
void glClear(GLbitfield bits) {
    if (enc)
        endEncoder();
    BOOL cc = (bits & GL_COLOR_BUFFER_BIT) != 0;
    BOOL cd = (bits & GL_DEPTH_BUFFER_BIT) != 0;
    if (debugDraws)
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

// Fill only the remaining clear depth. The interface and story overlays
// are drawn separately and never inherit the weather or sky projection.
static int skyPass(const DFLighting &light) {
    if (!enc) startEncoder(NO,NO,YES);
    if (!enc) return 0;
    [enc setRenderPipelineState:skyPipe];
    [enc setDepthStencilState:dsLequalNoW];
    [enc setFragmentBytes:&light length:sizeof light atIndex:1];
    // Lower settings do not sample either texture. Reuse an already
    // resident binding to keep the shader interface valid on every GPU.
    [enc setFragmentTexture:ridges ? ridges : ground atIndex:0];
    [enc setFragmentTexture:cloudbanks ? cloudbanks : ground atIndex:1];
    [enc setFragmentSamplerState:materialSampler atIndex:0];
    [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:3];
    metrics.draws++;
    metrics.triangles++;
    return 1;
}

int dfMetalDrawSky(unsigned haze) {
    if (!lightingWorld || frameLight.detail.x < 2 || frameLight.ambience.w < .5f) return 0;
    frameLight.sky.w=1;
    // Only this draw needs the far colour. Leave room air and cloud
    // shadows in the world lighting state untouched.
    DFLighting palette=frameLight;
    palette.air={float((haze>>16)&255)/255.f,float((haze>>8)&255)/255.f,
                 float(haze&255)/255.f,haze ? 1.f : 0.f};
    if (!skyPass(palette)) return 0;
    metrics.skyDraws++;
    return 1;
}

int dfMetalPaintSky(enum DFIslandSky kind, float level, float amount) {
    if (!lightingWorld) return 0;
    // A local copy keeps the solar direction used by scene lighting
    // untouched. Painted skies do not switch on the valley cloud shadows.
    DFLighting palette=frameLight;
    palette.sky={level,amount,0,float(kind)};
    if (!skyPass(palette)) return 0;
    metrics.islandSky=kind;
    return 1;
}

unsigned dfMetalDrawMeadow(unsigned form, const DFGroundPlant *plants, unsigned count) {
    if (!lightingWorld || frameLight.detail.x < 2 || form >= DFPlantForms || !count) return 0;
    if (!enc) startEncoder(NO,NO,YES);
    if (!enc) return 0;
    size_t bytes = count*sizeof *plants, offset = 0;
    id<MTLBuffer> instances = reserveBytes(bytes,&offset);
    if (!instances) return 0;
    memcpy((char *)instances.contents+offset,plants,bytes);
    U u = gProg[gUseProg].u;
    u.fb[2] = 1;
    u.fb[3] = frameLight.eye.w;
    u.gain[3] = frameLight.forward.w;
    u.highAir = lightingWorld ? highAir : 0;
    if (form>=DFMeadowForms) {
        u.mode[3]=frameLight.detail.x;
        [enc setFragmentTexture:craft atIndex:3];
        [enc setFragmentSamplerState:materialSampler atIndex:3];
        if (dfCanopyOpening(u.survey)) {
            // Use the parent tree's bottom-up pixel grid at the edge.
            int tex=gFbo[gCurFbo].colorTex;
            u.fb[1]=gCurFbo && tex>0 && tex<MAX_TEX ? gTex[tex].h : gVpH;
            [enc setFragmentBytes:&u length:sizeof u atIndex:0];
            [enc setRenderPipelineState:openBoughPipe];
        } else [enc setRenderPipelineState:boughPipe];
    } else {
        [enc setRenderPipelineState:meadowPipe];
    }
    [enc setDepthStencilState:dsLessW];
    [enc setVertexBytes:&u length:sizeof u atIndex:1];
    MeadowRange range = {instances,offset,form,count};
    drawPlants(enc,range,1);
    if (frameLight.sun.w > 0) plantRanges.push_back(range);
    const unsigned triangles = meadow[form].count*count/3;
    if (form>=DFMeadowForms) {
        metrics.boughs += count;
        metrics.boughTriangles += triangles;
    } else {
        metrics.plants += count;
        metrics.plantDraws++;
    }
    metrics.draws++;
    metrics.triangles += triangles;
    return triangles;
}

// Low presents the world texture directly, so it never reaches
// hallLighting. Fold a gentler version of its daylight into the same
// per-draw copy used for the mesh and figures. Never feed a changed
// gain back to the program or the next room.
static inline void windowGain(U &u) {
    for (int i=0;i<3;++i)
        u.gain[i]+=(1+u.gain[i])*.72f*frameLight.skyFill[i];
}

static void drawPrepared(int kind, id<MTLBuffer> vb, size_t vo, size_t vertexCount,
                         id<MTLBuffer> ib, size_t io, size_t icount, PipelinePass pass = SurfacePass) {
    if (!enc)
        startEncoder(NO, NO, YES);
    if (!enc)
        return;
    Prog *p = &gProg[gUseProg];
    bool composite = compositePending && !gCurFbo && kind == K_QUAD && p->u.mode[1] > .5f;
    bool studio = kind==K_QUAD && p->u.mode[3]>.5f;
    bool fabric = pass == FabricPass;
    id<MTLRenderPipelineState> ps = pass == CrossingPass ? crossingPipe : fabric ? fabricPipe : composite ? (frameLight.local.z ? shelterPipe : compositePipe) :
                                       studio ? studioPipe : p->pipes[gBlend != 0];
    if (!ps)
        return;
    metrics.draws++;
    metrics.triangles += (unsigned)(icount ? icount : vertexCount) / 3;
    if (pass==CrossingPass) metrics.crossingTriangles+=(unsigned)vertexCount/3;
    if (kind==K_FACES && p->u.mode[3]>0) metrics.crossingFaces+=(unsigned)vertexCount/3;
    if (lightingWorld && frameLight.sun.w > 0 && gDepthTest && gDepthWrite && !gBlend &&
        kind != K_QUAD && kind != K_FACES) {
        casters.push_back({vb,ib,vo,vertexCount,io,icount,(1u<<DFShadowLevels)-1});
    }
    U u = p->u;
    u.fb[2] = gCurFbo != 0;
    u.fb[3] = frameLight.eye.w;
    u.gain[3] = frameLight.forward.w;
    u.highAir = lightingWorld ? highAir : 0;
    if (kind == K_WORLD || kind == K_WORLD_SNOW || kind == K_LEAVES) {
        // Transparent particles use ordinary alpha, never material codes.
        u.mode[3] = lightingWorld && !gBlend ? frameLight.detail.x : 0;
        bool window=lightingWorld && !gBlend && frameLight.detail.x==0 && frameLight.chamber.y>0;
        u.mode[0] = window;
        if (window) windowGain(u);
        if (fabric) [enc setVertexBuffer:vb offset:vo+vertexCount*16 atIndex:2];
        [enc setFragmentTexture:fabric ? yarn : craft atIndex:3];
        [enc setFragmentSamplerState:materialSampler atIndex:3];
    }
    if (kind >= K_SOIL && kind <= K_MEADOW_SNOW) {
        // mode belongs to the material currently bound. The quad uses
        // channel flags and earth uses light direction, weather and quality.
        u.mode[0] = frameLight.sun.x;
        u.mode[1] = frameLight.sun.z;
        u.mode[2] = frameLight.ambience.z;
        u.mode[3] = frameLight.detail.x;
        [enc setFragmentTexture:ground atIndex:3];
        [enc setFragmentSamplerState:materialSampler atIndex:3];
    }
    if (gCurFbo == 0) {
        u.fb[0] = gVpW;
        u.fb[1] = gVpH;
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
    [enc setVertexBuffer:vb offset:vo atIndex:0];
    [enc setVertexBytes:&u length:sizeof u atIndex:1];
    if (kind != K_WORLD && kind != K_WORLD_SNOW) [enc setFragmentBytes:&u length:sizeof u atIndex:0];
    GLuint t0 = gBoundTex[0];
    if (kind >= K_SOIL && t0 > 0 && t0 < MAX_TEX && gTex[t0].used && gTex[t0].tex) {
        gTex[t0].sampled = true;
        [enc setFragmentTexture:gTex[t0].tex atIndex:0];
        [enc setFragmentSamplerState:samplerFor(&gTex[t0]) atIndex:0];
    }
    if (composite) {
        [enc setFragmentBytes:&frameLight length:sizeof frameLight atIndex:1];
        [enc setFragmentTexture:worldDepth atIndex:1];
        [enc setFragmentTexture:cloudbanks ? cloudbanks : ground atIndex:4];
        [enc setFragmentTexture:frameLight.local.z ? (ridges ? ridges : ground) : strata atIndex:5];
        [enc setFragmentTexture:floorField ? gTex[floorField].tex : ground atIndex:6];
        [enc setFragmentTexture:roomBlockers ? gTex[roomBlockers].tex : ground atIndex:7];
        [enc setFragmentSamplerState:materialSampler atIndex:4];
        for (int i=0; i<DFShadowLevels; ++i)
            [enc setFragmentTexture:frameLight.sun.w > 0 ? lightDepth[i] : worldDepth atIndex:2+i];
        compositePending = false;
    }
    if (kind == K_MEADOW || kind == K_MEADOW_SNOW) {
        [enc setFragmentTexture:strata atIndex:4];
        GLuint t1 = gBoundTex[1];
        if (t1 > 0 && t1 < MAX_TEX && gTex[t1].used && gTex[t1].tex) {
            gTex[t1].sampled = true;
            [enc setFragmentTexture:gTex[t1].tex atIndex:1];
            [enc setFragmentSamplerState:samplerFor(&gTex[t1]) atIndex:1];
        }
    }
    if (ib)
        [enc drawIndexedPrimitives:MTLPrimitiveTypeTriangle
                        indexCount:icount
                         indexType:MTLIndexTypeUInt16
                       indexBuffer:ib
                 indexBufferOffset:io];
    else
        [enc drawPrimitives:MTLPrimitiveTypeTriangle vertexStart:0 vertexCount:vertexCount];
}

static bool packedAttributes(int kind) {
    int stride = packedStride(kind);
    const uint8_t *base = attrBase(0);
    return base && gAttr[0].stride == stride && gAttr[1].stride == stride &&
           attrBase(1) == base + (kind == K_QUAD ? 16 : 12) &&
           (kind != K_FACES || (gAttr[2].enabled && gAttr[2].stride == 20 && attrBase(2) == base + 16));
}
static long dbgDraws, dbgVerts;
static void drawRange(int kind, uint32_t firstVertex, uint32_t vertexCount, const uint8_t *elements,
                      size_t indexCount, int indexBytes) {
    dbgDraws++;
    dbgVerts += vertexCount;
    if (debugDraws && (dbgDraws <= 12 || gCurFbo == 0 || dbgDraws % 100 == 0))
        fprintf(stderr, "DFGL draw %ld kind %d first %u verts %u indices %zu fbo %u prog %u\n",
                dbgDraws, kind, firstVertex, vertexCount, indexCount, gCurFbo, gUseProg);
    size_t vstride = (size_t)packedStride(kind);
    size_t vbytes = (size_t)vertexCount * vstride;
    size_t vo, io = 0;
    const uint8_t *base = attrBase(0);
    if (!base) { fail("missing vertex data"); return; }
    bool packed = packedAttributes(kind);
    id<MTLBuffer> vb, ib = nil;
    if (packed && gBoundBuf[0]) {
        const Buf &buffer = gBuf[gBoundBuf[0]];
        vo = (uintptr_t)gAttr[0].ptr + (size_t)firstVertex * vstride;
        if (vo > buffer.size || vbytes > buffer.size - vo) {
            fail("Draw exceeds the resident vertex buffer");
            return;
        }
        vb = buffer.metal;
        metrics.residentDraws++;
    } else {
        vb = reserveBytes(vbytes, &vo);
        if (!vb) return;
        uint8_t *vd = (uint8_t *)vb.contents + vo;
        if (packed)
            memcpy(vd, base + firstVertex * vstride, vbytes);
        else
            for (uint32_t i = 0; i < vertexCount; i++)
                packVertex(vd + (size_t)i * vstride, kind, firstVertex + i);
    }
    if (elements && gBoundBuf[1] && !firstVertex && indexBytes == 2) {
        const Buf &buffer = gBuf[gBoundBuf[1]];
        io = (size_t)(elements - buffer.data);
        // drawIndexedPrimitives requires the index size as alignment.
        // After an odd number of triangles a UInt16 span starts two
        // bytes into a word. Keep that span resident for both passes.
        if (io % sizeof(uint16_t) == 0) {
            ib = buffer.metal;
            elements = NULL;
        }
    }
    if (elements) {
        ib = reserveBytes(indexCount * 2, &io);
        if (!ib) return;
        uint16_t *out = (uint16_t *)((uint8_t *)ib.contents + io);
        if (!firstVertex && indexBytes == 2)
            memcpy(out, elements, indexCount * 2);
        else for (size_t i = 0; i < indexCount; i++) {
            uint32_t idx = indexBytes == 1 ? elements[i] : ((const uint16_t *)elements)[i];
            out[i] = (uint16_t)(idx - firstVertex);
        }
    }
    drawPrepared(kind, vb, vo, vertexCount, ib, io, indexCount);
}
void dfMetalPrintCoverage(unsigned level) {
    if (!gUseProg || gProg[gUseProg].kind!=K_FACES || level>16) {
        fail("Invalid face coverage");
        return;
    }
    gProg[gUseProg].u.mode[3]=16-level;
}

void dfMetalDrawCrossing(const void *corners,unsigned count) {
    if (!count) return;
    if (!gUseProg || gProg[gUseProg].kind!=K_WORLD || gBlend || count%3) {
        fail("Crossing must be submitted with opaque world geometry");
        return;
    }
    size_t offset, bytes=(size_t)count*16;
    id<MTLBuffer> vb=reserveBytes(bytes,&offset);
    if (!vb) return;
    memcpy((uint8_t *)vb.contents+offset,corners,bytes);
    drawPrepared(K_WORLD,vb,offset,count,nil,0,0,CrossingPass);
}

void dfMetalDrawFigures(const DFFigureBlock *blocks,unsigned count,const DFFigurePose *poses,
                        unsigned rigs,unsigned triangles,unsigned fading) {
    if (!count) return;
    if (!gUseProg || gProg[gUseProg].kind!=K_WORLD || gBlend || !figureStore || figures.instances) {
        fail("Invalid actor draw");
        return;
    }
    if (!enc) startEncoder(NO,NO,YES);
    if (!enc) return;
#ifdef DF_REPLAY_AUDIT
    // Check the actual instances, including fully hidden companions
    // whose separate shadow blocks may have been coalesced.
    unsigned linear=0, rounded=0;
    for (unsigned i=0;i<count;++i) {
        auto b=blocks[i];
        unsigned n=b.count&(DFLinearBlock-1);
        bool flat=b.count&DFLinearBlock;
        if (!n || n>unsigned(flat ? DFLinearFaces : DFBlockSize) ||
            b.first>storedPoints || n*3>storedPoints-b.first || b.rig>=rigs) {
            fail("Invalid actor instance span");
            return;
        }
        if (flat && b.shape==DFCarved) metrics.figureCarvedLinear+=n;
        if (flat && b.shape==DFPelt) metrics.figurePeltLinear+=n;
        if (flat) linear+=n;
        else rounded+=n;
    }
    if (triangles!=linear+4*rounded || fading>triangles) {
        fail("Inconsistent actor draw counts");
        return;
    }
    metrics.figureLinear=linear;
    metrics.figureRounded=rounded;
#endif
    size_t poseBytes=rigs*sizeof *poses, blockBytes=count*sizeof *blocks;
    size_t offset;
    id<MTLBuffer> buffer=reserveBytes(poseBytes+blockBytes,&offset);
    if (!buffer) return;
    memcpy((uint8_t *)buffer.contents+offset,poses,poseBytes);
    memcpy((uint8_t *)buffer.contents+offset+poseBytes,blocks,blockBytes);
    figures={buffer,offset+poseBytes,offset,count};
    U u=gProg[gUseProg].u;
    u.fb[2]=gCurFbo!=0;
    u.cam[0]=frameLight.eye.x;
    u.cam[1]=frameLight.eye.y;
    u.cam[2]=frameLight.eye.z;
    u.mode[0]=frameLight.sun.x;
    u.mode[1]=frameLight.sun.y;
    u.mode[2]=frameLight.sun.z;
    u.mode[3]=frameLight.detail.x;
    if (frameLight.detail.x==0 && frameLight.chamber.y>0) windowGain(u);
    [enc setRenderPipelineState:figurePipe];
    [enc setDepthStencilState:dsLessW];
    [enc setVertexBytes:&u length:sizeof u atIndex:1];
    [enc setFragmentTexture:yarn atIndex:3];
    [enc setFragmentSamplerState:materialSampler atIndex:3];
    issueFigures(enc,1);
    metrics.figureRigs=rigs;
    metrics.figureTriangles=triangles;
    metrics.figureStoreKiB=(unsigned)(figureStore.length/1024);
    metrics.figureUploadBytes=(unsigned)(poseBytes+blockBytes);
    metrics.triangles+=triangles;
    metrics.crossingTriangles+=fading;
    metrics.draws++;
}

void dfMetalDrawCloth(const void *corners,const void *pattern,unsigned count) {
    if (!count) return;
    if (!gUseProg || gProg[gUseProg].kind!=K_WORLD || gBlend || count%3) {
        fail("Cloth must be submitted with opaque world geometry");
        return;
    }
    size_t offset;
    size_t points = (size_t)count*16, coords = (size_t)count*4;
    id<MTLBuffer> vb = reserveBytes(points+coords,&offset);
    if (!vb) return;
    uint8_t *out = (uint8_t *)vb.contents+offset;
    memcpy(out,corners,points);
    memcpy(out+points,pattern,coords);
    drawPrepared(K_WORLD,vb,offset,count,nil,0,0,FabricPass);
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
    int bytes = type == GL_UNSIGNED_BYTE ? 1 : 2;
    if (gBoundBuf[1]) {
        GLuint id = gBoundBuf[1];
        if (id >= MAX_BUF || !gBuf[id].data || (uintptr_t)indices > gBuf[id].size ||
            (size_t)count * bytes > gBuf[id].size - (uintptr_t)indices) {
            fail("Draw exceeds the resident index buffer");
            return;
        }
        el = gBuf[id].data + (uintptr_t)indices;
    } else {
        el = (const uint8_t *)indices;
    }
    if (!el)
        return;
    // A resident vertex buffer can be indexed directly. Never scan or
    // rebase the full mesh just to find a smaller staging range.
    if (gBoundBuf[0] && packedAttributes(kind)) {
        drawRange(kind, 0, 0, el, (size_t)count, bytes);
        return;
    }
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
#ifdef DF_REPLAY_AUDIT
int dfMetalReadPaint(DFPaint colors[256]) {
    if (!colors || displayLayer || !worldSurface ||
        worldSurface.pixelFormat!=MTLPixelFormatBGRA8Unorm ||
        worldSurface.storageMode!=MTLStorageModeShared) return 0;
    dfGLDrain();
    if (*lastError) return 0;
    NSUInteger w=worldSurface.width,h=worldSurface.height;
    std::vector<uint8_t> pixels(w*h*4);
    [worldSurface getBytes:pixels.data() bytesPerRow:w*4
               fromRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0];
    memset(colors,0,256*sizeof(*colors));
    for (NSUInteger i=0;i<pixels.size();i+=4) {
        DFPaint &paint=colors[pixels[i+3]];
        paint.count++;
        paint.red+=pixels[i+2];
        paint.green+=pixels[i+1];
        paint.blue+=pixels[i];
    }
    for (int i=0;i<256;i++) {
        DFPaint &paint=colors[i];
        if (!paint.count) continue;
        paint.red/=paint.count;
        paint.green/=paint.count;
        paint.blue/=paint.count;
    }
    return 1;
}

int dfMetalReadBGRA(void *out, int w, int h) {
    if (!out || displayLayer || !defaultColor || w <= 0 || h <= 0 ||
        defaultColor.width != (NSUInteger)w || defaultColor.height != (NSUInteger)h)
        return 0;
    dfGLDrain();
    if (*lastError) return 0;
    [defaultColor getBytes:out bytesPerRow:(NSUInteger)w*4
               fromRegion:MTLRegionMake2D(0,0,w,h) mipmapLevel:0];
    return 1;
}
#endif
void glReadPixels(GLint x, GLint y, GLsizei w, GLsizei h, GLenum format, GLenum type, void *data) {
    if (format != GL_RGBA || type != GL_UNSIGNED_BYTE || !data)
        return;
    commitWait();
    if (interrupted) return;
    id<MTLTexture> src = NULL;
    int tw = 0, th = 0, flip = 0;
    if (gCurFbo == 0) {
        src = defaultColor;
        tw = (int)src.width;
        th = (int)src.height;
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
    if (debugDraws) {
        unsigned long sum = 0;
        for (int q = 0; q < tw * th * 4; q += 4)
            sum += raw[q] + raw[q + 1] + raw[q + 2];
        fprintf(stderr, "DFGL read fbo %u %dx%d sample %d,%d,%d avg %lu\n", gCurFbo, tw, th,
                raw[0], raw[1], raw[2], sum / (tw * th));
    }
    uint8_t *out = (uint8_t *)data;
    for (int r = 0; r < h; r++) {
        int rawRow = flip ? gVpY + (int)((479.5 - y - r) * gVpH / 480.) : y + r;
        for (int col = 0; col < w; ++col) {
            int rawCol = flip ? gVpX + (int)((x + col + .5) * gVpW / 640.) : x + col;
            uint8_t *dst = out + ((size_t)r * w + col) * 4;
            if ((unsigned)rawRow < (unsigned)th && (unsigned)rawCol < (unsigned)tw) {
                const uint8_t *pixel = raw + ((size_t)rawRow * tw + rawCol) * 4;
                dst[0] = pixel[2]; dst[1] = pixel[1]; dst[2] = pixel[0]; dst[3] = pixel[3];
            } else memset(dst, 0, 4);
        }
    }
    free(raw);
}
void glFinish(void) { commitWait(); streams[current].offset = streams[current].page = 0; }
void glFlush(void) { commitWait(); }
// Initialization and presentation -------------------------------------------
int dfGLInit(void) {
    if (glReady)
        return 1;
    lastError[0] = 0;
    debugDraws = getenv("DFGL_DEBUG") != NULL;
    interrupted=false;
    traceGPU=getenv("DF_METAL_DIAGNOSTICS")!=NULL;
#ifdef DF_REPLAY_AUDIT
    traceStartup=traceGPU && getenv("DF_STARTUP_REPORT");
    traceFirstFrame=traceStartup;
    allTerrainShadows=getenv("DF_ALL_TERRAIN_SHADOWS")!=NULL;
    compareTerrainShadows=getenv("DF_CHECK_TERRAIN_SHADOWS")!=NULL;
    assert(!compareTerrainShadows || !allTerrainShadows);
    if (traceFirstFrame) startupBegan=CACurrentMediaTime();
#endif
    dev = MTLCreateSystemDefaultDevice();
    memoryPressure=false;
    tileDepth=false;
#if !TARGET_OS_SIMULATOR
    tileDepth=!disableTileDepth && [dev supportsFamily:MTLGPUFamilyApple1] && !getenv("DF_PRIVATE_PRESENT_DEPTH");
#endif
    if (!dev) {
        fail("no Metal device available");
        return 0;
    }
#if TARGET_OS_SIMULATOR
    // The simulator can report Apple2 yet reject texture format 40 at
    // allocation. Keep the same complete mip chains in expanded RGBA.
    packedTerrain=false;
#else
    packedTerrain=[dev supportsFamily:MTLGPUFamilyApple2];
#endif
#ifdef DF_REPLAY_AUDIT
    if (getenv("DF_EXPAND_TERRAIN")) packedTerrain=false;
#endif
    if (traceGPU) {
        fprintf(stderr,"Terrain paint uses %s\n",packedTerrain ? "B5G6R5" : "RGBA8");
        checkedCommands=[MTLCommandBufferDescriptor new];
        checkedCommands.errorOptions=MTLCommandBufferErrorOptionEncoderExecutionStatus;
    }
    queue = [dev newCommandQueue];
    library = [dev newDefaultLibrary];
    if (!queue || !library) {
        fail("Metal initialization requires a command queue and Dawnforge default.metallib");
        dfGLShutdown();
        return 0;
    }
    // Only the survey framebuffer is bound during warmup. Let dfGLBeginFrame
    // allocate presentation depth and, for an offline frame, its color target
    // once we know the dimensions. A layer supplies its own color texture.
    if (!loadMaterials() ||
        !loadBlockTexture(strata,strataSurface,@"Chiselled slate and mineral veins",
                          DF_GROUND_EDGE,DF_GROUND_EDGE,4,0)) {
        dfGLShutdown();
        return 0;
    }
    layeredShadows = !avoidLayeredShadows && [dev supportsFamily:MTLGPUFamilyApple5];
#ifdef DF_REPLAY_AUDIT
#if TARGET_OS_OSX
    // Repeated cold Mac replays intermittently exhaust command memory
    // with the layered pass. Retain it for explicit device-path checks.
    if (!getenv("DF_LAYERED_SHADOWS")) layeredShadows=false;
#endif
    if (getenv("DF_SEPARATE_SHADOWS")) layeredShadows=false;
#endif
    if (traceGPU)
        fprintf(stderr,"DFMetalGL shadows %s, presentation depth %s%s\n",
                layeredShadows ? "layered" : "separate",tileDepth ? "tile" : "private",
                avoidLayeredShadows ? ", after command pressure" : "");
    shadowPipe = makePipeline(K_WORLD, 0, ShadowPass);
    compositePipe = makePipeline(K_QUAD, 0, CompositePass);
    shelterPipe = makePipeline(K_QUAD, 0, ShelterPass);
    particlePipe = makePipeline(K_QUAD, 1, ParticlePass);
    impressionPipe = makePipeline(K_QUAD,1,ImpressionPass);
    studioPipe = makePipeline(K_QUAD,0,StudioPass);
    crossingPipe = makePipeline(K_WORLD,0,CrossingPass);
    fabricPipe = makePipeline(K_WORLD,0,FabricPass);
    figurePipe = makePipeline(K_WORLD,0,FigurePass);
    figureShadowPipe = makePipeline(K_WORLD,0,FigureShadowPass);
    meadowPipe = makePipeline(K_WORLD, 0, MeadowPass);
    boughPipe = makePipeline(K_WORLD, 0, BoughPass);
    openBoughPipe = makePipeline(K_LEAVES, 0, OpenBoughPass);
    meadowShadowPipe = makePipeline(K_WORLD, 0, MeadowShadowPass);
    skyPipe = makePipeline(K_WORLD, 0, SkyPass);
    if (!figurePipe || !figureShadowPipe || !shadowPipe || !compositePipe || !shelterPipe || !particlePipe || !impressionPipe || !studioPipe || !fabricPipe || !crossingPipe || !meadowPipe ||
        !boughPipe || !openBoughPipe || !meadowShadowPipe || !skyPipe || !loadMeadow()) {
        dfGLShutdown();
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
static void releaseStreams() {
    for (auto &s : streams) {
        for (auto buf : s.pages) [buf release];
        s.pages.clear();
        s.offset = s.page = 0;
    }
}
void dfMetalTrim(unsigned scene,unsigned depth) {
    if (!glReady) return;
    // Run between display callbacks on the rendering thread. Every
    // upload page must be past its last use before releasing the rings.
    dfGLDrain();
    casters.clear();
    plantRanges.clear();
    figures={};
    lightingWorld=compositePending=false;
    worldSurface=worldDepth=nil;
    releaseStreams();
    releaseShadowMaps();
    releaseAtmosphere();
    [frameDrawable release];
    frameDrawable=nil;
    requestedDrawable=false;
    displayLayer=nil;
    [defaultDepth release];
    [defaultColor release];
    defaultDepth=defaultColor=nil;
    if (scene && scene<MAX_TEX) {
        [gTex[scene].tex release];
        gTex[scene].tex=nil;
    }
    if (depth && depth<MAX_RBO) {
        [gRbo[depth].tex release];
        gRbo[depth].tex=nil;
    }
    memset(gFboContent,0,sizeof gFboContent);
    if (gError==GL_OUT_OF_MEMORY) gError=GL_NO_ERROR;
    if (!interrupted) memoryPressure=false;
}
void dfGLShutdown(void) {
    dfGLDrain();
    releaseStreams();
    [frameDrawable release];
    frameDrawable = nil;
    displayLayer = nil;
    // The renderer deletes its own programs and resources first.
    for (int i = 0; i < MAX_TEX; i++)
        if (gTex[i].used) {
            if (gTex[i].tex) [gTex[i].tex release];
            if (gTex[i].sampler) [gTex[i].sampler release];
            memset(&gTex[i], 0, sizeof gTex[i]);
        }
    for (int i = 0; i < MAX_BUF; i++)
        if (gBuf[i].used) {
            [gBuf[i].metal release];
            memset(&gBuf[i], 0, sizeof gBuf[i]);
        }
    for (int i = 0; i < MAX_RBO; i++)
        if (gRbo[i].used) {
            if (gRbo[i].tex) [gRbo[i].tex release];
            memset(&gRbo[i], 0, sizeof gRbo[i]);
        }
    [ground release]; ground = nil;
    [craft release]; craft = nil;
    [strata release]; strata = nil;
    [yarn release]; yarn = nil;
    releaseAtmosphere();
    [materialSampler release]; materialSampler = nil;
    if (defaultColor) [defaultColor release];
    if (defaultDepth) [defaultDepth release];
    if (dsLessW) [dsLessW release];
    if (dsLessNoW) [dsLessNoW release];
    if (dsLequalW) [dsLequalW release];
    if (dsLequalNoW) [dsLequalNoW release];
    if (dsNone) [dsNone release];
    dsLessW = dsLessNoW = dsLequalW = dsLequalNoW = dsNone = nil;
    [shadowPipe release]; shadowPipe = nil;
    [compositePipe release]; compositePipe = nil;
    [shelterPipe release]; shelterPipe = nil;
    [particlePipe release]; particlePipe = nil;
    [impressionPipe release]; impressionPipe = nil;
    [studioPipe release]; studioPipe = nil;
    [crossingPipe release]; crossingPipe = nil;
    [fabricPipe release]; fabricPipe = nil;
    [skyPipe release]; skyPipe = nil;
    dfFigureReset();
    [figureStore release]; figureStore=nil;
    figures={}; storedPoints=0;
    [figurePipe release]; figurePipe=nil;
    [figureShadowPipe release]; figureShadowPipe=nil;
    [meadowPipe release]; meadowPipe = nil;
    [boughPipe release]; boughPipe = nil;
    [openBoughPipe release]; openBoughPipe = nil;
    [meadowShadowPipe release]; meadowShadowPipe = nil;
    plantRanges.clear();
    for (auto &form : meadow) {
        [form.vertices release];
        [form.indices release];
        form = {};
    }
    effectBatch = nullptr;
    releaseShadowMaps();
    worldDepth = worldSurface = nil;
    casters.clear();
    if (library) [library release];
    [checkedCommands release]; checkedCommands=nil;
    if (queue) [queue release];
    if (dev) [dev release];
    defaultColor = defaultDepth = nil;
    library = nil;
    queue = nil;
    dev = nil;
    // The next scene may use the same integer resource names. No state
    // from the previous library or drawable belongs to its command queue.
    for (unsigned i = 1; i < MAX_PROG; ++i)
        if (gProg[i].used) glDeleteProgram(i);
    memset(gAttr,0,sizeof gAttr);
    memset(gFbo,0,sizeof gFbo);
    memset(gFboContent,0,sizeof gFboContent);
    memset(gBoundTex,0,sizeof gBoundTex);
    memset(gBoundBuf,0,sizeof gBoundBuf);
    gActiveUnit = GL_TEXTURE0;
    gCurFbo = gCurDepth = gUseProg = current = 0;
    gBlend = gDepthTest = gVpX = gVpY = 0;
    gDepthWrite = 1;
    gDepthFunc = GL_LESS;
    gClearColor[0] = gClearColor[1] = gClearColor[2] = 0;
    gClearColor[3] = 1;
    gVpW = 640;
    gVpH = 480;
    gUnpackAlign = 4;
    lightingWorld = compositePending = requestedDrawable = false;
    metrics = {};
    frameLight = {};
    gError = GL_NO_ERROR;
    glReady = 0;
}
int dfGLPresent(int profileFrame) {
    if (!glReady || !displayLayer || !cmd || interrupted) return 0;
    if (enc && !gCurFbo) [enc setDepthStoreAction:MTLStoreActionDontCare];
    endEncoder();
    if (frameDrawable) {
#if !TARGET_OS_SIMULATOR
        trackDrawable(frameDrawable,profileFrame);
#endif
        [cmd presentDrawable:frameDrawable];
        metrics.presented = 1;
        [frameDrawable release];
        frameDrawable = nil;
    }
    // Submit outstanding work even when paused during drawable acquisition.
    streams[current].work=submitted();
    [cmd commit];
    streams[current].fence = cmd;
    streams[current].profileFrame = profileFrame;
    cmd = nil;
    displayLayer = nil;
    current = (current + 1) % 3;
    return 1;
}
