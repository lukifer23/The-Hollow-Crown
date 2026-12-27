#include "game.h"

// The displayed route may be a detour. Read the pin that owns the needle,
// including on the map of a completed story.
const char *mapGoal(const Game *g) {
    const Task *t = goal(g);
    if (t->site == -4) {
        if (flagIndex(g) >= 0)
            return flagName(flagIndex(g));
        if (g->pin > 0 && g->pin <= nlandmarks)
            return landmarks[g->pin - 1].name;
        if (g->pin < 0 && g->pin >= -NMARKS)
            return destinations[-g->pin].name && !seenPlace(&g->p, placeIndex(g))
                       ? destinations[-g->pin].name
                       : waymarks[placeIndex(g)].name;
    }
    return t->goal;
}

const char *mapAction(const Game *g) {
    if (g->pin)
        return "A   Clear pin       B   Journal       START   World";
    return completed(&g->p, g->p.tracked) ? "A   Explore       B   Journal       START   World"
                                          : "A   Follow quest       B   Journal       START   World";
}

static bool matches(const QuestList *list, int filter, int id) {
    bool done = hasPage(list->complete, id);
    switch (filter) {
    case LIST_DONE:
        return done;
    case LIST_OPEN:
        return !done;
    case LIST_HERE:
        return !done && list->metres[id] >= 0;
    case LIST_ASIDE: // Those aren't chapters. See filterList.
        return false;
    default:
        return true;
    }
}

static void filterList(Game *g, int chosen) {
    QuestList *list = &g->index;
    list->count = list->cursor = 0;
    for (int id = 0; id < QUEST_COUNT; ++id) {
        if (!hasPage(list->visible, id) || !matches(list, list->filter, id))
            continue;
        int i = list->count++;
        // Keep the order of the book except when comparing local distances.
        if (list->filter == LIST_HERE)
            while (i > 0 && list->metres[list->ids[i - 1]] > list->metres[id]) {
                list->ids[i] = list->ids[i - 1];
                --i;
            }
        list->ids[i] = id;
    }
    // Side adventures have a page to themselves. The ones still to do go first.
    for (int done = 0; done < 2 && list->filter == LIST_ASIDE; done++)
        for (int k = 0; k < SIDE_NOTICES; k++)
            if (done ? sideDone(&g->p, k) : sideOpen(&g->p, k))
                list->ids[list->count++] = QUEST_COUNT + k;
    for (int k = 0; k < list->count; ++k)
        if (list->ids[k] == chosen)
            list->cursor = k;
}
void followSide(Game *g, int k, bool map) {
    int spot = sideSite(&g->p, k);
    const char *message = "The needle knows the way";
    if (k == SIDE_OSIER)
        spot = lakeErrand(g, spot);
    if (k == SIDE_YEAR && spot == FIRST_LEAF)
        spot += g->turning.hop;
    if (k == SIDE_YEAR && spot == FIRST_BUD && spotPin(g) == BUD_WATER && !g->turning.wet)
        spot = BUD_WATER;
    int spy = k == SIDE_SPY ? nextSpied(&g->p) : -1;
    if (k == SIDE_SPY && spy < 0)
        message = "All spotted here! Try the next town";
    if (k == SIDE_KEEPING && spot >= SET_WALL && spot < SET_WALL + SETS && !(g->p.flags & DEED))
        message = "All 24! Finish the bell story for your cottage";
    if (spy >= 0)
        pinDirection(g, SPY_PIN - spy);
    else if (spot >= 0)
        followSpot(g, spot);
    else if (k == SIDE_FRAMES)
        pinDirection(g, WILD_PIN - framesNext(&g->p));
    else
        followArea(g, sideArea(&g->p, k));
    if (spot >= 0 && spy < 0)
        g->noticeRoute = k + 1;
    g->page = PLAY;
    note(g, message);
    if (map)
        openFarMap(g);
    g->sound = RUSTLE;
}

void openContents(Game *g) {
    QuestList *list = &g->index;
    int id = g->page == TALK ? Q_PETALS : g->page == BOOK ? g->row : g->p.tracked;
    *list = (QuestList){.from = g->page, .focus = g->row, .complete = finishedStories(&g->p)};
    list->visible = bookPages(&g->p);
    for (int story = 0; story < QUEST_COUNT; ++story) {
        if (!hasPage(list->visible, story))
            continue;
        list->metres[story] = questMetres(g, story);
        for (int k = 0; k < LIST_FILTERS; ++k)
            list->totals[k] += matches(list, k, story);
    }
    for (int k = 0; k < SIDE_NOTICES; ++k)
        list->totals[LIST_ASIDE] += sideOpen(&g->p, k) || sideDone(&g->p, k);
    list->missing = pendingStories(&g->p);
    filterList(g, id);
    g->page = CONTENTS;
    g->sound = RUSTLE;
}

// One order for the chapter suggestions, maps and bell board. With a
// traveler, leave room between chapters for the local notices too.
static int boardOrder(StoryPages up, const Save *p, int *order) {
    int n = 0;
    for (int id = Q_POST - 1; id >= Q_LIGHT; --id)
        if (id != Q_TRACKS && hasPage(up, id))
            order[n++] = id;
    for (int id = Q_CASE - 1; id >= Q_POST; --id) // The post has waited three hundred years
        if (hasPage(up, id))
            order[n++] = id;
    if (hasPage(up, Q_TRACKS)) // Dot's lamps can wait for the long story
        order[n++] = Q_TRACKS;
    for (int k = 0; p && k < SIDE_NOTICES; ++k)
        if (sideOpen(p, k))
            order[n++] = QUEST_COUNT + k;
    for (int id = Q_VANISHED; id < Q_LIGHT; ++id)
        if (hasPage(up, id))
            order[n++] = id;
    // No need to put Cobb ahead of an invitation someone is
    // already following. His case can start on the first visit home.
    for (int id = Q_CASE; id < QUEST_COUNT; ++id)
        if (hasPage(up, id))
            order[n++] = id;
    return n;
}

// A fresh lead comes before a page already in the book. Keep copied and
// unfinished pages in the rotation, but a prerequisite isn't a second lead.
int nextStory(const Save *p, unsigned turn) {
    StoryPages book = bookPages(p);
    int order[QUEST_COUNT], count = boardOrder(withoutPages(pendingStories(p), book), NULL, order);
    int n = 0;
    for (int i = 0; i < count; ++i) {
        int id = order[i];
        if (leadFirst(p, id) == id && !completed(p, id))
            order[n++] = id;
    }
    for (int id = 0; id < QUEST_COUNT; ++id)
        if (id != p->tracked && hasPage(book, id) && !completed(p, id) && leadFirst(p, id) == id)
            order[n++] = id;
    return n ? order[turn % n] : -1;
}

void showLeads(Game *g) {
    QuestList *list = &g->index;
    list->prior = list->count ? list->ids[list->cursor] : g->p.tracked;
    list->leads = true;
    list->cursor = 0;
    list->count = boardOrder(list->missing, &g->p, list->ids);
    for (int i = 0; i < list->count; ++i)
        if (list->ids[i] == list->prior)
            list->cursor = i;
    g->sound = RUSTLE;
}

int copyLead(Game *g, int story) {
    int id = leadFirst(&g->p, story);
    if (journalRow(&g->p, id) < 0 && hasPage(availableLeads(&g->p), id)) {
        addPage(&g->p.leads, id);
        g->save = 1;
    }
    return id;
}
static void turnNotices(Game *g, unsigned h) {
    QuestList *list = &g->index;
    if ((h & B) && list->from == PLAY) {
        g->page = PLAY;
    } else if (h & Y) {
        list->work = true;
        g->notice = 0;
        g->sound = RUSTLE;
    } else if (h & (B | SPRINT | SHOT)) {
        list->leads = false;
        filterList(g, list->prior);
        g->sound = RUSTLE;
    } else if (list->count && (h & (UP | DOWN | L | R | LEFT | RIGHT))) {
        int delta = (h & UP) ? -1 : (h & DOWN) ? 1 : (h & (L | LEFT)) ? -4 : 4;
        int n = list->count;
        if (n <= 4 && (delta == 4 || delta == -4))
            delta /= 4;
        list->cursor = (list->cursor + n + delta) % n;
        g->sound = RUSTLE;
    } else if (list->count && (h & (A | X)) && list->ids[list->cursor] >= QUEST_COUNT) {
        followSide(g, list->ids[list->cursor] - QUEST_COUNT, h & A);
    } else if (list->count && (h & (A | X))) {
        int id = copyLead(g, list->ids[list->cursor]);
        g->page = BOOK;
        g->bookTab = QUESTS;
        g->row = id;
        g->hint = g->notice = 0;
        // "Map + follow" replaces even a custom waypoint. A read never does.
        journalInput(g, (Cmd){.hit = X | (h & A)});
        if (h & A)
            showJourney(g);
        g->sound = RUSTLE;
    }
}

void browseContents(Game *g, Cmd c) {
    QuestList *list = &g->index;
    unsigned h = c.hit;
    if (list->work && !(h & (START | SELECT))) {
        // The way out is the same one the leads use.
        if (h & (B | SPRINT | SHOT))
            list->work = false;
        else {
            jobInput(g, h);
            return;
        }
    }
    if (list->leads && !(h & (START | SELECT))) {
        turnNotices(g, h);
        return;
    }
    if (h & (B | SHOT | START | SELECT)) {
        g->page = h & SELECT ? PLAY : list->from;
        g->row = list->focus;
        return;
    }
    if (h & SPRINT) {
        showLeads(g);
        return;
    }
    int id = list->ids[list->cursor];
    if (h & (LEFT | RIGHT | L | R)) {
        int dir = h & (LEFT | L) ? -1 : 1;
        do {
            list->filter = (list->filter + LIST_FILTERS + dir) % LIST_FILTERS;
        } while (!list->totals[list->filter]);
        filterList(g, list->filter == LIST_HERE ? -1 : id);
        g->sound = RUSTLE;
    } else if (h & (UP | DOWN)) {
        list->cursor = (list->cursor + list->count + (h & UP ? -1 : 1)) % list->count;
    } else if (id >= QUEST_COUNT) {
        if (h & (A | X | Y) && !sideDone(&g->p, id - QUEST_COUNT))
            followSide(g, id - QUEST_COUNT, h & A);
    } else if ((h & X) && !completed(&g->p, id)) {
        // Same explicit change of destination as X on the individual page.
        g->page = BOOK;
        g->bookTab = QUESTS;
        g->row = id;
        g->hint = 0;
        journalInput(g, (Cmd){.hit = X});
    } else if (h & (A | Y)) {
        g->page = BOOK;
        g->bookTab = QUESTS;
        g->row = id;
        g->hint = !!(h & Y);
        g->notice = 0;
    }
}
