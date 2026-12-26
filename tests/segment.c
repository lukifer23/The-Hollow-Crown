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

int main(int argc, char **argv) {
    if (argc != 4)
        return 2;
    FILE *commands = fopen(argv[1], "r");
    const char *route = argv[2];
    long limit = strtol(argv[3], NULL, 10);
    if (!commands || limit < 1 || mkdir("whole", 0700) || !storage("whole"))
        return 2;
    world();
    init(&g);
    Cmd c;
    long tick = 0, cut = 0, offset = -1;
    bool played = false;
    static Copy seed[2 * TRAVELERS], expected[2 * TRAVELERS], actual[2 * TRAVELERS];
    while (readCommand(commands, &c)) {
        play(c);
        tick++;
        if (g.page == PLAY)
            played = true;
        if (played && g.page == TITLE && !(tick % 2) && tick / 2 <= limit) {
            cut = tick;
            offset = ftell(commands);
            readBanks("whole", seed);
            played = false;
        }
    }
    assert(feof(commands) && !ferror(commands) && !(tick % 2) && verifyRun(&g, route));
    if (!cut || offset < 0 || cut == tick) {
        fputs("No usable return to title before the marker. Use the full journey.\n", stderr);
        return 3;
    }
    readBanks("whole", expected);
    copyBanks("seed", seed);
    copyBanks("part", seed);
    assert(storage("part") && !fseek(commands, offset, SEEK_SET));
    init(&g);
    long rest = 0;
    while (readCommand(commands, &c)) {
        play(c);
        rest++;
    }
    assert(feof(commands) && !ferror(commands) && !fclose(commands));
    assert(rest + cut == tick && verifyRun(&g, route));
    readBanks("part", actual);
    for (int i = 0; i < 2 * TRAVELERS; i++) {
        if (expected[i].n != actual[i].n ||
            memcmp(expected[i].bytes, actual[i].bytes, expected[i].n)) {
            fputs("The final records differ. Use the full journey.\n", stderr);
            return 4;
        }
    }
    printf("%ld %ld %ld\n", cut / 2, rest / 2, offset);
    return 0;
}
