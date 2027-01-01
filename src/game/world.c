#include "fieldmagic.h"
#include "awning.h"
#if defined(__APPLE__)
#include "standing.h"
#endif
const House houses[] = {
    {-9, -10, 3, 3, 4, 0xb74f3c}, {10, -12, 3.6, 3, 3.5, 0x315769}, {-12, 5, 4, 3, 4.8, 0x9c4145},
    {12, 6, 3.3, 3, 3, 0xc76c36}, {-7, 16, 3, 2.8, 3.1, 0x37677a},  {17, 17, 3, 3, 4, 0x90425a},
    {-23, -2, 3, 3, 4, 0x425477}, {26, -6, 4, 3, 4.5, 0xa43e32},    {-20, -19, 3, 3, 3, 0x567273}};
const int nhouses = COUNT(houses);

// Four-metre buckets keep local collision and line checks independent of
// the number of trees in the valley. Zero is an empty list, IDs are 1-based.

static int bucket(float v) {
    return (int)clamp(floorf(v * .25f) + 16, 0, BUCKETS - 1);
}
static void indexTrees(Grove *woods) {
    memset(woods->bins, 0, sizeof woods->bins);
    for (int i = 0; i < woods->count; i++) {
        Tree t = woods->trees[i];
        int16_t *b = &woods->bins[bucket(t.x)][bucket(t.z - 25)];
        woods->next[i] = *b;
        *b = i + 1;
    }
}
enum { BELOW_RAILS = -4 };
static bool treesBlock(const Grove *woods, float x, float z, float r, float height, bool camera) {
    float pad = 1.6f + r;
    int i0 = bucket(x - pad), i1 = bucket(x + pad), j0 = bucket(z - pad - 25),
        j1 = bucket(z + pad - 25);
    for (int i = i0; i <= i1; i++)
        for (int j = j0; j <= j1; j++)
            for (int k = woods->bins[i][j] - 1; k >= 0; k = woods->next[k] - 1) {
                Tree t = woods->trees[k];
                // The renderer removes intervening tree spans for the shoulder
                // camera. Keep boulders solid, and never let arrows pass trunks.
                if ((camera && t.kind != 4) || (woods==grove(FIELD) && height>7.7f*t.size))
                    continue;
                float w = r + (t.kind == 4 ? 1.02f : .26f) * t.size;
                float dx = x - t.x, dz = z - t.z;
                if (dx * dx + dz * dz < w * w && (t.kind != 4 || height < 1.3f * t.size))
                    return true;
            }
    return false;
}
static unsigned seed;
static float rnd(void) {
    seed = seed * 1664525u + 1013904223u;
    return (seed >> 8) * (1.f / 16777216);
}
float road(float z) {
    return z < 0    ? 1.6f * sinf(z * .18f)
           : z < 31 ? 0
                    : 8 * clamp((z - 31) / 36, 0, 1) + 3 * sinf((z - 31) * .17f);
}
float terrainVertex(float x, float z) {
    if (dist(x, z - 25) > 52)
        return fieldSample((int)x, (int)z);
    float h = clamp((fabsf(x) - 15) * .08f, 0, 1) * (1.5f + sinf(x * .16f) + sinf(z * .24f)) +
              clamp((z - 33) * .09f, 0, 1) * (2 + .8f * sinf(x * .22f) + .6f * cosf(z * .3f));
    return h * clamp((fabsf(z - 28) - 4) / 6, 0, 1) - 1.2f * clamp((4 - fabsf(z - 28)) / 2, 0, 1);
}
// The camera, feet and follow-up collision probes often touch the same
// triangle. Only its immutable grid heights are shared. Do the original
// interpolation at the exact query point, including on a page boundary.
static float heightAt(float x, float z) {
    typedef struct {
        float x, z, height;
        bool valid;
    } Vertex;
    static Vertex recent[4][4];
    Vertex *v = &recent[((unsigned)(int)x >> 1) & 3][((unsigned)(int)z >> 1) & 3];
    if (!v->valid || x != v->x || z != v->z)
        *v = (Vertex){x, z, terrainVertex(x, z), true};
    return v->height;
}
// Match the diagonal used by terrain(), including on sloped ground.
float ground(float x, float z) {
    typedef struct {
        int i, j;
        bool valid;
        float sw, se, nw, ne;
    } Square;
    static Square recent[4][4];
    int i = fieldFloor(x * .5f), j = fieldFloor(z * .5f);
    float u = i * 2.f, v = j * 2.f;
    float a = (x - u) * .5f, b = (z - v) * .5f;
    if (a == 0 && b == 0)
        return heightAt(u, v);
    Square *s = &recent[(unsigned)i & 3][(unsigned)j & 3];
    if (!s->valid || i != s->i || j != s->j) {
        *s = (Square){i, j, true, heightAt(u, v), heightAt(u + 2, v),
                      heightAt(u, v + 2), heightAt(u + 2, v + 2)};
    }
    if (a > b)
        return s->sw * (1 - a) + s->se * (a - b) + s->ne * b;
    return s->sw * (1 - b) + s->nw * (b - a) + s->ne * a;
}
// Tallrain. Three banks, two channels. The rapids run across the map, so
// each riverbed is level. Put the climbs on dry land and keep all six
// crossings open, even without resin, magic or a traveling companion.
float rainHeight(float z) {
    return clamp((z + 18) * .24f, 0, 1.44f) + clamp((z + 7) * .16f, 0, 1.12f) +
           clamp((z - 2) * .22f, 0, 1.54f) + clamp((z - 15) * .25f, 0, 1.5f);
}

const RainTree *rainTrees(int *count) {
    static const RainTree trees[] = {
        {-27, -29, .95f}, {-23, -18, .54f}, {-19, -31, 1.04f}, {-14, -30, .52f}, {-10, -19, .68f},
        {-6, -23, .41f},  {-4, -17, .81f},  {5, -24, .64f},    {11, -18, .52f},  {16, -29, .97f},
        {20, -31, .54f},  {25, -19, .58f},  {27, -24, .75f},   {-26, 5, .81f},   {-23, -4, .63f},
        {-17, 6, 1.07f},  {-11, 1, .6f},    {-4, 6, .48f},     {5, -3, .82f},    {9, 7, .56f},
        {12, 3, .43f},    {19, -5, .59f},   {23, 6, .82f},     {26, -1, .97f},   {-25, 22, .92f},
        {-25, 32, 1.21f}, {-21, 28, .53f},  {-13, 31, .85f},   {-10, 18, .6f},   {-6, 25, .48f},
        {-4, 32, 1.02f},  {9, 33, .82f},    {11, 22, .77f},    {16, 31, .65f},   {21, 19, .64f},
        {27, 27, 1.13f},  {24, 33, .82f}};
    *count = COUNT(trees);
    return trees;
}
bool rainSolid(float x, float z, float r, float h) {
    if (h < .58f && (fabsf(z + 9.5f) < 1.5f + r || fabsf(z - 12.5f) < 1.5f + r))
        return fabsf(x) > 1.8f - r && fabsf(fabsf(x) - 15) > 1.8f - r;
    int n;
    const RainTree *trees = rainTrees(&n);
    if (h < 7)
        for (int i = 0; i < n; i++) {
            const RainTree *t = trees + i;
            float dx = x - t->x, dz = z - t->z, w = r + t->r;
            if (dx * dx + dz * dz < w * w)
                return true;
        }
    return false;
}

// The half buried clocks and the wharf sit on level shelves. Join the
// shelves on the two metre seams used by the sand mesh.
float duneHeight(float x, float z) {
    float high = clamp((z + 18) * .125f, 0, 1.5f);
    float rise = clamp((z - 10) * .1875f, 0, 1.5f);
    float lip = clamp((fabsf(x) - 22) * .25f, 0, 2);
    return high + rise + lip;
}
float surface(int area, float x, float z) {
    if (area == TRESTLE || area == FARSTEP)
        return 0;
    if (area == SUNDRIFT)
        return duneHeight(x, z);
    if (area == UNDERGLASS)
        return clamp((z - 4) * .25f, 0, 1.5f);
    if (area == TALLRAIN)
        return rainHeight(z);
    if (area == ORRERY)
        return clamp((z - 3.5f) * .5f, 0, 4);
    if (area == NIGHT_ROOM)
        return clamp(z * .375f, 0, 1.5f);
    if (area == EMBER_RISE)
        return clamp((z + 5) * .4f, 0, 6);
    if (area == GREAT_HALL)
        return clamp((x - 1.6f) * .46f, 0, 1.38f);
    if (area == RAIN_STAIR)
        return clamp((z + 8) * .25f, 0, 4);
    if (!outside(area))
        return 0;
    if (area == MARCH) // Over open water the lens stays clear of the swell.
        return marchStreet(x, z) > -.3f ? marchFloor(x, z) : .3f;
    if (area == BELLBOUGH && z >= CUT_SOUTH && z <= CUT_NORTH && fabsf(x) <= 2.2f)
        return ropeFloor(z);
    if (area == SPINE && fabsf(x) < 1.87f && z > 9.28f && z < 12.67f)
        return 5.02f;
    if (area == BELLWATER && fabsf(x) < 5.5f && fabsf(z - 12) < 2.12f)
        return .27f;
    if (area == BELLWATER && x >= -6.4f && x <= 1.57f && fabsf(z - 58.28f) < 1.26f)
        return .218f;
    if (area != FIELD)
        return countryGround(area, x, z);
    return bridgeFloor(x, z);
}

static bool box(float x, float z, float a, float b, float w, float d, float r) {
    return fabsf(x - a) < w + r && fabsf(z - b) < d + r;
}
static bool buildings(float x, float z, float r, float height) {
    for (int i = 0; i < nhouses; i++) {
        House h = houses[i];
        if (height<h.h+4.68f && box(x, z, h.x, h.z, h.w, h.d, r))
            return true;
    }
    return (height<24.8f && dist(x - 8, z - 69) < 4 + r) || (height<10.8f && box(x, z, -3, 1, 1.45, 1.45, r));
}
void world(void) {
    connectRoads();
    Grove *woods = grove(FIELD);
    seed = 81;
    woods->count = 0;
    for (int k = 0; k < 1800 && woods->count < CANOPY; k++) {
        float x = rnd() * 120 - 60, z = rnd() * 124 - 38;
        if (dist(x, z - 25) > 63 || fabsf(z - 28) < 4 || fabsf(x - road(z)) < 3.3f ||
            buildings(x, z, 2,0) || (fabsf(x) < 15 && z > -19 && z < 20))
            continue;
        bool ok = true;
        for (int i = 0; i <= CHIMES; i++)
            if (!sites[i].area && dist(x - sites[i].x, z - sites[i].z) < 3)
                ok = false;
        for (int i = 0; i < woods->count; i++)
            if (dist(x - woods->trees[i].x, z - woods->trees[i].z) < 2.6f)
                ok = false;
        if (ok)
            woods->trees[woods->count++] = (Tree){x, z, .65f + rnd() * .8f, (int)(rnd() * 5)};
    }
    // Clear roads and the wagon's working yard after placement, so even a tree
    // growing through the old cart keeps its place in the seed stream.
    int kept = 0;
    for (int i = 0; i < woods->count; ++i) {
        Tree t = woods->trees[i];
        bool yard = box(t.x, t.z, -8.54f, -22.45f, 4.42f, 3.63f, 0);
        // Keep sight of the low supper table and its bench from both roads.
        // Preserve the sequence of the older woods outside this little clearing.
        if (box(t.x, t.z, AVIS_CAMP_X + 1.48f, AVIS_CAMP_Z, 3.25f, 3.32f, 0))
            continue;
        if (!yard && !onTrail(FIELD, t.x, t.z, 1.6f) && !onLane(t.x, t.z, 1.6f))
            woods->trees[kept++] = t;
    }
    woods->count = kept;
    indexTrees(woods);
    for (int a = 1; a < AREAS; ++a) {
        if (!outside(a))
            continue;
        seedUplands(a);
        indexTrees(grove(a));
    }
}

// Low furniture stops feet, not a view over the top. A zero depth
// denotes a round footprint. Site IDs allow reaching the object itself.
typedef struct {
    int area, site;
    float x, z, w, d, h;
} Fixture;
static const Fixture fixtures[] = {
    {WINDMERE, -1, 28.8f, -10, .92f, .98f, 8},
    {WINDMERE, -1, 35.2f, -10, .92f, .98f, 8},
    {WINDMERE, -1, -34.4f, 27.2f, 1.02f, 0, 1.7f},
    {WINDMERE, -1, -32.2f, 27.6f, 1.02f, 0, 1.7f},
    {WINDMERE, -1, -31, 30.6f, 1.02f, 0, 1.7f},
    {WINDMERE, -1, -36.6f, 30.4f, 1.02f, 0, 1.7f},
    {BELLWATER, -1, 45, 46, 2.62f, 0, 6},
    {SPINE, -1, -16, -21, 2.1f, 0, 2.1f},
    {SPINE, -1, -13.9f, -21, .75f, 0, 1.2f},
    {SPINE, -1, 40.6f, -9.95f, .95f, 0, 3},
    {SPINE, -1, 35.4f, -6.05f, .95f, 0, 3},
    {BLACKROOT, -1, 17.00f, -17.75f, .24f, 0, 1.2f},
    {BLACKROOT, -1, 19.17f, -19.76f, .24f, 0, 1.2f},
    {BLACKROOT, -1, 18.94f, -22.70f, .24f, 0, 1.2f},
    {BLACKROOT, -1, 16.50f, -24.36f, .24f, 0, 1.2f},
    {BLACKROOT, -1, 13.69f, -23.49f, .24f, 0, 1.2f},
    {BLACKROOT, -1, 12.61f, -20.74f, .24f, 0, 1.2f},
    {BLACKROOT, -1, 14.09f, -18.19f, .24f, 0, 1.2f},
    {BELLBOUGH, -1, -17, -12, 2.926f, 1.08f, 2.29f},
    {BELLBOUGH, HOLD_DOOR, 52.2f, 15.5f, 3.3f, 3.9f, 12},
    {BELLBOUGH, -1, 33.5f, 17.9f, .24f, 0, 3.4f},
    {BELLBOUGH, -1, 39.8f, 13.2f, .24f, 0, 3.4f},
    {BELLBOUGH, -1, 46.2f, 12.9f, .24f, 0, 3.4f},
    {BELLBOUGH, -1, 41.5f, 21.7f, 1.35f, 0, 1.6f},
    {MARCH, MARCH_BELL, 25, 56.6f, 3.2f, 0, 5.4f},
    {MARCH, SIGNAL_LAMP, .5f, 13.2f, .55f, 0, 2.6f},
    {MARCH, POLLARD, -10.6f, 21.6f, .62f, 0, 1.1f},
    {MARCH, SEDGE, 21.3f, 24, 1.1f, .6f, 1.2f},
    {OWLHOLD, ROAD_TABLE, 0, -1.5f, 1.9f, 1.15f, 1.12f},
    {OWLHOLD, HOLD_STOVE, -9.2f, -1.5f, .82f, 2.2f, 5.6f},
    {OWLHOLD, DOTS_LOG, 8.5f, -8.95f, .8f, .47f, .75f},
    {OWLHOLD, WARDEN_BOARD, -9.75f, 3.55f, .12f, 1.34f, 2.8f},
    {OWLHOLD, WATCH_LOG, 5.6f, 4.5f, .62f, .46f, 1.4f},
    {OWLHOLD, ROAD_LAMP, 0, 11, 1.12f, 0, 4.4f},
    {OWLHOLD, -1, 9.42f, 1.2f, .56f, 3.1f, 3.6f},
    {OWLHOLD, -1, 8.2f, -10.6f, 1.7f, 1.15f, 3.5f},
    {OWLHOLD, -1, -8.2f, -10.6f, 1.7f, 1.15f, 3.5f},
    {BELLBOUGH, COPY_BELL, -30, 31, 1.21f, .89f, 2.2f},
    {BELLBOUGH, REED_BELL, 32, 25, 1.18f, .91f, 2.3f},
    {BELLBOUGH, HIGH_RELAY, 0, 68, 1.63f, .82f, 2.9f},
    {BELLBOUGH, EVENING_POT, -4, 12, 1.08f, 0, 1.1f},
    {BELLBOUGH, FERRY_SIGN, -22, 61, .46f, 0, 1.65f},
    {BELLBOUGH, MENDER_BENCH, 5, 12, 1.37f, .72f, 1.38f},
    {BELLBOUGH, FIRST_SPLICE, 26, -6, 1.28f, 0, 2.88f},
    {BELLBOUGH, SOUNDING_POST, -3, 33, .48f, 0, 1.88f},
    {BELLBOUGH, RAIN_GAUGE, 24, 60, 1.01f, 0, 1.65f},
    {MERIDIAN, WING_TRACT, -5.4f, -13.2f, 1.02f, .54f, 1.25f},
    {CHOIR, -1, -6.1f, -7.8f, .72f, 0, 8.5f},
    {CHOIR, -1, -6.1f, 0, .72f, 0, 8.5f},
    {CHOIR, -1, -6.1f, 7.8f, .72f, 0, 8.5f},
    {CHOIR, -1, 6.1f, -7.8f, .72f, 0, 8.5f},
    {CHOIR, -1, 6.1f, 0, .72f, 0, 8.5f},
    {CHOIR, -1, 6.1f, 7.8f, .72f, 0, 8.5f},
    {CHOIR, OAR_RACK, 6.1f, 9.6f, .84f, .32f, 2.1f},
    {CRYPT, -1, -3.4f, -16, .9f, .4f, .5f},
    {CRYPT, -1, -4.4f, -11.2f, .4f, .9f, .9f},
    {CRYPT, -1, 4.3f, -6.2f, .4f, .9f, .9f},
    {CRYPT, -1, -4.4f, -3.6f, .4f, .9f, .9f},
    {CRYPT, -1, -7.1f, -10, .36f, 0, 2.2f},
    {CRYPT, -1, 13.4f, 3.2f, .95f, 0, 1.2f},
    {CRYPT, WEST_CHEST, -14.6f, 10.2f, .55f, .36f, .7f},
    {CRYPT, EAST_CHEST, 14.5f, -7.6f, .36f, .55f, .7f},
    {CRYPT, TIDE_BOOK, -9.9f, 20.6f, .7f, .5f, .95f},
    {CRYPT, CLASP_STAND, 0, 20.5f, .34f, 0, 2.4f},
    {MARCH, COURT_CHEST, -43.4f, .5f, .8f, .3f, .9f},
    {BRIAR, POST_BOOK, -5.2f, -21, .5f, .4f, 1.1f},
    {BRIAR, POST_KETTLE, -9.4f, -17.8f, .6f, 0, 1.1f},
    {BRIAR, -1, -7, -14.6f, 1, .36f, .5f},
    {BRIAR, ISLET_CHEST, 14.2f, -18, .32f, 0, .8f},
    {BRIAR, HOLLOW_STUMP, -16.4f, 4.6f, .9f, 0, 1.2f},
    {BRIAR, LOST_CART, 16.2f, 4.4f, .9f, 1.3f, 1.6f},
    {BRIAR, HEDGE_BED, 0, 22.6f, 1.5f, .6f, 1.6f},
    {BRIAR, WILD_GATE, 9.6f, 23.6f, 1.85f, .4f, 3.4f},
    {OWLHOLD, HUNT_BOOK, -4.3f, -11.6f, .5f, .4f, 1.1f},
    {THORNWILD, CAMP_KETTLE, -8.6f, -24.4f, .6f, 0, 1.1f},
    {THORNWILD, THORN_DOOR, 0, 27.2f, 1.9f, .4f, 3.4f},
    {BELLWATER, INN_DOOR, 17.5f, 3.5f, 4, 3, 7},
    {BELLWATER, SALE_BOARD, 19.6f, 7.4f, .5f, .12f, 1.8f},
    {BELLWATER, HETTIE, 14.4f, 7.7f, .45f, 0, 1.6f},
    {BELLWATER, MEND_GARDEN_SITE, 8.8f, 4.6f, 1.2f, 1.9f, .5f},
    {ROADHOUSE, INN_DESK, 4.6f, -5.9f, .95f, .42f, 1.1f},
    {ROADHOUSE, MEND_HEARTH_SITE, -10.4f, 0, .7f, 1.8f, 4},
    {ROADHOUSE, MEND_KITCHEN_SITE, 7.2f, 4.1f, 2.5f, .42f, 1.1f},
    {ROADHOUSE, -1, 8, 8.4f, 1.9f, .6f, 1.4f},
    {ROADHOUSE, MEND_ROOMS_SITE, -9.2f, 7, .85f, 1.6f, .9f},
    {ROADHOUSE, MEND_ROOMS_SITE, -5.2f, 7, .85f, 1.6f, .9f},
    {ROADHOUSE, MEND_STABLE_SITE, 10.8f, -2.4f, .2f, 1.2f, 1.3f},
    {ROADHOUSE, -1, -4, -3.4f, .8f, 0, .9f},
    {ROADHOUSE, -1, 2.7f, 0, .8f, 0, .9f},
    {ROADHOUSE, -1, -2.3f, 2.2f, .8f, 0, .9f},
    {INN_CELLAR, CELLAR_CASK, 7.9f, 10.2f, .8f, .8f, 1.6f},
    {SPINE, EMBER_GATE, 41.6f, 24, 1.8f, 3.6f, 5},
    {EMBERFALL, WHITE_ARCH, -9.18f, -17.74f, 1.23f, .32f, 2.92f},
    {EMBERFALL, FORGE_BELLOWS, 6.6f, 11.8f, 1.3f, 1, 2.2f},
    {EMBERFALL, FIVE_HOOKS, -6.8f, 16.4f, 1.6f, 1.4f, 3},
    {EMBERFALL, -1, -1.1f, 7.6f, .5f, .3f, 1.1f},
    {EMBERFALL, MINE_LIFT, 13.4f, 15.8f, 1.9f, 1.2f, 3.6f},
    {EMBERFALL, WORKINGS_GATE, -16.4f, 15.6f, .8f, 1.6f, 3.4f},
    {LISTENING_MINE, CART_WEIGHTS, 7.6f, -8.2f, 1, 1.7f, 1.5f},
    {LISTENING_MINE, SHALE, -5.6f, 4.6f, .5f, 0, 1.2f},
    {LISTENING_MINE, DRILL_RIG, 9.6f, 5.4f, 1.9f, 2.6f, 3.4f},
    {LISTENING_MINE, DRILL_TOOTH, 0, 17, 13, 1.4f, 9},
    {OLD_WORKINGS, WORK_LAMP, 5.8f, -19.4f, .4f, .4f, 2},
    {OLD_WORKINGS, TALLY_BOARD, -5.6f, -20.2f, 1.1f, .5f, 2.4f},
    {OLD_WORKINGS, CLINKER_CHEST, -16.2f, -2, .5f, .5f, .8f},
    {OLD_WORKINGS, TOOL_CHEST, 16.2f, -1.6f, .5f, .6f, .9f},
    {LISTENING_MINE, DEEP_LID, 10.8f, -15, 1, .9f, .6f},
    {LISTENING_MINE, DARK_NICHE, 12, 12.6f, .9f, 1, 2.6f},
    {UNDERDEEP, PAN_SHELF, 10.4f, -5, .7f, 1.3f, 2.4f},
    {UNDERDEEP, WARM_BED, -9.4f, -5.9f, .8f, .5f, .8f},
    {UNDERDEEP, LETTER_RACK, -16.2f, 7.4f, .6f, 1.5f, 2.4f},
    {UNDERDEEP, SEVEN_STEPS, -7.6f, 15.2f, 3, .8f, .9f},
    {UNDERDEEP, UNLIT_GATE, 17, 14.6f, .7f, .8f, 2},
    {PILLOW, EIDER, -6.2f, 3.2f, .5f, .5f, 1.2f},
    {PILLOW, LOW_SEAT, 0, 15.4f, 13, 3.6f, 9},
    {UNLIT_ROOMS, UNLIT_LAMP, 5.8f, -19.4f, .4f, .4f, 2},
    {UNLIT_ROOMS, LANTERN_CHEST, -16.2f, -2, .5f, .5f, .8f},
    {UNLIT_ROOMS, BLANKET_CHEST, 16.2f, -1.6f, .5f, .6f, .9f},
    {GLASS_COAST, MARRAM, -8.6f, -9.6f, .45f, 0, 1.6f},
    {GLASS_COAST, BOOM, 10, -5.2f, .45f, 0, 1.6f},
    {GLASS_COAST, KILN, -4.6f, -11.4f, 1, 0, 2.2f},
    {GLASS_COAST, BEACH_SHELL, 1, 1, .6f, 0, 1.6f},
    {GLASS_COAST, ROCK_POOL, 10.6f, 7.4f, 1.3f, 0, .5f},
    {GLASS_COAST, GULL_NEST, 14.4f, -11.6f, .8f, 0, .8f},
    {GLASS_COAST, SAFE_NET, 20.4f, -2.4f, .7f, 1.4f, 1.6f},
    {GLASS_COAST, TIDE_MARKS, -14.6f, -6, .2f, .2f, 2.6f},
    {GLASS_COAST, ISLE_SHELL, -2.9f, 15.7f, .5f, 0, 1.6f},
    {GLASS_COAST, STAR_DOOR, 0, 20.4f, 2.6f, 1.7f, 5},
    {GLASS_COAST, LONG_VIEW, 3.8f, 18.4f, .4f, 0, 1.8f},
    {TIDE_CAVES, CAVE_LAMP, -6.4f, 12.6f, .8f, 0, .8f},
    {TIDE_CAVES, LOOK_GATE, 10.9f, 9.6f, .5f, .8f, 2},
    {OBSERVATORY, STAR_WINDOW, -4, 10.4f, 1.6f, .3f, 4},
    {OBSERVATORY, OLD_PICTURE, 9.6f, 4.6f, .2f, 2.6f, 4},
    {LOOKING_ROOMS, LOOK_LAMP, 5.8f, -17.4f, .4f, .4f, 2},
    {LOOKING_ROOMS, SHELL_CHEST, -14.2f, -4, .5f, .5f, .8f},
    {LOOKING_ROOMS, FRAME_CHEST, 14.2f, -4, .5f, .6f, .9f},
    {LOOKING_ROOMS, LAST_MIRROR, 0, 17.6f, 1.2f, .4f, 3},
    {KINGS_REST, POSY, -6.4f, -12.2f, .45f, 0, 1.6f},
    {KINGS_REST, WARM_PIPE, -11.8f, -5.4f, .5f, 2, 1.1f},
    {KINGS_REST, BETTANY, 11.4f, -5.2f, .45f, 0, 1.6f},
    {KINGS_REST, YEAR_NOTICE, 5.4f, 8.2f, .9f, .2f, 2},
    {KINGS_REST, QUAY_CAT, 7.7f, -18.4f, .5f, 0, .5f},
    {KINGS_REST, ARMORY_GATE, 19.2f, 16.4f, .4f, .7f, 2},
    {LONG_HALL, TAKE_NUMBER, 3.6f, -12, .3f, .3f, 1.4f},
    {LONG_HALL, LETTER_HOLES, -11.4f, .6f, .4f, 3.4f, 3.4f},
    {LONG_HALL, VOICE_HORN, -4, 11.8f, .7f, .6f, 2},
    {LONG_HALL, GOLD_CHAIR, 0, 15.4f, 2, 1.2f, 4},
    {SUN_LOFT, RING_HANDLE, -7.8f, 1, .5f, .5f, 1.4f},
    {SUN_LOFT, RING_HANDLE + 1, 0, 8, .5f, .5f, 1.4f},
    {SUN_LOFT, RING_HANDLE + 2, 7.8f, 1, .5f, .5f, 1.4f},
    {ARMORY, ARMORY_LAMP, 5.8f, -16.2f, .4f, .4f, 2},
    {ARMORY, POLISH_CHEST, -14.2f, -4, .5f, .5f, .8f},
    {ARMORY, HELMET_CHEST, 14.2f, -4, .5f, .6f, .9f},
    {LONG_HALL, WINTER_DOOR, 11.6f, 1, .4f, 1.1f, 3},
    {SUN_STORE, SHARED_WHEEL, -3.4f, 1.9f, .9f, .4f, 2},
    {SUN_STORE, RETURN_WHEEL, 3.4f, 1.9f, .9f, .4f, 2},
    {BAD_WINTER, WINTER_LAMP, 5.8f, -16.2f, .4f, .4f, 2},
    {BAD_WINTER, SLEDGE_CHEST, -14.2f, -3.4f, .5f, .9f, .8f},
    {SWEET_SHOP, DILLY, 0, 1.9f, 3, .45f, 1.1f},
    {SWEET_SHOP, KITTEN, -5.5f, 1, .45f, 2.6f, 2.4f},
    {SWEET_SHOP, TOFFEE_PULL, 5.5f, 1.2f, .45f, 1, 2},
    {TALLA_KITCHEN, EGG_LEVER, 0, 3.9f, 3.2f, .75f, 2.2f},
    {TALLA_KITCHEN, KITTEN + 1, 5.45f, -1.4f, .5f, 1.6f, 1.2f},
    {TALLA_KITCHEN, PIPS_NOTE, -3.4f, -1.4f, .7f, 0, .9f},
    {TOR_ROOM, TOR_SITE, .4f, 3.3f, 1.1f, 1.4f, .8f},
    {TOR_ROOM, PAPER_SHADE, 5.5f, -.2f, .4f, 2.7f, 1.1f},
    {CAT_HOTEL, CAT_BASKETS, -6, .6f, .7f, 2.6f, .6f},
    {CAT_HOTEL, KITTEN + 3, 6.4f, 2.8f, .5f, 1, 2.6f},
    {CAT_HOTEL, GUEST_BOOK, 3.4f, -3, .5f, .4f, 1},
    {LOST_PROPERTY, LOST_THING, 0, .1f, 3.4f, .5f, .9f},
    {LOST_PROPERTY, LOST_SHELF, -6.5f, 1.6f, .45f, 2.8f, 2.8f},
    {LOST_PROPERTY, KITTEN + 4, 6.4f, -1, .5f, 2.4f, 1.2f},
    {CLOCK_ROOM, CLOCK_DIAL, -3, 4.5f, .6f, .4f, 3},
    {CLOCK_ROOM, SPRING_DRAWERS, 5.5f, -.6f, .4f, 2, 2},
    {SWEET_SHOP, HOMELY, -5.4f, -2.74f, .55f, 1.7f, 1.05f},
    {SWEET_SHOP, -1, 5.5f, -2.4f, .46f, 1.5f, 1.3f},
    {SWEET_SHOP, -1, 5, -4.4f, .85f, .5f, 1.4f},
    {SWEET_SHOP, -1, 3.2f, -2.2f, .5f, 0, .8f},
    {TALLA_KITCHEN, HOMELY + 1, 3.7f, -3.4f, 1.15f, .72f, .9f},
    {TALLA_KITCHEN, -1, 5.45f, 2.2f, .54f, 1.04f, 1},
    {TALLA_KITCHEN, -1, -5, 3.9f, .7f, 0, 2.5f},
    {TALLA_KITCHEN, -1, -5.55f, 2.4f, .4f, .5f, .7f},
    {TOR_ROOM, HOMELY + 2, -4.35f, 1.15f, 1, 1.1f, .5f},
    {TOR_ROOM, -1, -4, -4.62f, 1.3f, .36f, 1.9f},
    {TOR_ROOM, -1, 3.6f, -4.5f, .84f, .48f, .6f},
    {TOR_ROOM, -1, -4.75f, 3.75f, .45f, 0, 1.4f},
    {CAT_HOTEL, -1, 0, 3, 1.45f, .42f, 1},
    {CAT_HOTEL, -1, 4, 3.8f, .95f, .75f, 3.2f},
    {CAT_HOTEL, -1, -4.2f, -4.5f, 1.2f, .5f, 1.6f},
    {CAT_HOTEL, -1, -5.1f, -2.6f, .5f, .4f, .8f},
    {CAT_HOTEL, -1, -3.3f, -2.6f, .5f, .4f, .8f},
    {CAT_HOTEL, -1, 6.35f, .5f, .42f, 0, .8f},
    {LOST_PROPERTY, -1, -5.5f, -3.9f, .8f, .65f, 1},
    {LOST_PROPERTY, BOTTOM_DRAWER, -4.2f, 4.55f, .75f, .45f, 1.3f},
    {THORNWILD, DADS_HAT, 12.6f, -23.4f, .4f, 0, .8f},
    {LOST_PROPERTY, HOMELY + 4, -3.2f, -4.5f, .5f, .3f, 2},
    {LOST_PROPERTY, -1, -2.15f, -4.5f, .3f, 0, 1.9f},
    {LOST_PROPERTY, -1, 3.4f, -4.4f, .4f, 0, 1.8f},
    {CLOCK_ROOM, HOMELY + 5, 3.5f, -3, .62f, 0, .9f},
    {CLOCK_ROOM, -1, 4.72f, -3.2f, .5f, 1.2f, 1},
    {CLOCK_ROOM, -1, -1.9f, -.6f, .85f, .5f, .9f},
    {NET_LOFT, NET_ROPE, 0, 3.4f, 2.7f, .55f, 1.3f},
    {NET_LOFT, CALL_AGAIN, -5.1f, 1.6f, .8f, 1.3f, 1.2f},
    {NET_LOFT, -1, 5.3f, 2.8f, .6f, 1.4f, 1.2f},
    {NET_LOFT, -1, 5, -3, .75f, .75f, .9f},
    {NET_LOFT, -1, -4.6f, -2.4f, .7f, .7f, .8f},
    {CHOWDER_HOUSE, BRIM, 0, 1.9f, 2.2f, .45f, 1.1f},
    {CHOWDER_HOUSE, CALL_AGAIN + 1, 4.7f, 1, .75f, .75f, 1.3f},
    {CHOWDER_HOUSE, -1, -3.9f, -2, .8f, .6f, .9f},
    {CHOWDER_HOUSE, -1, 3.8f, -3, .8f, .6f, .9f},
    {CHOWDER_HOUSE, -1, -5.4f, 2.4f, .5f, 1.3f, 1.4f},
    {CRAB_HOMES, WINKLE, 0, 1.9f, 2, .45f, 1},
    {CRAB_HOMES, CRAB_HOUSE, -5.3f, .4f, .55f, 3, 1.1f},
    {CRAB_HOMES, CALL_AGAIN + 2, 5.1f, -2.6f, .65f, 1.1f, 1.1f},
    {CRAB_HOMES, -1, 4.7f, 2.6f, 1, .9f, .9f},
    {TIDE_ROOM, TIDE_LIFT, 2.6f, -.6f, .9f, .7f, .85f},
    {TIDE_ROOM, TIDE_LIFT + 1, 4.6f, 1.6f, .85f, .7f, .7f},
    {TIDE_ROOM, TIDE_LIFT, 2.6f, -3.75f, .36f, .36f, 1},
    {TIDE_ROOM, TIDE_LIFT + 2, 0, 3.75f, .42f, .34f, .5f},
    {TIDE_ROOM, -1, -5.1f, 3.3f, .75f, 1.2f, 2},
    {TIDE_ROOM, -1, -4.8f, -2.2f, .7f, .9f, .9f},
    {TOP_BAKERY, MADDER, 0, 1.9f, 2.4f, .45f, 1.1f},
    {TOP_BAKERY, CALL_AGAIN + 4, -5.1f, 1.4f, .7f, 1.3f, .95f},
    {TOP_BAKERY, -1, 4.6f, -2.6f, 1, .8f, .8f},
    {TOP_BAKERY, -1, 5.1f, 2.6f, .7f, 1.1f, 2.4f},
    {ECHO_ROOM, HARK, 0, 1.45f, 1.5f, .4f, 1.05f},
    {ECHO_ROOM, ECHO_JAR, -5.4f, 0, .5f, 2.8f, 1.1f},
    {ECHO_ROOM, CALL_AGAIN + 5, 5.2f, .4f, .65f, .7f, 1.4f},
    {ECHO_ROOM, -1, 4.8f, -3.2f, .7f, .7f, .8f},
    {ROPE_ROOM, -1, 5.2f, 2.2f, .65f, 1.5f, 1.3f},
    {ROPE_ROOM, -1, -5.2f, -2, .6f, 1.4f, 1.2f},
    {ROPE_ROOM, -1, -5, 3.4f, .7f, .9f, 1},
    {TOAST_ROOM, POP, 0, 1.9f, 2.2f, 0.45f, 1.1f},
    {TOAST_ROOM, VISIT_AGAIN, 4.9f, 0.6f, 0.8f, 1.1f, 1.6f},
    {TOAST_ROOM, -1, -5.3f, 1.4f, 0.55f, 1.5f, 1.4f},
    {TOAST_ROOM, -1, -3.9f, -2.4f, 0.8f, 0.6f, 0.9f},
    {TOAST_ROOM, -1, 4.5f, -3, 0.8f, 0.7f, 0.8f},
    {HAT_ROOM, WOOL_STOP, -4.9f, -1.7f, 0.65f, 0.65f, 1},
    {HAT_ROOM, WOOL_STOP + 1, 0, 4.4f, 0.5f, 0.4f, 2.2f},
    {HAT_ROOM, WOOL_STOP + 2, 4.4f, -2.6f, 0.85f, 0.65f, 0.85f},
    {HAT_ROOM, WOOL_STOP + 4, 3.2f, 4, 0.75f, 0.7f, 1.4f},
    {HAT_ROOM, -1, -4.4f, 3.4f, 0.8f, 0.7f, 1},
    {BUBBLE_ROOM, VISIT_AGAIN + 2, 4, 3, 1.3f, 1.1f, 1},
    {BUBBLE_ROOM, -1, -5.4f, -0.8f, 0.45f, 1.4f, 1.4f},
    {BUBBLE_ROOM, -1, -1.2f, 4.3f, 1.5f, 0.5f, 1},
    {BUBBLE_ROOM, -1, 5.1f, -2.7f, 0.6f, 0.9f, 0.8f},
    {QUIET_ROOM, NIBBLE, 0, 1.9f, 2.2f, 0.45f, 1.1f},
    {QUIET_ROOM, VISIT_AGAIN + 3, 4.6f, -0.4f, 0.85f, 0.85f, 0.85f},
    {QUIET_ROOM, -1, -3.9f, -2, 0.8f, 0.6f, 0.9f},
    {QUIET_ROOM, -1, -5.4f, 2.2f, 0.5f, 1.3f, 1.4f},
    {QUIET_ROOM, -1, 5.2f, 2.9f, 0.6f, 0.9f, 1.4f},
    {NEWT_ROOM, VISIT_AGAIN + 4, 5.1f, -1, 0.8f, 1.6f, 1.3f},
    {NEWT_ROOM, BLANKETS, -4.6f, -2.6f, 0.6f, 0.6f, 0.6f},
    {NEWT_ROOM, COT, -3.2f, 3.6f, 0.75f, 0.5f, 0.8f},
    {NEWT_ROOM, COT + 1, -0.9f, 3.6f, 0.75f, 0.5f, 0.8f},
    {NEWT_ROOM, COT + 2, 1.4f, 3.6f, 0.75f, 0.5f, 0.8f},
    {BOOK_ROOM, MOON_SWAP, 0, 4, 3.4f, 0.55f, 1.2f},
    {BOOK_ROOM, VISIT_AGAIN + 5, 4.6f, -1.6f, 0.75f, 0.8f, 0.7f},
    {BOOK_ROOM, -1, -5.4f, -1.8f, 0.45f, 1.3f, 2.2f},
    {BOOK_ROOM, -1, 5.4f, 2.2f, 0.45f, 1.5f, 2.2f},
    {PAINT_ROOM, DAB, -1.1f, 2.4f, 0.6f, 0.35f, 1.5f},
    {PAINT_ROOM, -1, -5.1f, -1.4f, 0.65f, 1.2f, 0.9f},
    {PAINT_ROOM, -1, 3.4f, 4.2f, 1.1f, 0.5f, 0.9f},
    {PAINT_ROOM, -1, 4.6f, -3, 0.7f, 0.7f, 0.8f},
    {TOY_ROOM, RATCHET, 3, 0.3f, 0.3f, 0.3f, 1.6f},
    {TOY_ROOM, -1, -0.6f, 4.2f, 2.6f, 0.5f, 1},
    {TOY_ROOM, VISIT_AGAIN + 7, 4.6f, -2.6f, 0.55f, 0.55f, 0.8f},
    {COCOA_ROOM, FUDGE, 0, 1.9f, 2.2f, 0.45f, 1.1f},
    {COCOA_ROOM, VISIT_AGAIN + 8, 4.8f, 0.8f, 0.7f, 0.8f, 1.7f},
    {COCOA_ROOM, -1, -3.9f, -2, 0.8f, 0.6f, 0.9f},
    {COCOA_ROOM, -1, 3.8f, -3, 0.8f, 0.6f, 0.9f},
    {COCOA_ROOM, -1, -5.4f, 2.2f, 0.5f, 1.3f, 1.4f},
    {HOME, COTTAGE_PLANS, 2.55f, -3.35f, .42f, .16f, 1.5f},
    {COTTAGE_LOFT, ATTIC_GLASS, 0, 3.9f, .45f, .3f, 1.5f},
    {COTTAGE_LOFT, ATTIC_SHELF, 4.7f, .4f, .3f, 2.6f, 2.2f},
    {COTTAGE_LOFT, ATTIC_DOWN, 0, -4.3f, .7f, .5f, 1.1f},
    {SUNROOM, SUN_POT, -4.1f, .2f, .5f, .5f, .8f},
    {SUNROOM, SUN_POT + 1, -1.2f, 3.6f, .5f, .5f, .8f},
    {SUNROOM, SUN_POT + 2, 1.2f, 3.6f, .5f, .5f, .8f},
    {SUNROOM, SUN_POT + 3, 4.1f, .2f, .5f, .5f, .8f},
    {SUNROOM, SUN_NOTE, 3.7f, -3.2f, .5f, .5f, .8f},
    {THORN_COURT, KEEP_ORDER, -6, -16.9f, 1, .4f, 2},
    {THORN_COURT, COURT_LAMP, 6, -16.6f, .35f, .35f, 1.9f},
    {THORNWILD, THISTLE, 6.6f, -23.6f, .42f, 0, 1.6f},
    {THORNWILD, OLD_SLED, 22.8f, 9.6f, .9f, .6f, .9f},
    {BELLBOUGH, FROST_TUB, RAIN_TUB_X, RAIN_TUB_Z, .62f, 0, .8f},
    {BLACKROOT, BRIAR_GATE, -28.6f, 36.4f, .5f, 1.85f, 3.4f},
    {HOURWELL, -1, 0, .5f, 2.2f, 2.2f, 1.1f},
    {NIGHT_ROOM, NIGHT_PRESS, 0, 6.5f, 1.32f, .88f, 2.44f},
    {NIGHT_ROOM, LOST_PLANS, -6, -4, 1.35f, .67f, 1.27f},
    {NIGHT_ROOM, -1, 0, 12.7f, 8.9f, .79f, 3.32f},
    {NIGHT_ROOM, -1, 10.4f, -4, 1.12f, 2.7f, 2.02f},
    {HOURWELL, WING_SIGNAL, -4, 10.3f, .8f, .67f, 1.38f},
    {HOURWELL, HORN_SIGNAL, 4, 10.3f, .8f, .67f, 1.38f},
    {ORRERY, -1, 0, -.5f, 2.71f, 0, 3.2f},
    {ORRERY, SKY_DIAL, 0, 12.6f, 1.f, .62f, 1.35f},
    {ORRERY, SKY_LOG, -5, -10, 1.04f, .56f, 1.38f},
    {TIDE_GLASS, TIDE_ROW, -8.4f, 1, .72f, 0, 1.4f},
    {TIDE_GLASS, TIDE_COLUMN, 0, -7.25f, .72f, 0, 1.4f},
    {TIDE_GLASS, TIDE_TABLE, 6, -9.8f, 1.04f, .56f, 1.38f},
    {EMBER_RISE, RISE_SPARK, 6, -7.5f, .84f, 0, 1.45f},
    {EMBER_RISE, RISE_WICK, 6, 11.8f, .94f, 0, 3.4f},
    {EMBER_RISE, RISE_WIND, -6, 11.8f, .87f, 0, 1.4f},
    {POST_LOFT, LOFT_CRADLE, -4, 5, 1.18f, .78f, 1.31f},
    {POST_LOFT, -1, -6.8f, -.5f, 3.85f, 1.23f, 5.6f},
    {POST_LOFT, -1, 6.8f, -.5f, 3.85f, 1.23f, 5.6f},
    {POST_LOFT, -1, 6.8f, 7.5f, 3.85f, 1.23f, 5.6f},
    {OWLHOLD, SECOND_BOOK, -6.2f, -11.6f, .42f, .36f, .9f},
    {FIELD, THREE_BOWLS, AVIS_CAMP_X + 1.04f, AVIS_CAMP_Z, .43f, .92f, .89f},
    {FIELD, -1, AVIS_CAMP_X + 2.02f, AVIS_CAMP_Z, .31f, 1.12f, .53f},
    {FIELD, SCARLET_MITT, AVIS_MITT_X + .66f, AVIS_MITT_Z, .117f, 0, 1.14f},
    {FIELD, -1, AVIS_GATE_X + .86f, AVIS_GATE_Z - 1.57f, .23f, 0, 3.1f},
    {FIELD, -1, AVIS_GATE_X + .86f, AVIS_GATE_Z + 1.57f, .23f, 0, 3.1f},
    // An old mileage post stays put even when its new sign isn't out.
    {FIELD, TURN_WAYSIDE, WAYSIDE_X, WAYSIDE_Z, .2f, 0, 2.4f},
    {BELLWATER, TURN_RIVERSIDE, RIVERSIDE_X, RIVERSIDE_Z, .2f, 0, 2.4f},
    {HARES_TURN, TURN_HOME, -TURN_GATE_X, TURN_ROAD_Z + 1.67f, .24f, 0, 3.3f},
    {HARES_TURN, TURN_HOME, -TURN_GATE_X, TURN_ROAD_Z - 1.67f, .24f, 0, 3.3f},
    {HARES_TURN, TURN_FALLS, TURN_GATE_X, TURN_ROAD_Z + 1.67f, .24f, 0, 3.3f},
    {HARES_TURN, TURN_FALLS, TURN_GATE_X, TURN_ROAD_Z - 1.67f, .24f, 0, 3.3f},
    {HARES_TURN, TURN_GOOSE, -TURN_FOOT_X, -3.93f, .52f, .38f, 3.55f},
    {HARES_TURN, TURN_BELL, TURN_FOOT_X, -3.93f, .52f, .38f, 3.55f},
    {HARES_TURN, TURN_TABLE, 0, -12.27f, 1.43f, .54f, 1.07f},
    {HARES_TURN, TURN_GLASS, -3.5f, -3.28f, .94f, .36f, 1.58f},
    {HARES_TURN, TURN_CHALLENGE, 3.5f, -3.28f, .48f, .34f, 1.72f},
    {HARES_TURN, TURN_BARROW, 6, -12.26f, 1.07f, .51f, 1.1f},
    {TOLL_CUT, SLATE_LAMP, 4.22f, -17.86f, .39f, 0, 2.25f},
    {TOLL_CUT, SLATE_TIP, 3.5f, -11.63f, .62f, .11f, 1.73f},
    {TOLL_CUT, FIRST_MARKER, -4, -11.83f, .44f, .32f, 1.48f},
    {TOLL_CUT, MIDDLE_MARKER, -12, -11.83f, .44f, .32f, 1.48f},
    {TOLL_CUT, LAST_MARKER, -12, -19.24f, .44f, .32f, 1.48f},
    {TOLL_CUT, SLATE_RACK, -5.5f, -19.38f, 1.1f, .36f, 1.82f},
    {TOLL_CUT, -1, -SLATE_POST_X, SLATE_POST_Z, SLATE_RADIUS, 0, 3.5f},
    {TOLL_CUT, -1, SLATE_POST_X, SLATE_POST_Z, SLATE_RADIUS, 0, 3.5f},
    {FIELD, -1, DROVE_GATE_X - .64f, DROVE_GATE_Z - 1.43f, .21f, 0, 2.49f},
    {FIELD, -1, DROVE_GATE_X - .64f, DROVE_GATE_Z + 1.43f, .16f, 0, 2.49f},
    {TOOTH_GAP, -1, -1.88f, -10.35f, .155f, 0, 1.87f},
    {TOOTH_GAP, -1, 1.88f, -10.35f, .155f, 0, 1.87f},
    {TOOTH_GAP, DROVE_LAMP, 4.28f, -15.1f, .4f, .4f, 2},
    {TOOTH_GAP, WIND_REED, -5.2f, -10.86f, .71f, .33f, 1.5f},
    {TOOTH_GAP, WATCH_MARK, 6.6f, -10.6f, .41f, .18f, 1.7f},
    {TOOTH_GAP, -1, -DROVE_STONE_X, DROVE_STONE_Z, .8f, 1.21f, 2.35f},
    {TOOTH_GAP, -1, DROVE_STONE_X, DROVE_STONE_Z, .8f, 1.21f, 2.35f},
    {CROOKED_FIELD, HOLLOW_LAMP, 3.8f, -15.2f, .4f, .4f, 2},
    {DRIPPING_POOL, HOLLOW_LAMP + 1, 3.8f, -15.2f, .4f, .4f, 2},
    {DRAUGHTY_CORRIE, HOLLOW_LAMP + 2, 3.8f, -15.2f, .4f, .4f, 2},
    {HUMMING_HOLLOW, HOLLOW_LAMP + 3, 3.8f, -15.2f, .4f, .4f, 2},
    {GULLY, GULLY_LAMP, 5.8f, -17, .4f, .4f, 2},
    {GULLY, POCKET, -5.6f, -16.2f, .5f, .5f, 1.3f},
    {GULLY, GULLY_CHEST, 17.4f, -1.4f, .5f, .8f, .8f},
    {GULLY, MA_STAND, 6.4f, 20.4f, .9f, .9f, 1.6f},
    {GULLY, HEAP, 0, 22.4f, 1.9f, 1, 1.5f},
    {FIELD, ODD_PLACE + 0, 32.9f, 1.2f, .55f, 0, 1.1f},
    {WINDMERE, ODD_PLACE + 1, -19.1f, 43.5f, .55f, 0, 1.1f},
    {SPINE, ODD_PLACE + 3, 16.4f, -6.7f, .55f, 0, 1.1f},
    {BLACKROOT, ODD_PLACE + 4, -21.5f, -8.8f, .55f, 0, 1.1f},
    {BELLBOUGH, ODD_PLACE + 5, -6.6f, 57.9f, .55f, 0, 1.1f},
    {OWLHOLD, ODD_PLACE + 6, -7.9f, -6.6f, .55f, 0, 1.6f},
    {MARCH, ODD_PLACE + 7, 20.5f, 16.5f, .55f, 0, 1.1f},
    {EMBERFALL, ODD_PLACE + 8, 8.3f, 0, .55f, 0, 1.1f},
    {UNDERDEEP, ODD_PLACE + 9, -7.5f, -10.3f, .55f, 0, 1.6f},
    {KINGS_REST, ODD_PLACE + 11, 18.5f, -20.4f, .55f, 0, 1.1f},
    {WINDMERE, ODD_PLACE + 15, 25.3f, 1.3f, .55f, 0, 1.6f},
    {OWLHOLD, ODD_PLACE + 16, -8, 10.4f, .55f, 0, 1.6f},
    {FIELD, ODD_PLACE + 17, -27.3f, 3.3f, .55f, 0, 1.6f},
    {FIELD, ODD_PLACE + 18, -60.7f, 18.3f, .55f, 0, 1.1f},
    {BLACKROOT, ODD_PLACE + 19, 17.8f, 52.7f, .55f, 0, 1.1f},
    {EMBERFALL, ODD_PLACE + 20, 5.3f, -15.3f, .55f, 0, 1.1f},
    {KINGS_REST, ODD_PLACE + 22, -4.6f, -5.6f, .55f, 0, 1.6f},
    {FIELD, ODD_PLACE + 23, 59.7f, 17.2f, .55f, 0, 1.1f},
    {TREASURE_HALL, VELVET_MOLE, 3.6f, -7.6f, .36f, 0, 1.2f},
    {TREASURE_HALL, CELLAR_GUEST, -4, -7.4f, .34f, 0, 1.6f},
    {TREASURE_HALL, MUSIC_BOX, 0, 6.4f, .62f, 0, 1.2f},
    {FIELD, IZZY_BARR, -37, -30, .34f, 0, 1.6f},
    {MILL_ROOM, PARLOR_AGAIN, 3.7f, 3.4f, 1.15f, 0, 1},
    {MILL_ROOM, BARLEY_KEEPER, 0, 1.6f, 0.35f, 0, 1.6f},
    {MILL_ROOM, -1, 3.9f, -0.7f, 1.1f, 0.45f, 1.8f},
    {MILL_ROOM, SACK + 0, -5.1f, -2.4f, 0.5f, 0.42f, 1},
    {MILL_ROOM, SACK + 1, -5.1f, -1, 0.5f, 0.42f, 1},
    {MILL_ROOM, SACK + 2, -5.1f, 0.4f, 0.5f, 0.42f, 1},
    {MILL_ROOM, SACK + 3, -5.1f, 1.8f, 0.5f, 0.42f, 1},
    {DRUM_ROOM, -1, 0, 4.45f, 5.2f, 0.6f, 2.6f},
    {DRUM_ROOM, PARLOR_AGAIN + 1, 5.2f, 1.2f, 0.5f, 1, 1.8f},
    {DRUM_ROOM, TUMBLE, -4.9f, 0.4f, 0.35f, 0, 1.6f},
    {DRUM_ROOM, -1, -4.4f, -2.7f, 0.9f, 0.6f, 0.7f},
    {CRUMB_ROOM, -1, 0, 2.2f, 3.7f, 0.45f, 1.1f},
    {CRUMB_ROOM, CRUMB_BAKER, 5, -0.6f, 0.35f, 0, 1.6f},
    {CRUMB_ROOM, PARLOR_AGAIN + 2, -5.2f, 0.4f, 0.7f, 1.1f, 2.4f},
    {CRUMB_ROOM, -1, -4.4f, -3, 0.8f, 0.6f, 0.9f},
    {LUTE_ROOM, FRET, 0.2f, 2.3f, 0.35f, 0, 1.6f},
    {LUTE_ROOM, PARLOR_AGAIN + 3, -5.2f, 0.4f, 0.55f, 0.55f, 2.8f},
    {LUTE_ROOM, -1, 4.6f, 2.6f, 0.7f, 1.3f, 1},
    {COAT_ROOM, DYE_VAT + 0, -2.6f, 3.4f, 0.85f, 0, 1.1f},
    {COAT_ROOM, DYE_VAT + 1, -0.4f, 3.4f, 0.85f, 0, 1.1f},
    {COAT_ROOM, DYE_VAT + 2, 1.8f, 3.4f, 0.85f, 0, 1.1f},
    {COAT_ROOM, GALOSH, -4.8f, -0.5f, 0.35f, 0, 1.6f},
    {COAT_ROOM, PARLOR_AGAIN + 4, 4.2f, 3.9f, 1.2f, 0.35f, 2.2f},
    {COAT_ROOM, -1, 5.1f, -0.6f, 0.5f, 1.9f, 1},
    {BINDING_ROOM, PARLOR_AGAIN + 5, 0, 0.6f, 0.8f, 0.5f, 1.8f},
    {BINDING_ROOM, VELLUM, 3.3f, 3.7f, 0.35f, 0, 1.6f},
    {BINDING_ROOM, STORY_PART, -5.4f, 1.2f, 0.45f, 1.4f, 2.6f},
    {BINDING_ROOM, STORY_PART + 1, 0, 4.5f, 1.6f, 0.4f, 2.6f},
    {BINDING_ROOM, STORY_PART + 2, 5.4f, 1.2f, 0.45f, 1.4f, 2.6f},
    {SNOW_FAIR, GREAT_TREE, 0, 10.4f, 1.25f, 0, 6},
    {SNOW_FAIR, FEAST_TABLE, -9.4f, 4, .95f, 3.5f, .9f},
    {SNOW_FAIR, FAIR_FIRE, 0, -2, 1.35f, 0, .8f},
    {SNOW_FAIR, HOOP_STALL, 10, -5.6f, 2.5f, 3.4f, 1.1f},
    {SNOW_FAIR, SNOW_ALLEY, -10, -5.6f, 2.5f, 3.4f, 1.1f},
    {SNOW_FAIR, BELL_POLE, 10.4f, 3.6f, .7f, 0, 4.8f},
    {SNOW_FAIR, NUTMEG, -3.6f, -14, .3f, 0, 1.6f},
    {FIELD, SALT_TENDER, 13.68f, -707.34f, 1.51f, .641f, .96f},
    {WINTER_COURT, LOFT_PIPE, -9.4f, 2.43f, 1.24f, .94f, 4.03f},
    {WINTER_COURT, BREAD_PIPE, 0, 7.33f, 1.24f, .94f, 4.03f},
    {WINTER_COURT, LINEN_PIPE, 9.4f, 2.43f, 1.24f, .94f, 4.03f},
    {PLUMB_CELLAR, HANG_WEIGHT, 0, 5, 1.22f, .67f, 2.12f},
    {LOWER_GEAR, LOWER_CREW, -5.9f, -.17f, 1.36f, .78f, 1.2f},
    {LOWER_GEAR, LOWER_RAIL, 5.9f, -.17f, 1.36f, .78f, 1.2f},
    {UPPER_GEAR, UPPER_CREW, -5.9f, -.17f, 1.36f, .78f, 1.2f},
    {UPPER_GEAR, UPPER_RAIL, 5.9f, -.17f, 1.36f, .78f, 1.2f},
    {LOWER_GEAR, -1, -5.87f, 5.17f, 2.831f, 1.474f, 3.08f},
    {LOWER_GEAR, -1, 5.87f, 5.17f, 2.831f, 1.474f, 3.08f},
    {UPPER_GEAR, -1, -5.87f, 5.17f, 2.831f, 1.474f, 3.08f},
    {UPPER_GEAR, -1, 5.87f, 5.17f, 2.831f, 1.474f, 3.08f},
    {PLUMB_CELLAR, -1, 0, 7, 2.49f, .62f, 6.72f},
    {WINTER_TABLE, SPEAKING_TABLE, 0, 0, 1.82f, 0, 1.21f},
    {RELAY_ROOM, RED_WRIT, -5.77f, -6.25f, 1.13f, .44f, 1.27f},
    {RELAY_ROOM, STORED_BRICK, 5.74f, -6.13f, 1.24f, .75f, 1.16f},
    {RELAY_ROOM, WATCH_TEST, 0, .12f, 1.58f, .86f, 2.4f}, // Up to the little roofs
    {RELAY_ROOM, TWO_KEYS, -5.82f, 7, 1.26f, .48f, 2.23f},
    {HIGH_WALK, -1, -4.8f, -7.41f, .16f, .16f, 5.75f},
    {HIGH_WALK, -1, 4.8f, -7.41f, .16f, .16f, 5.75f},
    {HIGH_WALK, -1, 0, -13.96f, 2.79f, .41f, 5.09f}, // Behind the door
    {HIGH_WALK, VESKA, 0, 4.88f, .42f, 0, 1.91f},
    {HIGH_WALK, LOFT_LIGHT, -5.36f, 1.63f, .97f, .43f, 1.29f},
    {HIGH_WALK, STEAM_RULE, 5.36f, 1.63f, .97f, .43f, 1.29f},
    {FIRST_FURNACE, MALKA, -4.45f, -10.2f, .36f, 0, 1.74f},
    {FIRST_FURNACE, THREE_HOUSES, 4.51f, -10.11f, 1.43f, .62f, 1.32f},
    {FIRST_FURNACE, LOAD_TABLE, -6.21f, -3.2f, 1.28f, .69f, 1.51f},
    {FIRST_FURNACE, HAMMER_RAIL, 6.21f, -3.2f, 1.37f, .69f, 1.54f},
    {FIRST_FURNACE, FIRE_JIG, 0, 2.26f, 1.36f, .73f, 1.42f},
    {FIRST_FURNACE, TENDER_WHEEL, 0, 12.08f, 1.91f, 1.91f, 3.96f},
    {FIRST_FURNACE, SHIFT_ROTA, -5.72f, 12.28f, 1.12f, .29f, 2.2f},
    {SUNK_STORE, RUSK_PORTER, -4.64f, -3.68f, .38f, 0, 1.68f},
    {SUNK_STORE, FLOAT_CRANE, 0, .84f, 1.08f, .59f, 1.22f},
    {SUNK_STORE, -1, 0, 7, 8.96f, 4.9f, .56f},
    {SUNK_STORE, OLD_RULE, 4.69f, -3.61f, .98f, .68f, 1.06f},
    {CROCUS_RUN, DEEP_SEAM, 0, -5.08f, 1.03f, 0, .74f},
    {CROCUS_RUN, EAST_PETAL, 5.31f, 1.94f, 1.11f, 0, 1.15f},
    {CROCUS_RUN, WEST_PETAL, -5.31f, 1.94f, 1.11f, 0, 1.15f},
    {CROCUS_RUN, COOL_ROOT, 0, 7.91f, 1.42f, 0, 1.71f},
    {KILN_YARD, SIVREN, -5.1f, -5.55f, .38f, 0, 1.64f},
    {KILN_YARD, SIVREN, -6.31f, -5.071f, .18f, 0, 3.8f},
    {KILN_YARD, SIVREN, -3.89f, -5.071f, .18f, 0, 3.8f},
    {KILN_YARD, SIVREN, -4.42f, -5.399f, .34f, 0, 1.25f},
    {KILN_YARD, SIVREN, -5.59f, -5.03f, .45f, 0, .55f},
    {KILN_YARD, MINCE, 5.5f, -4.51f, 1.04f, .53f, 1.28f},
    {KILN_YARD, SEALED_KILN, 6.72f, 7.44f, 2.46f, 0, 5.42f},
    {KILN_YARD, ACCOUNT_BOOK, -6.81f, 5.42f, 1.18f, .649f, 1.24f},
    {KILN_YARD, DEBT_BENCH, 0, 2.93f, 1.93f, .52f, 1.08f},
    {GLASS_ABBEY, BATH_TAP, -4.96f, 7.8f, 1.22f, .69f, 1.22f},
    {GLASS_ABBEY, ROSE_LOCK, 5.46f, -4.48f, .76f, .52f, 1.55f},
    {CHOIR_LOFT, LEAD_PRISM, -.42f, 6.41f, .96f, 0, 2.81f},
    {SOUNDING_WELL, FORK_SLUICE, -5.91f, .24f, 1.013f, .57f, 1.43f},
    {SOUNDING_WELL, WELL_BEAM, 5.92f, .24f, .719f, .527f, 1.9f},
    {SOUNDING_WELL, WEIGHING_BELL, 0, 7.91f, 1.44f, 1.05f, 2.72f},
    {ASHBANK, -1, -10.55f, 0, 2.66f, 14, 9},
    {ASHBANK, -1, 10.55f, 0, 2.66f, 14, 9},
    {ASHBANK, WINNOW, -5.31f, .58f, .42f, 0, 1.67f},
    {ASHBANK, LINT, -2.79f, .92f, .34f, 0, 1.14f},
    {ASHBANK, WINNOW, -4.16f, .82f, .77f, .33f, .83f},
    {ASHBANK, SOOT_PIPE, 7.26f, -4.35f, .67f, .81f, 4.31f},
    {ASHBANK, TOWER_PLATE, 4.74f, 6.03f, .86f, .34f, 1.81f},
    {ASHBANK, BREAD_OVEN, -7.24f, 4.94f, 1.16f, 1.41f, 2.53f},
    {ASHBANK, COPPER_JIG, -7.02f, -4.44f, .55f, .93f, 1.27f},
    {ASHBANK, ASH_WATCH, 3.84f, -6.81f, 1.09f, .38f, .96f},
    {CINDER_CUT, -1, -11.26f, 1.7f, 1.75f, 12.24f, 5.31f}, // Right to the end. There was a crack behind it
    {GREY_MILE, PELLEN, 1, -14.13f, .38f, 0, 1.71f},
    {GREY_MILE, LOW_SCREEN, -5.56f, -10.16f, 1.87f, .25f, 1.9f},
    {GREY_MILE, HIGH_SCREEN, -5.56f, 5.84f, 1.87f, .25f, 1.9f},
    {GREY_MILE, BRAZIER, -8.58f, -4.85f, .64f, 0, 1.3f},
    {GREY_MILE, GHOST_KETTLE, 7.2f, 7.92f, .8f, 0, 1.6f},
    {GREY_MILE, MARTEN_GATE, 4.75f, -8.71f, 2.29f, .26f, 1.26f},
    {GREY_MILE, -1, 6.3f, -4.7f, 4.36f, 3.45f, 4.21f},
    {BELLOWS_HALL, NERIS, -2.74f, -6.32f, .38f, 0, 1.64f},
    {BELLOWS_HALL, -1, 0, .42f, 3.38f, 4.23f, 6.7f},
    // The organ pipes, along three walls of both floors
    {BELLOWS_HALL, -1, 0, 11.31f, 2.44f, .22f, 1.9f},
    {BELLOWS_HALL, -1, -9.33f, 8.14f, .22f, 1.9f, 2.2f},
    {BELLOWS_HALL, -1, 9.33f, 8.14f, .22f, 1.9f, 2.2f},
    {BELLOWS_HALL, -1, -9.29f, -7.32f, .22f, 2.09f, 1.6f},
    {BELLOWS_HALL, -1, 9.29f, -7.32f, .22f, 2.09f, 1.6f},
    {BIRCH_LOFT, -1, 0, 11.31f, 2.44f, .22f, 1.9f},
    {BIRCH_LOFT, -1, -9.33f, 8.14f, .22f, 1.9f, 2.2f},
    {BIRCH_LOFT, -1, 9.33f, 8.14f, .22f, 1.9f, 2.2f},
    {BIRCH_LOFT, -1, -9.29f, -7.32f, .22f, 2.09f, 1.6f},
    {BIRCH_LOFT, -1, 9.29f, -7.32f, .22f, 2.09f, 1.6f},
    {BIRCH_LOFT, -1, 0, .42f, 3.38f, 4.23f, 3.7f},
    {BIRCH_LOFT, MASS_WEST, -5.57f, -5.3f, .56f, .54f, 1.45f},
    {BIRCH_LOFT, MASS_EAST, 5.57f, -5.3f, .56f, .54f, 1.45f},
    {BIRCH_LOFT, BREATH_GLASS, 0, -5.06f, 1.07f, .51f, 1.42f},
    {REED_VAULT, COUNTER_LETTER, -2.53f, 7.3f, .67f, .52f, 1.88f},
    {REED_VAULT, -1, -.45f, .12f, 1.8f, 2.78f, 3.2f},
    {CINDER_CUT, SENNET, -.37f, -6.49f, .37f, 0, 1.62f},
    {CINDER_CUT, WEST_TAP, -8.65f, -4.18f, 1.22f, .72f, 1.76f},
    {CINDER_CUT, EAST_TAP, -8.65f, 2.31f, 1.22f, .72f, 1.76f},
    {CINDER_CUT, STOVE_TAP, -6.07f, 9.18f, 1.04f, .83f, 1.94f},
    {CINDER_CUT, DOG_GATE, 4.45f, -2.44f, 2.08f, .32f, 1.12f},
    {CINDER_CUT, -1, 4.45f, 2.84f, 6.67f, 4.96f, 3.9f},
    {PEAR_YARD, SUPPER_PINDA, -8.756f, -3.52f, .24f, .24f, 4.3f},
    {PEAR_YARD, SUPPER_TAVI, -8.756f, 4.42f, .24f, .24f, 4.3f},
    {PEAR_YARD, SUPPER_NETTY, 8.756f, 4.42f, .24f, .24f, 4.3f},
    {PEAR_YARD, SUPPER_HESTER, 8.41f, -3.52f, .55f, 1.22f, 2.3f},
    {PEAR_YARD, SUPPER_HEAD, 0, .20f, 2.10f, 3.62f, .91f},
    {PEAR_YARD, LATE_BENCH, 0, 6.86f, 1.42f, .40f, .82f},
    {PEAR_YARD, SUPPER_PINDA, -6.38f, -3.52f, .51f, 0, 1.77f},
    {PEAR_YARD, SUPPER_TAVI, -6.38f, 4.42f, .51f, 0, 1.77f},
    {PEAR_YARD, SUPPER_NETTY, 6.38f, 4.42f, .51f, 0, 1.77f},
    {PEAR_YARD, SUPPER_HESTER, 6.38f, -3.52f, .51f, 0, 1.77f},
    // Farstep's three lookouts are on permanent stone. The traveling
    // roots below them only carry people during the crossing.
    {FARSTEP, -1, 0, 3, 12.6f, 10.7f, .82f},
    {FARSTEP, -1, 0, -28.96f, 26, .28f, 1.2f},
    {FARSTEP, -1, -5.1f, -15.5f, 2.01f, 1.51f, 2.66f},
    {FARSTEP, HESTER, -5.1f, -18.0f, .36f, 0, 1.82f},
    {FARSTEP, LAST_TREE, 5.1f, -18.0f, .75f, 0, 1.9f},
    {FARSTEP, HEEL_ROCK, -18, -.4f, 1.25f, .65f, 1.05f},
    {FARSTEP, SPLIT_BOUGH, 0, 21.6f, .89f, .75f, 2.47f},
    {FARSTEP, NEST_WALK, 18, -.4f, .69f, .65f, 1.95f},
    {FARSTEP, FOREST_FORK, 0, -7.82f, 1.44f, .4f, 1.08f},
    {FARSTEP, MERCY_STONE, 0, 14.4f, 1.18f, .33f, 1.19f},
    {FARSTEP, PINE_CONE, 22, 22.5f, .47f, .47f, .59f},
    {TRESTLE, -1, 0, 0, 10.53f, 5.27f, .92f},
    {TRESTLE, -1, 0, -22.66f, 21, .26f, .94f},
    {TRESTLE, NETTY, -6.6f, -11.82f, .35f, 0, 1.78f},
    {TRESTLE, VENN, 6.6f, -11.82f, .35f, 0, 1.85f},
    {TRESTLE, TIDE_BELL, 0, 5.74f, .68f, .48f, 2.37f},
    {TRESTLE, PAINT_TIN, 16.5f, 13.12f, 1.14f, .74f, 1.22f},
    {TRESTLE, BUNTING, -16.5f, 13.12f, 1.14f, .74f, 1.22f},
    {TRESTLE, SHIP_NAMES, 0, 20.5f, 5.2f, 1.44f, 2.11f},
    // The rails and both moorings are out over the water. The house
    // changes position, but the ring of walkable planks is always dry.
    {SHIP_DECK, SAND_CHART, -3.23f, 10.31f, .946f, .445f, 1.27f},
    // The shelves behind the stalls, canopy poles, palm trunks and wharf.
    {SUNDRIFT, -1, 6.22f, -21.739f, 3.336f, .52f, 2.86f},
    {SUNDRIFT, -1, 3.054f, -23.065f, .13f, 0, 3.48f},
    {SUNDRIFT, -1, 3.054f, -25.305f, .13f, 0, 3.48f},
    {SUNDRIFT, -1, 9.386f, -23.065f, .13f, 0, 3.48f},
    {SUNDRIFT, -1, 9.386f, -25.305f, .13f, 0, 3.48f},
    {SUNDRIFT, -1, -9.00f, -15.754f, 3.336f, .52f, 2.86f},
    {SUNDRIFT, -1, -12.166f, -17.080f, .13f, 0, 3.48f},
    {SUNDRIFT, -1, -12.166f, -19.320f, .13f, 0, 3.48f},
    {SUNDRIFT, -1, -5.834f, -17.080f, .13f, 0, 3.48f},
    {SUNDRIFT, -1, -5.834f, -19.320f, .13f, 0, 3.48f},
    {SUNDRIFT, -1, -13.88f, -29.25f, .4f, 0, 5.3f},
    {SUNDRIFT, -1, -24.88f, -12.25f, .4f, 0, 5.3f},
    {SUNDRIFT, -1, -9.48f, 27.73f, .4f, 0, 5.3f},
    {SUNDRIFT, -1, -12.42f, 29.09f, .4f, 0, 5.3f},
    {SUNDRIFT, -1, -2.529f, -35.690f, .191f, 0, 1.204f},
    {SUNDRIFT, -1, -2.529f, -32.815f, .191f, 0, 1.204f},
    {SUNDRIFT, -1, -2.529f, -29.940f, .191f, 0, 1.204f},
    {SUNDRIFT, -1, 14.12f, -29.25f, .4f, 0, 5.3f},
    {SUNDRIFT, -1, 25.12f, -12.25f, .4f, 0, 5.3f},
    {SUNDRIFT, -1, 9.72f, 27.73f, .4f, 0, 5.3f},
    {SUNDRIFT, -1, 12.66f, 29.09f, .4f, 0, 5.3f},
    {SUNDRIFT, -1, 2.529f, -35.690f, .191f, 0, 1.204f},
    {SUNDRIFT, -1, 2.529f, -32.815f, .191f, 0, 1.204f},
    {SUNDRIFT, -1, 2.529f, -29.940f, .191f, 0, 1.204f},
    {SUNDRIFT, TAVI, 6.22f, -24, .345f, 0, 1.77f},
    {SUNDRIFT, DIAL_FIVE, -20, 2, 1.725f, 0, 7.36f},
    {SUNDRIFT, DIAL_THREE, 19, 8, 1.725f, 0, 7.36f},
    {SUNDRIFT, SHADE_WELL, 0, 28, 2.53f, 0, 1.04f},
    {SUNDRIFT, MARKET_BED, -9, -18, 1.61f, .06f, 1.1f},
    {SUNDRIFT, AWNING_STAIR, 13, -22, 1.06f, .989f, .73f},
    {UNDERGLASS, -1, 0, -19.341f, .916f, .153f, 9.126f},
    {UNDERGLASS, WATER_HANDLES, 0, -5, 1.55f, .1f, 2.65f},
    {UNDERGLASS, LAMP_STAIR, -11, 3.24f, 1.22f, 0, 3.45f},
    {UNDERGLASS, TOOTH_BENCH, 11, 3.24f, 1.22f, 0, 2.52f},
    {UNDERGLASS, LONG_MINUTE, 0, 16.4f, 1.97f, 0, 5.9f},
    {UNDERGLASS, LAMP_BED, -8, 14, 1.61f, .06f, 1.1f},
    {SHIP_DECK, RAIN_PASSAGE, 3.23f, 10.31f, .946f, .445f, 1.27f},
    {TALLRAIN, PINDA, -5.97f, -27.16f, .334f, 0, 1.79f},
    {TALLRAIN, POD_STALL, -10.71f, -26.78f, 1.64f, .578f, 1.188f},
    {TALLRAIN, TALL_MOTH, -19, -19.92f, .923f, .56f, 1.48f},
    {TALLRAIN, TALL_FAN, 18, 2.07f, .923f, .56f, 1.48f},
    {TALLRAIN, TALL_IBIS, -17, 23.76f, .923f, .56f, 1.48f},
    {TALLRAIN, BELL_GROVE, 2, 31, 3.42f, 2.688f, 5.9f},
    {TALLRAIN, RESIN_TREE, 21.35f, 27.67f, 1.52f, 0, 8.4f},
    {TALLRAIN, WATER_STAIR, -18.88f, -.89f, 1.26f, .91f, 1.79f},
    {TALLRAIN, RAIN_LEDGE, 21.07f, -20.38f, 1.19f, .9f, 1.34f},
    {SHIP_DECK, SHIP_WHEEL, 0, -6.68f, 1.30f, .45f, 1.6f},
    {SHIP_DECK, BINNACLE, -4.65f, -6.72f, .63f, .66f, 1.36f},
    {SHIP_DECK, SHIP_LOG, 4.67f, -8.4f, .56f, 1.38f, 1.16f},
    {SHIP_DECK, SHIP_PLUM, 4.44f, -2.12f, .37f, 0, 1.83f},
    {SHIP_DECK, SHIP_STAIR, -5.16f, -.72f, .62f, 1.64f, .83f},
    {SHIP_DECK, HALYARDS, -2.57f, 6.18f, 1.f, .51f, 1.29f},
    {SHIP_DECK, FIRST_NIP, 4.87f, 6.12f, .54f, .5f, .88f},
    {SHIP_DECK, LEADING_LIGHTS, 0, 12.46f, .62f, .57f, 1.37f},
    {GALLEY, LIFT_RAIL, -4.22f, -7.9f, .72f, .78f, 3.9f},
    {GALLEY, GALLEY_BRIM, 4.12f, 4.46f, .36f, 0, 1.73f},
    {GALLEY, STUCK_SPOONS, -.18f, -8.85f, 1.46f, .53f, 1.46f},
    {GALLEY, MESS_POT, .12f, 6.65f, 1.57f, .85f, 1.41f},
    {GALLEY, BUILDERS, 3.33f, -3.61f, 1.39f, 1.45f, .91f},
    {GALLEY, GALLEY_STAIR, -4.5f, -.72f, .61f, 1.18f, 2.64f},
    {NURSERY, CRESS, -3.56f, -7.78f, .33f, 0, 1.72f},
    {NURSERY, PRACTICE_BED, -8.45f, -5.47f, 1.66f, .83f, .91f},
    {NURSERY, BINDING_BENCH, 6.43f, -6.37f, 1.65f, .68f, 1.18f},
    {NURSERY, SLUICE_TABLE, -8.56f, 4, 1.64f, .91f, 1.43f},
    {NURSERY, WHORL, 5.38f, 5.41f, 1.62f, 1.39f, 2.35f},
    {NURSERY, WILLOW_BANK, 0, 12.82f, 4.4f, 1.33f, 1.24f},
    {OSIER_TOWN, SEED_DOOR, GLASS_ARCH_X, GLASS_ARCH_Z, 1.29f, .36f, 2.88f},
    {BELLBOUGH, FROST_RILL, PAPER_BOAT_X, PAPER_BOAT_Z, 1.15f, .57f, .74f},
    {UNDERDEEP, TUCK_GLASS, PAN_RACK_X, PAN_RACK_Z, .85f, .48f, 1.21f},
    {EMBERFALL, STEAM_VALVE, OLD_VALVE_X, OLD_VALVE_Z, .49f, 0, 1.2f},
    {DROWNED_STAGE, HOUSE_SIGN, -3.01f, -5.79f, .85f, .197f, 2.34f},
    {DROWNED_STAGE, PROMPT_BOX, -9.46f, 4.21f, .77f, 1.33f, 2.12f},
    {DROWNED_STAGE, TICKET_RAIL, 9.14f, 4.247f, .79f, 1.83f, 1.7f},
    {DROWNED_STAGE, FINAL_SEAT, 0, 9.179f, .66f, .524f, 1.65f},
    {DROWNED_STAGE, FOOTLIGHTS, -3.91f, 3.05f, .58f, .587f, 7.4f},
    {DROWNED_STAGE, FOOTLIGHTS, 3.91f, 3.05f, .58f, .587f, 7.4f},
    {WEIGH_HOUSE, SCALE_LEFT, -7.76f, .38f, .82f, 1.28f, 3.8f},
    {WEIGH_HOUSE, SCALE_RIGHT, 7.76f, .38f, .82f, 1.28f, 3.8f},
    {WEIGH_HOUSE, SCALE_DRUM, 0, 6.99f, 2.34f, 1.66f, 4.8f},
    {WEIGH_HOUSE, LONG_DOOR, -5.12f, 7.55f, 1.47f, .55f, 3.68f},
    {WEIGH_HOUSE, BIRTH_TABLE, 0, -4.55f, 1.83f, .87f, 1.05f},
    {DRILL_YARD, YARD_FORGE, -7.83f, -.86f, .83f, 1.92f, 1.27f},
    {DRILL_YARD, YARD_BELL, 0, 8.17f, 1.15f, .61f, 2.61f},
    {DRILL_YARD, YARD_BELL, -1.242f, 7.093f, .35f, .356f, .471f},
    {DRILL_YARD, YARD_BELL, 1.242f, 7.093f, .35f, .356f, .471f},
    {WINDMERE, ORCHARD_CASE, 11.35f, 22.95f, .68f, .46f, 1.19f},
    {BELLWATER, INN_CASE, 11.48f, 8.12f, .68f, .46f, 1.19f},
    // Leave both the forge lane at z=1 and the Gannet Farm delivery at (5, 3.5) clear.
    {FIELD, PRESS_CASE, 4.47f, -1.89f, .67f, .44f, 1.51f},
    {DRILL_YARD, SOUP_CART, 7.66f, -4.1f, .646f, .73f, 1.45f},
    {DRILL_YARD, YARD_CARVING, 8, 1.84f, .54f, 1.23f, 3.4f},
    {WEST_ROOM, WEST_DESK, 0, 5.62f, 1.45f, .64f, 1.1f},
    {WEST_ROOM, WEST_BED, -5.21f, 2.84f, .92f, 1.9f, .9f},
    {WEST_ROOM, WEST_HEARTH, 5.88f, -2.76f, .83f, 1.32f, 3.3f},
    {WEST_ROOM, WEST_QUILT, -5.95f, -3.35f, .68f, 1.2f, 1.35f},
    {WEST_ROOM, WEST_DIAL, 4.23f, 5.35f, .88f, .86f, 2.81f},
    {WEST_ROOM, WEST_SEAT, .13f, -.28f, .95f, .88f, 1.14f},
    {WEST_ROOM, -1, -1.65f, -.3f, .47f, .48f, 1.59f},
    {DRAGON_HOUSE, ROOST_BED + 0, -8.0f, -5.0f, 2.08f, 1.83f, 1.35f},
    {DRAGON_HOUSE, ROOST_BED + 1, 8.0f, -5.0f, 2.08f, 1.83f, 1.35f},
    {DRAGON_HOUSE, ROOST_BED + 2, -8.0f, 0.0f, 2.08f, 1.83f, 1.35f},
    {DRAGON_HOUSE, ROOST_BED + 3, 8.0f, 0.0f, 2.08f, 1.83f, 1.35f},
    {DRAGON_HOUSE, ROOST_BED + 4, -8.0f, 5.0f, 2.08f, 1.83f, 1.35f},
    {DRAGON_HOUSE, ROOST_BED + 5, 8.0f, 5.0f, 2.08f, 1.83f, 1.35f},
    {DRAGON_HOUSE, ROOST_TABLE, -3.5f, 8.1f, 1.18f, .61f, 1.13f},
    {DRAGON_HOUSE, ROOST_BASIN, 3.5f, 8.1f, 1.18f, .61f, 1.1f},
    {DRAGON_HOUSE, ROOST_BOOK, 0, 8.25f, 1.68f, 1.15f, 4.8f},
    {DRAGON_HOUSE, -1, -2.65f, -8.78f, 1.49f, .42f, 1.1f},
    {DRAGON_HOUSE, -1, 2.72f, -8.78f, 1.49f, .42f, 1.1f},
    {REED_LOFT, -1, -3.05f, 1.2f, .55f, 3.9f, 1.2f},
    {REED_LOFT, -1, 3.05f, 1.2f, .55f, 3.9f, 1.2f},
    {REED_LOFT, LOFT_WEST, -6.1f, 3.4f, .88f, 0, 4.3f},
    {REED_LOFT, LOFT_MIDDLE, 0, 3.4f, .88f, 0, 4.3f},
    {REED_LOFT, LOFT_EAST, 6.1f, 3.4f, .88f, 0, 4.3f},
    {REED_LOFT, LOFT_FURL, 5.6f, -3.2f, .48f, 0, 1.1f},
    {REED_LOFT, LOFT_SCORE, -4.9f, -4.5f, .45f, 0, 1.2f},
    {REED_LOFT, LOFT_ECHO, 0, 7.2f, .5f, 0, 1.1f},
    {AIRING, -1, 0, 4.4f, 4.9f, .62f, 2.4f},
    {AIRING, BOOM_BOX, -5, 1.7f, .45f, 0, .7f},
    {AIRING, ODDS_DRAWER, 5.3f, .6f, .5f, .8f, .8f},
    {AIRING, FLANNEL, -4.4f, -.3f, .55f, 0, 1.6f},
    {AIRING, HANKY, 3.9f, -2.2f, .4f, 0, 1},
    {HOP_HILL, PICNICKERS, 8.4f, -4.9f, .85f, 0, .6f},
    {HOP_HILL, WOBBLE, 8.6f, .4f, .4f, 0, 1.1f},
    {HOP_HILL, WIND_BOARD, 6.9f, 5.1f, .5f, 0, 1.8f},
    {HOP_HILL, MUTTER_FOLK, -7, 1.2f, .3f, 0, 2.6f},
    {SNOW_FAIR, QUOITS, 13.2f, -9.9f, .3f, 0, 1.6f},
    {SNOW_FAIR, BODGE, 12.3f, 2.4f, .3f, 0, 1.6f},
    {SNOW_FAIR, PARSNIP, 4.3f, -12.6f, .62f, 0, 1.1f},
    {SNOW_FAIR, SNOW_CASTLE, -6.6f, 14.6f, 1.5f, 0, 1.6f},
    {SNOW_FAIR, SLEDGES, 7, -16.2f, 1.1f, .6f, 1},
    {SNOW_FAIR, SHED_DOOR, 11.5f, 14, 2.9f, 2.9f, 4},
    {SNOW_FAIR, -1, -11.2f, 4, .3f, 3.2f, .5f},
    {TEAPOT_ROOM, POT_WHEEL, 0, 4.2f, .7f, .35f, 1.2f},
    {TEAPOT_ROOM, STAR_CHART, -3.4f, 1.1f, 1.25f, .8f, .9f},
    {TEAPOT_ROOM, POT_STOVE, 5, -.6f, .6f, .6f, 1.2f},
    {TEAPOT_ROOM, POT_HAMMOCK, 4.4f, 3.7f, 1.3f, .4f, 1.1f},
    {TEAPOT_ROOM, -1, -4.6f, -3.6f, .55f, .55f, .9f},
    {HALFWAY, MIZZLE, -6.3f, 1.8f, .3f, 0, 1.6f},
    {HALFWAY, RUMBLE, 4.3f, 1.2f, .42f, 0, .9f},
    {SHED_ROOM, BRAID_RACK, -3.18f, -.15f, .88f, .45f, 1.8f},
    {SHED_ROOM, WORK_BENCH, 0, 2.2f, 1.7f, .65f, 1},
    {SHED_ROOM, BOBBIN, 3.4f, 1.6f, .3f, 0, 1.6f},
    {SHED_ROOM, SHED_MIRROR, -5.3f, 1.6f, .3f, .7f, 2.1f},
    {SHED_ROOM, -1, 5.1f, 3.5f, .7f, .8f, 1.4f},
    {SHED_ROOM, -1, -4.4f, 4.2f, 1.1f, .5f, 1.6f},
    {SHED_ROOM, -1, 5.2f, -3.6f, .5f, .7f, 1.3f},
    {SHED_ROOM, -1, -5, -3.6f, .6f, 0, 1.1f},
    {OSIER_TOWN, DIVER_JETTY, -4.98f, -11.22f, .62f, .369f, 1.89f},
    {OSIER_TOWN, SPOOL_STAND, -9.63f, -11.27f, .924f, .387f, 1.26f},
    {OSIER_TOWN, WISH_BOARD, -2.5f, 7.5f, .85f, .22f, 1.9f},
    {OSIER_TOWN, LAKE_SIGN, -10.2f, 1.1f, .12f, .12f, 1.2f},
    {OSIER_TOWN, LAKE_SIGN + 1, 10.2f, 6.9f, .12f, .12f, 1.2f},
    {OSIER_TOWN, LAKE_SIGN + 2, 3.2f, 11.9f, .12f, .12f, 1.2f},
    {OSIER_TOWN, SUN_PLATE, -13.7f, -12.4f, .34f, 0, 1.6f},
    {OSIER_TOWN, SUN_PLATE + 1, -7.6f, -18.3f, .34f, 0, 1.6f},
    {OSIER_TOWN, SUN_PLATE + 2, 9.6f, -17.5f, .34f, 0, 1.6f},
    {OSIER_TOWN, MOTH_LAMP, -1.25f, -8.2f, .1f, 0, 2.2f},
    {OSIER_TOWN, MOTH_LAMP + 1, 1.25f, -2.4f, .1f, 0, 2.2f},
    {OSIER_TOWN, MOTH_LAMP + 2, -6, 5.3f, .1f, 0, 2.2f},
    {OSIER_TOWN, MOTH_LAMP + 3, 6, 5.3f, .1f, 0, 2.2f},
    {OSIER_TOWN, MOTH_LAMP + 4, -3.4f, 13.05f, .1f, 0, 2.2f},
    {OSIER_TOWN, -1, -3.25f, 1.35f, .3f, 0, .8f},
    {OSIER_TOWN, -1, 3.25f, 1.35f, .3f, 0, .8f},
    {OSIER_TOWN, OSIER_GOOSE, 2.5f, 6.75f, .32f, 0, 1},
    {OSIER_TOWN, TEASEL, -7.4f, 2.85f, .3f, 0, 1.6f},
    {OSIER_TOWN, RILL_BUILDER, 7.7f, 2.85f, .3f, 0, 1.6f},
    {OSIER_TOWN, LITTLE_RUE, -2.9f, 1.55f, .26f, 0, 1.1f},
    {TIN_ROOM, LAKE_AGAIN, 0, 2.35f, 1.15f, .62f, 1},
    {TIN_ROOM, WILLOW_ROD, -4.7f, 1.4f, .37f, 0, 1.5f},
    {TIN_ROOM, WILLOW_ROD + 1, -4.7f, 2.95f, .37f, 0, 1.5f},
    {TIN_ROOM, WILLOW_ROD + 2, -2.3f, 4.35f, .37f, 0, 1.5f},
    {TIN_ROOM, -1, 1.9f, 1.5f, .3f, .3f, 1},
    {TIN_ROOM, -1, 4.9f, 3.5f, .7f, .55f, 1.4f},
    {TIN_ROOM, -1, -5.2f, -4, .4f, 0, 1.2f},
    {TIN_ROOM, -1, 5.2f, -4, .4f, 0, 1.2f},
    {BOAT_ROOM, LAKE_AGAIN + 1, -2.2f, 2.4f, .78f, 1.8f, 1.3f},
    {BOAT_ROOM, -1, 3.65f, 3.6f, 1.2f, .3f, .9f},
    {BOAT_ROOM, HULL_PAINTS, 5.6f, 1.7f, .4f, 1.5f, 1.3f},
    {BOAT_ROOM, -1, 4.9f, -3.7f, .45f, 0, .4f},
    {BOAT_ROOM, -1, 1.6f, 4.1f, .4f, 0, .4f},
    {GLASS_ROOM, -1, 4.4f, 2.6f, .75f, .6f, 1},
    {GLASS_ROOM, -1, 1.5f, 3.75f, .5f, 0, 1.4f},
    {GLASS_ROOM, -1, -5.2f, -4, .4f, 0, 1.2f},
    {GLASS_ROOM, -1, 5.2f, -4, .4f, 0, 1.2f},
    {BUCKET_ROOM, -1, 0, 2.4f, 2.6f, 0.5f, 0.7f},
    {BUCKET_ROOM, BOSUN_PLUM, 4.6f, 0.9f, 0.35f, 0, 1.6f},
    {BUCKET_ROOM, PARLOR_AGAIN + 6, -5.1f, -0.2f, 0.35f, 0.35f, 2},
    {BUCKET_ROOM, -1, -4.6f, 3.6f, 0.7f, 0.7f, 1.2f},
    {KNOCK_ROOM, PARLOR_AGAIN + 7, 0, 2.4f, 0.95f, 0.2f, 2.6f},
    {KNOCK_ROOM, TITTER, 4.2f, 1.5f, 0.35f, 0, 1.3f},
    {KNOCK_ROOM, JOKE_CHAIR, -4.8f, 2.2f, 0.8f, 0.7f, 1.5f},
    {FIELD, BANDSTAND, STAND_X, STAND_Z, 2.5f, 0, 3.6f},
    {FIELD, QUAVER, STAND_X + 1.3f, STAND_Z - 2.9f, .3f, 0, 1.3f},
    {FIELD, YEAR_WHEEL, -37, -25, .95f, .4f, 3.2f},
    {FIELD, -1, -41, -21.1f, .3f, 0, .75f}, // Where the robin sits
    {WINDMERE, -1, -21, 16, .1f, 0, 1.9f},
    {WINDMERE, -1, -24, 26, .3f, 0, 2},
    {BELLWATER, -1, -15, 28.8f, .46f, 0, .75f},
    {FIELD, SHOW_JUDGE, -3.1f, -28.3f, .34f, 0, 1.6f},
    {FIELD, -1, -8.4f, -26.45f, .82f, .42f, .95f}, // Three tables
    {FIELD, -1, -6.4f, -26.45f, .82f, .42f, .95f},
    {FIELD, -1, -4.4f, -26.45f, .82f, .42f, .95f},
    {FIELD, -1, -8.9f, -28.9f, .3f, 0, .9f},
    {FIELD, -1, -9.6f, -29.35f, .1f, 0, 3}, // And the poles
    {FIELD, -1, -3.2f, -29.35f, .1f, 0, 3},
    {FIELD, -1, -9.6f, -25.45f, .1f, 0, 3},
    {FIELD, -1, -3.2f, -25.45f, .1f, 0, 3},
    {FIELD, FATHOM, -14.4f, 22.6f, .36f, 0, 1.5f},
    {FIELD, WEATHER_HEN, -35.1f, -29.5f, .34f, 0, 1.3f},
    {FIELD, -1, -33.9f, -32.2f, .24f, 0, 4},
    {GLASS_COAST, ANDARNA, -5.5f, -3, .8f, 0, .7f},
    {FIELD, WEATHER_SEAT, -37.4f, -34.2f, .8f, .22f, .5f},
    {FIELD, IVI_FRAMES, -2.75f, 16.9f, 1.02f, .16f, 2},
    {BLACKROOT, NIGHT_WELL, 29, 39, .87f, 0, 1.4f},
    {BLACKROOT, FOX_PERCH, -29, 44, .43f, 0, 1.8f},
    {BLACKROOT, WICK, -24, 15, .497f, 0, 1.63f},
    {TRAINING, HOURGLASS, -4.4f, -6.1f, .36f, 0, 1.73f},
    {SPINE, GONG, -33, 30, 1.38f, .6f, 3.14f},
    {SPINE, WIND_SHELTER, 25, 1, .569f, .51f, 1.285f},
    {LEDGER, WEST_BELL, -12.45f, 0, 1.02f, 0, 4.86f},
    {LEDGER, EAST_BELL, 12.45f, 0, 1.02f, 0, 4.86f},
    {LEDGER, COUNTER, 0, .29f, .958f, 0, 1.24f},
    {LEDGER, DIADEM, 0, 12.6f, 1.06f, 0, 2.07f},
    {BELLWATER, WEST_CISTERN, -8.04f, 27, .77f, 0, 1.77f},
    {BELLWATER, EAST_CISTERN, 15.38f, 39.7f, .77f, 0, 1.77f},
    {FIELD, -1, FRUIT_X, FRUIT_Z, .749f, 1.804f, 2.96f},
    {WINDMERE, HERON_RISE, 0, 62, .86f, 0, 1.08f},
    {FIELD, -1, 7.7, 2.6, 1.5f, .74f, 1.1f},
    {FIELD, CHEST, -15, 48, .74f, .45f, .8f},
    {FIELD, LANTERN, -21, 19, .42f, 0, 2.2f},
    {INN, HEARTH, 0, 4, 1.8f, .61f, 4},
    {INN, HEARTH, 0, 3.057, 1.76f, .87f, 1.55f},
    {INN, -1, 3.165, -.37, 1.46f, 1.29f, 1.06f},
    {INN, -1, -3.165, -.37, 1.46f, 1.29f, 1.06f},
    {INN, -1, 3.615, 4.39, 1.14f, .52f, 1.4f},
    {INN, -1, -3.615, 4.39, 1.14f, .52f, 1.4f},
    {SCHOOLROOM, LARK_SLATE, -5.74f, 2.8f, .24f, 1.83f, 3},
    {SCHOOLROOM, CLASS_PANTRY, 5.39f, 2.8f, .56f, 1.24f, 2.52f},
    {SCHOOLROOM, ROSE_GLASS, 0, 6.37f, 2.3f, .53f, 1.04f},
    {SCHOOLROOM, -1, -2.51f, -2.65f, 1.61f, .69f, .88f},
    {SCHOOLROOM, -1, 2.51f, -2.65f, 1.61f, .69f, .88f},
    {SCHOOLROOM, -1, -2.51f, .13f, 1.61f, .69f, .88f},
    {SCHOOLROOM, -1, 2.51f, .13f, 1.61f, .69f, .88f},
    {SNUG, SNUG_FIRE, 0, 4.6f, 1.7f, .4f, 4},
    {SNUG, SNUG_CHAIR, 2, 1.7f, .55f, .5f, 1.1f},
    {SNUG, SNUG_GUEST, -2, 1.7f, .55f, .5f, 1.1f},
    {SNUG, SNUG_TABLE, 3.3f, -1.7f, .9f, 0, .9f},
    {SNUG, -1, 4.8f, -1.7f, .3f, 0, .6f}, // Whoever you're playing sits there
    {SNUG, SNUG_BOOK, -3.7f, -2.9f, .4f, .32f, 1.1f},
    {SNUG, -1, 2.7f, 4.4f, .6f, .42f, 1},      // Logs
    {SNUG, -1, -4.7f, 3.9f, .75f, .55f, 1.6f}, // A globe and some ferns
    {SNUG, -1, 5.4f, 3.7f, .35f, .8f, 1.7f},   // Boxes of games
    {FIELD, -1, 12.1f, -8.85f, 1.04f, 0, 6},   // The tower, and the parlor beside it
    {FIELD, -1, 9.6f, -8.5f, 1.55f, .5f, 3},
    {HOME, LOOM, 0, 4.811, .9f, .21f, 3.22f},
    {HOME, BED, -3, 2, 1, 1.65f, .85f},
    {HOME, STORE, 3, 2, .81f, .49f, 2.2},
    {HOME, -1, -2.65f, 4.35f, 1.66f, .32f, 1.25f},
    {HOME, -1, 2.65f, 4.35f, 1.66f, .32f, 1.25f},
    {VAULT, NEST, 0, 11, 1.68f, 0, 2.38f},
    {VAULT, SUN, 4, -3, .69f, 0, 1.1f},
    {VAULT, MOON, -4, -3, .69f, 0, 1.1f},
    {VAULT, STAR, 0, 0, .69f, 0, 1.1f},
    {PUMP_HALL, HEART_PUMP, 0, 0, 3.06f, 0, 8.5f},
    {RAIN_STAIR, DRIFTWOOD, 5.4f, -4, 1.02f, .97f, 1.17f},
    {RAIN_STAIR, EAST_WHEEL, -5.4f, 6, 1.32f, .58f, 3.03f},
    {PAPER_LOCK, HELM, 0, -8.67f, .83f, .44f, 1.23f},
    {PAPER_LOCK, POST_STAMP, 4, 9.1f, .83f, .44f, 1.46f},
    {FLOODGATE, SCHOOL_ROLL, -6, 7, 1.32f, .64f, 1.49f},
    {FLOODGATE, CHANNEL_FORK, 0, 1, 1.84f, 0, 1.38f},
    {GREAT_HALL, -1, -4.68f, 1.93f, .42f, .42f, 1.24f},
    {GREAT_HALL, -1, -6.97f, -9.81f, .74f, 0, 13.f},
    {GREAT_HALL, -1, -6.97f, 9.81f, .74f, 0, 13.f},
    {GREAT_HALL, -1, 6.92f, -9.81f, .74f, 0, 13.f},
    {GREAT_HALL, -1, 6.92f, 9.81f, .74f, 0, 13.f},
    {SCRIPTORIUM, -1, 4.54f, 4.52f, 2.11f, .39f, 4.82f},
    {SCRIPTORIUM, -1, -4.54f, 4.52f, 2.11f, .39f, 4.82f},
    {SCRIPTORIUM, -1, 4.54f, -4.52f, 2.11f, .39f, 4.82f},
    {SCRIPTORIUM, -1, -4.54f, -4.52f, 2.11f, .39f, 4.82f},
    {SHIELD_FORGE, -1, 5.76f, 0, .32f, 4.87f, 3.71f},
    {SHIELD_FORGE, -1, -5.76f, 0, .32f, 4.87f, 3.71f},
    {WATCH_MESS, -1, 3.93f, -3.84f, 2.21f, .52f, .52f},
    {GREAT_HALL, SUN_DAIS, 8, 0, .53f, 2.42f, 5.8f},
    {GREAT_HALL, -1, -.32f, 5.88f, 1.71f, 2.82f, 1.77f},
    {GREAT_HALL, -1, -.32f, -5.88f, 1.71f, 2.82f, 1.77f},
    {SCRIPTORIUM, STAMP_BLOCK, 0, 3.96f, 2.1f, .85f, 4.23f},
    {SHIELD_FORGE, TRIP_HAMMER, 0, -4.4f, 1.77f, .77f, 4.19f},
    {WATCH_MESS, LAST_BOWL, -3.89f, -1.74f, 1.6f, .9f, 1.34f},
    {WATCH_MESS, TINY_BOOTS, 0, 3.48f, 5.96f, 1.01f, 2.14f},
    {WATCH_MESS, -1, -6.16f, -.18f, .58f, 1.63f, 4.1f},
    {HUSH, WELL, 0, 0, 3.22f, 0, 1.25f},
    {RILL, VALVE, 0, 12.5f, 1.14f, .72f, 2.81f},
    {RILL, TALLY, -6, 11.7f, .781f, .44f, 3.15f},
    {ARCHIVE, MEMORY, 6, -9.9f, .735f, .5f, 1.5f},
    {ARCHIVE, LENS, 0, 12.3f, 1.11f, .621f, 3.7f}};
bool islandFloor(float x, float z, float r) {
    if (dist(x, z) <= 4.84f - r)
        return true;
    if (fabsf(x) <= 1.92f - r && z < 0)
        return true;
    if (dist(fabsf(x) - 11.26f, z) <= 3.57f - r)
        return true;
    return dist(x, z - 11.26f) <= 3.57f - r;
}
// The cooper stacked one tall vat between four shorter ones. Feet
// cannot fit through that pile, but the lens can see over the corners.
static bool cellarLens(float x, float z, float h) {
    if (h > 4.96f)
        return true;
    for (int i = 0; i < cellarWallCount; i++) {
        const CryptWall *w = cellarWalls + i;
        float u = fabsf(x - w->x), v = fabsf(z - w->z);
        if (u > w->wide + .25f || v > w->deep + .25f)
            continue;
        if (i >= 5 || (i == 4 && h < 1.42f))
            return true; // stone pillars and the low shelf of jars
        if (i < 4 && h < 2.6f) {
            if (u * u + v * v < .74f * .74f)
                return true;
            u -= .58f;
            v -= .8f;
            if (h < 1.68f && u * u + v * v < .74f * .74f)
                return true;
        }
    }
    return false;
}
static bool blocked(int area, float x, float z, float r, float height, int except) {
    if (outside(area) && (area!=FIELD || height<7.85f) && gateBlocked(area, x, z, r))
        return true;
    if (area == TRAINING && height < 1.2f && dist(x, z) > 10.33f - r)
        return true;
    if (!outside(area)) {
        if ((unsigned)area >= AREAS || fabsf(x) > places[area].width - r ||
            fabsf(z) > places[area].depth - r)
            return true;
        if (area == UNDERFAIR && fairSolid(x, z, r, height, except))
            return true;
        if (area == PAPER_LOCK && height < .58f && box(x,z,0,0,6.18f,8.18f,r)) return true;
        if (area == RAIN_STAIR && height < .66f && box(x,z,0,0,3.05f,8.14f,r)) return true;
        if (area == LEDGER && height < .25f && !islandFloor(x, z, r))
            return true;
        if (area == HUSH && fabsf(fabsf(x) - 6.48f) < .784f + r &&
            fabsf(fabsf(z) - 7.682f) < .784f + r)
            return true;
        // Open water beside the rafts. Whether a raft has come is in the save.
        if (area == CHOIR && height < .1f && fabsf(x) > 1.85f && choirGap(z, r) >= 0)
            return true;
        if (area == BRIAR && briarSolid(x, z, r, height))
            return true;
        if (area == THORN_COURT && courtSolid(x, z, r, height))
            return true;
        if (area == INN_CELLAR && (except == CAMERA_RAY ? cellarLens(x, z, height) : cellarSolid(x, z, r, height)))
            return true;
        if (area >= EMBERFALL && area <= OLD_WORKINGS && emberSolid(area, x, z, r, height))
            return true;
        if (area >= UNDERDEEP && area <= UNLIT_ROOMS && deepSolid(area, x, z, r, height))
            return true;
        if (area >= GLASS_COAST && area <= LOOKING_ROOMS && coastSolid(area, x, z, r, height))
            return true;
        if (area >= KINGS_REST && area <= ARMORY && citySolid(area, x, z, r, height, except == CAMERA_RAY))
            return true;
        if (area >= ROUND_ROOM && area <= BAD_WINTER && tableSolid(area, x, z, r, height))
            return true;
        if (area == HALFWAY && halfwaySolid(x, z, r, height))
            return true;
        if (area == DRIP_END && dripSolid(x, z, r, height))
            return true;
        if (area == HIGH_TIDE && reefSolid(x, z, r, height))
            return true;
        if (area == DAWDLE && dawdleSolid(x, z, r, height))
            return true;
        if (area == LONG_HALLWAY && hallSolid(x, z, r, height))
            return true;
        if (area == TOPSY && topsySolid(x, z, r, height))
            return true;
        if (area == TOPSIDE && topsideSolid(x, z, r, height))
            return true;
        if (area == UM && umSolid(x, z, r, height))
            return true;
        if (area == BACK_CUPBOARD && cupboardSolid(x, z, r, height))
            return true;
        if (area == HOP_HILL && hillSolid(x, z, r, height))
            return true;
        if (area == SORTING_ROOM && officeSolid(x, z, r, height))
            return true;
        if (area == OLD_ROAD && roadSolid(x, z, r, height))
            return true;
        if (area == WARM_ROCK && warmSolid(x, z, r, height))
            return true;
        if (area == DARK_BIT && (except == CAMERA_RAY ? darkLens(x, z, height) : darkSolid(x, z, r, height)))
            return true;
        if (area == STARLESS && isleSolid(x, z, r, height))
            return true;
        if (hollowOf(area) >= 0) {
#if defined(DF_IOS_PORT)
            // Only the lens can pass through a Corrie post or a stack
            // of hay. Their fittings share the same visibility mask.
            if ((area == DRAUGHTY_CORRIE || area == CROOKED_FIELD) && except == CAMERA_RAY) {
                if (hollowBank(x, z, r, height))
                    return true;
            } else
#endif
            if (hollowSolid(area, x, z, r, height))
                return true;
        }
        if (area == TALLRAIN && rainSolid(x, z, r, height))
            return true;
        if (area == OSIER_TOWN && osierSolid(area, x, z, r, height))
            return true;
        if (area == GULLY && gullySolid(x, z, r, height))
            return true;
        if (area == TREASURE_HALL && troveSolid(x, z, r, height))
            return true;
        if ((area == BIG_ROOM || area == BACK_YARD) && petsSolid(area, x, z, r, height))
            return true;
        if (area == THORNWILD && wildSolid(x, z, r, height))
            return true;
        if (area == CRYPT && height < 4.4f && cryptSolid(x, z, r))
            return true;
        if (area == RILL && height < .5f && fabsf(x) > 4.5f - r && fabsf(z) < 7.5f + r)
            return true;
        if (area == ARCHIVE && height < 3.5f)
            for (int k = MIRROR_A; k <= MIRROR_E; k++)
                if (k != except && dist(x - sites[k].x, z - sites[k].z) < .87f + r)
                    return true;
        if ((area == HOME || area == INN) && fabsf(x) < 1.12f + r && z < -4.57f + r)
            return true;
        if (area == VAULT && fabsf(fabsf(x) - 6) < .6f + r && fabsf(fabsf(z) - 5) < .6f + r)
            return true;
    } else {
        if (area == FIELD) {
            if (x < -4 && z < -14 && amberYard(x, z, r, height, except))
                return true;
            if (except != BELOW_RAILS && railBlocks(x, z, r, height))
                return true;
            if (height < 1.6f && z < -64 && z > -115 && x > 78)
                for (int i = CART_HIGH; i <= CART_LOW; ++i)
                    if (i != except && box(x, z, sites[i].x, sites[i].z, .81f, 1.3f, r))
                        return true;
            // Willowwood lies outside the central fixture list below.
            if (x < -120 && except != BUTTON_TUB && height <= 1.09f &&
                box(x, z, TUB_X, TUB_Z, 2.51f, 2.17f, r))
                return true;
            if (countryObstruction(x, z, r, height, except == CAMERA_RAY))
                return true;
            if (fabsf(x) > 66 || fabsf(z - 24) > 66)
                return false;
            if (buildings(x, z, r,height))
                return true;
        } else {
            // The great trees have fluted knees outside the solid heart.
            // A glancing ray can clear the heart while the lower corner
            // of the lens still sits inside a buttress. Keep this extra
            // shoulder room out of movement, sight and projectile tests.
            float rim =
                (area == BLACKROOT || area == BELLBOUGH) && except == CAMERA_RAY && height < 4.5f
                    ? .21f
                    : 0;
            if (dist(x, z - 25) > 59 - r || landscapeBlocks(area, x, z, r + rim, height))
                return true;
        }
        if (treesBlock(grove(area), x, z, r, height, except == CAMERA_RAY))
            return true;
    }
    static short first[AREAS], next[COUNT(fixtures)]; // One more than the number, and none is 0
    static bool sorted;
    if (!sorted) {
        for (int i = COUNT(fixtures); i--;) {
            next[i] = first[fixtures[i].area];
            first[fixtures[i].area] = i + 1;
        }
        sorted = true;
    }
    for (int i = first[area]; i; i = next[i - 1]) {
        const Fixture *f = fixtures + i - 1;
#if defined(DF_IOS_PORT)
        if (except==CAMERA_RAY && f->site>=HOLLOW_LAMP && f->site<HOLLOW_LAMP+HOLLOWS)
            continue;
#endif
        if (height > f->h || f->site == except)
            continue;
        if (f->d > 0 ? box(x, z, f->x, f->z, f->w, f->d, r) : dist(x - f->x, z - f->z) < r + f->w)
            return true;
    }
    return false;
}
bool solid(int area, float x, float z, float r) {
    return blocked(area, x, z, r, 0, -2);
}
bool overRail(float x, float z, float radius, float high) {
    // A low vault clears wood alone. Never let it bypass water or a wall
    // by turning off ordinary ground collision globally.
    return high > .74f && railBlocks(x, z, radius, 0) &&
           !railBlocks(x, z, radius, high) && !blocked(FIELD, x, z, radius, 0, BELOW_RAILS);
}
bool flightClear(int area,float x,float z,float elevation){
    // No passage through a trunk, building, arch or the edge of the world.
    // The ice puzzle owns its whole lake, even with the wings open.
    if(area==SPINE && landscapeBlocks(area,x,z,.32f,0))return false;
    return !blocked(area,x,z,.32f,elevation,-2);
}
#if defined(DF_IOS_PORT)
int dfSiteBounds(int area,int site,DFObjectBounds *out,int capacity) {
    if ((unsigned)site>=SITES) return 0;
    // Walking uses a per-room index. The tap query knows the exact site.
    static short first[SITES],next[COUNT(fixtures)];
    static bool indexed;
    if (!indexed) {
        for (int i=COUNT(fixtures);i--;) {
            int id=fixtures[i].site;
            if ((unsigned)id>=SITES) continue;
            next[i]=first[id];
            first[id]=i+1;
        }
        indexed=true;
    }
    int n=0;
    for (int i=first[site];i && n<capacity;i=next[i-1]) {
        const Fixture *f=&fixtures[i-1];
        if (f->area==area) out[n++]=(DFObjectBounds){f->x,f->z,f->w,f->d,f->h};
    }
    return n;
}

bool dfSiteRay(int area,int site,Point from,float startY,Point to,float endY) {
    // Test the sight line at its true height. The object's own solid is
    // what a finger is trying to reach. Other solids still stop the ray.
    float dx=to.x-from.x,dz=to.z-from.z;
    int n=1+(int)(dist(dx,dz)*8);
    for (int i=1;i<n;i++) {
        float t=(float)i/n,x=from.x+t*dx,z=from.z+t*dz;
        float high=startY+(endY-startY)*t-surface(area,x,z);
        if (high<.04f || blocked(area,x,z,.035f,high,site)) return false;
    }
    return true;
}
#endif
#if defined(__APPLE__)
// A standing resident or a low sign can pass very close to the line
// from the shoulder. Measure the headroom over nearby round fixtures
// before the normal ray touches them. Leave tall posts, walls and trees
// to the ordinary collision sweep. No change to physical occupancy.
float appleFixtureLift(const Save *p,float dx,float dz,float focus,
                       float slope,float reach,float snowHeight,float *amount) {
    int area=p->area;
    float x=p->x,z=p->z;
    const Site *s=sites+SNOW_HEAP;
    Fixture snow={FIELD,SNOW_HEAP,s->x,s->z,.5f,0,snowHeight};
    float length2 = dx*dx+dz*dz;
    float lift = 0;
    *amount = 0;
    if (length2<.04f) return 0;
    // Compact the immutable collision table once. The hot loop only
    // visits low, round outdoor objects and the live snow pile.
    static short lowFixture[COUNT(fixtures)];
    static int n=-1;
    if (n<0) {
        n=0;
        for (int i=0;i<COUNT(fixtures);i++) {
            const Fixture *f=&fixtures[i];
            if (outside(f->area) && !f->d && f->h>=.89f && f->h<=2.15f && f->w<=.7f)
                lowFixture[n++]=i;
        }
    }
    for (int i=-1;i<n;i++) {
        const Fixture *f = i<0 ? &snow : &fixtures[lowFixture[i]];
        if (f->area!=area || !f->h) continue;
        float u=f->x-x, v=f->z-z;
        if (u*u+v*v>81) continue;
        float d = clamp((u*dx+v*dz)/length2,0,reach);
        float radius = f->w+.25f;
        float away = dist(u-dx*d,v-dz*d)-radius;
        if (away>=2.82f) continue;
        float h = surface(area,f->x,f->z)+f->h+.13f;
        float near = clamp(d-(slope>0 ? radius : -radius),0,reach);
        float low = h-focus-slope*near;
        if (low<=0 || low>=1.09f) continue;
        float k = clamp(1-away/2.82f,0,1)*
                  clamp(low*7,0,1)*clamp((1.09f-low)*3,0,1);
        k *= k*(3-2*k);
        lift = fmaxf(lift,k*low);
        *amount = fmaxf(*amount,k);
    }
    return lift;
}
// Probe the same solids as the outdoor boom with widening clearance.
// This is a render query only. Movement, aiming and the saved rig use
// the ordinary hard collision boundary.
bool appleCameraNear(int area, float x, float z, float height, float margin) {
    return blocked(area,x,z,.25f+margin,height-.43f*margin,CAMERA_RAY);
}
#endif
bool cameraBlocked(int area, float x, float z, float height) {
    if (area == FIELD && fabsf(z - FRUIT_Z) < 2.1f && awningGap(x, z, height) < 0)
        return true;
    // The slates extend up to 56 cm past the plaster. The lens is wide
    // enough to catch the underside as Rowan turns past a corner.
    if (area == FIELD && height > 2.2f && fabsf(x)<33 && fabsf(z)<26) {
        for (int i=0; i<nhouses; ++i) {
            House h=houses[i];
            if (box(x,z,h.x,h.z,h.w,h.d,.785f) &&
                height>h.h-.65f && height<h.h+4.61f)
                return true;
        }
    }
    if (area == UNDERFAIR) {
        if ((z < -16.24f && fabsf(x) < 1.78f) || (x < -13.28f && fabsf(z + 7.25f) < 1.75f))
            return true;
        if (height < 3.34f && fabsf(z + 4.5f) < 1.26f && fabsf(fabsf(x) - 5) < 1.53f)
            return true;
    }
    if (area == TRAINING && height > 1.25f)
        return false;
    // The lower edge of the view can skim the top of the counter before the eye does.
    if (area == LEDGER && height < 1.92f && dist(x, z - .29f) < 1.24f)
        return true;
    // The West Yard braces and knob stand proud of the back wall. Stop
    // the lens just inside the room without closing off the threshold.
    if (area == DRILL_YARD && height < 4.34f && z < -8.04f && fabsf(x) < 1.84f)
        return true;
    // The mill's blue door stands half a metre beyond the masonry.
    // Keep the lens in front of the door and below its projecting slate
    // without shrinking the step or interfering with the action there.
    if (area == BELLWATER && fabsf(x - 9) < 1.74f) {
        if (height < 3.61f && box(x, z, 9, 23.35f, 1.08f, .30f, .25f))
            return true;
        if (height > 3.08f && height < 3.85f && fabsf(z - 22.91f) < 1.28f)
            return true;
    }
    // The board over the hunt book. It hangs well above anybody's feet, and just at the height of the lens.
    if (area == OWLHOLD && height > 1.31f && height < 2.95f && box(x, z, sites[HUNT_BOOK].x, sites[HUNT_BOOK].z - 1.65f, 1.58f, .08f, .25f))
        return true;
    return blocked(area, x, z, .25f, height, CAMERA_RAY);
}
// Across the Drowned March, post to post. The lens keeps clear of the posts.
const float washingLines[WASHING_LINES][6] = {
    {-44, 4.1f, 25, -41, 4.3f, 25.6f},   {-35.4f, 4.4f, 25.4f, -32, 4.3f, 28},
    {-26.4f, 4.5f, 28.6f, -22, 4.7f, 29}, {-16.4f, 4.4f, 37, -13.2f, 4.6f, 36.6f},
    {4.4f, 5.4f, 31, 9.6f, 5.6f, 30.6f},  {-15.5f, 4.2f, 3.6f, -14.2f, 4.2f, 2.6f},
    {19.7f, 6.7f, 38, 21.9f, 6.8f, 37.4f}, {28, 6.8f, 37.6f, 30.4f, 6.8f, 37.4f},
    {35.4f, 6.2f, 20.6f, 38, 6.2f, 16.2f}, {36.4f, 6.4f, 52, 33.6f, 6.4f, 53}};
// Pillars, trunks and curtains that nobody can bump into still hide the traveler
// when the lens goes behind them. tools/lens.py finds these half-metre squares.
typedef struct {
    short x, z;
    unsigned char area, top; // Decimetres above the ground
} LensPost;
static const LensPost posts[] = {
#include "lensposts.h"
    {0, 0, 255, 0}};
bool lensPost(int area, float x, float z, float height) {
    if (area == MARCH && height < 2.8f)
        for (int i = 0; i < WASHING_LINES; i++)
            for (int k = 0; k < 6; k += 3)
                if (dist(x - washingLines[i][k], z - washingLines[i][k + 2]) < .42f)
                    return true;
    static short first[AREAS + 1];
    static bool ready;
    if (!ready) {
        for (int i = COUNT(posts) - 1, a = AREAS; a >= 0; a--) {
            while (i > 0 && posts[i - 1].area >= a)
                i--;
            first[a] = i;
        }
        ready = true;
    }
    for (const LensPost *p = posts + first[area]; p->area == area && p->x * .5f < x + .36f; p++) // In order, west to east
        if (fabsf(x - p->x * .5f) < .36f && fabsf(z - p->z * .5f) < .36f && height * 10 < p->top) {
#if defined(DF_IOS_PORT)
            // The arch, door and fittings now fade together. The baked
            // samples across its lintel can kick the camera sideways.
            if (hollowOf(area)>=0) {
                if (p->x>=-4 && p->x<=4 && (p->z==-36 || p->z==-35)) continue;
                // Dot's lamp at the edge of the rug has its own mask.
                if ((p->x==8 || p->x==9) && (p->z==-30 || p->z==-31)) continue;
            }
            if (area==DRAUGHTY_CORRIE) {
                // The old visibility survey also marked the space swept
                // by the leaf. Keep every post outside those three doors.
                bool door=false;
                for (int i=0;i<LAIR_PROPS;i++) {
                    Point d=hollowProps[THE_DRAUGHT][i];
                    if (fabsf(p->x*.5f-d.x)<1.25f && fabsf(p->z*.5f-d.z-.65f)<1.f)
                        door=true;
                }
                if (door) continue;
            }
            // The horn is screened against the player in the Metal
            // pass. A second correction would throw the lens into it.
            if (area==FIELD) {
                Point rim=dfHornRim();
                if (closeTo(p->x*.5f,p->z*.5f,rim.x,rim.z,.95f)) continue;
                Point sign=dfSunSign();
                if (fabsf(p->x*.5f-sign.x)<.42f && fabsf(p->z*.5f-sign.z)<.76f) continue;
            }
#endif
            return true;
        }
    return false;
}
static bool sightline(int area, float x, float z, float u, float v, int except) {
    int n = (int)(dist(u - x, v - z) * 5) + 1;
    for (int i = 1; i < n; i++)
        if (blocked(area, x + (u - x) * i / n, z + (v - z) * i / n, .035f, 1.15f, except))
            return false;
    return true;
}
bool clear(int a, float x, float z, float u, float v) {
    return sightline(a, x, z, u, v, -2);
}
// Include the far endpoint. A shot travels at most 54 cm per tick, and the
// glasswing telegraph is drawn in segments of comparable length.
bool missileLine(int a, float x, float z, float u, float v) {
    int n = (int)(dist(u - x, v - z) * 6) + 1;
    for (int i = 1; i <= n; i++)
        if (blocked(a, x + (u - x) * i / n, z + (v - z) * i / n, .12f, 1.19f, -2))
            return false;
    return true;
}
// height arguments use the same world datum as the ground mesh. A steep
// bank must stop a bolt even when both sides of a cell boundary are clear.
bool sweptShot(int area,Point a,float y, Point b,float endY) {
    float dx=b.x-a.x,dz=b.z-a.z;
    int n=1+(int)(dist(dx,dz)*8);
    for(int i=1;i<=n;i++) {
        float f=(float)i/n,x=a.x+dx*f,z=a.z+dz*f;
        float above=y+f*(endY-y)-surface(area,x,z);
        if(above<.085f || blocked(area,x,z,.12f,above,-2))
            return false;
    }
    return true;
}
bool visibleSite(const Game *g,float x, float z, int site) {
    // The gate handles are on the near side. Neither an A prompt nor
    // the needle should stop the traveler inside the patrol's reach.
    if (site >= TURN_HOME && site <= TURN_BARROW && z > HARE_LINE)
        return false;
    if (site >= SLATE_EXIT && site <= SLATE_RACK && z > SLATE_LINE)
        return false;
    if (site >= DROVE_OUT && site <= HERD_GATE && z > DROVE_LINE)
        return false;
    Site s=liveSite(g,site);
    // He's asleep on top of the thing that would be in the way. Look up
    if (g && site == CLAUDE && g->pets.cat.y > 1) {
        int n = (int)(dist(s.x - x, s.z - z) * 5) + 1;
        for (int i = 1; i < n; i++)
            if (blocked(s.area, x + (s.x - x) * i / n, z + (s.z - z) * i / n, .035f, 1.6f, site))
                return false;
        return true;
    }
    return sightline(s.area, x, z, s.x, s.z, site);
}

// When a later edition adds scenery to an old resting place, nudge the
// traveler onto nearby land in the same area. Never trust coordinates that
// are outside the world, even if their record has a valid checksum.
bool recoverPosition(Save *p) {
    if (!isfinite(p->x) || !isfinite(p->z))
        return false;
    if (outside(p->area)) {
        if (p->area == FIELD ? !inCountry(p->x, p->z, 0) : dist(p->x, p->z - 25) > 59)
            return false;
    } else if ((unsigned)p->area >= AREAS || fabsf(p->x) > places[p->area].width ||
               fabsf(p->z) > places[p->area].depth) {
        return false;
    }
    if (!solid(p->area, p->x, p->z, p->riding ? .49f : .31f))
        return true;
    for (int r = 1; r <= 32; ++r) {
        for (int j = 0; j < 24; ++j) {
            float angle = j * (2 * PI / 24);
            float x = p->x + r * .25f * sinf(angle), z = p->z + r * .25f * cosf(angle);
            if (!solid(p->area, x, z, p->riding ? .49f : .45f)) {
                p->x = x;
                p->z = z;
                return true;
            }
        }
    }
    return false;
}
