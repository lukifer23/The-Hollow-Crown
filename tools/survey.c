// Export actual world-space footprints for offline painting. Never run on the device.
#include "game.h"
int main(void) {
    world();
    for (int i = 0; i < ntree; i++) {
        Tree t = trees[i];
        printf("T %.3f %.3f %.3f %d\n", t.x, t.z, t.size, t.kind);
    }
    for (int i = 0; i < nhouses; i++) {
        House h = houses[i];
        printf("H %.3f %.3f %.3f %.3f %.3f\n", h.x, h.z, h.w, h.d, h.h);
    }
    for (int i = -72; i <= 130; i++)
        printf("R %.3f %.3f\n", road(i * .5f), i * .5f);
    return ferror(stdout) ? 1 : 0;
}
