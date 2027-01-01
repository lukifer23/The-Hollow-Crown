#pragma once
#include "game.h"

enum { REST_ROUNDS = 2, REST_SECONDS = 25 }; // Out of doors. See playSong
enum { MIX_HZ = 22050, MUSIC_VOICES = 14, VOICES = 24, ECHO = 4096 };

typedef struct {
    int theme;
    float volume, music, effects, wind, water, rain, room;
    float fire, mill, birds, owls, drips, crossing, bridle, pipes, horn;
} Soundscape;
#ifdef DF_IOS_AUDIO
#include "DFStereo.h"
#endif
typedef struct {
    const int16_t *samples;
    uint32_t phase, rate, left, release;
    float gain, decrement, last;
} Voice;
typedef struct {
    Soundscape scene, level;
    uint32_t random, event, position, nature, timber, spark, drip, gate;
    float air, rush, gust, drops, low, thunder;
    Voice voices[VOICES];
    float tail[2], delay[2][ECHO];
    unsigned echo, steps, tack, breath, signalNote, stolen[2], peakVoices, limited;
    int playing;
    unsigned crossingSamples;
    unsigned rounds, rest; // Times through a tune, and samples left of the quiet after it
    bool hoof;
    int axle, millTooth;
#ifdef DF_IOS_AUDIO
    DFStereo stereo;
#endif
} Mixer;

Soundscape listenTo(const Game *g);
void mixInit(Mixer *m);
void mixGame(Mixer *m, const Game *g);
void mixFrames(Mixer *m, int16_t *out, unsigned frames);
#ifdef DF_IOS_AUDIO
void dfReopenMix(Mixer *m, const Game *g);
void dfStereoFrames(Mixer *m, int16_t *output, unsigned frames);
#endif
unsigned songLength(int theme);
bool restful(int theme); // Stops now and then, and lets you hear where you are
unsigned bankBytes(void);
