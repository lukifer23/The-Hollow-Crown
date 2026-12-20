#include "room.h"
#include "conversations.h"

typedef struct {
    unsigned bit;
    int id;
    const char *title;
    int count;
    const char *pages[6];
} Tale;

#include "bedtime.inc"

static bool onShelf(const Save *p, int id) {
    return knownDesign(p, id) && !needsSupplies(p, id);
}

bool validBedtime(const Save *p) {
    if (!p->room.read)
        return true;
    unsigned bits = p->room.read;
    for (int j = 0; j < COUNT(tales); j++)
        if ((bits & tales[j].bit) && onShelf(p, tales[j].id))
            bits &= ~tales[j].bit;
    return !bits;
}

static const Tale *findTale(const Save *p, int row, int *count) {
    const Tale *t = NULL;
    int n = 0;
    for (int k = 0; k < COUNT(tales); k++) {
        if (!onShelf(p, tales[k].id))
            continue;
        if (n == row)
            t = tales + k;
        n++;
    }
    *count = n;
    return t;
}

StoryLeaf bedtimePage(const Game *g) {
    const Reader *b = &g->reader;
    const Save *p = &g->p;
    int count;
    const Tale *t = findTale(p, b->story, &count);
    if (!t)
        return (StoryLeaf){0};
    int n = t->count - ((t->bit == SIX_CHAIRS) && !orrinEnding(p));
    if (b->leaf < 0 || b->leaf >= n)
        return (StoryLeaf){0};
    return (StoryLeaf){t->title, t->pages[b->leaf],           t->id, t->bit, n,
                       count,    (t->bit & p->room.read) != 0};
}

void sitDown(Game *g) {
    if (g->p.area != HOME || !placedAt(&g->p, READING_CHAIR) || g->y > 0 || g->attack || g->dodge)
        return;
    g->page = READING;
    g->reader = (Reader){0};
    g->notice = 0;
    g->sound = RUSTLE;
}

void readingInput(Game *g, unsigned hit) {
    Reader *b = &g->reader;
    StoryLeaf t = bedtimePage(g);
    if (!t.count || (hit & (B | START))) {
        g->page = PLAY;
        g->sound = RUSTLE;
        return;
    }
    if (b->turn)
        b->turn--;
    int select = !!(hit & (R | DOWN)) - !!(hit & (L | UP));
    int d = !!(hit & (RIGHT | A)) - !!(hit & LEFT);
    if (select && t.count > 1) {
        b->story = (b->story + select + t.count) % t.count;
        b->leaf = 0;
    } else if (d) {
        if (b->leaf + d < 0 || b->leaf + d >= t.pages) {
            if (hit & A)
                g->page = PLAY;
            return;
        }
        b->leaf += d;
    } else
        return;
    b->turn = 24;
    g->sound = RUSTLE;
    if (!select && b->leaf == t.pages - 1 && !t.read) {
        g->p.room.read |= t.bit;
        g->save = 1;
    }
}
