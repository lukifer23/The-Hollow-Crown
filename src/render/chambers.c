#include "gl.h"
#include <string.h>

// The original village and its practice rooms are frequently revisited.
// Keep the four connected Watch interiors warm too. Everything deeper
// competes for the same four slots, however far the kingdom grows.
static const int pinned[] = {VAULT,      INN,         HOME,         TRAINING,  KITE_SEA,
                             GREAT_HALL, SCRIPTORIUM, SHIELD_FORGE, WATCH_MESS};
typedef struct {
    GLuint vertices, order;
    int area, count, bytes;
    bool indexed;
} Mesh;

static Mesh base[COUNT(pinned)], rack[ROOM_SLOTS];
static Mesh *current;
static int homeBytes, looseBytes;

static bool carve(Mesh *m, int area, bool fixed) {
    // Reuse bounded scratch across startup and entries. All faces retain
    // their exact positions, colors and order with 16-bit local indices.
    static Vertex packed[UINT16_MAX];
    static uint16_t order[COUNT(verts)];
    Uint64 start = SDL_GetPerformanceCounter();
    nv = 0;
    room(area);
    int n = packRoom(verts, nv, packed, order);
    bool indexed = n && n * sizeof(Vertex) + nv * sizeof(uint16_t) < nv * sizeof(Vertex);
    int triangleBytes = (indexed ? n : nv) * sizeof(Vertex);
    int elementBytes = indexed ? nv * sizeof(uint16_t) : 0;
    int bytes = triangleBytes + elementBytes;
    if (!bytes || (!fixed && bytes > ROOM_LIMIT)) {
        fprintf(stderr, "Room %d needs %d geometry bytes\n", area, bytes);
        return false;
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
        stats.roomDrop = m->area != 0;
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
            (homeBytes + ROOM_LIMIT * ROOM_SLOTS) / 1024);
    return homeBytes + ROOM_LIMIT * ROOM_SLOTS <= 15000 * 1024;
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

void submitRoom(GLuint world, int area) {
    cameraUniforms(world, area);
    BindBuffer(GL_ARRAY_BUFFER, current->vertices);
    VertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(Vertex), 0);
    VertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(Vertex), (void *)12);
    if (current->indexed) {
        BindBuffer(GL_ELEMENT_ARRAY_BUFFER, current->order);
        DrawElements(GL_TRIANGLES, current->count, GL_UNSIGNED_SHORT, NULL);
        // World horizons use CPU indices.
        BindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
        ++stats.calls;
        stats.tris += current->count / 3;
    } else
        batch(0, current->count);
    ++stats.cells;
}

static void dispose(Mesh *m) {
    DeleteBuffers(1, &m->vertices);
    DeleteBuffers(1, &m->order);
    *m = (Mesh){0};
}
void freeRooms(void) {
    current = NULL;
    for (int i = 0; i < COUNT(base); i++)
        dispose(base + i);
    for (int i = 0; i < ROOM_SLOTS; i++)
        dispose(rack + i);
}
