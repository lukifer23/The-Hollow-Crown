#include "conversations.h"
#include "recap.h"
#if defined(__APPLE__)
#include "DFPanels.h"
#endif
#include "interface.h"
#include "textflow.h"

// Reading the book is independent of the destination. Only X moves the needle.
static const char *outcome(const Save *p, int id) {
    switch (id) {
    case Q_BELL:
        return "A cottage of your own";
    case Q_LAMP:
        return "The flood lantern burns again";
    case Q_SCORE:
        return "The bell can call dawn or night";
    case Q_ROAD:
        return "Fen taught you Long stride";
    case Q_RIDE:
        return "Rowan answers your whistle";
    case Q_WILD:
        return "Ivi taught you Quiet step";
    case Q_RIVER:
        return "A stair behind the falls";
    case Q_LEDGER:
        return "Five windows in the crown";
    case Q_RIME:
        return "Rime heard the gong";
    case Q_FEN:
        return "Captain Clack offers a rematch";
    case Q_SIGNALS:
        return "The bow is now Kingfisher";
    case Q_QUILT:
        return "Pip made you the Patchwork coat";
    case Q_ROOTS:
        return "Wick lent you Leafwing";
    case Q_PETALS:
        return wingInk(p) == 1 ? "Fox wrote back   /   Pink wings"
                               : "Fox wrote back   /   Green wings";
    default:
        return chapter(p, id)->task.goal;
    }
}

static const char *storyKind(int id) {
    switch (id) {
    case Q_BELL:
    case Q_SCORE:
    case Q_LEDGER:
    case Q_SKY:
    case Q_ROOTS:
    case Q_VESPER:
    case Q_ORBITS:
    case Q_SHADOW:
    case Q_KNOCK:
    case Q_LIGHT:
    case Q_WATERBELL:
    case Q_KEEPER:
    case Q_EMBER:
    case Q_DEEP:
    case Q_COAST:
    case Q_CITY:
    case Q_MEETING:
        return "Main story";
    case Q_STARS:
    case Q_TEAPOT:
    case Q_WAVE:
    case Q_PLAY:
    case Q_TOPSY:
    case Q_UM:
    case Q_SKYFUL:
        return "The Age of Dawn";
    case Q_POST:
    case Q_WARM:
    case Q_KINDS:
    case Q_WINDS:
    case Q_PEAK:
    case Q_CROSS:
    case Q_ROOST:
    case Q_NIGHT:
        return "Dragon Roads";
    case Q_TRIALS:
        return "Warden training";
    case Q_AMBER:
    case Q_PRINTER:
    case Q_TRACKS:
        return "Side adventure";
    case Q_CASE:
    case Q_MINUTE:
    case Q_THIRD:
    case Q_WORKS:
    case Q_VANISHED:
    case Q_CABLE:
    case Q_WINDOW:
        return "Investigation";
    case Q_CURTAIN:
    case Q_RIVER:
    case Q_RIME:
    case Q_RIDE:
    case Q_ROAD:
    case Q_TERN:
    case Q_WINGS:
        return "Regional story";
    case Q_WILD:
    case Q_SIGNALS:
    case Q_QUILT:
        return "Collection";
    case Q_FEN:
        return "Training";
    default:
        return "Personal story";
    }
}

static void noticesPanel(const Game *g) {
    const QuestList *q = &g->index;
    const Save *p = &g->p;
    rect(0, 0, 640, 480, INK, 155);
    panel(17, 12, 606, 456);
    icon(41, 29, 36, I_BELL, GOLD);
    label(86, 26, 1, GOLD, "%s", eastward(p) ? "Wardens' board" : "Bell board");
    label(eastward(p) ? 324 : 288, 32, 0, TEAL, "Notices");
    label(424, 32, 0, GOLD, "Y   Work");
    label(-554, 32, 0, MUTED, "%d / %d", q->count ? q->cursor + 1 : 0, q->count);
    rect(41, 70, 556, 1, GOLD, 150);
    if (!q->count) {
        icon(293, 122, 54, I_CHECK, TEAL);
        // Later chapters aren't posted yet. Never say there are none.
        bool all = q->totals[LIST_DONE] == QUEST_COUNT;
        label(-320, 210, 1, GOLD, all ? "All the stories told" : "Nothing new today");
        label(-320, 274, 0, CREAM, q->totals[LIST_OPEN] ? "Look in Open for stories that still need you."
                              : all ? "A fine day to visit old friends."
                                    : "Keep exploring. More notices can go up later.");
        label(-320, 423, 0, CREAM, "Y   Work        R2   Quest list        B   Back");
        return;
    }
    int first = (q->cursor / 4) * 4;
    if (TOUCH_UI && q->count > 4) {
        first = touchList(q->cursor, q->count, 4, q->cursor - 1);
        rect(599, 80, 4, 142, 0x34435b, 255);
        rect(599, 80 + 142 * first / q->count, 4, 142 * 4 / q->count, GOLD, 255);
    }
    for (int i = first; i < q->count && i < first + 4; ++i) {
        int id = q->ids[i], y = 80 + (i - first) * 36;
        touchCell(41, y, 554, 36, TOUCH_NOTICE, i, 0);
        bool hot = i == q->cursor;
        rect(41, y, 554, 34, hot ? SELECTED : 0x1a273e, 255);
        if (hot)
            rect(41, y, 4, 34, GOLD, 255);
        const SideNotice *side = sideNotice(id - QUEST_COUNT);
        int area = side ? sideArea(p, id - QUEST_COUNT) : -1;
        bool pin = side ? areaPin(g) == area : p->tracked == id;
        icon(51, y + 4, 26,
             pin    ? I_PIN
             : side ? I_COMPASS
                    : questIcon(id),
             pin   ? TEAL
             : hot ? GOLD
                   : MUTED);
        const char *title = side ? side->title : questTitle(id);
        touchName(title);
        const char *place = side ? places[area].name : questRegion(id);
        const char *status = side                     ? "Side"
                             : leadFirst(p, id) != id ? "First"
                             : hasLead(p, id)         ? "Book"
                                                      : "New";
        label(87, y + 5, 0, hot ? GOLD : CREAM, "%s", title);
        int right = 582 - textWidth(place, 0);
        // The Looking Rooms need a little more space than most.
        int middle = right - 9 - (textWidth(status, 0) + 1) / 2;
        label(middle < 384 ? -middle : -384, y + 5, 0, hot ? CREAM : MUTED, "%s", status);
        label(right, y + 5, 0, TEAL, "%s", place);
    }
    int chosen = q->ids[q->cursor];
    const SideNotice *side = sideNotice(chosen - QUEST_COUNT);
    if (side) {
        rect(41, 232, 555, 92, 0xf8e0b0, 255);
        rect(41, 232, 5, 92, 0x5aa6a0, 255);
        paragraph(side->paper, 55, 240, 524, 0x362738);
        label(48, 331, 0, CREAM, "%s", noticeAction(p, chosen - QUEST_COUNT));
        label(48, 360, 0, TEAL, "%s", signedDanger(sideArea(p, chosen - QUEST_COUNT)) ? "Side adventure   /   Only if you want to" : "Side adventure");
        label(-320, 392, 0, MUTED, "Up / Down   Pick        Left / Right   Page");
        label(-320, 425, 0, CREAM, "A  Follow + map     X  Follow     R2  List     B  Back");
        return;
    }
    int target = leadFirst(p, chosen);
    rect(41, 232, 555, 92, 0xf8e0b0, 255);
    rect(41, 232, 5, 92, 0xc97b47, 255);
    paragraph(leadText(chosen), 55, 240, 524, 0x362738);
    label(48, 331, 0, CREAM, "%s", leadAction(p, chosen));
    if (target != chosen)
        label(48, 360, 0, GOLD, "Follow first     %s", questTitle(target));
    else
        label(48, 360, 0, TEAL, "%s     /     %s", storyKind(chosen),
              hasLead(p, chosen) ? "In your book" : "New lead");
    label(-320, 392, 0, MUTED, "Up / Down   Pick        Left / Right   Page");
    label(-320, 425, 0, CREAM, "A  Follow + map     X  Follow     R2  List     B  Back");
}

void contentsPanel(const Game *g) {
#if defined(__APPLE__)
    if (TOUCH_UI) {
        const QuestList *list = &g->index;
        int id = !list->work && list->count ? list->ids[list->cursor] : -1;
        bool story = (unsigned)id < QUEST_COUNT;
        touchContents(g,story ? storyKind(id) : NULL,
                      story && !list->leads && hasPage(list->complete,id) ? outcome(&g->p,id) : NULL);
        return;
    }
#endif
    if (g->index.work) {
        workPanel(g);
        return;
    }
    if (g->index.leads) {
        noticesPanel(g);
        return;
    }
    const QuestList *q = &g->index;
    static const char *const names[] = {"Book", "Open", "Here", "Side", "Done"};
    rect(0, 0, 640, 480, INK, 146);
    panel(17, 12, 606, 456);
    icon(41, 29, 36, I_BOOK, GOLD);
    label(89, 25, 1, GOLD, "Quest list");
    int left = pageCount(q->missing) + sidesOpen(&g->p);
    label(266, 32, 0, GOLD, "L2   Notices %d", left);
    label(-516, 32, 0, TEAL, "%d / %d done", q->totals[LIST_DONE], QUEST_COUNT);

    for (int i = 0; i < LIST_FILTERS; ++i) {
        int x = 43 + i * 112;
        bool selected = q->filter == i;
        if (q->totals[i]) {
            touchCell(x, 70, 110, 40, TOUCH_FILTER, i, 0);
            touchName(names[i]);
        }
        rect(x, 73, 106, 34, selected ? SELECTED : 0x202e45, 255);
        if (selected)
            rect(x, 105, 106, 2, TEAL, 255);
        label(-x - 53, 78, 0,
              selected       ? CREAM
              : q->totals[i] ? MUTED
                             : 0x8290a2,
              "%s  %d", names[i], q->totals[i]);
    }
    touchCell(2, 67, 41, 46, TOUCH_ACTION, 0, LEFT);
    touchName("Previous filter");
    touchCell(598, 67, 41, 46, TOUCH_ACTION, 0, RIGHT);
    touchName("Next filter");
    label(24, 78, 0, GOLD, "<");
    label(599, 78, 0, GOLD, ">");

    const int rows = 6;
    int first = q->cursor > 2 ? q->cursor - 2 : 0;
    if (first + rows > q->count)
        first = q->count > rows ? q->count - rows : 0;
    first = touchList(q->cursor, q->count, rows, first);
    int pick = q->ids[q->cursor];
    for (int row = 0; row < rows && first + row < q->count; ++row) {
        int k = first + row, id = q->ids[k], y = 119 + row * 37;
        touchCell(40, y, 552, 37, TOUCH_NOTICE, k, 0);
        const SideNotice *side = sideNotice(id - QUEST_COUNT);
        touchName(side ? side->title : questTitle(id));
        bool done = side ? sideDone(&g->p, id - QUEST_COUNT) : hasPage(q->complete, id), hot = k == q->cursor;
        if (hot || row % 2 == 0)
            rect(40, y, 546, 36, hot ? 0x334e60 : 0x1a273e, 255);
        if (hot)
            rect(40, y, 4, 36, GOLD, 255);
        icon(51, y + 5, 26, done ? I_CHECK : side ? I_COMPASS : questIcon(id), done ? TEAL : GOLD);
        label(87, y + 6, 0, hot ? GOLD : CREAM, "%s", side ? side->title : questTitle(id));
        if (side) {
            const char *where = places[sideArea(&g->p, id - QUEST_COUNT)].name;
            label(577 - textWidth(where, 0), y + 6, 0, MUTED, "%s", where);
            continue;
        }
        if (g->p.tracked == id && !done)
            icon(375, y + 7, 22, I_PIN, TEAL);
        char dist[30];
        const char *tag = questRegion(id);
        bool here = !done && q->metres[id] >= 0;
        if (here) {
            snprintf(dist, sizeof dist, "%d m", q->metres[id]);
            tag = dist;
        }
        label(577 - textWidth(tag, 0), y + 6, 0, here ? TEAL : MUTED, "%s", tag);
    }
    if (q->count > rows) {
        rect(595, 119, 4, 220, 0x34435b, 255);
        rect(595, 119 + first * 220 / q->count, 4, rows * 220 / q->count, GOLD, 255);
    }
    rect(41, 351, 553, 1, 0x7a715e, 255);
    const SideNotice *aside = sideNotice(pick - QUEST_COUNT);
    if (aside) {
        int k = pick - QUEST_COUNT;
        bool over = sideDone(&g->p, k);
        icon(49, 362, 26, over ? I_CHECK : I_COMPASS, over ? GOLD : TEAL);
        label(87, 363, 0, over ? GOLD : TEAL, "%s", over ? "Done, and very well too" : noticeAction(&g->p, k));
        label(50, 398, 0, GOLD, "%s", signedDanger(sideArea(&g->p, k)) ? "Only if you want to" : "Side adventure");
        label(-551, 398, 0, MUTED, "%d / %d", q->cursor + 1, q->count);
        label(-320, 430, 0, CREAM, "%s", over ? "Left / Right   Filter        B   Back" : "A   Follow + map        X   Follow        B   Back");
        return;
    }
    bool done = hasPage(q->complete, pick);
    icon(49, 362, 26, done ? questIcon(pick) : I_COMPASS, done ? GOLD : TEAL);
    label(87, 363, 0, done ? GOLD : TEAL, "%s",
          done ? outcome(&g->p, pick) : questStep(g, pick)->goal);
    // Keep the whole outcome line free. The counter belongs with the controls.
    label(-551, 398, 0, MUTED, "%d / %d", q->cursor + 1, q->count);
    label(50, 398, 0, GOLD, "%s",
          hasPage(activeLeads(&g->p), pick) ? "Copied lead" : storyKind(pick));
    label(233, 398, 0, MUTED, "< >   Filter    Up / Down   Pick");
    label(-320, 430, 0, CREAM, "%s",
          done ? "A   Read        Y   Hint        B   Back"
               : "A   Read       Y   Hint       X   Follow       B   Back");
}

void personalGuide(const Game *g) {
    static const char *const descriptions[] = {
        "Use Default guide in Settings. Each traveler can choose their own guide here.",
        "No story arrows while you wander. Your map, journal and pins still work. Ask for lights when you want them.",
        "Follow one step at a time with a short message, a needle and the distance to go.",
        "Follow lights along the ground. See which way to turn and which door or person you're looking for.",
        "Keep the lights and turns. See what to press at your stop and how to get more help when you're lost."
    };
    _Static_assert(COUNT(descriptions) == GUIDE_CHOICES, "describe every choice");
    panel(23, 12, 594, 456);
    label(-320, 27, 1, GOLD, "My guide");
    label(-320, 71, 0, CREAM, "For this traveler only. Same rewards.");
    int rows=TOUCH_UI ? 3:GUIDE_CHOICES, pitch=TOUCH_UI ? 65:37;
    int first=TOUCH_UI ? touchList(g->guideRow,GUIDE_CHOICES,rows,g->guideRow-1) : 0;
#if defined(__APPLE__)
    if (TOUCH_UI) {
        appleDisplay.list.pitch=pitch;
        rect(590,106+first*195/GUIDE_CHOICES,4,rows*195/GUIDE_CHOICES,TEAL,255);
    }
#endif
    for (int i = first; i < first+rows; i++) {
        bool hot = i == g->guideRow, current = (unsigned)i == g->p.guideChoice;
        int y = 106 + pitch * (i-first);
        touchCell(54, y, 532, pitch, TOUCH_GUIDE, i, 0);
        touchName(guideName(i));
        if (hot) {
            rect(54, y, 532, pitch-3, 0x2e6065, 255);
            rect(54, y, 4, pitch-3, GOLD, 255);
            label(69, y+5+(pitch-37)/2, 0, GOLD, ">");
        }
        y+=(pitch-37)/2;
        label(95, y + 5, 0, hot ? GOLD : CREAM, "%s", guideName(i));
        if (!i)
            label(310, y + 5, 0, TEAL, "%s", !g->opt.guide ? "Off" : g->opt.trail ? "On with lights" : "On");
        if (current) {
            icon(477, y + 5, 24, I_CHECK, TEAL);
            label(510, y + 5, 0, CREAM, "In use");
        }
    }
    rect(54, 304, 532, 100, 0x25374d, 255);
    paragraph(descriptions[g->guideRow], 71, 316, 496, CREAM);
    label(-320, 425, 0, CREAM, "Up / Down   Choose     A   Use     B   Cancel");
}

static int linesOf(const char *s, int width) {
    int n = 0;
    for (; *s; n++)
        s = nextLine(s, lineSpan(s, width));
    return n;
}
void tripPanel(Game *g) {
    TripNote n;
    if (g->page == TRIP_STEP)
        nextFootstep(g, &n);
    else
        tripNote(g, g->page == TRIP_CLUE, &n);
    const Save *p = &g->p;
    panel(16, 12, 608, 456);
    label(-320, 24, 1, GOLD, "What was I doing?");
    icon(41, 72, 26, I_COMPASS, GOLD);
    if (p->area == FIELD)
        label(81, 73, 0, CREAM, "%s    /    %s", places[p->area].name, valleyName(p->x, p->z));
    else
        label(81, 73, 0, CREAM, "%s", places[p->area].name);
    icon(41, 105, 26, I_PAW, TEAL);
    label(81, 106, 0, TEAL, "Party    /    %s", *n.party ? n.party : "On my own");
    rect(40, 145, 560, 2, 0x415365, 255);
    label(43, 164, 0, GOLD, "%s    /    %s", n.source, n.title);
    int y = paragraph(n.body, 43, 202, 552, CREAM);
    // Who asked, in their own words. Leave it out before it crowds the task,
    // as Y turns to a shorter page.
    if (n.began && y + 12 + 25 * linesOf(n.began, 530) <= 339) {
        rect(43, y + 13, 3, 25 * linesOf(n.began, 530) - 4, GOLD, 170);
        paragraph(n.began, 59, y + 12, 530, GOLD);
    }
    rect(39, 345, 562, 61, 0x25374d, 255);
    rect(39, 345, 4, 61, TEAL, 255);
    bool go = g->page == TRIP_STEP && guideRequestedStep(g);
    icon(56, 359, 32, n.free && !go ? I_CHECK : I_COMPASS, TEAL);
    paragraph(n.step, 104, 364, 485, TEAL);
    label(-320, 427, 0, CREAM, "A  %s   Y  %s   X  Ideas   R2  Guide   B  Pause",
          go ? "Go" : "Resume",
          g->page == MY_TRIP ? "Help" : g->page == TRIP_CLUE ? "Step" : "Notes");
}

void recapPanel(const Game *g) {
    const Save *p = &g->p;
    Prints pages = witnessed(p);
    StoryCard card = readCard(p, pages, g->row);
    const char *memoryTitle = card.title;
    if (g->storyNotes)
        card = activityNotes(p, card.plate);
    int n = printTotal(pages);
    rect(0, 0, 640, 480, INK, 157);
    panel(17, TOUCH_UI ? 2 : 13, 606, TOUCH_UI ? 476 : 454);
    if (TOUCH_UI) {
        // Back returns to the parent page. Resume goes straight to the
        // road from either side of the card, including activity notes.
        touchButton(25,7,105,69,"Resume",START);
        label(143,33,0,GOLD,"Story so far");
    } else {
        icon(42, 30, 32, I_BOOK, GOLD);
        label(85, 33, 0, GOLD, "Story so far");
    }
    bool parts = severalParts(pages);
    if (parts)
        label(-331, 33, 0, TEAL, "%s", storyPart(card.plate));
    if (g->storyNotes)
        label(-519, 33, 0, GOLD, "My notes");
    else
        label(TOUCH_UI ? -506 : -519, 33, 0, MUTED, n > 1 && !TOUCH_UI ? "<    %d of %d    >" : TOUCH_UI && n>9 ? "%d / %d" : "%d of %d", g->row + 1, n);
    rect(42, TOUCH_UI ? 81 : 72, 555, 1, GOLD, 90);
    rect(44, 92, 174, 198, GOLD, 192);
    rect(45, 93, 172, 196, INK, 255);
    int scene = card.plate == THORN_PLATE && !(p->court & SENT_WORD) ? THORN_LAMP_PRINT : card.plate;
    drawChapter(47, 95, scene);
    label(242, 91, 1, CREAM, "%s", card.title);
    paragraph(card.memory, 243, 135, 354, CREAM);
    rect(41, 306, 557, 61, 0x25374d, 255);
    rect(41, 306, 3, 61, TEAL, 255);
    paragraph(card.question, 58, 312, 529, TEAL);
    if (card.quest < 0) {
        icon(47, 378, 27, I_BOOK, GOLD);
        if (g->storyNotes) {
            label(86, 380, 0, GOLD, "Optional    /    %s", memoryTitle);
            label(-320, 424, 0, CREAM, "A or B    Back to the picture");
            return;
        }
        label(86, 380, 0, GOLD, "%s", activityNotes(p, card.plate).title);
    } else {
        bool done = completed(p, card.quest);
        icon(47, 378, 27, done ? I_CHECK : I_COMPASS, done ? TEAL : GOLD);
        label(86, 380, 0, GOLD, "%s", done ? questTitle(card.quest) : questStep(g, card.quest)->goal);
    }
#if defined(__APPLE__)
    if (TOUCH_UI) {
        if (n > 1) {
            dfArrowButton(397,7,69,LEFT,"Previous memory");
            dfArrowButton(546,7,69,RIGHT,"Next memory");
        }
        label(-320,424,0,CREAM,"%sA   %s%s      B   Back",
              parts ? "Y   Next part      " : "", card.quest < 0 ? "Notes" : "Journal",
              myRoad(p,0,NULL) ? "      X   Ending & My road" :
              p->table & RANG_HOME ? "      X   Ending" : "");
        return;
    }
#endif
    label(-320, 424, 0, CREAM,
          myRoad(p, 0, NULL) ? "Left/Right  Y Part  A %s  X Ending & My road  B Back" :
          p->table & RANG_HOME ? "Left/Right Turn   Y Part   A %s   X Ending   B Back" :
          parts ? "Left/Right  Turn    Y  Next part    A  %s    B  Back" :
          n > 1 ? "Left / Right   Turn     A   %s     B   Back"
                : "A   %s          B   Back", card.quest < 0 ? "Notes" : "Journal");
}

// Even a currently locked notice needs a full page. Leave a gap either
// side of the word in the middle, and three lines for the letter.
bool proofNotices(const Save *p) {
    bool ok = true;
    Save visitor = *p;
    visitor.calls = visitor.visits = visitor.parlors = 0;
    visitor.windows = 15;
    for (int i = 0; i < FIRST_LAKE; ++i) {
        const Site *door = &sites[callDoor(i)];
        visitor.area = door->area;
        visitor.x = door->x;
        visitor.z = door->z;
        int side = i < FIRST_VISIT ? SIDE_CALLS : i < FIRST_PARLOR ? SIDE_VISITS : SIDE_PARLORS;
        const char *line = noticeAction(&visitor, side);
        if (sideArea(&visitor, side) != callArea(i) || textWidth(line, 0) > 546 ||
            textWidth(sites[visitHost(i)].name, 0) > 310) {
            fprintf(stderr, "Check the direction for %s (%d)\n", line, textWidth(line, 0));
            ok = false;
        }
    }
    for (int id = 0; id < QUEST_COUNT + SIDE_NOTICES; ++id) {
        int k = id - QUEST_COUNT;
        const SideNotice *side = sideNotice(k);
        const char *title = side ? side->title : questTitle(id);
        const char *place = side ? places[sideArea(p, k)].name : questRegion(id);
        const char *paper = side ? side->paper : leadText(id);
        const char *action = side ? noticeAction(p, k) : leadAction(p, id);
        int width = textWidth(side ? "Side" : "Book", 0);
        if (textWidth(title, 0) + 87 + 6 > 384 - width / 2 ||
            textWidth(title, 0) + width + textWidth(place, 0) + 15 > 582 - 87 ||
            (!side && textWidth(storyKind(id), 0) > 175) ||
            (id >= Q_VANISHED &&
             (!paper || !*paper || !action || !*action || textWidth(action, 0) > 546 ||
              proofParagraph(paper, 700, 240, 524, 0) > 315))) {
            fprintf(stderr, "Check the notice for %s (%d + %d, action %d)\n", title,
                    textWidth(title, 0), textWidth(place, 0), action ? textWidth(action, 0) : 0);
            ok = false;
        }
    }
    return ok;
}
