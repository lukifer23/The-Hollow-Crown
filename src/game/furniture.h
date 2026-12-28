#pragma once
// Saved item numbers. An absent entry follows the gift's original display.
// Keep indices independent of the order of the shelves and the catalogue.
enum Furniture {
    NO_PIECE,
    OCHRE_JUG = 1,
    BRASS_WORK = 2,
    SALT_LIGHT = 3,
    LOFT_CUPS = 4,
    FOX_FRAME = 5,
    MOTH_SPINNER = 6,
    BEE_CANDLE = 7,
    TIDE_SHIP = 8,
    SEED_CHEST = 9,
    READING_CHAIR = 10,
    HARE_BASKET = 11,
    WING_NEST = 12,
    WRITING_DESK = 13,
    SADDLERY = 14,
    POT_LAMP = 15,
    SHEPHERD_TOY = 16,
    TOR_TREE = 17,
    BARLEY_BOX = 18,
    PENNY_LAMP = 19,
    NIGHT_GLASS = 20,
    OTTER_PRINT = 21,
    CHOIR_GLASS = 22,
    EXTRA_STOOL = 23,
    NIGHT_LIGHT = 24,
    GREEN_PANE = 25,
    LIT_WINDOW = 26,
    COAT_HOOK = 27,
    SOUVENIR = 28,
    VISITORS_CHAIR = 29,
    BOOK_STAND = 30,
    BERRY_ROCKER = 31, // Made by hand. See snowfair.h
    HIVE_LAMP = 32,
    WING_SCREEN = 33,
    CRACKED_BELL = 34,
    LIGHT_NEEDLE = 35,
    ORCHARD_MODEL = 36,
    FURNITURE_IDS = 37
};
enum {
    SILL_FIRST = 1,
    SILL_LAST = 6,
    LEFT_LEDGE = 7,
    RIGHT_LEDGE = 8,
    WEST_GLASS = 9,
    EAST_GLASS = 10,
    BAY_FIRST = 11,
    BAY_LAST = 14,
    PUT_AWAY = 255
};
// Bit 32 and disk tag 0x60010 remain reserved by the forward-reader tests.
enum { SIX_CHAIRS = 1, FIRST_BOOK = 31, NINTH_TALE = 64, BEDTIME_BITS = FIRST_BOOK | NINTH_TALE };
typedef struct {
    int story, leaf, turn;
} Reader;
typedef struct {
    unsigned read;
    uint16_t item[FURNITURE_IDS];
} Layout;
typedef struct {
    int spot, choice, turn;
    bool confirm, fromFloor;
} RoomEdit;
