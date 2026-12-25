#pragma once
#include "everybody.h"

// Plate numbers stay with their subjects. Groups and position on the page
// may change. The first eight also refer to the original field guide.
enum {
    LEAF_REED = 8,
    LEAF_CINDER,
    LEAF_ROWAN,
    LEAF_MALLOW,
    LEAF_RIME,
    LEAF_BRASS,
    LEAF_PENNY,
    LEAF_SAILBACK,
    LEAF_HOUND,
    LEAF_COBBLE,
    LEAF_GLASSWING,
    LEAF_KEEPER,
    LEAF_CLACK,
    LEAF_ROOK,
    LEAF_VESPER,
    LEAF_TROUT,
    LEAF_FAN,
    LEAF_DARNER,
    LEAF_ECHO,
    LEAF_LISTENER,
    LEAF_DUMPLING,
    LEAF_TOAST,
    LEAF_LANTERN,
    LEAF_OTTER,
    LEAF_CURTSEY,
    LEAF_HUSHFIN,
    LEAF_SNAIL,
    LEAF_PANEFISH,
    LEAF_WARDEN,
    LEAF_SENTINEL,
    LEAF_WISP,
    LEAF_UNDERTOW,
    LEAF_HEDGEBACK,
    LEAF_GLOAMCAP,
    LEAF_STRAW,
    LEAF_OLD_HEDGE,
    LEAF_RATTLEBRIAR, // In the order of the hunts
    LEAF_LAMPWICK,
    LEAF_LONG_TOM,
    LEAF_BRIAR_KING,
    LEAF_POTLING,
    LEAF_SKILLET,
    LEAF_COPPER,
    LEAF_CLINKER,
    LEAF_HUFFER,
    LEAF_COLOSSUS,
    LEAF_MOUNTAIN,
    LEAF_DIMLING,
    LEAF_SNUFFER,
    LEAF_BIG_DIM,
    LEAF_NEWT,
    LEAF_BOTTLER,
    LEAF_GLIMMER,
    LEAF_LOOKING,
    LEAF_GULL,
    LEAF_TINGUARD,
    LEAF_MOTHLIGHT,
    LEAF_EMPTY,
    LEAF_QUAYCAT,
    LEAF_SNOWLING,
    LEAF_FLURRY,
    LEAF_WINTER,
    LEAF_SWIFT,
    LEAF_BADGER, // In the order of wilds.h
    LEAF_FROG,
    LEAF_FOX,
    LEAF_PIG,
    LEAF_SQUIRREL,
    LEAF_MOUSE,
    LEAF_SANDSEAL,
    LEAF_PIGEON,
    LEAF_SNAFFLER, // In the order of the species
    LEAF_SLINGER,
    LEAF_GRUMBLE,
    LEAF_MA,
    LEAF_HARROW, // Dot's four, in the order of hollow.h
    LEAF_SPOUT,
    LEAF_DRAUGHT,
    LEAF_HARP,
    LEAF_SPLOT, // See sea.h
    LEAF_PLUG,
    LEAF_DART, // See dawdle.h
    LEAF_HEADWIND,
    LEAF_WICK, // See topsy.h
    LEAF_CHANDELIER,
    LEAF_FLUFF, // See um.h
    LEAF_BUNNY,
    LEAF_PSST, // See skyful.h
    LEAF_SHUSH,
    LEAF_FOLK, // Everybody else, in the order of content/everybody.txt
    PLATE_COUNT = LEAF_FOLK + FOLK_PAGES
};
enum {
    TRAILS,
    FRIENDS_BOOK,
    MOUNTAIN_BOOK,
    DANGERS,
    MACHINES,
    STREAMS,
    LITTLE_WINGS,
    LEGENDS,
    NIGHT_BOOK,
    NEIGHBOR_BOOK,
    BELL_FOLK, // And the people, by where you'd find them
    SHOP_FOLK,
    VALLEY_FOLK,
    NIGHT_FOLK,
    DEEP_FOLK,
    SHORE_FOLK,
    DIVISIONS
};
enum { NO_SIGN, GLIMPSE, PICTURE, FIELD_NOTE };
enum {
    BRINDLEWICK_LANES = 1,
    WEST_MILL_DISTRICT,
    BELL_STREAM,
    GOLDEN_DISTRICT,
    WILLOWS_DISTRICT,
    RIDGE_TRAIL,
    DEEP_CUT,
    TIDAL,
    LAUREL_DISTRICT,
    ROOT_WOOD,
    OX_ROAD,
    GREEN_LEAS,
    SALT_BANK,
    GREYWATER,
    UPPER_FIELDS,
    ROOT_EDGE,
    STONE_WAY,
    GREAT_WOOD,
    BOUGH_PATHS,
    WARDENS_HALL,
    MARCH_TOWN,
    SUNK_CHOIR,
    WHITE_SPINE,
    EMBER_TOWN,
    SHINING_SHORE,
    CAPITAL_STREETS,
    LOCATIONS
};
enum { LOCALE_BITS = 4095, DUSK_NOTED = 4096, RAIN_NOTED = 8192, ACTION_NOTED = 16384 };
enum { LEAF_PAGE, LEAF_DETAIL, LEAF_INDEX, LEAF_MODEL, LEAF_SECTIONS, LEAF_SPY };
typedef struct {
    int group;
    const char *name, *type, *home, *opening, *question, *answer;
} Plate;
extern const Plate folio[PLATE_COUNT];
extern const char *const divisions[DIVISIONS];
int research(const Save *p, int i);
bool bookHas(const Save *p, int i);
int leafNumbers(const Save *p, int group, int *list);
const char *plateName(const Save *p, int i, char *buffer);
unsigned firstStamp(const Save *p, int k);
const char *firstPlace(const Save *p, int k);
bool validNotes(const Save *p);
