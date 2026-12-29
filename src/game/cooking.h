#pragma once
// The copper pot. Put in two or three things and stir. It turns into dinner, or
// into something very funny. Nothing's ever wasted by trying.
enum { STAR_JAM = 1, BLUE_TROUT, BEANS_ON_TROUT, GIGGLE_PIE, MOON_SOUP, BLUSHING_CAKE, MARROW_BOAT, LONG_NOODLES, HUSH_PIE, RAINBOW_STEW, DISHES = RAINBOW_STEW };
enum { LARDER = 10, IN_THE_POT = 3, ENOUGH_DISHES = 6, SLUDGES = 8, HUNGRY = 8 };
enum {
    BOOKS_RIGHT = 1, // The far shops' jars have been put right, or were never wrong. See money.h.
    KNOWS_DISH = 1,  // Shifted by the dish, which starts at one
    MEAL = 1 << 11,  // Four bits: what you had today. It wears off at sunrise.
    ORDER_SENT = 1 << 15,
    ORDERS = 1 << 16, // Five bits, and then it stops counting
    MADE_SLUDGE = 1 << 21,
    SUPPER_BITS = (1 << 22) - 1
};
typedef struct {
    int needs[IN_THE_POT]; // From the larder list, counting from one
    int coins;             // What somebody hungry will pay
    const char *name, *does, *hint, *eaten;
} Dish;
extern const Dish dishes[DISHES + 1];
extern const char *const hungry[HUNGRY];
extern const char *const sludges[SLUDGES];
enum { STILL_RAW, A_DISH, AN_OLD_FRIEND, SLUDGE }; // An old friend is tea, cordial or supper
typedef struct {
    int from, row, page; // Where to go back to, and whether it's the pot or the book
    int in[IN_THE_POT], count;
    unsigned pantry; // Bit per spoonful. No charge until the dish is eaten, sent or packed.
    int came, which; // What it turned into
    int stirred;     // Ticks since. Only for looking at.
} CookingPot;
