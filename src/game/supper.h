#pragma once
#include <stdbool.h>

// Home by Supper. Bits 1..4 match the landings, in the order of the voyage.
// Only a served course is durable. A fresh pot and every place remain free.
enum {
    PEAR_GATE = 1,
    GUEST_PINDA = 2,
    GUEST_TAVI = 4,
    GUEST_NETTY = 8,
    GUEST_HESTER = 16,
    PEAR_GUESTS = 30,
    BREAD_ASHORE = 32,
    STEW_ASHORE = 64,
    LATE_TRAY = 128,
    EXTRA_CHAIR = 256,
    HOME_BY_SUPPER = LATE_TRAY | EXTRA_CHAIR,
    WATCH_FED = 512,
    FIRST_HELPING = 1024,
    BEST_STEW = 2048, // five bits
    UNDER_SAIL = 1 << 16,
    PEAR_BITS = (UNDER_SAIL << 1) - 1
};
enum { BERTHS = 8, COURSE_CAP = 20, BOAT_TICKS = 100, BREAD_PORTS = 9, STEW_PORTS = 15 };
enum { YARD_NOTE, AT_THE_HEAD, ABOARD_FERRY, SERVED, LAST_PLACE, AT_SUPPER, OLD_SEAT };
typedef struct {
    int ready[4], warm;
    unsigned want;
    unsigned cargo[COURSE_CAP + 1];
    int place[COURSE_CAP + 1];
    int steps, par, hint, order;
    bool clock, helped, covered;
    int beat;
} DishBoat;
typedef struct {
    int mode, row, story, guest, age;
    DishBoat boat;
} Supper;
