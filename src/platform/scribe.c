#include "scribe.h"
#include <SDL.h>
#include <stdio.h>

static struct {
    SDL_Thread *hand;
    SDL_sem *page, *written;
    Save copy;
    int slot;
    bool busy, dry, ok, leave; // Busy until the game has heard. Dry once the hand is off it
} desk;

static int write(void *unused) {
    (void)unused;
    SDL_SetThreadPriority(SDL_THREAD_PRIORITY_LOW);
    for (;;) {
        SDL_SemWait(desk.page);
        if (desk.leave)
            return 0;
        desk.ok = writeCopy(desk.slot, &desk.copy);
        SDL_SemPost(desk.written);
    }
}

// Everything else that touches the save folder comes through here first
static void waitForInk(void) {
    if (desk.busy && !desk.dry) {
        SDL_SemWait(desk.written);
        desk.dry = true;
    }
}

bool openDesk(void) {
    desk.page = SDL_CreateSemaphore(0);
    desk.written = SDL_CreateSemaphore(0);
    if (desk.page && desk.written)
        desk.hand = SDL_CreateThread(write, "saves", NULL);
    if (!desk.hand) { // Save the old way
        fprintf(stderr, "Saving in the foreground: %s\n", SDL_GetError());
        return false;
    }
    beforeStorage(waitForInk);
    return true;
}

static void hear(Game *g) {
    desk.busy = false;
    // Gone to the cover, or to somebody else's book. This isn't their news.
    // The shelf reads the card for itself.
    if (g->page == TITLE || g->slot != desk.slot)
        return;
    saveWritten(g, &desk.copy, 1, desk.ok);
}

bool collectSave(Game *g) {
    if (!desk.busy || (!desk.dry && SDL_SemTryWait(desk.written)))
        return false;
    hear(g);
    return true;
}

void saveSoon(Game *g) {
    // By hand, on the way out, or as a story closes, the answer matters now
    if (!desk.hand || g->save != 1 || g->page == FINALE || g->page == TITLE || g->shelf.fresh) {
        waitForInk();
        collectSave(g);
        finishSave(g);
        return;
    }
    // One page at a time. The next copy is made when the desk is clear, and
    // has everything since in it.
    if (desk.busy)
        return;
    desk.copy = pageToSave(g);
    desk.slot = g->slot;
    desk.busy = true;
    desk.dry = false;
    SDL_SemPost(desk.page);
}

void closeDesk(Game *g) {
    if (!desk.hand)
        return;
    waitForInk();
    collectSave(g);
    finishSave(g); // One may have been waiting its turn
    beforeStorage(NULL);
    desk.leave = true;
    SDL_SemPost(desk.page);
    SDL_WaitThread(desk.hand, NULL);
    SDL_DestroySemaphore(desk.page);
    SDL_DestroySemaphore(desk.written);
    desk.hand = NULL;
}
