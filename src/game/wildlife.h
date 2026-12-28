#pragma once

enum {
    MEADOW_HARE,
    FOLD_LAMB,
    WIND_FAWN,
    SKIMMER,
    BARLEY_GOOSE,
    LOCKET_OWL,
    FLINT_IBEX,
    KETTLE_CRAB,
    KINDS
};
enum { IVI_PAGES = BARLEY_GOOSE };

// Which reply is on the screen. A lamp in an old save says nothing
// about which story brought the traveler to Ivi this morning.
enum { IVI_CHAT, IVI_LAMP, IVI_PATTERN, IVI_CLOAK, IVI_DRAGONS, IVI_STEPS };
enum { FLOCK_SIZE = 14, SKETCH_TIME = 54, WILD_TARGET = -12, GOOSE_TARGET = -24 };
typedef struct {
    const char *name, *habitat, *notes;
    int area, stamp;
    float radius, speed, shy;
} AnimalKind;
typedef struct {
    int kind, area;
    Point den;
    float size;
    uint16_t key, district;
} Habitat;
typedef struct {
    Point at, aim;
    float face, phase, pace, lift;
    unsigned seed;
    int pause, flee, rethink, den;
    float flight, forage;
    Point prints[4];
    uint8_t trackCount;
} Animal;
typedef struct {
    Animal animal[FLOCK_SIZE];
    int area, subject, progress, cell, count;
    int chorus, call, answer;
    float range;
    int spray, still, glass; // glass is the current flower index plus one.
    int road;                // A creature of the wardens' road under the glass, plus one.
    bool binding;
    uint8_t ivi;
} Wildlife;
extern const AnimalKind kinds[KINDS];
extern const Habitat habitat[];
extern const int denCount;
int closestDen(const Save *p, int kind);
static inline const Habitat *homeOf(const Wildlife *w, int n) {
    return &habitat[w->animal[n].den];
}
static inline bool sketched(const Save *p, int k) {
    return (k < IVI_PAGES ? p->sketches : p->hillside) & kinds[k].stamp;
}

// The host plant owns the colony. No per-insect simulation slots or save IDs.
enum { FAN_FLOWER, SILVER_REED, HUMMING_FERN };
enum { FAN, DARNER, HUSH_MOTH, SMALL_KINDS };
typedef struct {
    uint16_t key, area, host, district;
    Point at;
} Bloom;
typedef struct {
    const uint16_t *ids;
    int count;
} FlowerBed;
extern const Bloom nectarBeds[];
extern const int flowerCount;
FlowerBed localFlowers(const Save *p);
int insectAt(const Bloom *b, int minute);
enum { FLOWER_STUDY = 120 };
