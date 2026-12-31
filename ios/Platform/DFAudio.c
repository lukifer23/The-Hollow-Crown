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
static _Atomic bool failed, profiling;
static bool playing;

int dfAudioIsRunning(void) { return playing; }
int dfAudioHasFailed(void) { return failed; }

void dfAudioProfile(int enabled) {
    profiling = false;
    if (!enabled) return;
    samples = audibleFrames = stereoFrames = previousCallback = 0;
    starts = failures = longGaps = maxGapUS = maxMixUS = 0;
    profiling = true;
}
DFAudioMetrics dfAudioMetrics(void) {
    return (DFAudioMetrics){audibleFrames,stereoFrames,starts,failures,longGaps,maxGapUS,maxMixUS};
}
static void activity(uint64_t start,const int16_t *pair,int rate) {
    // Ignore prefill and the intentionally silent interval while paused.
    // An interval longer than the entire queue is a risk signal. It is
    // not an observation of the device's actual analog output.
    uint64_t end = clock_gettime_nsec_np(CLOCK_UPTIME_RAW);
    uint32_t elapsed = (uint32_t)((end-start)/1000);
    if (elapsed>maxMixUS) maxMixUS = elapsed;
    uint64_t last = atomic_exchange_explicit(&previousCallback,start,memory_order_relaxed);
    if (last) {
        uint64_t gap = start-last;
        if (gap*rate>(uint64_t)frames*buffers*1000000000ULL) ++longGaps;
        if (gap/1000>maxGapUS) maxGapUS = (uint32_t)(gap/1000);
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
    failed = false;
    const AudioStreamBasicDescription format = {
        .mSampleRate = rate, .mFormatID = kAudioFormatLinearPCM,
        .mFormatFlags = kLinearPCMFormatFlagIsSignedInteger | kLinearPCMFormatFlagIsPacked,
        .mBytesPerPacket = frameBytes, .mFramesPerPacket = 1, .mBytesPerFrame = frameBytes,
        .mChannelsPerFrame = channels, .mBitsPerChannel = 16,
    };
    serial = dispatch_queue_create("com.dawnforge.audio", DISPATCH_QUEUE_SERIAL);
    AudioQueueOutputCallbackBlock render = ^(AudioQueueRef queue, AudioQueueBufferRef b) {
        uint64_t start = profiling ? clock_gettime_nsec_np(CLOCK_UPTIME_RAW) : 0;
        fill(b->mAudioData, frames);
        if (start) activity(start,b->mAudioData,rate);
        b->mAudioDataByteSize = frames * frameBytes;
        if (AudioQueueEnqueueBuffer(queue, b, 0, NULL)) {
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
#if TARGET_OS_SIMULATOR
    // Exercise the mix and queue on unattended runs without taking over
    // the Mac's speakers. The app's audio settings are left intact.
    if (getenv("DF_AUDIO_SILENT"))
        AudioQueueSetParameter(output, kAudioQueueParam_Volume, 0);
#endif
    if (dfAudioResume()) return 1;
error:
    dfAudioClose();
    return 0;
}

void dfAudioSync(void *context, void (*update)(void *)) {
    if (playing) dispatch_sync_f(serial, context, update);
}
int dfAudioResume(void) {
    if (output && !playing && !failed) {
        previousCallback = 0;
        playing = check(AudioQueueStart(output, NULL), "start");
        if (playing) ++starts;
        else ++failures;
    }
    return playing && !failed;
}
void dfAudioPause(void) {
    if (playing && !check(AudioQueuePause(output), "pause")) {
        ++failures;
        failed = true;
    }
    playing = false;
}
uint64_t dfAudioSamples(void) { return samples; }
