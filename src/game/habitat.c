#include "game.h"

typedef struct {
    unsigned short first, count;
} Census;

#include "habitats.inc"

static Animal freshAnimal(int index) {
    const Habitat *h = habitat + index;
    int k = h->key;
    return (Animal){.den = index,
                    .at = h->den,
                    .aim = h->den,
                    .face = remainderf(2.49f * k + .54f, 2 * PI),
                    .seed = 0x991u * (k + 5),
                    .pause = 42 + 11 * (k % 6),
                    .lift = h->kind == SKIMMER      ? 1.26f
                            : h->kind == LOCKET_OWL ? 1.76f
                                                    : 0};
}

static int habitatCell(const Save *p) {
    if (p->area != FIELD)
        return -1;
    return pageIndex(blockX(p->x), blockZ(p->z));
}

int closestDen(const Save *p, int kind) {
    if (!outside(p->area) || (unsigned)kind >= KINDS)
        return -1;
    int cell = habitatCell(p);
    Census span = cell < 0 ? remote[p->area] : shortlist[leads[cell][kind]];
    float best = 1e8f;
    int id = -1;
    for (int n = 0; n < span.count; n++) {
        int index = denIndex[span.first + n];
        const Habitat *h = habitat + index;
        if (h->kind != kind)
            continue;
        float d = dist(p->x - h->den.x, p->z - h->den.z);
        if (d < best) {
            best = d;
            id = index;
        }
    }
    return id;
}

// Overlap is wider than both perception and rendering. An animal can
// move into another slot at a boundary, but never reset in front of us.
void surveyDens(Game *g) {
    Wildlife *w = &g->wild;
    const Save *p = &g->p;
    if (!outside(p->area))
        return;
    int cell = habitatCell(p);
    if (w->cell == cell)
        return;
    Census span = cell < 0 ? remote[p->area] : pasture[cell];
    int subject = -1;
    Animal band[FLOCK_SIZE];
    for (int n = 0; n < span.count; n++) {
        int id = denIndex[span.first + n];
        int old = 0;
        while (old < w->count && w->animal[old].den != id)
            old++;
        band[n] = old == w->count ? freshAnimal(id) : w->animal[old];
        if (old == w->subject && old < w->count)
            subject = n;
    }
    if (subject < 0)
        w->progress = 0;
    w->subject = subject;
    w->count = span.count;
    w->cell = cell;
    memcpy(w->animal, band, w->count * sizeof(*band));
}

void placeWildlife(Game *g) {
    // A waybell can change the view before the next study tick.
    // Keep the shy timers. Only the focus belongs to the old place.
    g->neighbors.looking = 0;
    g->neighbors.glass = false;
    g->neighbors.act = 0;
    g->wild = (Wildlife){.area = g->p.area, .subject = -1, .cell = -2};
    surveyDens(g);
}

FlowerBed localFlowers(const Save *p) {
    if (!outside(p->area))
        return (FlowerBed){0};
    int cell = habitatCell(p);
    Census c = cell < 0 ? gardens[p->area] : borders[cell];
    return (FlowerBed){sprays + c.first, c.count};
}
