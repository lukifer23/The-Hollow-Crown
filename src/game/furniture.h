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
    FURNITURE_IDS = 16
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
enum { SIX_CHAIRS = 1, BEDTIME_BITS = 31 };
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
