#ifdef NDEBUG
#undef NDEBUG
#endif
// An opt-in instrumented copy of the SDL replay runner. The ordinary program
// does not link this file. It only runs fixed traces in mkdtemp profiles.
// Keep timings on the main thread and write one row per actual save request,
// even if two requests land between the same pair of presentations.
#include "platform.h"
#include "savebounds.h"
#include "mixer.h"
#include <SDL.h>
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <stdarg.h>
#include <time.h>
#include <unistd.h>

static int64_t now(void) {
    int error = errno;
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    errno = error;
    return (int64_t)t.tv_sec * 1000000000 + t.tv_nsec;
}
static double ms(int64_t n) {
    return n * .000001;
}
typedef struct {
    int tick, page, area, mode, slot, bytes, same, ok;
    const char *trigger;
    unsigned rev;
    int64_t input, start, index, snapshot, persist, board, total;
    int64_t files, encode, create, write, sync, rename, directory, close;
} Event;
static Event events[2], *event;
static int tick, count, pending = -1;
static int64_t entered, readStart, writeStart;
static int page, area;
static FILE *logFile;
static unsigned char prior[TRAVELERS][CROWN_BANK_BYTES], attempt[CROWN_BANK_BYTES];
static int length[TRAVELERS];

void probe_step(Game *g, Cmd c) {
    page = g->page;
    area = g->p.area;
    entered = now();
    tick++;
    step(g, c);
}
void probe_finishSave(Game *g) {
    assert(!event && count < COUNT(events) && tick > 0);
    event = events + count++;
    *event = (Event){.tick = tick - 1, .input = entered, .page = page, .area = area,
                     .mode = g->save, .slot = g->slot, .start = now()};
    event->trigger = g->save == 2 ? "title" : g->save == 3 ? "manual" :
                     area != g->p.area ? "travel" : page != g->page ? "page" :
                     page == PLAY ? "field" : "activity";
    finishSave(g);
    event->total = now() - event->start;
    event = NULL;
}
void probe_indexBook(Game *g, bool opening) {
    int64_t t = event ? now() : 0;
    indexBook(g, opening);
    if (event)
        event->index += now() - t;
}
Save probe_safeProfile(const Game *g) {
    int64_t t = event ? now() : 0;
    Save p = safeProfile(g);
    if (event)
        event->snapshot += now() - t;
    return p;
}
BoardNews probe_boardNews(const Save *p) {
    int64_t t = event ? now() : 0;
    BoardNews n = boardNews(p);
    if (event)
        event->board += now() - t;
    return n;
}
bool probe_writeSave(int slot, const Save *p) {
    if (!event)
        return writeSave(slot, p);
    assert((unsigned)slot < TRAVELERS);
    writeStart = now();
    bool ok = writeSave(slot, p);
    event->persist = now() - writeStart;
    writeStart = 0;
    event->ok = ok;
    if (ok) {
        int n = event->bytes;
        assert(n >= 20 && n <= CROWN_BANK_BYTES);
        // Ignore only the generation (bytes 12..15) and its trailing CRC.
        event->same = length[slot] == n && !memcmp(prior[slot], attempt, 12) &&
                      !memcmp(prior[slot] + 16, attempt + 16, n - 20);
        memcpy(prior[slot], attempt, n);
        length[slot] = n;
    }
    return ok;
}
int probe_unlinkat(int fd, const char *name, int flags) {
    int64_t t = writeStart ? now() : 0;
    if (writeStart) // Both banks read, new record encoded and checked in memory.
        event->encode = t - writeStart - event->files;
    int rc = unlinkat(fd, name, flags);
    if (writeStart)
        event->create += now() - t;
    return rc;
}
int probe_openat(int dir, const char *name, int flags, ...) {
    mode_t mode = 0;
    if (flags & O_CREAT) {
        va_list ap;
        va_start(ap, flags);
        mode = va_arg(ap, int);
        va_end(ap);
    }
    int64_t t = writeStart ? now() : 0;
    int fd = openat(dir, name, flags, mode);
    if (writeStart) {
        if (flags & O_CREAT) {
            event->create += now() - t;
            pending = fd;
        } else if (fd < 0)
            event->files += now() - t;
        else
            readStart = t;
    }
    return fd;
}
int probe_close(int fd) {
    int64_t t = writeStart ? now() : 0;
    int rc = close(fd);
    if (writeStart) {
        if (fd == pending) {
            event->close += now() - t;
            pending = -1;
        } else if (readStart) {
            event->files += now() - readStart;
            readStart = 0;
        }
    }
    return rc;
}
ssize_t probe_write(int fd, const void *buf, size_t n) {
    int64_t t = writeStart ? now() : 0;
    ssize_t rc = write(fd, buf, n);
    if (writeStart && fd == pending) {
        event->write += now() - t;
        assert(n <= sizeof attempt && n >= 20);
        memcpy(attempt, buf, n);
        event->bytes = rc > 0 ? (int)rc : 0;
        event->rev = attempt[12] | attempt[13] << 8 | attempt[14] << 16 |
                     (uint32_t)attempt[15] << 24;
    }
    return rc;
}
int probe_fsync(int fd) {
    int64_t t = writeStart ? now() : 0;
    int rc = fsync(fd);
    if (writeStart) {
        if (fd == pending)
            event->sync += now() - t;
        else
            event->directory += now() - t;
    }
    return rc;
}
int probe_renameat(int a, const char *b, int c, const char *d) {
    int64_t t = writeStart ? now() : 0;
    int rc = renameat(a,b,c,d);
    if (writeStart)
        event->rename += now() - t;
    return rc;
}

void probe_SDL_GL_SwapWindow(SDL_Window *window) {
    SDL_GL_SwapWindow(window);
    if (!count)
        return;
    int64_t end = now();
    for (int i = 0; i < count; i++) {
        Event e = events[i];
        fprintf(logFile, "%d,%d,%d,%d,%s,%d,%d,%u,%d,%d,%d,"
                "%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,%.5f,"
                "%.5f,%.5f,%.5f,%.5f,%.5f,%.5f\n",
                e.tick / 2, e.tick, e.page, e.area, e.trigger, e.mode, e.slot,
                e.rev, e.bytes, e.same, e.ok, ms(e.total), ms(e.index),
                ms(e.snapshot), ms(e.persist), ms(e.files), ms(e.encode),
                ms(e.create), ms(e.write), ms(e.sync), ms(e.close), ms(e.rename),
                ms(e.directory), ms(e.board), ms(e.start - e.input), ms(end - e.input));
    }
    count = 0;
}

// Only the audio callback updates these. Read them after the device has
// closed. A delayed callback is a clue, not proof of audible dropout.
static int64_t lastMix, maxMix, maxGap;
static unsigned mixes, late;
void probe_mixFrames(Mixer *m, int16_t *out, unsigned frames) {
    int64_t t = now();
    if (mixes++) {
        int64_t gap = t - lastMix;
        if (gap > maxGap)
            maxGap = gap;
        late += gap > (int64_t)frames * 1500000000 / MIX_HZ;
    }
    lastMix = t;
    mixFrames(m, out, frames);
    int64_t elapsed = now() - t;
    if (elapsed > maxMix)
        maxMix = elapsed;
}

int replayMain(int argc, char **argv);
int main(int argc, char **argv) {
    // A verified return to the title can start a diagnostic run too.
    // The ordinary benchmark copies this seed into fresh scratch storage.
    int at = 7;
    bool tekko = at < argc && !strcmp(argv[at],"--tekko");
    if (tekko)
        ++at;
    const char *seed = NULL;
    if (at + 1 < argc && !strcmp(argv[at],"--seed")) {
        seed = argv[at+1];
        at += 2;
    }
    if (at != argc || (seed && !*seed)) {
        fprintf(stderr,"usage: saveprobe saves.csv frames.csv trace.txt frames verify-name width [--tekko] [--seed folder]\n");
        return 2;
    }
    char verify[128];
    if (snprintf(verify,sizeof verify,"--verify-%s",argv[5]) >= (int)sizeof verify)
        return 2;
    char *args[15] = {argv[0], "--bench", argv[2], "--trace", argv[3], "--frames",
                      argv[4], verify, "--width", argv[6], tekko ? "--tekko" : "--hidden"};
    int n = 11;
    if (tekko)
        args[n++] = "--card-test";
    if (seed) {
        args[n++] = "--seed";
        args[n++] = argv[at-1];
    }
    logFile = fopen(argv[1], "wx");
    if (!logFile)
        return 2;
    fprintf(logFile,"frame,tick,page,area,trigger,mode,slot,revision,bytes,unchanged,ok,"
                    "total,index,snapshot,persist,bank_reads,codec,create,write,file_sync,"
                    "close,rename,dir_sync,board,step_to_save,step_to_swap\n");
    int rc = replayMain(n, args);
    int failed = ferror(logFile);
    if (fclose(logFile) || failed || count)
        return 4;
    fprintf(stderr, "Audio callbacks %u, late %u, maximum interval %.3f ms, maximum mix %.3f ms\n",
            mixes, late, ms(maxGap), ms(maxMix));
    return rc;
}
