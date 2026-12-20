#include "horizon.h"

// Both terrain meshes follow these grid lines. Along any 8 m interval
// each one is piecewise linear through a subset of the same five samples,
// so even the coarsest diagonal cannot fall below this minimum.
enum { CUT_TILES = SOUTH_SIDE * TILE_SIDE };
static float floorLine[2][(TILES + 1) * TILES + (CUT_TILES + 1) * CUT_TILES];

static float *line(int sheet, int axis, int k) {
    int first = sheet ? (TILES + 1) * TILES : 0;
    return floorLine[axis] + first + k * landscape[sheet].tiles;
}

void buildRidges(void) {
    for (int sheet = 0; sheet < SHEETS; ++sheet) {
        const Sheet *map = landscape + sheet;
        for (int axis = 0; axis < 2; axis++) {
            for (int k = 0; k <= map->tiles; k++) {
                int fixed = k * 8;
                float *section = line(sheet, axis, k);
                for (int i = 0; i < map->tiles; i++) {
                    float low = 1e5f;
                    for (int j = 0; j <= 8; j += 2) {
                        int t = i * 8 + j;
                        float y = ground(map->left * FIELD_CELL + (axis ? fixed : t),
                                         map->bottom * FIELD_CELL + HEART_Z + (axis ? t : fixed));
                        if (y < low)
                            low = y;
                    }
                    section[i] = low;
                }
            }
        }
    }
}

// Select a bounded set of nearer cross sections in each direction.
// A low camera might see beneath the terrain at the near clip plane.
void frameRidges(Frustum *f) {
    V e = f->eye;
    for (int k = 0; k < 4; k++)
        f->sector[k].count = 0;
    if (!inCountry(e.x, e.z, 1) || e.y < ground(e.x, e.z) + 1)
        return;
    // A proof is local to one sheet. Never extend a screening line over
    // the open space beside the narrower one, even when viewing the join.
    int sheet = e.z < SOUTH_EDGE;
    const Sheet *map = landscape + sheet;
    float bin[] = {(e.z - HEART_Z - map->bottom * FIELD_CELL) * .125f,
                   (e.x - map->left * FIELD_CELL) * .125f};
    const uint8_t offsets[RIDGE_LINES] = {2, 3, 5, 8, 12, 18};
    for (int i = 0; i < 4; i++) {
        RidgeSector *s = f->sector + i;
        int axis = i / 2, sign = i & 1 ? -1 : 1;
        float origin = bin[axis];
        s->start = bin[!axis];
        s->tiles = map->tiles;
        int base = sign > 0 ? floorf(origin) : ceilf(origin);
        for (int n = 0; n < RIDGE_LINES; n++) {
            int k = base + sign * offsets[n];
            if (k < 0 || k > map->tiles)
                break;
            s->line[s->count++] = (RidgeLine){line(sheet, axis, k), (k - origin) * sign * 8};
        }
    }
}

bool behindRidge(const Frustum *f, const Bounds *b) {
    float x = b->lo.x - f->eye.x, X = b->hi.x - f->eye.x;
    float z = b->lo.z - f->eye.z, Z = b->hi.z - f->eye.z;
    bool east = fabsf(x + X) > fabsf(z + Z);
    bool reverse = (east ? x + X : z + Z) < 0;
    const RidgeSector *s = f->sector + 2 * east + reverse;
    float a = east ? x : z, h = east ? X : Z;
    float near = reverse ? -h : a, far = reverse ? -a : h;
    if (!s->count || near <= s->line[0].distance + 2)
        return false;
    // Bound all rays to this box, even the farther corners. Only skip
    // when *every* interval across one line screens the highest ray.
    float u = east ? z : x, v = east ? Z : X, top = b->hi.y - f->eye.y;
    float inv = 1 / near, back = 1 / far;
    float left = u * (u < 0 ? inv : back) * .125f, right = v * (v < 0 ? back : inv) * .125f;
    float up = top * (top > 0 ? inv : back);
    for (int i = 0; i < s->count; i++) {
        const RidgeLine *r = s->line + i;
        float d = r->distance;
        if (d + 2 + .0005f * d * d >= near)
            break;
        float l = s->start + left * d - .01f, h = s->start + right * d + .01f;
        if (l < 0 || h >= s->tiles)
            continue;
        float y = f->eye.y + up * d + .35f;
        int k = l, end = h;
        while (k <= end && r->surface[k] > y)
            k++;
        if (k > end)
            return true;
    }
    return false;
}
