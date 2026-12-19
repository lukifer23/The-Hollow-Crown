#pragma once

enum { MEADOW_HARE, FOLD_LAMB, WIND_FAWN, SKIMMER, KINDS };
enum { FLOCK_SIZE = 14, SKETCH_TIME = 54, WILD_TARGET = -12 };
typedef struct {
    const char *name, *habitat, *notes;
    int area, stamp;
    float radius, speed, shy;
} AnimalKind;
typedef struct {
    int kind, area;
    Point den;
    float size;
} Habitat;
typedef struct {
    Point at, aim;
    float face, phase, pace, lift;
    unsigned seed;
    int pause, flee, rethink;
} Animal;
typedef struct {
    Animal animal[FLOCK_SIZE];
    int area, subject, progress;
} Wildlife;
extern const AnimalKind kinds[KINDS];
extern const Habitat habitat[FLOCK_SIZE];
