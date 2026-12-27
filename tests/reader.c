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

// Both routes out of a side notice share the same pin. The world view
// reached with A should land on the place X points to, even out of town.
static int sideVisits, returns;
static bool chosen[SIDE_NOTICES];
static int lastPin[SIDE_NOTICES][AREAS];
static int sideTarget(const Save *p, int side) {
    if (side == SIDE_SPY && nextSpied(p) >= 0)
        return SPY_PIN - nextSpied(p);
    int site = sideSite(p, side);
    if (site >= 0)
        return SITE_PIN - site;
    return side == SIDE_FRAMES ? WILD_PIN - framesNext(p) : AREA_PIN - sideArea(p, side);
}

static void sideTrip(int row, int side) {
    const Save *p = &menu.p;
    int area = sideArea(p, side), pin = sideTarget(p, side);
    assert((unsigned)area < AREAS);
    // Exercise both buttons on each new origin/target combination. Returning
    // to the same town with the same errand needn't fork the whole world again.
    assert(pin < 0 && (unsigned)p->area < AREAS);
    if (lastPin[side][p->area] == pin)
        return;
    lastPin[side][p->area] = pin;
    for (int x = 0; x < 2; ++x) {
        forked = menu;
        forked.index.cursor = row;
        browseContents(&forked, (Cmd){.hit = x ? X : A});
        assert(forked.pin == pin && forked.p.tracked == p->tracked);
        assert(valid(&forked.p));
        if (!x) {
            assert(forked.page == FAR_MAP);
            assert(forked.far.at == farStopOf(area));
            assert(farState(&forked.p, forked.far.at) != PLACE_HIDDEN);
            farMapInput(&forked, B);
        }
        assert(forked.page == PLAY && forked.pin == pin && forked.p.tracked == p->tracked);
        if (x && spotPin(&forked) >= 0 && spyPin(&forked) < 0) {
            Save kept = safeProfile(&forked);
            assert(kept.followArea == area + 1 && kept.followNotice == (unsigned)side + 1 && valid(&kept));
            resume(&forked, kept);
            assert(forked.pin == pin && forked.p.tracked == p->tracked);
            assert(!forked.p.followNotice && !forked.p.followArea && !forked.save);
        }
        Point dest;
        if (!destination(&forked, &dest) || !isfinite(dest.x) || !isfinite(dest.z)) {
            fprintf(stderr, "No needle for %s, %s from %s, site %d pin %d\n",
                    sideNotice(side)->title, places[area].name, places[p->area].name, sideSite(p, side), pin);
            abort();
        }
    }
    ++sideVisits;
    chosen[side] = true;
}

// Take an open story through both maps and back to the precise page.
// Reading a map shouldn't request another write or replace the needle.
static void turnBack(int page, int id) {
    int pin = forked.pin, saved = forked.save;
    journalInput(&forked, (Cmd){.hit = START});
    assert(forked.page == FAR_MAP);
    farMapInput(&forked, B);
    assert(forked.page == MAP && forked.p.tracked == id && forked.pin == pin);
    if (forked.desk.mode == JOURNEY_MAP) {
        journalInput(&forked, (Cmd){.hit = B});
        assert(forked.page == MAP && forked.desk.mode == ATLAS_CLOSED);
    }
    journalInput(&forked, (Cmd){.hit = B});
    if (forked.page != BOOK || forked.row != page || forked.bookTab != QUESTS) {
        fprintf(stderr, "Map from %s at %s reopened %d (tracking %s)\n", questTitle(page),
                places[forked.p.area].name, forked.row, questTitle(id));
        abort();
    }
    assert(forked.p.tracked == id && forked.pin == pin && forked.save == saved);
    ++returns;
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
        } else if (id != p->tracked) {
            // Read each finished page once per landscape. The story the
            // player follows may be quite different from the one being read.
            static StoryPages read[AREAS];
            if (hasPage(read[p->area], id))
                continue;
            addPage(&read[p->area], id);
            forked = menu;
            forked.index.cursor = k;
            browseContents(&forked, (Cmd){.hit = A});
            assert(forked.page == BOOK && forked.row == id);
            journalInput(&forked, (Cmd){.hit = A});
            assert(forked.page == MAP && !forked.save && forked.pin == menu.pin);
            turnBack(id, p->tracked);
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
        bool seen[QUEST_COUNT + SIDE_NOTICES] = {0};
        bool finished = false;
        for (int k = 0; k < q->count; k++) {
            int id = q->ids[k];
            assert((unsigned)id < COUNT(seen) && !seen[id]);
            seen[id] = true;
            if (tab == LIST_ASIDE) {
                int side = id - QUEST_COUNT;
                assert((unsigned)side < SIDE_NOTICES && (sideOpen(p, side) || sideDone(p, side)));
                // Completed notices come last, even when numbers cross 127.
                if (sideDone(p, side))
                    finished = true;
                else
                    assert(!finished);
            } else {
                assert(hasPage(book, id));
                if (tab != LIST_ALL)
                    assert(completed(p, id) == (tab == LIST_DONE));
                if (tab == LIST_HERE)
                    assert(q->metres[id] >= 0 && (!k || q->metres[q->ids[k - 1]] <= q->metres[id]));
            }
        }
        if (tab == LIST_ASIDE)
            for (int k = 0; k < SIDE_NOTICES; ++k)
                assert(seen[QUEST_COUNT + k] == (sideOpen(p, k) || sideDone(p, k)));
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
        if (id >= QUEST_COUNT) {
            sideTrip(k, id - QUEST_COUNT);
            continue;
        }
        int first = leadFirst(p, id);
        assert(leadText(id) && *leadText(id) && leadAction(p, id) && *leadAction(p, id));
        assert(!completed(p, first) && (first != id || hasPage(availableLeads(p), id)));
        for (int x = 0; x < 2; x++) {
            forked = menu;
            forked.index.cursor = k;
            browseContents(&forked, (Cmd){.hit = x ? X : A});
            checkNeedle(first, x ? PLAY : MAP);
            if (!x)
                turnBack(first, first);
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

// The notice can stay up when its target moves. On those saves try
// just the new destinations, without repeating the entire book survey.
static void followChanges(const Save *p, const BoardNews *now) {
    for (int side = 0; side < SIDE_NOTICES; ++side) {
        if (!(now->sides[side / 32] & (1u << (side % 32))) ||
            lastPin[side][p->area] == sideTarget(p, side))
            continue;
        resume(&menu, *p);
        openContents(&menu);
        browseContents(&menu, (Cmd){.hit = SPRINT});
        assert(menu.index.leads);
        for (int k = 0; k < menu.index.count; ++k) {
            int id = menu.index.ids[k];
            if (id >= QUEST_COUNT) {
                assert(id < QUEST_COUNT + SIDE_NOTICES);
                sideTrip(k, id - QUEST_COUNT);
            }
        }
        assert(lastPin[side][p->area] == sideTarget(p, side));
        return;
    }
}

void readJournal(Save saved, int n) {
    static StoryPages pages, complete;
    static BoardNews posted;
    static int area = -1, tracked = -1;
    StoryPages book = bookPages(&saved), done = finishedStories(&saved);
    BoardNews now = boardNews(&saved);
    if (n % 127 && samePages(pages, book) && samePages(complete, done) && !newsSince(now, posted) &&
        !newsSince(posted, now) && area == saved.area && tracked == saved.tracked) {
        followChanges(&saved, &now);
        return;
    }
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
    int n = 0;
    for (int k = 0; k < SIDE_NOTICES; ++k)
        n += chosen[k];
    printf("PASS %s %d different side notices in %d trips and %d returns\n", route, n, sideVisits,
           returns);
    printf("PASS %s book and board %d visits, %d open pages, %d notice selections, %d different "
           "ideas, %d stories finished\n",
           route, visits, lists, follows, pageCount(suggested), pageCount(allDone));
    if (!strcmp(route, "odyssey"))
        assert(pageCount(allDone) == QUEST_COUNT);
}
