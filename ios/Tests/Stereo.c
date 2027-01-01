// Compare the actual stereo path with the mono reference, without changing
// the saved traveler or routing any signals to the Mac's speakers.
#include "mixer.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static Game traveler;
static Mixer original, stream, small;
static unsigned long long compared, separated;
static int furthest;

static void reset(void) {
    mixInit(&original);
    mixInit(&stream);
    mixInit(&small);
}
static void listen(void) {
    mixGame(&original,&traveler);
    mixGame(&stream,&traveler);
    mixGame(&small,&traveler);
    Soundscape scene = listenTo(&traveler);
    assert(!memcmp(&scene,&stream.scene,sizeof scene));
}

// Exercise a single-sample dispatch, a normal 256-frame callback, and
// changes in callback length across voice theft, room taps and song loops.
static void checkBlock(unsigned n,bool center) {
    int16_t mono[1537], audio[3076], other[3074];
    assert(n<=COUNT(mono));
    mixFrames(&original,mono,n);
    audio[0] = audio[2*n+1] = 21783;
    dfStereoFrames(&stream,audio+1,n);
    assert(audio[0]==21783 && audio[2*n+1]==21783);
    static const unsigned sizes[] = {1,3,47,64,7,23,125,2,256};
    for (unsigned i=0,k=0; i<n; ++k) {
        unsigned count = sizes[k%COUNT(sizes)];
        if (count>n-i) count = n-i;
        dfStereoFrames(&small,other+2*i,count);
        i += count;
    }
    for (unsigned i=0;i<n;++i) {
        int left = audio[1+2*i], right = audio[2+2*i];
        assert(left+right==2*mono[i]);
        assert(left==other[2*i] && right==other[2*i+1]);
        assert(left!=INT16_MIN && right!=INT16_MIN);
        if (center) assert(left==right);
        int separation = abs(left-right);
        if (furthest<separation) furthest = separation;
        separated += separation>0;
    }
    assert(!stream.stereo.destination && !small.stereo.destination);
    assert(stream.random==original.random && original.playing==stream.playing &&
           stream.position==original.position && original.event==stream.event &&
           original.limited==stream.limited && original.stolen[1]==stream.stolen[1]);
    compared += n;
}

// Compare two continuations of the same live mix. The interrupted copy
// reopens between ticks while a footfall still owns the sound slot.
static void reopen(void) {
    reset();
    traveler.opt.volume=traveler.opt.effects=traveler.opt.music=10;
    traveler.sound=FOOT;
    mixGame(&stream,&traveler);
    int16_t a[1024],b[1024];
    dfStereoFrames(&stream,a,512);
    assert(stream.level.volume>0 && stream.position);
    original=stream;
    dfReopenMix(&stream,&traveler);
    assert(!stream.level.volume && stream.position==original.position &&
           stream.random==original.random && stream.steps==original.steps &&
           stream.event==original.event && stream.rest==original.rest &&
           stream.rounds==original.rounds && stream.playing==original.playing);
    // The gain closes 0.6% of the remaining distance per frame. Check
    // its first three packets and compare both channels after it settles.
    for (int block=0;block<10;block++) {
        dfStereoFrames(&original,a,256);
        dfStereoFrames(&stream,b,256);
        assert(stream.position==original.position && stream.event==original.event &&
               stream.random==original.random && !memcmp(stream.voices,original.voices,sizeof stream.voices));
        if (block==0) assert(memcmp(a,b,512*sizeof *a) && stream.level.volume>.78f && stream.level.volume<.80f);
        if (block==1) assert(stream.level.volume>.95f && stream.level.volume<.96f);
        if (block==2) assert(stream.level.volume>.99f);
    }
    dfStereoFrames(&original,a,512);
    dfStereoFrames(&stream,b,512);
    assert(!memcmp(a,b,sizeof a));
    bool audible=false;
    for (int i=512;i<1024;i++) audible |= b[i]!=0;
    assert(audible);
    traveler.opt.volume=0;
    dfReopenMix(&stream,&traveler);
    dfStereoFrames(&stream,b,512);
    for (int i=0;i<1024;i++) assert(!b[i]);
    puts("PASS output rebuild, no repeated step, exact stereo after ramp, new mute applied before prefill");
}

int main(int argc,char **argv) {
    if (argc!=2 || !storage(argv[1])) return 2;
    world();
    Save player;
    assert(load(2,&player)>0 && valid(&player) && player.area==HOME);
    resume(&traveler,player);
    traveler.opt.volume = traveler.opt.music = traveler.opt.effects = 10;
    traveler.opt.effects = 0;
    reset();
    listen();
    for (int n=0; n<90; ++n) checkBlock(1537,true);
    assert(!separated);

    // Every real sound event, including the movement alternation, then a
    // second pass with irregular packet sizes and changing camera heading.
    traveler.opt.effects = 10;
    traveler.opt.music = 0;
    reset();
    traveler.sound = FOOT;
    listen();
    assert(stream.stereo.voices[MUSIC_VOICES].pan<0);
    checkBlock(256,false);
    assert(separated);
    listen();
    assert(stream.stereo.pan==0);
    checkBlock(1537,false);
    traveler.opt.music = 10;
    traveler.p.area = FIELD;
    traveler.p.x = 4;
    traveler.p.z = 1;
    traveler.view.orbit = 0;
    traveler.p.yaw = 0;
    traveler.sound = 0;
    listen();
    assert(stream.scene.fire>.1f && stream.stereo.aim[DFHearth]>.48f);
    traveler.p.yaw = PI;
    listen();
    assert(stream.stereo.aim[DFHearth]<-.48f);
    for (int turn=0; turn<6; ++turn) {
        for (int id=UI; id<=BAND_NOTE; ++id) {
            traveler.p.yaw += .034f;
            traveler.poseTime++;
            traveler.sound = id;
            listen();
            checkBlock(turn%2 ? 1537 : 256,false);
        }
    }
    assert(separated>10000 && furthest>100);
    // Fast repeated triggers during camera rotation also exercise a
    // stolen voice's decaying contribution to the stereo difference.
    for (int i=0; i<180; ++i) {
        traveler.sound = i%3==0 ? FOOT : BELL;
        listen();
        checkBlock(63,false);
    }
    assert(stream.stolen[1]>0);
    traveler.sound = 0;
    traveler.p.x = 96;
    listen();
    for (int n=0; n<64; ++n) checkBlock(1024,false);
    traveler.opt.volume = 0;
    listen();
    for (int n=0; n<10; ++n) checkBlock(1024,false);
    checkBlock(1537,true);
    assert(!memcmp(&stream.level,&original.level,sizeof stream.level));
    printf("PASS stereo, %llu stereo frames, %llu with separation, maximum difference %d, %u released tails, exact mono and all callback splits\n",
           compared,separated,furthest,stream.stolen[1]);

    reopen();
    reset();
    traveler.opt.volume = 10;
    traveler.p.x = 3;
    traveler.sound = FOOT;
    int16_t packet[512];
    clock_t start = clock();
    for (int i=0;i<15000;++i) {
        if (i%37==0) mixGame(&stream,&traveler);
        dfStereoFrames(&stream,packet,256);
    }
    double elapsed = (double)(clock()-start)/CLOCKS_PER_SEC;
    printf("PASS stereo mix, 15000 callbacks of 256 frames in %.5f CPU seconds, %.2f us per packet, %zu bytes of state\n",
           elapsed,elapsed*1.e6/15000,sizeof stream);
    return 0;
}
