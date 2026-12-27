#pragma once

// The reply belongs to the hearing, not the test. Sending the invitation
// back sealed never marks the Queen as met.
enum AnswerToVeska {
    STILL_THINKING,
    SEALED_REPLY,
    NO_NAME,
    ROPE_PROOF,
    WAX_PROOF,
    PIPE_PROOF,
    SEE_HER_ORDER,
    MY_TRIAL
};
enum {
    INTO_RELAY = 1u,
    SEEN_WALK = 1u << 1,
    LIT_LOFT = 1u << 2,
    READ_WRIT = 1u << 3,
    TRIED_BRICK = 1u << 4,
    ANSWER_STEP = 1u << 5,
    ANSWER_VESKA = 7u * ANSWER_STEP,
    // Each of four pulls records one destination mask. Only successful
    // pulls stick. An empty nibble ends the run.
    PULL_STEP = 1u << 8,
    ALL_PULLS = 65535u * PULL_STEP,
    OATH_MADE = 1u << 24,
    ON_THE_STREET = 1u << 25,
    MET_VESKA = 1u << 26,
    AUDIENCE_BITS = (MET_VESKA << 1) - 1
};
enum { LOFT_COAL = 1, BREAD_COAL = 2, LINEN_COAL = 4, BANK_COAL = 8, THREE_ROOMS = 7 };
enum {
    WRIT_SHEET,
    RETURN_SEALED,
    VESKA_GREETS,
    VESKA_LIGHTS,
    VESKA_ASKS,
    SHOW_PROOF,
    ANSWER_READ,
    VESKA_REPLIES,
    RELAY_BOARD,
    RELAY_HELD,
    KEY_OFFER,
    KEY_CONFIRM,
    KEY_KEPT,
    ORDER_CLOSED
};
enum RelayResult {
    PULL_OK,
    BAD_DRAFT,
    OUT_OF_FIRE,
    TWO_BRICKS,
    CELLAR_SHUT,
    COLD_LOFT,
    COLD_BREAD,
    COLD_LINEN
};

// Keep the gesture in view, then cut to the cold window before it lights.
enum { POINT_TO_LOFT = 24, LOFT_CATCHES = POINT_TO_LOFT + 14 };

typedef struct {
    int mode, row, age, marks, result, pending;
    bool advice;
} Audience;
