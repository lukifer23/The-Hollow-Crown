#pragma once
#include <stdbool.h>

// What has been done to the cottage south of the forge. Every one of these is
// paid for once, shows from the outside or opens somewhere new, and stays.
enum { WORK_BOXES, WORK_PAINT, WORK_LAMPS, WORK_VANE, WORK_PORCH, WORK_LOFT, WORK_SUNROOM, WORK_POND, COTTAGE_WORKS };
enum { FIRST_WORKS = WORK_POND }; // Talla's own list. The notice closes without the pond
enum { COTTAGE_HOUSE = 1 }; // Of the houses in the village, the one that's yours
enum { WALL_COLORS = 6, ROOF_COLORS = 6, POTS = 4, KEEPSAKES_UP = 10 };
enum {
    BUILT = 1,           // One bit for each piece of work, in the order above
    WALL_COLOR = 1 << 7, // Three bits. Zero is how Orrin left it.
    ROOF_COLOR = 1 << 10,
    POT_STAGE = 1 << 13, // Two bits for each pot in the sunroom
    TENDED = 1 << 21,    // One bit for each pot. Cleared at sunrise.
    POND_DUG = 1 << 25,  // The first seven had already filled the bits below the paint
    COTTAGE_BITS = (1 << 26) - 1
};
// Between the lane and the porch. The long side faces the cottage.
#define POND_X 5.6f
#define POND_Z -25.6f
#define POND_WIDE 2.6f
#define POND_DEEP 1.9f
#define POND_LEVEL .13f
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
