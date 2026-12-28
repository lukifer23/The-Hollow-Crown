#include "game.h"

#include "geography.inc"
#include "signs.inc"

const int nsigns = COUNT(signs);

static int signOnPage(float x, float z, float radius, int page) {
    if (page < 0)
        return -1;
    int best = -1;
    float d2 = radius * radius;
    for (int i = forksOnPage[page]; i < forksOnPage[page + 1]; ++i) {
        int id = localForks[i];
        float u = x - signs[id].x, v = z - signs[id].z;
        if (u * u + v * v < d2) {
            best = id;
            d2 = u * u + v * v;
        }
    }
    return best;
}

int closestSign(float x, float z, float radius) {
    return signOnPage(x, z, radius, pageIndex(blockX(x), blockZ(z)));
}

const int nWorks = COUNT(watchWorks);
const int nTideHouses = COUNT(tideHouses);
const int nRails = COUNT(rails);
const int nlanes = COUNT(lanes), nCrossings = COUNT(crossings), nRiver = COUNT(greywater);
_Static_assert(COUNT(survey) == PAGE_COUNT, "incomplete relief");
_Static_assert(sizeof(Relief) <= 868, "collision page growth");

const Relief *reliefAt(int i, int j) {
    int index = pageIndex(i, j);
    return index < 0 ? NULL : survey + index;
}

float fieldSample(int x, int z) {
    // Include the last row of samples at the northern edge of the spur.
    bool east = x >= COUNTRY_SIDE * FIELD_CELL && z >= HEART_Z + PASS_ROW * FIELD_CELL &&
                z <= HEART_Z + (PASS_ROW + SOUTH_SIDE) * FIELD_CELL;
    int band = east                ? PASS_SHEET
               : z >= SOUTH_EDGE   ? 0
               : z <= SOUTH_ORIGIN ? SOUTH_BANDS
                                   : 1 + (SOUTH_EDGE - 1 - z) / (SOUTH_SIDE * FIELD_CELL);
    int width = band ? SOUTH_SIDE : 2 * COUNTRY_SIDE;
    int bottom =
        east ? HEART_Z + PASS_ROW * FIELD_CELL : SOUTH_EDGE - band * SOUTH_SIDE * FIELD_CELL;
    int span = width * FIELD_CELL;
    // Integer grid only. Shift before division so that negative coordinates
    // and shared outer corners use the same two-metre sample.
    int i = (int)clamp(east ? x - COUNTRY_SIDE * FIELD_CELL : x + span / 2, 0, span),
        j = (int)clamp(z - bottom, 0, span);
    int u = i == span ? i / FIELD_CELL - 1 : i / FIELD_CELL;
    int v = j == span ? j / FIELD_CELL - 1 : j / FIELD_CELL;
    const Relief *page = &survey[surveyStart(band) + v * width + u];
    int index = (j - v * FIELD_CELL) / 2 * 17 + (i - u * FIELD_CELL) / 2;
    return page->level[index] / 256.f;
}

bool plantedTree(int i, int j, int slot, Tree *t) {
    const Relief *p = reliefAt(i, j);
    if (!p || (unsigned)slot >= 64)
        return false;
    uint32_t key = p->plants[slot];
    if (!key)
        return false;
    *t = (Tree){i * FIELD_CELL + slot % 8 * 4 + (key & 31) * .125f,
                HEART_Z + j * FIELD_CELL + slot / 8 * 4 + ((key >> 5) & 31) * .125f,
                (key >> 14) / 64.f, (key >> 10) & 15};
    return true;
}

bool onLane(float x, float z, float margin) {
    for (int i = 0; i < nlanes; ++i) {
        const Track *t = lanes + i;
        for (int k = 1; k < t->count; ++k) {
            Point a = t->path[k - 1], b = t->path[k];
            float w = t->radius + margin;
            if (x < fminf(a.x, b.x) - w || x > fmaxf(a.x, b.x) + w || z < fminf(a.z, b.z) - w ||
                z > fmaxf(a.z, b.z) + w)
                continue;
            float dx = b.x - a.x, dz = b.z - a.z;
            float q = clamp(((x - a.x) * dx + (z - a.z) * dz) / (dx * dx + dz * dz), 0, 1);
            if (dist(x - a.x - q * dx, z - a.z - q * dz) < w)
                return true;
        }
    }
    return false;
}

float greyZ(float x) {
    if (fabsf(x) <= 64)
        return 28;
    for (int i = 1; i < nRiver; ++i) {
        Point a = greywater[i - 1], b = greywater[i];
        if (x <= b.x)
            return a.z + (b.z - a.z) * clamp((x - a.x) / (b.x - a.x), 0, 1);
    }
    return greywater[nRiver - 1].z;
}

// Positive inside the old watercourse. A matching height field curves up
// to the bank. The old bridge keeps its original collision dimensions.
float greyDepth(float x, float z) {
    float river = 3.5f - fabsf(z - greyZ(x));
    return x < -120 ? fmaxf(river, 31.5f - dist(x + 166, (z - 12) * 1.29f)) : river;
}

int bridgeNear(float x) {
    for (int i = 0; i < nCrossings; i++)
        if (fabsf(x - crossings[i]) < 3.1f)
            return i;
    return -1;
}
bool dryBridge(float x, float z, float radius) {
    return fabsf(z + 18) < 2.2f - radius && fabsf(x - 128) < 9.5f;
}
float bridgeFloor(float x, float z) {
    // Width along a crossing stays constant. The high bridge sits above
    // Greywater Veil, on a separate shelf of the same river.
    if (fabsf(x) < 2.05f && fabsf(z - 28) < 4)
        return .08f;
    if (dryBridge(x, z, 0))
        return fmaxf(ground(x, z), 6.53f);
    if (fabsf(x) > 62) {
        int k = bridgeNear(x);
        if (k >= 0 && fabsf(x - crossings[k]) < 2.15f && fabsf(z - greyZ(x)) < 5.75f)
            return fmaxf(ground(x, z), x > 198 ? 19.26f : .26f);
    }
    return ground(x, z);
}

static bool touchesRoot(Tree t, float x, float z, float r, float height, bool camera,
                        Point *center) {
    bool rock = t.kind == TREE_BOULDER;
    if (camera && !rock)
        return false;
    if (height > (rock ? 1.3f : t.kind == TREE_CEDAR ? 10.3f : 7.4f) * t.size)
        return false;
    float d = (rock ? 1.02f : .3f) * t.size + r;
    float dx = t.x - x, dz = t.z - z;
    if (dx * dx + dz * dz >= d * d)
        return false;
    if (center)
        *center = (Point){t.x, t.z};
    return true;
}

// Roots belong to 4 m squares, eight per page. Include the far side of
// page seams and preserve south-to-north, west-to-east contact order.
static bool rootAt(int u, int v, Tree *t) {
    int i = u >= 0 ? u / 8 : -1 - ((-1 - u) / 8);
    int j = v >= 0 ? v / 8 : -1 - ((-1 - v) / 8);
    return plantedTree(i, j, (v - j * 8) * 8 + u - i * 8, t);
}

bool groveContact(float x, float z, float r, float height, bool camera, Point *center) {
    // The camera, guide and feet repeatedly ask about the same squares.
    // Only cache immutable roots. Keep the exact height and radius tests
    // live. The widest boulder reaches less than 1.61 m (tests/region.c).
    if (r <= 2) {
        static struct {
            int x, z, count;
            bool valid;
            Tree trees[9];
        } patch[4][4];
        int u = fieldFloor(x / 4), v = fieldFloor((z - HEART_Z) / 4);
        int i = (unsigned)u & 3, j = (unsigned)v & 3;
        Tree *trees = patch[i][j].trees;
        if (!patch[i][j].valid || patch[i][j].x != u || patch[i][j].z != v) {
            int n = 0;
            for (int row = v - 1; row <= v + 1; ++row)
                for (int col = u - 1; col <= u + 1; ++col)
                    if (rootAt(col, row, &trees[n]))
                        n++;
            patch[i][j].x = u;
            patch[i][j].z = v;
            patch[i][j].count = n;
            patch[i][j].valid = true;
        }
        for (int n = 0; n < patch[i][j].count; ++n)
            if (touchesRoot(trees[n], x, z, r, height, camera, center))
                return true;
        return false;
    }
    // Wide searches have no fixed cap on the number of candidate roots.
    float reach = r + 1.61f;
    int left = (int)floorf((x - reach) / 4), right = (int)floorf((x + reach) / 4);
    int south = (int)floorf((z - HEART_Z - reach) / 4),
        north = (int)floorf((z - HEART_Z + reach) / 4);
    for (int v = south; v <= north; v++)
        for (int u = left; u <= right; u++) {
            Tree t;
            if (rootAt(u, v, &t) && touchesRoot(t, x, z, r, height, camera, center))
                return true;
        }
    return false;
}

static bool watchObstruction(float x, float z, float r, float height) {
    for (int k = 0; k < nWorks; k++) {
        const WatchWork *a = watchWorks + k;
        float dx = fabsf(x - a->x), dz = fabsf(z - a->z);
        if (dx >= a->w + r + .8f || dz >= a->d + r + .8f)
            continue;
        float h = ground(x, z) + height - COURT_Y;
        if (a->kind == WARD_ARCH || a->kind == WARD_SALLY) {
            bool mainGate = a->kind == WARD_ARCH;
            WatchArch arch = watchArch(mainGate);
            float across = mainGate ? dz : dx, along = mainGate ? dx : dz;
            float wall = mainGate ? a->w : a->d;
            if (along >= wall + r + .37f || across >= arch.half + .41f + r ||
                h - r >= a->h + (mainGate ? 2.66f : .48f))
                continue;
            if (across + r >= arch.half - .34f)
                return true;
            float t = (across + r) / arch.half;
            if (h + r >= arch.spring + arch.rise * sqrtf(1 - t * t) - .04f)
                return true;
            continue;
        }
        if (dx >= a->w + r || dz >= a->d + r)
            continue;
        if (a->kind == WARD_BEACON || a->kind == WARD_BELFRY || a->kind == WARD_TURRET) {
            if (h < a->h + 12 && dist(dx, dz) < a->w + r)
                return true;
        } else if (h < a->h + (a->kind == WARD_WALL ? 1.2f : 5))
            return true;
    }
    return false;
}

bool countryObstruction(float x, float z, float r, float height, bool camera) {
    if (!inCountry(x, z, r))
        return true;
    // The post and the nearby buildings use the same page, even at an edge.
    int page = pageIndex(blockX(x), blockZ(z));
    if (height < 3.68f && signOnPage(x, z, r + .16f, page) >= 0)
        return true;
    if (x > 397 && z > -74 && z < 6 && watchObstruction(x, z, r, height))
        return true;
    if (height < 1.1f && fabsf(x - 197) < 1.99f && fabsf(z - 56) < 11)
        return true;
    if (z < -575 && z > -590 && height < 3.27f) {
        float u, v;
        stitchBell(x < 0 ? -1 : 1, &u, &v);
        if (dist(x - u, z - v - 1) < r + .19f || (height > 1.68f && dist(x - u, z - v) < r + .55f))
            return true;
    }
    if (saltPool(x, z) && ground(x, z) + height < BRINE_LEVEL + r * .65f)
        return true;
    if (height < 1.1f && greyDepth(x, z) > -r) {
        int k = bridgeNear(x);
        if (k < 0 || fabsf(x - crossings[k]) > (crossings[k] ? 2.15f : 2.05f) - r)
            return true;
    }
    if (fabsf(x) < 60 && fabsf(z - HEART_Z) < 60)
        return false;
    if (z < -540 && z > -643 && x > 20)
        for (int i = 0; i < nTideHouses; ++i) {
            const TideHouse *h = tideHouses + i;
            if (height < h->h && fabsf(x - h->x) < r + h->w && fabsf(z - h->z) < r + h->d)
                return true;
        }
    if (groveContact(x, z, r, height, camera, NULL))
        return true;
    // The table includes two metres beyond each object's footprint
    // on every side. Wider queries still consider every landmark.
    if (r > 2)
        page = -1;
    int first = page < 0 ? 0 : markStart[page];
    int limit = page < 0 ? NMARKS : markStart[page + 1];
    for (int i = first; i < limit; i++) {
        const Waymark *m = waymarks + (page < 0 ? i : markIds[i]);
        float dx = fabsf(m->x - x), dz = fabsf(m->z - z);
        static const float heights[] = {4, 20, 3,  0,  10, 12, 32, 9, 0,  6, 3,  22, 7, 19,
                                        7, 8,  8,  16, 3,  4,  11, 4, 14, 5, 36, 12, 4, 13,
                                        6, 8,  18, 10, 14, 16, 35, 4, 7,  1, 3,  2,  1, 1};
        _Static_assert(COUNT(heights) == SITE_SADDLE + 1, "flight clearance");
        if (m->w <= 0 || dx > m->w + r || height > heights[m->kind])
            continue;
        if (m->d ? dz < m->d + r : dist(dx, dz) < m->w + r)
            return true;
    }
    return false;
}
int districtAt(float x, float z) {
    if (x > 252)
        return x > 388 ? 16 : z + 33 + 9 * cosf(.064f * x) < 0 ? 15 : 14;
    if (z < REACH_EDGE)
        return x < -36 ? 11 : x < 32 || z < -650 ? 12 : 13;
    if (z < -225)
        return x < -24 ? 8 : x > 25 ? 10 : 9;
    if (dist(x, z - 24) < 58)
        return 0;
    if ((fabsf(z - 27) < 17 && x > 60) || (x > 180 && z > 30))
        return 3;
    if (x < -131 && z < 62)
        return 6;
    if (x < -57 && z > 50)
        return x < -159 && z > 72 ? 7 : 2;
    if (z > 96)
        return 4;
    if (x > 25 && z < -26 && z > -130)
        return 1;
    return 5;
}
