#include "platform.h"
#include "mixer.h"
#include <SDL.h>

static SDL_AudioDeviceID device;
static Mixer mixer;
static FILE *output;
static unsigned ticksRecorded;

// A handheld's sound can take a second and a half to wake up. That's as long as
// everything else put together, so it's opened to one side, and the music starts
// when it's ready. Only the main thread ever uses the device after that.
static SDL_Thread *opening;
static SDL_atomic_t found, answered;
static bool quiet;

static void callback(void *unused, Uint8 *bytes, int length) {
    (void)unused;
    mixFrames(&mixer, (int16_t *)bytes, length / sizeof(int16_t));
}

static SDL_AudioSpec want;
static int openDevice(void *unused) {
    (void)unused;
    const SDL_AudioDeviceID id = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
    fprintf(stderr, "Audio %s %s\n", SDL_GetCurrentAudioDriver(), id ? "open" : SDL_GetError());
    SDL_AtomicSet(&found, (int)id);
    SDL_AtomicSet(&answered, 1);
    return 0;
}
static bool ready(void) {
    if (!device && SDL_AtomicGet(&answered)) {
        SDL_AtomicSet(&answered, 0);
        SDL_WaitThread(opening, NULL);
        opening = NULL;
        device = (SDL_AudioDeviceID)SDL_AtomicGet(&found);
        if (device)
            SDL_PauseAudioDevice(device, quiet);
    }
    return device != 0;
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
    want = spec;
    opening = SDL_CreateThread(openDevice, "sound", NULL);
    if (!opening) { // Then everybody waits
        openDevice(NULL);
        ready();
    }
    return true;
}
void audioPause(bool p) {
    quiet = p;
    if (ready())
        SDL_PauseAudioDevice(device, p);
}
bool audioClose(void) {
    if (opening) { // Gone before it ever made a sound
        SDL_WaitThread(opening, NULL);
        opening = NULL;
        SDL_AtomicSet(&answered, 0);
        device = (SDL_AudioDeviceID)SDL_AtomicGet(&found);
    }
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
    if (!ready())
        return;
    SDL_LockAudioDevice(device);
    mixGame(&mixer, g);
    SDL_UnlockAudioDevice(device);
}
