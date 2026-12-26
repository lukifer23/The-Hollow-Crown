// Films every weapon in the traveler's hands: standing, walking, running, every
// swing and shot, guarding, dodging and changing over, pressed on real buttons.
//
//   WEAPONS=folder [ONLY=name] build/weapons --hidden --bench x.csv --width 640 --trace build/hunt.txt --frames 5
//
// There's one picture for each piece: from behind, from the side, from the front.
#include "humanoid.h"
#include "interface.h"
#include "expression.h"
#include "gl.h"
#include <SDL.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>

bool __real_frame(Game *g);
void __real_scene(Game *g);
void __real_skeleton(Rig *r, const Look *a, V feet, float angle, Pose p);
extern float lensScale;
bool sitting;
static float side;
enum { CELL = 240, ACROSS = 8, POSE_ROWS = 9 };
static unsigned char page[CELL * POSE_ROWS][CELL * ACROSS][4];

void __wrap_skeleton(Rig *r, const Look *a, V feet, float angle, Pose p) {
    __real_skeleton(r, a, feet, angle, p);
}
void __wrap_scene(Game *g) {
    __real_scene(g);
    if (!sitting)
        return;
    nv = printCount = 0;
    float y = surface(g->p.area, g->p.x, g->p.z) + g->y;
    traveler(g, (V){g->p.x, y, g->p.z}, g->face);
    lensScale = 1;
    yaw = g->p.yaw + side, pitch = .16f;
    eye = (V){g->p.x - 3.3f * sinf(yaw), y + 1.55f, g->p.z - 3.3f * cosf(yaw)};
}
static void keep(int cell, int row) {
    static unsigned char ink[480][640][4];
    ReadPixels(0, 0, 640, 480, GL_RGBA, GL_UNSIGNED_BYTE, ink);
    for (int j = 0; j < CELL; j++)
        for (int i = 0; i < CELL; i++)
            memcpy(page[row * CELL + j][cell * CELL + i], ink[479 - 2 * j][80 + 2 * i], 4);
}
static void print(const char *name, int part) {
    char path[300];
    snprintf(path, sizeof path, "%s/%s-%d.bmp", getenv("WEAPONS"), name, part);
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormatFrom(page, CELL * ACROSS, CELL * POSE_ROWS, 32, sizeof page[0], SDL_PIXELFORMAT_RGBA32);
    SDL_SaveBMP(s, path);
    SDL_FreeSurface(s);
    memset(page, 40, sizeof page);
}
typedef struct {
    const char *name;
    int weapon, from, every; // First tick to film, and how often
    struct {
        int ticks;
        float ahead, across;
        unsigned held;
    } press[8];
} Piece;
static const Piece pieces[] = {
#define EACH(n, w)                                                                              \
    {n "-stand", w, 60, 14, {{400, 0, 0, 0}}}, {n "-walk", w, 60, 4, {{200, .45f, 0, 0}}},                     \
        {n "-run", w, 60, 3, {{200, 1, 0, SPRINT}}},                                            \
        {n "-stop", w, 60, 3, {{64, 1, 0, SPRINT}, {200, 0, 0, 0}}},                                     \
        {n "-turn", w, 60, 3, {{64, 1, 0, SPRINT}, {200, -1, 0, SPRINT}}},                      \
        {n "-dodge", w, 38, 2, {{40, 0, 0, 0}, {1, 1, 0, B}, {80, 1, 0, 0}}},                            \
        {n "-guard", w, 38, 3, {{40, 0, 0, 0}, {50, 0, 0, L}, {80, 0, 0, 0}}},                                    \
        {n "-attack", w, 38, 3, {{40, 0, 0, 0}, {1, 0, 0, X}, {19, 0, 0, 0}, {1, 0, 0, X}, {17, 0, 0, 0}, {1, 0, 0, X}, {90, 0, 0, 0}}}, \
        {n "-shot", w, 38, 2, {{40, 0, 0, 0}, {3, 0, 0, SHOT}, {120, 0, 0, 0}}},                            \
        {n "-change", w, 38, 2, {{40, 0, 0, 0}, {1, 0, 0, RIGHT}, {90, 0, 0, 0}}}
    EACH("sword", SWORD), EACH("bow", BOW), EACH("staff", STAFF), EACH("maul", MAUL),
    {"long-shot", SWORD, 38, 3, {{40, 0, 0, 0}, {60, 0, 0, L | SHOT}, {90, 0, 0, 0}}},
    {"spark", SWORD, 38, 2, {{40, 0, 0, 0}, {3, 0, 0, R}, {90, 0, 0, 0}}},
    {"run-cut", SWORD, 60, 2, {{64, 1, 0, SPRINT}, {1, 1, 0, SPRINT | X}, {90, 1, 0, SPRINT}}},
    {"run-shot", SWORD, 60, 2, {{64, 1, 0, SPRINT}, {3, 1, 0, SPRINT | SHOT}, {90, 1, 0, SPRINT}}},
};
static void act(const Piece *a) {
    static Game g;
    g = (Game){.opt = {.mode = 1, .res = 2, .steady = true, .assist = 1}};
    resume(&g, (Save){.area = TRAINING, .flags = ARMED | BOSS | HATCH | PAID | DEED, .hp = 100, .z = -7.5f, .xp = 900,
                      .weapon = a->weapon, .outfit = 0, .arms = 0xff, .march = MARCH_BITS});
    g.page = PLAY;
    sitting = true;
    int part = 0, press = 0, left = a->press[0].ticks, cell = 0;
    memset(page, 40, sizeof page);
    for (int t = 0; part < 1; t++) {
        for (int i = 0; i < ENCOUNTERS; i++)
            g.enemy[i].hp = 0;
        bool first = left == a->press[press].ticks;
        Cmd c = {.z = a->press[press].ahead, .x = a->press[press].across, .held = a->press[press].held,
                 .hit = first ? a->press[press].held & ~SPRINT : 0};
        step(&g, c);
        g.energy = 100, g.mana = 100;
        if (!--left && press + 1 < COUNT(a->press) && a->press[press + 1].ticks)
            left = a->press[++press].ticks;
        if (t < a->from || (t - a->from) % a->every)
            continue;
        static const float views[] = {0, PI / 2, PI - .5f};
        for (int k = 0; k < 3; k++) {
            side = views[k];
            __real_frame(&g);
            keep(cell % ACROSS, cell / ACROSS * 3 + k);
        }
        if (++cell == ACROSS * POSE_ROWS / 3)
            print(a->name, part++), cell = 0;
    }
    sitting = false;
}
bool __wrap_frame(Game *g) {
    const char *only = getenv("ONLY");
    if (!getenv("WEAPONS"))
        return __real_frame(g);
    for (int i = 0; i < COUNT(pieces); i++)
        if (!only || strstr(pieces[i].name, only))
            act(pieces + i);
    exit(0);
}
