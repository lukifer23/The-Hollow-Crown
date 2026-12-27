#pragma once

// The first ten bits are the casebook's six leaves and three links.
// The last two leaves are separate observations of the very same glass.
enum BellLeaf { LEVY_LEAF, KEEPER_LEAF, SEAL_LEAF, MOUSE_LEAF, MAP_LEAF, TEXT_LEAF, BELL_LEAVES };
enum {
    DEBT_FIRE = CASE_ROUTE,
    DEBT_PEAL = CASE_KEY,
    DEBT_PIPE = CASE_SWEET,
    DEBT_LINKS = DEBT_FIRE | DEBT_PEAL | DEBT_PIPE,
    ENTERED_NAVE = 1u << 10,
    PANE_CLEAR = 1u << 11,
    UP_TO_PRISM = 1u << 12,
    AT_THE_WELL = 1u << 13,
    PRISM_STEP = 1u << 14, // Two bits per control. Zero is the shut position.
    GUTTER_STEP = 1u << 16,
    ROSE_STEP = 1u << 18,
    ROSE_UNLATCHED = 1u << 20,
    WEIGHED_DROP = 1u << 21,
    DEBT_THEORY = 1u << 22,
    BILL_STRUCK = 1u << 23,
    ALL_THE_NAMES = 1u << 24,
    TITLE_ROLL = 1u << 25,
    MOUSE_SUPPER = 1u << 26,
    DEBT_BITS = (MOUSE_SUPPER << 1) - 1u
};
enum {
    ABBEY_PRISM,
    ABBEY_GATE,
    ABBEY_ROSE,
    ABBEY_PROOF,
    ABBEY_WRONG,
    ABBEY_APPEAL,
    ABBEY_REPLY,
    ABBEY_MEAL,
    ABBEY_EVIDENCE
};
typedef struct {
    int mode, site, row, age;
    bool advice;
} Abbey;
