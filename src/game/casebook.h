#pragma once

// The River in a Box. These six entries keep their order in the save.
// A later case supplies its own notes and conclusions, with the same
// open-book controls. No inventory cost for evidence or a failed theory.
enum RiverNote { DACE_SAID, DILLY_SAID, MENDED_BOOT, WET_TRACK, PAPER_SUN, SUGAR_KEY, RIVER_NOTES };
enum {
    CASE_BEGUN = 1, CASE_NOTE = 2, CASE_NOTES = (1u << RIVER_NOTES) - 1,
    CASE_ROUTE = 1 << 7, CASE_KEY = 1 << 8, CASE_SWEET = 1 << 9,
    CASE_READY = CASE_ROUTE | CASE_KEY,
    CASE_TOLD = 1 << 10, CASE_SOLVED = 1 << 11, CASE_CART = 1 << 12,
    CASE_STEP = 1 << 13, CASE_SPAR = 1 << 14, CASE_CLEAN = 1 << 15,
    CASE_TOR = 1 << 16, CASE_SEEN = 1 << 17, CASE_BITE = 1 << 18,
    CASE_MASK = (CASE_BITE << 1) - 1
};
enum FileMode {
    FILE_START, FILE_NOTES, FILE_PAIR, FILE_SHOW, FILE_PROOF, FILE_MEET,
    FILE_NAME, FILE_REASON, FILE_END, FILE_RETURN, FILE_EXHIBIT,
    FILE_PIER, FILE_CHASE, FILE_LESSON, FILE_DUEL, FILE_RESULT
};
enum PlankAttack { TAP, BIND_LEFT, BIND_RIGHT, FALSE_TAP, TWO_BEATS, PLANK_ATTACKS };
typedef struct {
    enum FileMode mode;
    int row, first, text, age, point, pace, step, strain, parry, counter, wind, hits;
    float here, there;
    bool fromBook, byBridge, pause, won, second, slow;
} FileView;
typedef struct {
    int site;
    const char *tab, *lead, *note;
} CaseNote;
extern const CaseNote riverNotes[RIVER_NOTES];
