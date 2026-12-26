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
    if (spot >= 0)
        followSpot(g, spot);
    else if (k == SIDE_FRAMES)
        pinDirection(g, WILD_PIN - framesNext(&g->p));
    else
        followArea(g, sideArea(&g->p, k));
    g->page = PLAY;
    note(g, "The needle knows the way");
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

// The chapter that would be at the top of the board
int nextStory(const Save *p) {
    StoryPages up = pendingStories(p);
    for (int id = QUEST_COUNT - 1; id >= Q_LIGHT; --id)
        if (id != Q_TRACKS && id != Q_POST && id != Q_WARM && id != Q_KINDS && id != Q_WINDS && id != Q_PEAK && hasPage(up, id))
            return id;
    if (hasPage(up, Q_PEAK))
        return Q_PEAK;
    if (hasPage(up, Q_WINDS))
        return Q_WINDS;
    if (hasPage(up, Q_KINDS))
        return Q_KINDS;
    if (hasPage(up, Q_WARM))
        return Q_WARM;
    if (hasPage(up, Q_POST))
        return Q_POST;
    if (hasPage(up, Q_TRACKS))
        return Q_TRACKS;
    for (int id = Q_VANISHED; id < Q_LIGHT; ++id)
        if (hasPage(up, id))
            return id;
    return -1;
}

void showLeads(Game *g) {
    QuestList *list = &g->index;
    list->prior = list->count ? list->ids[list->cursor] : g->p.tracked;
    list->leads = true;
    list->count = list->cursor = 0;
    // The next chapter goes at the top, where nobody can miss it. Then the
    // side adventures, and then everything that has been up since the start.
    int order[QUEST_COUNT + SIDE_NOTICES], n = 0;
    for (int id = QUEST_COUNT - 1; id >= Q_LIGHT; --id)
        if (id != Q_TRACKS && id != Q_POST && id != Q_WARM && id != Q_KINDS && id != Q_WINDS && id != Q_PEAK && hasPage(list->missing, id))
            order[n++] = id;
    if (hasPage(list->missing, Q_PEAK))
        order[n++] = Q_PEAK;
    if (hasPage(list->missing, Q_WINDS))
        order[n++] = Q_WINDS;
    if (hasPage(list->missing, Q_KINDS))
        order[n++] = Q_KINDS;
    if (hasPage(list->missing, Q_WARM))
        order[n++] = Q_WARM;
    if (hasPage(list->missing, Q_POST)) // It's waited three hundred years
        order[n++] = Q_POST;
    if (hasPage(list->missing, Q_TRACKS)) // Dot's lamps can wait for the long story
        order[n++] = Q_TRACKS;
    for (int k = 0; k < SIDE_NOTICES; ++k)
        if (sideOpen(&g->p, k))
            order[n++] = QUEST_COUNT + k;
    for (int id = Q_VANISHED; id < Q_LIGHT; ++id)
        if (hasPage(list->missing, id))
            order[n++] = id;
    for (int i = 0; i < n; ++i) {
        int id = order[i];
        if (id == list->prior)
            list->cursor = list->count;
        list->ids[list->count++] = id;
    }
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
