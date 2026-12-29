#pragma once

// Two lamps on one road. The last two bits remember the first trip
// and the inn where Rufus put up the cart. Pictures are stable IDs.
enum {
    LAMP_PASSED = 1, LAMP_AGREED = 2, LAMP_DAWN = 4,
    AT_KETTLE = 8, AT_BELLWATER = 64, NIGHT_RUN = 512, RUFUS_EAST = 1024,
    WINDOW_BITS = 2047
};
enum {
    NO_CUTOUT, TIN_CUP, TIN_CRESCENT, TIN_MITT, TIN_WHEEL, TIN_DUCK, TIN_LOAF, TIN_PAIR, CUTOUTS
};
static inline int windowSign(unsigned k, int east) {
    return (k / (east ? AT_BELLWATER : AT_KETTLE)) & 7;
}
static inline bool bothSigns(unsigned k) {
    return windowSign(k, 0) && windowSign(k, 1);
}

#define RUFUS_SEAT 1.15f

enum { CART_RIDE = 192, CART_MINUTES = 30 };
