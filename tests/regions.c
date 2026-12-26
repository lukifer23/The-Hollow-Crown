#ifdef NDEBUG
#undef NDEBUG
#endif
// Exercise the production landscape generator and packed index runs without
// a window. The runtime only retains the active region and one spare.
#include "../src/render/scenery.c"
#include <assert.h>
#include <time.h>

static unsigned district(int area) {
    static uint16_t indices[REMOTE_CORNERS];
    static Vertex packed[COUNT(verts)];
    writing = mapsInUse + 1;
    *writing = (Landscape){.welded.corner = indices};
    int total = 0, used = 0;
    unsigned fingerprint = 2166136261u;
    double cpu[4] = {0};
    for (int i = 0; i < ARCH_PARTS; i++) {
        clock_t start = clock();
        buildPart(area, i, total);
        cpu[i < CHUNKS ? 0 : i == MONUMENTS ? 1 : 2] += (clock() - start) * (1000.0 / CLOCKS_PER_SEC);
        assert(total + nv <= REMOTE_CORNERS && nv % 3 == 0);
        start = clock();
        int end = weld(&writing->welded, verts, nv, total, used, packed);
        cpu[3] += (clock() - start) * (1000.0 / CLOCKS_PER_SEC);
        assert(end >= used && end <= REMOTE_VERTICES);
        int run = 0;
        for (int j = 0; j < nv; j++) {
            while (total + j >= writing->welded.run[run].end) {
                run++;
                assert(run < writing->welded.runs);
            }
            Run r = writing->welded.run[run];
            int n = r.base + indices[total + j];
            assert(n >= used && n < end && !memcmp(&packed[n - used], verts + j, sizeof(Vertex)));
        }
        for (size_t n = 0; n < nv * sizeof(Vertex); n++)
            fingerprint = (fingerprint ^ ((unsigned char *)verts)[n]) * 16777619u;
        total += nv;
        used = end;
    }
    printf("Area %d: %d source corners, %d vertices, %d of %d KiB. Mesh %08x. "
           "CPU ms terrain %.3f landmarks %.3f soil %.3f packing %.3f\n", area, total, used,
           (int)(used * sizeof(Vertex) / 1024), (int)(REMOTE_VERTICES * sizeof(Vertex) / 1024),
           fingerprint, cpu[0], cpu[1], cpu[2], cpu[3]);
    return fingerprint;
}
int main(void) {
    world();
    unsigned first[OUTDOORS] = {0};
#define REGION(a, name, size, flags) a,
    const int regions[] = {LANDSCAPES(REGION)};
#undef REGION
    assert(regions[0] == FIELD);
    for (int i = 1; i < COUNT(regions); i++)
        first[i] = district(regions[i]);
    for (int i = COUNT(regions) - 1; i > 0; i--)
        assert(first[i] == district(regions[i]));
    puts("PASS remote landscape indices, bounds and draw order on return");
    return 0;
}
