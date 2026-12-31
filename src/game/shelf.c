#include "level.h"
#include "game.h"

bool onCover(const Game *g) {
    return g->page == TITLE || (g->page == OPTIONS && g->shelf.settings);
}
// Is there a journey in memory that belongs in the open slot? Closing the
// window from any page of the title must never write one.
bool underway(const Game *g) {
    return g->page != CREATE && !onCover(g);
}
void refreshSlots(Game *g) {
    g->card = cardCheck();
    for (int i = 0; i < TRAVELERS; i++) {
        Save p = {0};
        g->slotState[i] = load(i, &p);
        g->shelf.lost[i] = !g->slotState[i] && lostTraveler(i, &p);
        if (g->slotState[i] > 0 || g->shelf.lost[i])
            openLedger(&p, timesSaved(i));
        g->slotArea[i] = p.area;
        g->slotLevel[i] = travelerLevel(&p);
        g->shelf.traveler[i] = p;
        g->shelf.stories[i] = 0;
        StoryPages done = finishedStories(&p);
        for (int q = 0; q < QUEST_COUNT; q++)
            g->shelf.stories[i] += hasPage(done, q);
    }
    g->shelf.mode = SHELF_SLOTS;
    g->shelf.hold = 0;
}
void leaveShelf(Game *g) {
    g->shelf.settings = false;
    g->page = TITLE;
    g->row = TRAVELERS;
}
static void open(Game *g, int mode) {
    g->slot = g->row;
    g->shelf.mode = mode;
    g->shelf.hold = 0;
    g->shelf.armed = false;
    g->notice = 0;
    g->row = 0; // Always the answer that changes nothing.
}
static void close(Game *g) {
    g->row = g->slot;
    refreshSlots(g);
}
static void failure(Game *g) {
    CardIssue why = lastWriteIssue();
    close(g);
    if (!g->card)
        g->card = why ? why : CARD_IO;
}
// Moving the focus can never start or carry a destructive hold. This
// includes stick repeat (direction in hit, not held) and A on the same tick.
static void watchAnswer(Shelf *s, Cmd c) {
    if (!(c.held & A))
        s->armed = true;
    else if (c.hit & (UP | DOWN))
        s->armed = false;
    if (!(c.held & A) || !s->armed)
        s->hold = 0;
}

static bool heldAnswer(Shelf *s, Cmd c) {
    if (!s->armed || !(c.held & A) || (!s->hold && !(c.hit & A)))
        return false;
    return ++s->hold >= ERASE_TICKS;
}
// The last row of both pages has to be held. Letting go starts over.
static void question(Game *g, Cmd c) {
    Shelf *s = &g->shelf;
    int rows = s->mode == SHELF_ERASE ? 2 : 3;
    int d = !!(c.hit & DOWN) - !!(c.hit & UP);
    g->row = (g->row + d + rows) % rows;
    if (c.hit & B) {
        close(g);
        return;
    }
    watchAnswer(s, c);
    if (g->row == rows - 1) {
        if (!heldAnswer(s, c))
            return;
        bool erase = s->mode == SHELF_ERASE;
        if (!(erase ? eraseSlot(g->slot) : forgetSlot(g->slot))) {
            failure(g);
            return;
        }
        close(g);
        note(g, erase ? "Erased. X can still bring them back." : "Gone for good. This slot is free.");
        g->sound = UI;
        return;
    }
    s->hold = 0;
    if (!(c.hit & A) || !s->armed)
        return;
    if (s->mode == SHELF_LOST && !g->row) {
        if (!restoreSlot(g->slot)) {
            failure(g);
            return;
        }
        close(g);
        note(g, "Welcome back, traveler!");
        g->sound = CHIME;
        return;
    }
    close(g);
}
// Another dawn only ever goes where nobody is. Somewhere nobody has been
// lately comes first, so an erased traveler can still be brought back.
static int emptySlot(const Game *g) {
    int best = -1;
    for (int i = TRAVELERS - 1; i >= 0; i--)
        if (!g->slotState[i] && (best < 0 || !g->shelf.lost[i] || g->shelf.lost[best]))
            best = i;
    return best;
}
bool roomForDawn(const Game *g) {
    return emptySlot(g) >= 0;
}
static void anotherDawn(Game *g, Cmd c) {
    Shelf *s = &g->shelf;
    int rows = s->mode == SHELF_FULL ? 1 : s->mode == SHELF_SURE ? 2 : 3;
    int d = !!(c.hit & DOWN) - !!(c.hit & UP);
    g->row = (g->row + d + rows) % rows;
    watchAnswer(s, c);
    if ((c.hit & B) || s->mode == SHELF_FULL) {
        if (!(c.hit & (A | B)))
            return;
        // One step back at a time.
        s->mode = s->mode == SHELF_SURE ? SHELF_DAWN : SHELF_TRAVELS;
        g->row = 0;
        s->hold = 0;
        g->sound = UI;
        return;
    }
    if (s->mode == SHELF_DAWN) {
        int lr = !!(c.hit & RIGHT) - !!(c.hit & LEFT);
        if (!g->row && (lr || (c.hit & A))) {
            s->souvenir = (s->souvenir + (lr ? lr : 1) + SOUVENIRS) % SOUVENIRS;
            g->sound = UI;
        } else if (c.hit & A) {
            s->mode = g->row == 1 ? SHELF_SURE : SHELF_TRAVELS;
            g->row = 0;
            s->hold = 0;
            s->armed = false;
            g->sound = UI;
        }
        return;
    }
    if (!g->row) {
        if ((c.hit & A) && s->armed) {
            s->mode = SHELF_DAWN;
            g->sound = UI;
        }
        return;
    }
    if (!heldAnswer(s, c))
        return;
    // Look at the card again. It may have changed since the page opened.
    Save old, there;
    g->card = cardCheck();
    if (g->card || load(g->slot, &old) <= 0 || !journeyDone(&old) || load(s->into, &there)) {
        close(g);
        note(g, "Nothing was changed. Try again.");
        return;
    }
    // Nothing is written here. The first save is the one that every new
    // journey makes, once the traveler has said they're ready.
    g->slot = s->into;
    s->mode = SHELF_SLOTS;
    s->hold = 0;
    resume(g, dawnAgain(&old, s->souvenir));
    g->page = CREATE;
    g->row = 0;
    g->notice = 0;
    g->sound = CHIME;
}
void shelfInput(Game *g, Cmd c) {
    Shelf *s = &g->shelf;
    if (s->mode >= SHELF_DAWN) {
        anotherDawn(g, c);
        return;
    }
    if (s->mode == SHELF_TRAVELS) {
        if (g->visit.showTime && !(c.hit & (X | B)))
            return;
        if ((c.hit & X) && !(c.hit & B)) {
            g->visit.showTime = !g->visit.showTime;
            g->sound = RUSTLE;
            return;
        }
        if (!(c.hit & B) && (c.hit & A) && journeyDone(&s->traveler[g->slot])) {
            s->into = emptySlot(g);
            s->mode = s->into < 0 ? SHELF_FULL : SHELF_DAWN;
            s->souvenir = 0;
            s->armed = false;
            g->row = 0;
            g->sound = RUSTLE;
            return;
        }
        if (c.hit & (A | B | Y)) {
            s->mode = SHELF_SLOTS;
            g->row = g->slot;
            g->sound = UI;
        }
        return;
    }
    if (s->mode) {
        question(g, c);
        return;
    }
    int h = c.hit;
    g->row = (g->row + !!(h & DOWN) - !!(h & UP) + SHELF_ROWS) % SHELF_ROWS;
    // Move the highlight first. A stick repeat must never turn Continue
    // into Quit, or open a different traveler's card under a button press.
    if (h & (UP | DOWN | B))
        return;
    if ((h & X) && g->row < TRAVELERS) {
        if (g->slotState[g->row] > 0)
            open(g, SHELF_ERASE);
        else if (s->lost[g->row])
            open(g, SHELF_LOST);
        else if (g->slotState[g->row] < 0)
            note(g, "Protected file. Check saves.");
        return;
    }
    if ((h & Y) && g->row < TRAVELERS && g->slotState[g->row] > 0) {
        g->visit.showTime = false;
        open(g, SHELF_TRAVELS);
        g->sound = RUSTLE;
        return;
    }
    if (!(h & A))
        return;
    if (g->row == TRAVELERS + 1) {
        g->quit = 1;
        return;
    }
    if (g->row == TRAVELERS) {
        s->settings = true;
        g->page = OPTIONS;
        g->row = 0;
        g->notice = 0;
        return;
    }
    // A readable profile on a read-only card looks perfectly healthy.
    // Recheck each time so no one can start an unsavable session.
    g->card = cardCheck();
    if (g->card != CARD_OK)
        return;
    g->slot = g->row;
    Save p;
    int r = load(g->slot, &p);
    if (r > 0) {
        openLedger(&p, timesSaved(g->slot));
        resume(g, p);
        comeBack(g);
        char name[NAME_LETTERS + 1], line[48];
        travelerName(&p, name);
        snprintf(line, sizeof line, "Welcome back%s%s", *name ? ", " : "", name);
        note(g, r == SLOT_RECOVERED ? "Backup recovered"
                : r == SLOT_MOVED   ? "Moved to nearby safe ground"
                                    : line);
    } else if (!r) {
        resume(g, (Save){.z = -27, .hp = 100, .tea = 2});
        g->page = CREATE;
        g->row = 0;
        g->notice = 0;
    } else
        note(g, "Protected file. Check saves.");
}
