// The title page and its travelers. File operations are redirected with
// --wrap so each one can fail alone, or be the last before the power goes.
#include "game.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <unistd.h>

static int calls, failAt, cut, readOnly;
static bool stop(void) {
    ++calls;
    return failAt && (cut ? calls >= failAt : calls == failAt);
}
int __real_renameat(int a, const char *b, int c, const char *d);
int __wrap_renameat(int a, const char *b, int c, const char *d) {
    if (stop()) {
        errno = EIO;
        return -1;
    }
    return __real_renameat(a, b, c, d);
}
int __real_unlinkat(int a, const char *b, int c);
int __wrap_unlinkat(int a, const char *b, int c) {
    if (stop()) {
        errno = EIO;
        return -1;
    }
    return __real_unlinkat(a, b, c);
}
int __real_fsync(int fd);
int __wrap_fsync(int fd) {
    if (stop()) {
        errno = EIO;
        return -1;
    }
    return __real_fsync(fd);
}
int __real_fstatvfs(int fd, struct statvfs *v);
int __wrap_fstatvfs(int fd, struct statvfs *v) {
    int rc = __real_fstatvfs(fd, v);
    if (!rc && readOnly)
        v->f_flag |= ST_RDONLY;
    return rc;
}

typedef struct {
    int n;
    unsigned char bytes[8192];
} File;
static File take(const char *name) {
    File f = {.n = -1};
    int fd = open(name, O_RDONLY);
    if (fd >= 0) {
        f.n = read(fd, f.bytes, sizeof f.bytes);
        assert(f.n >= 0 && !close(fd));
    }
    return f;
}
static void put(const char *name, const File *f) {
    if (f->n < 0) {
        assert(!unlink(name) || errno == ENOENT);
        return;
    }
    int fd = open(name, O_CREAT | O_TRUNC | O_WRONLY, 0600);
    assert(fd >= 0 && write(fd, f->bytes, f->n) == f->n && !close(fd));
}
static bool same(const File *a, const File *b) {
    return a->n == b->n && (a->n < 0 || !memcmp(a->bytes, b->bytes, a->n));
}
// Slots 0, 1 and 2, then settings, each with two live and two set-aside banks.
static void name(char *s, int i) {
    snprintf(s, 32, "dawn-%d-%d.%s", i / 4, i & 1, i & 2 ? "erased" : "save");
}
typedef struct {
    File f[16];
} Card;
static void readCard(Card *c) {
    char s[32];
    for (int i = 0; i < 16; i++) {
        name(s, i);
        c->f[i] = take(s);
    }
}
static void writeCard(const Card *c) {
    char s[32];
    for (int i = 0; i < 16; i++) {
        name(s, i);
        put(s, c->f + i);
    }
}
static bool neighbors(const Card *a, const Card *b) {
    for (int i = 0; i < 16; i++)
        if (i / 4 != 1 && !same(a->f + i, b->f + i))
            return false;
    return true;
}
// Gold tells the moments of one traveler apart.
static int here(void) {
    Save p;
    return load(1, &p) > 0 ? p.gold : 0;
}
static int aside(void) {
    Save p;
    return lostTraveler(1, &p) ? p.gold : 0;
}

static Card before, after;
static void faults(const char *what, bool (*act)(int), int startHere, int startAside, bool mayLose) {
    readCard(&before);
    calls = failAt = 0;
    assert(act(1));
    int operations = calls;
    assert(operations >= 3);
    int endHere = here(), endAside = aside();
    for (cut = 0; cut < 2; cut++)
        for (int n = 1; n <= operations; n++) {
            writeCard(&before);
            assert(here() == startHere && aside() == startAside);
            calls = 0;
            failAt = n;
            bool done = act(1);
            failAt = 0;
            assert(!done && lastWriteIssue() == CARD_IO);
            assert(storage(".")); // Start again, as after a loose battery.
            // Never a third answer, and never an older moment than the last.
            int a = here(), b = aside();
            assert(!a || a == 30 || a == startHere);
            if (!mayLose)
                assert(a == 30 || (!a && b == 30));
            readCard(&after);
            assert(neighbors(&before, &after));
            // Trying once more always finishes the job.
            if (here() == startHere && aside() == startAside) {
                assert(act(1));
                assert(here() == endHere && aside() == endAside);
            }
        }
    writeCard(&before);
    failAt = cut = 0;
    printf("PASS %s, %d file operations, each failed alone and as the last before a power cut\n",
           what, operations);
}

static Game g;
static void press(int b) {
    step(&g, (Cmd){.held = b, .hit = b});
    step(&g, (Cmd){0});
}
static void hold(int b, int ticks) {
    for (int i = 0; i < ticks; i++)
        step(&g, (Cmd){.held = b, .hit = i ? 0 : b});
}
static void flush(void) {
    if (g.save)
        finishSave(&g);
}

static void typeLetter(char c) {
    int to = c - 'a';
    while (g.pen.letter % 9 != to % 9)
        press(RIGHT);
    while (g.pen.letter / 9 != to / 9)
        press(DOWN);
    press(A);
}
static bool sameLife(Save a, Save b) {
    memset(a.name, 0, sizeof a.name);
    memset(b.name, 0, sizeof b.name);
    memset(a.travels, 0, sizeof a.travels);
    memset(b.travels, 0, sizeof b.travels);
    return !memcmp(&a, &b, sizeof a);
}
static void travels(void) {
    const char *names[] = {"", "A", "Zz", "Rowan", "Abcdef", "Abcdefg", "Zzzzzzzzzzzz"};
    char out[NAME_LETTERS + 1];
    Save p = {0};
    for (int i = 0; i < COUNT(names); i++) {
        packName(names[i], p.name);
        travelerName(&p, out);
        assert(validName(&p) && !strcmp(out, names[i]));
    }
    const int bad[][2] = {{-1, 0}, {0, 1}, {27, 0}, {387420489, 0}, {14348907, 14348907}, {1, 0}};
    for (int i = 0; i < COUNT(bad); i++) {
        memcpy(p.name, bad[i], sizeof p.name);
        assert(!validName(&p));
    }

    // A traveler from before the ledger, saved forty times over three days.
    Save old = {.z = -27, .hp = 100, .tea = 2, .gold = 31, .sunrises = 3, .clock = 6000,
                .flags = ARMED | FORGED | FAVOR, .weapon = SWORD, .cleared = 3};
    for (int i = 0; i < 40; i++)
        assert(writeSave(2, &old));
    unsigned saves = timesSaved(2);
    assert(saves >= 40);
    Card start;
    readCard(&start);
    init(&g);
    press(DOWN);
    press(DOWN);
    // Looking at the page is only looking.
    press(Y);
    assert(g.shelf.mode == SHELF_TRAVELS && g.slot == 2);
    press(X);
    assert(g.shelf.mode == SHELF_TRAVELS && g.visit.showTime);
    press(A);
    assert(g.shelf.mode == SHELF_TRAVELS && g.visit.showTime);
    press(B);
    assert(!g.shelf.mode && g.row == 2);
    readCard(&after);
    for (int i = 0; i < 16; i++)
        assert(same(start.f + i, after.f + i));
    int seconds = (int)fminf(saves * 30.f, (3 * DAY_TICKS + 6000) / 60.f);
    const Save *seen = g.shelf.traveler + 2;
    assert(seen->travels[LEDGER_SECONDS] == seconds && ledgerGuessed(seen));
    assert(seen->travels[LEDGER_SINCE] == 5 && seen->travels[LEDGER_FOES] == 2);
    assert(seen->travels[LEDGER_EARNED] - seen->travels[LEDGER_SPENT] == 31);
    assert(seen->travels[LEDGER_SPENT] >= 15);
    Save shown = *seen;
    step(&g, (Cmd){.held = A, .hit = A});
    assert(g.page == PLAY && sameLife(g.p, old));
    g.save = 1;
    flush();
    Save now;
    assert(load(2, &now) > 0 && sameLife(now, old));
    assert(!memcmp(now.travels, shown.travels, sizeof now.travels) && now.travels[LEDGER_SECONDS] == seconds);
    // The guess is made once. Later saves cannot raise it again.
    for (int i = 0; i < 30; i++)
        assert(writeSave(2, &now));
    init(&g);
    press(DOWN);
    press(DOWN);
    press(A);
    assert(g.page == PLAY && g.p.travels[LEDGER_SECONDS] == seconds);

    // Exact from here.
    int *t = g.p.travels, walked = t[LEDGER_WALKED], earned = t[LEDGER_EARNED],
        spent = t[LEDGER_SPENT], jumps = t[LEDGER_JUMPS];
    float x = g.p.x, z = g.p.z, went = 0;
    for (int i = 0; i < 600; i++) {
        step(&g, (Cmd){.x = i / 60 % 2 ? -1 : 1});
        went += dist(g.p.x - x, g.p.z - z);
        x = g.p.x;
        z = g.p.z;
    }
    assert(went > 10 && abs(t[LEDGER_WALKED] - walked - (int)went) <= 1);
    assert(t[LEDGER_SECONDS] == seconds + 10 && t[LEDGER_JUMPS] == jumps);
    press(Y);
    for (int i = 0; i < 90; i++)
        step(&g, (Cmd){0});
    assert(t[LEDGER_JUMPS] == jumps + 1);
    // A doorway or a lift home is not a walk. The pause page stops the watch.
    walked = t[LEDGER_WALKED];
    Moment was = {PLAY, FIELD, g.p.gold, g.p.x - 40, g.p.z};
    keepLedger(&g, &was);
    assert(t[LEDGER_WALKED] == walked);
    was = (Moment){PLAY, FIELD, g.p.gold - 7, g.p.x, g.p.z};
    keepLedger(&g, &was);
    was.gold = g.p.gold + 4;
    keepLedger(&g, &was);
    assert(t[LEDGER_EARNED] == earned + 7 && t[LEDGER_SPENT] == spent + 4);
    press(START);
    seconds = t[LEDGER_SECONDS];
    for (int i = 0; i < 6000; i++)
        step(&g, (Cmd){0});
    assert(g.page == PAUSE && t[LEDGER_SECONDS] <= seconds + 1);
    t[LEDGER_WALKED] = LEDGER_MAX - 3;
    tally(&g.p, LEDGER_WALKED, 90);
    assert(t[LEDGER_WALKED] == LEDGER_MAX);
    puts("PASS an older save's one guess, then distance, time, jumps and coins counted exactly");

    // Name someone who has been traveling for days.
    press(DOWN);
    press(R);
    assert(g.page == TRAVELS && !g.visit.showTime);
    press(X);
    press(Y);
    assert(g.visit.showTime && !g.pen.open);
    press(X);
    assert(!g.visit.showTime);
    press(Y);
    assert(g.pen.open);
    for (const char *c = "marigold"; *c; c++)
        typeLetter(*c);
    press(B);
    travelerName(&g.p, out);
    assert(!g.pen.open && g.page == TRAVELS && !*out && !g.save);
    press(Y);
    for (const char *c = "marigoldandthyme"; *c; c++)
        typeLetter(*c);
    press(X);
    press(Y);
    flush();
    assert(g.page == TRAVELS && load(2, &now) > 0);
    travelerName(&now, out);
    assert(!strcmp(out, "Marigoldand"));
    press(B);
    assert(g.page == PAUSE && g.row == 1);
    init(&g);
    press(DOWN);
    press(DOWN);
    press(A);
    assert(strstr(g.msg, "Welcome back, Marigoldand"));
    // And someone new.
    assert(eraseSlot(0) || !load(0, &now));
    assert(forgetSlot(0));
    init(&g);
    press(A);
    assert(g.page == CREATE);
    press(START);
    typeLetter('i');
    typeLetter('v');
    assert(g.page == CREATE && !underway(&g));
    press(START);
    travelerName(&g.p, out);
    assert(!g.pen.open && !strcmp(out, "Iv") && !g.save && g.page == CREATE);
    press(A);
    flush();
    assert(load(0, &now) > 0 && now.travels[LEDGER_SINCE] == 1 && !ledgerGuessed(&now));
    travelerName(&now, out);
    assert(!strcmp(out, "Iv"));
    puts("PASS a name for an old friend and a new one, cancel, erase and twelve letters");
}

// Another dawn, from the title page. Whatever goes wrong on the way, the
// traveler who finished is exactly who they were.
static Save finisher(void) {
    Save p = {.z = 20, .hp = 100, .gold = 321, .xp = 900, .flags = ARMED | BOSS | HATCH, .puzzle = 3, .weapon = SWORD,
              .ember = EMBER_BITS & ~SEAM_TODAY, .deep = DEEP_BITS, .coast = COAST_BITS, .city = CITY_BITS,
              .table = TABLE_BITS & ~SHARED_DAWN, .coat = 2, .hair = 1, .outfit = DAWN_COAT};
    packName("Bram", p.name);
    assert(valid(&p) && journeyDone(&p));
    return p;
}
static void clearSlots(void) {
    for (int i = 0; i < 12; i++) {
        char file[32];
        name(file, i);
        assert(!unlink(file) || errno == ENOENT);
    }
}
// A fresh press on the selected row is required, even if focus changes
// while A is coming down. Compare both banks, not just the newest traveler.
static void drift(int direction) {
    int mode = g.shelf.mode;
    assert(mode == SHELF_ERASE || mode == SHELF_LOST || mode == SHELF_SURE);
    Card before, after;
    readCard(&before);
    for (int trial = 0; trial < 3; ++trial) {
        // Enter on a chord, go away and back near the end of a hold, or
        // arrive with a level but no new edge. The stick gives only a hit.
        if (!trial)
            step(&g, (Cmd){.held = A | direction, .hit = A | direction});
        else if (trial == 1) {
            hold(A, ERASE_TICKS - 1);
            step(&g, (Cmd){.held = A, .hit = direction == UP ? DOWN : UP});
            step(&g, (Cmd){.held = A, .hit = direction});
        }
        for (int i = 0; i <= ERASE_TICKS; i++)
            step(&g, (Cmd){.held = A});
        assert(g.page == TITLE && g.shelf.mode == mode && !g.shelf.hold);
        step(&g, (Cmd){0});
    }
    readCard(&after);
    for (int i = 0; i < 16; ++i)
        assert(same(before.f + i, after.f + i));
}
static void toSure(void) {
    press(Y);
    press(A);
    assert(g.shelf.mode == SHELF_DAWN);
    press(DOWN);
    press(A);
    assert(g.shelf.mode == SHELF_SURE && !g.row);
    press(DOWN);
}
static void dawns(void) {
    failAt = readOnly = 0;
    clearSlots();
    Save old = finisher(), other = {.z = -27, .hp = 100, .gold = 7}, now;
    // Somebody who hasn't finished isn't asked.
    assert(writeSave(0, &other));
    init(&g);
    press(Y);
    assert(g.shelf.mode == SHELF_TRAVELS);
    press(A);
    assert(!g.shelf.mode && g.page == TITLE);
    // Every slot taken. It says so, and does nothing.
    assert(writeSave(1, &old) && writeSave(2, &other));
    readCard(&before);
    init(&g);
    press(DOWN);
    press(Y);
    press(A);
    assert(g.shelf.mode == SHELF_FULL && !roomForDawn(&g));
    press(UP);
    assert(g.shelf.mode == SHELF_FULL);
    press(A);
    assert(g.shelf.mode == SHELF_TRAVELS);
    press(B);
    assert(!g.shelf.mode && g.row == 1);
    readCard(&after);
    assert(!memcmp(&before, &after, sizeof before));
    // An erased traveler can still come back, so their slot is the last choice.
    assert(eraseSlot(0));
    init(&g);
    press(DOWN);
    toSure();
    assert(g.shelf.into == 0 && g.shelf.lost[0]);
    press(B);
    assert(g.shelf.mode == SHELF_DAWN);
    press(B);
    press(B);
    assert(!g.shelf.mode && g.page == TITLE);
    assert(eraseSlot(2) && forgetSlot(2));
    init(&g);
    press(DOWN);
    toSure();
    assert(g.shelf.into == 2);
    press(UP);
    drift(DOWN);
    assert(g.row == 1);
    // Let go early, wander off the row, and hold a button that was already down.
    readCard(&before);
    hold(A, ERASE_TICKS - 1);
    step(&g, (Cmd){0});
    hold(A, ERASE_TICKS / 2);
    press(UP);
    press(DOWN);
    hold(A, ERASE_TICKS - 1);
    step(&g, (Cmd){0});
    assert(g.shelf.mode == SHELF_SURE);
    press(UP);
    press(A);
    hold(DOWN, 1);
    hold(A, ERASE_TICKS * 2); // This press opens the question. It can't answer it too.
    assert(g.shelf.mode == SHELF_SURE && !g.shelf.hold);
    // Changed their mind on the very last page.
    press(DOWN);
    hold(A, ERASE_TICKS);
    assert(g.page == CREATE && g.slot == 2 && g.p.again && g.p.outfit == DAWN_COAT);
    step(&g, (Cmd){0});
    press(B);
    assert(g.page == TITLE);
    readCard(&after);
    assert(!memcmp(&before, &after, sizeof before));
    // The first save fails. Nobody is lost and nobody is half made.
    init(&g);
    press(DOWN);
    toSure();
    hold(A, ERASE_TICKS);
    step(&g, (Cmd){0});
    press(A);
    calls = 0;
    failAt = cut = 1;
    flush();
    assert(strstr(g.msg, "Save failed") && underway(&g) && !load(2, &now) && load(1, &now) > 0 && !memcmp(&now, &old, sizeof old));
    failAt = cut = 0;
    g.save = 1;
    flush();
    assert(load(2, &now) > 0 && now.again && !now.xp && !now.table && now.coat == 2);
    readCard(&after);
    for (int i = 0; i < 12; i++) // Only the empty slot has changed
        assert(i / 4 == 2 || same(before.f + i, after.f + i));
    assert(load(1, &now) > 0 && !memcmp(&now, &old, sizeof old) && lostTraveler(0, &now) && now.gold == 7);
    // A plain new journey afterwards has nothing in its pockets.
    assert(eraseSlot(2) && forgetSlot(2));
    init(&g);
    press(DOWN);
    toSure();
    hold(A, ERASE_TICKS);
    step(&g, (Cmd){0});
    press(B);
    press(DOWN);
    while (g.row != 2)
        press(DOWN);
    press(A);
    assert(g.page == CREATE && !g.p.again && !g.p.trunk && !g.p.outfit && !g.p.name[0]);
    // The finished traveler's file goes missing while the question is open.
    init(&g);
    press(DOWN);
    toSure();
    assert(eraseSlot(1));
    hold(A, ERASE_TICKS);
    assert(g.page == TITLE && !g.shelf.mode && !load(2, &now) && lostTraveler(1, &now) && !memcmp(&now, &old, sizeof old));
    puts("PASS another dawn from a full shelf, a borrowed slot, slow thumbs, a failed save and a missing friend");
}

int main(int argc, char **argv) {
    assert(argc == 2 && !chdir(argv[1]) && storage("."));
    world();
    Save p = {.z = -27, .hp = 100, .tea = 2};
    for (int i = 0; i < 3; i++) {
        p.gold = 10 + i;
        assert(writeSave(i, &p) && writeSave(i, &p));
    }
    Settings s = {0};
    init(&g);
    s = g.opt;
    s.volume = 3;
    assert(options(&s, true) && options(&s, true));
    p.gold = 20;
    assert(writeSave(1, &p));
    p.gold = 30;
    p.coat = 3;
    assert(writeSave(1, &p));

    faults("erase", eraseSlot, 30, 0, false);
    // An earlier traveler set aside from this slot makes room for the next.
    assert(eraseSlot(1) && !here() && aside() == 30);
    assert(!eraseSlot(1) && aside() == 30);
    faults("bring back", restoreSlot, 0, 30, false);
    faults("forget", forgetSlot, 0, 30, true);
    Save fresh = p;
    fresh.gold = 5;
    assert(writeSave(1, &fresh) && here() == 5);
    assert(!restoreSlot(1) && here() == 5 && aside() == 30);
    assert(eraseSlot(1) && !here() && aside() == 5);
    assert(forgetSlot(1) && !here() && !aside() && !restoreSlot(1));
    assert(writeSave(1, &p) && here() == 30);

    // A single good bank, and one damaged beside it.
    readCard(&before);
    Card one = before;
    one.f[5].n = one.f[4].n < 0 ? one.f[5].n : -1;
    writeCard(&one);
    assert(here() && eraseSlot(1) && !here() && aside() && restoreSlot(1) && here());
    // A bank written by a newer game cannot be erased from this one.
    writeCard(&before);
    assert(writeSave(1, &p));
    readCard(&before);
    Card newer = before;
    newer.f[4].bytes[4] = 90;
    writeCard(&newer);
    assert(load(1, &p) < 0 && !eraseSlot(1) && lastWriteIssue() == CARD_PROTECTED);
    readCard(&after);
    for (int i = 0; i < 16; i++)
        assert(same(newer.f + i, after.f + i));
    init(&g);
    press(DOWN);
    press(X);
    assert(g.page == TITLE && !g.shelf.mode && g.notice && strstr(g.msg, "Protected"));
    writeCard(&before);
    puts("PASS one bank, a second traveler in the same slot, and a protected file");

    // Nothing here can be done by a thumb that keeps pressing.
    init(&g);
    assert(g.page == TITLE && !g.row && g.slotState[1] > 0 && g.shelf.traveler[1].coat == 3);
    press(DOWN);
    press(X);
    assert(g.shelf.mode == SHELF_ERASE && !g.row && g.slot == 1);
    drift(DOWN);
    assert(g.row == 1 && here() == 30);
    press(UP);
    press(A);
    assert(!g.shelf.mode && g.row == 1 && here() == 30);
    press(X);
    press(B);
    assert(!g.shelf.mode && g.row == 1 && here() == 30 && g.page == TITLE);
    press(X);
    press(DOWN);
    for (int i = 0; i < 400; i++)
        press(A);
    assert(g.shelf.mode == SHELF_ERASE && here() == 30);
    hold(A, ERASE_TICKS - 1);
    assert(g.shelf.hold == ERASE_TICKS - 1);
    step(&g, (Cmd){0});
    assert(!g.shelf.hold && here() == 30);
    hold(A, ERASE_TICKS - 1);
    step(&g, (Cmd){.held = A | UP, .hit = UP});
    hold(0, 1);
    assert(!g.shelf.hold && g.row == 0 && here() == 30);
    press(B);
    // Holding A and X together from the first page cannot carry through.
    step(&g, (Cmd){.held = X | A, .hit = X});
    step(&g, (Cmd){.held = A | DOWN, .hit = DOWN});
    for (int i = 0; i < 500; i++)
        step(&g, (Cmd){.held = A});
    assert(g.shelf.mode == SHELF_ERASE && !g.shelf.hold && here() == 30);
    // A failure says so and leaves the traveler where they were.
    step(&g, (Cmd){0});
    failAt = calls = 0;
    calls = 0;
    failAt = 1;
    hold(A, ERASE_TICKS);
    failAt = 0;
    assert(g.card == CARD_IO && !g.shelf.mode && here() == 30 && g.row == 1);
    press(X);
    press(DOWN);
    hold(A, ERASE_TICKS);
    assert(!g.shelf.mode && !here() && aside() == 30 && g.shelf.lost[1] && !g.slotState[1]);
    assert(g.page == TITLE && g.row == 1 && strstr(g.msg, "X can"));
    // The held button must not start a new journey on the empty slot.
    for (int i = 0; i < 60; i++)
        step(&g, (Cmd){.held = A});
    assert(g.page == TITLE);
    step(&g, (Cmd){0});
    press(X);
    drift(UP);
    assert(g.row == 2 && !here() && aside() == 30);
    press(B);
    puts("PASS no carried A through erase or permanent removal");
    init(&g);
    assert(g.shelf.lost[1] && load(0, &p) > 0 && p.gold == 10 && load(2, &p) > 0 && p.gold == 12);
    press(DOWN);
    press(X);
    assert(g.shelf.mode == SHELF_LOST && !g.row);
    press(A);
    assert(!g.shelf.mode && here() == 30 && !aside() && g.slotState[1] > 0);
    puts("PASS taps, early release, a carried button, a failed erase and a welcome back");

    // Starting again keeps the old traveler until the new one is on the card.
    press(X);
    press(DOWN);
    hold(A, ERASE_TICKS);
    step(&g, (Cmd){0});
    press(A);
    assert(g.page == CREATE && aside() == 30);
    press(B);
    assert(g.page == TITLE && aside() == 30 && !here());
    init(&g);
    press(DOWN);
    press(A);
    assert(g.page == CREATE);
    press(A);
    assert(g.page != CREATE && g.save && aside() == 30);
    calls = 0;
    failAt = 1;
    cut = 1;
    flush();
    failAt = cut = 0;
    assert(aside() == 30);
    g.save = 1;
    flush();
    assert(!g.card && load(1, &p) > 0 && !p.gold && !aside());
    // Forgetting for good asks for the same long press.
    init(&g);
    press(X);
    press(DOWN);
    hold(A, ERASE_TICKS);
    step(&g, (Cmd){0});
    press(X);
    press(DOWN);
    press(A);
    assert(!g.shelf.mode);
    Save who;
    assert(lostTraveler(0, &who) && who.gold == 10);
    press(X);
    press(UP);
    assert(g.row == 2);
    for (int i = 0; i < 90; i++)
        press(A);
    assert(lostTraveler(0, &who));
    hold(A, ERASE_TICKS);
    assert(!lostTraveler(0, &who) && !g.slotState[0] && !g.shelf.lost[0] && !g.shelf.mode);
    puts("PASS a new journey, a failed first save and a long goodbye");

    init(&g);
    assert(!g.row);
    press(A | UP);
    assert(g.row == TRAVELERS + 1 && !g.quit && g.page == TITLE);
    press(A | B);
    assert(!g.quit && g.page == TITLE);
    press(A | DOWN);
    assert(g.page == TITLE && !g.row && !g.quit);
    step(&g, (Cmd){.held = A, .hit = DOWN | A});
    assert(g.page == TITLE && g.row == 1 && !g.shelf.mode);
    step(&g, (Cmd){.held = A});
    assert(g.page == TITLE && g.row == 1 && !g.shelf.mode);
    puts("PASS a turn moves the cursor without opening, continuing or leaving");

    // Settings from the title come back to the title, saved.
    init(&g);
    press(UP);
    assert(g.row == TRAVELERS + 1);
    press(UP);
    press(A);
    assert(g.page == OPTIONS && onCover(&g) && !underway(&g) && !g.row);
    Settings beforeTurn = g.opt;
    press(A | DOWN);
    assert(g.row == 1 && !memcmp(&beforeTurn, &g.opt, sizeof g.opt));
    press(UP);
    int mode = g.opt.mode;
    press(RIGHT);
    press(B);
    assert(g.page == TITLE && g.row == TRAVELERS && !g.shelf.settings && !g.save);
    assert(options(&s, false) && s.mode == g.opt.mode && s.mode != mode && s.volume == 3);
    readOnly = 1;
    init(&g);
    press(DOWN);
    press(DOWN);
    press(A);
    assert(g.page == TITLE && g.card == CARD_READ_ONLY && !g.quit);
    readOnly = 0;
    press(A);
    assert(g.page == PLAY && g.p.gold == 12 && underway(&g));
    press(START);
    assert(g.page == PAUSE && !g.row && !g.save);
    press(A | UP);
    assert(g.page == PAUSE && g.row == 6 && !g.save);
    press(B);
    assert(g.page == PLAY);
    Game nest = g;
    nest.page = CHOICE;
    nest.hatching = nest.row = 0;
    nest.p.flags &= ~(HATCH | COMPANION);
    int xp = nest.p.xp;
    step(&nest, (Cmd){.hit = A | DOWN, .held = A});
    step(&nest, (Cmd){.held = A});
    assert(nest.row == 1 && nest.page == CHOICE && !(nest.p.flags & HATCH));
    assert(!nest.save && nest.p.xp == xp);
    step(&nest, (Cmd){0});
    step(&nest, (Cmd){.hit = A, .held = A});
    assert(nest.page == PLAY && (nest.p.flags & HATCH) && !(nest.p.flags & COMPANION));
    assert(nest.save && nest.p.xp == xp + 25);
    puts("PASS the pause menu and Cinder both wait for a new press");
    init(&g);
    press(UP);
    press(A);
    assert(g.quit);
    puts("PASS title settings, a locked card, continuing and leaving");
    travels();
    dawns();
}
