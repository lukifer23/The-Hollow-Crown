// Replay actual pilot commands in a disposable save directory. Use the app's
// renderer for every named picture and for changed touch panels in the audit.
#include "platform.h"
#include "render.h"
#include "DFGameHost.h"
#include "DFMetalGL.h"
#include "DFNavigation.h"
#include "DFInput.h"
#include "DFTouchInput.h"
#include <limits.h>
#include <time.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    char name[128];
    int index, area, page;
    float x, z;
} Marker;

static int width, height, reviewed, snapped, quality = -1;
static const char *directory, *selection;
static FILE *report;
static bool shots, audit, checkedPlaces;
static size_t peakMetal;
static int repetitions;
static double elapsedMilliseconds(void) {
    struct timespec stamp;
    clock_gettime(CLOCK_MONOTONIC,&stamp);
    return stamp.tv_sec*1000. + stamp.tv_nsec*.000001;
}
static unsigned char *pixels;

bool writeFrame(const char *directory, const char *name, unsigned char *pixels, int width, int height);

// Validate the transformed center used by UIKit. Taps use the menu queue and
// sustained actions use the same latched input as the device. Probing an
// action ends before step(), so no purchase, save or story branch is fired.
static bool checkAction(Game *view, const TouchRegion *r, double x, double y) {
    if (r->target == TOUCH_PRESS) {
        unsigned key = dfHostPress(x,y);
        dfTouchSetHeld(key);
        Cmd first = dfInputBuild(view,1);
        Cmd held = dfInputBuild(view,1);
        dfTouchSetHeld(0);
        Cmd up = dfInputBuild(view,1);
        return key == (unsigned)r->button && first.hit == key && first.held == key &&
               !held.hit && held.held == key && !up.held && !up.hit;
    }
    if (!dfHostTap(x,y)) return false;
    Cmd tap = dfInputBuild(view,1);
    dfNavApply(view,&tap);
    return tap.hit == (unsigned)r->button && tap.held == tap.hit;
}

static bool captureMarker(const char *name);

// Exercise an actual crowded map at the first opportunity in each run.
// Render its picker, scroll, then choose a name in the displayed viewport.
// The original card and command stream stay in charge of progression.
static bool checkPlaces(const Game *g) {
    if (checkedPlaces || g->page != MAP || g->desk.mode) return true;
    for (int k=0; k<appleDisplay.count; ++k) {
        TouchRegion r = appleDisplay.regions[k];
        if (r.target != TOUCH_MARK) continue;
        DFMenuItem item;
        if (!dfHostMenuItem(k,&item)) return false;
        if (!dfHostTap(item.x+item.w*.5,item.y+item.h*.5)) return false;
        int n = appleDisplay.nearby.count;
        if (n <= NEARBY_ROWS) {
            dfHostCancel();
            continue;
        }
        Game picked = *g;
        Cmd cmd = {0};
        dfHostScroll(0,1);
        dfNavApply(&picked,&cmd);
        if (cmd.hit || appleDisplay.nearby.first != 1 || !dfGLBeginFrame(width,height,NULL) ||
            !frame(&picked)) return false;
        dfGLDrain();
        if (*dfGLLastError() || !dfHostLayout().scrollable) return false;
        if (captureMarker("nearbyPlaces")) {
            if (!writeFrame(directory,"nearbyPlaces",pixels,width,height)) return false;
            snapped++;
        }
        int index = NEARBY_ROWS;
        int row = appleDisplay.nearby.points[index].value;
        if (!dfHostMenuItem(index,&item) ||
            appleDisplay.regions[index].target != TOUCH_CHOICE ||
            !dfHostTap(item.x+item.w*.5,item.y+item.h*.5)) return false;
        dfNavApply(&picked,&cmd);
        if (picked.row != row || picked.page != MAP || cmd.hit || appleDisplay.nearby.count) return false;
        printf("PASS crowded map, %d nearby places, scrolled to row %d\n",n,row);
        checkedPlaces = true;
        return true;
    }
    return true;
}

static bool show(Game *g, int tick, const char *name, bool save) {
    static Game view;
    view = *g;
    if (quality >= 0) view.opt.res = quality;
    fprintf(report,"F\t%d\t%d\t%d\t%d\t%d\t%s\n",tick,g->page,g->p.area,g->row,dfNavContext(g),name);
    // Warm the scene and all cache rows before measuring a fixed, named
    // view. Report CPU submission, full wall and Metal timestamps separately.
    int passes = save ? 10 + repetitions : 1;
    for (int i=1; i<=passes; i++) @autoreleasepool {
        appleDisplay.trace = i == passes ? report : NULL;
        double begin = i>10 ? elapsedMilliseconds() : 0;
        if (!dfGLBeginFrame(width,height,NULL) || !frame(&view)) return false;
        double encoded = i>10 ? elapsedMilliseconds() : 0;
        dfGLDrain();
        if (i > 10) {
            double end = elapsedMilliseconds();
            DFMetalMetrics sample = dfMetalMetrics();
            fprintf(report,"P\t%d\t%.4f\t%.4f\t%.4f\t%u\n",
                    i-10,encoded-begin,end-begin,sample.gpuMs,sample.allocatedKiB);
        }
        size_t metal = dfMetalMetrics().allocatedKiB;
        if (metal > peakMetal) peakMetal = metal;
        if (*dfGLLastError()) {
            fprintf(stderr, "Failed %s tick %d page %d. Metal allocated %zu KiB\n",
                    name,tick,g->page,metal);
            return false;
        }
    }
    appleDisplay.trace = NULL;
    int tested = 0, holds = 0;
    for (int k=0; k<appleDisplay.count; k++) {
        TouchRegion *r = &appleDisplay.regions[k];
        fprintf(report,"H\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%s\n",r->x,r->y,r->w,r->h,
                r->target,r->value,r->button,r->name);
        DFMenuItem item;
        if (!dfHostMenuItem(k,&item)) return false;
        double x = item.x+item.w*.5, y = item.y+item.h*.5;
        int pick = dfHostHit(x,y)-1;
        if (pick != k) {
            fprintf(report,"O\t%d\t%d\n",k,pick);
        } else if (r->target == TOUCH_ACTION || r->target == TOUCH_PRESS) {
            if (!checkAction(&view,r,x,y)) {
                fprintf(stderr,"Bad touch at %s tick %d page %d target %d %s\n",name,tick,g->page,k,r->name);
                return false;
            }
            tested++;
            holds += r->target == TOUCH_PRESS;
        }
    }
    DFMetalMetrics m = dfMetalMetrics();
    fprintf(report,"M\t%d\t%d\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%u\t%d\t%d\t%d\n",
            appleDisplay.sceneWidth,appleDisplay.sceneHeight,
            m.triangles,m.draws,m.uploadBytes,m.residentDraws,m.passes,
            m.shadowSize,m.shadowTriangles,m.shadowDraws,tested,holds,appleDisplay.count);
    if (save) {
        if (!writeFrame(directory,name,pixels,width,height)) return false;
        snapped++;
    }
    if (!checkPlaces(g)) {
        fprintf(stderr,"Map choice failed at tick %d, marker %s\n",tick,name);
        return false;
    }
    reviewed++;
    return true;
}

static bool captureMarker(const char *name) {
    if (!shots || !selection || !*selection) return shots;
    for (const char *p = selection; *p;) {
        size_t len = strcspn(p,",");
        if (len == strlen(name) && !strncmp(name,p,len)) return true;
        p += len;
        if (*p) p++;
    }
    return false;
}

static int nextMarker(FILE *index, Marker *mark) {
    int n = fscanf(index,"%127[a-zA-Z0-9_] %d %f %f %d %d ",
                   mark->name,&mark->index,&mark->x,&mark->z,&mark->area,&mark->page);
    if (n == EOF && feof(index)) return 0;
    if (n != 6 || mark->index < 0) return -1;
    return 1;
}

static int replay(const char *route, FILE *commands, FILE *index) {
    Marker mark;
    int pending = nextMarker(index,&mark);
    int tick = 0, milestones = 0, lastDraw = -1;
    unsigned held = 0, continuing = 0;
    bool moving = false, looking = false;
    Game *g = (Game *)dfHostGame();
    if (audit && !show(g,tick,"start",false)) return 3;
    for (;;) @autoreleasepool {
        int ch = fgetc(commands);
        if (ch == EOF) break;
        ungetc(ch,commands);
        Cmd c;
        if (!readCommand(commands,&c)) {
            fprintf(stderr,"Invalid command at %d\n",tick);
            return 3;
        }
        int previous = dfNavContext(g);
        bool move = c.x || c.z, look = c.turn || c.tilt;
        bool activity = g->page != PLAY || g->cart.active || g->line.active || g->p.area == KITE_SEA;
        unsigned sustained = c.held & held;
        if (audit && activity && (c.hit || (c.held & ~held) || (sustained & ~continuing) ||
                                  (move && !moving) || (look && !looking))) {
            if (tick != lastDraw && !show(g,tick,"action",false)) return 3;
            lastDraw = tick;
            DFTouchLayout layout = dfHostLayout();
            fprintf(report,"I\t%u\t%u\t%d\t%d\t%d\t%u\t%d\n",c.hit,c.held,move,look,
                    layout.analog,sustained & ~continuing,layout.rotatable);
        }
        continuing = sustained;
        moving = move;
        looking = look;
        held = c.held;
        step(g,c);
        if (g->save) finishSave(g);
        tick++;
        bool changed = previous != dfNavContext(g);
        if (changed) appleDisplay.list.valid = false;
        while (pending == 1 && 2*(mark.index+1) == tick) {
            if (g->page != mark.page || g->p.area != mark.area ||
                fabsf(g->p.x-mark.x) > .001f || fabsf(g->p.z-mark.z) > .001f) {
                fprintf(stderr,"Diverged at %s, tick %d. Expected page %d in %d at %.3f %.3f, got %d in %d at %.3f %.3f\n",
                        mark.name,tick,mark.page,mark.area,mark.x,mark.z,g->page,g->p.area,g->p.x,g->p.z);
                return 4;
            }
            if (!show(g,tick,mark.name,captureMarker(mark.name))) return 3;
            milestones++;
            lastDraw = tick;
            pending = nextMarker(index,&mark);
        }
        if (audit && changed && lastDraw != tick) {
            if (!show(g,tick,"transition",false)) return 3;
            lastDraw = tick;
        }
    }
    const char *check = !strcmp(route,"adventure") ? "story" : !strcmp(route,"visor") ? "inscribe" : route;
    if (!tick || tick%2 || pending || ferror(commands) || ferror(index) || !verifyRun(g,check)) {
        fprintf(stderr,"Incomplete or invalid replay %s at tick %d, pending %d, page %d, area %d\n",
                route,tick,pending,g->page,g->p.area);
        return 5;
    }
    printf("PASS %s, %d ticks, %d verified markers, %d screens, %d captures, peak %zu KiB Metal\n",
           route,tick,milestones,reviewed,snapped,peakMetal);
    return 0;
}

// Start each pilot at the title with its own locked card. Keep a single
// renderer live to exercise cache eviction over the complete campaign.
static int journey(char **args) {
    FILE *commands = fopen(args[1],"r"), *index = fopen(args[2],"r");
    directory = args[4];
    report = fopen(args[5],"w");
    if (!commands || !index || !report) {
        perror(args[0]);
        return 2;
    }
    checkedPlaces = false;
    reviewed = snapped = 0;
    peakMetal = 0;
    dfNavCancel();
    if (!dfHostReady()) {
        if (!dfHostStart(args[3],"ios/Generated/DawnforgeData")) {
            fprintf(stderr,"Cannot start review. %s\n",dfHostError());
            return 2;
        }
        dfHostSetSurfaceSize(width,height,width,height,1,0,0,0,0);
    } else {
        if (!storage(args[3])) {
            fprintf(stderr,"Cannot open new pilot card %s\n",args[3]);
            return 2;
        }
        init((Game *)dfHostGame());
    }
    int rc = replay(args[0],commands,index);
    if (rc) fprintf(stderr,"Renderer diagnostics %s\n",dfGLLastError());
    appleDisplay.trace = NULL;
    fclose(commands);
    fclose(index);
    if (fclose(report)) return 6;
    fflush(stdout);
    return rc;
}

int main(int argc, char **argv) {
    @autoreleasepool {
        if (argc < 11 || (argc-5)%6) return 2;
        width = atoi(argv[1]); height = atoi(argv[2]);
        quality = atoi(argv[3]);
        shots = strchr(argv[4],'s') != NULL;
        audit = strchr(argv[4],'a') != NULL;
        selection = getenv("REVIEW_MARKS");
        const char *count = getenv("REVIEW_BENCH");
        repetitions = count ? atoi(count) : 0;
        if (count && (!shots || repetitions < 1 || repetitions > 2000)) return 2;
        if (width<480 || width>4096 || height<270 || height>3072 ||
            quality < -1 || quality>3 || (!shots && !audit)) return 2;
        if (shots && !(pixels = malloc((size_t)width*height*4))) return 2;
        int rc = 0;
        for (int i=5; i<argc && !rc; i+=6) @autoreleasepool {
            rc = journey(argv+i);
        }
        dfHostStop();
        free(pixels);
        return rc;
    }
}
