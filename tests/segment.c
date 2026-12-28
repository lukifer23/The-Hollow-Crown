// Generate an isolated late-game check from a *real* return to the title.
// No invented inventory, progress flags, setting adjustments or player data.
// Run in a fresh directory with tools/segment.py.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "platform.h"
#include "savebounds.h"
#include <assert.h>
#include <errno.h>
#include <stdlib.h>
#include <sys/stat.h>

typedef struct {
    unsigned char bytes[CROWN_BANK_BYTES + 1];
    size_t n;
} Copy;

static void bankPath(char path[80], const char *where, int index) {
    snprintf(path, 80, "%s/dawn-%d-%d.save", where, index / 2, index % 2);
}

static void readBanks(const char *where, Copy banks[2 * TRAVELERS]) {
    for (int i = 0; i < 2 * TRAVELERS; i++) {
        char path[80];
        bankPath(path, where, i);
        FILE *f = fopen(path, "rb");
        if (!f) {
            assert(errno == ENOENT);
            banks[i].n = 0;
            continue;
        }
        Copy *b = &banks[i];
        b->n = fread(b->bytes, 1, sizeof b->bytes, f);
        assert(b->n && b->n < sizeof b->bytes && feof(f) && !ferror(f));
        assert(!fclose(f));
    }
}

static void copyBanks(const char *where, const Copy banks[2 * TRAVELERS]) {
    assert(!mkdir(where, 0700));
    for (int i = 0; i < 2 * TRAVELERS; i++) {
        if (!banks[i].n)
            continue;
        char path[80];
        bankPath(path, where, i);
        FILE *f = fopen(path, "wbx");
        assert(f && fwrite(banks[i].bytes, 1, banks[i].n, f) == banks[i].n);
        assert(!fclose(f));
    }
}

static Game g;
static void play(Cmd c) {
    step(&g, c);
    if (g.save) {
        finishSave(&g);
        assert(g.card == CARD_OK);
    }
}

// One ordinary suffix, or up to eight limit:end windows sharing a single
// verified journey. Each window starts at a real return to title and ends
// just before frame end. Never use a short window as full-route evidence.
enum { WINDOWS = 8 };
typedef struct {
    long limit, cut, end, offset;
    Copy seed[2 * TRAVELERS], expected[2 * TRAVELERS];
    Save atEnd;
    int tick, pose, page;
} Window;
static Window windows[WINDOWS];

static bool parse(Window *w, const char *s, bool shortRun) {
    char *end;
    errno = 0;
    w->limit = strtol(s, &end, 10);
    if (errno || w->limit <= 0)
        return false;
    if (!shortRun)
        return !*end;
    if (*end != ':')
        return false;
    w->end = strtol(end + 1, &end, 10);
    return !errno && !*end && w->end > w->limit;
}
static void witness(Window *w) {
    readBanks("whole", w->expected);
    memcpy(&w->atEnd, &g.p, sizeof g.p);
    w->tick = g.tick;
    w->pose = g.poseTime;
    w->page = g.page;
}
static int replay(FILE *commands, Window *w, int index, const char *route) {
    char seed[24] = "seed", part[24] = "part";
    if (index >= 0) {
        snprintf(seed, sizeof seed, "seed-%d", index);
        snprintf(part, sizeof part, "part-%d", index);
    }
    copyBanks(seed, w->seed);
    copyBanks(part, w->seed);
    assert(storage(part) && !fseek(commands, w->offset, SEEK_SET));
    init(&g);
    Cmd c;
    for (long frame = w->cut; frame < w->end; frame++) {
        for (int i = 0; i < 2; ++i) {
            assert(readCommand(commands, &c));
            play(c);
        }
    }
    if (index < 0) {
        assert(!readCommand(commands, &c) && feof(commands) && !ferror(commands));
        assert(verifyRun(&g, route));
    } else if (memcmp(&w->atEnd, &g.p, sizeof g.p) || g.page != w->page ||
               g.tick != w->tick || g.poseTime != w->pose) {
        fputs("Different traveler, page or clock at the sample boundary.\n", stderr);
        return 4;
    }
    static Copy actual[2 * TRAVELERS];
    readBanks(part, actual);
    for (int i = 0; i < 2 * TRAVELERS; i++) {
        if (w->expected[i].n != actual[i].n ||
            memcmp(w->expected[i].bytes, actual[i].bytes, w->expected[i].n)) {
            fputs("The final records differ. Use the full journey.\n", stderr);
            return 4;
        }
    }
    return 0;
}
int main(int argc, char **argv) {
    int count = argc - 3;
    if (count < 1 || count > WINDOWS)
        return 2;
    bool shortRun = strchr(argv[3], ':') != NULL;
    if (count > 1 && !shortRun)
        return 2;
    for (int i = 0; i < count; i++)
        if (!parse(&windows[i], argv[3 + i], shortRun))
            return 2;
    FILE *commands = fopen(argv[1], "r");
    const char *route = argv[2];
    if (!commands || mkdir("whole", 0700) || !storage("whole"))
        return 2;
    world();
    init(&g);
    Cmd c;
    long tick = 0;
    bool played = false;
    while (readCommand(commands, &c)) {
        play(c);
        tick++;
        if (g.page == PLAY)
            played = true;
        if (tick % 2)
            continue;
        long frame = tick / 2;
        if (played && g.page == TITLE) {
            Window *snapshot = NULL;
            for (int i = 0; i < count; ++i) {
                Window *w = &windows[i];
                if (frame <= w->limit) {
                    w->cut = frame;
                    if (!snapshot) {
                        w->offset = ftell(commands);
                        readBanks("whole", w->seed);
                        snapshot = w;
                    } else {
                        w->offset = snapshot->offset;
                        memcpy(w->seed, snapshot->seed, sizeof w->seed);
                    }
                }
            }
            played = false;
        }
        if (shortRun)
            for (int i = 0; i < count; ++i)
                if (frame == windows[i].end)
                    witness(&windows[i]);
    }
    assert(feof(commands) && !ferror(commands) && !(tick % 2) && verifyRun(&g, route));
    if (!shortRun) {
        windows[0].end = tick / 2;
        witness(windows);
    }
    for (int i = 0; i < count; i++) {
        Window *w = &windows[i];
        if (!w->cut || w->offset < 0 || w->cut >= w->end || w->end > tick / 2) {
            fputs("No usable return to title or end frame. Use the full journey.\n", stderr);
            return 3;
        }
        int status = replay(commands, w, shortRun ? i : -1, route);
        if (status)
            return status;
    }
    assert(!fclose(commands));
    for (int i = 0; i < count; i++) {
        Window *w = &windows[i];
        printf("%ld %ld %ld\n", w->cut, w->end - w->cut, w->offset);
    }
    return 0;
}
