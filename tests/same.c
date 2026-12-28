// A short, explicit comparison when changing what a replay can share.
// Link only into comparison binaries. No dependency in the Tekko game.
// Never inspect any store except the empty one created for this playback.
#ifdef NDEBUG
#undef NDEBUG
#endif
#include "mixer.h"
#include "savebounds.h"
#include <assert.h>
#include <errno.h>
#include <stdlib.h>
#include <string.h>

int __real_main(int argc, char **argv);
bool __real_storage(const char *dir);
void __real_finishSave(Game *g);
void __real_step(Game *g, Cmd c);

static FILE *out;
static char root[80];
static int proofTicks, saves;
static void put(const void *bytes, size_t n) {
#ifdef PILOT_WITNESS
    if (!out) {
        out = fopen("steps.proof", "ab");
        assert(out);
    }
#endif
    assert(n && fwrite(bytes, 1, n, out) == n);
}
#define FIELD(x) put(&(x), sizeof(x))

static void banks(void) {
    for (int slot = 0; slot <= TRAVELERS; ++slot)
        for (int b = 0; b < 2; ++b) {
            char path[120];
            snprintf(path, sizeof path, "%s/dawn-%d-%d.save", root, slot, b);
            FILE *file = fopen(path, "rb");
            size_t length = 0;
            unsigned char data[CROWN_BANK_BYTES + 1];
            if (file) {
                length = fread(data, 1, sizeof data, file);
                assert(length && length <= CROWN_BANK_BYTES && !ferror(file));
                assert(!fclose(file));
            } else
                assert(errno == ENOENT);
            FIELD(length);
            if (length)
                put(data, length);
        }
}
bool __wrap_storage(const char *dir) {
#ifdef PILOT_WITNESS
    // A continuation copies the closed prefix with its two banks before
    // the next step. Every terminal store gets the full, ordered record.
    assert(!strcmp(dir, "."));
    if (out) {
        assert(!fclose(out));
        out = NULL;
    }
    strcpy(root, ".");
    return __real_storage(dir);
#else
    const char stem[] = "/tmp/crown-";
    assert(!*root && !strncmp(dir, stem, sizeof stem - 1) && strlen(dir) == sizeof stem - 1 + 6);
    strcpy(root, dir);
    bool ok = __real_storage(dir);
    assert(ok);
    banks();
    return ok;
#endif
}
void __wrap_finishSave(Game *g) {
#ifdef PILOT_WITNESS
    if (!g->save) {
        __real_finishSave(g);
        return;
    }
#endif
    __real_finishSave(g);
    assert(g->card == CARD_OK);
    FIELD(proofTicks);
    banks();
    ++saves;
}
void __wrap_step(Game *g, Cmd c) {
#ifdef PILOT_WITNESS
    if (!proofTicks)
        banks();
#endif
    FIELD(c.x);
    FIELD(c.z);
    FIELD(c.turn);
    FIELD(c.tilt);
    FIELD(c.held);
    FIELD(c.hit);
    __real_step(g, c);
    proofTicks++;
    FIELD(g->tick);
    FIELD(g->poseTime);
    FIELD(g->page);
    FIELD(g->pin);
    FIELD(g->target);
    FIELD(g->p.x);
    FIELD(g->p.z);
    FIELD(g->p.yaw);
    FIELD(g->p.area);
    FIELD(g->p.clock);
    FIELD(g->p.sunrises);
    FIELD(g->p.furnace);
    FIELD(g->p.amber);
    FIELD(g->p.tracks);
    if (g->page == PLAY) {
        Weather weather = weatherAt(&g->p);
        FIELD(weather.rain);
        FIELD(weather.snow);
        FIELD(weather.wind);
        FIELD(weather.mist);
        // Compare live shifts and enemy behavior independently of the new
        // index, including a person or creature outside the camera.
        for (int i = 0; i < RESIDENTS; ++i) {
            if (!couldBeIn(actorSite(i), g->p.area))
                continue;
            const Neighbor *n = g->folk + i;
            FIELD(n->at.x);
            FIELD(n->at.z);
            FIELD(n->moment);
            FIELD(n->facing);
        }
        for (int i = 0; i < ENCOUNTERS; ++i) {
            if (encounters[i].area != g->p.area)
                continue;
            const Enemy *e = g->enemy + i;
            FIELD(e->x);
            FIELD(e->z);
            FIELD(e->hp);
            FIELD(e->wind);
            FIELD(e->state);
        }
    }
    FIELD(g->p.tracked);
    FIELD(g->p.xp);
    FIELD(g->p.gold);
    FIELD(g->p.hp);
    FIELD(g->face);
    FIELD(g->pitch);
    FIELD(g->walk);
    FIELD(g->sound);
    Soundscape s = listenTo(g);
    FIELD(s.theme);
    FIELD(g->wild.count);
    for (int i = 0; i < g->wild.count; ++i) {
        const Animal *a = g->wild.animal + i;
        FIELD(a->den);
        FIELD(a->seed);
        FIELD(a->phase);
        FIELD(a->at.x);
        FIELD(a->at.z);
    }
}
int __wrap_main(int argc, char **argv) {
#ifdef PILOT_WITNESS
    assert(argc == 3 && getenv("CROWN_PROOF_STORE") && !strcmp(argv[1], getenv("CROWN_PROOF_STORE")));
    return __real_main(argc, argv);
#else
    bool trace = false, bench = false, hidden = false;
    for (int i = 1; i < argc; ++i) {
        assert(strcmp(argv[i], "--seed") && strcmp(argv[i], "--card-test") &&
               strcmp(argv[i], "--data"));
        trace |= !strcmp(argv[i], "--trace");
        bench |= !strcmp(argv[i], "--bench");
        hidden |= !strcmp(argv[i], "--hidden");
    }
    assert(hidden && bench && trace && getenv("CROWN_WITNESS"));
    out = fopen(getenv("CROWN_WITNESS"), "wbx");
    assert(out);
    int result = __real_main(argc, argv);
    assert(proofTicks && saves && !fclose(out));
    printf("proof %d ticks %d writes\n", proofTicks, saves);
    return result;
#endif
}
