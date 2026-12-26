#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game.h"
#include <assert.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

// Fork a real saved journey at each change of book, board, route or area.
// Read-only browsing may never replace the traveler's chosen destination.
// Only the copy takes the referral. It never writes to a traveler slot.
static Game menu, forked;
static StoryPages suggested, allDone;
static int visits, follows, lists;

static void checkNeedle(int id, int page) {
    Point at;
    assert(forked.page == page && forked.p.tracked == id);
    assert(journalRow(&forked.p, id) >= 0 && valid(&forked.p));
    assert(destination(&forked, &at) && isfinite(at.x) && isfinite(at.z));
}

static void chapters(const Save *p, StoryPages book, StoryPages done) {
    const QuestList *l = &menu.index;
    assert(l->count == journalCount(p) && l->totals[LIST_DONE] == pageCount(done));
    assert(!anyPages(withoutPages(done, book)));
    allDone = joinPages(allDone, done);
    for (int k = 0; k < l->count; k++) {
        int id = l->ids[k];
        assert(journalId(p, k) == id && journalRow(p, id) == k);
        assert(questStep(&menu, id) && questStep(&menu, id)->goal);
        assert(questStory(&menu, id) && hintFor(&menu, id));
        if (!completed(p, id)) {
            forked = menu;
            forked.index.cursor = k;
            browseContents(&forked, (Cmd){.hit = X});
            checkNeedle(id, PLAY);
            ++lists;
        }
    }
    // Empty tabs are skipped, and Here is in walking order.
    forked = menu;
    for (int f = 1; f <= LIST_FILTERS; ++f) {
        int tab = f % LIST_FILTERS;
        if (!l->totals[tab])
            continue;
        browseContents(&forked, (Cmd){.hit = RIGHT});
        const QuestList *q = &forked.index;
        assert(q->filter == tab && q->count == l->totals[tab]);
        for (int k = 0; k < q->count; k++) {
            int id = q->ids[k];
            if (tab == LIST_ASIDE) {
                int side = id - QUEST_COUNT;
                assert((unsigned)side < SIDE_NOTICES && (sideOpen(p, side) || sideDone(p, side)));
            } else {
                assert(hasPage(book, id));
                if (tab != LIST_ALL)
                    assert(completed(p, id) == (tab == LIST_DONE));
                if (tab == LIST_HERE)
                    assert(q->metres[id] >= 0 && (!k || q->metres[q->ids[k - 1]] <= q->metres[id]));
            }
        }
    }
    assert(forked.p.tracked == p->tracked && forked.pin == menu.pin && !forked.save);
}

static void board(const Save *p, StoryPages book, StoryPages up) {
    bool seen[QUEST_COUNT + SIDE_NOTICES] = {0};
    browseContents(&menu, (Cmd){.hit = SPRINT});
    assert(menu.index.leads && menu.index.count == pageCount(up) + sidesOpen(p));
    for (int k = 0; k < menu.index.count; k++) {
        int id = menu.index.ids[k];
        assert((unsigned)id < COUNT(seen) && !seen[id]);
        seen[id] = true;
        if (id >= QUEST_COUNT)
            continue;
        int first = leadFirst(p, id);
        assert(leadText(id) && *leadText(id) && leadAction(p, id) && *leadAction(p, id));
        assert(!completed(p, first) && (first != id || hasPage(availableLeads(p), id)));
        for (int x = 0; x < 2; x++) {
            forked = menu;
            forked.index.cursor = k;
            browseContents(&forked, (Cmd){.hit = x ? X : A});
            checkNeedle(first, x ? PLAY : MAP);
            assert(samePages(bookPages(&forked.p), joinPages(book, onePage(first))));
            follows++;
        }
    }
    for (int j = 0; j < QUEST_COUNT; j++) {
        assert(seen[j] == hasPage(up, j));
        if (j >= Q_POST && laterStory(j)->open(p))
            assert(seen[j] || hasPage(book, j));
    }
    for (int k = 0; k < SIDE_NOTICES; k++)
        assert(seen[QUEST_COUNT + k] == sideOpen(p, k));
    browseContents(&menu, (Cmd){.hit = SHOT});
    assert(!menu.index.leads && menu.p.tracked == p->tracked && !menu.save);
}

static void ideas(const Save *p, StoryPages book, StoryPages up) {
    StoryPages want = {0}, seen = {0};
    for (int id = 0; id < QUEST_COUNT; ++id)
        if (id != p->tracked && (hasPage(up, id) || hasPage(book, id)) && leadFirst(p, id) == id &&
            !completed(p, id))
            addPage(&want, id);
    int size = pageCount(want), fresh = pageCount(withoutPages(want, book)), start = -1;
    openNext(&menu);
    for (int turn = 0; turn <= size; ++turn) {
        const NextUp *u = &menu.next;
        assert(u->count == IDEAS_SHOWN && u->at == 0);
        int offer = -1, tracked = -1;
        for (int i = 0; i < u->count; i++) {
            Idea it = u->list[i];
            if (it.kind == IDEA_STORY) {
                assert(tracked == -1);
                tracked = it.id;
            } else if (it.kind == IDEA_CHAPTER) {
                assert(offer == -1 && (!turn || !i));
                offer = it.id;
                assert(hasPage(want, offer) && *ideaTitle(&menu, it) && *ideaGoal(&menu, it) &&
                       *ideaWords(&menu, it));
                if (!strcmp(ideaGoal(&menu, it), ideaWords(&menu, it))) {
                    fprintf(stderr, "Repeated goal for %s at %d\n", ideaTitle(&menu, it), p->area);
                    abort();
                }
                if (!hasPage(suggested, offer)) {
                    forked = menu;
                    forked.next.at = i;
                    nextInput(&forked, A);
                    checkNeedle(offer, PLAY);
                    assert(forked.next.lights);
                    addPage(&suggested, offer);
                }
            }
        }
        assert(tracked == (completed(p, p->tracked) ? -1 : p->tracked));
        if (!turn)
            start = offer;
        if (turn == size) {
            assert(offer == start && (size || offer == -1));
            break;
        }
        assert(offer >= 0 && !hasPage(seen, offer));
        assert(hasPage(book, offer) == (turn >= fresh));
        addPage(&seen, offer);
        nextInput(&menu, X);
    }
    assert(samePages(seen, want));
    menu.next.turn = UINT_MAX;
    nextInput(&menu, X);
    assert(!menu.next.turn && menu.p.tracked == p->tracked && !menu.save);
    assert(samePages(bookPages(&menu.p), book));
}

void readJournal(Save saved, int n) {
    static StoryPages pages, complete;
    static BoardNews posted;
    static int area = -1, tracked = -1;
    StoryPages book = bookPages(&saved), done = finishedStories(&saved);
    BoardNews now = boardNews(&saved);
    if (n % 127 && samePages(pages, book) && samePages(complete, done) && !newsSince(now, posted) &&
        !newsSince(posted, now) && area == saved.area && tracked == saved.tracked)
        return;
    posted = now;
    area = saved.area;
    tracked = saved.tracked;
    pages = book;
    complete = done;
    visits++;
    resume(&menu, saved);
    assert(valid(&menu.p));
    openContents(&menu);
    chapters(&menu.p, book, done);
    board(&menu.p, book, posted.chapters);
    ideas(&menu.p, book, posted.chapters);
}

void journalReport(const char *route) {
    printf("PASS %s book and board %d visits, %d open pages, %d notice selections, %d different "
           "ideas, %d stories finished\n",
           route, visits, lists, follows, pageCount(suggested), pageCount(allDone));
    if (!strcmp(route, "odyssey"))
        assert(pageCount(allDone) == QUEST_COUNT);
}
