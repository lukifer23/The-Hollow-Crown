#include "gl.h"
#include <stdlib.h>

#define TILE_DECL(area, image, width, flags) extern const unsigned char tile_##image[];
LANDSCAPES(TILE_DECL)
#undef TILE_DECL
static const struct {
    const unsigned char *data;
    int width;
} maps[OUTDOORS] = {
#define TILE_DEF(area, image, width, flags) [INDEX_##area] = {tile_##image, width},
    LANDSCAPES(TILE_DEF)
#undef TILE_DEF
};

typedef struct {
    int start, count;
    float x, z;
    Bounds bounds;
} Cell;
enum { CHUNKS = 64, MONUMENTS = CHUNKS, GROUND = MONUMENTS + 1 };

// Preserve tree spans inside a cell so foliage between camera and player
// can be omitted without resubmitting a buffer or cutting a hole in terrain.
typedef struct {
    int id, start, end;
} Span;

// Keep the title village and the last two remote districts. Pairs of arches
// and the title screen can round-trip without replacing large buffers.
enum { LUMPS = 96 };
typedef struct {
    Cell cells[GROUND + CHUNKS];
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

void endLandmark(void) {
    if (nv == head)
        return;
    if (monumentCount == COUNT(monuments) || nv < head)
        abort();
    monuments[monumentCount++] = (Cell){
        .start = offset + head, .count = nv - head, .bounds = measure(verts + head, nv - head)};
    head = nv;
}

void treerange(int i, int start) {
    if (writing->spanCount >= CANOPY)
        abort();
    writing->spans[writing->spanCount++] = (Span){i, offset + start, offset + nv};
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
            }
        }
    }
    if (blooming(area) && i < GROUND) // Wherever winter comes
        snowCaps(0);
    if (i < CHUNKS)
        writing->meadow[i] = meadow;
    writing->cells[i] = (Cell){total, nv, x + 8, z + 8, measure(verts, nv)};
}

enum { STATIC_VERTICES = 600000, NEARBY = 8 };

// A flat panel repeats two of its six corners, and this GPU works through
// every one it is given. The village keeps each corner once. Ranges are still
// counted in the original corners, so cells, trees and landmarks don't change.
// Sixteen bit indices need a fresh base now and then.
static struct {
    uint16_t *corner;
    struct {
        int first, end, base;
    } run[8];
    int runs;
} village;

// Pack in place. Only look back a few corners, which keeps ranges compact.
static int weld(Vertex *v, int count) {
    free(village.corner);
    memset(&village, 0, sizeof village);
    if (!(village.corner = malloc(count * sizeof *village.corner)))
        return -1;
    int kept = 0, base = 0;
    village.run[village.runs++].first = 0;
    for (int i = 0; i < count; i++) {
        if (i % 3 == 0 && kept - base > UINT16_MAX - 3) {
            if (village.runs == COUNT(village.run))
                return -1;
            village.run[village.runs - 1].end = i;
            base = kept;
            village.run[village.runs].first = i;
            village.run[village.runs++].base = base;
        }
        int j = kept - 1, last = kept - NEARBY < base ? base : kept - NEARBY;
        while (j >= last && memcmp(v + j, v + i, sizeof *v))
            j--;
        if (j < last)
            v[j = kept++] = v[i];
        village.corner[i] = j - base;
    }
    village.run[village.runs - 1].end = count;
    return kept;
}

static void corners(int base) {
    VertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(Vertex), (void *)(base * sizeof(Vertex)));
    VertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(Vertex),
                        (void *)(base * sizeof(Vertex) + 12));
}

void landBatch(GLuint buffer, int start, int count) {
    if (buffer != mapsInUse[0].vbo) {
        batch(start, count);
        return;
    }
    for (int k = 0; k < village.runs && count > 0; k++) {
        if (start >= village.run[k].end)
            continue;
        int n = village.run[k].end - start;
        if (n > count)
            n = count;
        corners(village.run[k].base);
        DrawElements(GL_TRIANGLES, n, GL_UNSIGNED_SHORT, village.corner + start);
        stats.calls++;
        stats.tris += n / 3;
        start += n;
        count -= n;
    }
}

static void piece(int start, int count) {
    landBatch(active->vbo, start, count);
}

static void drawMonuments(const Cell *all, int many, const Frustum *f) {
    int start = 0, count = 0;
    for (int i = 0; i < many; i++) {
        const Cell *m = all + i;
        if (!f || inFrustum(f, &m->bounds)) {
            if (!count)
                start = m->start;
            count += m->count;
        } else if (count) {
            piece(start, count);
            count = 0;
        }
    }
    if (count)
        piece(start, count);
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
        part[k] = (Cell){total + from - start, nv - from, b->x, b->z, measure(verts + from, nv - from)};
    }
    free(loose);
    return true;
}
static bool partShows(const Cell *part, int k, const Frustum *f) {
    if (!part[k].count || (k && k % 2 == 0 && dist(part->x - eye.x, part->z - eye.z) > SMALL_THINGS))
        return false;
    return inFrustum(f, &part[k].bounds);
}
static void drawHomesteads(const Frustum *f) {
    int start = 0, count = 0;
    for (int i = 0; i < nhouses; i++)
        for (int k = 0; k < PARTS; k++) {
            const Cell *m = &homestead[i][k];
            if (partShows(homestead[i], k, f)) {
                if (count && m->start != start + count) {
                    piece(start, count);
                    count = 0;
                }
                if (!count)
                    start = m->start;
                count += m->count;
            }
        }
    if (count)
        piece(start, count);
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
            (homes?buildings:middle)[k]=(Cell){total,nv,x+8,z+8,measure(verts,nv)};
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
    int kept = weld(all, total);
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
    BURST = 8192, // 128 KiB at 16 bytes per vertex
    PIECES = 6
};
static struct {
    Landscape *slot;
    int area, part, used, waiting, paintedBytes;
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

// All generation and GLES work runs on the presentation thread. A cold
// Continue can finish synchronously, but normal play advances one burst.
static bool advance(int area) {
    Uint64 begin = SDL_GetPerformanceCounter();
    if (!progress.slot || progress.area != area) {
        if (progress.slot)
            ++stats.gateCancelled;
        int k = active == mapsInUse + oldest ? 3 - oldest : oldest;
        Landscape *s = mapsInUse + k;
        if (s->area >= 0) {
            ++stats.evicted;
            --stats.residentMaps;
        }
        s->spanCount = 0;
        s->area = -1;
        progress.slot = s;
        progress.area = area;
        progress.part = progress.waiting = progress.used = progress.paintedBytes = 0;
    }
    writing = progress.slot;
    int target = surveyIndex(area);
    // Use the same per-frame allowance for paint and vertices. A nearby
    // arch may borrow a cold slot, never the one under the player's feet.
    if (writing->painted != target) {
        writing->painted = -1;
        int sent = paintRows(surfaces[writing - mapsInUse], maps[target].data, DISTRICT_WIDTH,
                             progress.paintedBytes, BURST * sizeof(Vertex));
        if (sent <= 0)
            return false;
        progress.paintedBytes += sent;
        if (progress.paintedBytes == DISTRICT_BYTES)
            writing->painted = target;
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
        buildPart(area, part, progress.used + progress.waiting);
        if (progress.used + progress.waiting + nv > REMOTE_VERTICES) {
            fprintf(stderr, "District %d exceeded the static vertex budget\n", area);
#ifndef TEKKO
            abort(); // Or the next frame carries on without this piece, and leaves a hole
#endif
            return false;
        }
        memcpy(progress.batch + progress.waiting, verts, nv * sizeof(Vertex));
        progress.waiting += nv;
        ++stats.gateCells;
    }
    stats.prepareMs += elapsedMs(begin);
    if (progress.waiting) {
        Uint64 upload = SDL_GetPerformanceCounter();
        int count = progress.waiting < BURST ? progress.waiting : BURST;
        BindBuffer(GL_ARRAY_BUFFER, writing->vbo);
        BufferSubData(GL_ARRAY_BUFFER, progress.used * sizeof(Vertex), count * sizeof(Vertex),
                      progress.batch);
        if (GetError() != GL_NO_ERROR)
            return false;
        stats.uploadMs += elapsedMs(upload);
        stats.uploadBytes += count * sizeof(Vertex);
        progress.used += count;
        progress.waiting -= count;
        memmove(progress.batch, progress.batch + count, progress.waiting * sizeof(Vertex));
    }
    if (progress.part == ARCH_PARTS && !progress.waiting) {
        writing->area = area;
        writing->bytes = progress.used * sizeof(Vertex);
#ifndef TEKKO
        fprintf(stderr, "district %d, %d triangles, %d KiB\n", area, progress.used / 3,
                writing->bytes / 1024);
#endif
        progress.slot = NULL;
        ++stats.prepared;
        ++stats.residentMaps;
    }
    stats.streamMs += elapsedMs(begin);
    stats.lastStreamMs = stats.streamMs;
    stats.streamKiB = stats.uploadBytes / 1024;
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
        if (to >= 0 && !resident(to) && !advance(to))
            return false;
    }
    stats.gatePending = progress.slot ? ARCH_PARTS - progress.part + !!progress.waiting : 0;
    return true;
}

// The doors at either end of Owlhold open on two different landscapes. Bring in
// whichever is missing while the traveler is indoors, one slice a frame, so that
// neither door ever has to stop and wait.
bool warmDoors(const Game *g) {
    int to = !resident(BELLBOUGH) ? BELLBOUGH : MARCH;
    if (g->page != PLAY || !(g->p.hold & OWL_BADGE) || resident(to))
        return true;
    return advance(to);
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

bool firstScenery(void) {
    progress.slot = NULL;
    for (int i = 0; i < COUNT(mapsInUse); ++i) {
        Landscape *s = mapsInUse + i;
        s->area = -1;
        GenBuffers(1, &s->vbo);
        if (i) {
            BindBuffer(GL_ARRAY_BUFFER, s->vbo);
            BufferData(GL_ARRAY_BUFFER, REMOTE_VERTICES * sizeof(Vertex), NULL, GL_STATIC_DRAW);
        }
    }
    active = mapsInUse;
    oldest = 1;
    GenTextures(COUNT(surfaces), surfaces);
    int textures = 0;
    // The two direct neighbors get first use. More surveys cost no
    // additional resident texture storage and keep full-size mipmaps.
    const int initial[] = {INDEX_FIELD, INDEX_WINDMERE, INDEX_BELLWATER};
    _Static_assert(COUNT(initial) == COUNT(surfaces), "One terrain chain per landscape slot");
    for (int i = 0; i < COUNT(surfaces); i++) {
        int key = initial[i];
        mapsInUse[i].painted = key;
        int bytes = groundTexture(surfaces[i], maps[key].data, maps[key].width, false);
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
    unsigned key;
    Cell part[PARTS];
    bool made;
} cottage;
bool cottageGeometry(const Save *p, GLuint worldP, const Frustum *f) {
    unsigned key = (p->cottage & (POT_STAGE - 1)) + (p->snug >> CHOICES & 63) * POT_STAGE; // The door and the flag
    if (!cottage.made || cottage.key != key) {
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
        cottage.made = GetError() == GL_NO_ERROR;
    }
    bool seen[PARTS], any = false;
    for (int k = 0; k < PARTS; k++)
        any |= seen[k] = partShows(cottage.part, k, f);
    if (!cottage.made || !any)
        return cottage.made;
    cameraUniforms(worldP, FIELD);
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
    free(village.corner);
    memset(&village, 0, sizeof village);
    memset(mapsInUse, 0, sizeof mapsInUse);
    freeStills();
    freeRooms();
    freeCountry();
}

// Join adjacent visible ranges and split only at a skipped tree. The
// ground and the scenery have identical chunk order but different shaders.
static void submitCells(const Cell *cells, const bool *visible, const Span *skip, int skips) {
    int i = 0, j = 0;
    while (i < CHUNKS) {
        if (!visible[i]) {
            i++;
            continue;
        }
        int start = cells[i].start;
        int end = start;
        do {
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
    }
}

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
            bool near = a == BELLBOUGH || (d >= -14 && d <= 88 && (f || fabsf(x * c - z * s) <= d * .82f / lensScale + 22));
            visible[i] = near && (!f || inFrustum(f, &b.bounds));
            groundVisible[i] = near && (!f || inFrustum(f, &cells[GROUND + i].bounds));
        }
        stats.cells += visible[i] || groundVisible[i] || (field && (woods[i] || homes[i]));
    }
    cameraUniforms(worldP, a);
    // Spans are in cell order. Keep every overlap even during a dive
    // through a dense canopy, with scratch space bounded by the source.
    static Span skip[2 * (CANOPY + CHUNKS)];
    int skips = 0;
    for (int cell = 0, i = 0; cell < CHUNKS; cell++) {
        Meadow m = active->meadow[cell];
        int from = cells[cell].start, end = from + cells[cell].count, near = from + m.grass + m.near;
        float away = dist(cells[cell].x - eye.x, cells[cell].z - eye.z);
        bool simple = m.far && away > 48;
        if (visible[cell] && m.grass + m.near) {
            // Grass thins out with distance, a few blades at a time.
            int tufts = m.grass / 9, kept = away > 30 ? tufts * clamp(1 - (away - 30) / 62, .2f, 1) : tufts;
            if (kept < tufts || simple)
                skip[skips++] = (Span){-1, from + kept * 9, simple ? near : from + m.grass};
        }
        bool passed = !visible[cell] || simple || !m.far; // Skips have to be in order
        for (; i < active->spanCount && spans[i].start < end; i++) {
            if (!visible[cell] || (simple && spans[i].start < near))
                continue;
            if (!passed && spans[i].start >= near) {
                skip[skips++] = (Span){-1, near, near + m.far};
                passed = true;
            }
            Tree t = grove(a)->trees[spans[i].id];
            float x = t.x - eye.x, z = t.z - eye.z, d = x * s + z * c;
            int start = spans[i].start;
            if (!field && t.kind == TREE_APPLE_TREE) {
                bool far = dist(x, z) > 30;
                skip[skips++] = far ? (Span){-1, start + FAR_APPLES, start + FAR_APPLES + NEAR_APPLES} : (Span){-1, start, start + FAR_APPLES};
                if (far)
                    continue; // Much too far off to be in the way
                start += FAR_APPLES;
            }
            if (g->page <= CREATE)
                continue;
            if ((g->page == ROOT_RUN || (g->p.secondFire && g->y > .36f && !g->p.riding)) &&
                d > -3 && d < 14 && eye.y - 5 < countryGround(a, t.x, t.z) + 9 * t.size &&
                fabsf(x * c - z * s) < 3 + 2.5f * t.size)
                skip[skips++] = (Span){-1, start, spans[i].end};
            else if (trimTree(active->vbo, start, spans[i].end, t, d, fabsf(x * c - z * s)))
                skip[skips++] = (Span){-1, start, spans[i].end};
        }
        if (!passed)
            skip[skips++] = (Span){-1, near, near + m.far};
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
    cameraUniforms(soilP, a);
    if (active->painted != surveyIndex(a))
        abort();
    BindTexture(GL_TEXTURE_2D, surfaces[active - mapsInUse]);
    // Ground goes last but still wins a tie, so a trunk or a bank meets it
    // along the same line at every distance.
    DepthFunc(GL_LEQUAL);
    submitCells(cells+GROUND, groundVisible, NULL, 0);
    DepthFunc(GL_LESS);
}
