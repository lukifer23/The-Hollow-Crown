#include "DFGameHost.h"
#include "platform.h"
#include "render.h"
#include "art.h"
#include "sceneclock.h"
#include "DFMetalGL.h"
#include <stdio.h>
#include <string.h>
#include <mach/mach_time.h>
#include <stdbool.h>

static Game g;
static bool ready;
static bool paused;
static double prev;
static double acc;
static char errorText[512];
static DFCmd queue[32];
static int qHead, qTail;

static double hostNow(void) {
    static mach_timebase_info_data_t tb;
    if (!tb.denom)
        mach_timebase_info(&tb);
    return (double)mach_absolute_time() * (double)tb.numer / (double)tb.denom * 1e-9;
}

// The host test runner's observation hook is not used by the app.
void crownPicked(Game *g, int site) { (void)g; (void)site; }

const char *dfHostError(void) { return errorText; }
int dfHostReady(void) { return ready ? 1 : 0; }
const void *dfHostGame(void) { return &g; }

int dfHostStart(const char *dataDir, const char *resourcesDir) {
    if (ready)
        return 1;
    errorText[0] = 0;
    if (!dataDir || !*dataDir || !resourcesDir || !*resourcesDir) {
        snprintf(errorText, sizeof errorText, "missing data or resource directory");
        return 0;
    }
    if (!storage(dataDir)) {
        snprintf(errorText, sizeof errorText, "cannot lock save directory: %s", dataDir);
        return 0;
    }
    if (!artLoad(resourcesDir)) {
        snprintf(errorText, sizeof errorText, "art: %s", artLoadError());
        return 0;
    }
    if (!dfGLInit()) {
        snprintf(errorText, sizeof errorText, "metal: %s", dfGLLastError());
        return 0;
    }
    world();
    init(&g);
    if (!renderer(&g)) {
        snprintf(errorText, sizeof errorText, "renderer initialization failed");
        return 0;
    }
    qHead = qTail = 0;
    paused = false;
    acc = 0;
    prev = hostNow();
    ready = true;
    return 1;
}

void dfHostStop(void) {
    if (!ready)
        return;
    shutdownGL();
    dfGLShutdown();
    ready = false;
}

void dfHostPushCmd(DFCmd c) {
    int next = (qTail + 1) % (int)(sizeof queue / sizeof queue[0]);
    if (next == qHead)
        return; // bounded; drop the newest rather than overwrite held state
    queue[qTail] = c;
    qTail = next;
}
void dfHostClearInput(void) {
    qHead = qTail = 0;
}
void dfHostPause(void) {
    paused = true;
    dfHostClearInput();
    acc = 0;
}
void dfHostResume(void) {
    paused = false;
    dfHostClearInput();
    acc = 0;
    prev = hostNow();
}

void dfHostFrame(double dt, void *metalLayer, int drawableWidth, int drawableHeight) {
    if (!ready || paused)
        return;
    (void)prev;
    if (!(dt > 0))
        dt = 1.0 / 60.0;
    if (dt > 0.1)
        dt = 0.1; // never fast-forward after a stall or resume
    int n = ticks(&acc, dt);
    for (int j = 0; j < n; j++) {
        Cmd c = {0};
        if (qHead != qTail) {
            DFCmd q = queue[qHead];
            qHead = (qHead + 1) % (int)(sizeof queue / sizeof queue[0]);
            c = (Cmd){q.x, q.z, q.turn, q.tilt, q.held, q.hit};
        }
        int before = g.page, from = g.p.area;
        step(&g, c);
        if (before != g.page) {
            // A page change consumes the rest of this tick's queued edge so a
            // single tap cannot activate the next screen.
            dfHostClearInput();
        }
        if (g.save)
            finishSave(&g);
        (void)from;
    }
    if (!frame(&g)) {
        snprintf(errorText, sizeof errorText, "frame failed in %s", places[g.p.area].name);
        return;
    }
    if (metalLayer && drawableWidth > 0 && drawableHeight > 0) {
        if (!dfGLPresent(metalLayer, drawableWidth, drawableHeight))
            snprintf(errorText, sizeof errorText, "present: %s", dfGLLastError());
    }
}
