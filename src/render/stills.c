#include "gl.h"
#include "render.h"

// The tent, the garden beds and the barrow don't move, so there's no sense in
// sending them again sixty times a second. They stand on one shelf in graphics
// memory, in the order they were first seen. Neighbors go in a single draw.
enum { SHELF = 48 * 1024, SPANS = 64, AT_ONCE = 240 * 1024 }; // And no more than that in one frame
static struct {
    GLuint buffer;
    unsigned filled; // Which filling this is. An older Still has to be made again
    int used, runs;
    bool full;
    struct {
        int start, count;
    } run[SPANS];
} shelf = {.filled = 1};

static bool show(const Still *s) {
    if (!s->count)
        return true;
    if (shelf.runs && shelf.run[shelf.runs - 1].start + shelf.run[shelf.runs - 1].count == s->start)
        shelf.run[shelf.runs - 1].count += s->count;
    else if (shelf.runs == SPANS)
        return false;
    else {
        shelf.run[shelf.runs].start = s->start;
        shelf.run[shelf.runs++].count = s->count;
    }
    return true;
}

bool stillAgain(Still *s, unsigned look) {
    if (s->shelf == shelf.filled && s->look == look && show(s))
        return true;
    s->look = look;
    s->from = nv;
    return false;
}

// If there's no room it's drawn with everything that moves, and next frame the
// shelf is filled again with whatever's here now.
void stillKeep(Still *s) {
    if (!GenBuffers) // A test, with nothing to keep it in
        return;
    int n = nv - s->from;
    if (stats.stillBytes && stats.stillBytes + n * sizeof(Vertex) > AT_ONCE) { // The next one can wait a moment
        s->shelf = 0;
        return;
    }
    if (s->shelf != shelf.filled || s->room < n) {
        s->shelf = 0;
        if (shelf.used + n > SHELF) {
            shelf.full = true;
            return;
        }
        s->start = shelf.used;
        s->room = n;
        shelf.used += n;
    }
    s->count = n;
    s->shelf = shelf.filled;
    if (!shelf.buffer) {
        GenBuffers(1, &shelf.buffer);
        BindBuffer(GL_ARRAY_BUFFER, shelf.buffer);
        BufferData(GL_ARRAY_BUFFER, SHELF * sizeof(Vertex), NULL, GL_STATIC_DRAW);
    }
    BindBuffer(GL_ARRAY_BUFFER, shelf.buffer);
    BufferSubData(GL_ARRAY_BUFFER, s->start * sizeof(Vertex), n * sizeof(Vertex), verts + s->from);
    BindBuffer(GL_ARRAY_BUFFER, 0);
    stats.stillBytes += n * sizeof(Vertex);
    if (show(s))
        nv = s->from;
}

void clearStills(void) {
    shelf.runs = 0;
    if (!shelf.full)
        return;
    shelf.full = false;
    shelf.used = 0;
    shelf.filled++;
}

void drawStills(void) {
    if (!shelf.runs)
        return;
    BindBuffer(GL_ARRAY_BUFFER, shelf.buffer);
    VertexAttribPointer(0, 3, GL_FLOAT, 0, sizeof(Vertex), 0);
    VertexAttribPointer(1, 4, GL_UNSIGNED_BYTE, 1, sizeof(Vertex), (void *)12);
    for (int i = 0; i < shelf.runs; i++)
        batch(shelf.run[i].start, shelf.run[i].count);
}

void freeStills(void) {
    DeleteBuffers(1, &shelf.buffer);
    shelf.buffer = 0;
    shelf.used = shelf.runs = 0;
    shelf.full = false;
    shelf.filled++;
}
