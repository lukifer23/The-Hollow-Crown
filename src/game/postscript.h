#pragma once

// One goose found two addresses. Before the first delivery EAST_FIRST
// is only a preference. Afterwards it remembers who wrote the invitation.
enum {
    GOOSE_BAG = 1, EAST_FIRST = 2, KNOCKER_DELIVERED = 4, CUSHION_DELIVERED = 8,
    BOTH_DELIVERED = KNOCKER_DELIVERED | CUSHION_DELIVERED, SHARED_MORNING = 16,
    HOT_PLATE = 32, LETTER_BITS = 63
};
enum { MENU_PAGES = 7 };
#define BREAKFAST_X (-6.15f)
#define BREAKFAST_Z (-11.46f)
