#include "compass.h"

// Use the name carved on the sign until the traveler knows the place.
static const char *publicName(const Game *g, int k) {
    const char *sign = destinations[k + 1].name;
    return sign && !seenPlace(&g->p, k) ? sign : waymarks[k].name;
}

// The displayed route may be a detour. Read the pin that owns the needle,
// including on the map of a completed story.
const char *mapGoal(const Game *g) {
    const Task *t = goal(g);
    if (t->site == -4) {
        if (arrivedPlace(g) >= 0)
            return waymarks[arrivedPlace(g)].name;
        if (flagIndex(g) >= 0)
            return flagName(flagIndex(g));
        if (g->pin > 0 && g->pin <= nlandmarks)
            return landmarks[g->pin - 1].name;
        if (placeIndex(g) >= 0)
            return publicName(g, placeIndex(g));
    }
    return t->goal;
}

const char *mapAction(const Game *g) {
    if (g->pin)
        return "A   Clear pin       B   Journal       START   World";
    return completed(&g->p, g->p.tracked) ? "A   Explore       B   Journal       START   World"
                                          : "A   Follow quest       B   Journal       START   World";
}

// This is the party the traveler chose, even if there's no room to walk
// together inside. Use the names from the finder, including renamed pets.
static void myCompany(const Save *p, TripNote *note) {
    bool coming[FIND_KINDS] = {
        [FIND_REED] = following(p, HARE), [FIND_CINDER] = following(p, BELLWING),
        [FIND_DOG] = p->pets & WALKIES, [FIND_MATE] = outWalking(p),
        [FIND_BIRD] = p->pets & ON_SHOULDER
    };
    for (int i = FIND_REED; i < FIND_KINDS; ++i) {
        if (!coming[i])
            continue;
        char name[48];
        finderName(p, i, name);
        size_t n = strlen(note->party);
        snprintf(note->party + n, sizeof note->party - n, "%s%s", n ? ", " : "", name);
    }
}

const char *pinTitle(const Game *g) {
    int slot = workSlot(g);
    if (slot >= 0 && heldJob(&g->p, slot))
        return jobAt(heldJob(&g->p, slot))->title;
    int k = flagIndex(g);
    if (k >= 0)
        return flagName(k);
    if (g->noticeRoute)
        return sideNotice(g->noticeRoute - 1)->title;
    if (spyPin(g) >= 0)
        return spied[spyPin(g)].name;
    if (visitingSite(g) >= 0) {
        const Task *visit = findResident(visitingSite(g));
        if (visit)
            return visit->goal;
    }
    if (spotPin(g) >= 0)
        return liveSite(g, spotPin(g)).name;
    if (areaPin(g) >= 0)
        return places[areaPin(g)].name;
    if (wildPin(g) >= 0)
        return folio[LEAF_BADGER + wildPin(g)].name;
    if (fieldPin(g) >= 0)
        return "Field notes";
    if (g->pin > 0 && g->pin <= nlandmarks)
        return landmarks[g->pin - 1].name;
    if (placeIndex(g) >= 0)
        return publicName(g, placeIndex(g));
    return "A visit";
}

void tripNote(const Game *g, bool clue, TripNote *note) {
    const Save *p = &g->p;
    int id = p->tracked, slot = workSlot(g);
    bool done = completed(p, id);
    *note = (TripNote){.source = "Story", .title = questTitle(id), .step = mapGoal(g)};
    myCompany(p, note);
    if (p->area == KITE_SEA || runningCourse(p->riding)) {
        bool sea = p->area == KITE_SEA;
        if (sea)
            note->step = perches[g->flight.goal].name;
        note->source = "Now";
        note->title = sea ? places[KITE_SEA].name : questTitle(Q_RIDE);
        note->body = sea ? "Open the journal map to choose a perch. Your story can wait until you land."
                         : hintFor(g, Q_RIDE);
    } else if (timedLesson(g)) {
        note->source = "Now";
        note->title = "Captain Clack's rematch";
        note->body = clue ? exerciseHint(g)
            : "Earn four feathers against the clock. Use the hourglass again to stop. You keep your training either way.";
    } else if (slot >= 0 && heldJob(p, slot)) {
        const Job *job = jobAt(heldJob(p, slot));
        note->source = "Work";
        note->title = job->title;
        if (clue && !jobReady(p, slot))
            note->body = jobAsk(p, slot, heldJob(p, slot));
        else {
            char status[96];
            jobStatus(g, slot, status, sizeof status);
            snprintf(note->detail, sizeof note->detail, "%s    /    %s", job->client, status);
            note->body = note->detail;
        }
    } else if (g->pin) {
        note->source = "Map pin";
        note->title = pinTitle(g);
        if (clue && g->noticeRoute)
            note->body = sideNotice(g->noticeRoute - 1)->paper;
        else if (clue && spyPin(g) >= 0)
            note->body = spied[spyPin(g)].clue;
        else if (clue && wildPin(g) >= 0)
            note->body = wildHint(wildPin(g));
        else if (clue)
            note->body = "To stop following the pin, open Quests in the journal. Press A for My map. On the map, press A to clear the pin.";
        else if (done)
            note->body = "You're out exploring. The pin is yours. You can clear it on your map.";
        else {
            snprintf(note->detail, sizeof note->detail, "Your story is still in the book. Clear the pin on your map to go back to %s.", questTitle(id));
            note->body = note->detail;
        }
    } else if (arrivedPlace(g) >= 0) {
        note->source = "Here";
        note->title = waymarks[arrivedPlace(g)].name;
        note->body = sharesClue(g->target)
            ? "Someone is standing beside it. Press A to say hello. Watch for Y to inspect it."
            : atPrompt(g, -4) && canPrompt(g)
            ? "Press A to look closer. Or walk on to pick up your old trail."
            : "Walk around it until the name appears beside A. You can still walk away.";
    } else if (g->arrived && g->arrived == g->target + 1 && g->target >= 0) {
        note->source = "Here";
        note->title = places[p->area].name;
        note->body = "You're beside the place you marked. Look for the A prompt to use it. Walking away ends this visit.";
    } else if (p->followFriend) {
        bool coast = p->followFriend == ANDARNA_PET + 1;
        note->source = coast ? "For Andarna" : "For a new friend";
        note->free = done;
        if (!done)
            note->body = clue ? hintFor(g, id) : questStory(g, id);
        else {
            note->body = coast
                ? "You've finished this part of the road. Press Select then Left. Find Andarna in Friends and press A for the next step."
                : "You've got your cottage. Press Select then Left. Check Friends for someone to meet at home.";
            if (outside(p->area))
                note->step = "Look in Friends";
        }
    } else if (done) {
        note->free = true;
        note->source = "Finished";
        note->body = clue ? "Take a look through Ideas. You can read as much as you like. Only choose Take me if you want a new trail."
                          : "There's no hurry. Walk wherever you like, or look through Ideas for a place to go or someone to help.";
        if (outside(p->area))
            note->step = "Just exploring";
    } else if (!clue && p->area == SPINE && (id == Q_SKY || id == Q_RIME) &&
               p->suns && goal(g)->site == SKATES) {
        note->body = (p->suns & (p->suns - 1))
            ? "You've caught two suns on Mirror Lake. One more for the dragon."
            : "You've caught one sun on Mirror Lake. Two more for the dragon.";
    } else {
        note->body = clue ? hintFor(g, id) : questStory(g, id);
        const char *paper = leadText(id);
        if (paper && (clue || strcmp(paper, note->body)))
            note->began = paper;
    }
}

const char *guideName(int row) {
    static const char *const names[] = {
        "Handheld default", "Explorer", "Traveler", "Pathfinder", "Helping Hand"
    };
    _Static_assert(COUNT(names) == GUIDE_CHOICES, "name each style of directions");
    return names[row];
}

void chooseDirections(Game *g, unsigned hit) {
    if (g->page != MY_GUIDE) {
        g->guideFrom = g->page;
        g->guideRow = g->p.guideChoice;
        g->page = MY_GUIDE;
    } else if (hit & (B | START)) {
        g->page = g->guideFrom;
    } else if (hit & (UP | DOWN)) {
        int d = !!(hit & DOWN) - !!(hit & UP);
        g->guideRow = (g->guideRow + GUIDE_CHOICES + d) % GUIDE_CHOICES;
    } else if (hit & A) {
        if ((unsigned)g->guideRow != g->p.guideChoice) {
            g->p.guideChoice = g->guideRow;
            g->next.lights = 0;
            g->save = 1;
        }
        g->page = g->guideFrom;
    } else
        return;
    g->sound = RUSTLE;
}

// A finished story has no further trail outside. Inside a cottage,
// tower or dungeon the traveler can still ask for the way out.
bool guideRequestedStep(const Game *g) {
    Point to;
    return g->pin || !completed(&g->p, g->p.tracked) ||
           (!outside(g->p.area) && destination(g, &to));
}

// Ask for the next bend, not the bearing through the wall. Never turn a
// sketch, moving target or failed route into an instruction to press A.
void nextFootstep(Game *g, TripNote *note) {
    tripNote(g, true, note);
    const Save *p = &g->p;
    if (p->area == KITE_SEA || runningCourse(p->riding))
        return;
    if (note->free && outside(p->area)) {
        if (p->followFriend)
            return;
        note->body = p->flags & DEED
            ? "For the cottage, press X for Ideas. Turn one page with R1. Choose Go home and press A."
            : "Press X to browse Ideas. Or press B, then X at Pause for the quests in your journal.";
        return;
    }
    int id = goal(g)->site;
    if (id == -4 && arrivedPlace(g) >= 0)
        return;
    if (id == SKATES && p->suns != SUNS_ALL && atPrompt(g, id) && canPrompt(g)) {
        note->body = "At the pier, press A to skate. Slide over the lights. Press Y on the ice if you'd like to see a way forward.";
        return;
    }
    if (id == COACH_TARGET && p->area == TRAINING) {
        note->body = exerciseHint(g);
        return;
    }
    if (id == SIGNAL_TARGET && onDisk(p)) {
        note->body = p->riding ? "Press B to get down. Stand on the sun and face the brass bird."
            : g->opt.assist && !signalAim(g)
            ? "Stay on the sun. Hold L1 and tap Up to face the brass bird. Hold L1 and R2. Release R2 when the bar fills."
            : "Stay on the sun. Face the brass bird. Hold L1 and R2. Release R2 when the bar fills.";
        return;
    }
    if (id != -4 && atLandmark(g, id) && sharesClue(g->target)) {
        note->body = "Press A to say hello. Watch for Y to look closer, or walk around to the other side.";
        return;
    }
    if ((id == LINE_TARGET || id == POT_TARGET) && atPrompt(g, id) && canPrompt(g)) {
        note->body = id == LINE_TARGET
            ? "Press A to inspect the station. Then press Y to try the equipment."
            : "Press A to look closer. Then press Y to work with the pots.";
        return;
    }
    if (id == DIVER_JETTY && rillWaiting(p)) {
        note->body = "Look for the brass hood on the jetty. Press A there to show Rill the ticket. You can still press B to wait.";
        return;
    }
    if (atPrompt(g, id)) {
        if (canPrompt(g))
            note->body = "You're in reach. Go back to the game. Check the name beside A, then press A once.";
        return;
    }
    Point aim;
    float length;
    if (!guideTurn(g, &aim, &length) || !g->guide.found)
        return;
    if (length < TALK_RANGE || !lightsAlong(litLength(g))) {
        note->body = id < 0 ? note->body :
            "You're close. Walk a little nearer. Check the name beside A before you press it.";
        return;
    }
    float angle = remainderf(atan2f(aim.x - p->x, aim.z - p->z) - p->yaw, 2 * PI);
    static const char *const turns[] = {"Go straight ahead", "Turn around", "Turn right", "Turn left"};
    const char *turn = turns[whichTurn(angle)];
    if (note->free && (unsigned)id < SITES) {
        Site stop = liveSite(g, id);
        if (stop.area == p->area) {
            snprintf(note->detail, sizeof note->detail, "%s and follow the lights. Watch for '%s'.",
                     turn, stop.name);
            note->body = note->detail;
            return;
        }
    }
    const char *end = id < 0 ? "Watch for the next clue." :
                      wayTo(id) >= 0 ? "Check the name of the exit before you press A." :
                      actorIndex(id) >= 0 ? "Look for their name beside A." :
                      "Check the prompt when you get there.";
    snprintf(note->detail, sizeof note->detail, "%s and follow the lights. %s", turn, end);
    note->body = note->detail;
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
        followChapter(g, h & A);
        g->sound = RUSTLE;
    }
}

void contentsFilter(Game *g, int filter) {
    QuestList *list = &g->index;
    if (list->leads || (unsigned)filter >= LIST_FILTERS || !list->totals[filter]) return;
    int id = list->ids[list->cursor];
    list->filter = filter;
    filterList(g, filter == LIST_HERE ? -1 : id);
    g->sound = RUSTLE;
}

void browseContents(Game *g, Cmd c) {
    QuestList *list = &g->index;
    unsigned h = c.hit;
    if (h & (START | SELECT))
        list->choosing = list->answer = 0;
    if (list->work && !(h & (START | SELECT))) {
        // The way out is the same one the leads use.
        if ((h & (B | SPRINT | SHOT)) && !list->choosing)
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
        int next = list->filter;
        do {
            next = (next + LIST_FILTERS + dir) % LIST_FILTERS;
        } while (!list->totals[next]);
        contentsFilter(g, next);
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
        followChapter(g, false);
    } else if (h & (A | Y)) {
        g->page = BOOK;
        g->bookTab = QUESTS;
        g->row = id;
        g->hint = !!(h & Y);
        g->notice = 0;
    }
}
