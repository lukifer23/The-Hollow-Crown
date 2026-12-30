#include "game.h"
#include <assert.h>

// Each threshold owns its orientation. The paired end defines the arrival,
// including facing, so a road can bend while it is out of view.
static const Gate gates[] = {
    {LARCH_GATE, BOUGH_GATE, -1, 0,
     "Turn north before the Bookbinder. Follow the copper pipe east. Press A for Bellbough."},
    {BOUGH_GATE, LARCH_GATE, 1, 0,
     "Walk west from the hollow tree. Press A at the leaf arch for Blackroot."},
    {WEST_ROAD, WIND_BACK, 1, 0,
     "Follow the west road out of Brindlewick. At the red apple arch, press A for Windmere."},
    {WIND_BACK, WEST_ROAD, -1, 0,
     "Go east from the orchard. Press A under the bell arch to return to Brindlewick."},
    {EAST_ROAD, FALLS_BACK, -1, 0,
     "Follow the east road out of Brindlewick. Press A under the blue falls arch for Bellwater."},
    {FOREST_ROAD, MOSS_ARCH, -1, 0,
     "Follow the east road across Bellwater and up the hill. Press A at the green leaf "
     "arch for Blackroot."},
    {MOSS_ARCH, FOREST_ROAD, 1, 0,
     "Take the west road past Wick. Press A at the mossy arch to return to Bellwater."},
    {FALLS_BACK, EAST_ROAD, 1, 0,
     "Go west from Bellwater Falls. Press A under the bell arch for Brindlewick."},
    {NORTH_ARCH, SOUTH_ARCH, 0, -1,
     "Follow the orchard path north to Heron Rise. Press A at the mountain arch for the White "
     "Spine."},
    {SOUTH_ARCH, NORTH_ARCH, 0, 1,
     "Go south round either side of Mirror Lake. Press A under the apple arch for Windmere."},
};
// One-based gate numbers. The first gate in a region doubles as that
// region's row and column in the route table. A cottage, back room or
// distant island with no arch needs no row and shares the zero entry.
enum { ARCHES = COUNT(gates) };
_Static_assert(ARCHES <= UINT8_MAX, "widen the arch links");
static uint8_t bySite[SITES], head[AREAS], nextGate[ARCHES + 1];
static uint8_t first[ARCHES + 1][ARCHES + 1];
static Task directions[ARCHES];

const Gate *gateAt(int site) {
    int k = (unsigned)site < SITES ? bySite[site] : 0;
    return k ? &gates[k - 1] : NULL;
}
// Outdoor approaches have disjoint 24 m bands. Keep the adjacency list
// here so the renderer doesn't need a second copy of the paired arches.
int nearbyDistrict(const Save *p, float radius) {
    float best = radius * radius;
    int target = -1;
    if ((unsigned)p->area >= AREAS)
        return -1;
    for (int k = head[p->area]; k; k = nextGate[k]) {
        int i = k - 1;
        const Site *entry = sites + gates[i].site;
        float x = p->x - entry->x, z = p->z - entry->z;
        if (x * x + z * z < best) {
            best = x * x + z * z;
            target = sites[gates[i].other].area;
        }
    }
    return target;
}

Point arrival(const Gate *gate) {
    const Site *s = sites + gate->site;
    return (Point){s->x + gate->dx * 4, s->z + gate->dz * 4};
}
void connectRoads(void) {
    // Insert in reverse to preserve authored order for equidistant gates.
    memset(head, 0, sizeof head);
    for (int k = ARCHES; k; --k) {
        int id = gates[k - 1].site, area = sites[id].area;
        assert((unsigned)area < AREAS);
        nextGate[k] = head[area];
        head[area] = bySite[id] = k;
        directions[k - 1] = (Task){0, id, sites[id].name};
    }
    memset(first, 0, sizeof first);
    for (int start = 1; start <= ARCHES; ++start) {
        if (head[sites[gates[start - 1].site].area] != start)
            continue;
        int q[ARCHES] = {start}, tail = 1;
        for (int at = 0; at < tail; at++) {
            int a = q[at];
            for (int k = a; k; k = nextGate[k]) {
                int b = head[sites[gates[k - 1].other].area];
                assert(b); // Every arch has a return.
                if (b == start || first[start][b])
                    continue;
                first[start][b] = a == start ? k : first[start][a];
                q[tail++] = b;
            }
        }
    }
}
// Six small houses in Brindlewick, each with its own door and one way out.
int houseOf(int area) {
    return area >= SWEET_SHOP && area < SWEET_SHOP + HOUSEHOLDS ? area - SWEET_SHOP : -1;
}
bool ownRoom(int area) {
    return area == COTTAGE_LOFT || area == SUNROOM || area == TREASURE_HALL || area == BIG_ROOM || area == BACK_YARD || area == SNUG;
}
int callOf(int area) {
    if (area >= TIN_ROOM && area < TIN_ROOM + LAKE_HOUSES)
        return area - TIN_ROOM + FIRST_LAKE;
    if (area >= MILL_ROOM && area < MILL_ROOM + PARLORS)
        return area - MILL_ROOM + FIRST_PARLOR;
    return area >= NET_LOFT && area < NET_LOFT + ALL_CALLS ? area - NET_LOFT : -1;
}
int callArea(int call) {
    if (call >= FIRST_LAKE)
        return TIN_ROOM + call - FIRST_LAKE;
    return call < FIRST_PARLOR ? NET_LOFT + call : MILL_ROOM + call - FIRST_PARLOR;
}
int callTown(int call) {
    if (call >= FIRST_LAKE)
        return OSIER_TOWN;
    if (call >= FIRST_PARLOR)
        return sites[parlorDoor(call - FIRST_PARLOR)].area;
    return call < SALT_CALLS ? FIELD : call < FIRST_VISIT ? BELLBOUGH : call < EMBER_END ? EMBERFALL : call < HUSH_END ? UNDERDEEP : KINGS_REST;
}
int callDoor(int call) {
    if (call >= FIRST_LAKE)
        return LAKE_DOOR + call - FIRST_LAKE;
    if (call >= FIRST_PARLOR)
        return parlorDoor(call - FIRST_PARLOR);
    return call < FIRST_VISIT ? CALL_DOOR + call : VISIT_DOOR + call - FIRST_VISIT;
}
// On these two streets the buildings came before the visiting hours.
// A door seam belongs to the wall just behind the actual doorstep. Leave
// the other walls to the fishers and the guest bed.
static int doorstep(int area, float x, float z) {
    for (int call = 0; call < FIRST_LAKE; call++) {
        int site = callDoor(call);
        const Site *s = sites + site;
        if (s->area == area && dist(x - s->x, z - s->z) < 1.5f)
            return site;
    }
    return -1;
}
int saltDoor(const TideHouse *h) {
    return doorstep(FIELD, h->x + tideFront(h) * h->w, h->z);
}
int nestDoor(const CryptWall *h) {
    float a = atan2f(-h->x, LAKE_Z - h->z);
    return doorstep(UNDERDEEP, h->x + 1.2f * h->wide * sinf(a), h->z + 1.2f * h->deep * cosf(a));
}
int callOut(int call) {
    if (call >= FIRST_LAKE)
        return LAKE_OUT + call - FIRST_LAKE;
    if (call >= FIRST_PARLOR)
        return PARLOR_OUT + call - FIRST_PARLOR;
    return call < FIRST_VISIT ? CALL_OUT + call : VISIT_OUT + call - FIRST_VISIT;
}
int callAgain(int call) {
    if (call >= FIRST_LAKE)
        return LAKE_AGAIN + call - FIRST_LAKE;
    if (call >= FIRST_PARLOR)
        return PARLOR_AGAIN + call - FIRST_PARLOR;
    return call < FIRST_VISIT ? CALL_AGAIN + call : VISIT_AGAIN + call - FIRST_VISIT;
}
static const Task *homesWay(int from, int to) {
    static Task in[HOUSEHOLDS], out;
    int inside = houseOf(from), wanted = houseOf(to);
    if (inside >= 0) {
        out = (Task){0, HOUSE_OUT + inside, sites[HOUSE_OUT + inside].name};
        return &out;
    }
    if (wanted < 0 || from != FIELD)
        return NULL;
    in[wanted] = (Task){0, HOUSE_DOOR + wanted, places[to].name};
    return in + wanted;
}

bool greyWalk(int area) {
    return area >= GREY_MILE && area <= REED_VAULT;
}

bool aboardShip(int area) {
    return area == SHIP_DECK || area == GALLEY;
}

bool inPalace(int a) {
    return a >= WINTER_COURT && a <= WINTER_TABLE;
}
bool inAudience(int a) {
    return a == RELAY_ROOM || a == HIGH_WALK;
}
bool inFurnace(int a) {
    return a >= FIRST_FURNACE && a <= CROCUS_RUN;
}
bool inAbbey(int a) {
    return a >= KILN_YARD && a <= SOUNDING_WELL;
}
const Task *wardensWay(int from, int to) {
    static const Task west = {0, MARCH_OUT, "Back to Owlhold"};
    static const Task east = {0, MARCH_DOOR, "Through the east doors"};
    static const Task south = {0, HOLD_OUT, "Back to Bellbough"};
    static const Task fort = {0, HOLD_DOOR, "East to Owlhold"};
    static const Task down = {0, CHOIR_STEPS, "Down the red steps"};
    static const Task up = {0, CHOIR_OUT, "Back up the red steps"};
    static const Task stairs = {0, CRYPT_OUT, "Back up to the choir"};
    if (from == to)
        return NULL;
    if (from == CRYPT)
        return &stairs;
    if (from == CHOIR)
        return &up;
    if (from == MARCH)
        return to == CHOIR ? &down : &west;
    // A map pin in the practice yard uses the west door. The east
    // doors lead to the March, and the south door back to Bellbough.
    if (from == OWLHOLD && to == DRILL_YARD)
        return roadTo(from, to);
    if (from == OWLHOLD)
        return to == MARCH || to == CHOIR ? &east : &south;
    if (to != MARCH && to != OWLHOLD && to != CHOIR)
        return roadTo(from, to);
    return from == BELLBOUGH ? &fort : roadTo(from, BELLBOUGH);
}

// The one route finder, with the choir's own stairs put in at both ends.
const Task *areaWay(int from, int to) {
    static const Task crypt = {0, CRYPT_DOOR, "The red sign in the choir"};
    static const Task steps = {0, CHOIR_STEPS, "Down the red steps"};
    if (to == CRYPT && from != CRYPT) {
        if (from == CHOIR)
            return &crypt;
        if (from == MARCH)
            return &steps;
        to = CHOIR;
    }
    return wardensWay(from, to);
}

const Task *roadTo(int from, int to) {
    static const Task postEntry[] = {{0, TURN_WAYSIDE, "Old post by the bowls"},
                                {0, TURN_RIVERSIDE, "Post west of the bridge"}};
    // The old road parallels the east road. Use the existing first
    // step including the rooms behind Bellwater and the choir stairs.
    // Compare from the village so neither lookup re-enters this road.
    if (from == HARES_TURN && to != HARES_TURN) {
        static const Task turnGate[] = {{0, TURN_HOME, "West to Brindlewick"},
                                       {0, TURN_FALLS, "East to Bellwater"}};
        const Task *firstStep = to == FIELD ? NULL : areaWay(FIELD, to);
        return turnGate + (firstStep && firstStep->site == EAST_ROAD);
    }
    if (to == HARES_TURN && from != HARES_TURN) {
        if (from == FIELD || from == BELLWATER)
            return postEntry + (from == BELLWATER);
        const Task *firstStep = areaWay(FIELD, from);
        return areaWay(from, firstStep && firstStep->site == EAST_ROAD ? BELLWATER : FIELD);
    }
    static const Task slate = {0, SLATE_ARCH, "Red arch on the King's Road"};
    static const Task backToVale = {0, SLATE_EXIT, "Out to Brindlewick"};
    if (from == TOLL_CUT && to != TOLL_CUT)
        return &backToVale;
    if (to == TOLL_CUT && from != TOLL_CUT) {
        if (from == FIELD)
            return &slate;
        to = FIELD;
    }
    static const Task toothGate = {0, DROVE_SIGN, "Red gate west of Reed's lamp"};
    static const Task pasture = {0, DROVE_OUT, "Out to Brindlewick"};
    if (from == TOOTH_GAP && to != TOOTH_GAP)
        return &pasture;
    if (to == TOOTH_GAP && from != TOOTH_GAP) {
        if (from == FIELD)
            return &toothGate;
        to = FIELD;
    }
    // Always give a way back that works before the lift is released.
    // The tracked palace journey can also use the learned shortcut.
    static const Task chimney = {0, WEST_FLUE, "Up the chimney"};
    static const Task cradle = {0, BRASS_CRADLE, "Palace cradle"};
    static const Task flue = {0, FLUE_OUT, "Down to the works"};
    static const Task sling = {0, CRADLE_OUT, "Down to the relay"};
    static const Task vault = {0, PLUMB_CHAIN, "Down the chain"};
    static const Task chain = {0, BACK_CHAIN, "Up the chain"};
    static const Task stair = {0, COURT_RISE, "First regulator"};
    static const Task toGlass = {0, LOWER_OUT, "Down to the court"};
    static const Task higher = {0, LOWER_RISE, "Second regulator"};
    static const Task lower = {0, UPPER_OUT, "First regulator"};
    static const Task toCouncil = {0, UPPER_RISE, "The speaking table"};
    static const Task descent = {0, RING_DESCENT, "Second regulator"};
    if (from != to) {
        if (from == PLUMB_CELLAR)
            return &chain;
        if (from == WINTER_TABLE)
            return &descent;
        if (from == UPPER_GEAR)
            return to == WINTER_TABLE ? &toCouncil : &lower;
        if (from == LOWER_GEAR)
            return to == UPPER_GEAR || to == WINTER_TABLE ? &higher : &toGlass;
        if (from == WINTER_COURT) {
            if (to == PLUMB_CELLAR)
                return &vault;
            if (inPalace(to))
                return &stair;
            return inAudience(to) ? &sling : &flue;
        }
        if (inPalace(to)) {
            if (from == FIRST_FURNACE)
                return &chimney;
            if (from == RELAY_ROOM)
                return &cradle;
            to = FIRST_FURNACE;
        }
    }
    static const Task relay = {0, RELAY_STEPS, "The relay room"};
    static const Task backToFire = {0, RELAY_BACK, "The First Furnace"};
    static const Task toWalk = {0, WALK_LIFT, "The high walk"};
    static const Task fromWalk = {0, WALK_RETURN, "Down to the relay"};
    if (from != to) {
        if (from == HIGH_WALK)
            return &fromWalk;
        if (from == RELAY_ROOM)
            return to == HIGH_WALK ? &toWalk : &backToFire;
        if (inAudience(to)) {
            if (from == FIRST_FURNACE)
                return &relay;
            to = FIRST_FURNACE;
        }
    }
    static const Task iron = {0, IRON_STAIR, "Down to the works"};
    static const Task courtUp = {0, WORKS_STAIR, "Up to Kiln Yard"};
    static const Task cellarRun = {0, STORE_LADDER, "Into the store"};
    static const Task ring = {0, LADDER_TOP, "Out to the works"};
    static const Task crocusRun = {0, BED_ARCH, "Under the crocuses"};
    static const Task gardenOut = {0, BED_STAIR, "Out to the works"};
    if (from != to) {
        if (from == SUNK_STORE)
            return &ring;
        if (from == CROCUS_RUN)
            return &gardenOut;
        if (from == FIRST_FURNACE)
            return to == SUNK_STORE ? &cellarRun : to == CROCUS_RUN ? &crocusRun : &courtUp;
        if (inFurnace(to)) {
            if (from == KILN_YARD)
                return &iron;
            to = KILN_YARD;
        }
    }
    // The rose is a learned shortcut. These stairs always work, even
    // for a traveler without the third note or a single school.
    static const Task court = {0, KILN_GATE, "Blue door / Kiln Yard"};
    static const Task bread = {0, YARD_LANE, "Out to the bakery"};
    static const Task window = {0, ABBEY_STAIR, "The Glass Abbey"};
    static const Task windowOut = {0, ABBEY_STREET, "Back to Kiln Yard"};
    static const Task choirUp = {0, WINDOW_STAIR, "Stair to the prism"};
    static const Task downGlass = {0, LOFT_RETURN, "Back to the window"};
    static const Task wheel = {0, WET_STAIR, "Stair by the water"};
    static const Task upGlass = {0, CISTERN_STAIR, "Above the well"};
    if (from != to) {
        if (from == SOUNDING_WELL)
            return &upGlass;
        if (from == CHOIR_LOFT)
            return to == SOUNDING_WELL ? &wheel : &downGlass;
        if (from == GLASS_ABBEY)
            return to == CHOIR_LOFT || to == SOUNDING_WELL ? &choirUp : &windowOut;
        if (from == KILN_YARD)
            return inAbbey(to) ? &window : &bread;
        if (inAbbey(to)) {
            if (from == ASHBANK)
                return &court;
            to = ASHBANK;
        }
    }
    static const Task backCut = {0, MILE_OUT, "Back to the post"};
    static const Task mile = {0, HIGH_MILE, "Through the birches"};
    static const Task highWood = {0, WOOD_STAIR, "Above the bellows"};
    static const Task cellar = {0, MILE_HATCH, "Under the wood"};
    static const Task returnMile = {0, WOOD_BACK, "Out to the road"};
    static const Task spiral = {0, REED_UP, "Up the spiral"};
    static const Task hall = {0, WOOD_DOWN, "Down the stairs"};
    static const Task below = {0, REED_DROP, "The tuning room"};
    if (from == REED_VAULT && from != to)
        return &spiral;
    if (from == BIRCH_LOFT && from != to)
        return to == REED_VAULT ? &below : &hall;
    if (from == BELLOWS_HALL && from != to)
        return to == REED_VAULT || to == BIRCH_LOFT ? &highWood : &returnMile;
    if (from == GREY_MILE && from != to)
        return greyWalk(to) ? &cellar : &backCut;
    if (from != to && greyWalk(to)) {
        if (from == CINDER_CUT)
            return &mile;
        to = CINDER_CUT;
    }
    static const Task arch = {0, WHITE_ARCH, "White arch by the waybell"};
    static const Task soot = {0, ASH_OUT, "Back to Emberfall"};
    static const Task ravine = {0, ASH_ROAD, "Follow the pipes uphill"};
    static const Task cut = {0, CUT_OUT, "Back to the bakery"};
    if (from == CINDER_CUT && to != from)
        return &cut;
    if (from == ASHBANK && to != from)
        return to == CINDER_CUT ? &ravine : &soot;
    if ((to == CINDER_CUT || to == ASHBANK) && from != to) {
        if (from == EMBERFALL)
            return &arch;
        to = EMBERFALL;
    }
    static const Task green = {0, PEAR_DOOR, "Green door by the exit"};
    static const Task yardExit = {0, PEAR_OUT, "Through the green door"};
    if (from == PEAR_YARD && to != from)
        return &yardExit;
    if (to == PEAR_YARD && from != to) {
        if (from == INN)
            return &green;
        to = INN;
    }
    static const Task board = {0, SALT_TENDER, "The tender at Saltwake"};
    static const Task returnShore = {0, SHIP_STERN, "Return to Saltwake"};
    static const Task meals = {0, SHIP_STAIR, "Down to the galley"};
    static const Task deck = {0, GALLEY_STAIR, "Up to the deck"};
    static const Task horn = {0, STEP_HORN, "Horn at the right of the stern"};
    static const Task woodBack = {0, STEP_LAND, "Back to the Long Table"};
    if (from == FARSTEP && to != from)
        return &woodBack;
    if (to == FARSTEP && from != to) {
        if (from == SHIP_DECK)
            return &horn;
        to = SHIP_DECK;
    }
    static const Task flag = {0, TOWN_FLAG, "Blue pennant near the stern"};
    static const Task pileBack = {0, PILE_PIER, "Return to the Long Table"};
    if (from == TRESTLE && to != from)
        return &pileBack;
    if (to == TRESTLE && from != to) {
        if (from == SHIP_DECK)
            return &flag;
        to = SHIP_DECK;
    }
    static const Task dunes = {0, SAND_CHART, "The left chart at the bow"};
    static const Task sandBack = {0, SAND_PIER, "Return to the Long Table"};
    static const Task sandWell = {0, SHADE_WELL, "The round well"};
    static const Task sandUp = {0, WELL_LADDER, "The well ladder"};
    if (from == UNDERGLASS && to != from)
        return &sandUp;
    if (from == SUNDRIFT && to != from)
        return to == UNDERGLASS ? &sandWell : &sandBack;
    if ((to == SUNDRIFT || to == UNDERGLASS) && from != to) {
        if (from == SHIP_DECK)
            return &dunes;
        to = SHIP_DECK;
    }
    static const Task inland = {0, RAIN_PASSAGE, "The chart at the bow"};
    static const Task returnBoat = {0, RAIN_JETTY, "Return to the Long Table"};
    if (from == TALLRAIN && to != from)
        return &returnBoat;
    if (to == TALLRAIN && from != to) {
        if (from == SHIP_DECK)
            return &inland;
        to = SHIP_DECK;
    }
    if (from == GALLEY && to != from)
        return &deck;
    if (from == SHIP_DECK && to != from)
        return to == GALLEY ? &meals : &returnShore;
    if (aboardShip(to) && from != to) {
        if (from == FIELD)
            return &board;
        to = FIELD;
    }
    static const Task seedDoor = {0, SEED_DOOR, "The nursery at Osier"};
    static const Task seedExit = {0, NURSERY_OUT, "Back to the shore"};
    if (from == NURSERY && to != from)
        return &seedExit;
    if (to == NURSERY && from != to) {
        if (from == OSIER_TOWN)
            return &seedDoor;
        to = OSIER_TOWN;
    }
    static const Task downLine = {0, DIVER_JETTY, "Down to the theater"};
    static const Task upLine = {0, STAGE_OUT, "Up to Osier"};
    if (from == DROWNED_STAGE && to != from)
        return &upLine;
    if (to == DROWNED_STAGE && from != to) {
        if (from == OSIER_TOWN)
            return &downLine;
        to = OSIER_TOWN;
    }
    static const Task weighDoor = {0, SALT_HATCH, "Weigh house at Saltwake"};
    static const Task weighOut = {0, SCALE_OUT, "Out to Saltwake"};
    if (from == WEIGH_HOUSE && to != from)
        return &weighOut;
    if (to == WEIGH_HOUSE && from != to) {
        if (from == FIELD)
            return &weighDoor;
        to = FIELD;
    }
    static const Task drillDoor = {0, YARD_GATE, "The west yard at Owlhold"};
    static const Task backToHall = {0, DRILL_OUT, "Back into the hall"};
    if (from == DRILL_YARD && to != from)
        return &backToHall;
    if (to == DRILL_YARD && from != to) {
        if (from == OWLHOLD)
            return &drillDoor;
        to = OWLHOLD;
    }
    static const Task room = {0, WEST_DOOR, "The blue door west of the clock"};
    static const Task square = {0, WEST_OUT, "Out to the square"};
    if (from == WEST_ROOM && to != from)
        return &square;
    if (to == WEST_ROOM && from != to) {
        if (from == KINGS_REST)
            return &room;
        to = KINGS_REST;
    }
    // The March is reached through the wardens' hall, not under an arch.
    static const Task fort = {0, HOLD_DOOR, "East to Owlhold"};
    static const Task west = {0, HOLD_OUT, "Out to Bellbough"}, east = {0, MARCH_DOOR, "The big east doors"};
    static const Task out = {0, MARCH_OUT, "Back to Owlhold"};
    static const Task gate = {0, BRIAR_GATE, "The red sign in Blackroot"};
    static const Task leave = {0, BRIAR_OUT, "Back to Blackroot"};
    static const Task further = {0, WILD_GATE, "Past Old Hedge's roses"};
    static const Task home = {0, WILD_OUT, "Back to Briar Edge"};
    static const Task crown = {0, THORN_DOOR, "The door with the crown"};
    static const Task outside = {0, COURT_OUT, "Back to the Thornwild"};
    static const Task inn = {0, INN_DOOR, "The inn by the road"};
    static const Task yard = {0, INN_EXIT, "Out to Bellwater"};
    static const Task stairs = {0, CELLAR_STAIRS, "Up the cellar stairs"};
    static const Task hatch = {0, INN_HATCH, "The cellar hatch"};
    static const Task warm = {0, EMBER_GATE, "The warm crack in the Spine"};
    static const Task snow = {0, EMBER_OUT, "Out to the White Spine"};
    static const Task lift = {0, MINE_LIFT, "Down the lift"};
    static const Task up = {0, MINE_UP, "Up the lift"};
    static const Task sign = {0, WORKINGS_GATE, "Nub's red sign"};
    static const Task lamp = {0, WORKINGS_OUT, "Back to Emberfall"};
    static const Task lid = {0, DEEP_LID, "The round lid in the mine"};
    static const Task climb = {0, DEEP_UP, "Up to the Listening Mine"};
    static const Task curtain = {0, PILLOW_DOOR, "Through the quiet curtain"};
    static const Task back = {0, PILLOW_OUT, "Back through the curtain"};
    static const Task small = {0, UNLIT_GATE, "The small red sign"};
    static const Task lamps = {0, UNLIT_OUT, "Back to Hushwater"};
    if (from == UNLIT_ROOMS && to != UNLIT_ROOMS)
        return &lamps;
    static const Task gap = {0, SEA_CRACK, "Through the new gap"};
    static const Task shore = {0, COAST_OUT, "Back through the gap"};
    static const Task mouth = {0, CAVE_MOUTH, "Into the tide caves"};
    static const Task stars = {0, STAR_DOOR, "The old observatory"};
    static const Task starsOut = {0, STAR_OUT, "Out to the island"};
    static const Task flats = {0, CAVE_OUT, "Out to the flats"};
    static const Task mirrors = {0, LOOK_GATE, "The red sign in the caves"};
    static const Task caves = {0, LOOK_OUT, "Back to the caves"};
    static const Task sail = {0, CITY_RAFT, "Take the big raft"};
    static const Task quay = {0, QUAY_RAFT, "The raft home"};
    static const Task palace = {0, PALACE_DOOR, "Into the palace"};
    static const Task hallOut = {0, PALACE_OUT, "Out to the square"};
    static const Task loft = {0, LOFT_STAIRS, "Up to the sun loft"};
    static const Task loftDown = {0, LOFT_DOWN, "Down to the hall"};
    static const Task armory = {0, ARMORY_GATE, "The red sign by the palace"};
    static const Task armoryOut = {0, ARMORY_OUT, "Back to the square"};
    static const Task round = {0, ROUND_DOOR, "The little door"};
    static const Task roundOut = {0, ROUND_OUT, "Out to the long hall"};
    static const Task store = {0, STORE_STAIRS, "Down to the sunlight store"};
    static const Task storeUp = {0, STORE_UP, "Up to the round room"};
    static const Task winter = {0, WINTER_DOOR, "The red sign in the hall"};
    static const Task osierIn = {0, OSIER_STEPS, "The little boat by the old landing"}, osierOut = {0, OSIER_OUT, "Back to the old landing"};
    static const Task gullyIn = {0, GULLY_GATE, "The red sign up on the White Spine"}, gullyOut = {0, GULLY_OUT, "Out to the White Spine"};
    static const Task isleIn = {0, HOMEWARD_LAMP, "The lamp by Rime's nest"}, isleOut = {0, ISLE_FLIGHT, "Fly home with Rime"};
    static const Task winterOut = {0, WINTER_OUT, "Out to the warm"};
    static const Task ladder = {0, ATTIC_DOWN, "Down the ladder"}, garden = {0, SUN_OUT, "Out to the garden"};
    static const Task glass = {0, SUN_DOOR, "The sunroom"}, cottage = {0, COTTAGE, "Your cottage"}, rungs = {0, ATTIC_LADDER, "Up to the loft"};
    static const Task under = {0, CELLAR_HATCH, "Down under the rug"}, upstairs = {0, CELLAR_OUT, "Up to the cottage"};
    static const Task bigDoor = {0, BIG_DOOR, "Into the big room"}, bigOut = {0, BIG_OUT, "Back to the cottage"}, yardDoor = {0, YARD_DOOR, "Out to the yard"}, indoors = {0, YARD_OUT, "Back indoors"}, bookcase = {0, SNUG_DOOR, "Through the bookcase"}, bigAgain = {0, SNUG_OUT, "Back to the big room"};
    static const Task lane = {0, LANE_GATE, "The gate at the back of the yard"}, down = {0, LANE_OUT, "Down the lane, and home"}, shed = {0, SHED_DOOR, "The Making Shed"}, fairAgain = {0, SHED_OUT, "Out to the fair"};
    static const Task stile = {0, HILL_STILE, "The stile, on the west side of the yard"}, offHill = {0, HILL_OUT, "Over the stile, and home"};
    static const Task office = {0, OFFICE_DOOR, "The door under the tower"}, offOffice = {0, OFFICE_OUT, "Out to Hop Hill"}, oldRoad = {0, ROAD_DOOR, "The round door"}, offRoad = {0, ROAD_BACK, "Back to the post office"};
    static const Task warmIn = {0, WARM_RIDE, "Down the old road, with Parcel"}, warmOut = {0, WARM_HOME, "Back to the old post road"};
    static const Task airIn = {0, WIND_BOARD, "Ring for a ride"}, airOut = {0, AIRING_OUT, "Fly down to Hop Hill"};
    static const Task roostOut = {0, ROOST_OUT, "Out to the cottage"}, roostIn = {0, ROOST_DOOR, "Into the Dragon House"};
    if (from == DRAGON_HOUSE && to != from)
        return &roostOut;
    if (to == DRAGON_HOUSE && from != to) {
        if (from == FIELD)
            return &roostIn;
        to = FIELD;
    }
    static const Task loftOut = {0, LOFT_OUT, "Fly down to Hop Hill"};
    if (from == REED_LOFT && to != from)
        return &loftOut;
    if (to == REED_LOFT && from != to) {
        // Before the chute opens both rooms have to go via the hill.
        static const Task loftIn = {0, WIND_BOARD, "Ride to the Reed Loft"};
        if (from == HOP_HILL)
            return &loftIn;
        to = HOP_HILL;
    }
    if (from == AIRING && to != from)
        return &airOut;
    if (from == HOP_HILL && to == AIRING)
        return &airIn;
    if (to == AIRING && from != to)
        to = HOP_HILL;
    if (from == WARM_ROCK && to != from)
        return &warmOut;
    if (from == OLD_ROAD && to != from)
        return to == WARM_ROCK ? &warmIn : &offRoad;
    if (from == SORTING_ROOM && to != from)
        return to == OLD_ROAD || to == WARM_ROCK ? &oldRoad : &offOffice;
    if (from == HOP_HILL && to != from)
        return to == SORTING_ROOM || to == OLD_ROAD || to == WARM_ROCK ? &office : &offHill;
    if ((to == HOP_HILL || to == SORTING_ROOM || to == OLD_ROAD || to == WARM_ROCK) && from != to) {
        if (from == BACK_YARD)
            return &stile;
        to = BACK_YARD;
    }
    if (from == SHED_ROOM && to != from)
        return &fairAgain;
    if (from == SNOW_FAIR && to != from)
        return to == SHED_ROOM ? &shed : &down;
    if (to == SNOW_FAIR || to == SHED_ROOM) {
        if (from == BACK_YARD)
            return &lane;
        if (from != to)
            to = BACK_YARD;
    }
    if (from == SNUG && to != from)
        return &bigAgain;
    if (from == BACK_YARD && to != from)
        return &indoors;
    if (from == BIG_ROOM && to != from)
        return to == BACK_YARD ? &yardDoor : to == SNUG ? &bookcase : &bigOut;
    if (from == HOME && (to == BIG_ROOM || to == BACK_YARD || to == SNUG))
        return &bigDoor;
    if (ownRoom(from) && to != from)
        return from == SUNROOM ? &garden : from == TREASURE_HALL ? &upstairs : &ladder;
    if (ownRoom(to) && to != from) {
        if (from == HOME && to == COTTAGE_LOFT)
            return &rungs;
        if (from == HOME && to == TREASURE_HALL)
            return &under;
        if (from == FIELD)
            return to == SUNROOM ? &glass : &cottage;
        to = FIELD;
    }
    // Your own front door, and the Copper Kettle's.
    static const Task kettle = {0, DOOR, "Into the Copper Kettle"}, street = {0, RETURN, "Out to Brindlewick"}, step = {0, LEAVE, "Out to Brindlewick"};
    if ((from == HOME || from == INN) && to != from)
        return from == HOME ? &step : &street;
    if ((to == HOME || to == INN) && to != from) {
        if (from == FIELD)
            return to == HOME ? &cottage : &kettle;
        to = FIELD;
    }
    // Twenty-four doors in eight other places, on the same plan.
    if (from != to && callOf(from) >= 0) {
        static Task outward;
        outward = (Task){0, callOut(callOf(from)), sites[callOut(callOf(from))].name};
        return &outward;
    }
    if (from != to && callOf(to) >= 0) {
        static Task in[ANY_CALL];
        int call = callOf(to);
        if (from == callTown(call)) {
            in[call] = (Task){0, callDoor(call), places[to].name};
            return in + call;
        }
        to = callTown(call);
        if (from == to)
            return NULL;
    }
    if (from != to && (houseOf(from) >= 0 || (houseOf(to) >= 0 && from == FIELD)))
        return homesWay(from, to);
    if (houseOf(to) >= 0)
        to = FIELD;
    if (from == OWLHOLD && to != OWLHOLD)
        return to == MARCH || to == CHOIR || to == CRYPT ? &east : &west;
    static const Task halfPot = {0, HALF_POT, "Take the big spoon"}, seaPot = {0, SEA_POT, "Take the big spoon"}, playPot = {0, PLAY_POT, "Take the big spoon"}, topsyPot = {0, TOPSY_POT, "Take the big spoon"}, overIt = {0, TURN_OVER, "Hold the rope and turn over"}, overBack = {0, TURN_BACK, "Turn back over"}, umPot = {0, UM_POT, "Take the big spoon"}, cupIn = {0, CUPBOARD_DOOR, "Open the cupboard"}, cupOut = {0, CUPBOARD_OUT, "Out into the light"}, schoolIn = {0, SCHOOL_DOOR, "Into the school"}, schoolOut = {0, HALLWAY_OUT, "Out to the playground"}, spoutUp = {0, WATERSPOUT, "Go up the waterspout"}, spoutDown = {0, SPOUT_DOWN, "Down the waterspout"}, spoon = {0, POT_WHEEL, "Take the big spoon"}, potOut = {0, POT_OUT, "Out by the round door"}, potStep = {0, POT_STEP, "Climb aboard the teapot"};
    static const Task gapIn = {0, DARK_GAP, "Go into the dark bit"}, gapOut = {0, DARK_OUT, "Out to Nought's"};
    if (from == DARK_BIT && to != from)
        return &gapOut;
    if (to == DARK_BIT && from == STARLESS)
        return &gapIn;
    if (to == DARK_BIT && from != to)
        to = STARLESS;
    if (from == BACK_CUPBOARD && to != from)
        return &cupOut;
    if (from == UM && to != from)
        return to == BACK_CUPBOARD ? &cupIn : &umPot;
    if (to == BACK_CUPBOARD && from != to)
        to = UM;
    if (from == TOPSIDE && to != from)
        return &overBack;
    if (from == TOPSY && to != from)
        return to == TOPSIDE ? &overIt : &topsyPot;
    if (to == TOPSIDE && from != to)
        to = TOPSY;
    if (from == LONG_HALLWAY && to != from)
        return &schoolOut;
    if (from == DAWDLE && to != from)
        return to == LONG_HALLWAY ? &schoolIn : &playPot;
    if (to == LONG_HALLWAY && from != to)
        to = DAWDLE;
    if (from == HIGH_TIDE && to != from)
        return &spoutDown;
    if (from == DRIP_END && to != from)
        return to == HIGH_TIDE ? &spoutUp : &seaPot;
    if (to == HIGH_TIDE && from != to)
        to = DRIP_END;
    if (from == HALFWAY && to != from)
        return &halfPot;
    if (from == TEAPOT_ROOM && to != from)
        return to == HALFWAY || to == DRIP_END || to == DAWDLE || to == TOPSY || to == UM ? &spoon : &potOut;
    if (to == HALFWAY || to == DRIP_END || to == DAWDLE || to == TOPSY || to == UM || to == TEAPOT_ROOM) {
        if (from == STARLESS)
            return &potStep;
        if (from != to)
            to = STARLESS;
    }
    if (from == STARLESS && to != STARLESS)
        return &isleOut;
    if (to == STARLESS && from != STARLESS) {
        if (from == SPINE)
            return &isleIn;
        to = SPINE;
    }
    if (from != to && hollowOf(from) >= 0) {
        static Task out;
        out = (Task){0, HOLLOW_OUT + hollowOf(from), sites[HOLLOW_OUT + hollowOf(from)].name};
        return &out;
    }
    if (from != to && hollowOf(to) >= 0) {
        static Task in;
        int k = hollowOf(to);
        in = (Task){0, HOLLOW_GATE + k, sites[HOLLOW_GATE + k].name};
        if (from == nuisances[k].land)
            return &in;
        to = nuisances[k].land;
    }
    if (from == OSIER_TOWN && to != OSIER_TOWN)
        return &osierOut;
    if (to == OSIER_TOWN && from != OSIER_TOWN) {
        if (from == FIELD)
            return &osierIn;
        to = FIELD;
    }
    if (from == GULLY && to != GULLY)
        return &gullyOut;
    if (to == GULLY && from != GULLY) {
        if (from == SPINE)
            return &gullyIn;
        to = SPINE;
    }
    if (from == BAD_WINTER && to != BAD_WINTER)
        return &winterOut;
    if (from == SUN_STORE && to != SUN_STORE)
        return &storeUp;
    if (from == ROUND_ROOM && to != ROUND_ROOM)
        return to == SUN_STORE ? &store : &roundOut;
    if (to >= ROUND_ROOM && to <= BAD_WINTER && from != to) {
        if (from == LONG_HALL)
            return to == BAD_WINTER ? &winter : &round;
        to = LONG_HALL;
    }
    if (from == ARMORY && to != ARMORY)
        return &armoryOut;
    if (from == SUN_LOFT && to != SUN_LOFT)
        return &loftDown;
    if (from == LONG_HALL && to != LONG_HALL)
        return to == SUN_LOFT ? &loft : &hallOut;
    if (from == KINGS_REST && to != KINGS_REST)
        return to == ARMORY ? &armory : to == LONG_HALL || to == SUN_LOFT ? &palace : &quay;
    if (to >= KINGS_REST && to <= ARMORY && from != to) {
        if (from == GLASS_COAST)
            return &sail;
        to = GLASS_COAST;
    }
    if (from == LOOKING_ROOMS && to != LOOKING_ROOMS)
        return &caves;
    if (from == TIDE_CAVES && to != TIDE_CAVES)
        return to == LOOKING_ROOMS ? &mirrors : &flats;
    if (from == OBSERVATORY && to != OBSERVATORY)
        return &starsOut;
    if (from == GLASS_COAST && to != GLASS_COAST) // The tide has its own say. See overWater.
        return to == OBSERVATORY ? &stars : to == TIDE_CAVES || to == LOOKING_ROOMS ? &mouth : &shore;
    if (to >= GLASS_COAST && to <= LOOKING_ROOMS && from != to) {
        if (from == PILLOW)
            return &gap;
        to = PILLOW;
    }
    if (from == PILLOW && to != PILLOW)
        return &back;
    if (from == UNDERDEEP && to != UNDERDEEP)
        return to == PILLOW ? &curtain : to == UNLIT_ROOMS ? &small : &climb;
    if (to >= UNDERDEEP && to <= UNLIT_ROOMS && from != to) {
        if (from == LISTENING_MINE)
            return &lid;
        to = LISTENING_MINE;
    }
    if (from == OLD_WORKINGS && to != OLD_WORKINGS)
        return &lamp;
    if (from == LISTENING_MINE && to != LISTENING_MINE)
        return &up;
    if (from == EMBERFALL && to != EMBERFALL)
        return to == LISTENING_MINE ? &lift : to == OLD_WORKINGS ? &sign : &snow;
    if (to >= EMBERFALL && to <= OLD_WORKINGS && from != to) {
        if (from == SPINE)
            return &warm;
        to = SPINE;
    }
    if (from == INN_CELLAR && to != INN_CELLAR)
        return &stairs;
    if (from == ROADHOUSE && to != ROADHOUSE)
        return to == INN_CELLAR ? &hatch : &yard;
    if (to == ROADHOUSE || to == INN_CELLAR) {
        if (from == BELLWATER)
            return &inn;
        to = BELLWATER;
    }
    if (from == THORN_COURT && to != THORN_COURT)
        return &outside;
    if (from == THORNWILD && to == THORN_COURT)
        return &crown;
    if (to == THORN_COURT && from != THORN_COURT)
        to = THORNWILD;
    if (from == THORNWILD && to != THORNWILD)
        return &home;
    if (from == BRIAR && to == THORNWILD)
        return &further;
    if (to == THORNWILD && from != THORNWILD)
        to = BRIAR;
    if (from == MARCH && to != MARCH)
        return &out;
    if (to == BRIAR && from != BRIAR) {
        if (from == BLACKROOT)
            return &gate;
        to = BLACKROOT;
    }
    if ((to == MARCH || to == OWLHOLD) && from != to) {
        if (from == BELLBOUGH)
            return &fort;
        to = BELLBOUGH;
    }
    if (from == BRIAR && to != BRIAR)
        return &leave;
    static const Task explore = {0, -1, "Explore the valley"};
    int route = first[head[from]][head[to]];
    return route ? &directions[route - 1] : &explore;
}
bool gateBlocked(int area, float x, float z, float r) {
    if ((unsigned)area >= AREAS)
        return false;
    for (int k = head[area]; k; k = nextGate[k]) {
        const Gate *g = &gates[k - 1];
        const Site *s = sites + g->site;
        float u = fabsf(x - s->x), v = fabsf(z - s->z);
        if ((g->dx ? u : v) < .53f + r && fabsf((g->dx ? v : u) - 2.085f) < .52f + r)
            return true;
    }
    return false;
}
