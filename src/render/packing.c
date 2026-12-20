#include "render.h"
#include <string.h>

// Direct-mapped reuse at load time. Compare all sixteen bytes, including
// edge tint and alpha. A hash collision can only cost a repeated vertex,
// never a face or a color. Work is bounded even on a very repetitive mesh.
int packRoom(const Vertex *input, int n, Vertex *out, uint16_t *order) {
    enum { BUCKETS = 4096 };
    _Static_assert(sizeof(Vertex) == 16, "expected GLES vertex");
    uint16_t lookup[BUCKETS] = {0};
    int count = 0;
    for (int i = 0; i < n; i++) {
        uint32_t w[4];
        const Vertex *v = input + i;
        memcpy(w, v, sizeof w);
        uint32_t h =
            w[0] * 2654435761u + w[1] * 2246822519u + w[2] * 3266489917u + w[3] * 668265263u;
        h ^= h >> 16;
        int key = h & (BUCKETS - 1);
        int j = lookup[key] - 1;
        if (j < 0 || memcmp(v, out + j, sizeof *v)) {
            if (count == UINT16_MAX)
                return 0;
            j = count++;
            out[j] = *v;
            lookup[key] = (uint16_t)count;
        }
        order[i] = (uint16_t)j;
    }
    return count;
}
