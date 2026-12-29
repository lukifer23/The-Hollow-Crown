// Developer-only. Time the actual calls in the ordinary renderer, including
// time spent blocked in a driver call. Never force GPU completion here.
// Usage: fieldprobe report first samples stride --bench file --trace file --frames n ...
// Append --omit villagers|pets|party|wildlife|march|road for one controlled
// comparison. Suppress only the named drawing call, including on unsampled
// frames. The simulation, camera, prompts and presentation stay in place.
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
    Work traveler, pets, party, wildlife, march, road, villagers, outfit;
    float x, z, yaw, pitch;
    int tick, pose, day, clock, xp, gold, people;
    unsigned active;
    Uint64 setup, build, contacts, moving, fixed, country, ui, total;
    int number, immediate, submitted, fixedTris, area, page;
    long current;
} Sample;

enum Layer { ALL_LAYERS, NO_VILLAGERS, NO_PETS, NO_PARTY, NO_WILDLIFE, NO_MARCH, NO_ROAD };
static const char *const layer[] = {
    [ALL_LAYERS] = "all", [NO_VILLAGERS] = "villagers", [NO_PETS] = "pets",
    [NO_PARTY] = "party", [NO_WILDLIFE] = "wildlife", [NO_MARCH] = "march", [NO_ROAD] = "road"
};
static int omit;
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
void fieldVillager(const Game *g, int id, V feet, float angle, float distance, bool draw) {
    if (row)
        row->people++;
    if (omit == NO_VILLAGERS)
        return;
    GROUP(villagers, passingVillager(g, id, feet, angle, distance, draw));
}
void fieldPets(const Game *g, float face, bool riding) {
    if (omit == NO_PETS)
        return;
    GROUP(pets, petsAlong(g, face, riding));
}
// A complete Snow Fair outfit can bring its own robin. Its draw is
// separate from the active animal companions counted by scene_times.
void fieldOutfit(const Game *g, V feet, float face) {
    GROUP(outfit, setAlong(g, feet, face));
}
void fieldParty(Game *g) {
    if (omit == NO_PARTY)
        return;
    GROUP(party, partyMembers(g));
}
void fieldWildlife(const Game *g) {
    if (omit == NO_WILDLIFE)
        return;
    GROUP(wildlife, showWildlife(g));
}
void fieldMarch(const Game *g) {
    if (omit == NO_MARCH)
        return;
    GROUP(march, marchScene(g));
}
void fieldRoad(const Game *g) {
    if (omit == NO_ROAD)
        return;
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
    row->x = g->p.x;
    row->z = g->p.z;
    row->yaw = g->p.yaw;
    row->pitch = g->pitch;
    row->tick = g->tick;
    row->pose = g->poseTime;
    row->day = g->p.sunrises;
    row->clock = g->p.clock;
    row->xp = g->p.xp;
    row->gold = g->p.gold;
    _Static_assert(PETS <= 32, "extend the active pet mask");
    for (int k = 0; k < PETS; ++k)
        if (g->party.pet[k].active)
            row->active |= 1u << k;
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
          "wildlife_ms,wildlife_vertices,march_ms,march_vertices,road_ms,road_vertices,"
          "villagers_ms,villagers_vertices,outfit_ms,outfit_vertices,active,people,omit,x,z,yaw,pitch,tick,pose,day,clock,xp,gold\n",
          out);
    for (int i = 0; i < nextSample; i++) {
        const Sample *s = &rows[i];
        fprintf(out, "%d,%d,%d,%ld,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%d,%d", s->number,
                s->area, s->page, s->current, ms * s->total, ms * s->setup, ms * s->build,
                ms * s->contacts, ms * s->moving, ms * s->fixed, ms * s->country, ms * s->ui,
                s->immediate, s->submitted, s->fixedTris);
        const Work groups[] = {s->traveler, s->pets, s->party, s->wildlife, s->march, s->road,
                               s->villagers, s->outfit};
        for (int j = 0; j < COUNT(groups); j++)
            fprintf(out, ",%.4f,%d", ms * groups[j].ticks, groups[j].vertices);
        fprintf(out, ",%u,%d,%s,%.9g,%.9g,%.9g,%.9g,%d,%d,%d,%d,%d,%d\n", s->active, s->people, layer[omit],
                s->x, s->z, s->yaw, s->pitch, s->tick, s->pose, s->day, s->clock, s->xp, s->gold);
    }
    return !ferror(out);
}

int fieldMain(int argc, char **argv);
int main(int argc, char **argv) {
    if (argc >= 13 && !strcmp(argv[argc - 2], "--omit")) {
        for (int i = 1; i < COUNT(layer); ++i)
            if (!strcmp(argv[argc - 1], layer[i]))
                omit = i;
        if (!omit)
            return 2;
        argc -= 2;
        argv[argc] = NULL;
    }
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
