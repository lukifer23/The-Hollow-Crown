#include "gl.h"
#include "fieldmesh.h"
#include "horizon.h"

// Two scale bands share the same immutable collision pages and the same
// material coordinates. The outer band survives every cache miss. Its vertex
// buffers stay resident, with edge indices following the moving inner band.
enum { SLOTS = 36, ROW_SLOTS = 24, REACH = 86, SIDE = 2 * COUNTRY_SIDE };
extern const unsigned char tile_fields[], tile_bellcut[], tile_reach[], grain[];
typedef struct {
    GLuint buffer;
    int i, j, count;
    unsigned stamp;
    FieldMesh mesh;
    bool visible[2];
} Patch;
typedef struct {
    Bounds bounds;
    GroundPlan ground;
    int start, end;
    bool visible, land;
} Distant;
typedef struct {
    GLuint buffer;
    Bounds bounds;
    int bytes;
    bool visible;
} Row;
typedef struct {
    GLuint paint, ground;
    Bounds bounds;
    Row *rows;
    bool visible, close;
} Panorama;

static Patch cache[SLOTS];
static Distant hills[PAGE_COUNT];
static bool fine[PAGE_COUNT];
static Row ranks[COUNTRY_ROWS], *owners[ROW_SLOTS];
static Panorama vista[SHEETS];
static GLuint brush;
static uint16_t elements[SIDE * SIDE * MAX_INDICES];
static int farBytes, nearBytes;
static unsigned serial;
static bool aloft;
static float centerX(int i) {
    return FIELD_CELL * (i + .5f);
}
static float centerZ(int j) {
    return HEART_Z + FIELD_CELL * (j + .5f);
}

static void expand(Bounds *a, Bounds b) {
    if (b.lo.x > b.hi.x)
        return;
    a->lo.x = fminf(a->lo.x, b.lo.x);
    a->lo.y = fminf(a->lo.y, b.lo.y);
    a->lo.z = fminf(a->lo.z, b.lo.z);
    a->hi.x = fmaxf(a->hi.x, b.hi.x);
    a->hi.y = fmaxf(a->hi.y, b.hi.y);
    a->hi.z = fmaxf(a->hi.z, b.hi.z);
}

static bool upload(GLuint *buffer, int count) {
    GenBuffers(1, buffer);
    BindBuffer(GL_ARRAY_BUFFER, *buffer);
    BufferData(GL_ARRAY_BUFFER, count * sizeof(Vertex), verts, GL_STATIC_DRAW);
    farBytes += count * sizeof(Vertex);
    nv = 0;
    return GetError() == GL_NO_ERROR;
}

static bool prepareSheet(int sheet, Row *rows) {
    const Sheet *map = landscape + sheet;
    Panorama *view = vista + sheet;
    view->rows = rows;
    horizonVertices(map, verts);
    view->bounds = measure(verts, map->vertices);
    for (int row = 0; row < map->side; row++) {
        Distant *pages = hills + pageIndex(map->left, row + map->bottom);
        Row *r = rows + row;
        for (int col = 0; col < map->side; col++) {
            planGround(map, &pages[col].ground, verts, col, row);
            if (!col)
                r->bounds = pages[col].ground.bounds;
            else
                expand(&r->bounds, pages[col].ground.bounds);
        }
    }
    return upload(&view->ground, map->vertices);
}

// Distance silhouettes use a second, fixed-size ring. Every row in the
// window has a unique slot. The exact ground is always available, even on
// the first frame of a distant save. Loading props cannot change collision.
static Row *rowAt(int j) {
    int sheet = surveyRow(j);
    return vista[sheet].rows + (j - landscape[sheet].bottom);
}
static bool populateRow(int j) {
    Uint64 begin = SDL_GetPerformanceCounter();
    int sheet = surveyRow(j);
    Row *r = rowAt(j);
    const Sheet *map = landscape + sheet;
    Distant *pages = hills + pageIndex(map->left, j);
    nv = 0;
    for (int col = 0; col < map->side; col++) {
        Distant *p = pages + col;
        p->start = nv;
        silhouette(col + map->left, j);
        p->end = nv;
        p->bounds = measure(verts + p->start, p->end - p->start);
        expand(&r->bounds, p->bounds);
    }
    expand(&vista[sheet].bounds, r->bounds);
    int slot = (j - FIRST_ROW) % ROW_SLOTS;
    Row *old = owners[slot];
    if (old) {
        r->buffer = old->buffer;
        old->buffer = 0;
        farBytes -= old->bytes;
        ++stats.rowDrops;
    } else {
        GenBuffers(1, &r->buffer);
        ++stats.cachedRows;
    }
    owners[slot] = r;
    r->bytes = nv * sizeof(Vertex);
    stats.rowCpuMs += elapsedMs(begin);
    begin = SDL_GetPerformanceCounter();
    BindBuffer(GL_ARRAY_BUFFER, r->buffer);
    BufferData(GL_ARRAY_BUFFER, r->bytes, verts, GL_STATIC_DRAW);
    stats.rowUploadMs += elapsedMs(begin);
    stats.rowBytes += r->bytes;
    ++stats.rowLoads;
    farBytes += r->bytes;
    stats.terrainKiB = (nearBytes + farBytes) / 1024;
    nv = 0;
    return GetError() == GL_NO_ERROR;
}
static bool prepareRows(float z, bool loading, float patchCost) {
    int center = blockZ(z);
    int next = center;
    float closest = 1e9f;
    // Fill the ring up front at startup. Continue and Save & Exit can
    // switch between far-apart views on consecutive frames. Re-rank
    // from scratch after every switch and share one upload with detail.
    for (int j = center - ROW_SLOTS / 2; j < center + ROW_SLOTS / 2; ++j) {
        if (j < FIRST_ROW || j >= COUNTRY_SIDE || rowAt(j)->buffer)
            continue;
        float d = fabsf(centerZ(j) - z);
        if (loading) {
            if (!populateRow(j))
                return false;
        } else {
            ++stats.waitingRows;
            if (d < closest) {
                closest = d;
                next = j;
            }
        }
    }
    if (!stats.waitingRows || loading || closest * closest >= patchCost)
        return true;
    --stats.waitingRows;
    return populateRow(next);
}

bool initCountry(void) {
    buildRidges();
    nearBytes = farBytes = 0;
    int bytes = 0;
    Row *rows = ranks;
    const unsigned char *paint[SHEETS] = {tile_fields, tile_bellcut, tile_reach};
    for (int sheet = 0; sheet < SHEETS; sheet++) {
        int side = landscape[sheet].side;
        GenTextures(1, &vista[sheet].paint);
        int made = groundTexture(vista[sheet].paint, paint[sheet], side * FIELD_CELL * 2);
        if (!made || !prepareSheet(sheet, rows))
            return false;
        rows += side;
        bytes += made;
    }
    if (!prepareRows(0, true, 0))
        return false;
    GenTextures(1, &brush);
    int b = groundTexture(brush, grain, 128);
    if (!b)
        return false;
    stats.paintKiB = (bytes + b) / 1024;
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    stats.terrainKiB = farBytes / 1024;
    fprintf(stderr, "Hearthvale horizon %d KiB, terrain paint %d KiB\n", stats.terrainKiB,
            stats.paintKiB);
    return true;
}
void freeCountry(void) {
    for (int k = 0; k < SLOTS; k++)
        DeleteBuffers(1, &cache[k].buffer);
    for (int k = 0; k < COUNT(ranks); k++)
        DeleteBuffers(1, &ranks[k].buffer);
    for (int k = 0; k < SHEETS; k++) {
        DeleteBuffers(1, &vista[k].ground);
        DeleteTextures(1, &vista[k].paint);
    }
    DeleteTextures(1, &brush);
    memset(cache, 0, sizeof cache);
    memset(hills, 0, sizeof hills);
    memset(ranks, 0, sizeof ranks);
    memset(vista, 0, sizeof vista);
    memset(owners, 0, sizeof owners);
    stats.cachedRows = 0;
    stats.cachedCells = stats.terrainKiB = stats.paintKiB = 0;
    serial = 0;
}

static bool buildPatch(Patch *p, int i, int j) {
    Uint64 begin = SDL_GetPerformanceCounter();
    if (!fieldMesh(&p->mesh, i, j))
        return false;
    stats.cellCpuMs += elapsedMs(begin);
    begin = SDL_GetPerformanceCounter();
    if (!p->buffer) {
        GenBuffers(1, &p->buffer);
        stats.cachedCells++;
    } else {
        stats.cellDrops++;
        nearBytes -= p->count * sizeof(Vertex);
    }
    BindBuffer(GL_ARRAY_BUFFER, p->buffer);
    BufferData(GL_ARRAY_BUFFER, nv * sizeof(Vertex), verts, GL_STATIC_DRAW);
    stats.cellUploadMs += elapsedMs(begin);
    stats.cellLoads++;
    stats.cellBytes += nv * sizeof(Vertex);
    nearBytes += nv * sizeof(Vertex);
    stats.terrainKiB = (nearBytes + farBytes) / 1024;
    p->count = nv;
    p->i = i;
    p->j = j;
    p->stamp = serial;
    nv = 0;
    return GetError() == GL_NO_ERROR;
}

static Patch *lookup(int i, int j) {
    for (int k = 0; k < SLOTS; k++) {
        Patch *p = &cache[k];
        if (p->count && p->i == i && p->j == j)
            return p;
    }
    return NULL;
}

bool prepareCountry(const Game *g) {
    // Recompute priorities. Even a complete reversal cannot leave obsolete
    // work queued. Never ask the graphics thread for two uploads per frame.
    ++serial;
    float x = g->p.x, z = g->p.z;
    float lead = clamp(g->gait.speed * 1.13f, 0, 14);
    float dx = lead * sinf(g->gait.heading) + 4 * sinf(g->p.yaw);
    float dz = lead * cosf(g->gait.heading) + 4 * cosf(g->p.yaw);
    int u = 0, v = 0;
    float best = 1e7f;
    aloft = g->y > .6f && g->p.secondFire;
    for (int j = blockZ(z - REACH); j <= blockZ(z + REACH); j++)
        for (int i = blockX(x - REACH); i <= blockX(x + REACH); i++) {
            if (!reliefAt(i, j) || villageBlock(i, j))
                continue;
            float a = centerX(i) - x, b = centerZ(j) - z;
            if (a * a + b * b > REACH * REACH)
                continue;
            Patch *p = lookup(i, j);
            if (p) {
                p->stamp = serial;
                continue;
            }
            stats.waitingCells++;
            float cost = a * a + b * b - 2 * (dx * a + dz * b);
            if (i == blockX(x) && j == blockZ(z))
                cost = -1e6f;
            if (cost < best) {
                best = cost;
                u = i;
                v = j;
            }
        }
    if (!prepareRows(z, false, best))
        return false;
    if (!stats.waitingCells || stats.rowLoads)
        return true;
    Patch *victim = NULL;
    for (int k = 0; k < SLOTS; k++) {
        Patch *p = cache + k;
        if (!p->count) {
            victim = p;
            break;
        }
        if (p->stamp != serial && (!victim || serial - p->stamp > serial - victim->stamp))
            victim = p;
    }
    if (!victim)
        return false;
    stats.waitingCells--;
    return buildPatch(victim, u, v);
}

bool nearVillage(int i, int j) {
    float x = centerX(i) - eye.x, z = centerZ(j) - eye.z;
    return x * x + z * z < 75 * 75;
}

static void linkBuffer(GLuint buffer) {
    BindBuffer(GL_ARRAY_BUFFER, buffer);
    VertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(Vertex), 0);
    VertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(Vertex), (void *)12);
}

// One draw per run. Avoid splitting for tiny invisible islands,
// especially when looking diagonally through several ranks of crops.
static int plots(const FieldMesh *m, int start, int first, int end, const Frustum *f) {
    int a = start, b = start;
    for (int k = first; k < end; k++) {
        const Plot *p = m->plot + k;
        if (inFrustum(f, &p->bounds))
            continue;
        if (b < p->start) {
            if (a == start || b - a >= 3 * 96) {
                batch(start, a - start);
                start = b;
            }
            a = p->start;
        }
        b = p->end;
    }
    if (a == start || b - a >= 3 * 96 || (end > first && b == m->plot[end - 1].end)) {
        batch(start, a - start);
        start = b;
    }
    return start;
}

static void closeTrees(const Patch *p, const Frustum *f, float s, float c) {
    float dx = centerX(p->i) - eye.x, dz = centerZ(p->j) - eye.z;
    bool middle = dx * dx + dz * dz > 51 * 51;
    int start = plots(&p->mesh, middle ? p->mesh.land : p->mesh.detail, p->mesh.soilCount,
                      p->mesh.plots, f);
    if (middle) {
        ++stats.middleCells;
        batch(start, p->mesh.nearTrees - start);
        return;
    }
    for (int k = 0; k < p->mesh.crowns; k++) {
        const Crown *a = p->mesh.spans + k;
        Tree t = a->tree;
        float dx = t.x - eye.x, dz = t.z - eye.z;
        float d = dx * s + dz * c;
        float side = fabsf(dx * c - dz * s);
        if (aloft) {
            if (d < -2.7f || d > 14.f || side > 2.74f + 2.29f * t.size ||
                eye.y > ground(t.x, t.z) + 10 * t.size + 1.5f)
                continue;
        } else if (!trimTree(p->buffer, a->start, a->end, t, d, side))
            continue;
        batch(start, a->start - start);
        start = a->end;
    }
    batch(start, p->count - start);
}

// The same 36 slots span all sheets. Decide all edge splits before
// culling, even for the opposite bank of a seam just outside the view.
static void selectPages(const Frustum *f) {
    memset(fine, 0, sizeof fine);
    for (int n = 0; n < SHEETS; n++)
        vista[n].close = false;
    for (int j = -2; j < 2; j++)
        for (int i = -2; i < 2; i++)
            fine[pageIndex(i, j)] = nearVillage(i, j);
    for (int k = 0; k < SLOTS; k++) {
        Patch *p = cache + k;
        p->visible[0] = p->visible[1] = false;
        if (!p->count)
            continue;
        float dx = centerX(p->i) - eye.x, dz = centerZ(p->j) - eye.z;
        if (dx * dx + dz * dz >= 79 * 79)
            continue;
        int n = pageIndex(p->i, p->j);
        fine[n] = true;
        for (int layer = 0; layer < 2; layer++)
            p->visible[layer] = inFrustum(f, &p->mesh.bounds[layer]);
        if (p->visible[0] || p->visible[1]) {
            vista[surveyRow(p->j)].close = true;
            ++stats.nearCells;
        }
    }
    for (int n = 0; n < SHEETS; n++) {
        Panorama *v = vista + n;
        const Sheet *map = landscape + n;
        v->visible = inFrustum(f, &v->bounds);
        if (!v->visible)
            continue;
        for (int row = 0; row < map->side; row++) {
            Row *r = v->rows + row;
            r->visible = inFrustum(f, &r->bounds);
            if (!r->visible)
                continue;
            int first = pageIndex(map->left, map->bottom + row);
            for (int col = 0; col < map->side; col++) {
                Distant *p = hills + first + col;
                bool far = !fine[first + col];
                p->land = far && inFrustum(f, &p->ground.bounds);
                p->visible = r->buffer && far && inFrustum(f, &p->bounds);
                stats.farCells += p->land || p->visible;
            }
        }
    }
}

static bool closeAt(int i, int j) {
    int n = pageIndex(i, j);
    return n >= 0 && fine[n];
}

// Each sheet owns a single 16-bit index stream assembled in the same
// scratch space. At the join its neighbor can be on a different texture.
static void drawHorizon(int sheet) {
    int n = 0;
    const Sheet *map = landscape + sheet;
    const Panorama *view = vista + sheet;
    for (int row = 0; row < map->side; row++) {
        if (!view->rows[row].visible)
            continue;
        int j = map->bottom + row;
        Distant *p = hills + pageIndex(map->left, j);
        for (int col = 0; col < map->side; col++) {
            if (!p[col].land)
                continue;
            int i = map->left + col;
            int mask = (closeAt(i, j - 1) ? SOUTH : 0) | (closeAt(i, j + 1) ? NORTH : 0) |
                       (closeAt(i - 1, j) ? WEST : 0) | (closeAt(i + 1, j) ? EAST : 0);
            GroundPlan *g = &p[col].ground;
            joinGround(map, g, col, row, mask);
            memcpy(elements + n, g->indices, g->count * sizeof(uint16_t));
            n += g->count;
        }
    }
    if (!n)
        return;
    linkBuffer(view->ground);
    DrawElements(GL_TRIANGLES, n, GL_UNSIGNED_SHORT, elements);
    ++stats.calls;
    stats.tris += n / 3;
    stats.horizonBytes += n * sizeof(uint16_t);
    stats.surveyMask |= 1 << sheet;
}

static void farTrees(int sheet) {
    const Sheet *map = landscape + sheet;
    for (int row = 0; row < map->side; row++) {
        const Row *r = vista[sheet].rows + row;
        if (!r->visible)
            continue;
        const Distant *p = hills + pageIndex(map->left, map->bottom + row);
        bool bound = false;
        for (int i = 0; i < map->side;) {
            if (!p[i].visible) {
                i++;
                continue;
            }
            if (!bound) {
                linkBuffer(r->buffer);
                bound = true;
            }
            int start = p[i].start;
            do {
                i++;
            } while (i < map->side && p[i].visible);
            batch(start, p[i - 1].end - start);
        }
    }
}

void drawCountry(GLuint meadow, GLuint world, const Frustum *f) {
    float s = sinf(yaw), c = cosf(yaw);
    selectPages(f);
    ActiveTexture(GL_TEXTURE1);
    BindTexture(GL_TEXTURE_2D, brush);
    ActiveTexture(GL_TEXTURE0);
    cameraUniforms(meadow, FIELD);
    GLint survey = GetUniformLocation(meadow, "survey");
    for (int n = 0; n < SHEETS; n++) {
        const Panorama *view = vista + n;
        const Sheet *map = landscape + n;
        if (!view->visible && !view->close)
            continue;
        float size = 1.f / (map->side * FIELD_CELL);
        BindTexture(GL_TEXTURE_2D, view->paint);
        Uniform4f(survey, 128 * size, (-map->left * FIELD_CELL - 64) * size,
                  (-HEART_Z - map->bottom * FIELD_CELL - 40) * size, 0);
        int first = stats.tris;
        for (int k = 0; k < SLOTS; k++) {
            Patch *p = cache + k;
            if (!p->visible[0] || p->j < map->bottom || p->j >= map->bottom + map->side)
                continue;
            linkBuffer(p->buffer);
            int start = plots(&p->mesh, 0, 0, p->mesh.soilCount, f);
            batch(start, p->mesh.land - start);
        }
        stats.closeTris += stats.tris - first;
        first = stats.tris;
        if (view->visible)
            drawHorizon(n);
        stats.horizonTris += stats.tris - first;
    }
    cameraUniforms(world, FIELD);
    int first = stats.tris;
    for (int k = 0; k < SLOTS; k++) {
        Patch *p = cache + k;
        if (!p->visible[1])
            continue;
        linkBuffer(p->buffer);
        closeTrees(p, f, s, c);
    }
    stats.closeTris += stats.tris - first;
    first = stats.tris;
    for (int n = 0; n < SHEETS; n++)
        if (vista[n].visible)
            farTrees(n);
    stats.horizonTris += stats.tris - first;
}
