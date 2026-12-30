#pragma once
#include "tells.h"
static void callView(const Game *t, int n, const char *what) {
    if (!getenv("OUT"))
        return;
    static Game copy;
    copy = *t;
    updateCamera(&copy, true);
    __real_frame(&copy);
    char name[50];
    snprintf(name, sizeof name, "foe%03d-%s", n, what);
    picture(name);
}
static void allCalls(int res, int mode) {
    bool seen[SPECIES] = {0};
    checkedView(mode >= 0 && mode < 3);
    for (int n = 0; n < ENCOUNTERS; ++n) {
        const Encounter *spot = encounters + n;
        bool draw = !seen[spot->kind] || (n >= BOLT && n <= ROOK);
        seen[spot->kind] = true;
        FirstBlow b;
        if (!firstBlow(n, mode, res, &b, draw ? callView : NULL)) {
            fprintf(stderr, "Failed at %d %s, mode %d, waited %d, wind %d, shots %d\n",
                    n, spot->name, mode, b.wait, b.wind, b.shots);
            exit(1);
        }
        printf("Foe %d %d wait %d ticks %d sound %d release %d direct %d loss %d first %d "
               "shots %d guarded %d cost %d ribbons %d held %d %s\n", n, spot->kind, b.wait, b.wind, b.sound, b.release,
               b.direct, b.loss, b.first, b.shots, b.guard, b.stamina, b.ribbons, b.held, spot->name);
    }
    exit(0);
}
