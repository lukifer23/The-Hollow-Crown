#pragma once
#include <stdbool.h>

// Mabel's bottom drawer. Eight labels with nothing tied to them: things that
// somebody once said they missed, and never saw again. Each is a walk from
// whoever has it to whoever it belongs to.
enum { JORYS_SOCK, NELLS_SHOES, THE_HUNDREDTH, HOBBS_PEAR, BOOMS_SPOON, GOOD_HAT, JAR_BOAT, STRAY_SPOON, THREADS };
enum { // p->threads
    DRAWER_OPEN = 1,
    THREAD_GOT = 1 << 1,  // Eight bits. In your bag, or it has been
    THREAD_HOME = 1 << 9, // Eight more. Back where it belongs
    THREADS_TIED = 1 << 17, // Mabel's blanket
    THREAD_BITS = (1 << 18) - 1
};
typedef struct {
    int from, to;
    const char *name, *label, *got, *home;
} Thread;
extern const Thread lostThings[THREADS];
extern const unsigned threadWool[THREADS]; // A color for each
