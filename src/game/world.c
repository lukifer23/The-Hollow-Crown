#include "game.h"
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
static float heightAt(float x, float z) {
    if (dist(x, z - 25) > 52)
        return fieldSample((int)x, (int)z);
    float h = clamp((fabsf(x) - 15) * .08f, 0, 1) * (1.5f + sinf(x * .16f) + sinf(z * .24f)) +
              clamp((z - 33) * .09f, 0, 1) * (2 + .8f * sinf(x * .22f) + .6f * cosf(z * .3f));
    return h * clamp((fabsf(z - 28) - 4) / 6, 0, 1) - 1.2f * clamp((4 - fabsf(z - 28)) / 2, 0, 1);
}
// Match the diagonal used by terrain(), including on sloped ground.
float ground(float x, float z) {
    float u = floorf(x * .5f) * 2, v = floorf(z * .5f) * 2;
    float a = (x - u) * .5f, b = (z - v) * .5f;
    float h0 = heightAt(u, v);
    if (a == 0 && b == 0)
        return h0;
    float h1 = heightAt(u + 2, v + 2);
    if (a > b)
        return h0 * (1 - a) + heightAt(u + 2, v) * (a - b) + h1 * b;
    return h0 * (1 - b) + heightAt(u, v + 2) * (b - a) + h1 * a;
}
float surface(int area, float x, float z) {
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
static const Fixture fixtures[] = {{WINDMERE, -1, 28.8f, -10, .92f, .98f, 8},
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
                                   {BELLBOUGH, FROST_TUB, -11.6f, -9.4f, .62f, 0, .8f},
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
                                   {CROOKED_FIELD, HOLLOW_LAMP, 3.8f, -15.2f, .4f, .4f, 2}, {DRIPPING_POOL, HOLLOW_LAMP + 1, 3.8f, -15.2f, .4f, .4f, 2},
                                   {DRAUGHTY_CORRIE, HOLLOW_LAMP + 2, 3.8f, -15.2f, .4f, .4f, 2}, {HUMMING_HOLLOW, HOLLOW_LAMP + 3, 3.8f, -15.2f, .4f, .4f, 2},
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
                                   {FIELD, -1, 6.71f, -6.97f, .749f, 1.804f, 2.96f},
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
                                   {SNUG, -1, 2.7f, 4.4f, .6f, .42f, 1}, // Logs
                                   {SNUG, -1, -4.7f, 3.9f, .75f, .55f, 1.6f}, // A globe and some ferns
                                   {SNUG, -1, 5.4f, 3.7f, .35f, .8f, 1.7f}, // Boxes of games
                                   {FIELD, -1, 12.1f, -8.85f, 1.04f, 0, 6}, // The tower, and the parlor beside it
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
        if (area == INN_CELLAR && cellarSolid(x, z, r, height))
            return true;
        if (area >= EMBERFALL && area <= OLD_WORKINGS && emberSolid(area, x, z, r, height))
            return true;
        if (area >= UNDERDEEP && area <= UNLIT_ROOMS && deepSolid(area, x, z, r, height))
            return true;
        if (area >= GLASS_COAST && area <= LOOKING_ROOMS && coastSolid(area, x, z, r, height))
            return true;
        if (area >= KINGS_REST && area <= ARMORY && citySolid(area, x, z, r, height))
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
        if (area == DARK_BIT && darkSolid(x, z, r, height))
            return true;
        if (area == STARLESS && isleSolid(x, z, r, height))
            return true;
        if (hollowOf(area) >= 0 && hollowSolid(area, x, z, r, height))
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
bool cameraBlocked(int area, float x, float z, float height) {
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
    // The board over the hunt book. It hangs well above anybody's feet, and just at the height of the lens.
    if (area == OWLHOLD && height > 1.31f && height < 2.95f && box(x, z, sites[HUNT_BOOK].x, sites[HUNT_BOOK].z - 1.65f, 1.58f, .08f, .25f))
        return true;
    return blocked(area, x, z, .25f, height, CAMERA_RAY);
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
    Site s=liveSite(g,site);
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
