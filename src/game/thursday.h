#pragma once
// A Thursday belongs to the traveler, not to a weekday on the device.
// The boards, moving toys and gusts start over. Stamps and the seat stay.
enum { AT_TANGLE, AT_BAKERS, AT_TWILLS, THURSDAY_STOPS };
enum {
    KNOT_TICKET = 1,
    SOCK_STAMP = 2,
    TEA_STAMP = 4,
    BOOT_STAMP = 8,
    ALL_STAMPS = SOCK_STAMP | TEA_STAMP | BOOT_STAMP,
    FRONT_SEAT = 16,
    CART_TOWN = 32, // two bits, Saltwake first
    SOCK_STAR = 128,
    TEA_STAR = 256,
    BOOT_STAR = 512,
    LEADING_FLOAT = 1024, // two bits
    KNOT_WAVED = 4096,
    NETTLE_CHEER = 8192,
    JUNIPER_CHEER = 16384,
    TWILL_CHEER = 32768,
    THURSDAY_BITS = 65535
};
enum {
    TIN_TALK,
    TIN_MENU,
    TIN_ROADS,
    TIN_CORD,
    TIN_GONE,
    TIN_RULES,
    TIN_CATCH,
    TIN_BALANCE,
    TIN_SLIDE,
    TIN_BREAK,
    TIN_STAMP,
    TIN_ORDER,
    TIN_MARCH,
    TIN_REPLY
};
enum {
    SOCK_WIDTH = 5,
    SOCKS_TO_NET = 3,
    SOCK_FLIGHT = 102,
    SOCK_WAIT = 40,
    GOOSE_SEATS = 6,
    TEA_PLATES = 3,
    JIG_SIDE = 4,
    JIG_START = 12,
    JIG_FLAG = 3,
    JIG_PAR = 7,
    JIG_STEP = 12,
    MARCH_LENGTH = 492
};
enum {
    TIN_QUIET,
    TIN_OCCUPIED,
    TIN_TIPPED,
    TIN_KNOCK,
    TIN_NEED_BELLS,
    TIN_SHORT,
    TIN_REACH,
    TIN_DOG
};
typedef struct {
    int mode, prev, town, choice, age;
    int note, until, count, pos, moves;
    int plates[TEA_PLATES];
    int from, spin, slide, glide, struck;
    int missed, hook, paw, gust;
    bool deliberate, bright, first, wave, won;
} Thursday;
