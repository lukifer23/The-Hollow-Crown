#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

// The callback and game updates share a serial queue. Only the callback
// runs asynchronously, and it never receives a pointer to the live Game.
// Count is stereo frames. The destination holds count interleaved L/R pairs.
typedef void (*DFFillAudio)(int16_t *pcm, unsigned count);
int dfAudioOpen(int rate, DFFillAudio fill);
#ifdef DF_MEASURE_JOURNEY
void dfAudioMeasurement(int active);
float dfAudioQueueVolume(void);
#endif
// The peak covers the interval from the start of one active fill to
// the start of the next. The previous fill and any game updates ran on
// the same serial queue. Unobserved time includes Core Audio scheduling.
typedef struct {
    uint32_t intervalUS, previousUS, mixUS, enqueueUS, gameUS, updates;
} DFAudioGap;
typedef struct {
    uint64_t waitNS, workNS;
    uint32_t calls, maxEnqueueUS;
    DFAudioGap gap;
} DFAudioStep;
// Pass a zeroed accumulator per displayed frame only during profiling.
// A tick with no audio update leaves it alone.
void dfAudioSync(void *context, void (*update)(void *), DFAudioStep *timing);
int dfAudioResume(void);
void dfAudioPause(void);
void dfAudioClose(void);
uint64_t dfAudioSamples(void);
int dfAudioIsRunning(void);
// Session events are accumulated on the main thread until the next
// recorded frame. Keep the bit order in tools/ios/queue_timing.py.
enum DFAudioEvent {
    DFSessionRequest = 1u << 0, DFSessionReady = 1u << 1, DFSessionDenied = 1u << 2,
    DFQueueOpened = 1u << 3, DFQueueResumed = 1u << 4, DFQueueUnavailable = 1u << 5,
    DFInterruptBegin = 1u << 6, DFInterruptEnd = 1u << 7,
    DFDeviceAdded = 1u << 8, DFDeviceLost = 1u << 9, DFRouteReconfigured = 1u << 10,
    DFMediaReset = 1u << 11, DFQueueStalled = 1u << 12, DFQueueError = 1u << 13,
    DFSessionResign = 1u << 14, DFSessionActive = 1u << 15
};
// Main thread only. Clear on each new activation. Monotonic seconds.
typedef struct {
    uint64_t queued;
    double changed, next;
    unsigned readings;
    int advanced;
} DFAudioWatch;
int dfAudioStalled(DFAudioWatch *watch, double now, uint64_t queued);
void dfAudioNote(enum DFAudioEvent event);
unsigned dfAudioTakeEvents(void);
int dfAudioHasFailed(void);
typedef struct {
    uint64_t audible, stereo;
    uint32_t starts, failures, longGaps, maxGapUS, maxMixUS;
    uint32_t queueUS, firstUS, peakRun, peakCall, peakPhase;
    uint32_t inactiveCalls, inactiveGaps, inactiveMaxUS, deviceIO;
} DFAudioMetrics;
void dfAudioProfile(int enabled);
void dfAudioDeviceIO(double seconds);
DFAudioMetrics dfAudioMetrics(void);
#ifdef __cplusplus
}
#endif
