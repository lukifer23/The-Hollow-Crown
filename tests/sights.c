// Stands a camera anywhere in the valley and takes a picture, to see how places look.
//
//   SIGHTS="name area x y z yaw pitch clock;..." OUT=folder build/sights --hidden --bench x.csv --width 640 --trace build/hunt.txt --frames 5
#include "expression.h"
#include "dungeon.h"
#include "news.h"
#include "gl.h"
#include "conversations.h"
#include <SDL.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>

bool __real_frame(Game *g);
void __real_scene(Game *g);
static bool placed;
static V where;
static float toward, tipped;
static const Save everywhere = {.news = {~0u, ~0u, (1u << (NEWS_LAST - 64)) - 1}, .pot = 63 << STAR_JAM, .show = BEEN_TO_SHOW | 6u << RED_RIBBONS | 3u << JUDGES_PLEASED, .showbook = RED_RIBBON << BEST_RIBBON, .tackle = MET_FATHOM | OWNS_FLOAT, // Ten fish, all of them small
                                .shoal = {4 | 30 << 7 | 14 << 14 | 20 << 21, 18 | 22 << 7 | 10 << 14 | 10 << 21, 12 | 12 << 7}, .cottage = 127, .company = 7 | 63 * DID_FAVOR, .club = IN_CLUB | 15u << CLUB_MARKS | 15u << (CLUB_MARKS + 7) | 15u << (CLUB_MARKS + 14), .homes = 63 | ALL_KITTENS | MET_TIBB | CATS_HOME, .z = -27, .hp = 100, .area = FIELD, .gold = 2000, .xp = 900, .flags = ARMED | BOSS | HATCH | PAID | DEED, .puzzle = 3, .weapon = SWORD,
                                .knock = ENTERED_BOUGH | MET_JOSS, .frost = FROST_KNOWN, .crypt = CRYPT_BITS, .briar = BRIAR_BITS, .wild = WILD_BITS, .court = COURT_BITS,
                                .inn = INN_OPENED | (CELLAR_HOARD * 2 - READ_CELLAR) | (HIRED_FIG * 2 - 1),
                                .hold = HOLD_BITS, .march = MARCH_BITS, .marchSites = MARCH_SIGHTS, .choir = (CHOIR_BITS & ~BELL_CHOSEN) | BELL_HOME, .ember = EMBER_BITS & ~SEAM_TODAY, .deep = DEEP_BITS,
                                .coast = COAST_BITS, .city = CITY_BITS, .table = TABLE_BITS & ~RETURNED_HOURS, .skies = 0x1ff, .pets = 15u * MET_PET | 4u << BOND | 4u << (BOND + 3) | 4u << (BOND + 6) | 3u << LESSONS, .heardTunes = {~0u, (1u << (THEMES - 32)) - 1}, .bells = 1, .calls = 4095, .visits = TOAST_SHARE - 1, .sunrises = 1, .frames = FRAMES_BITS, .arms = SAW_CELLAR | MET_VELVET | 0xff, .oddities = ODD_BITS, .keeping = 0xffffff | 7u * SET_SHOWN, .snow = MET_YARA | WOKE_RIME | RANG_GONG, .suns = SUNS_ALL, .isles = LOOKED_UP * 2 - 1, .gully = (GULLY_BITS & ~(HAD_SUPPER | 7 * GAVE_BACK)) | BORROWED * GAVE_BACK,
                                .wildLife = {WILLOWS_DISTRICT | ACTION_NOTED, GREYWATER | ACTION_NOTED, WHITE_SPINE | ACTION_NOTED, ROOT_EDGE | ACTION_NOTED,
                                             BOUGH_PATHS | ACTION_NOTED, EMBER_TOWN | ACTION_NOTED, SHINING_SHORE | ACTION_NOTED, CAPITAL_STREETS | ACTION_NOTED}};

void __wrap_scene(Game *g) {
    __real_scene(g);
    if (placed)
        eye = where, yaw = toward, pitch = tipped;
}
bool __wrap_frame(Game *g) {
    char *list = strdup(getenv("SIGHTS"));
    for (char *s = strtok(list, ";"); s; s = strtok(NULL, ";")) {
        char name[40], path[300];
        int area, clock;
        float y;
        assert(sscanf(s, "%39s %d %f %f %f %f %f %d", name, &area, &where.x, &y, &where.z, &toward, &tipped, &clock) == 8);
        Save p = everywhere;
        p.area = area, p.x = where.x - 1.2f * sinf(toward), p.z = where.z - 1.2f * cosf(toward), p.yaw = toward, p.clock = clock;
        static Game h;
        h = (Game){.p = p, .opt = {.mode = 1, .res = 2, .steady = true}};
        resume(&h, h.p);
        h.p.x = p.x, h.p.z = p.z;
        where.y = surface(area, where.x, where.z) + y;
        placed = true;
        unsigned worst = 0;
        for (int t = 0; t < 12; t++) {
            h.page = PLAY, h.tick = h.poseTime = 400 + t;
            __real_frame(&h);
        }
        placed = false;
        (void)worst;
        static unsigned char ink[640 * 480 * 4];
        ReadPixels(0, 0, 640, 480, GL_RGBA, GL_UNSIGNED_BYTE, ink);
        SDL_Surface *b = SDL_CreateRGBSurfaceWithFormat(0, 640, 480, 32, SDL_PIXELFORMAT_RGBA32);
        for (int j = 0; j < 480; j++)
            memcpy((char *)b->pixels + 2560 * j, ink + 2560 * (479 - j), 2560);
        snprintf(path, sizeof path, "%s/%s.bmp", getenv("OUT"), name);
        SDL_SaveBMP(b, path);
        SDL_FreeSurface(b);
    }
    (void)g;
    exit(0);
}
