#include "game.h"
#include <SDL.h>
#define RATE 22050
static SDL_AudioDeviceID device;
static float wave[2048], noise[8192];
typedef struct {
    unsigned phase, step;
    int age, length;
    float gain, hiss;
} Voice;
static Voice voices[12];
static unsigned cursor, beat, clockS, amb;
static int tune, volume, music, effects, river;
static void play(int i, float hz, float duration, float gain, float hiss) {
    voices[i] = (Voice){.step = (unsigned)(hz * (4294967296. / RATE)),
                        .length = (int)(RATE * duration),
                        .gain = gain,
                        .hiss = hiss};
}
static void mix(void *ctx, Uint8 *buf, int bytes) {
    (void)ctx;
    static const int notes[][16] = {
        {294, 440, 554, 659, 740, 659, 554, 440, 330, 494, 587, 740, 659, 587, 440, 330},
        {294, 370, 440, 554, 494, 440, 370, 0, 247, 330, 440, 494, 587, 494, 440, 0},
        {147, 220, 294, 0, 165, 247, 330, 0, 147, 220, 294, 0, 131, 196, 262, 0},
        {220, 330, 440, 0, 392, 294, 330, 0, 196, 294, 392, 0, 330, 247, 294, 0}};
    Sint16 *out = (Sint16 *)buf;
    for (int j = 0; j < bytes / 2; j++) {
        if (!clockS) {
            int n = notes[tune][beat % 16];
            clockS = tune == 2 ? 5300 : tune == 3 ? 15300 : 10400;
            if (n)
                play(beat % 4, n, 1.7, .11, .004);
            if (!(beat % 4))
                play(4 + beat / 4 % 2, n * .5, 3, .075, 0);
            beat++;
        }
        clockS--;
        float total = noise[(amb++ >> 2) % 8192] * river * .00036f * effects;
        for (int i = 0; i < 12; i++) {
            Voice *v = voices + i;
            if (v->age >= v->length)
                continue;
            v->phase += v->step;
            float env = 1 - (float)v->age / v->length;
            env *= env * fminf(1, v->age * .003f);
            v->age++;
            float tone = wave[v->phase >> 21] + .24f * wave[(v->phase >> 20) & 2047] +
                         .11f * wave[((v->phase >> 19) + (v->age >> 3)) & 2047];
            total +=
                env * (tone * v->gain + noise[v->age % 8192] * v->hiss) * (i < 6 ? music : effects);
        }
        out[j] = (Sint16)clamp(total * volume * 300, -32000, 32000);
    }
}
void audioInit(void) {
    for (int i = 0; i < 2048; i++)
        wave[i] = sinf(i * PI / 1024);
    unsigned s = 1;
    for (int i = 0; i < 8192; i++) {
        s = 1664525 * s + 1013904223;
        noise[i] = (s >> 8) / 8388608.f - 1;
    }
    if (SDL_InitSubSystem(SDL_INIT_AUDIO))
        return;
    SDL_AudioSpec spec = {
        .freq = RATE, .format = AUDIO_S16SYS, .channels = 1, .samples = 512, .callback = mix};
    device = SDL_OpenAudioDevice(NULL, 0, &spec, NULL, 0);
    fprintf(stderr, "Audio %s %s\n", SDL_GetCurrentAudioDriver(), device ? "open" : SDL_GetError());
    if (device)
        SDL_PauseAudioDevice(device, 0);
}
void audioPause(bool p) {
    if (device)
        SDL_PauseAudioDevice(device, p);
}
void audioClose(void) {
    if (device)
        SDL_CloseAudioDevice(device);
}
void sound(Game *g) {
    if (!device)
        return;
    SDL_LockAudioDevice(device);
    volume = g->opt.volume;
    music = g->page == CARILLON ? 0 : g->opt.music;
    effects = g->opt.effects;
    river = g->p.area ? 0 : (int)clamp(12 - fabsf(g->p.z - 28), 0, 10);
    tune = g->page <= CREATE               ? 0
           : places[g->p.area].underground ? 3
           : g->fight.conflict || g->cool  ? 2
                                           : 1;
    int i = g->sound;
    if (i >= TONE_LOW && i <= TONE_TOP) {
        static const float tones[] = {293.66f, 369.99f, 440.f, 587.33f};
        float base = tones[i - TONE_LOW];
        play(6 + cursor++ % 6, base, 1.82f, .176f, .005f);
        play(6 + cursor++ % 6, base * 2.754f, .715f, .052f, 0);
        i = 0;
    }
    if (i) {
        static const float hz[] = {0, 620, 493, 185, 880, 98, 740, 85, 62, 277, 1280},
                           dur[] = {0, .16, 2, .18, .8, .31, .56, .12, .48, .42, .18};
        play(6 + (cursor++) % 6, hz[i], dur[i], i == FOOT ? .04 : .16,
             i == STEEL || i == SPLASH || i == ROAR ? .14
             : i == FOOT                            ? .06
                                                    : .006);
        if (i == BELL || i == CHIME || i == MAGIC)
            play(6 + (cursor++) % 6, hz[i] * 1.504f, dur[i] * .81, .085, 0);
    }
    SDL_UnlockAudioDevice(device);
}
