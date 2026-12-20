#include "gl.h"

// Two scale bands share the same immutable collision pages and the same
// material coordinates. The outer band survives every cache miss. Work on
// it only at startup. The inner band follows the traveller in any direction.
enum { SLOTS = 36, REACH = 86, SIDE = 2 * COUNTRY_SIDE, MAX_PAGE = 8000 * 3 };
extern const unsigned char tile_fields[], grain[];
typedef struct {
    int start, end;
    Tree tree;
} Crown;
typedef struct {
    GLuint buffer;
    int i, j, land, count;
    unsigned stamp;
    int crowns;
    Crown spans[64];
    bool visible;
} Patch;
typedef struct {
    GLuint buffer;
    int start[2][SIDE + 1];
    bool visible[SIDE];
} Horizon;
static Patch cache[SLOTS];
static Horizon hills[SIDE];
static GLuint ink, brush;
static int farBytes, nearBytes;
static unsigned serial;
static bool aloft;
static float centerX(int i) {
    return FIELD_CELL * (i + .5f);
}
static float centerZ(int j) {
    return HEART_Z + FIELD_CELL * (j + .5f);
}

static V corner(float x, float z) {
    return (V){x, ground(x, z), z};
}

// Inside a page, 8 m faces suffice for the distant silhouette. At the
// perimeter keep every 2 m vertex, whatever the joining page's LOD.
static void distantGround(int X, int Z) {
    for (int x = X; x < X + FIELD_CELL; x += 8)
        for (int z = Z; z < Z + FIELD_CELL; z += 8) {
            V p[] = {corner(x, z), corner(x + 8, z), corner(x + 8, z + 8), corner(x, z + 8)};
            bool edges[] = {z == Z, x + 8 == X + FIELD_CELL, z + 8 == Z + FIELD_CELL, x == X};
            V m = corner(x + 4, z + 4);
            for (int k = 0; k < 4; k++) {
                V a = p[k], b = p[(k + 1) % 4], prev = a;
                int n = edges[k] ? 4 : 1;
                for (int h = 1; h <= n; h++) {
                    V next =
                        h == n ? b
                               : corner(a.x + (b.x - a.x) * h * .25f, a.z + (b.z - a.z) * h * .25f);
                    float dx = next.x - prev.x, dz = next.z - prev.z;
                    float fall = (m.y - prev.y) * (dx - dz) +
                                 (next.y - prev.y) * (m.z - prev.z - m.x + prev.x);
                    float slope =
                        clamp(.947f - .038f * fall / (4 * (fabsf(dx) + fabsf(dz))), .68f, 1);
                    tri(prev, next, m, shade(0xffffff, slope));
                    prev = next;
                }
            }
        }
}

static void outline(Tree t) {
    static const Color leaves[] = {0x2b5d57, 0x266e58, 0xd98334, 0x719b39, 0x706d7f,
                                   0x78a23b, 0xb8a638, 0x276d6b, 0xd18487, 0xbfeefa,
                                   0x819fed, 0x30828b, 0x236472};
    int k = t.kind;
    float x = t.x, z = t.z, h = t.size, y = ground(x, z);
    bool rock = k == TREE_BOULDER, pine = k < 2 || k == TREE_CEDAR;
    float base = rock ? -.45f : pine ? 1.21f : 1.64f;
    float top = rock              ? 1.3f
                : pine            ? (k == TREE_CEDAR ? 9.8f : 7.1f)
                : k == TREE_BIRCH ? 6.7f
                                  : 5.55f;
    float half = rock ? 1.39f : pine ? 2.18f : k == TREE_BIRCH ? 1.65f : 2.55f;
    Color color = leaves[k];
    taper(x, y + base * h, z, half * h, 0, (top - base) * h, 4, color);
    if (!rock) {
        float width = .32f * h;
        tri((V){x - width, y - .55f, z - width}, (V){x + width, y - .55f, z + width},
            (V){x, y + 3.01f * h, z}, 0x604340);
        tri((V){x + width, y - .55f, z - width}, (V){x - width, y - .55f, z + width},
            (V){x, y + 3.01f * h, z}, 0x4d3a3b);
    }
}

static void silhouette(int i, int j) {
    if (villageBlock(i, j)) {
        const Grove *v = grove(FIELD);
        for (int k = 0; k < v->count; k++) {
            Tree t = v->trees[k];
            if (blockX(t.x) == i && blockZ(t.z) == j)
                outline(t);
        }
        for (int n = 0; n < nhouses; ++n) {
            House h = houses[n];
            if (blockX(h.x) != i || blockZ(h.z) != j)
                continue;
            float y = ground(h.x, h.z);
            box3(h.x, y - 1, h.z, h.w, h.h + 1, h.d, 0xe5b478);
            taper(h.x, y + h.h, h.z, fmaxf(h.w, h.d) * 1.54f, 0, n == 1 || n == 2 ? 3.7f : 2.85f, 5,
                  h.roof);
            box3(h.x + .63f * h.w, y + h.h, h.z, .37f, 3.47f, .4f, 0xa46547);
        }
    } else {
        for (int k = 0; k < 64; k++) {
            Tree t;
            if (plantedTree(i, j, k, &t))
                outline(t);
        }
        wayside(i, j, true);
    }
}

static bool makeRow(int row) {
    Horizon *r = hills + row;
    int j = row - COUNTRY_SIDE;
    nv = 0;
    for (int layer = 0; layer < 2; layer++) {
        for (int x = 0; x < SIDE; x++) {
            r->start[layer][x] = nv;
            int i = x - COUNTRY_SIDE;
            if (!layer)
                distantGround(i * FIELD_CELL, HEART_Z + j * FIELD_CELL);
            else
                silhouette(i, j);
        }
        r->start[layer][SIDE] = nv;
    }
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
    farBytes = nearBytes = 0;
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
    DeleteTextures(1, &ink);
    DeleteTextures(1, &brush);
    memset(cache, 0, sizeof cache);
    memset(hills, 0, sizeof hills);
    stats.cachedCells = stats.terrainKiB = stats.paintKiB = 0;
    serial = 0;
}

static void youngTree(Tree t) {
    float x = t.x, z = t.z, h = t.size, y = ground(x, z);
    if (t.kind == TREE_BOULDER) {
        V a = {x, y - .59f * h, z}, b = {x + .29f * h, y + .97f * h, z - .19f * h};
        limb(a, b, 1.41f * h, .71f * h, 6, 0x777181);
        taper(b.x, b.y - .044f, b.z, .7f * h, 0, .26f * h, 6, 0x91a064);
    } else if (t.kind == TREE_CEDAR || t.kind == TREE_FERN || t.kind == TREE_FAN) {
        canopy(t, y);
    } else if (t.kind < 2) {
        taper(x, y - .61f, z, h * .33f, h * .1f, 4.8f * h, 5, 0x653f39);
        for (int j = 0; j < 3; ++j)
            taper(x, y + (1.28f + j * 1.32f) * h, z, (1.88f - .34f * j) * h, 0, 3.26f * h, 6,
                  shade(t.kind ? 0x236854 : 0x244e51, 1 + j * .15f));
    } else {
        static const Color colors[] = {0,        0,        0xd88540, 0x79a23f, 0,
                                       0x86b946, 0xc9ae46, 0,        0xe48c99};
        bool birch = t.kind == TREE_BIRCH;
        Color bark = birch ? 0xe4cead : 0x674039, leaf = colors[t.kind];
        float r = birch ? 1.41f : 2.21f;
        taper(x, y - .71f, z, h * .31f, h * .13f, 4.29f * h, 5, bark);
        taper(x, y + 2.13f * h, z, .64f * r * h, r * h, 1.51f * h, 6, shade(leaf, .69f));
        taper(x, y + 3.64f * h, z, r * h, .33f * r * h, (birch ? 3.11f : 1.77f) * h, 6, leaf);
        float dx = sinf(x + z) * h;
        taper(x + dx, y + 4.03f * h, z + .67f * h, h * .95f, .31f * h, 1.76f * h, 4,
              shade(leaf, 1.19f));
        if (t.kind == TREE_APPLE_TREE)
            for (int a = 0; a < 5; a++)
                taper(x + cosf(a * 2.51f) * 1.85f * h, y + 2.74f * h,
                      z + sinf(a * 2.51f) * 1.85f * h, .159f, .092f, .23f, 4, 0xf75532);
    }
}

static bool buildPatch(Patch *p, int i, int j) {
    Uint64 begin = SDL_GetPerformanceCounter();
    int x = i * FIELD_CELL, z = HEART_Z + j * FIELD_CELL;
    nv = 0;
    for (int u = x; u < x + FIELD_CELL; u += 16)
        for (int v = z; v < z + FIELD_CELL; v += 16)
            soil(FIELD, u, v);
    p->land = nv;
    wayside(i, j, false);
    p->crowns = 0;
    for (int k = 0; k < 64; k++) {
        Tree t;
        if (!plantedTree(i, j, k, &t))
            continue;
        int at = nv;
        youngTree(t);
        if (t.kind != TREE_BOULDER)
            p->spans[p->crowns++] = (Crown){at, nv, t};
    }
    if (nv > MAX_PAGE) {
        fprintf(stderr, "Hearthvale (%d,%d) exceeds draw budget with %d triangles\n", i, j, nv / 3);
        return false;
    }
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

static void closeTrees(const Patch *p, float s, float c) {
    int start = p->land;
    for (int k = 0; k < p->crowns; k++) {
        const Crown *a = p->spans + k;
        Tree t = a->tree;
        float dx = t.x - eye.x, dz = t.z - eye.z;
        float d = dx * s + dz * c;
        if (d < -2.7f || d > (aloft ? 14.f : 4.54f + 1.84f * t.size) ||
            fabsf(dx * c - dz * s) > (aloft ? 2.74f : .47f) + 2.29f * t.size ||
            eye.y > ground(t.x, t.z) + 10 * t.size + 1.5f)
            continue;
        batch(start, a->start - start);
        start = a->end;
    }
    batch(start, p->count - start);
}
void drawCountry(GLuint meadow, GLuint world) {
    float s = sinf(yaw), c = cosf(yaw);
    float above = fmaxf(0, sinf(pitch)) * fmaxf(0, eye.y) * .82f / lensScale;
    for (int k = 0; k < SLOTS; k++)
        cache[k].visible = false;
    for (int row = 0; row < SIDE; row++)
        for (int col = 0; col < SIDE; col++) {
            int i = col - COUNTRY_SIDE, j = row - COUNTRY_SIDE;
            float dx = centerX(i) - eye.x, dz = centerZ(j) - eye.z, d = dx * s + dz * c;
            float dist2 = dx * dx + dz * dz;
            bool view =
                d >= -31 && d < 309 && fabsf(dx * c - dz * s) <= d * .82f / lensScale + 47 + above;
            hills[row].visible[col] = false;
            if (!view)
                continue;
            if (villageBlock(i, j) && nearVillage(i, j))
                continue;
            if (!villageBlock(i, j) && dist2 < 79 * 79) {
                Patch *p = lookup(i, j);
                if (p) {
                    p->visible = true;
                    stats.nearCells++;
                    continue;
                }
            }
            stats.farCells++;
            hills[row].visible[col] = true;
        }
    ActiveTexture(GL_TEXTURE1);
    BindTexture(GL_TEXTURE_2D, brush);
    ActiveTexture(GL_TEXTURE0);
    BindTexture(GL_TEXTURE_2D, ink);
    for (int layer = 0; layer < 2; layer++) {
        cameraUniforms(layer ? world : meadow, FIELD);
        for (int k = 0; k < SLOTS; k++) {
            Patch *p = cache + k;
            if (!p->visible)
                continue;
            linkBuffer(p->buffer);
            if (layer)
                closeTrees(p, s, c);
            else
                batch(0, p->land);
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
                int start = r->start[layer][i];
                do {
                    i++;
                } while (i < SIDE && r->visible[i]);
                batch(start, r->start[layer][i] - start);
            }
        }
    }
}
