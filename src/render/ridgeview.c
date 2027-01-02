#include "horizon.h"

// Both terrain meshes follow these grid lines. Each 8 m edge uses either
// the straight chord or all five samples at 2 m spacing. Bound each half
// independently, including the chord midpoint. Round down to 1/128 m.
enum { CUT_TILES = SOUTH_SIDE * TILE_SIDE };
static int16_t floorLine[2][2 * ((TILES + 1) * TILES + (SHEETS - 1) * (CUT_TILES + 1) * CUT_TILES)];

static int16_t *line(int sheet, int axis, int k) {
    int first = sheet ? (TILES + 1) * TILES + (sheet - 1) * (CUT_TILES + 1) * CUT_TILES : 0;
    return floorLine[axis] + 2 * (first + k * landscape[sheet].tiles);
}

void buildRidges(void) {
    for (int sheet = 0; sheet < SHEETS; ++sheet) {
        const Sheet *map = landscape + sheet;
        for (int axis = 0; axis < 2; axis++) {
            for (int k = 0; k <= map->tiles; k++) {
                int fixed = k * 8;
                int16_t *section = line(sheet, axis, k);
                for (int i = 0; i < map->tiles; i++) {
                    float height[5];
                    for (int j = 0; j <= 8; j += 2) {
                        int t = i * 8 + j;
                        height[j / 2] =
                            ground(map->left * FIELD_CELL + (axis ? fixed : t),
                                   map->bottom * FIELD_CELL + HEART_Z + (axis ? t : fixed));
                    }
                    float mid = fminf(height[2], (height[0] + height[4]) * .5f);
                    for (int n = 0; n < 2; n++) {
                        float low = fminf(mid, fminf(height[4 * n], height[1 + 2 * n]));
                        section[2 * i + n] = floorf(128 * clamp(low, -256, 255));
                    }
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
    int sheet = surveyAt(blockX(e.x), blockZ(e.z));
    if (sheet >= SHEETS)
        sheet = SHEETS - 1;
    const Sheet *map = landscape + sheet;
    float bin[] = {(e.z - (float)HEART_Z - map->bottom * FIELD_CELL) * .125f,
                   (e.x - map->left * FIELD_CELL) * .125f};
    const uint8_t offsets[RIDGE_LINES] = {2, 3, 4, 5, 6, 8, 10, 12, 14, 16, 18, 21, 26};
    for (int i = 0; i < 4; i++) {
        RidgeSector *s = f->sector + i;
        int axis = i / 2, sign = i & 1 ? -1 : 1;
        float origin = bin[axis];
        s->start = 2 * bin[!axis];
        s->tiles = 2 * map->tiles;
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
    float left = u * (u < 0 ? inv : back) * .25f, right = v * (v < 0 ? back : inv) * .25f;
    float up = top * (top > 0 ? inv : back);
    for (int i = 0; i < s->count; i++) {
        const RidgeLine *r = s->line + i;
        float d = r->distance;
        if (d + 2 + .0005f * d * d >= near)
            break;
        float l = s->start + left * d - .01f, h = s->start + right * d + .01f;
        if (l < 0 || h >= s->tiles)
            continue;
        float y = 128 * (f->eye.y + up * d + .35f);
        int k = l, end = h;
        while (k <= end && r->surface[k] > y)
            k++;
        if (k > end)
            return true;
    }
    return false;
}
