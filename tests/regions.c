#ifdef NDEBUG
#undef NDEBUG
#endif
// Exercise the production landscape generator and packed index runs without
// a window. The valley stays pinned next to two remote slots.
#include "../src/render/scenery.c"
#include <assert.h>
#include <time.h>
#include "roads.h"
#include "rig.h"

// Draw a cape with two mirrored clasps. Check a complete orbit against
// scalar transforms and tri(), including exact edge views and cloth that
// must remain visible from either side. Runs on the ARM renderer too.
static void faceOrder(void) {
    const JointPoint dots[] = {{-256,-512,128,0}, {128,256,0,0}, {0,128,768,0},
                               {128,0,256,1}, {-1024,-256,128,1}, {128,128,-768,1}};
    const Facet cloth[] = {{0,1,2,0,BACK_HIDDEN | 4}, {1,2,4,1,6},
                           {3,4,5,1,BACK_HIDDEN | 10}, {3,5,4,0,BACK_HIDDEN | 14}};
    const Model cape = {dots, cloth, COUNT(dots), COUNT(cloth)};
    const Color colors[] = {0xb02824, 0xd8b94c};
    const V saved = eye;
    Rig rig;
    paintRig(&rig, colors, COUNT(colors));
    assert(!nv);
    for (int i = 0; i < 360; i++) {
        rootJoint(rig.pose, (V){-1, 2, 0}, i * .076f, .7f);
        rotateJoint(rig.pose + 1, rig.pose, (V){.5f, 0, 0}, .3f, i * .15f, -.2f);
        rig.pose[1].x = scaleV(rig.pose[1].x, -1);
        V p[COUNT(dots)];
        modelVertices(&rig, &cape, p);
        eye = i < COUNT(dots) ? p[i] : (V){4 * sinf(i * PI / 180), i % 7, 4 * cosf(i * PI / 180)};
        for (int k = 0; k < COUNT(cloth); k++) {
            Facet f = cloth[k];
            V a = p[f.a], b = p[f.b], c = p[f.c];
            V u = addV(b, scaleV(a, -1)), v = addV(c, scaleV(a, -1));
            float turn = (u.y*v.z-u.z*v.y)*(eye.x-a.x) + (u.z*v.x-u.x*v.z)*(eye.y-a.y)
                       + (u.x*v.y-u.y*v.x)*(eye.z-a.z);
            if (!(f.light & BACK_HIDDEN) || (dots[f.a].joint ? -turn : turn) >= 0)
                tri(a, b, c, rig.palette[f.paint][f.light & 15]);
        }
        int expected = nv;
        drawModel(&rig, &cape);
        assert(nv == 2 * expected && !memcmp(verts, verts + expected, sizeof(Vertex) * expected));
        nv = 0;
    }
    eye = saved;
    puts("PASS cape, 360 poses and reflections in draw order");
}

// Independent of the SIMD implementation. Each extreme must belong to
// this range, even for short runs and runs not divisible by four.
static void sameBox(const Vertex *data, int n) {
    const Bounds b = measure(data, n);
    if (!n) {
        assert(b.lo.x > b.hi.x && b.lo.y > b.hi.y && b.lo.z > b.hi.z);
        return;
    }
    unsigned seen = 0;
    for (int j = 0; j < n; ++j) {
        const Vertex p = data[j];
        assert(p.x >= b.lo.x && p.x <= b.hi.x && p.y >= b.lo.y && p.y <= b.hi.y &&
               p.z >= b.lo.z && p.z <= b.hi.z);
        seen |= (p.x == b.lo.x) | (p.x == b.hi.x) << 1 | (p.y == b.lo.y) << 2 |
                (p.y == b.hi.y) << 3 | (p.z == b.lo.z) << 4 | (p.z == b.hi.z) << 5;
    }
    assert(seen == 63);
}

static void sameRoads(int area) {
    for (int i = 0; i < CHUNKS; ++i) {
        int x = i % 8 * 16 - 64, z = i / 8 * 16 - 40;
        Parcel p;
        nearbyRoads(&p, area, x, z);
        const Parcel fallback = {.area = area, .n = -1};
        for (int k = 0; k < 17 * 17; ++k) {
            float a = x + k % 17, b = z + k / 17;
            bool trail = onTrail(area, a, b, 0);
            assert(onLocalRoad(&p, a, b) == trail && onLocalRoad(&fallback, a, b) == trail);
            if (area == MARCH) {
                float full = marchStreet(a, b), clipped = quayEdge(&p, a, b);
                // Water beyond the interpolation margin only needs a sign.
                if (full >= -1.5f || clipped >= -1.5f)
                    assert(full == clipped);
                assert(quayEdge(&fallback, a, b) == full);
            }
        }
    }
}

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
        sameBox(verts, nv);
        if (nv >= 35)
            for (int n = 31; n <= 34; n++)
                sameBox(verts + 1, n);
        start = clock();
        int end = weld(&writing->welded, verts, nv, total, used, packed, i < CHUNKS);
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
static void waitAtBell(void) {
    static Game g;
    BellView view = {0};
    g.page = FAR_MAP;
    g.p.area = FIELD;
    g.far.at = MAP_WINDMERE;
    g.far.ring = true;
    for (int i=0; i<30; ++i)
        assert(waitingForBell(&view, &g, true, -1) == -1); // Never been
    g.p.windSites = g.p.rootSites = 1;
    g.far.ring = false;
    for (int i=0; i<30; ++i)
        assert(waitingForBell(&view, &g, true, -1) == -1); // Journal map
    g.far.ring = true;
    for (int i=0; i<60; ++i) {
        g.far.at = i%2 ? MAP_WINDMERE : MAP_BLACKROOT;
        assert(waitingForBell(&view, &g, true, -1) == -1);
    }
    for (int i=0; i<4; ++i)
        assert(waitingForBell(&view, &g, true, -1) == -1);
    assert(waitingForBell(&view, &g, true, -1) == WINDMERE);
    assert(waitingForBell(&view, &g, false, WINDMERE) == WINDMERE);
    g.far.at = MAP_BLACKROOT; // Change of mind, let the other work stand
    for (int i=0; i<15; ++i)
        assert(waitingForBell(&view, &g, false, WINDMERE) == -1);
    assert(waitingForBell(&view, &g, false, WINDMERE) == BLACKROOT);
    view.ready = true;
    g.far.at = MAP_WINDMERE;
    for (int i=0; i<26; ++i)
        assert(waitingForBell(&view, &g, false, -1) == -1);
    g.page = PLAY;
    assert(waitingForBell(&view, &g, false, -1) == -1 && !view.ready && !view.rests);
    puts("PASS waybell browsing, visited places, cursor changes, one completed district and departure");
}
#include "district_uploads.h"

void checkPrints(void);

int main(void) {
    faceOrder();
    world();
    checkPrints();
    waitAtBell();
    unsigned first[OUTDOORS] = {0};
#define REGION(a, name, size, flags) a,
    const int regions[] = {LANDSCAPES(REGION)};
#undef REGION
    assert(regions[0] == FIELD);
    sameBox(NULL, 0);
    for (int i = 1; i < COUNT(regions); i++)
        sameRoads(regions[i]);
    puts("PASS roads, fallback, quay edges across every district");
    for (int i = 1; i < COUNT(regions); i++)
        first[i] = district(regions[i]);
    for (int i = COUNT(regions) - 1; i > 0; i--)
        assert(first[i] == district(regions[i]));
    transfers(first);
    previewTrips(first);
    approaches(first);
    junctions(first);
    homeRoads(first);
    openingTrips(first);
    runEdges();
    splitFaces();
    puts("PASS remote landscape indices, bounds and draw order on return");
    return 0;
}
