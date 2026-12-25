#include "game.h"
#include <math.h>

// Where everything is at Osier: what's dry, what isn't, and where the boat goes.
const char *const boatNames[BOAT_NAMES] = {"The Left Sock", "Not Sinking", "The Goose", "Seven and a Half", "Soup", "Good Morning", "The Other Way", "Hold My Hat"};
const Deck decks[] = {{0, -5, 1.4f, 6.2f}, {0, 4.4f, 3.7f, 3.5f}, {-6, 4, 2.6f, 1.5f}, {6, 4, 2.6f, 1.5f}, {-10.1f, 4, 2, 3.2f}, {10.1f, 4, 2, 3.2f},
                      {0, 9, 1.4f, 1.4f}, {0, 11.6f, 3.6f, 1.7f}, {9, 0, .95f, 1.3f}};
const int deckCount = COUNT(decks);
const Point lakeHouses[LAKE_HOUSES] = {{-14.9f, 4}, {14.9f, 4}, {0, 16.1f}};
bool raised(const Save *p, int k) {
    return p->lake & (unsigned)RAISED << k;
}
int hullName(const Save *p) {
    return p->lake / HULL_NAME & 7;
}
bool rowing(const Game *g) {
    return g->osier.aboard && g->p.area == OSIER_TOWN;
}
// The nearest dry thing, whether it's a board or the bank. She knows her own way home.
static bool ashore(const Game *g, Point *at) {
    for (float r = 1; r < 3; r += .2f)
        for (int k = 0; k < 24; k++) {
            Point m = {g->osier.x + r * sinf(k * PI / 12), g->osier.z + r * cosf(k * PI / 12)};
            if (solid(OSIER_TOWN, m.x, m.z, .4f))
                continue;
            *at = m;
            return true;
        }
    return false;
}
Point tieUp(const Game *g) {
    Point at = {MOOR_X, -.6f};
    ashore(g, &at);
    return at;
}
Site lakeSite(const Game *g, Site s, int id) {
    static const char *const timber[LAKE_HOUSES] = {"Timber for the Tin House   40 coins", "Timber for the Boat House   60 coins", "Timber for the Glass House   80 coins"};
    if (id >= LAKE_SIGN && id < LAKE_SIGN + LAKE_HOUSES)
        s.name = raised(&g->p, id - LAKE_SIGN) ? "Paint the roof" : timber[id - LAKE_SIGN];
    if (id >= MOTH_LAMP && id < MOTH_LAMP + MOTH_LAMPS && (g->p.lake & (unsigned)GRANTED << CAL_WISH || g->osier.lamps >> (id - MOTH_LAMP) & 1))
        s.name = "A lamp, and its moth";
    if (id >= SUN_PLATE && id < SUN_PLATE + SUN_PLATES && g->p.lake & (unsigned)GRANTED << NELL_WISH)
        s.name = "Hop";
    if (id == ROW_BOAT) {
        s.name = rowing(g) ? "Tie up" : g->p.lake & MY_BOAT ? boatNames[hullName(&g->p)] : "An empty mooring";
        if (rowing(g))
            s.x = tieUp(g).x, s.z = tieUp(g).z;
    }
    return s;
}

bool boatClear(float x, float z) {
    if (fabsf(x) > 21.8f || z < OSIER_SHORE + 1.2f || z > 23.6f)
        return false;
    for (int i = 0; i < deckCount; i++)
        if (fabsf(x - decks[i].x) < decks[i].w + .8f && fabsf(z - decks[i].z) < decks[i].d + .8f)
            return false;
    for (int i = 0; i < LAKE_HOUSES; i++)
        if (fabsf(x - lakeHouses[i].x) < 3.8f && fabsf(z - lakeHouses[i].z) < 3.8f)
            return false;
    return true;
}
bool osierSolid(int area, float x, float z, float r, float height) {
    static const float edge[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
    if (area != OSIER_TOWN)
        return false;
    for (int i = 0; i < LAKE_HOUSES; i++)
        if (fabsf(x - lakeHouses[i].x) < 2.9f + r && fabsf(z - lakeHouses[i].z) < 2.9f + r)
            return true;
    if (height > .5f) // You can see over water
        return false;
    for (int k = 0; k < 4; k++) { // All four toes on something dry
        float u = x + .7f * r * edge[k][0], v = z + .7f * r * edge[k][1];
        bool dry = v < OSIER_SHORE;
        for (int i = 0; i < deckCount && !dry; i++)
            dry = fabsf(u - decks[i].x) <= decks[i].w && fabsf(v - decks[i].z) <= decks[i].d;
        if (!dry)
            return true;
    }
    return false;
}
