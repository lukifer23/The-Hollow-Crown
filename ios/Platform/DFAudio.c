#include "DFAudio.h"
#include <AudioToolbox/AudioQueue.h>
#include <dispatch/dispatch.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <TargetConditionals.h>

enum { frames = 384, buffers = 3 };
static AudioQueueRef output;
static dispatch_queue_t serial;
static _Atomic uint64_t samples;
static _Atomic bool failed;
static bool playing;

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
    samples = 0;
    failed = false;
    const AudioStreamBasicDescription format = {
        .mSampleRate = rate, .mFormatID = kAudioFormatLinearPCM,
        .mFormatFlags = kLinearPCMFormatFlagIsSignedInteger | kLinearPCMFormatFlagIsPacked,
        .mBytesPerPacket = 2, .mFramesPerPacket = 1, .mBytesPerFrame = 2,
        .mChannelsPerFrame = 1, .mBitsPerChannel = 16,
    };
    serial = dispatch_queue_create("com.dawnforge.audio", DISPATCH_QUEUE_SERIAL);
    AudioQueueOutputCallbackBlock render = ^(AudioQueueRef queue, AudioQueueBufferRef b) {
        fill(b->mAudioData, frames);
        b->mAudioDataByteSize = frames * sizeof(int16_t);
        if (AudioQueueEnqueueBuffer(queue, b, 0, NULL)) failed = true;
        else samples += frames;
    };
    if (!check(AudioQueueNewOutputWithDispatchQueue(&output, &format, 0, serial, render), "open"))
        goto error;
    for (int i = 0; i < buffers; i++) {
        AudioQueueBufferRef b;
        if (!check(AudioQueueAllocateBuffer(output, frames * sizeof(int16_t), &b), "allocate"))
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
    if (output && !playing && !failed)
        playing = check(AudioQueueStart(output, NULL), "start");
    return playing && !failed;
}
void dfAudioPause(void) {
    if (playing) check(AudioQueuePause(output), "pause");
    playing = false;
}
uint64_t dfAudioSamples(void) { return samples; }
