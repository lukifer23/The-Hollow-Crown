#pragma once
#include <stdbool.h>

// Pretty things. None of them does anything else, which is the point of them.
// Saved by number, so new ones go on the end.
enum { HAT_PLACE, BLANKET_PLACE, ANTLER_PLACE, RABBIT_PLACE, BELLWING_PLACE, FINERY_PLACES };
enum {
    RED_BOW,
    DAISY_CROWN,
    STRAW_HAT,
    STAR_PINS,
    FELT_EARS,
    FEATHER_CAP,
    TOADSTOOL_HAT,
    MOON_CROWN,
    CLOUD_BLANKET,
    STAR_BLANKET,
    ANTLER_RIBBONS,
    ROSE_GARLAND,
    RABBIT_SCARF,
    RABBIT_HAT,
    BELLWING_BOW,
    BELLWING_CROWN,
    HOLLY_CROWN, // These three are made and not bought. See snowfair.h
    BEE_BONNET,
    MOTH_FEELERS,
    COZY_HAT, // From Nought. See teapot.h
    BROLLY_HAT, // From Dabble. See sea.h
    PAPER_CROWN, // From six small clouds. See dawdle.h
    HEAD_BOOT, // From Upsy. See topsy.h
    PROPELLER_CAP, // From Whatsername. See um.h
    STARRY_CAP, // From Nought, once they're all out. See skyful.h
    FINERY_COUNT
};
#define FINERY_BITS ((1u << HOLLY_CROWN) - 1) // Whatever's been bought
enum { WORN_SHIFT = 6, WORN_MASK = 63 }; // The number worn in each place, counted from one
typedef struct {
    const char *name, *words;
    int price, place;
} Finery;
extern const Finery finery[FINERY_COUNT];
