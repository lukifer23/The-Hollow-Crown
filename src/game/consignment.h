#pragma once

// Keep the proofs the traveler actually brought home. The bench, delivery
// racks, prices and available work are reconstructed from those receipts.
enum {
    BEE_LABEL = 1, INN_LABEL = 2, BOTH_LABELS = 3,
    INN_FIRST = 4, NEW_PLATE = 8, GUEST_BELL = 16, BEE_SHUTTER = 32,
    BOTH_FITTED = GUEST_BELL | BEE_SHUTTER,
    TRADE_SENT = 1u << 6, RETURN_BOUGHT = 1u << 14,
    ADDRESS_MASK = (1u << 22) - 1
};
enum {
    LABEL_COPY, PLATE_FIT, DELIVERY_FIT, READ_RECEIPT, ORDER_BOOK, ORDER_CONFIRM, RETURN_CONFIRM
};
enum { READ_FIRST, COPIED, BAD_CUT, ADDRESSED, HUNG_UP, WORK_PAID, BOUGHT_CARGO };
typedef struct {
    const char *crew, *use, *source, *delivery;
    int need, units, pay, back, price;
} WorkOrder;
typedef struct {
    int mode, site, row, focus, turn[3], message, xp;
    bool accounts, hint;
} Consignment;
