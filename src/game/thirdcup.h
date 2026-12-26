#pragma once

// The third cup. The low ten bits have the same layout as each older
// casebook. The two proof marks that convinced you need not be mine.
enum CupNote { CUP_RIM, KIT_SAID, LEDGER_CHALK, BESS_SAID, KITE_SALT, COPPER_TAP, CUP_NOTES };
enum {
    TWO_CAKES = 1u << 7,
    OLD_OAK = 1u << 8,
    LIFT_BELL = 1u << 9,
    CUP_PAIRS = TWO_CAKES | OLD_OAK | LIFT_BELL,
    FOUND_HOIST = 1u << 10,
    WEIGHED_IN = 1u << 11,
    LEFT_DRUM = 1u << 12,
    RIGHT_DRUM = 1u << 14,
    LOAD_MASK = 3 * (LEFT_DRUM | RIGHT_DRUM),
    LOWER_PIN = 1u << 16,
    LEFT_THREAD = 1u << 17,
    RIGHT_THREAD = 1u << 18,
    BOTH_THREADS = LEFT_THREAD | RIGHT_THREAD,
    MAUD_SAFE = 1u << 19,
    MAUD_SAID = 1u << 20,
    DOOR_HUNG = 1u << 21,
    OLD_ABOVE = 1u << 22,
    BESS_DAY = 1u << 23,
    KIT_DAY = 1u << 24,
    MAUD_DAY = 1u << 25,
    DAYS_DONE = BESS_DAY | KIT_DAY | MAUD_DAY,
    BESS_THANKS = 1u << 26,
    KIT_THANKS = 1u << 27,
    TEA_TOGETHER = 1u << 28,
    CUP_MASK = (1u << 29) - 1
};
enum { CELEBRANTS = 3 };
_Static_assert((int)CUP_NOTES == (int)RIVER_NOTES, "one casebook spread");
_Static_assert((int)CASE_ROUTE == (int)TWO_CAKES && (int)CASE_ROUTE == (int)LINK_STAR,
               "first thread");
extern const CaseNote cupNotes[CUP_NOTES];
int cupMatch(int a, int b);
static inline int cupLinks(unsigned k) {
    return __builtin_popcount(k & CUP_PAIRS);
}
static inline int panLoad(unsigned k, int east) {
    return k / (east ? RIGHT_DRUM : LEFT_DRUM) & 3;
}
static inline int panMark(unsigned k, int east) {
    return k & LOWER_PIN ? 1 : east ? 3 : 2;
}
static inline int cupReady(unsigned k) {
    return panLoad(k, 0) == panMark(k, 0) && panLoad(k, 1) == panMark(k, 1);
}
int hoistHint(unsigned k);
bool lookForHatch(const FileView *f);
int birthdayAnswer(int n);
static inline int cargoWeight(const FileView *f) {
    return f->step ? 12 : 9;
}
const char *birthdayName(int n);
const char *birthdayPick(int n, int option);
