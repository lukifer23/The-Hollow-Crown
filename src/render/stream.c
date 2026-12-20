#include "gl.h"
#include "fieldmesh.h"
#include "horizon.h"

// Two scale bands share the same immutable collision pages and the same
// material coordinates. The outer band survives every cache miss. Its vertex
// buffers stay resident, with edge indices following the moving inner band.
enum { SLOTS = 36, REACH = 86, SIDE = 2 * COUNTRY_SIDE };
extern const unsigned char tile_fields[], grain[];
typedef struct {
    GLuint buffer;
    int i, j, count;
    unsigned stamp;
    FieldMesh mesh;
    bool visible[2];
} Patch;
typedef struct {
    GLuint buffer;
    int start[SIDE + 1];
    Bounds bounds[SIDE];
    bool visible[SIDE], land[SIDE], close[SIDE];
    GroundPlan ground[SIDE];
} Horizon;
static Patch cache[SLOTS];
static Horizon hills[SIDE];
static GLuint ink, brush, groundBuffer;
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

static bool makeRow(int row) {
    Horizon *r = hills + row;
    int j = row - COUNTRY_SIDE;
    nv = 0;
    for (int x = 0; x < SIDE; x++) {
        int base = r->start[x] = nv;
        silhouette(x - COUNTRY_SIDE, j);
        r->bounds[x] = measure(verts + base, nv - base);
    }
    r->start[SIDE] = nv;
    GenBuffers(1, &r->buffer);
    BindBuffer(GL_ARRAY_BUFFER, r->buffer);
    BufferData(GL_ARRAY_BUFFER, nv * sizeof(Vertex), verts, GL_STATIC_DRAW);
    farBytes += nv * sizeof(Vertex);
    nv = 0;
    return GetError() == GL_NO_ERROR;
}

bool initCountry(void) {
    GenTextures(1, &ink);
    GenTextures(1, &brush);
    int a = groundTexture(ink, tile_fields, 1024), b = groundTexture(brush, grain, 128);
    if (!a || !b)
        return false;
    stats.paintKiB = (a + b) / 1024;
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    TexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    nearBytes = 0;
    buildRidges();
    horizonVertices(verts);
    for (int row = 0; row < SIDE; row++)
        for (int col = 0; col < SIDE; col++)
            planGround(&hills[row].ground[col], verts, col, row);
    GenBuffers(1, &groundBuffer);
    BindBuffer(GL_ARRAY_BUFFER, groundBuffer);
    farBytes = SHEET_VERTICES * sizeof(Vertex);
    BufferData(GL_ARRAY_BUFFER, farBytes, verts, GL_STATIC_DRAW);
    if (GetError() != GL_NO_ERROR)
        return false;
    for (int row = 0; row < SIDE; ++row)
        if (!makeRow(row))
            return false;
    stats.terrainKiB = farBytes / 1024;
    fprintf(stderr, "Hearthvale horizon %d KiB, terrain paint %d KiB\n", stats.terrainKiB,
            stats.paintKiB);
    return true;
}
void freeCountry(void) {
    for (int k = 0; k < SLOTS; k++)
        DeleteBuffers(1, &cache[k].buffer);
    for (int row = 0; row < SIDE; row++)
        DeleteBuffers(1, &hills[row].buffer);
    DeleteBuffers(1, &groundBuffer);
    DeleteTextures(1, &ink);
    DeleteTextures(1, &brush);
    memset(cache, 0, sizeof cache);
    memset(hills, 0, sizeof hills);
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
    if (!stats.waitingCells)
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
// A single index stream covers all visible distant ground. Decide the
// stitches from page residency, including neighbors just off screen.
static void drawHorizon(void) {
    int n = 0;
    for (int row = 0; row < SIDE; row++) {
        Horizon *r = hills + row;
        for (int col = 0; col < SIDE; col++) {
            if (!r->land[col])
                continue;
            int mask = (row > 0 && r[-1].close[col] ? SOUTH : 0) |
                       (row + 1 < SIDE && r[1].close[col] ? NORTH : 0) |
                       (col > 0 && r->close[col - 1] ? WEST : 0) |
                       (col + 1 < SIDE && r->close[col + 1] ? EAST : 0);
            GroundPlan *p = r->ground + col;
            joinGround(p, col, row, mask);
            memcpy(elements + n, p->indices, p->count * sizeof(uint16_t));
            n += p->count;
        }
    }
    if (!n)
        return;
    linkBuffer(groundBuffer);
    DrawElements(GL_TRIANGLES, n, GL_UNSIGNED_SHORT, elements);
    ++stats.calls;
    stats.tris += n / 3;
    stats.horizonBytes = n * sizeof(uint16_t);
}
void drawCountry(GLuint meadow, GLuint world, const Frustum *f) {
    float s = sinf(yaw), c = cosf(yaw);
    for (int k = 0; k < SLOTS; k++)
        cache[k].visible[0] = cache[k].visible[1] = false;
    for (int row = 0; row < SIDE; row++) {
        Horizon *r = hills + row;
        for (int col = 0; col < SIDE; col++) {
            int i = col - COUNTRY_SIDE, j = row - COUNTRY_SIDE;
            float dx = centerX(i) - eye.x, dz = centerZ(j) - eye.z;
            float dist2 = dx * dx + dz * dz;
            r->land[col] = r->visible[col] = false;
            r->close[col] = true;
            bool town = villageBlock(i, j);
            if (town && nearVillage(i, j))
                continue;
            Patch *p = !town && dist2 < 79 * 79 ? lookup(i, j) : NULL;
            if (p) {
                for (int a = 0; a < 2; ++a)
                    p->visible[a] = inFrustum(f, &p->mesh.bounds[a]);
                stats.nearCells += p->visible[0] || p->visible[1];
            } else {
                r->close[col] = false;
                r->land[col] = inFrustum(f, &r->ground[col].bounds);
                r->visible[col] = inFrustum(f, &r->bounds[col]);
                stats.farCells += r->land[col] || r->visible[col];
            }
        }
    }
    ActiveTexture(GL_TEXTURE1);
    BindTexture(GL_TEXTURE_2D, brush);
    ActiveTexture(GL_TEXTURE0);
    BindTexture(GL_TEXTURE_2D, ink);
    for (int layer = 0; layer < 2; layer++) {
        int startTris = stats.tris;
        cameraUniforms(layer ? world : meadow, FIELD);
        for (int k = 0; k < SLOTS; k++) {
            Patch *p = cache + k;
            if (!p->visible[layer])
                continue;
            linkBuffer(p->buffer);
            if (layer)
                closeTrees(p, f, s, c);
            else {
                int start = plots(&p->mesh, 0, 0, p->mesh.soilCount, f);
                batch(start, p->mesh.land - start);
            }
        }
        stats.closeTris += stats.tris - startTris;
        startTris = stats.tris;
        if (!layer) {
            drawHorizon();
            stats.horizonTris += stats.tris - startTris;
            continue;
        }
        for (int row = 0; row < SIDE; row++) {
            const Horizon *r = hills + row;
            bool bound = false;
            for (int i = 0; i < SIDE;) {
                if (!r->visible[i]) {
                    i++;
                    continue;
                }
                if (!bound) {
                    linkBuffer(r->buffer);
                    bound = true;
                }
                int start = r->start[i];
                do {
                    i++;
                } while (i < SIDE && r->visible[i]);
                batch(start, r->start[i] - start);
            }
        }
        stats.horizonTris += stats.tris - startTris;
    }
}
