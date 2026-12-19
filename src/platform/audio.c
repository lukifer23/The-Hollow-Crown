#include "platform.h"
#include "mixer.h"
#include <SDL.h>

static SDL_AudioDeviceID device;
static Mixer mixer;
static FILE *output;
static unsigned ticksRecorded;

static void callback(void *unused, Uint8 *bytes, int length) {
    (void)unused;
    mixFrames(&mixer, (int16_t *)bytes, length / sizeof(int16_t));
}

bool audioInit(const char *path) {
    mixInit(&mixer);
    if (path) {
        // Real-time callback and deterministic file recording are exclusive.
        // Refuse to replace an existing path selected by the user.
        ticksRecorded = 0;
        output = fopen(path, "wbx");
        return output != NULL;
    }
    if (SDL_InitSubSystem(SDL_INIT_AUDIO)) {
        fprintf(stderr, "No audio device. %s\n", SDL_GetError());
        return true;
    }
    SDL_AudioSpec spec = {.freq = MIX_HZ,
                          .format = AUDIO_S16SYS,
                          .channels = 1,
                          .samples = 512,
                          .callback = callback};
    device = SDL_OpenAudioDevice(NULL, 0, &spec, NULL, 0);
    fprintf(stderr, "Audio %s %s\n", SDL_GetCurrentAudioDriver(), device ? "open" : SDL_GetError());
    if (device)
        SDL_PauseAudioDevice(device, 0);
    return true;
}
void audioPause(bool p) {
    if (device)
        SDL_PauseAudioDevice(device, p);
}
bool audioClose(void) {
    if (device)
        SDL_CloseAudioDevice(device);
    device = 0;
    if (!output)
        return true;
    bool ok = !ferror(output);
    if (fclose(output))
        ok = false;
    output = NULL;
    return ok;
}

void sound(const Game *g) {
    if (output) {
        // 22,050 samples per second gives 735 for every pair of simulation ticks.
        int16_t chunk[(MIX_HZ + 59) / 60];
        unsigned count = MIX_HZ / 60 + (ticksRecorded++ & 1);
        mixGame(&mixer, g);
        mixFrames(&mixer, chunk, count);
        if (fwrite(chunk, sizeof *chunk, count, output) != count)
            perror("Recording audio");
        return;
    }
    if (!device)
        return;
    SDL_LockAudioDevice(device);
    mixGame(&mixer, g);
    SDL_UnlockAudioDevice(device);
}
