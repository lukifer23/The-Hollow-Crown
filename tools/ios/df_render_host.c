// macOS host runner for visual parity and backend tests. It links the same
// canonical simulation and renderer as the iOS app and draws through the
// Metal GL-subset shim, without SDL or Xcode.
#include "platform.h"
#include "render.h"
#include "art.h"
#include "DFMetalGL.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

void crownPicked(Game *g, int site) { (void)g; (void)site; }

int main(int argc, char **argv) {
    const char *scenario = argc > 1 ? argv[1] : "title";
    const char *outdir = argc > 2 ? argv[2] : "build/ios-captures";
    const char *resdir = argc > 3 ? argv[3] : "ios/Generated/DawnforgeData";
    int frames = argc > 4 ? atoi(argv[4]) : 16;
    char data[] = "/tmp/crown-host-XXXXXX";
    if (!mkdtemp(data) || chdir(data) || !storage(".")) {
        fprintf(stderr, "Cannot create or lock host data directory\n");
        return 2;
    }
    if (!artLoad(resdir)) {
        fprintf(stderr, "Art load failed: %s\n", artLoadError());
        return 2;
    }
    if (!dfGLInit()) {
        fprintf(stderr, "Metal init failed: %s\n", dfGLLastError());
        return 2;
    }
    world();
    Game g;
    init(&g);
    if (!renderer(&g)) {
        fprintf(stderr, "Renderer init failed\n");
        return 2;
    }
    if (!strcmp(scenario, "world") || !strcmp(scenario, "village")) {
        // Same default traveler init() prepares, placed in play at the bell.
        g.page = PLAY;
        if (!strcmp(scenario, "village")) {
            g.p.z = -12;
            g.p.yaw = 0;
        }
    }
    for (int i = 0; i < frames; i++) {
        if (!frame(&g)) {
            fprintf(stderr, "Frame %d failed in %s\n", i, places[g.p.area].name);
            return 3;
        }
        if (i == 0 || i == 2 || i == 8 || i == frames - 1) {
            char path[512];
            snprintf(path, sizeof path, "%s/%s-%03d.bmp", outdir, scenario, i);
            capture(path);
        }
        if (i + 1 < frames) {
            Cmd c = {0};
            step(&g, c);
            if (g.save) {
                g.save = 0;
                finishSave(&g);
            }
        }
    }
    shutdownGL();
    artUnload();
    dfGLShutdown();
    fprintf(stderr, "Rendered %d %s frames into %s\n", frames, scenario, outdir);
    return 0;
}
