#pragma once
// The whole world on one sheet, and the notices that aren't chapters of the
// long story. Both are worked out from what's already saved.
enum {
    MAP_VALE, MAP_WINDMERE, MAP_BELLWATER, MAP_SPINE, MAP_BLACKROOT, MAP_BELLBOUGH, MAP_OWLHOLD, MAP_MARCH, MAP_CHOIR,
    MAP_CRYPT, MAP_BRIAR, MAP_WILD, MAP_COURT, MAP_INN, MAP_CELLAR, MAP_EMBER, MAP_MINE, MAP_WORKINGS, MAP_HUSHWATER,
    MAP_PILLOW, MAP_UNLIT, MAP_COAST, MAP_LOOKING, MAP_CITY, MAP_PALACE, MAP_ARMORY, MAP_WINTER, MAP_GULLY, MAP_ISLES, MAP_OSIER, MAP_HALFWAY, MAP_DRIP, MAP_DAWDLE, MAP_TOPSY, MAP_UM,
    FAR_STOPS
};
enum { PLACE_HIDDEN, PLACE_NEW, PLACE_BEEN };
typedef struct {
    int area, x, y, from; // Where it's drawn, and which place its road comes from
    bool danger;
    const char *words, *news; // Once you've been, and before
} FarStop;
extern const FarStop farStops[FAR_STOPS];
void farStates(const Save *p, int states[FAR_STOPS]);
enum { AREA_PIN = -8192, SITE_PIN = -16384 }; // A needle for each area, and for each named spot, below the work slips
enum { SPOT_WAY, SPOT_PERSON, SPOT_THING, SPOTS_MAX = 48 };
typedef struct {
    const char *title, *paper, *action;
} SideNotice;
// Append only. A copied notice can now accompany its destination in a save.
enum {
    SIDE_INN, SIDE_CELLAR, SIDE_BRIAR, SIDE_HUNTS, SIDE_KING, SIDE_CRYPT, SIDE_WORKINGS, SIDE_UNLIT, SIDE_LOOKING,
    SIDE_ARMORY, SIDE_WINTER, SIDE_LIGHTS, SIDE_KITTENS, SIDE_COTTAGE, SIDE_NEWCOMERS, SIDE_CLUB, SIDE_BELLS,
    SIDE_CALLS, SIDE_VISITS, SIDE_FRAMES, SIDE_GULLY,
    SIDE_BODKIN, SIDE_HOPSCOTCH, SIDE_COME_BACK, SIDE_NUMBER_NINE, SIDE_TREASURES, SIDE_KEEPING,
    SIDE_SKIES, SIDE_TUNES, SIDE_FRIENDS, SIDE_SAGE, SIDE_MONEY, SIDE_POT, SIDE_FISH, SIDE_SHOW, SIDE_NEWS, SIDE_CHAIRS, SIDE_BOOK, SIDE_SPY, SIDE_SNUG, SIDE_SECOND, SIDE_THREADS, SIDE_YEAR, SIDE_BAND, SIDE_PARLORS, SIDE_WALKS, SIDE_TRICKS, SIDE_OSIER, SIDE_FAIR, SIDE_MAKING, SIDE_HEARD, SIDE_OUTING, SIDE_LESSONS, SIDE_ORDERS, SIDE_LAMP, SIDE_NOTICES
};
