#pragma once
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

// The callback and game updates share a serial queue. Only the callback
// runs asynchronously, and it never receives a pointer to the live Game.
typedef void (*DFFillAudio)(int16_t *pcm, unsigned count);
int dfAudioOpen(int rate, DFFillAudio fill);
void dfAudioSync(void *context, void (*update)(void *));
int dfAudioResume(void);
void dfAudioPause(void);
void dfAudioClose(void);
uint64_t dfAudioSamples(void);
#ifdef __cplusplus
}
#endif
