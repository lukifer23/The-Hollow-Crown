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
typedef struct {
    Cell cells[GROUND + CHUNKS];
    Span spans[CANOPY];
    int area, spanCount, bytes;
    GLuint vbo;
} Landscape;
static Landscape mapsInUse[3], *active, *writing;
static GLuint surfaces[OUTDOORS];
static int offset, oldest, indoorBytes;
static GLuint inside, roomOrder;
typedef struct {
    int base, first, count;
} Interior;
static Interior interior[AREAS];
static Cell middle[CHUNKS], buildings[CHUNKS];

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

static void drawMonuments(const Frustum *f) {
    int start = 0, count = 0;
    for (int i = 0; i < monumentCount; i++) {
        const Cell *m = monuments + i;
        if (inFrustum(f, &m->bounds)) {
            if (!count)
                start = m->start;
            count += m->count;
        } else if (count) {
            batch(start, count);
            count = 0;
        }
    }
    if (count)
        batch(start, count);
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
    }
    writing->cells[i] = (Cell){total, nv, x + 8, z + 8, measure(verts, nv)};
}

// Keep one array buffer and one index buffer for all interiors. Each
// room addresses vertices from its own base, so no 32-bit GL indices or
// base-vertex extension are needed. Raw corners are independently bounded.
enum { STATIC_VERTICES = 600000 };
static bool makeRooms(void) {
    Uint64 begin = SDL_GetPerformanceCounter();
    Vertex *all = malloc(STATIC_VERTICES * sizeof *all);
    uint16_t *order = malloc(STATIC_VERTICES * sizeof *order);
    if (!all || !order) {
        free(all);
        free(order);
        return false;
    }
    int n = 0, indices = 0, raw = 0;
    for (int a = 1; a < AREAS; a++) {
        if (outside(a))
            continue;
        nv = 0;
        room(a);
        if (nv > STATIC_VERTICES - raw) {
            free(all);
            free(order);
            fprintf(stderr, "Interior budget exceeded\n");
            return false;
        }
        raw += nv;
        int unique = packRoom(verts, nv, all + n, order + indices);
        interior[a] = (Interior){n, -1, nv};
        if (unique && (size_t)unique * sizeof *all + nv * sizeof *order < nv * sizeof *all) {
            interior[a].first = indices;
            n += unique;
            indices += nv;
        } else {
            memcpy(all + n, verts, nv * sizeof *all);
            n += nv;
        }
    }
    stats.prepareMs += elapsedMs(begin);
    begin = SDL_GetPerformanceCounter();
    BindBuffer(GL_ARRAY_BUFFER, inside);
    BufferData(GL_ARRAY_BUFFER, n * sizeof *all, all, GL_STATIC_DRAW);
    if (indices) {
        BindBuffer(GL_ELEMENT_ARRAY_BUFFER, roomOrder);
        BufferData(GL_ELEMENT_ARRAY_BUFFER, indices * sizeof *order, order, GL_STATIC_DRAW);
        // The horizon still supplies CPU indices on later outdoor frames.
        BindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    }
    stats.uploadMs += elapsedMs(begin);
    indoorBytes = n * sizeof *all + indices * sizeof *order;
    stats.uploadBytes += indoorBytes;
    fprintf(stderr, "Interiors %d triangles, %d vertices + %d indices, %d KiB\n", raw / 3, n,
            indices, indoorBytes / 1024);
    free(all);
    free(order);
    return GetError() == GL_NO_ERROR;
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
            buildPart(area, i, total);
        else {
            int k=(i-normal)%CHUNKS, x=k%8*16-64, z=k/8*16-40;
            bool homes=i>=normal+CHUNKS;
            nv=0;
            if(homes) villageCell(x,z);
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
    int bytes = total * sizeof(Vertex);
    stats.prepareMs += elapsedMs(begin);
    begin = SDL_GetPerformanceCounter();
    BufferData(GL_ARRAY_BUFFER, bytes, all, GL_STATIC_DRAW);
    stats.uploadMs += elapsedMs(begin);
    free(all);
    stats.uploadBytes += bytes;
    active->bytes = bytes;
    fprintf(stderr, "landscape %d, %d triangles, %d KiB\n", area, total / 3, bytes / 1024);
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

// Brindlewick stays pinned. An approach owns at most one incomplete
// buffer. Never let staticGeometry see a partial buffer, even after a
// load from a save beside a gate. The largest current district is 3173 KiB.
enum {
    ARCH_PARTS = CHUNKS * 2 + 1,
    REMOTE_VERTICES = 224 * 1024,
    BURST = 8192, // 128 KiB at 16 bytes per vertex
    PIECES = 6
};
static struct {
    Landscape *slot;
    int area, part, used, waiting;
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
        progress.part = progress.waiting = progress.used = 0;
    }
    writing = progress.slot;
    for (int i = 0; i < PIECES && progress.part < ARCH_PARTS && progress.waiting < BURST; ++i) {
        int n = progress.part++;
        int part = n < CHUNKS ? n : n == CHUNKS ? MONUMENTS : GROUND + n - CHUNKS - 1;
        buildPart(area, part, progress.used + progress.waiting);
        if (progress.used + progress.waiting + nv > REMOTE_VERTICES) {
            fprintf(stderr, "District %d exceeded the static vertex budget\n", area);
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
        if (to >= 0 && !resident(to) && !advance(to))
            return false;
    }
    stats.gatePending = progress.slot ? ARCH_PARTS - progress.part + !!progress.waiting : 0;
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
    for (int i = 0; i < OUTDOORS; i++)
        if (i != INDEX_FIELD) {
            BindTexture(GL_TEXTURE_2D, surfaces[i]);
            DrawArrays(GL_TRIANGLES, field->cells[GROUND + 12].start, 6);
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
    GenBuffers(1, &inside);
    GenBuffers(1, &roomOrder);
    GenTextures(OUTDOORS, surfaces);
    int textures = 0;
    for (int i = 0; i < OUTDOORS; i++) {
        int bytes = groundTexture(surfaces[i], maps[i].data, maps[i].width, false);
        if (!bytes)
            return false;
        textures += bytes;
    }
    if (!makeRooms() || !makeScenery(FIELD) || !initCountry())
        return false;
    active->area = FIELD;
    stats.geometryKiB = active->bytes / 1024;
    stats.residentMaps = 1;
    stats.residentKiB = (indoorBytes + active->bytes + 2 * REMOTE_VERTICES * sizeof(Vertex)) / 1024;
    stats.texturesKiB = textures / 1024;
    return true;
}

void freeScenery(void) {
    DeleteTextures(OUTDOORS, surfaces);
    for (int i = 0; i < COUNT(mapsInUse); ++i)
        DeleteBuffers(1, &mapsInUse[i].vbo);
    memset(mapsInUse, 0, sizeof mapsInUse);
    DeleteBuffers(1, &inside);
    DeleteBuffers(1, &roomOrder);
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
                batch(start, skip[j].start - start);
                start = skip[j].end;
            }
            j++;
        }
        batch(start, end - start);
    }
}

void staticGeometry(const Game *g, int a, GLuint soilP, GLuint worldP, const Frustum *f) {
    float s = sinf(yaw), c = cosf(yaw);
    const Cell *cells = active->cells;
    const Span *spans = active->spans;
    BindBuffer(GL_ARRAY_BUFFER, outside(a) ? active->vbo : inside);
    uintptr_t base = outside(a) ? 0 : interior[a].base * sizeof(Vertex);
    VertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(Vertex), (void *)base);
    VertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(Vertex), (void *)(base + 12));
    bool visible[CHUNKS], groundVisible[CHUNKS], woods[CHUNKS], homes[CHUNKS];
    if (outside(a)) {
        for (int i = 0; i < CHUNKS; i++) {
            Cell b = cells[i];
            float x = b.x - eye.x, z = b.z - eye.z, d = x * s + z * c;
            if (f) {
                bool use = nearVillage(i % 8 / 2 - 2, i / 16 - 2);
                bool near=x*x+z*z < 37*37;
                visible[i] = use && near && inFrustum(f, &b.bounds);
                woods[i] = use && !near && inFrustum(f, &middle[i].bounds);
                homes[i] = use && inFrustum(f, &buildings[i].bounds);
                stats.middleCells+=woods[i];
                groundVisible[i] = use && inFrustum(f, &cells[GROUND + i].bounds);
            } else {
                visible[i] = groundVisible[i] =
                    d >= -14 && d <= 88 && fabsf(x * c - z * s) <= d * .82f / lensScale + 22;
            }
            stats.cells += visible[i] || groundVisible[i] || (f && (woods[i] || homes[i]));
        }
        cameraUniforms(soilP, a);
        BindTexture(GL_TEXTURE_2D, surfaces[surveyIndex(a)]);
        submitCells(cells+GROUND, groundVisible, NULL, 0);
    }
    cameraUniforms(worldP, a);
    // Spans are in cell order. Keep every overlap even during a dive
    // through a dense canopy, with scratch space bounded by the source.
    static Span skip[CANOPY];
    int skips = 0;
    if (outside(a) && g->page > CREATE)
        for (int i = 0, cell = 0; i < active->spanCount; i++) {
            while (cell + 1 < CHUNKS && cells[cell + 1].start <= spans[i].start)
                ++cell;
            if (!visible[cell])
                continue;
            Tree t = grove(a)->trees[spans[i].id];
            float x = t.x - eye.x, z = t.z - eye.z, d = x * s + z * c;
            if ((g->page == ROOT_RUN || (g->p.secondFire && g->y > .36f && !g->p.riding)) &&
                d > -3 && d < 14 && eye.y - 5 < countryGround(a, t.x, t.z) + 9 * t.size &&
                fabsf(x * c - z * s) < 3 + 2.5f * t.size)
                skip[skips++] = spans[i];
            else if (trimTree(active->vbo, spans[i].start, spans[i].end, t, d,
                              fabsf(x * c - z * s)))
                skip[skips++] = spans[i];
        }
    if (outside(a)) {
        if (f)
            drawMonuments(f);
        else
            batch(cells[MONUMENTS].start, cells[MONUMENTS].count);
        submitCells(cells, visible, skip, skips);
        if(f) {
            submitCells(middle, woods, NULL, 0);
            submitCells(buildings, homes, NULL, 0);
        }
    } else {
        Interior b = interior[a];
        if (b.first >= 0) {
            BindBuffer(GL_ELEMENT_ARRAY_BUFFER, roomOrder);
            DrawElements(GL_TRIANGLES, b.count, GL_UNSIGNED_SHORT,
                         (void *)(b.first * sizeof(uint16_t)));
            BindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
            stats.calls++;
            stats.tris += b.count / 3;
        } else
            batch(0, b.count);
        stats.cells++;
    }
}
