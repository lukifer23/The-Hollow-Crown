// What a bad day does to a save.
//
//   battered FOLDER TRACE SEED EACH
//
// Plays a journey, and every time it saves something, takes a copy and spoils
// it EACH times over. Some copies are spoiled the way that a card does it: a
// piece missing, a block of nothing, half of an older save. The game must say
// no to all of those, and find the good one beside it. Others are wrong, but
// signed as if they were right. The game may say no. If it says yes, then it
// has to be a save that can be played, saved again and opened again.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game.h"
#include "savebounds.h"
#include <assert.h>
#include <fcntl.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

enum { FULL = CROWN_BANK_BYTES + 1, HEADER = 16 };
typedef struct {
    unsigned char b[FULL];
    int n;
} Bytes;
static Game g, other;
static const char *route;
static unsigned seed;
static int began, tick_, moment, attempt;
static int roll(int n) {
    seed = seed * 1664525u + 1013904223u;
    return (int)((seed >> 12) % n);
}
static void fail(const char *what) {
    printf("FAIL %s: %s. Seed %d, moment %d, copy %d, tick %d, page %d, %s at %.2f %.2f\n", route, what, began, moment, attempt, tick_, other.page,
           (unsigned)other.p.area < AREAS ? places[other.p.area].name : "nowhere", other.p.x, other.p.z);
    exit(1);
}
static bool readCommand(FILE *in, Cmd *c) { // As in replay.c
    char line[144];
    *c = (Cmd){0};
    return fgets(line, sizeof line, in) && sscanf(line, "%f %f %u %u %f %f", &c->x, &c->z, &c->held, &c->hit, &c->turn, &c->tilt) >= 4;
}
static Bytes slurp(const char *name) {
    Bytes a = {.n = 0};
    FILE *f = fopen(name, "rb");
    if (f) {
        a.n = fread(a.b, 1, FULL, f);
        fclose(f);
    }
    return a;
}
static void spill(const char *name, const Bytes *a) {
    FILE *f = fopen(name, "wb");
    assert(f && fwrite(a->b, 1, a->n, f) == (size_t)a->n && !fclose(f));
}
static uint32_t word(const Bytes *a, int at) {
    return a->b[at] | a->b[at + 1] << 8 | a->b[at + 2] << 16 | (uint32_t)a->b[at + 3] << 24;
}
static void setWord(Bytes *a, int at, uint32_t u) {
    for (int i = 0; i < 4; i++)
        a->b[at + i] = u >> (8 * i);
}
static void sign(Bytes *a) {
    uint32_t c = ~0u;
    for (int j = 0; j < a->n - 4; j++) {
        c ^= a->b[j];
        for (int i = 0; i < 8; i++)
            c = (c >> 1) ^ ((0u - (c & 1)) & 0xedb88320u);
    }
    setWord(a, a->n - 4, ~c);
}
static bool same(const Bytes *a, const Bytes *b) {
    return a->n == b->n && !memcmp(a->b, b->b, a->n);
}
// What cards do. True if it's really different
static bool byAccident(Bytes *a, const Bytes *good, const Bytes *older) {
    *a = *good;
    int at = roll(good->n), much = 1 + roll(good->n - at);
    switch (roll(6)) {
    case 0:
        a->n = roll(good->n);
        break;
    case 1:
        memset(a->b + at, 0, much);
        break;
    case 2:
        memset(a->b + at, 0xff, much);
        break;
    case 3: // The end of one and the beginning of another
        if (older->n)
            memcpy(a->b + at, older->b + at, older->n > at + much ? much : older->n > at ? older->n - at : 0);
        break;
    case 4:
        for (int i = 0; i < much; i++)
            a->b[at + i] = roll(256);
        break;
    default:
        a->b[at] ^= 1 << roll(8);
    }
    return !same(a, good) && !same(a, older); // All of an older one is a perfectly good save
}
// Wrong, and signed
static void onPurpose(Bytes *a, const Bytes *good) {
    *a = *good;
    int words = (good->n - HEADER - 4) / 4;
    for (int k = 1 + roll(3); k--;) {
        int at = HEADER + 4 * roll(words);
        uint32_t u = word(a, at);
        switch (roll(7)) {
        case 0:
            u ^= 1u << roll(32);
            break;
        case 1:
            u ^= 1u << roll(6);
            break;
        case 2:
            u++;
            break;
        case 3:
            u--;
            break;
        case 4:
            u = 0;
            break;
        case 5:
            u = word(a, HEADER + 4 * roll(words));
            break;
        default:
            u = (uint32_t)roll(1 << 20) << 12 ^ (uint32_t)roll(1 << 20);
        }
        setWord(a, at, u);
    }
    if (!roll(5) && a->n > 700) { // A pair gone, from the end where they're kept
        int at = a->n - 4 - 8 * (1 + roll(20));
        memmove(a->b + at, a->b + at + 8, a->n - at - 8);
        a->n -= 8;
    }
    sign(a);
}
static void sound(void) {
    if (!isfinite(other.p.x) || !isfinite(other.p.z) || !isfinite(other.y))
        fail("nowhere at all");
    if (other.page <= CREATE)
        return;
    Save s = safeProfile(&other);
    if (!valid(&s))
        fail("this can't be saved");
}
static void playIt(Save p) {
    static const unsigned face[] = {A, A, A, A, B, B, X, Y, L, R, SPRINT, UP, DOWN, LEFT, RIGHT, START, SELECT};
    init(&other);
    resume(&other, p);
    sound();
    for (int i = 0; i < 420; i++) {
        unsigned hit = roll(10) ? 0 : face[roll(COUNT(face))];
        step(&other, (Cmd){.x = sinf(i / 60), .z = cosf(i / 60), .hit = hit, .held = hit});
        other.save = other.quit = 0;
        if (i % 60 == 59)
            sound();
    }
    for (int i = 0; i < 60 && other.page > CREATE; i++) {
        static const unsigned open[] = {B, B, START, R, R, R, R, B, SELECT, B};
        unsigned hit = open[i % COUNT(open)];
        for (int k = 0; k < 8; k++)
            step(&other, (Cmd){.hit = k ? 0 : hit, .held = k ? 0 : hit});
        other.save = other.quit = 0;
    }
    sound();
    if (other.page <= CREATE)
        return;
    Save s = safeProfile(&other);
    if (!writeSave(0, &s))
        fail("it wouldn't save");
    Save back;
    if (load(0, &back) <= 0)
        fail("it doesn't load");
}
// A checked opening is useful only to the next route in this invocation.
// The driver compares complete command lines. Also require the exact bank,
// draw sequence and tick at *every* shared save, starting at the first.
// That includes the older bank used for torn writes. The totals and next
// draw depend on which damaged copies the game opened and played.
typedef struct {
    int tick, number, each, bytes;
    unsigned before, after;
    int spoiled, refused, played;
} Result;

static Result next(FILE *in) {
    Result r;
    if (fread(&r, sizeof r, 1, in) != 1)
        fail("missing opening result");
    return r;
}

// The short test (8 copies, seed 1) and the release test damage the same
// clean saves. Keep their files, draws, results and opening proofs separate.
// Neither experiment steps the traveler that supplies those saves.
typedef struct {
    int start, each;
    unsigned draw;
    int spoiled, refused, opened;
    FILE *prior, *log;
    Result used;
    bool fixed;
} Series;

static bool begin(Series *s, int start, int each, int shared, bool report, bool fixed) {
    *s = (Series){.start = start, .each = each, .draw = start * 7919u + 23, .fixed = fixed};
    if (shared)
        s->prior = fopen(fixed ? "opening-fixed" : "opening", "rb");
    if (report)
        s->log = fopen(fixed ? "checked-fixed" : "checked", "wbx");
    return each > 0 && (!shared || s->prior) && (!report || s->log);
}

static void tryCopies(Series *s, int shared, const Save *clean, const Bytes *current, const Bytes *previous) {
    const char *bank0 = s->fixed ? "fixed/dawn-0-0.save" : "bad/dawn-0-0.save";
    const char *bank1 = s->fixed ? "fixed/dawn-0-1.save" : "bad/dawn-0-1.save";
    if (s->fixed)
        assert(storage("fixed"));
    seed = s->draw;
    began = s->start;
    attempt = 0;
    Bytes a;
    unsigned before = seed;
    if (tick_ <= shared) {
        s->used = next(s->prior);
        Bytes check = {.n = current->n};
        if (s->used.tick != tick_ || s->used.number != moment || s->used.each != s->each ||
            s->used.before != seed || s->used.bytes != current->n ||
            fread(check.b, 1, check.n, s->prior) != (size_t)check.n || !same(&check, current))
            fail("different save on a shared opening");
        s->spoiled = s->used.spoiled;
        s->refused = s->used.refused;
        s->opened = s->used.played;
        seed = s->used.after;
    }
    for (attempt = 0; tick_ > shared && attempt < s->each; attempt++) {
        Save got;
        if (byAccident(&a, current, previous)) {
            s->spoiled++;
            spill(bank1, &a), unlink(bank0);
            if (load(0, &got) > 0)
                fail("a spoiled save opened as if nothing had happened");
            // With a good one beside it, nothing's lost
            Bytes earlier = *current;
            setWord(&earlier, 12, 7), sign(&earlier);
            spill(bank0, &earlier);
            int how = load(0, &got);
            if (how > 0 && memcmp(&got, clean, sizeof got))
                fail("the wrong save opened");
            if (how <= 0 && a.n >= HEADER && a.n <= CROWN_BANK_BYTES && word(&a, 4) == word(current, 4))
                fail("the good save beside it didn't open");
        }
        onPurpose(&a, current);
        spill(bank1, &a), unlink(bank0);
        if (load(0, &got) <= 0) {
            s->refused++;
            continue;
        }
        s->opened++;
        if (!valid(&got))
            fail("it opened, and it isn't right");
        playIt(got);
    }
    if (s->log) {
        Result r = {tick_, moment, s->each, current->n, before, seed, s->spoiled, s->refused, s->opened};
        if (fwrite(&r, sizeof r, 1, s->log) != 1 ||
            fwrite(current->b, 1, current->n, s->log) != (size_t)current->n)
            fail("could not record checked save");
    }
    s->draw = seed;
}

static void finish(Series *s, int shared) {
    began = s->start;
    if (s->prior && (next(s->prior).tick <= shared || fclose(s->prior)))
        fail("extra save on a shared opening");
    const char *label = s->fixed ? "fixed " : "";
    if (s->log) {
        Result end = {.tick = tick_ + 1};
        if (fwrite(&end, sizeof end, 1, s->log) != 1 || fclose(s->log))
            fail("could not close checked saves");
        printf("%sshared %d moments, %d spoiled, %d refused and %d played\n",
               label, s->used.number, s->used.spoiled, s->used.refused, s->used.played);
    }
    printf("%sPASS %s, %d moments, %d spoiled, %d forged: %d refused and %d played\n",
           label, route, moment, s->spoiled, s->refused + s->opened, s->refused, s->opened);
}

int main(int argc, char **argv) {
    bool paired = argc == 8 && !strcmp(argv[7], "--with-default"), report = argc >= 7;
    if (argc != 5 && argc != 7 && !paired)
        return 2;
    route = strrchr(argv[2], '/') ? strrchr(argv[2], '/') + 1 : argv[2];
    began = atoi(argv[3]);
    int shared = report ? atoi(argv[5]) : 0;
    int length = report ? atoi(argv[6]) : 0;
    Series batch, fixed;
    FILE *in = fopen(argv[2], "r");
    if (!in || chdir(argv[1]) || mkdir("real", 0700) || mkdir("bad", 0700) || !storage("real"))
        return 2;
    if (shared < 0 || length < shared || !begin(&batch, began, atoi(argv[4]), shared, report, false))
        return 2;
    if (paired && (began < 2 || mkdir("fixed", 0700) || !begin(&fixed, 1, 8, shared, true, true)))
        return 2;
    world();
    init(&g);
    Cmd c;
    int last = 0;
    Bytes older = {.n = 0};
    while (readCommand(in, &c)) {
        step(&g, c);
        bool news = g.save == 1;
        if (g.save)
            finishSave(&g);
        tick_++;
        if (!news || g.page <= CREATE || (last && tick_ - last < 90))
            continue;
        last = tick_, moment++;
        Save now;
        if (load(g.slot, &now) <= 0)
            fail("a good save doesn't load");
        // Whichever one that is, on its own, as the first traveler
        assert(storage("bad"));
        unlink("bad/dawn-0-0.save"), unlink("bad/dawn-0-1.save");
        assert(writeSave(0, &now));
        Bytes good = slurp("bad/dawn-0-1.save");
        assert(good.n > HEADER && good.n < FULL);
        tryCopies(&batch, shared, &now, &good, &older);
        if (paired)
            tryCopies(&fixed, shared, &now, &good, &older);
        began = batch.start;
        older = good;
        assert(storage("real"));
    }
    if (ferror(in) || !feof(in) || (report && tick_ != length))
        fail("incomplete replay");
    fclose(in);
    finish(&batch, shared);
    if (paired)
        finish(&fixed, shared);
}
