// backs HEADER : mark the faces whose backs nobody can see.
//
// A sleeve is an open tube with an arm in it. Its inside is there, but there's
// nowhere to stand and look at it. So from a point just behind each face, look
// out in many directions. If the rest of the model is always in the way, the
// face only has to be drawn from the front. Those get BACK_HIDDEN added to
// their light. See drawModel in rig.c.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifndef GLIMPSE
#define GLIMPSE 5
#endif
enum { POINTS = 1024, FACES = 4096, LOOKS = 96, BACK_HIDDEN = 16 };
typedef struct { float x, y, z; } P;
typedef struct { int a, b, c, light; char paint[40]; } F;
static P point[POINTS];
static F face[FACES];
static int points, faces;

static P sub(P a, P b) { return (P){a.x - b.x, a.y - b.y, a.z - b.z}; }
static P cross(P a, P b) { return (P){a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
static float dot(P a, P b) { return a.x * b.x + a.y * b.y + a.z * b.z; }

static int blocked(P from, P way, int self) {
    for (int i = 0; i < faces; i++) {
        if (i == self)
            continue;
        P a = point[face[i].a], u = sub(point[face[i].b], a), v = sub(point[face[i].c], a);
        P h = cross(way, v);
        float det = dot(u, h);
        if (fabsf(det) < 1e-4f)
            continue;
        P s = sub(from, a);
        float p = dot(s, h) / det;
        if (p < 0 || p > 1)
            continue;
        P q = cross(s, u);
        float r = dot(way, q) / det;
        if (r >= 0 && p + r <= 1 && dot(v, q) / det > 0)
            return 1;
    }
    return 0;
}

static int hidden(int i) {
    P a = point[face[i].a], b = point[face[i].b], c = point[face[i].c], n = cross(sub(b, a), sub(c, a));
    float size = sqrtf(dot(n, n));
    if (size < 1e-6f)
        return 0;
    int looks = 0, seen = 0;
    n = (P){n.x / size, n.y / size, n.z / size};
    static const float spot[4][3] = {{.34f, .33f, .33f}, {.9f, .05f, .05f}, {.05f, .9f, .05f}, {.05f, .05f, .9f}};
    for (int k = 0; k < 4; k++) {
        const float *w = spot[k];
        P from = {w[0] * a.x + w[1] * b.x + w[2] * c.x - .25f * n.x, w[0] * a.y + w[1] * b.y + w[2] * c.y - .25f * n.y,
                  w[0] * a.z + w[1] * b.z + w[2] * c.z - .25f * n.z};
        for (int j = 0; j < LOOKS; j++) { // Evenly round a ball, then only the half behind
            float y = 1 - (2 * j + 1.f) / LOOKS, r = sqrtf(1 - y * y), t = 2.39996f * j;
            P way = {r * cosf(t), y, r * sinf(t)};
            if (dot(way, n) >= -.03f)
                continue;
            looks++;
            seen += !blocked(from, way, i);
        }
    }
    return seen * 100 <= looks * GLIMPSE;
}

int main(int n, char **v) {
    if (n != 2)
        return 2;
    FILE *in = fopen(v[1], "r");
    char temp[400], line[400];
    snprintf(temp, sizeof temp, "%s.backs", v[1]);
    FILE *out = in ? fopen(temp, "w") : NULL;
    if (!in || !out)
        return 1;
    int mode = 0, all = 0, kept = 0;
    while (fgets(line, sizeof line, in)) {
        if (strstr(line, "static const JointPoint "))
            mode = 1, points = 0;
        else if (strstr(line, "static const Facet "))
            mode = 2, faces = 0;
        else if (mode == 1 && line[0] == ' ') {
            P *p = point + points;
            if (points++ == POINTS || sscanf(line, " {%f,%f,%f", &p->x, &p->y, &p->z) != 3)
                return 3;
        } else if (mode == 2 && line[0] == ' ') {
            F *f = face + faces;
            if (faces++ == FACES || sscanf(line, " {%d,%d,%d,%39[^,],%d}", &f->a, &f->b, &f->c, f->paint, &f->light) != 5 ||
                f->light >= BACK_HIDDEN)
                return 4;
            continue;
        } else if (mode == 2 && line[0] == '}') {
            for (int i = 0; i < faces; i++) {
                int back = hidden(i);
                if (!back) { // Some were made inside out. Nobody could tell until now.
                    int b = face[i].b;
                    face[i].b = face[i].c, face[i].c = b;
                    back = hidden(i);
                    if (!back)
                        face[i].c = face[i].b, face[i].b = b;
                }
                kept += back;
                fprintf(out, "    {%d,%d,%d,%s,%d},\n", face[i].a, face[i].b, face[i].c, face[i].paint, face[i].light + BACK_HIDDEN * back);
            }
            all += faces;
            mode = 0;
        }
        fputs(line, out);
    }
    if (fclose(in) | fclose(out) || rename(temp, v[1]))
        return 5;
    printf("%s %d of %d faces only need a front\n", v[1], kept, all);
    return 0;
}
