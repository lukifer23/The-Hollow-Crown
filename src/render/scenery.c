#include "gl.h"
#include "art.h"
#if defined(__APPLE__)
#include "DFMeadow.h"
#include "DFTerrain.h"
#endif
#include <stdlib.h>

#if defined(__APPLE__)
#define TILE_DECL(area, image, width, flags)
#else
#define TILE_DECL(area, image, width, flags) extern const unsigned char tile_##image[];
#endif
LANDSCAPES(TILE_DECL)
#undef TILE_DECL
static const struct {
    const unsigned char *data;
    int width;
} maps[OUTDOORS] = {
#if defined(__APPLE__)
#define TILE_DEF(area, image, width, flags) [INDEX_##area] = {NULL, width},
#else
#define TILE_DEF(area, image, width, flags) [INDEX_##area] = {tile_##image, width},
#endif
    LANDSCAPES(TILE_DEF)
#undef TILE_DEF
};
#if defined(__APPLE__)
// Each host start can map the artwork at different addresses. Keep
// references to the slots, never to the previous scene's mappings.
static const unsigned char *mapData(int i) {
    static const unsigned char *const *const slots[OUTDOORS] = {
#define TILE_DEF(area, image, width, flags) [INDEX_##area] = &tile_##image,
        LANDSCAPES(TILE_DEF)
#undef TILE_DEF
    };
    return *slots[i];
}
#else
static const unsigned char *mapData(int i) { return maps[i].data; }
#endif

enum { STEPS = 7 };
typedef struct {
    int start, count;
    float x, z;
    Bounds bounds;
    int upTo[STEPS]; // For landmarks and houses. See biggestFirst
} Cell;
enum { CHUNKS = 64, MONUMENTS = CHUNKS, GROUND = MONUMENTS + 1 };

// Preserve tree spans inside a cell so foliage between camera and player
// can be omitted without resubmitting a buffer or cutting a hole in terrain.
typedef struct {
    int id, start, end, full; // Up to full is what it looks like from far off
} Span;
typedef struct {
    int start, end;
} Leave; // Corners to leave out

// Keep the title village and the last two remote districts. Pairs of arches
// and the title screen can round-trip without replacing large buffers.
enum { LUMPS = 96 };
// A flat panel repeats two of its six corners, and this GPU works through
// every one it is given. Each landscape keeps a corner once. Ranges are still
// counted in the original corners, so cells, trees and landmarks don't change.
// Sixteen bit indices need a fresh base now and then.
typedef struct {
    int first, end, base;
} Run;
typedef struct {
    uint16_t *corner;
    Run run[8];
    int runs;
} Welded;
typedef struct {
    Welded welded;
    Cell cells[GROUND + CHUNKS];
    Cell built[CHUNKS]; // The end of each cell, after its trees: whatever somebody put there
    Cell lumps[LUMPS]; // Its landmarks, a few boards and stones at a time, so that the ones behind you can stay there
    int lumpCount;
    Meadow meadow[CHUNKS];
    Span spans[CANOPY];
    int area, spanCount, bytes, painted;
    GLuint vbo;
} Landscape;
void cottageOutside(const Save *p);
static Landscape mapsInUse[3], *active, *writing;
static GLuint surfaces[COUNT(mapsInUse)];
enum { DISTRICT_WIDTH = 512, DISTRICT_BYTES = ((DISTRICT_WIDTH * DISTRICT_WIDTH * 4 - 1) / 3) * 2 };
#define PAINT_SIZE(a, name, w, flags)                                                              \
    _Static_assert(a == FIELD || w == DISTRICT_WIDTH, "remote paint size");
LANDSCAPES(PAINT_SIZE)
#undef PAINT_SIZE
static int offset, oldest;
static Cell middle[CHUNKS], buildings[CHUNKS];
// Each house is its body, with the roof, and then each wall in turn: what's on
// it, and the small things you only notice close up. The house hides at least
// two of its own walls. See visibility.c.
enum { HOUSES = 12, BODY = 0, SIDES = 4, PARTS = 1 + 2 * SIDES, SMALL_THINGS = 28 };
static Cell homestead[HOUSES][PARTS];

// The village buffer stays resident. Group the tower, each crossing,
// arches and reaches of river by the actual bounds of each feature.
static Cell monuments[2 * COUNTRY_SIDE + 40];
static int monumentCount, head;

// A lantern's cap is a pixel wide from the far end of the valley, and there are a
// lot of them. Landmarks and houses keep their biggest pieces first, so that from
// a long way off it's possible to stop before the ones that nobody could see.
static const float sizes[STEPS] = {1.4f, 1, .7f, .45f, .3f, .2f, .12f};
static void biggestFirst(Vertex *v, Cell *c) {
    if (!c->count) {
        memset(c->upTo, 0, sizeof c->upTo);
        return;
    }
    Uint64 then = stats.census ? SDL_GetPerformanceCounter() : 0;
    const int triangles = c->count / 3;
    // Each caller sorts a complete span within verts[0..nv). Borrow the
    // unused tail for a copy and one size byte per triangle.
    size_t bytes = c->count * sizeof *v + triangles;
    bool fits = bytes <= (COUNT(verts) - nv) * sizeof *v;
    Vertex *loose = fits ? verts + nv : malloc(bytes);
    if (!loose)
        abort();
    unsigned char *size = (unsigned char *)(loose + c->count);
    int many[STEPS + 1] = {0}, next[STEPS + 1];
    memcpy(loose, v, c->count * sizeof *loose);
    for (int i = 0; i < triangles; i++) {
        float longest = 0;
        for (int k = 0; k < 3; k++) {
            const Vertex *a = loose + 3 * i + k, *b = loose + 3 * i + (k + 1) % 3;
            float x = a->x - b->x, y = a->y - b->y, z = a->z - b->z;
            float edge = x * x + y * y + z * z;
            if (edge > longest)
                longest = edge;
        }
        int mine = 0;
        while (mine < STEPS && longest < sizes[mine] * sizes[mine])
            mine++;
        many[size[i] = mine]++;
    }
    for (int step = 0, n = 0; step <= STEPS; step++) {
        next[step] = n;
        n += 3 * many[step];
        if (step < STEPS)
            c->upTo[step] = n;
    }
    for (int i = 0; i < triangles; i++) {
        memcpy(v + next[size[i]], loose + 3 * i, 3 * sizeof *loose);
        next[size[i]] += 3;
    }
    if (!fits)
        free(loose);
    if (stats.census) {
        ++stats.district.sorts;
        stats.district.sortAllocs += !fits;
        stats.district.sortMs += elapsedMs(then);
    }
}
// How much of it there's any point in drawing from here
static int worthSeeing(const Cell *c) {
    const float x = fmaxf(0, fmaxf(c->bounds.lo.x - eye.x, eye.x - c->bounds.hi.x)), z = fmaxf(0, fmaxf(c->bounds.lo.z - eye.z, eye.z - c->bounds.hi.z));
    const float least = .0065f * dist(x, z) / lensScale; // About two pixels
    for (int k = 0; k < STEPS; k++)
        if (sizes[k] <= least)
            return c->upTo[k];
    return c->count;
}

void endLandmark(void) {
    if (nv == head)
        return;
    if (monumentCount == COUNT(monuments) || nv < head)
        abort();
    Cell *m = &monuments[monumentCount++];
    *m = (Cell){.start = offset + head, .count = nv - head, .bounds = measure(verts + head, nv - head)};
    biggestFirst(verts + head, m);
    head = nv;
}

void plantRange(int i, int start, int full) {
#if defined(__APPLE__)
    dfTreeEnd();
#endif
    if (writing->spanCount >= CANOPY)
        abort();
    writing->spans[writing->spanCount++] = (Span){i, offset + start, offset + nv, offset + full};
}
void treerange(int i, int start) {
    plantRange(i, start, start);
}

// The synchronous field builder and the incremental arch builder must
// emit identical offsets, bounds and tree spans, regardless of frame order.
static void buildPart(int area, int i, int total) {
    int row = i < GROUND ? i : i - GROUND;
    int x = row % 8 * 16 - 64, z = row / 8 * 16 - 40;
    nv = 0;
    offset = total;
    if (i < CHUNKS)
        terrain(area, x, z, false);
    else if (i >= GROUND)
        soil(area, x, z);
    else if (i == MONUMENTS) {
        if (area == FIELD)
            monumentCount = head = 0;
        buildLandmarks(area);
        if (area == FIELD)
            endLandmark();
        else {
            int each = (nv / 3 + LUMPS - 1) / LUMPS, most = 3 * (each > 120 ? each : 120);
            writing->lumpCount = 0;
            for (int from = 0; from < nv; from += most) {
                int count = from + most < nv ? most : nv - from;
                writing->lumps[writing->lumpCount++] = (Cell){.start = total + from, .count = count, .bounds = measure(verts + from, count)};
                biggestFirst(verts + from, writing->lumps + writing->lumpCount - 1);
            }
        }
    }
    if (blooming(area) && i < GROUND) // Wherever winter comes
        snowCaps(0);
    if (i < CHUNKS)
        writing->meadow[i] = meadow;
    writing->cells[i] = (Cell){total, nv, x + 8, z + 8, measure(verts, nv), {0}};
    if (i < CHUNKS && area != FIELD) {
        const Span *last = writing->spanCount ? writing->spans + writing->spanCount - 1 : NULL;
        const int trees = last && last->start >= total ? last->end - total : 0, plants = meadow.grass + meadow.near + meadow.far;
        const int from = trees > plants ? trees : plants;
        Bounds bounds = from ? measure(verts + from, nv - from) : writing->cells[i].bounds;
        writing->built[i] = (Cell){.start = total + from, .count = nv - from, .bounds = bounds};
        biggestFirst(verts + from, writing->built + i);
    }
}

enum { STATIC_VERTICES = 600000, NEARBY = 32 };

// Four packed words, compared by bits (including the sign of zero).
// The ARM build calls bcmp for a constant-size memcmp in this loop.
static inline bool sameCorner(const Vertex *v, const uint32_t a[4]) {
    uint32_t b[4];
    memcpy(b, v, sizeof b);
    return ((b[0] ^ a[0]) | (b[1] ^ a[1]) | (b[2] ^ a[2]) | (b[3] ^ a[3])) == 0;
}

static inline bool twins(const Vertex *v, const Vertex *previous) {
    uint32_t words[4];
    memcpy(words, v, sizeof words);
    return sameCorner(previous, words);
}

// The remote prop builder emits mostly independent faces, split quads and
// beams. Reuse a shared edge from the preceding triangle or the previous
// end cap (two side triangles between caps). Only read indices from this
// cell and run. A different tint, position or winding simply falls through.
static inline int packFace(const Vertex *v, uint16_t *idx, int span, int next, Vertex *dst) {
    if (span >= 3 && twins(v, v - 1)) {
        if (twins(v + 1, v - 2)) {
            idx[0] = idx[-1];
            idx[1] = idx[-2];
            idx[2] = next;
            *dst = v[2];
            return 1;
        }
        if (twins(v + 2, v - 3)) {
            idx[0] = idx[-1];
            idx[1] = next;
            idx[2] = idx[-3];
            *dst = v[1];
            return 1;
        }
    }
    for (int back = 3; back <= 9 && span >= back; back += 6)
        if (twins(v, v - back) && twins(v + 1, v - back + 2)) {
            idx[0] = idx[-back];
            idx[1] = idx[2 - back];
            idx[2] = next;
            *dst = v[2];
            return 1;
        }
    idx[0] = next;
    idx[1] = next + 1;
    idx[2] = next + 2;
    memcpy(dst, v, 3 * sizeof *v);
    return 3;
}

// Pack corners in after the ones that are there. Only look back a few, which keeps
// ranges compact. Most corners are new. Test any hit against both the
// window and the exact bytes. A stale bucket from another span is harmless.
// Out is where corner number start goes. The pinned valley packs in place.
static int weld(Welded *w, const Vertex *v, int count, int at, int start, Vertex *out,
                bool panels) {
    static int lately[1024];
    if (count % 3)
        return -1;
    _Static_assert(sizeof *v == 16, "four words to a corner");
    if (!w->runs)
        w->run[w->runs++] = (Run){0, 0, 0};
    int base = w->run[w->runs - 1].base;
    int floor = base > start ? base : start;
    int kept = start, first = 0;
    uint16_t *index = w->corner + at;
    for (int i = 0; i < count; i += 3) {
        // Keep whole triangles together, even across an upload boundary.
        if (kept - base > UINT16_MAX - 3) {
            if (w->runs == COUNT(w->run))
                return -1;
            w->run[w->runs - 1].end = at + i;
            floor = base = kept;
            first = i;
            w->run[w->runs++] = (Run){at + i, at + i, base};
        }
        // A folded crown can share a painted corner with several
        // earlier faces. Panels otherwise want just the previous edge.
        bool panel = panels;
#if defined(DF_IOS_PORT)
        if (v[i].a == DFLeaves || v[i].a == DFLeavesSnow) panel = false;
#endif
        if (panel) {
            kept += packFace(v + i, index + i, i - first, kept - base, out + (kept - start));
            continue;
        }
        for (int k = i; k < i + 3; ++k) {
            uint32_t a[4];
            memcpy(a, v + k, sizeof a);
            unsigned hash = (a[0] ^ a[2] * 3 ^ a[1] * 7 ^ a[3]) * 2654435761u;
            int *seen = lately + (hash >> 22);
            int j = *seen;
            if ((unsigned)(kept - 1 - j) >= NEARBY || j < floor ||
                !sameCorner(out + (j - start), a)) {
                memcpy(out + (kept - start), a, sizeof a);
                *seen = j = kept++;
            }
            index[k] = j - base;
        }
    }
    w->run[w->runs - 1].end = at + count;
    return kept;
}

static void corners(int base) {
    VertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(Vertex), (void *)(base * sizeof(Vertex)));
    VertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(Vertex),
                        (void *)(base * sizeof(Vertex) + 12));
}

void landBatch(GLuint buffer, int start, int count) {
    const Welded *w = NULL;
    for (int i = 0; i < COUNT(mapsInUse); i++)
        if (buffer == mapsInUse[i].vbo)
            w = &mapsInUse[i].welded;
    if (!w) {
        batch(start, count);
        return;
    }
    for (int k = 0; k < w->runs && count > 0; k++) {
        if (start >= w->run[k].end)
            continue;
        int n = w->run[k].end - start;
        if (n > count)
            n = count;
        corners(w->run[k].base);
        DrawElements(GL_TRIANGLES, n, GL_UNSIGNED_SHORT, w->corner + start);
        stats.calls++;
        stats.tris += n / 3;
        start += n;
        count -= n;
    }
}

#if defined(__APPLE__)
// Fog is applied in the Metal world shader. Submit neighboring
// visible spans together, regardless of their distance.
static void piece(int start, int count) {
    landBatch(active->vbo, start, count);
}

// Next to each other goes in one piece, up to the first that's too far off to need all of itself.
static struct {
    int start, count;
    unsigned maps;
} joined;
static void sendJoined(void) {
    if (joined.count) {
        unsigned mark = dfMetalCasterMark();
        piece(joined.start, joined.count);
        dfMetalBoundCasters(mark,joined.maps);
    }
    joined.count = 0;
    joined.maps = 0;
}
static void join(const Cell *c) {
    if (joined.count && joined.start + joined.count != c->start)
        sendJoined();
    if (!joined.count)
        joined.start = c->start;
    joined.count += worthSeeing(c);
    joined.maps |= dfTerrainMaps(c->bounds);
}
#else
// Things in the haze wait until everything nearer has been drawn, so that the
// program only changes once.
static struct {
    int start, count;
} hazy[160];
static int hazyCount;
static void piece(int start, int count, bool haze) {
    if (count <= 0)
        return;
    if (!haze) {
        landBatch(active->vbo, start, count);
        return;
    }
    if (hazyCount && hazy[hazyCount - 1].start + hazy[hazyCount - 1].count == start) {
        hazy[hazyCount - 1].count += count;
        return;
    }
    if (hazyCount == COUNT(hazy)) {
        throughHaze(true);
        landBatch(active->vbo, start, count);
        throughHaze(false);
        return;
    }
    hazy[hazyCount].start = start;
    hazy[hazyCount++].count = count;
}
static void intoTheHaze(void) {
    throughHaze(true);
    for (int i = 0; i < hazyCount; i++)
        landBatch(active->vbo, hazy[i].start, hazy[i].count);
    hazyCount = 0;
}

// Next to each other goes in one piece, up to the first that's too far off to need all of itself.
static struct {
    int start, count;
    bool haze;
} joined;
static void sendJoined(void) {
    if (joined.count)
        piece(joined.start, joined.count, joined.haze);
    joined.count = 0;
}
static void join(const Cell *c) {
    const bool haze = !beforeHaze(&c->bounds);
    if (joined.count && (joined.start + joined.count != c->start || joined.haze != haze))
        sendJoined();
    if (!joined.count) {
        joined.start = c->start;
        joined.haze = haze;
    }
    joined.count += worthSeeing(c);
}
#endif
static void drawMonuments(const Cell *all, int many, const Frustum *f) {
    for (int i = 0; i < many; i++)
        if (!f || inFrustum(f, &all[i].bounds))
            join(all + i);
    sendJoined();
}

// Which wall is all of this in front of? Next to each other going round, so
// the two you can see are usually one piece.
static int wallOf(const House *b, float top, const Vertex *v) {
    float out[SIDES] = {99, 99, 99, 99};
    for (int k = 0; k < 3; k++) {
        if (v[k].y > top)
            return BODY;
        out[0] = fminf(out[0], b->z - b->d - v[k].z);
        out[1] = fminf(out[1], v[k].x - b->x - b->w);
        out[2] = fminf(out[2], v[k].z - b->z - b->d);
        out[3] = fminf(out[3], b->x - b->w - v[k].x);
    }
    for (int k = 0; k < SIDES; k++)
        if (out[k] > .01f)
            return 1 + k;
    return BODY;
}
// Put what's in verts from start on into that order.
static bool sortWalls(int index, int start, int total, Cell *part) {
    const House *b = houses + index;
    int count = nv - start;
    Vertex *loose = malloc(count * sizeof *loose);
    if (!loose)
        return false;
    memcpy(loose, verts + start, count * sizeof *loose);
    float top = ground(b->x, b->z) + b->h + .01f;
    nv = start;
    for (int k = 0; k < PARTS; k++) {
        int from = nv;
        for (int i = 0; i < count; i += 3) {
            int wall = wallOf(b, top, loose + i);
            bool small = start + i >= upClose[0] && start + i < upClose[1];
            if ((wall ? 2 * wall - 1 + small : BODY) == k) {
                memcpy(verts + nv, loose + i, 3 * sizeof *loose);
                nv += 3;
            }
        }
        part[k] = (Cell){total + from - start, nv - from, b->x, b->z, measure(verts + from, nv - from), {0}};
        biggestFirst(verts + from, part + k);
    }
    free(loose);
    return true;
}
static bool partShows(const Cell *part, int k, const Frustum *f) {
    if (!part[k].count || (k && k % 2 == 0 && dist(part->x - eye.x, part->z - eye.z) > (float)SMALL_THINGS))
        return false;
    return inFrustum(f, &part[k].bounds);
}
static void drawHomesteads(const Frustum *f) {
    for (int i = 0; i < nhouses; i++)
        for (int k = 0; k < PARTS; k++)
            if (partShows(homestead[i], k, f))
                join(&homestead[i][k]);
    sendJoined();
}

// The CPU staging array lives only for this transfer, never on steady frames.
static bool makeScenery(int area) {
    Uint64 begin = SDL_GetPerformanceCounter();
    writing = active;
    BindBuffer(GL_ARRAY_BUFFER, active->vbo);
    int total = 0;
    Vertex *all = malloc(STATIC_VERTICES * sizeof(Vertex));
    if (!all)
        return false;
    int normal=COUNT(active->cells);
    for (int i = 0; i < normal+(area==FIELD?2*CHUNKS:0); i++) {
        if(i < normal)
            {
            buildPart(area, i, total);
            }
        else {
            int k=(i-normal)%CHUNKS, x=k%8*16-64, z=k/8*16-40;
            bool homes=i>=normal+CHUNKS;
            nv=0;
            if(homes) villageCell(x,z), snowCaps(0);
            else terrain(FIELD,x,z,true);
            (homes ? buildings : middle)[k] = (Cell){total, nv, x + 8, z + 8, measure(verts, nv), {0}};
        }
        if (nv + total > STATIC_VERTICES) {
            fprintf(stderr, "Static budget exceeded\n");
            free(all);
            return false;
        }
        memcpy(all + total, verts, nv * sizeof(Vertex));
        total += nv;
    }
    if (nhouses > HOUSES)
        abort();
    for (int i = 0; area == FIELD && i < nhouses; i++) {
        if (i == COTTAGE_HOUSE) // That one can change. See annex.c.
            continue;
        nv = 0;
        house(i);
        snowCaps(0);
        if (!sortWalls(i, 0, total, homestead[i]) || nv + total > STATIC_VERTICES) {
            fprintf(stderr, "Static budget exceeded\n");
            free(all);
            return false;
        }
        memcpy(all + total, verts, nv * sizeof(Vertex));
        total += nv;
    }
    free(active->welded.corner);
    active->welded = (Welded){.corner = malloc(total * sizeof(uint16_t))};
    int kept = active->welded.corner ? weld(&active->welded, all, total, 0, 0, all, false) : -1;
    if (kept < 0) {
        fprintf(stderr, "Village corners exceeded their index runs\n");
        free(all);
        return false;
    }
    int bytes = kept * sizeof(Vertex);
    stats.prepareMs += elapsedMs(begin);
    begin = SDL_GetPerformanceCounter();
    BufferData(GL_ARRAY_BUFFER, bytes, all, GL_STATIC_DRAW);
    stats.uploadMs += elapsedMs(begin);
    free(all);
    stats.uploadBytes += bytes;
    active->bytes = bytes;
    fprintf(stderr, "landscape %d, %d triangles, %d KiB, %d of %d corners\n", area, total / 3,
            bytes / 1024, kept, total);
    return GetError() == GL_NO_ERROR;
}

int groundTexture(GLuint tex, const unsigned char *data, int width, bool grey) {
    Uint64 start = SDL_GetPerformanceCounter();
    int bytes = 0;
    BindTexture(GL_TEXTURE_2D, tex);
    // The one-texel tail is only one or two bytes. Mip chains are tightly packed.
    GLenum format = grey ? GL_LUMINANCE : GL_RGB;
    GLenum type = grey ? GL_UNSIGNED_BYTE : GL_UNSIGNED_SHORT_5_6_5;
    PixelStorei(GL_UNPACK_ALIGNMENT, grey ? 1 : 2);
    for (int w = width, level = 0; w > 0; w /= 2, ++level) {
        TexImage2D(GL_TEXTURE_2D, level, format, w, w, 0, format, type, data + bytes);
        bytes += w * w * (grey ? 1 : 2);
    }
    PixelStorei(GL_UNPACK_ALIGNMENT, 4);
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_NEAREST);
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    stats.uploadMs += elapsedMs(start);
    stats.uploadBytes += bytes;
    return GetError() == GL_NO_ERROR ? bytes : 0;
}

// The two loaders use the same tightly packed RGB565 mip chains. Derive
// level and row from the byte offset so cancelling a partially loaded
// chain needs just one reset. The texture is never used until complete.
int paintRows(GLuint tex, const unsigned char *data, int width, int offset, int budget) {
    BindTexture(GL_TEXTURE_2D, tex);
    PixelStorei(GL_UNPACK_ALIGNMENT, 2);
    int sent = 0;
    for (int level = 0, w = width; w > 0; level++, w >>= 1) {
        int stride = 2 * w;
        if (offset >= stride * w) {
            offset -= stride * w;
            data += stride * w;
            continue;
        }
        int first = offset / stride;
        int rows = (budget - sent) / stride;
        if (rows > w - first)
            rows = w - first;
        if (rows <= 0)
            break;
        TexSubImage2D(GL_TEXTURE_2D, level, 0, first, w, rows, GL_RGB, GL_UNSIGNED_SHORT_5_6_5,
                      data + offset);
        sent += rows * stride;
        if (first + rows < w)
            break;
        offset = 0;
        data += stride * w;
    }
    PixelStorei(GL_UNPACK_ALIGNMENT, 4);
    return GetError() == GL_NO_ERROR ? sent : -1;
}

// Brindlewick stays pinned. An approach owns at most one incomplete
// buffer. Never let staticGeometry see a partial buffer, even after a
// load from a save beside a gate. Each district has a 3.5 MiB limit.
enum {
    ARCH_PARTS = CHUNKS * 2 + 1,
    REMOTE_VERTICES = 224 * 1024,
    REMOTE_CORNERS = 320 * 1024, // Before any are shared
    BURST = 8192, // 128 KiB at 16 bytes per vertex
    PIECES = 6
};
static struct {
    Landscape *slot;
    int head; // First queued vertex. Never move a partial batch just to consume its front.
    int area, part, used, waiting, corners, paintedBytes;
    Vertex batch[COUNT(verts) + BURST];
} progress;

static Landscape *resident(int area) {
    for (int i = 0; i < COUNT(mapsInUse); ++i)
        if (mapsInUse[i].area == area)
            return &mapsInUse[i];
    return NULL;
}
static void choose(Landscape *s) {
    active = s;
    if (s != mapsInUse)
        oldest = 3 - (int)(s - mapsInUse);
    stats.geometryKiB = s->bytes / 1024;
}

// A slot initially has its neighbor's paint but no mesh. An early visit to
// the falls should not overwrite Windmere and then repaint the falls twice.
// Prefer a free slot, and never touch either the pinned or active landscape.
static int slotForDistrict(int area) {
    int key = surveyIndex(area);
    for (int k = 1; k <= 2; ++k)
        if (mapsInUse[k].area < 0 && mapsInUse[k].painted == key)
            return k;
    for (int k = 1; k <= 2; ++k)
        if (mapsInUse[k].area < 0)
            return k;
    return active == mapsInUse + oldest ? 3 - oldest : oldest;
}

// All generation and GLES work runs on the presentation thread. A cold
// Continue can finish synchronously, but normal play advances one burst.
static bool advance(int area) {
    Uint64 begin = SDL_GetPerformanceCounter();
    DistrictWork *report = &stats.district;
    if (stats.census)
        report->district = area;
    if (!progress.slot || progress.area != area) {
        if (progress.slot) {
            ++stats.gateCancelled;
            if (stats.census)
                report->cancelled = progress.area;
        }
        int k = slotForDistrict(area);
        Landscape *s = mapsInUse + k;
        if (s->area >= 0) {
            if (stats.census)
                report->evicted = s->area;
            ++stats.evicted;
            --stats.residentMaps;
        }
        s->spanCount = 0;
        s->area = -1;
        progress.slot = s;
        progress.head = 0;
        progress.area = area;
        progress.part = progress.waiting = progress.used = progress.corners = progress.paintedBytes = 0;
        s->welded.runs = 0;
    }
    writing = progress.slot;
    int target = surveyIndex(area);
    // Use the same per-frame allowance for paint and vertices. A nearby
    // arch may borrow a cold slot, never the one under the player's feet.
    if (writing->painted != target) {
        writing->painted = -1;
        int sent = paintRows(surfaces[writing - mapsInUse], mapData(target), DISTRICT_WIDTH,
                             progress.paintedBytes, BURST * sizeof(Vertex));
        if (sent <= 0)
            return false;
        progress.paintedBytes += sent;
        if (progress.paintedBytes == DISTRICT_BYTES)
            writing->painted = target;
        if (stats.census) {
            report->paintMs += elapsedMs(begin);
            report->paintBytes += sent;
        }
        stats.gatePending = ARCH_PARTS;
        stats.uploadBytes += sent;
        stats.uploadMs += elapsedMs(begin);
        stats.streamMs += elapsedMs(begin);
        stats.lastStreamMs = stats.streamMs;
        stats.streamKiB = stats.uploadBytes / 1024;
        return true;
    }
    for (int i = 0; i < PIECES && progress.part < ARCH_PARTS && progress.waiting < BURST; ++i) {
        int n = progress.part++;
        int part = n < CHUNKS ? n : n == CHUNKS ? MONUMENTS : GROUND + n - CHUNKS - 1;
        Uint64 then = stats.census ? SDL_GetPerformanceCounter() : 0;
        buildPart(area, part, progress.corners);
        if (stats.census) {
            // Includes bounds, ordering, and spans, so don't add sortMs again.
            float *stage = part < CHUNKS       ? &report->propsMs
                           : part == MONUMENTS ? &report->landmarksMs
                                               : &report->groundMs;
            *stage += elapsedMs(then);
            report->corners += nv;
            then = SDL_GetPerformanceCounter();
        }
        // Wait until even the unshared corners of a whole cell would
        // run out of room. Preserve queued bytes and all global offsets.
        if (progress.head + progress.waiting + nv > COUNT(progress.batch)) {
            size_t bytes = progress.waiting * sizeof(Vertex);
            memmove(progress.batch, progress.batch + progress.head, bytes);
            if (stats.census)
                report->movedBytes += bytes;
            progress.head = 0;
        }
        const int first = progress.used + progress.waiting;
        Vertex *tail = progress.batch + progress.head + progress.waiting;
        int kept = progress.corners + nv > REMOTE_CORNERS ? -1
            : weld(&writing->welded, verts, nv, progress.corners, first, tail, part < CHUNKS);
        if (kept < 0 || kept > REMOTE_VERTICES) {
            fprintf(stderr, "District %d exceeded the static vertex budget in part %d "
                    "(%d of %d corners, %d of %d packed vertices, %d runs)\n",
                    area, part, progress.corners + nv, REMOTE_CORNERS, kept, REMOTE_VERTICES,
                    writing->welded.runs);
#ifndef TEKKO
            abort(); // Or the next frame carries on without this piece, and leaves a hole
#endif
            return false;
        }
        if (stats.census) {
            report->weldMs += elapsedMs(then);
            report->kept += kept - first;
#if defined(DF_REPLAY_AUDIT)
            // The district upload has an independent source and output.
            // Resolve indices against the correct 16-bit base before
            // either staging space can be reused on the next piece.
            const Welded *w = &writing->welded;
            int run = 0;
            for (int k = 0; k < nv; ++k) {
                int at = progress.corners + k;
                while (run < w->runs && at >= w->run[run].end) ++run;
                if (run == w->runs || at < w->run[run].first) return false;
                int vertex = w->run[run].base + w->corner[at];
                if (vertex < first || vertex >= kept || !twins(verts+k, tail+(vertex-first))) {
                    fprintf(stderr, "District %d packed corner %d differs in part %d\n", area, at, part);
                    return false;
                }
            }
#endif
        }
        progress.corners += nv;
        progress.waiting = kept - progress.used;
        ++stats.gateCells;
    }
    stats.prepareMs += elapsedMs(begin);
    if (progress.waiting) {
        Uint64 upload = SDL_GetPerformanceCounter();
        int count = progress.waiting < BURST ? progress.waiting : BURST;
        BindBuffer(GL_ARRAY_BUFFER, writing->vbo);
        BufferSubData(GL_ARRAY_BUFFER, progress.used * sizeof(Vertex), count * sizeof(Vertex),
                      progress.batch + progress.head);
        if (GetError() != GL_NO_ERROR)
            return false;
        stats.uploadMs += elapsedMs(upload);
        stats.uploadBytes += count * sizeof(Vertex);
        if (stats.census)
            report->vertexBytes += count * sizeof(Vertex);
        progress.used += count;
        progress.waiting -= count;
        progress.head = progress.waiting ? progress.head + count : 0;
    }
    if (progress.part == ARCH_PARTS && !progress.waiting) {
        writing->area = area;
        writing->bytes = progress.used * sizeof(Vertex);
#ifndef TEKKO
        fprintf(stderr, "district %d, %d triangles, %d KiB, %d of %d corners\n", area, progress.corners / 3,
                writing->bytes / 1024, progress.used, progress.corners);
#endif
        progress.slot = NULL;
        ++stats.prepared;
        ++stats.residentMaps;
    }
    stats.gatePending = progress.slot ? ARCH_PARTS - progress.part + !!progress.waiting : 0;
    stats.streamMs += elapsedMs(begin);
    stats.lastStreamMs = stats.streamMs;
    stats.streamKiB = stats.uploadBytes / 1024;
    return true;
}

// Two west arches share their approach with a waybell, a third with
// the Tooth Gate. Start early on a line toward the arch. Beyond the
// junction prepare even if a passerby forces the traveler to turn aside.
static bool westRoad(const Game *g, int gate, float junction) {
    const Save *p = &g->p;
    if (p->x < junction || p->riding)
        return true;
    if (!g->moving)
        return false;
    float x = sites[gate].x - p->x, z = sites[gate].z - p->z;
    float dx = sinf(g->gait.heading), dz = cosf(g->gait.heading);
    return x * dx + z * dz > 0 && fabsf(x * dz - z * dx) < 3;
}

static bool approaching(const Game *g, int to) {
    if (progress.slot && progress.area == to)
        return true;
    if (g->p.area == FIELD && to == WINDMERE)
        return westRoad(g, WEST_ROAD, sites[DROVE_SIGN].x - 2);
    if (g->p.area == BELLBOUGH && to == BLACKROOT)
        return westRoad(g, BOUGH_GATE, sites[bellSite(MAP_BELLBOUGH)].x);
    if (g->p.area == BLACKROOT && to == BELLWATER)
        return westRoad(g, MOSS_ARCH, sites[bellSite(MAP_BLACKROOT)].x);
    return true;
}

bool prepareScenery(const Game *g) {
    int area = g->p.area;
    if (active->area != area) {
        if (surveyIndex(area) < 0)
            return false;
        Landscape *s = resident(area);
        if (s)
            ++stats.cacheHits;
        else {
            ++stats.gateMiss;
            do {
                if (!advance(area))
                    return false;
            } while (progress.slot);
            s = resident(area);
        }
        choose(s);
    } else if (g->page == PLAY) {
        int to = nearbyDistrict(&g->p, 24.f);
        // Fox's third petal is close to the junction. Wait for the traveler
        // to take the eastern spur before evicting Bellwater on the way home.
        if (area == BLACKROOT && to == BELLBOUGH && g->p.x < sites[LARCH_GATE].x - 20.f)
            to = -1;
        if (to >= 0) {
            Landscape *next = resident(to);
            // A return through the valley can pass the same road twice.
            // Honor that prediction even when the first trip already
            // paid for it. Both remote slots are replaceable only here.
            if (next && area == FIELD)
                oldest = 3 - (int)(next - mapsInUse);
            else if (!next && approaching(g, to) && !advance(to))
                return false;
        }
    }
    stats.gatePending = progress.slot ? ARCH_PARTS - progress.part + !!progress.waiting : 0;
    return true;
}

// Looking at a map is free. At the rope, start work only after the
// cursor has rested on a reachable outdoor destination. Ignore the
// journal arrow, rapid scrolling and unvisited districts. Let the
// existing loader keep ownership of a partly uploaded gate until the
// choice has settled. Never claim a second slot on one visit.
typedef struct {
    int stop, rests;
    bool ready;
} BellView;
static BellView rope, shelf;
static int waitingForBell(BellView *view, const Game *g, bool spare, int pending) {
    if (g->page != FAR_MAP || !g->far.ring) {
        *view = (BellView){0};
        return -1;
    }
    int n = g->far.at;
    if (view->stop != n) {
        view->stop = n;
        view->rests = 0;
    }
    if (view->ready || !bellReady(&g->p, n) || n == farStopOf(g->p.area))
        return -1;
    int area = sites[bellSite(n)].area;
    if (area == FIELD || !outside(area))
        return -1;
    int wait = spare || pending == area ? 5 : 15;
    if (view->rests < wait) {
        ++view->rests;
        return -1;
    }
    return area;
}

// Only the highlighted, readable traveler on the main cover. No profile
// data or NPC state belongs to a landscape. Continue still reloads the slot.
static int highlightedDistrict(const Game *g) {
    if (g->page != TITLE || g->shelf.mode != SHELF_SLOTS || g->card != CARD_OK ||
        (unsigned)g->row >= TRAVELERS || g->slotState[g->row] <= 0)
        return -1;
    int area = g->slotArea[g->row];
    return outside(area) && area != FIELD ? area : -1;
}

// A traveler reading the cover gets one ordinary burst per frame, after
// settling on a row. Only use a free slot. Do not evict, cancel somebody
// else's preparation or keep loading each time the cursor moves.
static bool warmShelf(const Game *g) {
    int to = highlightedDistrict(g);
    if (shelf.stop != to) {
        shelf.stop = to;
        shelf.rests = 0;
    }
    if (to < 0 || shelf.ready || resident(to) ||
        (mapsInUse[1].area >= 0 && mapsInUse[2].area >= 0) ||
        (progress.slot && progress.area != to))
        return true;
    if (shelf.rests < 5) {
        ++shelf.rests;
        return true;
    }
    if (!advance(to))
        return false;
    shelf.ready = !progress.slot;
    return true;
}

bool warmDestination(const Game *g) {
    if (g->page == TITLE) {
        rope = (BellView){0};
        return warmShelf(g);
    }
    shelf = (BellView){0};
    bool spare = !progress.slot && (mapsInUse[1].area < 0 || mapsInUse[2].area < 0);
    int to = waitingForBell(&rope, g, spare, progress.slot ? progress.area : -1);
    if (to < 0 || resident(to))
        return true;
    if (!advance(to))
        return false;
    rope.ready = !progress.slot;
    return true;
}

// An afternoon in the west yard needs neither the canal nor a second
// copy of Bellbough. Start within a run of the nearer exit. Once started,
// finish even if the traveler stops to read the log.
bool warmDoors(const Game *g) {
    if (g->page != PLAY || !(g->p.hold & OWL_BADGE))
        return true;
    float south = dist(g->p.x - sites[HOLD_OUT].x, g->p.z - sites[HOLD_OUT].z);
    float east = dist(g->p.x - sites[MARCH_DOOR].x, g->p.z - sites[MARCH_DOOR].z);
    // A first visit needs 37 bursts south, 29 east. Allow a running
    // start and a couple of steps to reach the interaction circle.
    int to = south <= east ? BELLBOUGH : MARCH;
    if (!resident(to) && (to == BELLBOUGH ? south <= 13 : east <= 11))
        return advance(to);
    if (progress.slot && (progress.area == BELLBOUGH || progress.area == MARCH))
        return advance(progress.area);
    return true;
}

// First use of a 512-square mip chain on the A23 took ~49 ms in 0.37.
// Warm only the legacy arch materials using a tiny real draw at startup.
// The continuous country shares one material across all its streamed cells.
bool primeSurfaces(GLuint soil) {
    Landscape *field = mapsInUse;
    BindBuffer(GL_ARRAY_BUFFER, field->vbo);
    VertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(Vertex), 0);
    VertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(Vertex), (void *)12);
    cameraUniforms(soil, FIELD);
    for (int i = 1; i < COUNT(surfaces); i++) {
        BindTexture(GL_TEXTURE_2D, surfaces[i]);
        landBatch(field->vbo, field->cells[GROUND + 12].start, 6);
    }
    return GetError() == GL_NO_ERROR;
}

// All remote maps have the same size and mip levels. If Continue would
// lead beyond the two neighbors, spend the second upload on that district.
static int initialPaint(const Game *g, int slot) {
    if (slot == 0)
        return INDEX_FIELD;
    if (slot == 1)
        return INDEX_WINDMERE;
    int area = highlightedDistrict(g);
    return area < 0 || area == WINDMERE ? INDEX_BELLWATER : surveyIndex(area);
}

bool firstScenery(const Game *start) {
    progress.slot = NULL;
    rope = shelf = (BellView){0};
    for (int i = 0; i < COUNT(mapsInUse); ++i) {
        Landscape *s = mapsInUse + i;
        s->area = -1;
        GenBuffers(1, &s->vbo);
        if (i) {
            s->welded.corner = malloc(REMOTE_CORNERS * sizeof(uint16_t));
            if (!s->welded.corner)
                return false;
            BindBuffer(GL_ARRAY_BUFFER, s->vbo);
            BufferData(GL_ARRAY_BUFFER, REMOTE_VERTICES * sizeof(Vertex), NULL, GL_STATIC_DRAW);
        }
    }
    active = mapsInUse;
    oldest = 1;
    GenTextures(COUNT(surfaces), surfaces);
    int textures = 0;
    _Static_assert(COUNT(surfaces) == 3, "One terrain chain per landscape slot");
    for (int i = 0; i < COUNT(surfaces); i++) {
        int key = initialPaint(start, i);
        mapsInUse[i].painted = key;
        int bytes = groundTexture(surfaces[i], mapData(key), maps[key].width, false);
        if (!bytes)
            return false;
        textures += bytes;
    }
    if (!makeScenery(FIELD) || !firstRooms(active->bytes + 2 * REMOTE_VERTICES * sizeof(Vertex)) ||
        !initCountry())
        return false;
    active->area = FIELD;
    stats.geometryKiB = active->bytes / 1024;
    stats.residentMaps = 1;
    stats.texturesKiB = textures / 1024;
    return true;
}

// Talla's customer keeps changing their mind about the roof. This one house has
// a buffer of its own, and it's only made again when something is different.
static struct {
    GLuint vbo;
    unsigned key, roost;
    Cell part[PARTS];
    bool made;
} cottage;
bool cottageGeometry(const Save *p, GLuint worldP, const Frustum *f) {
    unsigned key = (p->cottage & ((POT_STAGE - 1) | POND_DUG)) + (p->snug >> CHOICES & 63) * POT_STAGE; // The door and the flag
    const unsigned roost = roostOpen(p) ? 1 + (p->roost & ROOST_BUILT) + 8 * (p->roostRoom / ROOST_LIGHT & 3) : 0;
    if (!cottage.made || cottage.key != key || cottage.roost != roost) {
        Uint64 begin = SDL_GetPerformanceCounter();
        int start = nv;
        cottageOutside(p);
        snowCaps(start);
        int count = nv - start;
        if (!sortWalls(COTTAGE_HOUSE, start, 0, cottage.part)) {
            nv = start;
            return false;
        }
        if (!cottage.vbo)
            GenBuffers(1, &cottage.vbo);
        BindBuffer(GL_ARRAY_BUFFER, cottage.vbo);
        BufferData(GL_ARRAY_BUFFER, count * sizeof(Vertex), verts + start, GL_STATIC_DRAW);
        stats.uploadBytes += count * sizeof(Vertex);
        stats.prepareMs += elapsedMs(begin);
        nv = start;
        cottage.key = key;
        cottage.roost = roost;
        cottage.made = GetError() == GL_NO_ERROR;
    }
    bool seen[PARTS], any = false;
    for (int k = 0; k < PARTS; k++)
        any |= seen[k] = partShows(cottage.part, k, f);
    if (!cottage.made || !any)
        return cottage.made;
    cameraUniforms(worldP, FIELD);
#if !defined(__APPLE__)
    bool haze = false;
    for (int k = 0; k < PARTS; k++)
        haze |= seen[k] && !beforeHaze(&cottage.part[k].bounds);
    throughHaze(haze);
#endif
    BindBuffer(GL_ARRAY_BUFFER, cottage.vbo);
    VertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(Vertex), 0);
    VertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(Vertex), (void *)12);
    for (int k = 0; k < PARTS; k++) {
        int start = cottage.part[k].start, count = 0;
        while (k < PARTS && seen[k])
            count += cottage.part[k++].count;
        if (count)
            batch(start, count);
    }
    return true;
}

void freeScenery(void) {
    DeleteBuffers(1, &cottage.vbo);
    memset(&cottage, 0, sizeof cottage);
    DeleteTextures(COUNT(surfaces), surfaces);
    for (int i = 0; i < COUNT(mapsInUse); ++i)
        DeleteBuffers(1, &mapsInUse[i].vbo);
    for (int i = 0; i < COUNT(mapsInUse); ++i)
        free(mapsInUse[i].welded.corner);
    memset(mapsInUse, 0, sizeof mapsInUse);
    freeStills();
    freeRooms();
    freeCountry();
}

// Join adjacent visible ranges and split only at a skipped tree. The
// ground and the scenery have identical chunk order but different shaders.
#if defined(__APPLE__)
static void submitCells(const Cell *cells, const bool *visible, const Leave *skip, int skips) {
    int i = 0, j = 0;
    while (i < CHUNKS) {
        if (!visible[i]) {
            i++;
            continue;
        }
        int start = cells[i].start;
        int end = start;
        unsigned mark = dfMetalCasterMark(), maps = 0;
        do {
            maps |= dfTerrainMaps(cells[i].bounds);
            end += cells[i].count;
            i++;
        } while (i < CHUNKS && visible[i]);
        while (j < skips && skip[j].start < end) {
            if (skip[j].start >= start) {
                piece(start, skip[j].start - start);
                start = skip[j].end;
            }
            j++;
        }
        piece(start, end - start);
        dfMetalBoundCasters(mark,maps);
    }
}
#else
static void submitCells(const Cell *cells, const bool *visible, const Leave *skip, int skips) {
    int i = 0, j = 0;
    while (i < CHUNKS) {
        if (!visible[i]) {
            i++;
            continue;
        }
        int start = cells[i].start;
        int end = start;
        const bool haze = !beforeHaze(&cells[i].bounds);
        do {
            end += cells[i].count;
            i++;
        } while (i < CHUNKS && visible[i] && beforeHaze(&cells[i].bounds) != haze);
        while (j < skips && skip[j].start < end) {
            if (skip[j].start >= start) {
                piece(start, skip[j].start - start, haze);
                start = skip[j].end;
            }
            j++;
        }
        piece(start, end - start, haze);
    }
}
#endif

void staticGeometry(const Game *g, int a, GLuint soilP, GLuint worldP, const Frustum *f) {
    float s = sinf(yaw), c = cosf(yaw);
    const Cell *cells = active->cells;
    const Span *spans = active->spans;
    if (!outside(a)) {
        submitRoom(worldP, a, f);
        return;
    }
    BindBuffer(GL_ARRAY_BUFFER, active->vbo);
    VertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(Vertex), 0);
    VertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(Vertex), (void *)12);
    bool field = a == FIELD;
    bool visible[CHUNKS], groundVisible[CHUNKS], woods[CHUNKS], homes[CHUNKS];
    for (int i = 0; i < CHUNKS; i++) {
        Cell b = cells[i];
        float x = b.x - eye.x, z = b.z - eye.z, d = x * s + z * c;
        if (field) {
            bool use = nearVillage(i % 8 / 2 - 2, i / 16 - 2);
            bool near = x * x + z * z < 30 * 30; // The village is busy enough. See middle.
            visible[i] = use && near && inFrustum(f, &b.bounds);
            woods[i] = use && !near && inFrustum(f, &middle[i].bounds);
            homes[i] = use && inFrustum(f, &buildings[i].bounds);
            stats.middleCells+=woods[i];
            groundVisible[i] = use && inFrustum(f, &cells[GROUND + i].bounds);
        } else {
            // Whole crowns, the inside of the Common Tree and both banks of
            // the bridge can stay in view well behind a 16 m cell's centre.
            bool near = a == BELLBOUGH || (d >= -14 && d <= 88 && (f || fabsf(x * c - z * s) <= d * .82f * WORLD_WIDE / lensScale + 22));
            visible[i] = near && (!f || inFrustum(f, &b.bounds));
            groundVisible[i] = near && (!f || inFrustum(f, &cells[GROUND + i].bounds));
        }
        stats.cells += visible[i] || groundVisible[i] || (field && (woods[i] || homes[i]));
    }
    cameraUniforms(worldP, a);
#if !defined(__APPLE__)
    throughHaze(false);
#endif
    // Spans are in cell order. Keep every overlap even during a dive
    // through a dense canopy, with scratch space bounded by the source.
    static Leave skip[3 * CANOPY + 3 * CHUNKS];
    int skips = 0;
    for (int cell = 0, i = 0; cell < CHUNKS; cell++) {
        Meadow m = active->meadow[cell];
        int from = cells[cell].start, end = from + cells[cell].count, near = from + m.grass + m.near;
        float away = dist(cells[cell].x - eye.x, cells[cell].z - eye.z);
        bool simple = m.far && away > 40;
        if (visible[cell] && m.grass + m.near) {
            // Grass thins out with distance, a few blades at a time.
            int tufts = m.grass / 9, kept = away > 30 ? tufts * clamp(1 - (away - 30) / 62, .2f, 1) : tufts;
            if (kept < tufts || simple)
                skip[skips++] = (Leave){from + kept * 9, simple ? near : from + m.grass};
        }
        bool passed = !visible[cell] || simple || !m.far; // Skips have to be in order
        for (; i < active->spanCount && spans[i].start < end; i++) {
            if (!visible[cell] || (simple && spans[i].start < near))
                continue;
            if (!passed && spans[i].start >= near) {
                skip[skips++] = (Leave){near, near + m.far};
                passed = true;
            }
            Tree t = grove(a)->trees[spans[i].id];
            float x = t.x - eye.x, z = t.z - eye.z, d = x * s + z * c;
            int start = spans[i].start;
            if (spans[i].full > start) {
                if (dist(x, z) > (float)FAR_TREES) {
                    skip[skips++] = (Leave){spans[i].full, spans[i].end};
                    continue; // Much too far off to be in the way
                }
                skip[skips++] = (Leave){start, spans[i].full};
                start = spans[i].full;
            }
            if (!field && t.kind == TREE_APPLE_TREE) {
                bool far = dist(x, z) > 30;
                skip[skips++] = far ? (Leave){start + FAR_APPLES, start + FAR_APPLES + NEAR_APPLES} : (Leave){start, start + FAR_APPLES};
                if (far)
                    continue; // Much too far off to be in the way
                start += FAR_APPLES;
            }
            if (g->page <= CREATE)
                continue;
            if ((g->page == ROOT_RUN || (g->p.secondFire && g->y > .36f && !g->p.riding)) &&
                d > -3 && d < 14 && eye.y - 5 < countryGround(a, t.x, t.z) + 9 * t.size &&
                fabsf(x * c - z * s) < 3 + 2.5f * t.size)
                skip[skips++] = (Leave){start, spans[i].end};
            else {
                bool trimmed = trimTree(active->vbo, start, spans[i].end, t, d, fabsf(x * c - z * s));
                if (trimmed)
                    skip[skips++] = (Leave){start, spans[i].end};
#if defined(__APPLE__)
                if (field && (!trimmed || dfTreeClearance()>0))
                    dfCanopyVillage(spans[i].id,t);
#endif
            }
        }
        if (!passed)
            skip[skips++] = (Leave){near, near + m.far};
        if (visible[cell] && !field) {
            const Cell *b = active->built + cell;
            skip[skips++] = (Leave){b->start + worthSeeing(b), b->start + b->count};
        }
    }
    if (field)
        drawMonuments(monuments, monumentCount, f);
    else
        drawMonuments(active->lumps, active->lumpCount, f);
    submitCells(cells, visible, skip, skips);
    if (field) {
        submitCells(middle, woods, NULL, 0);
        submitCells(buildings, homes, NULL, 0);
        drawHomesteads(f);
    }
#if !defined(__APPLE__)
    intoTheHaze();
#endif
    cameraUniforms(soilP, a);
    if (active->painted != surveyIndex(a))
        abort();
    BindTexture(GL_TEXTURE_2D, surfaces[active - mapsInUse]);
    // Ground goes last but still wins a tie, so a trunk or a bank meets it
    // along the same line at every distance.
    DepthFunc(GL_LEQUAL);
    submitCells(cells+GROUND, groundVisible, NULL, 0);
#if !defined(__APPLE__)
    intoTheHaze();
#endif
    DepthFunc(GL_LESS);
}
