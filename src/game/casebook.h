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
    FILE_PIER, FILE_CHASE, FILE_LESSON, FILE_DUEL, FILE_RESULT,
    FILE_DIAL, FILE_TEA, FILE_ROOM, FILE_VISIT, FILE_INSCRIPTION, FILE_LETTER,
    FILE_WHERE, FILE_PANS, FILE_THREAD, FILE_MEASURE, FILE_TABLE, FILE_DAY, FILE_HELP, FILE_GIFT
};
enum CaseKind { RIVER_FILE, PALACE_FILE, SALT_FILE, BEARING_FILE, SLIP_FILE, DEBT_FILE, CASE_KINDS };
enum PlankAttack { TAP, BIND_LEFT, BIND_RIGHT, FALSE_TAP, TWO_BEATS, PLANK_ATTACKS };
typedef struct {
    enum FileMode mode;
    int row, first, text, age, point, pace, step, strain, parry, counter, wind, hits;
    float here, there;
    enum CaseKind kind;
    bool fromBook, byBridge, pause, won, second, slow;
} FileView;
typedef struct {
    int site;
    const char *tab, *lead, *note;
} CaseNote;
const CaseNote *cluesFor(enum CaseKind kind);
extern const CaseNote riverNotes[RIVER_NOTES];

// Five to Midnight uses the same paper, pin and comparison controls.
// Each case owns one separate word. Never use one case's evidence in
// another case. The remaining bits here belong to the west window.
enum MinuteNote { MELT_ORDER, BRASS_STAR, MINT_SLIP, COAT_SAMPLE, DUTY_LIST, BACK_OF_SIGN, MINUTE_NOTES };
extern const CaseNote minuteNotes[MINUTE_NOTES];
enum {
    LINK_STAR = 1 << 7, LINK_BUTTONS = 1 << 8, LINK_POST = 1 << 9,
    ALL_LINKS = LINK_STAR | LINK_BUTTONS | LINK_POST,
    MINUTE_NAMED = 1 << 10, MINUTE_DONE = 1 << 11, SIGN_BY_NAME = 1 << 12,
    MINUTE_HOUR = 1 << 13, MINUTE_HAND = 1 << 17, MINUTE_LAMP = 1 << 21,
    MINUTE_CLOTH = 1 << 23, MINUTE_GUEST = 1 << 25, TOOK_TEA = 1 << 28, WEST_NAP = 1 << 29,
    MINUTE_MASK = (1u << 30) - 1u
};
_Static_assert((int)MINUTE_NOTES == (int)RIVER_NOTES, "Spread holds six clues");
