// Export actual world-space footprints for offline painting. Never run on the device.
#include "game.h"
int main(int argc, char **argv) {
    world();
    int area = argc < 2 ? FIELD : -1;
    if (argc >= 2) {
#define MATCH(place, image, width, flags)                                                          \
    if (!strcmp(argv[1], #image))                                                                  \
        area = place;
        LANDSCAPES(MATCH)
#undef MATCH
    }
    if (area < 0)
        return 2;
    const Grove *w = grove(area);
    for (int i = 0; i < w->count; i++) {
        Tree t = w->trees[i];
        printf("T %.3f %.3f %.3f %d\n", t.x, t.z, t.size, t.kind);
    }
    for (int i = 0; i < ntrails; ++i) {
        const Trail *p = trails + i;
        if (p->area != area)
            continue;
        printf("P %.3f", p->radius);
        for (int j = 0; j < p->n; ++j)
            printf(" %.3f %.3f", p->points[j].x, p->points[j].z);
        puts("");
    }
    if (area == BLACKROOT)
        for (int i = 0; i < nelders; ++i) {
            const GreatTree *t = elders+i;
            printf("E %.3f %.3f %.3f\n", t->at.x, t->at.z, t->radius);
        }
    if (area == BELLBOUGH)
        for (int i = 0; i < nredwoods; i++) {
            const GreatTree *t = redwoods + i;
            printf("E %.3f %.3f %.3f\n", t->at.x, t->at.z, t->radius);
        }
    if (area != FIELD)
        return ferror(stdout) ? 1 : 0;
    for (int i = 0; i < nlanes; ++i) {
        const Track *t=lanes+i;
        printf("L %.3f", t->radius);
        for (int j=0;j<t->count;j++)
            printf(" %.3f %.3f", t->path[j].x, t->path[j].z);
        puts("");
    }
    for (int i = 0; i < nhouses; i++) {
        House h = houses[i];
        printf("H %.3f %.3f %.3f %.3f %.3f\n", h.x, h.z, h.w, h.d, h.h);
    }
    for (int i = -72; i <= 130; i++)
        printf("R %.3f %.3f\n", road(i * .5f), i * .5f);
    return ferror(stdout) ? 1 : 0;
}
