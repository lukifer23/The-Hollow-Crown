#include "charge.h"
#include "conversations.h"
#include "everywhere.h"
#include "pilot.h"
#include <stddef.h>
#include <string.h>

// Stop halfway through a ruin, switch off, and come back. The room, the spot and
// whatever was half finished are all still there.
static bool standing(int area, Save *p) {
    static float at[AREAS][3][2]; // Three clear places in each room, found once
    static int found[AREAS];
    for (int i = 0; !found[area] && i < SITES; i++)
        for (int t = 0; sites[i].area == area && t < 48 && found[area] < 3; t++) {
            const float r = 1.2f + .5f * (t / 16), a = t * PI / 8, x = sites[i].x + r * sinf(a), z = sites[i].z + r * cosf(a);
            if (solid(area, x, z, .45f))
                continue;
            at[area][found[area]][0] = x, at[area][found[area]++][1] = z;
        }
    for (int k = 0; k < found[area]; k++) {
        p->area = area, p->x = at[area][k][0], p->z = at[area][k][1];
        if (valid(p))
            return true;
    }
    return false;
}
static void wakeHere(const Save *p) {
    static Save back;
    assert(writeSave(2, p) && load(2, &back) == 1);
    assert(!memcmp(p, &back, sizeof back));
    g = (Game){.slot = 2};
    resume(&g, back);
    assert(g.p.area == p->area && valid(&g.p));
    assert(dist(g.p.x - p->x, g.p.z - p->z) < 3 && !solid(g.p.area, g.p.x, g.p.z, .3f));
}
// As far as the Ashen Kingdom, and the four stories in its halls
static Save ashen(int story) {
    Save p = everywhere;
    p.ashbank = BREAD_DELIVERED, p.bellows = GREY_DELIVERED;
    if (story < 3)
        p.debt = HEARING_SETTLED;
    if (story < 2)
        p.furnace = DAWN_JAWS;
    if (!story)
        keepKey(&p);
    return p;
}
// Every room belongs to one story. Take one record at a time a little further
// until the game's own rules let this traveler in.
static Save under(int start) {
    Save p = start == 1 ? ashen(0) : start == 2 ? ashen(2) : everywhere;
    if (start == 3)
        upTheTower(&p);
    if (start == 4) // The mill, the locks and everything behind the falls
        p.mill |= COUNTED, p.placesRead |= 1 << SPLIT_MILL | 1 << FOUNTAIN_HEAD;
    if (start >= 5) // The old sky machine
        p.watch = WATCH_RECORDS, p.skyworks = SAW_ORRERY;
    if (start == 6)
        p.skyworks |= SAW_CISTERN | SAW_RISE | SAW_LOFT, p.keeper = SAW_HERON | FREE_WINGS;
    if (start == 7)
        p.skyworks |= SAW_LOFT, p.keeper = SAW_HERON | FREE_WINGS | HEARD_BARLEY | HEARD_THRONE | HEARD_BOTH | RAISED_WING | COURT_SIGNAL;
    if (start == 8)
        p.lamps = LAMPS_KEPT, p.thirdCup = CASE_BEGUN | CASE_NOTE * CASE_NOTES | CUP_PAIRS | FOUND_HOIST | WEIGHED_IN;
    if (start == 9) // Under the garden, and under the lake
        p.tallrain = SAILED_EAST | MAP_POSTED | RETURN_CARGO | FERRY_HOME, p.sundrift = FOUND_SANDS | MET_TAVI | TWIN_SHADE | UNDER_SAND;
    if (start == 10)
        p.curtain = TOOK_HOOD | REED_SPOOL | LIFELINE | SAW_STAGE | SAW_SIGN;
    return p;
}
static bool letIn(int area, Save *in) {
    for (int start = 0; start <= 10; start++) {
        const Save base = under(start);
        for (size_t at = 0; at + sizeof(unsigned) <= sizeof(Save); at += sizeof(unsigned)) {
            // A pin on the map opens nothing, and its yes or no can only be one or the other.
            if (at + sizeof(unsigned) > offsetof(Save, flagsOnMap) && at < offsetof(Save, flagsOnMap) + sizeof base.flagsOnMap)
                continue;
            for (int n = 0; n < 32; n++)
                for (int whole = 0; whole < 2; whole++) {
                    unsigned k;
                    *in = base;
                    in->flags |= OPEN;
                    memcpy(&k, (const char *)in + at, sizeof k);
                    k = whole ? (2u << n) - 1 : k | 1u << n;
                    memcpy((char *)in + at, &k, sizeof k);
                    if (standing(area, in))
                        return true;
                }
        }
    }
    return false;
}
void ruinChecks(void) {
    static const struct {
        size_t at;
        unsigned most;
        int from, to; // The rooms it happens in
    } story[] = {{offsetof(Save, palace), PALACE_BITS, WINTER_COURT, WINTER_TABLE}, {offsetof(Save, audience), AUDIENCE_BITS, RELAY_ROOM, HIGH_WALK},
                 {offsetof(Save, furnace), FURNACE_BITS, FIRST_FURNACE, CROCUS_RUN}, {offsetof(Save, debt), DEBT_BITS, GLASS_ABBEY, SOUNDING_WELL},
                 {offsetof(Save, choir), CHOIR_BITS, CHOIR, CHOIR}, {offsetof(Save, crypt), CRYPT_BITS, CRYPT, CRYPT},
                 {offsetof(Save, deep), DEEP_BITS, UNDERDEEP, UNLIT_ROOMS}, {offsetof(Save, ember), EMBER_BITS, EMBERFALL, OLD_WORKINGS}};
    static bool been[AREAS];
    int rooms = 0, halfway = 0;
    for (int a = 0; a < AREAS; a++) {
        Save p = everywhere;
        if (!places[a].underground)
            continue;
        if (standing(a, &p) || letIn(a, &p))
            wakeHere(&p), been[a] = true;
    }
    for (int i = 0; i < COUNT(story); i++) {
        int found = 0;
        for (int a = story[i].from; a <= story[i].to; a++) {
            unsigned r = 31 * i + a;
            for (int t = 0, kept = 0; t < 60000 && kept < 12; t++) { // Any mixture that the game itself would allow
                Save p = i < 4 ? ashen(i) : everywhere;
                r = r * 1664525u + 1013904223u;
                unsigned k = (r ^ r >> 13) & story[i].most;
                r = r * 1664525u + 1013904223u;
                k = t < 32 ? story[i].most & ((2u << t) - 1) : t % 3 ? k & r >> 7 : k | (r >> 5 & story[i].most);
                memcpy((char *)&p + story[i].at, &k, sizeof k);
                if (!standing(a, &p))
                    continue;
                wakeHere(&p);
                kept++, found++, been[a] = true;
            }
        }
        printf("story %d, %d halfway places\n", i, found);
        halfway += found;
        assert(found >= 8);
    }
    for (int a = 0; a < AREAS; a++) {
        rooms += been[a];
        if (places[a].underground && !been[a])
            printf("Never got into %d, %s\n", a, places[a].name);
    }
    printf("PASS %d rooms and %d half-finished visits, saved and come back to\n", rooms, halfway);
    fflush(stdout);
    assert(rooms >= 107 && halfway >= 200);
}
