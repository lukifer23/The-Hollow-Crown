#pragma once
#include <stdbool.h>

// What has been done to the cottage south of the forge. Every one of these is
// paid for once, shows from the outside or opens somewhere new, and stays.
enum { WORK_BOXES, WORK_PAINT, WORK_LAMPS, WORK_VANE, WORK_PORCH, WORK_LOFT, WORK_SUNROOM, COTTAGE_WORKS };
enum { COTTAGE_HOUSE = 1 }; // Of the houses in the village, the one that's yours
enum { WALL_COLORS = 6, ROOF_COLORS = 6, POTS = 4, KEEPSAKES_UP = 10 };
enum {
    BUILT = 1,           // One bit for each piece of work, in the order above
    WALL_COLOR = 1 << 7, // Three bits. Zero is how Orrin left it.
    ROOF_COLOR = 1 << 10,
    POT_STAGE = 1 << 13, // Two bits for each pot in the sunroom
    TENDED = 1 << 21,    // One bit for each pot. Cleared at sunrise.
    COTTAGE_BITS = (1 << 25) - 1
};
typedef struct {
    const char *name, *words, *done;
    int price;
} CottageWork;
extern const CottageWork cottageWorks[COTTAGE_WORKS];
extern const char *const wallNames[WALL_COLORS], *const roofNames[ROOF_COLORS];
// Which row, whether it has been asked, and which keepsake was looked at last.
typedef struct {
    int row, shown, bounces;
    bool sure;
} Drawing;
