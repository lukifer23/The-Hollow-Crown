#include "DFAudio.h"
#include <AudioToolbox/AudioQueue.h>
#include <dispatch/dispatch.h>
#include <stdatomic.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <TargetConditionals.h>

enum { frames = 256, buffers = 3, channels = 2,
       frameBytes = channels * sizeof(int16_t) };
static AudioQueueRef output;
static dispatch_queue_t serial;
static _Atomic uint64_t samples, audibleFrames, stereoFrames, previousCallback;
static _Atomic uint32_t starts, failures, longGaps, maxGapUS, maxMixUS;
// AudioQueue may return a batch of buffers during route transitions.
// Distinguish that from a long gap halfway through active playback.
enum { Priming, Starting, Running, Pausing, Paused, Closing };
static _Atomic uint64_t startedAt;
static _Atomic uint32_t phase, run, refill, firstUS, peakRun, peakCall, peakPhase;
static _Atomic uint32_t inactiveCalls, inactiveGaps, inactiveMaxUS;
static uint32_t queueUS, deviceIO;
static _Atomic bool failed, profiling;
static bool playing;
static unsigned events;

// Accessed on the serial queue only, including the copy to the game's
// synchronous update. No locks, synchronous reads from the UI or logging
// on the callback. Priming runs before AudioQueueStart and is excluded.
typedef struct {
    uint64_t gameNS;
    uint32_t previousUS, mixUS, enqueueUS, maxEnqueueUS, updates;
    DFAudioGap gap;
} RefillHistory;
static RefillHistory interval;

// Give a new route extra time to start. After the first real progress,
// respond in about half a second. A single slow display callback cannot
// prove that the independent audio thread has stopped.
int dfAudioStalled(DFAudioWatch *w, double now, uint64_t queued) {
    if (!w->readings || now<w->changed || queued<w->queued) {
        *w=(DFAudioWatch){.queued=queued,.changed=now,.next=now+.125,.readings=1};
        return 0;
    }
    if (now<w->next) return 0;
    w->next=now+.125;
    if (queued!=w->queued) {
        w->advanced=1;
        w->queued=queued;
        w->changed=now;
        w->readings=1;
    } else if (w->readings<4) ++w->readings;
    return w->readings>=4 && now-w->changed>=(w->advanced ? .5 : 1.25);
}

void dfAudioNote(enum DFAudioEvent event) {
    if (profiling) events |= event;
}
unsigned dfAudioTakeEvents(void) {
    unsigned value = events;
    events = 0;
    return value;
}

#ifdef DF_MEASURE_JOURNEY
// The launch environment outlives the journey. A new queue after
// Back to title belongs to the player, even in the same process.
static bool measuring;
void dfAudioMeasurement(int active) { measuring=active!=0; }
float dfAudioQueueVolume(void) {
    AudioQueueParameterValue v;
    if (!output || AudioQueueGetParameter(output,kAudioQueueParam_Volume,&v)) return -1;
    return v;
}
#endif

int dfAudioIsRunning(void) { return playing; }
int dfAudioHasFailed(void) { return failed; }

void dfAudioDeviceIO(double seconds) {
    deviceIO = (uint32_t)(seconds * 1000000 + .5);
}
void dfAudioProfile(int enabled) {
    profiling = false;
    events = 0;
    if (!enabled) return;
    samples = audibleFrames = stereoFrames = previousCallback = 0;
    starts = failures = longGaps = maxGapUS = maxMixUS = 0;
    startedAt = phase = run = refill = firstUS = peakRun = peakCall = peakPhase = 0;
    inactiveCalls = inactiveGaps = inactiveMaxUS = 0;
    profiling = true;
}
DFAudioMetrics dfAudioMetrics(void) {
    return (DFAudioMetrics){audibleFrames,stereoFrames,starts,failures,longGaps,maxGapUS,maxMixUS,
                            queueUS,firstUS,peakRun,peakCall,peakPhase,
                            inactiveCalls,inactiveGaps,inactiveMaxUS,deviceIO};
}
static void activity(uint64_t start, uint32_t state, const int16_t *pair, int rate) {
    // Ignore prefill and the intentionally silent interval while paused.
    // An interval longer than the entire queue is a risk signal. It is
    // not an observation of the device's actual analog output.
    uint64_t end = clock_gettime_nsec_np(CLOCK_UPTIME_RAW);
    uint32_t elapsed = (uint32_t)((end-start)/1000);
    if (elapsed>maxMixUS) maxMixUS = elapsed;
    uint64_t last = atomic_exchange_explicit(&previousCallback,start,memory_order_relaxed);
    // A queue may still deliver completed buffers after AudioQueuePause
    // returns. Preserve those measurements separately from live playback.
    bool active = state==Running || state==Starting;
    uint32_t ordinal = active ? ++refill : 0;
    if (ordinal==1 && startedAt && start>startedAt) firstUS=(uint32_t)((start-startedAt)/1000);
    if (!active && state!=Priming) {
        ++inactiveCalls;
        if (last) {
            uint64_t gap = start-last;
            if (gap*rate>(uint64_t)frames*buffers*1000000000ULL) ++inactiveGaps;
            if (gap/1000>inactiveMaxUS) inactiveMaxUS=(uint32_t)(gap/1000);
        }
    }
    if (active && last) {
        uint64_t gap = start-last;
        if (gap*rate>(uint64_t)frames*buffers*1000000000ULL) ++longGaps;
        if (gap/1000>maxGapUS) {
            peakRun=run;
            peakCall=ordinal;
            peakPhase=state;
            interval.gap=(DFAudioGap){
                (uint32_t)(gap/1000), interval.previousUS, interval.mixUS,
                interval.enqueueUS, (uint32_t)(interval.gameNS/1000), interval.updates
            };
            maxGapUS=interval.gap.intervalUS;
        }
    }
    if (active) {
        interval.mixUS=elapsed;
        interval.updates=0;
        interval.gameNS=0;
    }
    int audible = 0, distinct = 0;
    for (int i=0; i<frames; ++i) {
        audible += (pair[2*i] | pair[2*i+1])!=0;
        distinct += pair[2*i]!=pair[2*i+1];
    }
    audibleFrames += audible;
    stereoFrames += distinct;
}

static bool check(OSStatus status, const char *operation) {
    if (!status) return true;
    fprintf(stderr, "[Audio] %s failed (%d)\n", operation, (int)status);
    return false;
}
void dfAudioClose(void) {
    if (output) {
        // A synchronous stop can return all outstanding buffers. Finish
        // the already running fill before stopping, then decline returned
        // buffers without advancing the mixer or enqueuing on a dead queue.
        phase=Closing;
        dispatch_sync(serial, ^{});
        AudioQueueStop(output, true);
        AudioQueueDispose(output, true);
        output = NULL;
    }
    if (serial) {
        dispatch_sync(serial, ^{}); // finish any callback before unmapping the sample bank
        dispatch_release(serial);
        serial = NULL;
    }
    playing = false;
}

int dfAudioOpen(int rate, DFFillAudio fill) {
    dfAudioClose();
    if (!profiling) samples = 0;
    phase=Priming;
    startedAt=previousCallback=0;
    queueUS=frames*buffers*1000000ULL/rate;
    failed = false;
    const AudioStreamBasicDescription format = {
        .mSampleRate = rate, .mFormatID = kAudioFormatLinearPCM,
        .mFormatFlags = kLinearPCMFormatFlagIsSignedInteger | kLinearPCMFormatFlagIsPacked,
        .mBytesPerPacket = frameBytes, .mFramesPerPacket = 1, .mBytesPerFrame = frameBytes,
        .mChannelsPerFrame = channels, .mBitsPerChannel = 16,
    };
    dispatch_queue_attr_t callback = dispatch_queue_attr_make_with_qos_class(
        DISPATCH_QUEUE_SERIAL, QOS_CLASS_USER_INTERACTIVE, 0);
    serial = dispatch_queue_create("com.dawnforge.audio", callback);
    AudioQueueOutputCallbackBlock render = ^(AudioQueueRef queue, AudioQueueBufferRef b) {
        uint64_t start = profiling ? clock_gettime_nsec_np(CLOCK_UPTIME_RAW) : 0;
        uint32_t state = phase;
        if (state==Closing) return;
        fill(b->mAudioData, frames);
        if (start) activity(start,state,b->mAudioData,rate);
        b->mAudioDataByteSize = frames * frameBytes;
        bool timed = start && (state==Running || state==Starting);
        uint64_t enqueue = timed ? clock_gettime_nsec_np(CLOCK_UPTIME_RAW) : 0;
        OSStatus status = AudioQueueEnqueueBuffer(queue, b, 0, NULL);
        if (timed) {
            uint64_t end=clock_gettime_nsec_np(CLOCK_UPTIME_RAW);
            interval.enqueueUS=(uint32_t)((end-enqueue)/1000);
            interval.previousUS=(uint32_t)((end-start)/1000);
            if (interval.enqueueUS>interval.maxEnqueueUS) interval.maxEnqueueUS=interval.enqueueUS;
        }
        if (status) {
            ++failures;
            failed = true;
        } else samples += frames;
    };
    if (!check(AudioQueueNewOutputWithDispatchQueue(&output, &format, 0, serial, render), "open"))
        goto error;
    for (int i = 0; i < buffers; i++) {
        AudioQueueBufferRef b;
        if (!check(AudioQueueAllocateBuffer(output, frames * frameBytes, &b), "allocate"))
            goto error;
        render(output, b);
        if (failed) goto error;
    }
#if TARGET_OS_SIMULATOR || defined(DF_MEASURE_JOURNEY)
    // Unattended runs exercise the full mixer with the queue volume at
    // zero. This preference is unavailable in normal device builds.
    bool mute=getenv("DF_AUDIO_SILENT")!=NULL;
#ifdef DF_MEASURE_JOURNEY
    mute=mute && measuring;
#endif
    if (mute &&
        !check(AudioQueueSetParameter(output,kAudioQueueParam_Volume,0),"silence"))
        goto error;
#endif
    if (dfAudioResume()) return 1;
error:
    dfAudioClose();
    return 0;
}

typedef struct {
    void *context;
    void (*update)(void *);
    DFAudioStep *timing;
    uint64_t submitted;
} GameUpdate;

static void timedUpdate(void *arg) {
    GameUpdate *request=arg;
    uint64_t start=clock_gettime_nsec_np(CLOCK_UPTIME_RAW);
    request->update(request->context);
    uint64_t work=clock_gettime_nsec_np(CLOCK_UPTIME_RAW)-start;
    interval.gameNS+=work;
    ++interval.updates;
    DFAudioStep *step=request->timing;
    step->waitNS+=start-request->submitted;
    step->workNS+=work;
    ++step->calls;
    step->gap=interval.gap;
    step->maxEnqueueUS=interval.maxEnqueueUS;
}

void dfAudioSync(void *context, void (*update)(void *), DFAudioStep *timing) {
    if (!playing) return;
    if (!timing) {
        dispatch_sync_f(serial,context,update);
        return;
    }
    // Never pass the live game to an asynchronous job. The snapshot
    // crosses back on this existing handoff, sometimes a frame later.
    GameUpdate request={context,update,timing,clock_gettime_nsec_np(CLOCK_UPTIME_RAW)};
    dispatch_sync_f(serial,&request,timedUpdate);
}
int dfAudioResume(void) {
    if (output && !playing && !failed) {
        if (profiling) {
            dispatch_sync(serial,^{
                previousCallback=refill=firstUS=0;
                if (!run) interval=(RefillHistory){0};
                ++run;
                phase=Starting;
                startedAt=clock_gettime_nsec_np(CLOCK_UPTIME_RAW);
            });
        }
        playing = check(AudioQueueStart(output, NULL), "start");
        phase=playing ? Running : Paused;
        if (playing) ++starts;
        else ++failures;
    }
    return playing && !failed;
}
void dfAudioPause(void) {
    phase=Pausing;
    if (playing && !check(AudioQueuePause(output), "pause")) {
        ++failures;
        failed = true;
    }
    phase=Paused;
    playing = false;
}
uint64_t dfAudioSamples(void) { return samples; }
