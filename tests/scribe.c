// The card is as slow as we like here, and fails when it's told to. Nobody but
// the hand that's writing may open the folder until that page is dry.
#include "scribe.h"
#include <SDL.h>
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

enum { NOTHING, WRITE_FAILS, FILE_SYNC_FAILS, RENAME_FAILS, FOLDER_SYNC_FAILS, FAULTS };
static SDL_atomic_t fault, stall, writing, dried;
static SDL_threadID owner;
static SDL_sem *held; // Each file sync waits for this when stall is on
static void mine(void) {
    assert(!SDL_AtomicGet(&writing) || SDL_ThreadID() == owner);
}
bool __real_writeCopy(int slot, const Save *p);
bool __wrap_writeCopy(int slot, const Save *p) {
    owner = SDL_ThreadID();
    SDL_AtomicSet(&writing, 1);
    bool ok = __real_writeCopy(slot, p);
    SDL_AtomicSet(&writing, 0);
    SDL_AtomicAdd(&dried, 1);
    return ok;
}
static bool fails(int which) {
    mine();
    if (SDL_AtomicGet(&fault) != which)
        return false;
    errno = EIO;
    return true;
}
ssize_t __real_write(int fd, const void *b, size_t n);
ssize_t __wrap_write(int fd, const void *b, size_t n) {
    return fails(WRITE_FAILS) ? -1 : __real_write(fd, b, n);
}
int __real_fsync(int fd);
int __wrap_fsync(int fd) {
    struct stat st;
    bool folder = !fstat(fd, &st) && S_ISDIR(st.st_mode);
    if (!folder && SDL_AtomicGet(&stall))
        SDL_SemWait(held);
    return fails(folder ? FOLDER_SYNC_FAILS : FILE_SYNC_FAILS) ? -1 : __real_fsync(fd);
}
int __real_renameat(int a, const char *b, int c, const char *d);
int __wrap_renameat(int a, const char *b, int c, const char *d) {
    return fails(RENAME_FAILS) ? -1 : __real_renameat(a, b, c, d);
}
int __real_openat(int d, const char *name, int flags, int mode);
int __wrap_openat(int d, const char *name, int flags, int mode) {
    mine();
    return __real_openat(d, name, flags, mode);
}

static int later(void *ms) {
    SDL_Delay((Uint32)(size_t)ms);
    SDL_AtomicSet(&stall, 0);
    SDL_SemPost(held);
    return 0;
}
static SDL_Thread *dryIn(int ms) {
    SDL_Thread *t = SDL_CreateThread(later, "card", (void *)(size_t)ms);
    assert(t);
    return t;
}
static int goldOnCard(int slot) {
    Save p;
    return load(slot, &p) > 0 ? p.gold : -1;
}
static void settle(Game *g) {
    for (int i = 0; i < 4000; i++) {
        collectSave(g);
        if (g->save)
            saveSoon(g);
        else if (g->saved || g->card)
            return;
        SDL_Delay(1);
    }
    assert(!"The page never dried");
}
static void autosave(Game *g, int gold) {
    g->p.gold = gold;
    g->saved = 0;
    g->save = 1;
    saveSoon(g);
}

static void carryOn(Game *g) {
    autosave(g, 10);
    settle(g);
    assert(goldOnCard(0) == 10);
    SDL_AtomicSet(&stall, 1);
    Uint64 began = SDL_GetPerformanceCounter();
    autosave(g, 11);
    double ms = 1000. * (SDL_GetPerformanceCounter() - began) / SDL_GetPerformanceFrequency();
    assert(ms < 50 && !g->save && !g->saved && g->page == PLAY);
    // Spend some, twice, while the card is thinking about it. Nobody says it's saved
    for (int k = 12; k < 14; k++) {
        autosave(g, k);
        collectSave(g);
        assert(g->save == 1 && !g->saved);
    }
    int before = SDL_AtomicGet(&dried);
    SDL_Thread *t = dryIn(60);
    // Reading waits for the page that's being written, and gets that one
    assert(goldOnCard(0) == 11 && SDL_AtomicGet(&dried) == before + 1);
    SDL_WaitThread(t, NULL);
    collectSave(g);
    assert(g->saved && g->save == 1);
    saveSoon(g);
    g->saved = 0;
    settle(g);
    assert(goldOnCard(0) == 13 && SDL_AtomicGet(&dried) == before + 2);
}

static void byHand(Game *g) {
    for (int mode = 2; mode <= 3; mode++) {
        unsigned was = timesSaved(0);
        SDL_AtomicSet(&stall, 1);
        autosave(g, 20 * mode);
        g->p.gold++;
        g->save = mode;
        SDL_Thread *t = dryIn(30);
        saveSoon(g); // Both pages are on the card, in order, before it comes back
        SDL_WaitThread(t, NULL);
        assert(!g->save && goldOnCard(0) == 20 * mode + 1 && timesSaved(0) == was + 2);
        assert(g->page == (mode == 2 ? TITLE : PLAY) && g->card == CARD_OK);
        if (mode == 2) {
            g->page = PLAY;
            g->slotState[0] = 1;
        }
    }
}

// Somebody opens another book while the last page of this one is still wet
static void anotherBook(Game *g) {
    for (int broken = 0; broken < 2; broken++) {
        SDL_AtomicSet(&fault, broken ? WRITE_FAILS : NOTHING);
        SDL_AtomicSet(&stall, 1);
        autosave(g, 60 + broken);
        SDL_Thread *t = dryIn(20);
        Save other;
        assert(load(1, &other) == 0);
        SDL_WaitThread(t, NULL);
        g->slot = 1;
        collectSave(g);
        assert(g->page == PLAY && !g->saved && g->card == CARD_OK && !g->save);
        g->slot = 0;
        assert(goldOnCard(0) == 60 && timesSaved(1) == 0);
    }
    SDL_AtomicSet(&fault, NOTHING);
}

static void trouble(Game *g) {
    for (int what = WRITE_FAILS; what < FAULTS; what++) {
        autosave(g, 100 + what);
        settle(g);
        SDL_AtomicSet(&fault, what);
        autosave(g, 200 + what);
        settle(g);
        assert(g->card != CARD_OK && !g->saved && g->page == PAUSE && g->row == 3);
        // The last good page is still there. The folder may have the new one too
        // if only its own sync failed.
        SDL_AtomicSet(&fault, NOTHING);
        int kept = goldOnCard(0);
        assert(kept == 100 + what || (what == FOLDER_SYNC_FAILS && kept == 200 + what));
        g->save = 3; // Save now
        saveSoon(g);
        assert(g->card == CARD_OK && g->saved && goldOnCard(0) == 200 + what);
        g->page = PLAY;
        // A failed page mustn't cost the one that comes after it
        SDL_AtomicSet(&fault, what);
        autosave(g, 300 + what);
        g->p.gold = 400 + what;
        while (!SDL_AtomicGet(&fault) || SDL_AtomicGet(&writing))
            SDL_Delay(1);
        collectSave(g);
        settle(g);
        SDL_AtomicSet(&fault, NOTHING);
        g->page = PLAY;
        g->card = CARD_OK;
        g->save = 1;
        saveSoon(g);
        settle(g);
        assert(goldOnCard(0) == 400 + what);
        g->page = PLAY;
    }
}

// However the two hands happen to meet, what's on the card is a page that was
// really asked for, and never one older than the last to be read back.
static void anyOrder(Game *g) {
    int newest = 1000, seen = 0;
    unsigned dice = 7;
    autosave(g, newest);
    settle(g);
    for (int i = 0; i < 6000; i++) {
        dice = dice * 1103515245 + 12345;
        int roll = dice >> 16 & 63;
        if (g->saved)
            g->saved--;
        collectSave(g);
        assert(g->card == CARD_OK);
        if (roll < 24) {
            g->p.gold = ++newest;
            g->save = 1;
        } else if (roll == 24)
            g->save = 3;
        else if (roll == 25) {
            int gold = goldOnCard(0);
            assert(gold >= seen && gold <= newest);
            seen = gold;
        } else if (roll == 26)
            SDL_Delay(1);
        else if (roll == 27) {
            Settings s = g->opt;
            assert(options(&s, true) && options(&s, false));
        }
        if (g->save)
            saveSoon(g);
    }
    if (newest > 9000)
        abort(); // A purse holds less than that
}

// Save for as long as we're let, and say so each time the card has. tests/scribe.py
// pulls the plug on us somewhere in the middle and reads what's left.
static void untilKilled(Game *g) {
    assert(openDesk());
    int gold = goldOnCard(0), said = gold;
    for (gold = gold < 0 ? 1 : gold + 1;; gold = gold % 9000 + 1) {
        g->p.gold = gold;
        g->saved = 0;
        g->save = 1;
        while (g->save || !g->saved) {
            collectSave(g);
            assert(g->card == CARD_OK);
            if (g->save)
                saveSoon(g);
        }
        if (g->p.gold != said) {
            said = g->p.gold;
            printf("%d\n", said);
            fflush(stdout);
        }
    }
}

int main(int argc, char **argv) {
    assert(argc >= 2 && !chdir(argv[1]) && storage("."));
    held = SDL_CreateSemaphore(0);
    static Game g;
    init(&g);
    g.p = (Save){.hp = 100, .x = 4, .z = 44};
    g.page = PLAY;
    if (argc == 3 && !strcmp(argv[2], "read")) {
        printf("%d\n", goldOnCard(0));
        return 0;
    }
    if (argc == 3)
        untilKilled(&g);
    assert(openDesk());
    carryOn(&g);
    byHand(&g);
    anotherBook(&g);
    trouble(&g);
    anyOrder(&g);
    SDL_AtomicSet(&stall, 1);
    autosave(&g, 9001);
    SDL_Thread *t = dryIn(20);
    closeDesk(&g);
    SDL_WaitThread(t, NULL);
    assert(g.saved && goldOnCard(0) == 9001);
    autosave(&g, 9002); // Nobody at the desk. The old way still works
    assert(g.saved && goldOnCard(0) == 9002);
    puts("PASS a stalled card, three saves at once, every fault, saving by hand and 6000 chance meetings");
}
