#include "gl.h"
#ifdef DF_IOS_PORT
#include "DFKite.h"
#ifdef DF_REPLAY_AUDIT
bool dfAllIslands;
#endif
#endif
#include <string.h>

// The original village and its practice rooms are frequently revisited.
// Keep the four connected Watch interiors warm too. Everything deeper
// competes for the same four slots, however far the kingdom grows.
static const int pinned[] = {VAULT,      INN,         HOME,         TRAINING,  KITE_SEA,
                             GREAT_HALL, SCRIPTORIUM, SHIELD_FORGE, WATCH_MESS};
typedef struct {
    GLuint vertices, order;
#if defined(__APPLE__)
    DFRoomShade floor;
#endif
    int area, count, bytes;
    bool indexed;
    // A large place is kept in parts, west to east within north to south, so
    // whatever is behind the traveler costs nothing. Small rooms are one piece.
    int parts, start[ROOM_PARTS + 1];
    Bounds bounds[ROOM_PARTS];
} Mesh;

static Mesh base[COUNT(pinned)], rack[ROOM_SLOTS];
static Mesh *current;
static int homeBytes, looseBytes;

static void dispose(Mesh *m) {
    DeleteBuffers(1, &m->vertices);
    DeleteBuffers(1, &m->order);
#if defined(__APPLE__)
    if (m->floor.texture) glDeleteTextures(1,&m->floor.texture);
    if (m->floor.blockers) glDeleteTextures(1,&m->floor.blockers);
#endif
    *m = (Mesh){0};
}
static int partOf(int i, const Bounds *b) {
    float x = (verts[i].x + verts[i + 1].x + verts[i + 2].x) / 3, z = (verts[i].z + verts[i + 1].z + verts[i + 2].z) / 3;
    enum { SIDE = 4 };
    int u = (int)(SIDE * (x - b->lo.x) / (b->hi.x - b->lo.x + .01f)), v = (int)(SIDE * (z - b->lo.z) / (b->hi.z - b->lo.z + .01f));
    return (v < 0 ? 0 : v > 3 ? 3 : v) * SIDE + (u < 0 ? 0 : u > 3 ? 3 : u);
}
// Move each triangle to its own part of the room, in place. Triangles of one
// part keep their order, so painted lines still lie on top of what they're on.
static void sortParts(Mesh *m, const Bounds *around) {
    static uint16_t to[COUNT(verts) / 3];
    int n = nv / 3, next[ROOM_PARTS];
    memset(m->start, 0, sizeof m->start);
    for (int i = 0; i < n; i++)
        m->start[partOf(3 * i, around) + 1] += 3;
    for (int k = 0; k < ROOM_PARTS; k++) {
        next[k] = m->start[k] / 3;
        m->start[k + 1] += m->start[k];
    }
    for (int i = 0; i < n; i++)
        to[i] = (uint16_t)next[partOf(3 * i, around)]++;
    for (int i = 0; i < n; i++)
        while (to[i] != i) {
            int j = to[i];
            Vertex held[3];
            memcpy(held, verts + 3 * j, sizeof held);
            memcpy(verts + 3 * j, verts + 3 * i, sizeof held);
            memcpy(verts + 3 * i, held, sizeof held);
            to[i] = to[j];
            to[j] = (uint16_t)j;
        }
    for (int k = 0; k < ROOM_PARTS; k++)
        m->bounds[k] = measure(verts + m->start[k], m->start[k + 1] - m->start[k]);
}
// The corners of a part sit together, because the driver runs everything
// between the lowest and the highest that a draw mentions.
static int packParts(const Mesh *m, Vertex *out, uint16_t *order, int parts) {
    int used = 0;
    for (int k = 0; k < parts; k++) {
        int from = m->start[k], count = m->start[k + 1] - from;
        if (!count)
            continue;
        if (used + count > UINT16_MAX)
            return 0;
        int n = packRoom(verts + from, count, out + used, order + from);
        for (int i = from; i < from + count; i++)
            order[i] = (uint16_t)(order[i] + used);
        used += n;
    }
    return used;
}
static bool carve(Mesh *m, int area, bool fixed) {
    // Reuse bounded scratch across startup and entries. All faces retain
    // their exact positions, colors and order with 16-bit local indices.
    static Vertex packed[UINT16_MAX];
    static uint16_t order[COUNT(verts)];
    Uint64 start = SDL_GetPerformanceCounter();
    nv = 0;
#if defined(__APPLE__)
    if (area!=SNUG) dfInteriorBegin(area);
#endif
    room(area);
#if defined(__APPLE__)
    dfInteriorEnd();
#endif
    int n = 0;
    m->parts = 0;
#ifdef DF_IOS_PORT
    _Static_assert(PERCHES<=ROOM_PARTS,"Each island needs its own draw range");
    if (area==KITE_SEA && dfIslandRanges(m->start)) {
        n=packParts(m,packed,order,PERCHES);
        if (n) {
            m->parts=PERCHES;
            for (int k=0;k<PERCHES;++k)
                m->bounds[k]=measure(verts+m->start[k],m->start[k+1]-m->start[k]);
        }
    }
#endif
    if (!fixed && nv > 3 * 8000) {
        Bounds around = {{-places[area].width, 0, -places[area].depth}, {places[area].width, 0, places[area].depth}};
        sortParts(m, &around);
        n = packParts(m, packed, order, ROOM_PARTS);
        m->parts = n ? ROOM_PARTS : 0;
    }
    if (!n)
        n = packRoom(verts, nv, packed, order);
    bool indexed = n && n * sizeof(Vertex) + nv * sizeof(uint16_t) < nv * sizeof(Vertex);
    int triangleBytes = (indexed ? n : nv) * sizeof(Vertex);
    int elementBytes = indexed ? nv * sizeof(uint16_t) : 0;
    int bytes = triangleBytes + elementBytes;
    if (!bytes || (!fixed && bytes > ROOM_LIMIT)) {
        fprintf(stderr, "Room %d needs %d geometry bytes\n", area, bytes);
        return false;
    }
#if defined(__APPLE__)
    // The mask follows the mesh through the same room cache. It cannot
    // be evicted from under a pinned house or an in-flight Metal draw.
    DFRoomShade field=dfBakeRoomShade(area,fixed ? ROOM_LIMIT : ROOM_LIMIT-bytes);
    if (area!=KITE_SEA && !openAir(area) && !field.texture) {
        fprintf(stderr,"Room %d could not shade %d geometry bytes\n",area,bytes);
        return false;
    }
    if (m->floor.texture) glDeleteTextures(1,&m->floor.texture);
    if (m->floor.blockers) glDeleteTextures(1,&m->floor.blockers);
    m->floor=field;
    bytes+=field.bytes;
#endif
    int drops = m->area != 0;
    if (!fixed) { // Let the oldest go until this one fits
        int total = bytes;
        for (int i = 0; i < ROOM_SLOTS; i++)
            total += rack + i == m ? 0 : rack[i].bytes;
        for (int i = ROOM_SLOTS; i-- && total > ROOM_POOL;)
            if (rack + i != m && rack[i].area) {
                total -= rack[i].bytes;
                looseBytes -= rack[i].bytes;
                stats.roomSlots--;
                drops++;
                dispose(rack + i);
            }
    }
    double cpu = elapsedMs(start);
    start = SDL_GetPerformanceCounter();
    if (!m->vertices) {
        GenBuffers(1, &m->vertices);
        GenBuffers(1, &m->order);
    }
    BindBuffer(GL_ARRAY_BUFFER, m->vertices);
    BufferData(GL_ARRAY_BUFFER, triangleBytes, indexed ? packed : verts, GL_STATIC_DRAW);
    if (indexed || m->indexed) {
        BindBuffer(GL_ELEMENT_ARRAY_BUFFER, m->order);
        BufferData(GL_ELEMENT_ARRAY_BUFFER, elementBytes, indexed ? order : NULL, GL_STATIC_DRAW);
        BindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    }
    double gpu = elapsedMs(start);
    if (GetError() != GL_NO_ERROR)
        return false;
    stats.prepareMs += cpu;
    stats.uploadMs += gpu;
    stats.uploadBytes += bytes;
    if (fixed)
        homeBytes += bytes;
    else {
        stats.roomBuilt = 1;
        stats.roomDrop = drops;
        stats.roomBytes = bytes;
        stats.roomCpuMs = cpu;
        stats.roomUploadMs = gpu;
        looseBytes += bytes - m->bytes;
        stats.roomSlots += !m->area;
        stats.residentKiB = (homeBytes + looseBytes) / 1024;
    }
    m->area = area;
    m->indexed = indexed;
    m->count = nv;
    m->bytes = bytes;
    nv = 0;
    return true;
}

bool firstRooms(int landscapes) {
    homeBytes = landscapes;
    looseBytes = stats.roomSlots = 0;
    for (int i = 0; i < COUNT(pinned); ++i)
        if (!carve(base + i, pinned[i], true))
            return false;
    stats.residentKiB = homeBytes / 1024;
    fprintf(stderr, "Pinned %d interiors (%d KiB), %d rooms on demand, worst geometry %d KiB\n",
            COUNT(pinned), (homeBytes - landscapes) / 1024, ROOM_SLOTS,
            (homeBytes + ROOM_POOL) / 1024);
#if defined(__APPLE__)
    // The larger meadow and pine meshes use resident Metal storage.
    // Bound the combined landscape and room allocations independently
    // of the streamed terrain and render targets.
    return homeBytes + ROOM_POOL <= 20 * 1024 * 1024;
#else
    return homeBytes + ROOM_POOL <= 15000 * 1024;
#endif
}

bool prepareRoom(int area) {
    if (outside(area)) {
        current = NULL;
        return true;
    }
    if (current && current->area == area)
        return true;
    for (int i = 0; i < COUNT(pinned); ++i) {
        if (area == pinned[i]) {
            current = base + i;
            return true;
        }
    }
    // MRU at the front. Move only the descriptors, never the mesh.
    int i = 0;
    while (i < ROOM_SLOTS && rack[i].area != area)
        ++i;
    if (i == ROOM_SLOTS) {
        if (!carve(rack + --i, area, false))
            return false;
    } else
        stats.roomHit = 1;
    Mesh m = rack[i];
    memmove(rack + 1, rack, i * sizeof *rack);
    rack[0] = m;
    current = rack;
    return true;
}

#if defined(__APPLE__)
DFRoomShade dfActiveRoomShade(int area) {
    return current && current->area==area ? current->floor : (DFRoomShade){0};
}
#endif

void submitRoom(GLuint world, int area, const Frustum *f) {
    cameraUniforms(world, area);
#if defined(__APPLE__)
    // A balcony behind the eye can still shade a floor in front of it.
    if (appleDisplay.quality>=2 && dfInteriorInfo(area)) f=NULL;
#if defined(DF_REPLAY_AUDIT) && defined(DF_IOS_PORT)
    if (area==KITE_SEA && dfAllIslands) f=NULL;
#endif
#endif
    BindBuffer(GL_ARRAY_BUFFER, current->vertices);
    VertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(Vertex), 0);
    VertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(Vertex), (void *)12);
    if (current->indexed) {
        BindBuffer(GL_ELEMENT_ARRAY_BUFFER, current->order);
        for (int k = 0, parts = f && current->parts ? current->parts : 1; k < parts; k++) {
            int from = 0, to = current->count;
            if (parts > 1) { // Neighbors go in one draw
                while (k < parts && !inFrustum(f, current->bounds + k))
                    k++;
                if (k == parts)
                    break;
                from = current->start[k];
                while (k + 1 < parts && inFrustum(f, current->bounds + k + 1))
                    k++;
                to = current->start[k + 1];
            }
            if (to == from)
                continue;
            DrawElements(GL_TRIANGLES, to - from, GL_UNSIGNED_SHORT, (void *)(intptr_t)(from * sizeof(uint16_t)));
            ++stats.calls;
            stats.tris += (to - from) / 3;
        }
        // World horizons use CPU indices.
        BindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
    } else
        batch(0, current->count);
    ++stats.cells;
}

void freeRooms(void) {
    current = NULL;
    for (int i = 0; i < COUNT(base); i++)
        dispose(base + i);
    for (int i = 0; i < ROOM_SLOTS; i++)
        dispose(rack + i);
}
