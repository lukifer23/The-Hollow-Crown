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
void dfAudioSync(void *context, void (*update)(void *));
int dfAudioResume(void);
void dfAudioPause(void);
void dfAudioClose(void);
uint64_t dfAudioSamples(void);
int dfAudioIsRunning(void);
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
