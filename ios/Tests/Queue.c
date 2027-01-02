// Open real Core Audio queues without sending sound to the room. Mute
// the game mixer during ordinary play so we can read the unmuted queue.
#include "DFAudio.h"
#include "mixer.h"
#include <stdlib.h>
#include <time.h>
#include <string.h>

static Game traveler;
static Mixer mixer;

static void render(int16_t *pcm,unsigned count) {
    dfStereoFrames(&mixer,pcm,count);
}

static void update(void *context) {
    mixGame(&mixer,context);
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
    DFAudioStep step={0};
    unsigned calls=0;
    for (int i=0;i<200 && dfAudioSamples()<4096 && !dfAudioHasFailed();++i) {
        dfAudioSync(&traveler,update,&step);
        ++calls;
        nanosleep(&(struct timespec){.tv_nsec=10000000},NULL);
    }
    dfAudioSync(&traveler,update,&step);
    ++calls;
    float gain=dfAudioQueueVolume();
    DFAudioMetrics m=dfAudioMetrics();
    DFAudioGap gap=step.gap;
    bool ok=step.calls==calls && step.workNS && gap.intervalUS &&
            gap.intervalUS<=m.maxGapUS && gap.previousUS+gap.gameUS<=gap.intervalUS &&
            gap.mixUS+gap.enqueueUS<=gap.previousUS && gap.mixUS<=m.maxMixUS &&
            gap.enqueueUS<=step.maxEnqueueUS && gap.updates<=calls &&
            dfAudioSamples()>=4096 && dfAudioIsRunning() && !dfAudioHasFailed() &&
            !m.failures && (measuring ? gain==0 && m.audible>0 : gain==1 && !m.audible);
    fprintf(stderr,"%s, queue gain %.3f, %llu frames, %llu nonzero before queue volume\n",
            measuring ? "Journey" : "Title",gain,(unsigned long long)dfAudioSamples(),
            (unsigned long long)m.audible);
    fprintf(stderr,"  %u updates, gap %u us, prior callback %u (%u mix, %u enqueue), "
            "%u between (%u updates), peak enqueue %u us\n",calls,gap.intervalUS,gap.previousUS,
            gap.mixUS,gap.enqueueUS,gap.gameUS,gap.updates,step.maxEnqueueUS);
    dfAudioClose();
    dfAudioSync(&traveler,update,&step);
    if (step.calls!=calls) return false;
    // Core Audio also returns outstanding buffers during synchronous stop.
    return ok && !dfAudioHasFailed() && !dfAudioMetrics().failures && !dfAudioIsRunning();
}

// Replay recorded foreground observations from tools/ios/queue_timing.py
// through the production watchdog. Zero denotes an inactive queue.
static int observe(void) {
    DFAudioWatch w={0};
    unsigned file,frame,run,recording=0,current=0,anchor=0;
    unsigned long long samples,previous=0;
    double dt,now=0,changed=0;
    bool reported=false;
    int got;
    while ((got=scanf("%u %u %lf %u %llu",&file,&frame,&dt,&run,&samples))==5) {
        if (file!=recording || run!=current) {
            w=(DFAudioWatch){0};
            now=0;
            recording=file;
            current=run;
        }
        now+=dt*.001;
        if (!run) continue;
        if (!w.readings || samples!=previous) {
            previous=samples;
            changed=now;
            anchor=frame;
            reported=false;
        }
        if (!reported && dfAudioStalled(&w,now,samples)) {
            printf("Trace %u, start %u, alarm at frame %u, %.3f ms since frame %u.\n",
                   file,run,frame,(now-changed)*1000,anchor);
            reported=true;
        }
    }
    return got==EOF && recording ? 0 : 2;
}

int main(int argc,char **argv) {
    if (argc==2 && !strcmp(argv[1],"--observe")) return observe();
    if (argc!=2 || !getenv("DF_AUDIO_SILENT") || !storage(argv[1])) return 2;
    world();
    init(&traveler);
    if (!play(false) || !play(true) || !play(true) || !play(false) || !play(false)) return 1;
    puts("PASS measurement mute, route rebuild and return to the title with ordinary queue volume");
    return 0;
}
