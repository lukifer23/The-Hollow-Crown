#include "gl.h"
#include "art.h"
#include "fieldmesh.h"
#include "horizon.h"
#if defined(DF_IOS_PORT)
#include "DFTerrain.h"
#endif

// Two scale bands share the same immutable collision pages and the same
// material coordinates. The outer band survives every cache miss. Its vertex
// buffers stay resident, with edge indices following the moving inner band.
enum { SLOTS = 36, ROW_SLOTS = 24, REACH = 86, SIDE = 2 * COUNTRY_SIDE };
#if !defined(__APPLE__)
extern const unsigned char tile_fields[], tile_bellcut[], tile_reach[], tile_watch[], grain[];
#endif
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
    int start, end, trunk, trunkEnd;
    bool visible, land, bare; // Bare: too far off to draw the trunks
    unsigned char away;       // See FAR_SHIFT
} Distant;
typedef struct {
    GLuint buffer;
    Bounds bounds;
    int bytes;
#if defined(DF_IOS_PORT)
    int indexOffset;
#endif
    int sheet, j;
    float distance;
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
static Row ranks[COUNTRY_ROWS + SOUTH_SIDE], *owners[ROW_SLOTS];
static Panorama vista[SHEETS];
static GLuint brush;
// The Salt Reach and the pass are over 340 m apart at the closest corners.
// The console shares one full-resolution texture between the two outer
// sheets. Apple keeps both mip chains ready before the first crossing.
enum {
    COAST_SHEET = 2,
    INK_WIDTH = 512,
    INK_FAR = 64,
    INK_LIMIT = 64 * 1024,
    INK_SIZE = (INK_WIDTH * INK_WIDTH * 4 - 1) / 3 * 2,
    INK_TAIL = (INK_FAR * INK_FAR * 4 - 1) / 3 * 2
};
_Static_assert(SHEETS == 4 && INK_WIDTH == SOUTH_SIDE * FIELD_CELL * 2, "review outer paint slots");
#if defined(__APPLE__)
static const unsigned char *paintData(int i) {
    static const unsigned char *const *const slots[SHEETS] = {
        &tile_fields, &tile_bellcut, &tile_reach, &tile_watch
    };
    return *slots[i];
}
#else
static const unsigned char *const paint[SHEETS] = {tile_fields, tile_bellcut, tile_reach,
                                                   tile_watch};
static const unsigned char *paintData(int i) { return paint[i]; }
#endif
#if !defined(DF_IOS_PORT)
static struct {
    GLuint texture;
    int ready, target, offset;
} ink;
#endif
static uint16_t elements[SIDE * SIDE * MAX_INDICES];
// The GPU runs the vertex program over everything between the lowest and the
// highest index of a draw. Number the coarse ground first, row by row, so the
// country behind the lens is not part of that range. Fine seams come after.
static uint16_t seat[SHEETS][SHEET_VERTICES];
// The few pages beside the fine ground use corners from both. They're gathered
// into a short list of their own, from a copy of each sheet.
static Vertex *corners[SHEETS];
static int farBytes, nearBytes;
static unsigned serial;
static bool aloft;
static float centerX(int i) {
    return (float)FIELD_CELL * (i + .5f);
}
static float centerZ(int j) {
    return (float)HEART_Z + (float)FIELD_CELL * (j + .5f);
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

static void renumber(int sheet, GroundPlan *p) {
    for (int k = 0; k < p->count; k++)
        p->indices[k] = seat[sheet][p->indices[k]];
}

static int seatRows(int sheet, unsigned mask, int taken, bool *seated, Vertex *out) {
    const Sheet *map = landscape + sheet;
    for (int row = 0; row < map->side; row++)
        for (int col = 0; col < map->side; col++) {
            GroundPlan plan = hills[pageIndex(map->left, row + map->bottom) + col].ground;
            joinGround(map, &plan, col, row, mask);
            for (int k = 0; k < plan.count; k++) {
                int v = plan.indices[k];
                if (seated[v])
                    continue;
                seated[v] = true;
                out[taken] = verts[v];
                seat[sheet][v] = taken++;
            }
        }
    return taken;
}

#if defined(DF_IOS_PORT)
static bool prepareWatch(Row *rows) {
    const Sheet *map = &landscape[PASS_SHEET];
    Panorama *view = &vista[PASS_SHEET];
    _Static_assert(WATCH_POINTS <= UINT16_MAX, "Watch vertex indices");
    _Static_assert(sizeof verts >= WATCH_POINTS * sizeof(Vertex) +
                   SOUTH_COUNT * WATCH_INDICES * sizeof(uint16_t), "Watch staging");
    dfWatchVertices(verts);
    view->bounds = measure(verts, WATCH_POINTS);
    int total = 0;
    for (int r = 0; r < map->side; ++r) {
        Row *row = &rows[r];
        row->sheet = PASS_SHEET;
        row->j = map->bottom + r;
        Distant *pages = hills + pageIndex(map->left, row->j);
        for (int c = 0; c < map->side; ++c) {
            Distant *p = &pages[c];
            p->ground.count = dfWatchPage(c, r, verts, elements, &p->ground.bounds);
            memcpy((char *)(verts + WATCH_POINTS) + total * sizeof *elements, elements,
                   p->ground.count * sizeof *elements);
            total += p->ground.count;
            if (!c) row->bounds = p->ground.bounds;
            else expand(&row->bounds, p->ground.bounds);
        }
    }
    GenBuffers(1, &view->ground);
    BindBuffer(GL_ARRAY_BUFFER, view->ground);
    int bytes = WATCH_POINTS * sizeof(Vertex) + total * sizeof *elements;
    BufferData(GL_ARRAY_BUFFER, bytes, verts, GL_STATIC_DRAW);
    farBytes += bytes;
    nv = 0;
    return GetError() == GL_NO_ERROR;
}
#endif

static bool prepareSheet(int sheet, Row *rows) {
    const Sheet *map = landscape + sheet;
    Panorama *view = vista + sheet;
    view->rows = rows;
#if defined(DF_IOS_PORT)
    if (sheet == PASS_SHEET) return prepareWatch(rows);
#endif
    horizonVertices(map, verts);
    view->bounds = measure(verts, map->vertices);
    for (int row = 0; row < map->side; row++) {
        Distant *pages = hills + pageIndex(map->left, row + map->bottom);
        Row *r = rows + row;
        r->sheet = sheet;
        r->j = row + map->bottom;
        for (int col = 0; col < map->side; col++) {
            planGround(map, &pages[col].ground, verts, col, row);
            if (!col)
                r->bounds = pages[col].ground.bounds;
            else
                expand(&r->bounds, pages[col].ground.bounds);
        }
    }
    _Static_assert(2 * SHEET_VERTICES <= COUNT(verts), "sort one sheet beside itself");
    static bool seated[SHEET_VERTICES];
    memset(seated, 0, sizeof seated);
    Vertex *out = verts + SHEET_VERTICES;
    int kept = seatRows(sheet, 0, 0, seated, out);
    kept = seatRows(sheet, 15, kept, seated, out);
    memmove(verts, out, kept * sizeof *out);
    for (int row = 0; row < map->side; row++)
        for (int col = 0; col < map->side; col++)
            renumber(sheet, &hills[pageIndex(map->left, row + map->bottom) + col].ground);
    free(corners[sheet]);
    if (!(corners[sheet] = malloc(kept * sizeof *out)))
        return false;
    memcpy(corners[sheet], verts, kept * sizeof *out);
    return upload(&view->ground, kept);
}

// A row belongs to one sheet. The same latitude can now contain several.
// Loading silhouettes never changes collision or the always-resident ground.
static bool populateRow(Row *r, int slot) {
    Uint64 begin = SDL_GetPerformanceCounter();
    int j = r->j, sheet = r->sheet;
    const Sheet *map = landscape + sheet;
    Distant *pages = hills + pageIndex(map->left, j);
    nv = 0;
    for (int col = 0; col < map->side; col++) {
        Distant *p = pages + col;
        p->start = nv;
        silhouette(col + map->left, j);
        p->end = nv;
        p->bounds = measure(verts + p->start, p->end - p->start);
    }
    for (int col = 0; col < map->side; col++) {
        Distant *p = pages + col;
        p->trunk = nv;
        trunks(col + map->left, j);
        p->trunkEnd = nv;
        expand(&p->bounds, measure(verts + p->trunk, nv - p->trunk));
        expand(&r->bounds, p->bounds);
    }
    expand(&vista[sheet].bounds, r->bounds);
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
    snowCaps(0);
    owners[slot] = r;
    r->bytes = nv * sizeof(Vertex);
    const Vertex *data = verts;
#if defined(DF_IOS_PORT)
    // The view assembles the ground indices after all row loads.
    // Reuse that scratch here, before drawing begins.
    _Static_assert(COUNT(elements) >= COUNT(verts)/2, "room for one tree row");
    r->indexOffset = dfPackTreeRow(elements) * sizeof(Vertex);
    if (r->indexOffset) {
        data += nv;
        r->bytes = r->indexOffset + nv * sizeof *elements;
    }
#endif
    stats.rowCpuMs += elapsedMs(begin);
    begin = SDL_GetPerformanceCounter();
    BindBuffer(GL_ARRAY_BUFFER, r->buffer);
    BufferData(GL_ARRAY_BUFFER, r->bytes, data, GL_STATIC_DRAW);
    stats.rowUploadMs += elapsedMs(begin);
    stats.rowBytes += r->bytes;
    ++stats.rowLoads;
    farBytes += r->bytes;
    stats.terrainKiB = (nearBytes + farBytes) / 1024;
    nv = 0;
    return GetError() == GL_NO_ERROR;
}
// The opening panorama looks back at the village from the hill.
static const Point openingSkyline = {0,-27};

static bool prepareRows(float x, float z, bool loading, float patchCost) {
    // Rank the closest strips in two dimensions. Stable ties in page order
    // keep a stationary traveler at a seam from evicting the same row forever.
    Row *wanted[ROW_SLOTS];
    int count = 0;
    for (int i = 0; i < COUNT(ranks); i++) {
        Row *r = ranks + i;
        const Sheet *map = landscape + r->sheet;
        float dx = x - clamp(x, map->left * FIELD_CELL, (map->left + map->side) * FIELD_CELL);
        float dz = centerZ(r->j) - z;
        r->distance = dx * dx + dz * dz;
        int k = count;
        while (k && wanted[k - 1]->distance > r->distance) {
            if (k < ROW_SLOTS)
                wanted[k] = wanted[k - 1];
            k--;
        }
        if (k < ROW_SLOTS) {
            wanted[k] = r;
            if (count < ROW_SLOTS)
                count++;
        }
    }
    if (loading) {
        for (int k = 0; k < count; k++)
            if (!populateRow(wanted[k], k))
                return false;
        return true;
    }
    int next = -1;
    for (int i = count - 1; i >= 0; i--)
        if (!wanted[i]->buffer) {
            next = i;
            ++stats.waitingRows;
        }
    if (next < 0 || wanted[next]->distance >= patchCost)
        return true;
    // At most one upload, shared with the detail band. Replace a distant
    // row outside the working set, even after a continue at the opposite end.
    int slot = -1;
    for (int k = 0; k < ROW_SLOTS; k++) {
        Row *old = owners[k];
        if (!old) {
            slot = k;
            break;
        }
        if (slot >= 0 && old->distance <= owners[slot]->distance)
            continue;
        int j = 0;
        while (j < count && old != wanted[j])
            j++;
        if (j == count)
            slot = k;
    }
    --stats.waitingRows;
    return slot >= 0 && populateRow(wanted[next], slot);
}

bool initCountry(void) {
    buildRidges();
    nearBytes = farBytes = 0;
    int bytes = 0;
    Row *rows = ranks;
    for (int sheet = 0; sheet < SHEETS; sheet++) {
        int side = landscape[sheet].side;
        GenTextures(1, &vista[sheet].paint);
#if defined(DF_IOS_PORT)
        int made = groundTexture(vista[sheet].paint, paintData(sheet), side * FIELD_CELL * 2, false);
        if (sheet >= COAST_SHEET && made != INK_SIZE)
            return false;
#else
        bool outer = sheet >= COAST_SHEET;
        int made =
            groundTexture(vista[sheet].paint, paintData(sheet) + (outer ? INK_SIZE - INK_TAIL : 0),
                          outer ? INK_FAR : side * FIELD_CELL * 2, false);
#endif
        if (!made || !prepareSheet(sheet, rows))
            return false;
        rows += side;
        bytes += made;
    }
    if (!prepareRows(openingSkyline.x, openingSkyline.z, true, 0))
        return false;
#if !defined(DF_IOS_PORT)
    ink.target = ink.ready = PASS_SHEET;
    ink.offset = INK_SIZE;
    GenTextures(1, &ink.texture);
    if (groundTexture(ink.texture, paintData(ink.ready), INK_WIDTH, false) != INK_SIZE)
        return false;
    bytes += INK_SIZE;
#endif
    GenTextures(1, &brush);
    int b = groundTexture(brush, grain, 128, true);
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
        free(corners[k]);
        corners[k] = NULL;
    }
#if !defined(DF_IOS_PORT)
    DeleteTextures(1, &ink.texture);
    memset(&ink, 0, sizeof ink);
#endif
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
    snowCaps(0);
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

#if !defined(DF_IOS_PORT)
static float sheetDistance(int n, float x, float z) {
    const Sheet *s = landscape + n;
    float a = FIELD_CELL * s->left, b = FIELD_CELL * s->bottom + HEART_Z, w = FIELD_CELL * s->side;
    return dist(x - clamp(x, a, a + w), z - clamp(z, b, b + w));
}

static bool sharePaint(float x, float z, bool available, bool cover) {
    int other = ink.target == PASS_SHEET ? COAST_SHEET : PASS_SHEET;
    // Pick the nearest edge, with a two-stride dead band. When the
    // traveler goes home, keep the most recently used remote portrait.
    // The title page looks at the valley but never travels.
    float d = sheetDistance(other, x, z);
    if (!cover && d < 220 && d + 20 < sheetDistance(ink.target, x, z)) {
        ink.target = other;
        ink.offset = ink.ready == other ? INK_SIZE : 0;
    }
    if (available && ink.offset < INK_SIZE) {
        Uint64 begin = SDL_GetPerformanceCounter();
        // The shared slot is never sampled while partially replaced.
        ink.ready = -1;
        int sent = paintRows(ink.texture, paintData(ink.target), INK_WIDTH, ink.offset, INK_LIMIT);
        if (sent <= 0)
            return false;
        stats.inkBytes = sent;
        ink.offset += sent;
        stats.inkMs = elapsedMs(begin);
        if (ink.offset == INK_SIZE)
            ink.ready = ink.target;
    }
    stats.inkSheet = ink.ready;
    stats.inkPending = INK_SIZE - ink.offset;
    return true;
}
#endif

static bool streamAt(const Game *g,float x,float z,float dx,float dz) {
    // Recompute priorities. Even a complete reversal cannot leave obsolete
    // work queued. Never ask the graphics thread for two uploads per frame.
    ++serial;
    int u = 0, v = 0;
    float best = 1e7f;
#if defined(DF_IOS_PORT)
    // The title traveler faces the viewer. Using their walking direction
    // loads high detail behind the camera and evicts pages on Continue.
    Frustum cover;
    if (g->page == TITLE)
        cover = dfCoverLens(g);
#endif
    aloft = g->page == SKY_LIFT || (g->y > .6f && g->p.secondFire);
    const float reach = (float)REACH;
    for (int j = blockZ(z - reach); j <= blockZ(z + reach); j++)
        for (int i = blockX(x - reach); i <= blockX(x + reach); i++) {
            if (!reliefAt(i, j) || villageBlock(i, j))
                continue;
            float a = centerX(i) - x, b = centerZ(j) - z;
            if (a * a + b * b > REACH * REACH)
                continue;
#if defined(DF_IOS_PORT)
            if (g->page == TITLE) {
                // Use the permanent ground bounds, even before a row
                // has arrived. Include the crowns and the camera drift.
                Bounds b = hills[pageIndex(i, j)].ground.bounds;
                b.lo = (V){b.lo.x - 6, b.lo.y - 3, b.lo.z - 6};
                b.hi = (V){b.hi.x + 6, b.hi.y + 18, b.hi.z + 6};
                if (!inFrustum(&cover, &b))
                    continue;
            }
#endif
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
    float rowX = x, rowZ = z;
#if defined(DF_IOS_PORT)
    // Keep the warmed skyline in front of the title camera. Ranking
    // rows at the actor's feet evicts visible trees to load two strips
    // behind the hill, then fetches those trees again on Continue.
    if (g->page == TITLE) {
        rowX = openingSkyline.x;
        rowZ = openingSkyline.z;
    }
#endif
    if (!prepareRows(rowX, rowZ, false, best))
        return false;
#if defined(DF_IOS_PORT)
    stats.inkSheet = surveyAt(blockX(x), blockZ(z));
#else
    // Use only a free upload frame. A nearby page or skyline always wins.
    if (!sharePaint(x, z, !stats.waitingCells && !stats.rowLoads, g->page == TITLE))
        return false;
#endif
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

static bool streamCountry(const Game *g) {
    float lead = clamp(g->gait.speed * 1.13f, 0, 14);
    float dx = lead * sinf(g->gait.heading) + 4 * sinf(g->p.yaw);
    float dz = lead * cosf(g->gait.heading) + 4 * cosf(g->p.yaw);
    return streamAt(g,g->p.x,g->p.z,dx,dz);
}

#if defined(DF_IOS_PORT)
// A district can be resident while the movable band of close terrain
// is still on the far side of the valley. Spend spare uploads on the
// actual far end of the gate before the rider sees it. Never compete
// with a district load or charge the two halves of a fast tick twice.
bool dfApproachCountry(const Game *g) {
    if (g->page!=PLAY || stats.gateCells || stats.gatePending || stats.gateMiss ||
        (appleDisplay.paging.source && appleDisplay.paging.prepared)) return true;
    if (appleDisplay.paging.source) g=appleDisplay.paging.source;
    int site=g->p.area==WINDMERE ? WIND_BACK : FALLS_BACK;
    const Gate *gate=gateAt(site);
    const Site *arch=sites+site;
    if (!gate || g->p.area!=arch->area || dist(g->p.x-arch->x,g->p.z-arch->z)>14) return true;
    const Gate *dest=gateAt(gate->other);
    if (!dest || sites[dest->site].area!=FIELD) return true;
    Point road=arrival(dest);
    if (appleDisplay.paging.source) appleDisplay.paging.prepared=true;
    return streamAt(g,road.x,road.z,4*dest->dx,4*dest->dz);
}

// A replacement queue has no detail band. Use the normal residency
// priorities at the frozen location, before revealing the new surface.
// Every iteration must supply one missing row or cell. Both maps are resident.
bool dfRestoreCountry(const Game *g) {
    if (g->p.area!=FIELD || g->page==TITLE) return true;
    enum { batch=6, attempts=SLOTS+ROW_SLOTS+2 };
    for (int i=0;i<attempts;i++) {
        stats.cellLoads=stats.rowLoads=stats.inkBytes=0;
        stats.waitingCells=stats.waitingRows=0;
        if (!streamCountry(g)) return false;
        bool ready=!stats.waitingRows && !stats.waitingCells;
        if (ready || i%batch==batch-1) {
            // Reuse staging pages only after their last blit completes.
            glFinish();
            if (dfMetalInterrupted() || GetError()!=GL_NO_ERROR) return false;
        }
        if (ready) return true;
        if (!stats.cellLoads && !stats.rowLoads) return false;
    }
    return false;
}
#endif

#if defined(__APPLE__)
// The eight-metre detail hysteresis belongs to the camera that got here.
// Only the bands survive a queue change. Every index, edge and visibility
// decision still comes from the new meshes and current frustum.
void dfRememberCountryBands(DFCountryBands *bands) {
    for (int i=0; i<PAGE_COUNT; ++i) bands->away[i] = hills[i].away;
}
void dfResumeCountryBands(const DFCountryBands *bands) {
    for (int i=0; i<PAGE_COUNT; ++i) hills[i].away = bands->away[i];
}
#endif

bool prepareCountry(const Game *g) {
#if defined(__APPLE__)
    if (appleDisplay.paging.source) {
        // Render every intermediate pose with the same page set. Preserve
        // missing skyline rows too, as they disable wall occlusion.
        // The far bands use eight metres of hysteresis. Every sample of
        // this tick must measure from the last tick, including the pages
        // across a seam which the intermediate lens alone could see.
        static DFCountryBands previous;
        if (appleDisplay.paging.prepared) {
            dfResumeCountryBands(&previous);
            stats.waitingRows = appleDisplay.paging.rows;
            stats.waitingCells = appleDisplay.paging.cells;
#if defined(DF_IOS_PORT)
            stats.inkSheet = surveyAt(blockX(g->p.x), blockZ(g->p.z));
#else
            stats.inkSheet = ink.ready;
            stats.inkPending = INK_SIZE-ink.offset;
#endif
            return true;
        }
        dfRememberCountryBands(&previous);
        // A title or menu preview can show a different place from
        // the saved traveler. Keep its own page request on a cut.
        // A sailback moves p.x/z between displayed samples. Pick the
        // upload from the whole tick, as we do when traveling on foot.
        const Game *scene=(g->page==PLAY || g->page==SKY_LIFT) ? appleDisplay.paging.source : g;
        if (!streamCountry(scene)) return false;
        appleDisplay.paging.rows = stats.waitingRows;
        appleDisplay.paging.cells = stats.waitingCells;
        appleDisplay.paging.prepared = true;
        return true;
    }
#endif
    return streamCountry(g);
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
    bool middle = dx * dx + dz * dz > 40 * 40;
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
        } else {
            bool trimmed = trimTree(p->buffer, a->start, a->end, t, d, side);
#if defined(__APPLE__)
            if (!trimmed || dfTreeClearance()>0)
                dfCanopyTree(t,&p->mesh.branches[k]);
#endif
            if (!trimmed)
                continue;
        }
        batch(start, a->start - start);
        start = a->end;
    }
    batch(start, p->count - start);
}

// Startup visits distant districts to warm the renderer. Their artificial
// viewpoints must not set the detail band for the first real camera.
void resetCountryDistance(void) {
    for (int i = 0; i < PAGE_COUNT; ++i)
        hills[i].away = 0;
}

// The same 36 slots span all sheets. Decide all edge splits before
// culling, even for the opposite bank of a seam just outside the view.
void selectCountryPages(const Frustum *f) {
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
            vista[surveyAt(p->i, p->j)].close = true;
            ++stats.nearCells;
        }
    }
    // How much detail a hill gets depends on where you stand, never on which
    // way you were looking. Tiles behind you have to keep up as well.
    for (int n = 0; n < SHEETS; n++) {
        const Sheet *map = landscape + n;
        for (int row = 0; row < map->side; row++)
            for (int col = 0; col < map->side; col++) {
                Distant *p = hills + pageIndex(map->left, map->bottom + row) + col;
                float dx = centerX(map->left + col) - eye.x, dz = centerZ(map->bottom + row) - eye.z;
                // A step nearer before it changes back, so nothing flickers on the line
                const float off = sqrtf(dx * dx + dz * dz) / lensScale + (p->away ? 8 : 0);
                p->away = (off > 158) + (off > 258);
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
                float dx = centerX(map->left + col) - eye.x, dz = centerZ(map->bottom + row) - eye.z;
                p->bare = dx * dx + dz * dz > 200 * 200 * lensScale * lensScale;
                stats.farCells += p->land || p->visible;
            }
        }
    }
}

static bool closeAt(int i, int j) {
    int n = pageIndex(i, j);
    return n >= 0 && fine[n];
}

static bool farOff(int i, int j) {
    int n = pageIndex(i, j);
    return n >= 0 && hills[n].away == 2;
}

#if defined(DF_IOS_PORT)
// Every Watch boundary already carries all of the close mesh corners.
// Submit each visible run from the same immutable buffer as the vertices.
static void drawWatch(void) {
    const Sheet *map = &landscape[PASS_SHEET];
    const Panorama *view = &vista[PASS_SHEET];
    bool bound = false;
    for (int row = 0; row < map->side; row++) {
        if (!view->rows[row].visible) continue;
        const Distant *p = hills + pageIndex(map->left, map->bottom + row);
        for (int col = 0; col < map->side;) {
            if (!p[col].land) {
                ++col;
                continue;
            }
            if (!bound) {
                linkBuffer(view->ground);
                BindBuffer(GL_ELEMENT_ARRAY_BUFFER, view->ground);
                stats.surveyMask |= 1 << PASS_SHEET;
                bound = true;
            }
            int start = col;
            unsigned mark = dfMetalCasterMark(), maps = 0;
            do {
                maps |= dfTerrainMaps(p[col].ground.bounds);
            } while (++col < map->side && p[col].land);
            int n = (col - start) * WATCH_INDICES;
            int first = (row * map->side + start) * WATCH_INDICES;
            size_t offset = WATCH_POINTS * sizeof(Vertex) + first * sizeof(uint16_t);
            DrawElements(GL_TRIANGLES, n, GL_UNSIGNED_SHORT, (void *)offset);
            dfMetalBoundCasters(mark, maps);
            ++stats.calls;
            stats.tris += n / 3;
        }
    }
    if (bound) BindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}
#endif

// Each sheet owns a single 16-bit index stream assembled in the same
// scratch space. At the join its neighbor can be on a different texture.
static void drawHorizon(int sheet, bool seams) {
    int n = 0;
#if defined(DF_IOS_PORT)
    unsigned maps = 0;
#endif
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
            if (!mask == seams)
                continue;
            GroundPlan *g = &p[col].ground;
#if defined(DF_IOS_PORT)
            maps |= dfTerrainMaps(g->bounds);
#endif
            if (p[col].away == 2) // Both sides have to say the same about an edge
                mask |= ((farOff(i, j - 1) ? SOUTH : 0) | (farOff(i, j + 1) ? NORTH : 0) |
                         (farOff(i - 1, j) ? WEST : 0) | (farOff(i + 1, j) ? EAST : 0)) << FAR_EDGES;
            mask |= p[col].away << FAR_SHIFT;
            if (g->adjacent != mask) {
                joinGround(map, g, col, row, mask);
                renumber(sheet, g);
            }
            memcpy(elements + n, g->indices, g->count * sizeof(uint16_t));
            n += g->count;
        }
    }
    if (!n)
        return;
    if (seams) {
        static Vertex few[SHEET_VERTICES];
        static uint16_t place[SHEET_VERTICES], owner[SHEET_VERTICES];
        int kept = 0;
        for (int k = 0; k < n; k++) {
            int v = elements[k];
            if (place[v] >= kept || owner[place[v]] != v) {
                owner[kept] = v;
                few[kept] = corners[sheet][v];
                place[v] = kept++;
            }
            elements[k] = place[v];
        }
        BindBuffer(GL_ARRAY_BUFFER, 0);
        VertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(Vertex), few);
        VertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(Vertex), &few->r);
    } else
        linkBuffer(view->ground);
#if defined(DF_IOS_PORT)
    unsigned mark = dfMetalCasterMark();
#endif
    DrawElements(GL_TRIANGLES, n, GL_UNSIGNED_SHORT, elements);
#if defined(DF_IOS_PORT)
    dfMetalBoundCasters(mark,maps);
#endif
    ++stats.calls;
    stats.tris += n / 3;
    stats.horizonBytes += n * sizeof(uint16_t);
    stats.surveyMask |= 1 << sheet;
}

static void treeSpan(const Row *row, const Distant *p, int first, int end, bool trunks) {
    int start = trunks ? p[first].trunk : p[first].start;
    int last = trunks ? p[end - 1].trunkEnd : p[end - 1].end;
    if (last == start) return;
#if defined(DF_IOS_PORT)
    unsigned mark = dfMetalCasterMark(), maps = 0;
    for (int i = first; i < end; ++i) maps |= dfTerrainMaps(p[i].bounds);
    if (row->indexOffset) {
        size_t at = row->indexOffset + start * sizeof(uint16_t);
        DrawElements(GL_TRIANGLES, last - start, GL_UNSIGNED_SHORT, (void *)at);
        stats.calls++;
        stats.tris += (last - start) / 3;
    } else {
        batch(start, last - start);
    }
    dfMetalBoundCasters(mark,maps);
#else
    (void)row;
    batch(start, last - start);
#endif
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
#if defined(DF_IOS_PORT)
                BindBuffer(GL_ELEMENT_ARRAY_BUFFER, r->indexOffset ? r->buffer : 0);
#endif
                bound = true;
            }
            int first = i;
            do {
                i++;
            } while (i < map->side && p[i].visible);
            treeSpan(r, p, first, i, false);
        }
        for (int i = 0; i < map->side;) {
            if (!p[i].visible || p[i].bare) {
                i++;
                continue;
            }
            int first = i;
            do {
                i++;
            } while (i < map->side && p[i].visible && !p[i].bare);
            treeSpan(r, p, first, i, true);
        }
    }
}

void drawCountry(GLuint meadow, GLuint world, const Frustum *f) {
    float s = sinf(yaw), c = cosf(yaw);
    selectCountryPages(f);
    cameraUniforms(world, FIELD);
    int first = stats.tris;
#if defined(__APPLE__)
    for (int k = 0; k < SLOTS; k++) {
        Patch *p = cache + k;
        if (!p->visible[1]) continue;
        linkBuffer(p->buffer);
#if defined(DF_IOS_PORT)
        unsigned mark = dfMetalCasterMark();
#endif
        closeTrees(p, f, s, c);
#if defined(DF_IOS_PORT)
        dfMetalBoundCasters(mark,dfTerrainMaps(p->mesh.bounds[1]));
#endif
    }
#else
    for (int haze = 0; haze < 2; haze++) {
        throughHaze(haze);
        for (int k = 0; k < SLOTS; k++) {
            Patch *p = cache + k;
            if (!p->visible[1] || beforeHaze(&p->mesh.bounds[1]) == haze)
                continue;
            linkBuffer(p->buffer);
            closeTrees(p, f, s, c);
        }
    }
#endif
    stats.closeTris += stats.tris - first;
    first = stats.tris;
    for (int n = 0; n < SHEETS; n++)
        if (vista[n].visible)
            farTrees(n);
#if defined(DF_IOS_PORT)
    BindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
#endif
    stats.horizonTris += stats.tris - first;
    ActiveTexture(GL_TEXTURE1);
    BindTexture(GL_TEXTURE_2D, brush);
    ActiveTexture(GL_TEXTURE0);
    cameraUniforms(meadow, FIELD);
    GLint survey = GetUniformLocation(meadow, "survey");
    DepthFunc(GL_LEQUAL);
    for (int n = 0; n < SHEETS; n++) {
        const Panorama *view = vista + n;
        const Sheet *map = landscape + n;
        if (!view->visible && !view->close)
            continue;
        float size = 1.f / (map->side * FIELD_CELL);
        float cliff = 0;
#if defined(DF_IOS_PORT)
        cliff = n == PASS_SHEET ? 1.f : 0.f;
        BindTexture(GL_TEXTURE_2D, view->paint);
#else
        BindTexture(GL_TEXTURE_2D, n == ink.ready ? ink.texture : view->paint);
#endif
        Uniform4f(survey, 128 * size, (-map->left * FIELD_CELL - 64) * size,
                  (-HEART_Z - map->bottom * FIELD_CELL - 40) * size, cliff);
        int first = stats.tris;
        for (int k = 0; k < SLOTS; k++) {
            Patch *p = cache + k;
            if (!p->visible[0] || surveyAt(p->i, p->j) != n)
                continue;
            linkBuffer(p->buffer);
#if defined(DF_IOS_PORT)
            unsigned mark = dfMetalCasterMark();
#endif
            int start = plots(&p->mesh, 0, 0, p->mesh.soilCount, f);
            batch(start, p->mesh.land - start);
#if defined(DF_IOS_PORT)
            dfMetalBoundCasters(mark,dfTerrainMaps(p->mesh.bounds[0]));
#endif
        }
        stats.closeTris += stats.tris - first;
        first = stats.tris;
        if (view->visible) {
#if defined(DF_IOS_PORT)
            if (n == PASS_SHEET)
                drawWatch();
            else
#endif
            {
                drawHorizon(n, false);
                drawHorizon(n, true);
            }
        }
        stats.horizonTris += stats.tris - first;
    }
    DepthFunc(GL_LESS);
}
