#pragma once

// Story knowledge is independent of whether the traveler is holding a
// particular tube or standing in front of the press. Disk tag 0xb0001.
enum {
    SAW_NURSERY = 1,
    READ_PLANS = 2,
    BORROWED_GLASS = 4,
    TIDE_PRINT = 8,
    COAL_PRINT = 16,
    RIDER_PRINT = 32,
    SKY_MODEL = 64,
    PRINT_SET = TIDE_PRINT | COAL_PRINT | RIDER_PRINT,
    FAVORITE_SHIFT = 8,
    PRINTER_BITS = 127 | (3 << FAVORITE_SHIFT)
};
enum { SIGHT_COUNT = 3, PLATE_TRAVEL = 5 };
typedef struct {
    int image, x, y, turn, flash, wait, mistakes;
    bool help;
} Scope;
typedef struct {
    const char *name, *clue, *caption;
    int x, y, turn;
} Slide;
extern const Slide slides[SIGHT_COUNT];
static inline int picturesMade(const Save *p) {
    return !!(p->printer & TIDE_PRINT) + !!(p->printer & COAL_PRINT) + !!(p->printer & RIDER_PRINT);
}
// For the lantern, picture zero is the traveler's choice of signal.
static inline int favoriteSlide(const Save *p) {
    return p->printer >> FAVORITE_SHIFT;
}
static inline bool hasSlide(const Save *p, int n) {
    return n == 0 ? (p->printer & SKY_MODEL)
                  : n > 0 && n <= SIGHT_COUNT && (p->printer & (TIDE_PRINT << (n - 1)));
}
bool validPrinter(const Save *p);
bool alignedSlide(const Scope *s);
