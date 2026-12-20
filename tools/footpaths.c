// Compile walkable edges from production collision. Uniform clumps of
// open pasture, water and forest share tiles in the executable.
#include "footpaths.h"
#include <stdlib.h>

static uint8_t tiles[UINT16_MAX][PATH_SIDE * PATH_SIDE];
static int count;
static int intern(const uint8_t *p) {
    for (int i = 0; i < count; i++)
        if (!memcmp(p, tiles[i], sizeof tiles[i]))
            return i;
    if (count == UINT16_MAX) {
        fputs("Too many footpath tiles\n", stderr);
        exit(1);
    }
    memcpy(tiles[count], p, sizeof tiles[count]);
    return count++;
}

static void build(int area, Footmap m) {
    const int width = PATH_SIDE * m.cols, height = PATH_SIDE * m.rows;
    const float radius = outside(area) ? .65f : .58f;
    size_t bytes = (size_t)width * height;
    uint8_t *edge = calloc(bytes, 1), *ok = malloc(bytes);
    if (!edge || !ok)
        exit(1);
    for (int z = 0; z < height; z++)
        for (int x = 0; x < width; x++) {
            Point a = spot(m, x, z);
            ok[z * width + x] = !solid(area, a.x, a.z, radius);
        }
    for (int z = 0; z < height; z++)
        for (int x = 0; x < width; x++) {
            int index = z * width + x;
            if (!ok[index])
                continue;
            Point a = spot(m, x, z);
            for (int d = 0; d < 4; d++) {
                int u = x + stepX[d], v = z + stepZ[d];
                if (u < 0 || u >= width || v >= height || !ok[v * width + u])
                    continue;
                if (footLine(area, a, spot(m, u, v), radius)) {
                    edge[index] |= 1u << d;
                    edge[v * width + u] |= 1u << (d + 4);
                }
            }
        }
    printf("static const uint16_t pages%d[]={\n", area);
    for (int j = 0; j < height; j += PATH_SIDE) {
        for (int i = 0; i < width; i += PATH_SIDE) {
            uint8_t p[PATH_SIDE * PATH_SIDE];
            for (int z = 0; z < PATH_SIDE; z++)
                memcpy(p + z * PATH_SIDE, edge + width * (z + j) + i, PATH_SIDE);
            printf("%d,", intern(p));
        }
        puts("");
    }
    puts("};");
    free(edge);
    free(ok);
}

int main(void) {
    world();
    Footmap maps[AREAS] = {0};
    int bytes = 0;
    for (int a = 0; a < AREAS; a++) {
        if (a == KITE_SEA)
            continue;
        int scale = outside(a) ? 1 : 2;
        int w = scale * (int)places[a].width, h = scale * (int)places[a].depth;
        int center = a == FIELD ? HEART_Z : outside(a) ? 25 : 0;
        maps[a] = (Footmap){-w,
                            center - h,
                            (2 * w + PATH_SIDE - 1) / PATH_SIDE,
                            (2 * h + PATH_SIDE - 1) / PATH_SIDE,
                            scale,
                            NULL};
        bytes += maps[a].cols * maps[a].rows * 2;
        build(a, maps[a]);
    }
    puts("static const Footmap maps[AREAS]={");
    for (int a = 0; a < AREAS; a++) {
        Footmap m = maps[a];
        if (m.cols)
            printf("[%d]={%d,%d,%d,%d,%d,pages%d},\n", a, m.x, m.z, m.cols, m.rows, m.scale, a);
    }
    puts("};\nstatic const uint8_t links[][PATH_SIDE*PATH_SIDE]={");
    for (int i = 0; i < count; i++) {
        printf("{");
        for (int j = 0; j < PATH_SIDE * PATH_SIDE; j++)
            printf("%d,", tiles[i][j]);
        puts("},");
    }
    puts("};");
    fprintf(stderr, "%d unique tiles, %zu bytes of shared directions\n", count,
            bytes + count * sizeof tiles[0]);
    return fflush(stdout) != 0 || ferror(stdout);
}
