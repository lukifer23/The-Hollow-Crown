#pragma once
#include <stdint.h>
#include <stdbool.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#define COUNT(a) ((int)(sizeof(a) / sizeof(*(a))))
#define PI 3.14159265f
#define DT (1.f / 60)
typedef unsigned Color;
typedef struct {
    float x, z;
} Point;
static inline float clamp(float x, float a, float b) {
    return x < a ? a : x > b ? b : x;
}
static inline float dist(float x, float z) {
    return sqrtf(x * x + z * z);
}
enum {
    A = 1,
    B = 2,
    X = 4,
    Y = 8,
    L = 16,
    R = 32,
    SPRINT = 64,
    SHOT = 128,
    UP = 256,
    DOWN = 512,
    LEFT = 1024,
    RIGHT = 2048,
    START = 4096,
    SELECT = 8192
};
typedef struct {
    float x, z, turn, tilt;
    unsigned held, hit;
} Cmd;
enum { TITLE, CREATE, PLAY, TALK, PAUSE, BOOK, OPTIONS, CHOICE, MAP, HELP };
enum { UI = 1, BELL, STEEL, CHIME, HURT, MAGIC, FOOT, ROAR, SPLASH, BIRD };
enum { FIELD = 0, VAULT = 1, INN = 2, HOME = 3 };
enum {
    KEEPER,
    SMITH,
    INNKEEPER,
    TRADER,
    SHEPHERD,
    PIP,
    SAGE,
    GUARD,
    HEALER,
    STRANGER,
    TRACK,
    TOWER,
    CHEST,
    DOOR,
    COTTAGE,
    FISH,
    HERB1,
    HERB2,
    HERB3,
    HERB4,
    GARDEN,
    SUN,
    MOON,
    STAR,
    NEST,
    EXIT,
    HEARTH,
    BED,
    RETURN,
    STORE,
    LEAVE,
    LOOM,
    BURROW,
    LANTERN,
    SITES
};
typedef struct {
    int area;
    float x, z;
    Color color;
    const char *name, *line;
} Site;
extern const Site sites[SITES];
typedef struct {
    float x, z, w, d, h;
    Color roof;
} House;
extern const House houses[];
extern const int nhouses;
typedef struct {
    float x, z, size;
    int kind;
} Tree;
extern Tree trees[500];
extern int ntree;
typedef struct {
    int flag, site;
    const char *goal;
} Task;
extern const Task arc[];
enum {
    HEARD = 1,
    ARMED = 2,
    PRINTS = 4,
    WOOD = 8,
    OPEN = 16,
    BOSS = 32,
    HATCH = 64,
    PAID = 128,
    FOUND = 256,
    DEED = 512,
    FAVOR = 1024,
    FORGED = 2048,
    COMPANION = 4096,
    DECOR = 8192,
    REED = 16384,
    BEACON = 32768
};
enum { SWORD = 11, BOW = 22, STAFF = 33 };
typedef struct {
    int id, damage;
    float reach;
    const char *name;
} Weapon;
extern const Weapon gear[3];
// Disk schema v1. Preserve field order and numeric IDs.
#define FIELDS(F)                                                                                  \
    F(area, 3)                                                                                     \
    F(coat, 2)                                                                                     \
    F(hp, 100) F(flags, 65535) F(weapon, 33) F(gold, 9999) F(herbs, 99) F(tea, 99) F(fish, 99)     \
        F(xp, 9999) F(clock, 51839) F(puzzle, 3) F(picked, 15) F(crop, 3601) F(stored, 99)         \
            F(catchWait, 1200)
#define SETS(F)                                                                                    \
    F(mode, 2)                                                                                     \
    F(guide, 1)                                                                                    \
    F(assist, 1) F(speed, 8) F(invert, 1) F(volume, 10) F(music, 10) F(effects, 10) F(res, 3)      \
        F(stats, 1)
#define INT(n, m) int n;
typedef struct {
    FIELDS(INT) float x, z, yaw;
} Save;
typedef struct {
    SETS(INT)
} Settings;
#undef INT
typedef struct {
    float x, z;
    int hp, wind, wait, flash, pulse;
} Enemy;
typedef struct {
    Save p;
    Settings opt;
    Enemy enemy[2];
    float face, pitch, y, vy, walk, energy, mana, dashX, dashZ, boltX, boltZ, fromX, fromZ;
    int page, row, slot, target, dialog, oldRow, attack, cool, dodge, invul, shield, attackId, beam,
        sound, notice, saved, tick, moving, save, quit;
    int slotState[3], slotLevel[3], slotArea[3];
    char msg[160];
} Game;
float ground(float x, float z);
float road(float z);
bool solid(int area, float x, float z, float r);
bool clear(int area, float x, float z, float u, float v);
void world(void);
void refreshSlots(Game *g);
void init(Game *g);
void resume(Game *g, Save s);
void step(Game *g, Cmd c);
void note(Game *g, const char *s);
void interact(Game *g, int i);
int nearest(Game *g);
const Task *goal(const Game *g);
const Weapon *weapon(int id);
int damage(Game *g, int id);
int load(int slot, Save *p);
bool writeSave(int slot, const Save *p);
bool storage(const char *dir);
bool options(Settings *s, bool put);
bool valid(const Save *p);
void finishSave(Game *g);
Point stick(float x, float z);
int ticks(double *acc, double dt);
