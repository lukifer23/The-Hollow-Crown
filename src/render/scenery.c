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
enum { CHUNKS = 64, INDOORS = CHUNKS, MONUMENTS = INDOORS + AREAS - 1, GROUND = MONUMENTS + 1 };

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
    int area, spanCount, bytes, textureBytes;
    GLuint vbo, tile;
} Landscape;
static Landscape mapsInUse[3], *active;
static int offset, oldest, indoorBytes;
static GLuint inside;
static Cell interior[AREAS];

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
    if (active->spanCount >= CANOPY)
        abort();
    active->spans[active->spanCount++] = (Span){i, offset + start, offset + nv};
}

// Cell ranges describe one outdoor landscape and a separate indoor buffer.
// The CPU staging array lives only for this transfer, never on steady frames.
static bool makeScenery(int area) {
    Uint64 begin = SDL_GetPerformanceCounter();
    Cell *cells = active->cells;
    BindBuffer(GL_ARRAY_BUFFER, area < 0 ? inside : active->vbo);
    int total = 0;
    Vertex *all = malloc(600000 * sizeof(Vertex));
    if (!all)
        return false;
    for (int i = 0; i < COUNT(active->cells); i++) {
        if ((i >= INDOORS && i < MONUMENTS) != (area < 0))
            continue;
        if (area < 0 && outside(i - INDOORS + 1))
            continue;
        int row = i < GROUND ? i : i - GROUND;
        int x = row % 8 * 16 - 64, z = row / 8 * 16 - 40;
        nv = 0;
        offset = total;
        if (i < CHUNKS)
            terrain(area, x, z);
        else if (i >= GROUND)
            soil(area, x, z);
        else if (i == MONUMENTS) {
            if (area == FIELD)
                monumentCount = head = 0;
            buildLandmarks(area);
            if (area == FIELD)
                endLandmark();
        } else
            room(i - INDOORS + 1);
        if (nv + total > 600000) {
            fprintf(stderr, "Static budget exceeded\n");
            free(all);
            return false;
        }
        Cell c = {total, nv, x + 8, z + 8, measure(verts, nv)};
        if (area < 0)
            interior[i - INDOORS + 1] = c;
        else
            cells[i] = c;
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
    if (area < 0)
        indoorBytes = bytes;
    else
        active->bytes = bytes;
    fprintf(stderr, "landscape %d, %d triangles, %d KiB\n", area, total / 3, bytes / 1024);
    return GetError() == GL_NO_ERROR;
}

int groundTexture(GLuint tex, const unsigned char *data, int width) {
    Uint64 start = SDL_GetPerformanceCounter();
    int bytes = 0;
    BindTexture(GL_TEXTURE_2D, tex);
    // The one-texel tail is only two bytes. Mip chains are tightly packed.
    PixelStorei(GL_UNPACK_ALIGNMENT, 2);
    for (int w = width, level = 0; w > 0; w /= 2, ++level) {
        TexImage2D(GL_TEXTURE_2D, level, GL_RGB, w, w, 0, GL_RGB, GL_UNSIGNED_SHORT_5_6_5,
                   data + bytes);
        bytes += w * w * 2;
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

bool prepareScenery(int area) {
    if (active->area == area)
        return true;
    const int map = surveyIndex(area);
    if (map < 0)
        return false;
    for (int i = 0; i < COUNT(mapsInUse); ++i) {
        if (mapsInUse[i].area == area) {
            active = mapsInUse + i;
            if (i)
                oldest = 3 - i;
            ++stats.cacheHits;
            stats.geometryKiB = active->bytes / 1024;
            return true;
        }
    }
    Uint64 start = SDL_GetPerformanceCounter();
    int index = area == FIELD ? 0 : oldest;
    if (index)
        oldest = 3 - index;
    active = mapsInUse + index;
    if (active->area >= 0)
        ++stats.evicted;
    else {
        GenBuffers(1, &active->vbo);
        GenTextures(1, &active->tile);
    }
    active->spanCount = 0;
    active->textureBytes = groundTexture(active->tile, maps[map].data, maps[map].width);
    if (!active->textureBytes || !makeScenery(area))
        return false;
    active->area = area;
    stats.geometryKiB = active->bytes / 1024;
    ++stats.prepared;
    stats.streamKiB = stats.uploadBytes / 1024;
    stats.lastStreamMs = stats.streamMs = elapsedMs(start);
    int geometry = indoorBytes, textures = 0;
    stats.residentMaps = 0;
    for (int i = 0; i < COUNT(mapsInUse); ++i) {
        geometry += mapsInUse[i].bytes;
        textures += mapsInUse[i].textureBytes;
        stats.residentMaps += mapsInUse[i].area >= 0;
    }
    stats.residentKiB = geometry / 1024;
    stats.texturesKiB = textures / 1024;
    return true;
}

bool firstScenery(void) {
    for (int i = 0; i < COUNT(mapsInUse); ++i)
        mapsInUse[i].area = -1;
    active = mapsInUse;
    oldest = 1;
    GenBuffers(1, &inside);
    return makeScenery(-1) && prepareScenery(FIELD) && initCountry();
}

void freeScenery(void) {
    for (int i = 0; i < COUNT(mapsInUse); ++i) {
        DeleteTextures(1, &mapsInUse[i].tile);
        DeleteBuffers(1, &mapsInUse[i].vbo);
    }
    memset(mapsInUse, 0, sizeof mapsInUse);
    DeleteBuffers(1, &inside);
    freeCountry();
}

// Join adjacent visible ranges and split only at a skipped tree. The
// ground and the scenery have identical chunk order but different shaders.
static void submitCells(int base, const bool *visible, const Span *skip, int skips) {
    const Cell *cells = active->cells;
    int i = 0, j = 0;
    while (i < CHUNKS) {
        if (!visible[i]) {
            i++;
            continue;
        }
        int start = cells[base + i].start;
        int end = start;
        do {
            end += cells[base + i].count;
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
    VertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(Vertex), 0);
    VertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(Vertex), (void *)12);
    bool visible[CHUNKS], groundVisible[CHUNKS];
    if (outside(a)) {
        for (int i = 0; i < CHUNKS; i++) {
            Cell b = cells[i];
            float x = b.x - eye.x, z = b.z - eye.z, d = x * s + z * c;
            if (f) {
                bool use = nearVillage(i % 8 / 2 - 2, i / 16 - 2);
                visible[i] = use && inFrustum(f, &b.bounds);
                groundVisible[i] = use && inFrustum(f, &cells[GROUND + i].bounds);
            } else {
                visible[i] = groundVisible[i] =
                    d >= -14 && d <= 88 && fabsf(x * c - z * s) <= d * .82f / lensScale + 22;
            }
            stats.cells += visible[i] || groundVisible[i];
        }
        cameraUniforms(soilP, a);
        BindTexture(GL_TEXTURE_2D, active->tile);
        submitCells(GROUND, groundVisible, NULL, 0);
    }
    cameraUniforms(worldP, a);
    Span skip[16];
    int skips = 0;
    if (outside(a) && g->page > CREATE)
        for (int i = 0; i < active->spanCount && skips < COUNT(skip); i++) {
            Tree t = grove(a)->trees[spans[i].id];
            float x = t.x - eye.x, z = t.z - eye.z, d = x * s + z * c;
            if ((g->page == ROOT_RUN || (g->p.secondFire && g->y > .36f && !g->p.riding)) &&
                d > -3 && d < 14 && eye.y - 5 < countryGround(a, t.x, t.z) + 9 * t.size &&
                fabsf(x * c - z * s) < 3 + 2.5f * t.size)
                skip[skips++] = spans[i];
            else if (t.kind != 4 && d > -2.6f && d < 4.6f + 1.86f * t.size &&
                     fabsf(x * c - z * s) < .42f + 2.28f * t.size)
                skip[skips++] = spans[i];
        }
    if (outside(a)) {
        if (f)
            drawMonuments(f);
        else
            batch(cells[MONUMENTS].start, cells[MONUMENTS].count);
        submitCells(0, visible, skip, skips);
    } else {
        Cell b = interior[a];
        batch(b.start, b.count);
        stats.cells++;
    }
}
