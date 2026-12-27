// Developer-only. Time the actual calls in the ordinary renderer, including
// time spent blocked in a driver call. Never force GPU completion here.
// Usage: fieldprobe report first samples stride --bench file --trace file --frames n ...
#include "dungeon.h"
#include "gl.h"
#include "rig.h"
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef struct {
    Uint64 ticks;
    int vertices;
} Work;

typedef struct {
    Work traveler, pets, party, wildlife, march, road;
    Uint64 setup, build, contacts, moving, fixed, country, ui, total;
    int number, immediate, submitted, fixedTris, area, page;
    long current;
} Sample;

static int first, stride, capacity, nextSample, picture, statm = -1;
static long pageSize;
static Sample *rows, *row;
static Uint64 entered, ready;

static long resident(void) {
    char line[128];
    if (statm < 0 || pageSize <= 0)
        return -1;
    ssize_t n = pread(statm, line, sizeof line - 1, 0);
    if (n <= 0)
        return -1;
    line[n] = '\0';
    unsigned long pages;
    if (sscanf(line, "%*u %lu", &pages) != 1)
        return -1;
    return (long)((Uint64)pages * pageSize / 1024);
}

static Uint64 stamp(void) {
    return SDL_GetPerformanceCounter();
}

// These groups are inside scene. Count generated vertices separately
// from triangles that actually made it as far as the driver.
#define GROUP(member, call)                                                                        \
    do {                                                                                           \
        if (!row) {                                                                                \
            call;                                                                                  \
            return;                                                                                \
        }                                                                                          \
        int begin = nv;                                                                            \
        Uint64 start = stamp();                                                                    \
        call;                                                                                      \
        row->member.ticks += stamp() - start;                                                      \
        row->member.vertices += nv - begin;                                                        \
    } while (0)

void fieldTraveler(const Game *g, V feet, float angle) {
    GROUP(traveler, traveler(g, feet, angle));
}
void fieldPets(const Game *g, float face, bool riding) {
    GROUP(pets, petsAlong(g, face, riding));
}
void fieldParty(const Game *g, V feet, float face) {
    GROUP(party, setAlong(g, feet, face));
}
void fieldWildlife(const Game *g) {
    GROUP(wildlife, showWildlife(g));
}
void fieldMarch(const Game *g) {
    GROUP(march, marchScene(g));
}
void fieldRoad(const Game *g) {
    GROUP(road, roadLife(g));
}

void fieldScene(Game *g) {
    Uint64 start = stamp();
    scene(g);
    if (row) {
        row->setup = start - entered;
        row->build = stamp() - start;
        row->immediate = nv;
    }
}
int fieldContacts(void) {
    Uint64 start = stamp();
    int solid = finishContacts();
    ready = stamp();
    if (row)
        row->contacts = ready - start;
    return solid;
}
void fieldFixed(const Game *g, int area, GLuint soil, GLuint world, const Frustum *f) {
    Uint64 start = stamp();
    int before = stats.tris;
    staticGeometry(g, area, soil, world, f);
    if (row) {
        if (ready)
            row->moving = start - ready;
        row->fixed = stamp() - start;
        row->fixedTris = stats.tris - before;
    }
}
void fieldCountry(GLuint meadow, GLuint world, const Frustum *f) {
    Uint64 start = stamp();
    drawCountry(meadow, world, f);
    if (row)
        row->country = stamp() - start;
}
void fieldHud(Game *g) {
    Uint64 start = stamp();
    hud(g);
    if (row)
        row->ui += stamp() - start;
}

bool fieldDraw(Game *g) {
    int i = picture++;
    if (i < first || (i - first) % stride || nextSample == capacity)
        return frame(g);
    row = &rows[nextSample++];
    row->number = i;
    row->area = g->p.area;
    row->page = g->page;
    // One read per sampled frame. Only the current process on Linux.
    // Keep it outside the timed stages. The normal benchmark still
    // includes that read and the probes in its draw and frame times.
    row->current = resident();
    ready = 0;
    entered = stamp();
    bool ok = frame(g);
    row->total = stamp() - entered;
    row->submitted = stats.movingTris;
    row = NULL;
    return ok;
}

static int number(const char *s) {
    char *end;
    errno = 0;
    long n = strtol(s, &end, 10);
    return *s && !*end && !errno && n >= 0 && n <= INT_MAX ? (int)n : -1;
}

static bool report(FILE *out, double ms) {
    fputs("frame,area,page,resident_kib,frame_call_ms,setup_ms,scene_ms,contacts_ms,opaque_ms,"
          "fixed_ms,country_ms,hud_ms,scene_vertices,moving_tris,fixed_tris,"
          "traveler_ms,traveler_vertices,pets_ms,pets_vertices,party_ms,party_vertices,"
          "wildlife_ms,wildlife_vertices,march_ms,march_vertices,road_ms,road_vertices\n",
          out);
    for (int i = 0; i < nextSample; i++) {
        const Sample *s = &rows[i];
        fprintf(out, "%d,%d,%d,%ld,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%d,%d", s->number,
                s->area, s->page, s->current, ms * s->total, ms * s->setup, ms * s->build,
                ms * s->contacts, ms * s->moving, ms * s->fixed, ms * s->country, ms * s->ui,
                s->immediate, s->submitted, s->fixedTris);
        const Work groups[] = {s->traveler, s->pets, s->party, s->wildlife, s->march, s->road};
        for (int j = 0; j < COUNT(groups); j++)
            fprintf(out, ",%.4f,%d", ms * groups[j].ticks, groups[j].vertices);
        fputc('\n', out);
    }
    return !ferror(out);
}

int fieldMain(int argc, char **argv);
int main(int argc, char **argv) {
    if (argc < 11 || strcmp(argv[5], "--bench") || strcmp(argv[7], "--trace") ||
        strcmp(argv[9], "--frames") || !strcmp(argv[1], argv[6]) || !strcmp(argv[1], argv[8]))
        return 2;
    first = number(argv[2]);
    capacity = number(argv[3]);
    stride = number(argv[4]);
    int frames = number(argv[10]);
    if (first < 0 || capacity < 1 || capacity > 8192 || stride < 1 || frames <= first ||
        (capacity - 1) > (frames - 1 - first) / stride)
        return 2;
    FILE *out = fopen(argv[1], "wx");
    if (!out)
        return 2;
    size_t bytes = (size_t)capacity * sizeof *rows;
    rows = malloc(bytes);
    if (!rows) {
        fclose(out);
        return 2;
    }
    // Fault in the bounded buffer before play so filling a long report
    // doesn't masquerade as growth in the game.
    memset(rows, 0, bytes);
    for (size_t i = 0; i < bytes; i += 1024)
        ((volatile unsigned char *)rows)[i] = 0;
    statm = open("/proc/self/statm", O_RDONLY | O_CLOEXEC);
    pageSize = sysconf(_SC_PAGESIZE);
    double ms = 1000. / SDL_GetPerformanceFrequency();
    argv[4] = argv[0];
    int result = fieldMain(argc - 4, argv + 4);
    if (statm >= 0)
        close(statm);
    if (!result && (picture != frames || nextSample != capacity || !report(out, ms)))
        result = 3;
    if (fclose(out))
        result = 3;
    if (!result)
        printf("Field probe %d samples, %zu bytes reserved\n", nextSample, bytes);
    free(rows);
    return result;
}
