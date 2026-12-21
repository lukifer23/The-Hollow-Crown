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
} Animal;
typedef struct {
    Animal animal[FLOCK_SIZE];
    int area, subject, progress, cell, count;
    int chorus, call, answer;
    float range;
    bool binding;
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
