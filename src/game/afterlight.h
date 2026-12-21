#pragma once

// A reflection belongs to one room. The Watch remembers the things it changed.
// Bits are stable and separate from both survey stamps and journal row order.
enum {
    WATCH_GLASS = 1,
    FIVE_STAMPS = 2,
    MOULD_FREE = 4,
    ORDER_STAYED = 8,
    TWELVE_BEDS = 16,
    SPARE_PLATE = 32,
    SAW_DAIS = 64,
    PRESS_OPEN = 128,
    WATCH_RECORDS = 255,
    PRESS_TICKS = 42,
    SHADE_PRICE = 12,
    IMPRINT_TICKS = 540
};
enum { NO_IMPRINT, QUILL_PAD, WAX_PAD, GUEST_PAD, CROWN_PAD, STAR_DIE, MOON_DIE, SUN_DIE };
typedef struct {
    Point foot;
    float facing;
    bool set;
    int age, press, blow, die, ray;
} Afterlight;
static inline bool inCitadel(int a) {
    return a >= GREAT_HALL && a <= WATCH_MESS;
}
bool validWatch(const Save *p);
const Chapter *hallChapter(const Save *p);
Point sealCenter(int id);
