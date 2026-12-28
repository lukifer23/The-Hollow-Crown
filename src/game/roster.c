#include "roster.h"
#include <assert.h>

// Index a visited region once, on the simulation thread. Distant people
// have no ticking clocks, cached coordinates or copied progress here.
const Roster *roster(int area) {
    static Roster regions[AREAS];
    static const Roster empty;
    if ((unsigned)area >= AREAS)
        return &empty;
    Roster *r = regions + area;
    if (!r->indexed) {
        for (int i = 0; i < RESIDENTS; ++i)
            if (couldBeIn(actorSite(i), area))
                r->neighbors |= 1u << i;
        for (int i = 0; i <= OUTING; ++i)
            if (sites[DAY_OUT + i].area == area)
                r->visitors |= 1u << i;
        for (int i = 0; i < ROAD_KINDS; ++i)
            if (roadHabitat[i] == area)
                r->animals |= 1u << i;
        r->indexed = true;
    }
    return r;
}

// Prefix sums give each region a contiguous slice. Build once on the
// game thread. Fill backward so ties still favor the same encounter.
FoeList foesIn(int area) {
    static uint16_t offset[AREAS + 1], ids[ENCOUNTERS];
    _Static_assert(ENCOUNTERS <= UINT16_MAX, "extend regional encounter indices");
    if (!offset[AREAS]) {
        for (int i = 0; i < ENCOUNTERS; ++i) {
            assert((unsigned)encounters[i].area < AREAS);
            ++offset[encounters[i].area];
        }
        for (int i = 1; i <= AREAS; ++i)
            offset[i] += offset[i - 1];
        for (int i = ENCOUNTERS; i-- > 0;)
            ids[--offset[encounters[i].area]] = i;
    }
    if ((unsigned)area >= AREAS)
        return (FoeList){ids, ids};
    return (FoeList){ids + offset[area], ids + offset[area + 1]};
}
