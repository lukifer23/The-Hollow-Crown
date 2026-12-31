#ifdef NDEBUG
#undef NDEBUG
#endif
#include "handbook.h"
#include "earnings.h"
#include "fieldcraft.h"
#include "level.h"
#include "compass.h"
#include "memories.h"
#include "recap.h"
#include "friends.h"
#include "room.h"
#include "conversations.h"
#include "textflow.h"
#include "progress.h"
#include <assert.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

static void checkLeaf(const Save *p, int i) {
    FieldInk ink;
    FieldLeaf leaf = fieldLeaf(p, i, &ink);
    assert(lineWidth(leaf.title, 1) < 409 && leaf.lines[0].name);
    for (int k = 0; k < NOTE_ROWS && leaf.lines[k].name; ++k) {
        FieldLine row = leaf.lines[k];
        if (lineWidth(row.name, 0) > 183 || lineWidth(row.use, 0) > 351) {
            fprintf(stderr, "%s (%d)  %s (%d)\n", row.name, lineWidth(row.name, 0),
                    row.use, lineWidth(row.use, 0));
            abort();
        }
    }
}

// Every live layout, plus each combination of stable lessons once.
static void checkLeaves(const Save *p) {
    checkLeaf(p, NOTE_GROWTH);
    static bool checked[128];
    unsigned key = (!!p->secondFire) | (!!(p->sunhart & COURIER) << 1) |
                   (!!(p->flags & DEED) << 2) | (knowsFrost(p) << 3) |
                   (!!(p->deep & KNOWS_GLOW) << 4) | (!!(p->school & BED_LESSON) << 5) |
                   (!!(p->school & MET_CRESS) << 6);
    if (checked[key])
        return;
    checked[key] = true;
    for (int i = 0; i < fieldLeaves(p); ++i)
        if (i != NOTE_GROWTH)
            checkLeaf(p, i);
}

static void veteranNotes(void) {
    Save p = {.xp = 12852, .blades = 39, .archery = 42, .magic = 91,
              .defense = 34, .exploration = 100, .crafting = 75};
    FieldInk ink;
    FieldLeaf page = fieldLeaf(&p, NOTE_GROWTH, &ink);
    assert(strstr(page.lines[1].use, "+16 since Lv 9") && strstr(page.lines[6].use, "Defense needs 1."));
    p.defense++;
    page = fieldLeaf(&p, NOTE_GROWTH, &ink);
    assert(strstr(page.lines[6].use, "Magic needs 9."));
    p = (Save){.xp = 4949, .exploration = 60};
    page = fieldLeaf(&p, NOTE_GROWTH, &ink);
    assert(!strcmp(page.lines[6].name, "Mark growth"));
    ++p.xp;
    checkLeaf(&p, NOTE_GROWTH);
    page = fieldLeaf(&p, NOTE_GROWTH, &ink);
    assert(strstr(page.lines[6].use, "Exploration needs 40."));
    p.exploration = 100;
    page = fieldLeaf(&p, NOTE_GROWTH, &ink);
    assert(!strcmp(page.lines[6].name, "Mark growth"));
}

void checkGrowth(Save p) {
    if (p.xp == MAX_XP)
        veteranNotes();
    char line[56];
    int level = 1 + p.xp / 50;
    assert(travelerLevel(&p) == level);
    assert(experienceBonus(&p) == (level < 9 ? 2 * (level - 1) : 16));
    snprintf(line, sizeof line, "Lv %d    %d XP", level, p.xp);
    assert(lineWidth(line, 0) < 196); // Both Pack and the first journal page.
    int arms[] = {0, SWORD, BOW, STAFF, MAUL};
    for (int i = 0; i < COUNT(arms); ++i) {
        p.weapon = arms[i];
        p.gold = MAX_COINS;
        checkLeaf(&p, NOTE_GROWTH);
        FieldInk ink;
        FieldLeaf leaf = fieldLeaf(&p, NOTE_GROWTH, &ink);
        snprintf(line, sizeof line, "Level %d", level);
        assert(!strcmp(leaf.lines[0].name, line));
        // A number only when it leads to something. Then say so, once.
        int skill, coming = nextGrowth(&p, &skill);
        snprintf(line, sizeof line, "to level %d.", coming);
        assert(p.xp >= 99950 || !!strstr(ink.xp, line) == !!coming);
        assert(p.xp >= 99950 || !!coming != (strstr(ink.xp, "Every lesson") || strstr(ink.xp, "Practice")));
        assert(!!strstr(ink.xp, "limit") == (p.xp >= 99950));
        assert(strstr(ink.purse, "9999 / 9999 coins"));
        int points[] = {0, 4, 5, 14, 15, 34, 35, 59, 60, 99, 100};
        for (int j = 0; j < COUNT(points); ++j) {
            p.blades = p.archery = p.magic = p.exploration = p.crafting = p.defense = points[j];
            checkLeaf(&p, NOTE_GROWTH);
            leaf = fieldLeaf(&p, NOTE_GROWTH, &ink);
            snprintf(line, sizeof line, "Rank %d.", j / 2);
            assert(!strncmp(ink.skill, line, strlen(line)));
            assert(!!strstr(leaf.lines[3].use, "Top rank") == (points[j] == 100));
            if (points[j] == 100) {
                assert(strstr(leaf.lines[3].use, "all six") && !strstr(ink.bonus, "Train for ranks"));
                assert(!strcmp(leaf.lines[6].name, "Mark growth"));
            }
            assert(!!strstr(leaf.lines[5].use, "6 ready") == (points[j] >= 5));
        }
    }
}

// Fork a real saved journey at each change of book, board, route or area.
// Read-only browsing may never replace the traveler's chosen destination.
// Only the copy takes the referral. It never writes to a traveler slot.
static Game menu, forked;
static StoryPages suggested, allDone;
static int visits, follows, lists;
static StoryPages referredPages, readNotes;
void listenHere(const Game *g);
void reportTalk(const char *route);
void readMemory(const Game *g);
void checkTrip(const Game *g);

static void checkNeedle(int id, int page) {
    Point at;
    assert(forked.page == page && forked.p.tracked == id);
    assert(journalRow(&forked.p, id) >= 0 && valid(&forked.p));
    assert(destination(&forked, &at) && isfinite(at.x) && isfinite(at.z));
    if (!hasPage(referredPages, id)) {
        checkTrip(&forked);
        addPage(&referredPages, id);
    }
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
    int mode = forked.desk.mode, zoom = forked.desk.zoom, row = forked.row;
    Point goal = forked.desk.proposed;
    assert(mode == ATLAS_CLOSED || mode == JOURNEY_MAP);
    journalInput(&forked, (Cmd){.hit = START});
    assert(forked.page == FAR_MAP);
    farMapInput(&forked, B);
    assert(forked.page == MAP && forked.p.tracked == id && forked.pin == pin);
    // START used to discard JOURNEY_MAP, leaving the old conditional
    // for a third B unreachable. Both restored views say B for Journal.
    assert(forked.desk.mode == mode && forked.row == row && forked.save == saved);
    if (mode == JOURNEY_MAP)
        assert(forked.desk.zoom == zoom && forked.desk.proposed.x == goal.x &&
               forked.desk.proposed.z == goal.z);
    journalInput(&forked, (Cmd){.hit = B});
    assert(forked.desk.mode == ATLAS_CLOSED && !forked.mapChapter);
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
        }
        // Read each open and finished page once per landscape, both
        // with a pin and without. Neither book nor map asks to follow.
        static StoryPages read[AREAS][2][2];
        StoryPages *seen = &read[p->area][!!completed(p, id)][!!menu.pin];
        if (hasPage(*seen, id))
            continue;
        addPage(seen, id);
        forked = menu;
        forked.index.cursor = k;
        browseContents(&forked, (Cmd){.hit = A});
        assert(forked.page == BOOK && forked.row == id);
        journalInput(&forked, (Cmd){.hit = A});
        if (forked.page != MAP || forked.save || forked.p.tracked != p->tracked ||
            forked.pin != menu.pin || forked.noticeRoute != menu.noticeRoute) {
            fprintf(stderr, "Reading %s in %s changed %s to %s, pin %d to %d, write %d\n",
                    questTitle(id), places[p->area].name, questTitle(p->tracked),
                    questTitle(forked.p.tracked), menu.pin, forked.pin, forked.save);
            abort();
        }
        turnBack(id, p->tracked);
        assert(forked.noticeRoute == menu.noticeRoute);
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

static int summaries;
static int rows(const char *text, int width) {
    int count = 0;
    while (*text) {
        text = nextLine(text, lineSpan(text, width));
        count++;
    }
    return count;
}

// Six short lines fit between the heading and the rule at y=397.
// Count with the same face, spacing and line breaks as the portrait.
static void readFriend(const Save *p, int row) {
    FriendNote note = friendNote(p, row);
    assert(note.title && note.memory && note.next && *note.title && *note.memory && *note.next);
    int bottom = 223 + 25 * (rows(note.memory, 294) + rows(note.next, 294)) + 13;
    if (lineWidth(note.title, 0) > 294 || bottom > 397) {
        fprintf(stderr, "Friends row %d reaches %d: %s / %s / %s\n", row, bottom, note.title, note.memory, note.next);
        abort();
    }
    if (row < PETS) {
        assert(rows(friendDetail(p, row), 294) <= 2);
        if (beforeTreat(p, row))
            assert(lineWidth(beforeTreat(p, row), 0) <= 292);
    }
}

static void readNotices(void) {
    // These appear over play, outside the menu overlap check. Leave
    // eight pixels on each side of the single-line notice.
    static const char *const jobs[] = {"The Grumbling Peak, finished", "Six Kinds of Dragon, finished",
        "Wings and Weather, finished", "Crosswinds, finished", "A song for everyone", "Izzy's whole year"};
    Game t = {.page = PLAY};
    for (int i = 0; i < COUNT(jobs); ++i)
        for (int space = 0; space <= 100; ++space) {
            t.p.gold = MAX_COINS - space;
            t.receipt.purseFull = false;
            coinNotice(&t, 100, jobs[i]);
            assert(t.p.gold == MAX_COINS && t.receipt.purseFull == (space < 100));
            assert((strstr(t.msg, "Purse full") != NULL) == (space < 100));
            assert(lineWidth(t.msg, 0) <= 500);
        }
    for (int i = 0; i < FIELD_STYLES; ++i) {
        char text[60];
        snprintf(text, sizeof text, "%s  /  Skills", fieldStyles[i].name);
        assert(lineWidth(text, 0) <= 241);
    }
}

static void readPortraits(void) {
    assert(lineWidth("Start  Notes   L2 Finders", 0) <= 246 && lineWidth("Start  Back   L2 Finders", 0) <= 246);
    assert(lineWidth("X   Show a trick", 0) <= 177 && lineWidth("X   Next trick", 0) <= 177);
    assert(lineWidth("X   Where to find blooms", 0) <= 292 && lineWidth("X   Where to find trout", 0) <= 292);
    for (int i = 0; i < ALL_TRICKS; ++i) {
        assert(lineWidth(petTricks[i].name, 0) <= 294);
        assert(rows(petTricks[i].done, 294) <= 5);
    }
    for (int pet = 0; pet < HOUSE_PETS; ++pet) {
        for (int day = 0; day < 4; ++day) {
            Save s = {.pets = (MET_PET | (day & 1 ? CUDDLED : 0) | (day & 2 ? TREATED : 0)) << pet};
            readFriend(&s, FIRST_LODGER + pet);
            s.pets |= (unsigned)BEST_OF_FRIENDS << (BOND + 3 * pet);
            readFriend(&s, FIRST_LODGER + pet);
            s.pets |= pet == SASHA_PET ? WALKIES : pet == STELLUM_PET ? ON_SHOULDER : 0;
            readFriend(&s, FIRST_LODGER + pet);
        }
    }
    for (int lesson = 0; lesson <= ALL_LESSONS; ++lesson) {
        Save s = {.pets = (MET_PET << ANDARNA_PET) | (lesson << LESSONS)};
        readFriend(&s, FIRST_LODGER + ANDARNA_PET);
    }
    for (int i = 0; i < 128; ++i) {
        Save s = {.flags = REED | HATCH | (i & 1 ? COMPANION : 0) | (i & 2 ? DEED : 0),
                  .resting = i & 4 ? 3 : 0, .hop = i & 8 ? GROWN_UP : 0, .area = i & 16 ? HOME : i & 32 ? VAULT : FIELD,
                  .rabbitBond = i & 64 ? 5 : 1, .drakeBond = i & 64 ? 5 : 1};
        if (s.area == HOME) {
            s.room.item[HARE_BASKET] = 1;
            s.room.item[WING_NEST] = 2;
        }
        readFriend(&s, HARE);
        readFriend(&s, BELLWING);
    }
}

// This is a layout proof, independent of which choices can coexist.
// Restrict the print set to the one under test. The ordinary pages still
// use discovery and completion from witnessed().
static bool fitsMemory(StoryCard card) {
    int title = lineWidth(card.title, 1);
    int lines = 135 + 25 * rows(card.memory, 354);
    int end = 312 + 25 * rows(card.question, 529);
    if (title <= 355 && lines <= 306 && end <= 367)
        return true;
    fprintf(stderr, "Picture %d (%s) title %d, memory to %d, afterthought to %d\n",
            card.plate, card.title, title, lines, end);
    return false;
}

static void readMyRoad(void) {
    Save p = {.flags = DEED | REED, .table = RANG_HOME, .amber = IN_YARD,
              .pets = BEST_OF_FRIENDS << (BOND + 3 * SASHA_PET)};
    for (int i = 0; i < 6; i++)
        p.rabbitName = p.rabbitName * 26 + 23;
    for (int i = 0; i < SKILL_COUNT; i++) {
        p.convoy = PAPER_TRY << i;
        p.room.item[BOOK_STAND] = i & 1 ? BAY_LAST : 0;
        p.partnership = i < 2 ? 0 : i < 4 ? 1 : RUNS;
        p.dispatch = i ? PENNY_REST : 0;
        assert(myRoad(&p, 0, NULL) == ROAD_PRINTS);
        for (int n = 0; n < ROAD_PRINTS; n++) {
            StoryCard card = finaleCard(&p, MY_ROAD + n, NULL);
            assert(card.plate == STEP_PRINT + n && lineWidth(card.title, 1) <= 278);
            assert(rows(card.memory, 278) <= 10);
        }
    }
    assert(lineWidth("Left/Right  Y Part  A Journal  X Ending & My road  B Back", 0) <= 586);
    puts("PASS five personal pages, six boats, longest hare name and the journal prompt");
}

static bool proofMemories(void) {
    bool ok = true;
    for (int i = 0; i < 5; ++i) {
        Save p = {0};
        if (i) {
            p.flags = PRINTS | BOSS;
            p.sunhart = FED_ROWAN;
            p.briar = BEAT_OLD_HEDGE | (i > 1 ? BRAMBLE_STEP : 0);
            p.wild = READ_HUNTS | (i == 1 ? BEAT_QUARRY : i > 1 ? (7 * PAID_QUARRY) : 0);
            p.court = i >= 3 ? BEAT_KING | (i == 4 ? SENT_WORD : 0) : 0;
            p.inn = OWN_INN | (i > 1 ? INN_OPENED | BEAT_COPPER : 0) | (i > 2 ? 31 * MENDED : 0);
            p.passage = BOW_COMPASS;
            p.tallrain = CAUGHT_ECHO;
            p.sundrift = SUN_GARDEN;
            p.quay = NAME_OARS;
            p.farstep = HORN_TRAIL;
            p.pearYard = LATE_TRAY;
            p.ashbank = COURAGE_COVER;
            p.bellows = LEFT_LETTER;
            p.debt = ALL_THE_NAMES;
            p.furnace = (i == 1 ? OLD_FLOAT : OPEN_SEAM) * WHEEL_STEP;
            p.audience = ON_THE_STREET | SEALED_REPLY * ANSWER_STEP;
            p.palace = STREET_FIRES;
            p.watchfire = RESCUE_FIRST;
            p.wheel = i == 1 ? WATER_MUSIC : TALLA_ORDER;
            p.drove = DROVE_LOWER;
            p.turn = DRY_WALK;
        }
        for (int plate = 27; plate <= 31; ++plate)
            ok &= fitsMemory(activityNotes(&p, plate));
        for (int plate = 28; plate <= 29; ++plate) {
            Prints single = {{0}};
            single.w[0] = 1ull << plate;
            ok &= fitsMemory(readCard(&p, single, 0));
        }
        if (i == 4) {
            p.court |= PAID_KING;
            ok &= fitsMemory(activityNotes(&p, 29));
            p.wild = READ_HUNTS;
            p.court = 0;
            ok &= fitsMemory(activityNotes(&p, 29));
        }
        if (i > 2)
            continue;
        for (int plate = 94; plate < STORY_PRINTS; ++plate) {
            Prints single = {{0}};
            single.w[plate / 64] = 1ull << (plate % 64);
            StoryCard card = readCard(&p, single, 0);
            ok &= card.plate == plate && fitsMemory(card);
        }
    }
    return ok;
}

void readMemory(const Game *g) {
    static bool checked;
    if (!checked) {
        assert(proofMemories());
        readMyRoad();
        readNotices();
        readPortraits();
        checked = true;
    }
    if (g->page == FINALE) {
        StoryCard ending = finaleCard(&g->p, g->row, NULL);
        assert(lineWidth(ending.title, 1) <= 278 && rows(ending.memory, 278) <= 10);
        return;
    }
    StoryCard card = storyCard(&g->p, g->row);
    if (g->storyNotes) {
        assert(card.quest == -1);
        card = activityNotes(&g->p, card.plate);
    }
    assert(fitsMemory(card));
    if (card.quest >= 0) {
        const char *name = completed(&g->p, card.quest) ? questTitle(card.quest) : questStep(g, card.quest)->goal;
        assert(lineWidth(name, 0) <= 511);
    }
}

// Check each page when it opens or is turned, never at every idle tick.
// A site can be a speaker, a guest chair or a readable object.
static int speeches, panels, talkSites;
static bool speakersSeen[SITES];
void reportTalk(const char *route) {
    printf("PASS %s %d dialogue checks at %d sites, %d ordinary panels\n",
           route, speeches, talkSites, panels);
    if (!strcmp(route, "odyssey"))
        assert(speeches >= 1064 && talkSites >= 354 && panels >= 611);
}
static void readableLine(const Game *g, const char *text, int size, int width) {
    if (!*text || lineWidth(text, size) > width) {
        fprintf(stderr, "At %s, %d pixels for %d available (%s)\n",
                sites[g->dialog].name, lineWidth(text, size), width, text);
        abort();
    }
}
static bool sameAnswer(const Game *a, const Game *b) {
    return a->page == b->page && a->dialog == b->dialog && a->stories.mode == b->stories.mode &&
           a->stories.question == b->stories.question && a->stories.course == b->stories.course &&
           a->stories.topic == b->stories.topic && !strcmp(a->msg, b->msg) &&
           !memcmp(&a->p, &b->p, sizeof a->p);
}
void listenHere(const Game *g) {
    assert((unsigned)g->dialog < SITES);
    ++speeches;
    if (!speakersSeen[g->dialog]) {
        speakersSeen[g->dialog] = true;
        ++talkSites;
    }
    int mode = g->stories.mode;
    if (!mode) {
        ++panels;
        int width = canDiscuss(&g->p, g->dialog) ? 360 :
                    g->dialog == FOX_PERCH && g->p.skyInk ? 306 : 522;
        readableLine(g, talkHeading(g), 1, width);
        char receipt[72];
        if (talkReceipt(g, receipt, sizeof receipt))
            readableLine(g, receipt, 0, 550);
    } else if (mode >= QUESTIONS) {
        int width = mode == SALT_TEA ? 320 : mode >= TABLE_INVITE ? 292 :
                    memoryIndex(g->dialog) >= 0 ? 406 : 523;
        readableLine(g, mode == TABLE_INVITE ? "Copper Kettle" : speakerName(g->dialog), 1, width);
    }
    if (mode == QUESTIONS) {
        int n = questionCount(g);
        assert(n && (unsigned)g->stories.topic < (unsigned)n);
        for (int i = 0; i < n; i++)
            readableLine(g, questionAt(g, i).question, 0, 474);
    } else if (mode != ASK) {
        int lines = rows(g->msg, 560);
        int most = teaChoice(g) || tableChoice(g) ? 1 :
                   !mode && g->dialog == HEALER && g->wild.ivi ? 3 : 4;
        if (!lines || lines > most) {
            fprintf(stderr, "At %s, %d lines for %d available (%s)\n",
                    sites[g->dialog].name, lines, most, g->msg);
            abort();
        }
    }

    // Reuse the two reader games. Neither copy calls finishSave. Copy
    // the padding too for a byte comparison within this one executable.
    // Compare at the same tick. The travel ledger can advance while
    // standing still on a dialogue page, even with no buttons down.
    memcpy(&menu, g, sizeof *g);
    memcpy(&forked, g, sizeof *g);
    step(&menu, (Cmd){0});
    step(&forked, (Cmd){.held = A | B | X | Y | R});
    assert(forked.page == TALK && forked.dialog == g->dialog &&
           forked.stories.mode == g->stories.mode && !strcmp(forked.msg, g->msg));
    assert(sameAnswer(&menu, &forked) && menu.save == forked.save);
    memcpy(&forked, g, sizeof *g);
    step(&forked, (Cmd){.hit = B, .held = B});
    static const unsigned button[] = {A, X, Y, R};
    for (int i = 0; i < COUNT(button); ++i) {
        unsigned chord = button[i] | B;
        memcpy(&menu, g, sizeof *g);
        step(&menu, (Cmd){.hit = chord, .held = chord});
        if (!sameAnswer(&menu, &forked) || menu.save != forked.save) {
            fprintf(stderr, "At %s, B with button %u changes the answer to %s\n",
                    sites[g->dialog].name, button[i], g->msg);
            abort();
        }
    }
}

// Compare choices on the same earned traveler and the same guide path.
// Use the viewer copy. No simulated step or preference can reach the save.
static int litSteps;
static void readDirections(Game *v, bool promised) {
    Point end, next;
    int site = goal(v)->site;
    bool there = destination(v, &end), crossing = waypoint(v, &next);
    int tracked = v->p.tracked, pin = v->pin;
    for (int option = 0; option < GUIDE_CHOICES + 2; ++option) {
        v->p.guideChoice = option < GUIDE_CHOICES ? option : USE_HANDHELD;
        v->opt.guide = option >= GUIDE_CHOICES;
        v->opt.trail = option == GUIDE_CHOICES + 1;
        bool on = option >= GUIDE_TRAVELER;
        bool lights = option == GUIDE_PATHFINDER || option == GUIDE_HAND || v->opt.trail;
        assert(steadyTrail(v) == lights && showNeedle(v) == (on || pin || v->next.lights));
        Point a, b;
        assert(goal(v)->site == site);
        assert(destination(v, &a) == there && (!there || (a.x == end.x && a.z == end.z)));
        assert(waypoint(v, &b) == crossing && (!crossing || (b.x == next.x && b.z == next.z)));
    }
    assert(v->pin == pin && v->p.tracked == tracked);
    if (!promised)
        return;
    v->p.guideChoice = GUIDE_EXPLORER;
    v->next.lights = 0;
    v->page = TRIP_STEP;
    step(v, (Cmd){.hit = A, .held = A});
    Point dots[24];
    if (v->page != PLAY || !v->next.lights || !showNeedle(v) || !wayLights(v, dots, COUNT(dots))) {
        fprintf(stderr, "Missing promised lights in %s for %s at %.2f %.2f, site %d pin %d page %d\n",
                places[v->p.area].name, questTitle(tracked), v->p.x, v->p.z, site, pin, v->page);
        abort();
    }
    ++litSteps;
    assert(v->pin == pin && v->p.tracked == tracked && v->p.guideChoice == GUIDE_EXPLORER);
}

// Use existing save checkpoints. Check the live selection even when only
// an ingredient changed, and the restored one on every journal visit.
void checkTrip(const Game *g) {
    static Game view;
    checkLeaves(&g->p);
    ++summaries;
    if (!g->pin && g->p.area != KITE_SEA && !runningCourse(g->p.riding))
        addPage(&readNotes, g->p.tracked);
    for (int clue = 0; clue < 3; ++clue) {
        TripNote note;
        if (clue == 2) {
            // The requested step may build a route. Preserve the live
            // traveler's guide cache and timing while exercising that path.
            view = *g;
            nextFootstep(&view, &note);
        } else
            tripNote(g, clue, &note);
        assert(note.title && *note.title && note.step && *note.step && note.body && *note.body);
        if (timedLesson(g)) {
            assert(!note.free && strstr(note.title, "rematch"));
        } else if (!g->pin && !g->arrived && !runningCourse(g->p.riding) && g->p.area != KITE_SEA) {
            assert(!strcmp(note.title, questTitle(g->p.tracked)));
            assert(note.free == completed(&g->p, g->p.tracked));
        }
        if (g->p.area != KITE_SEA && (!note.free || !outside(g->p.area)))
            assert(!strcmp(note.step, mapGoal(g)));
        if (lineWidth(note.source, 0) + lineWidth("    /    ", 0) + lineWidth(note.title, 0) > 554 ||
            lineWidth(note.party, 0) + lineWidth("Party    /    ", 0) > 519 ||
            rows(note.body, 552) > 5 || lineWidth(note.step, 0) > 485) {
            fprintf(stderr, "Return note doesn't fit in %s (%s) [%s] %s - %s / %s\n",
                    places[g->p.area].name, note.party, note.source, note.title, note.body, note.step);
            abort();
        }
        if (clue == 2)
            readDirections(&view, strstr(note.body, "and follow the lights.") != NULL);
    }
}
// Recompute the next open page by reading the public tabs in order.
// Changes of room alone don't affect the order or which stories are done.
static void checkOrder(const Save *p, StoryPages visible, StoryPages done) {
    int first = -1, previous = -1;
    for (int id = 0; id < QUEST_COUNT; id++) {
        if (!hasPage(visible, id)) {
            assert(journalRow(p, id) == -1);
            continue;
        }
        if (!hasPage(done, id) && first < 0)
            first = id;
    }
    for (int id = QUEST_COUNT - 1; id >= 0; id--) {
        if (!hasPage(visible, id))
            continue;
        assert(nextQuest(p, id) == (previous < 0 ? first : previous));
        if (!hasPage(done, id))
            previous = id;
    }
}

void readJournal(Save saved, int n) {
    static StoryPages pages, complete;
    static BoardNews posted;
    static int area = -1, tracked = -1;
    StoryPages book = bookPages(&saved), done = finishedStories(&saved);
    BoardNews now = boardNews(&saved);
    if (!samePages(pages, book) || !samePages(complete, done))
        checkOrder(&saved, book, done);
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
    checkTrip(&menu);
    openContents(&menu);
    chapters(&menu.p, book, done);
    board(&menu.p, book, posted.chapters);
    ideas(&menu.p, book, posted.chapters);
}

void journalReport(const char *route) {
    assert(!anyPages(withoutPages(referredPages, readNotes)));
    printf("PASS %s %d different story notes, %d chosen in the journal or on the board\n",
           route, pageCount(readNotes), pageCount(referredPages));
    assert(summaries >= visits);
    printf("PASS %s %d requested trails after checking all guides and three defaults\n", route, litSteps);
    printf("PASS %s %d return notes with all three pages at Tekko size\n", route, summaries);
    int n = 0;
    for (int k = 0; k < SIDE_NOTICES; ++k)
        n += chosen[k];
    printf("PASS %s %d different side notices in %d trips and %d returns\n", route, n, sideVisits,
           returns);
    printf("PASS %s book and board %d visits, %d open pages, %d notice selections, %d different "
           "ideas, %d stories finished\n",
           route, visits, lists, follows, pageCount(suggested), pageCount(allDone));
    if (!strcmp(route, "odyssey")) {
        assert(pageCount(allDone) == QUEST_COUNT);
        assert(pageCount(readNotes) == QUEST_COUNT && pageCount(referredPages) == QUEST_COUNT);
    }
}
