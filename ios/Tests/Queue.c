// Open real Core Audio queues without sending sound to the room. Mute
// the game mixer during ordinary play so we can read the unmuted queue.
#include "DFAudio.h"
#include "mixer.h"
#include <stdlib.h>
#include <time.h>

static Game traveler;
static Mixer mixer;

static void render(int16_t *pcm,unsigned count) {
    dfStereoFrames(&mixer,pcm,count);
}

static bool play(bool measuring) {
    dfAudioMeasurement(measuring);
    dfAudioProfile(1);
    traveler.opt.volume=measuring ? 10 : 0;
    traveler.opt.music=traveler.opt.effects=10;
    mixInit(&mixer);
    mixGame(&mixer,&traveler);
    if (!dfAudioOpen(MIX_HZ,render)) return false;
    // Require actual callbacks beyond the three prefilled buffers.
    for (int i=0;i<200 && dfAudioSamples()<4096 && !dfAudioHasFailed();++i)
        nanosleep(&(struct timespec){.tv_nsec=10000000},NULL);
    float gain=dfAudioQueueVolume();
    DFAudioMetrics m=dfAudioMetrics();
    bool ok=dfAudioSamples()>=4096 && dfAudioIsRunning() && !dfAudioHasFailed() &&
            !m.failures && (measuring ? gain==0 && m.audible>0 : gain==1 && !m.audible);
    fprintf(stderr,"%s, queue gain %.3f, %llu frames, %llu nonzero before queue volume\n",
            measuring ? "Journey" : "Title",gain,(unsigned long long)dfAudioSamples(),
            (unsigned long long)m.audible);
    dfAudioClose();
    // Core Audio also returns outstanding buffers during synchronous stop.
    return ok && !dfAudioHasFailed() && !dfAudioMetrics().failures && !dfAudioIsRunning();
}

int main(int argc,char **argv) {
    if (argc!=2 || !getenv("DF_AUDIO_SILENT") || !storage(argv[1])) return 2;
    world();
    init(&traveler);
    if (!play(false) || !play(true) || !play(true) || !play(false) || !play(false)) return 1;
    puts("PASS measurement mute, route rebuild and return to the title with ordinary queue volume");
    return 0;
}
