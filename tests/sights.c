#include "catalogues.h"
#include "charge.h"
#include "rig.h"
// Stands a camera anywhere in the valley and takes a picture, to see how places look.
//
//   SIGHTS="name area x y z yaw pitch clock;..." OUT=folder build/sights --hidden --bench x.csv --width 640 --trace build/hunt.txt --frames 5
#include "expression.h"
#include "dungeon.h"
#include "news.h"
#include "gl.h"
#include "conversations.h"
#include "longnames.h"
#include <SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool __real_frame(Game *g);
void __real_scene(Game *g);
static bool placed;
static V where;
static float toward, tipped;
static const Save everywhere = {.spied = (1u << OUTINGS) - 1, .second = 0x1ffff, .news = TEST_NEWS, .pot = 63 << STAR_JAM, .show = BEEN_TO_SHOW | 6u << RED_RIBBONS | 3u << JUDGES_PLEASED, .showbook = RED_RIBBON << BEST_RIBBON, .tackle = MET_FATHOM | OWNS_FLOAT, // Ten fish, all of them small
                                .shoal = {4 | 30 << 7 | 14 << 14 | 20 << 21, 18 | 22 << 7 | 10 << 14 | 10 << 21, 12 | 12 << 7}, .cottage = 127, .company = 7 | 63 * DID_FAVOR, .club = IN_CLUB | 15u << CLUB_MARKS | 15u << (CLUB_MARKS + 7) | 15u << (CLUB_MARKS + 14), .homes = 63 | ALL_KITTENS | MET_TIBB | CATS_HOME, .z = -27, .hp = 100, .area = FIELD, .gold = 2000, .xp = 900, .flags = ARMED | BOSS | HATCH | PAID | DEED, .puzzle = 3, .weapon = SWORD,
                                .knock = ENTERED_BOUGH | MET_JOSS, .frost = FROST_KNOWN, .crypt = CRYPT_BITS, .briar = BRIAR_BITS, .wild = WILD_BITS, .court = COURT_BITS,
                                .inn = INN_OPENED | (CELLAR_HOARD * 2 - READ_CELLAR) | (HIRED_FIG * 2 - 1),
                                .hold = HOLD_BITS, .march = MARCH_BITS, .marchSites = MARCH_SIGHTS, .choir = (CHOIR_BITS & ~BELL_CHOSEN) | BELL_HOME, .ember = EMBER_BITS & ~SEAM_TODAY, .deep = DEEP_BITS,
                                .coast = COAST_BITS, .city = CITY_BITS, .table = TABLE_BITS & ~RETURNED_HOURS, .skies = 0x1ff, .pets = 15u * MET_PET | 4u << BOND | 4u << (BOND + 3) | 4u << (BOND + 6) | 3u << LESSONS, .heardTunes = TEST_TUNES, .bells = 1, .calls = 4095, .visits = TOAST_SHARE - 1, .sunrises = 1, .frames = FRAMES_BITS, .arms = SAW_CELLAR | MET_VELVET | 0xff, .oddities = ODD_BITS, .keeping = 0xffffff | 7u * SET_SHOWN, .snow = MET_YARA | WOKE_RIME | RANG_GONG, .suns = SUNS_ALL, .isles = LOOKED_UP * 2 - 1, .teapot = FIFTH_UP * 2 - 1, .gully = (GULLY_BITS & ~(HAD_SUPPER | 7 * GAVE_BACK)) | BORROWED * GAVE_BACK,
                                .wildLife = {WILLOWS_DISTRICT | ACTION_NOTED, GREYWATER | ACTION_NOTED, WHITE_SPINE | ACTION_NOTED, ROOT_EDGE | ACTION_NOTED,
                                             BOUGH_PATHS | ACTION_NOTED, EMBER_TOWN | ACTION_NOTED, SHINING_SHORE | ACTION_NOTED, CAPITAL_STREETS | ACTION_NOTED}};

// Faces turned away from the game's own camera aren't drawn. Turned away from
// this one is what matters here.
void __real_drawModel(const Rig *r, const Model *m);
void __wrap_drawModel(const Rig *r, const Model *m) {
    const V own = eye;
    if (placed)
        eye = where;
    __real_drawModel(r, m);
    eye = own;
}
void __wrap_scene(Game *g) {
    __real_scene(g);
    if (placed)
        eye = where, yaw = toward, pitch = tipped;
}
// ARM release builds can define NDEBUG. Parsing a camera must run in
// every build, including the diagnostic linked with the handheld renderer.
static void checkedView(bool valid) {
    if (!valid) {
        fprintf(stderr, "Invalid camera or conversation.\n");
        exit(2);
    }
}
static void picture(const char *name) {
    static unsigned char ink[640 * 480 * 4];
    char path[300];
    ReadPixels(0, 0, 640, 480, GL_RGBA, GL_UNSIGNED_BYTE, ink);
    SDL_Surface *b = SDL_CreateRGBSurfaceWithFormat(0, 640, 480, 32, SDL_PIXELFORMAT_RGBA32);
    for (int j = 0; j < 480; j++)
        memcpy((char *)b->pixels + 2560 * j, ink + 2560 * (479 - j), 2560);
    snprintf(path, sizeof path, "%s/%s.bmp", getenv("OUT"), name);
    if (SDL_SaveBMP(b, path) < 0) {
        fprintf(stderr, "Could not save %s. %s\n", path, SDL_GetError());
        exit(1);
    }
    SDL_FreeSurface(b);
}
// WALK="name area x z yaw push run side far high;..." goes for a walk with a dog and a bird along, and takes eight pictures of it
static void walkAbout(char *list) {
    for (char *s = strtok(list, ";"); s; s = strtok(NULL, ";")) {
        char name[40], shot[60];
        int area, run;
        float x, z, face, push, side, far, high;
        checkedView(sscanf(s, "%39s %d %f %f %f %f %d %f %f %f", name, &area, &x, &z, &face, &push, &run, &side, &far, &high) == 10);
        Save p = everywhere;
        p.area = area, p.x = x, p.z = z, p.yaw = face, p.clock = 18000, p.pets |= WALKIES | ON_SHOULDER;
        if (getenv("ARM")) { // What's in your hand: 11 a sword, 22 a bow, 33 a staff, 44 the maul. And nobody else in the way
            p.weapon = atoi(getenv("ARM"));
            p.pets &= ~(unsigned)(WALKIES | ON_SHOULDER);
        }
        static Game h;
        h = (Game){.p = p, .opt = {.mode = 1, .res = 2, .steady = true}};
        resume(&h, h.p);
        h.p.x = x, h.p.z = z, h.p.yaw = h.face = face, h.page = PLAY;
        for (int t = 0; t < 150 + 8 * 5; t++) {
            h.notice = 0;
            step(&h, (Cmd){.z = push, .held = run ? SPRINT : 0, .hit = (run && !t ? SPRINT : 0) | (getenv("BLOW") && t >= 100 && t % 50 == 0 ? X : 0)});
            if (t % 2)
                continue;
            float cx = *name == 'd' ? h.pets.dog.x : h.p.x, cz = *name == 'd' ? h.pets.dog.z : h.p.z; // A name with a d is about the dog
            where = (V){cx + far * sinf(face + side), surface(area, cx, cz) + high, cz + far * cosf(face + side)};
            toward = face + side + PI, tipped = atan2f(high - .8f, far), placed = true;
            __real_frame(&h);
            placed = false;
            if (t >= 150 && (t - 150) % 5 < 2) {
                snprintf(shot, sizeof shot, "%s%d", name, (t - 150) / 5);
                picture(shot);
            }
        }
        fprintf(stderr, "%s went %.1f m, dog's pace %.2f\n", name, dist(h.p.x - x, h.p.z - z), h.pets.dog.pace);
    }
}
// PET="name pet spot mood side far high ticks;..." is Stellum (0) or Claude (1) on a perch or a spot at home, from any side
static void atHome(char *list) {
    for (char *s = strtok(list, ";"); s; s = strtok(NULL, ";")) {
        char name[40];
        int pet, spot, mood, ticks;
        float side, far, high;
        checkedView(sscanf(s, "%39s %d %d %d %f %f %f %d", name, &pet, &spot, &mood, &side, &far, &high, &ticks) == 8);
        Save p = everywhere;
        p.area = BIG_ROOM, p.x = 3, p.z = 3, p.clock = 18000, p.pets &= ~(unsigned)(WALKIES | ON_SHOULDER);
        static Game h;
        h = (Game){.p = p, .opt = {.mode = 1, .res = 2, .steady = true}};
        resume(&h, h.p);
        h.page = PLAY;
        const PetSpot *q = (pet ? claudeSpots : stellumPerches) + spot;
        for (int t = 0; t < 40; t++) {
            if (pet)
                h.pets.cat.x = q->x, h.pets.cat.y = q->y, h.pets.cat.z = q->z, h.pets.cat.yaw = q->yaw, h.pets.cat.spot = spot, h.pets.cat.mood = mood;
            else
                h.pets.bird.perch = spot, h.pets.bird.was = (spot + 1) % STELLUM_PERCHES, h.pets.bird.mood = mood, h.pets.bird.flying = ticks;
            where = (V){q->x + far * sinf(q->yaw + side), q->y + high + .2f, q->z + far * cosf(q->yaw + side)};
            toward = q->yaw + side + PI, tipped = atan2f(high, far), placed = true;
            h.notice = 0, h.tick = h.poseTime = 400 + t;
            __real_frame(&h);
            placed = false;
        }
        picture(name);
    }
}
// TWO="who" sits down at all six good places with Juniper (0), Hollis (1) or Perrin (2), and goes round each for a look
static void forTwo(int who) {
    static const unsigned lodger[NEWCOMERS] = {1, 2, 3};
    for (int k = 0; k < TWO_PLACES; k++)
        for (int shot = 0; shot < 3; shot++) {
            const Site *s = sites + TWO_PLACE + k;
            Save p = everywhere;
            p.area = s->area, p.clock = 18000, p.together = ALONG;
            p.company = 7 | 63 * DID_FAVOR | lodger[who] * PARTNER | ALL_READY | MOVED_IN;
            float a = getenv("FROM") ? atof(getenv("FROM")) : 2.4f;
            for (int i = 0; i < 24; i++, a += .26f)
                if (!solid(s->area, s->x + 1.3f * sinf(a), s->z + 1.3f * cosf(a), .35f))
                    break;
            p.x = s->x + 1.3f * sinf(a), p.z = s->z + 1.3f * cosf(a), p.yaw = a + PI;
            static Game h;
            h = (Game){.p = p, .opt = {.mode = 1, .res = 2, .steady = true}};
            resume(&h, h.p);
            for (int t = 0; t < 90; t++)
                step(&h, (Cmd){.hit = shot && t == 60 ? A : 0});
            h.notice = 0;
            if (shot == 2)
                where = (V){s->x + 5 * sinf(a + 1.2f), surface(s->area, s->x, s->z) + 2.4f, s->z + 5 * cosf(a + 1.2f)}, toward = a + 1.2f + PI, tipped = .3f, placed = true;
            for (int t = 0; t < 20; t++)
                __real_frame(&h);
            placed = false;
            char name[20];
            snprintf(name, sizeof name, "%d%d", k, shot);
            picture(name);
        }
}
// LAKE="name bits area x z yaw what n clock ex ey ez yaw pitch;..." is Osier with those bits, with "row", "page" n of everybody coming home,
// "stick" n ticks in the air, "talk" to site n, "weave" n rods in, or "walk". The camera is only moved if there's an ey.
static void toOsier(char *list) {
    for (char *s = strtok(list, ";"); s; s = strtok(NULL, ";")) {
        char name[40], what[20];
        int area, n, clock;
        unsigned bits;
        float x, z, face, ex, ey, ez, ew, ep;
        checkedView(sscanf(s, "%39s %x %d %f %f %f %19s %d %d %f %f %f %f %f", name, &bits, &area, &x, &z, &face, what, &n, &clock, &ex, &ey, &ez, &ew, &ep) == 14);
        Save p = everywhere;
        p.lake = bits, p.area = area, p.x = x, p.z = z, p.yaw = face, p.clock = clock;
        static Game h;
        h = (Game){.p = p, .opt = {.mode = 1, .res = 2, .steady = true}};
        resume(&h, h.p);
        h.p.x = x, h.p.z = z, h.p.yaw = h.face = face, h.page = PLAY;
        if (!strcmp(what, "row")) {
            h.osier.aboard = true, h.osier.x = x, h.osier.z = z, h.osier.yaw = face;
            for (int t = 0; t < n; t++)
                step(&h, (Cmd){.z = 1});
        } else if (!strcmp(what, "page"))
            h.page = TALK, h.dialog = WISH_BOARD, h.osier.page = n, h.osier.turning = 200, snprintf(h.msg, sizeof h.msg, "%s", homecomingLine(n)), h.speaking = 400;
        else if (!strcmp(what, "talk"))
            interact(&h, n), h.speaking = 400;
        else if (!strcmp(what, "stick"))
            h.osier.thrown = n;
        else if (!strcmp(what, "weave")) {
            osierVisit(&h, LAKE_AGAIN);
            while (n--)
                osierVisit(&h, WILLOW_ROD + h.osier.weave[h.osier.at]);
            h.notice = 0;
        }
        h.tick = 400;
        for (int t = 0; t < 40; t++) {
            h.poseTime = 400 + t;
            where = (V){ex, ey, ez}, toward = ew, tipped = ep, placed = ey != 0;
            __real_frame(&h);
            placed = false;
        }
        picture(name);
    }
}
// POT="name bits area x z yaw what n ex ey ez yaw pitch;..." is the Flying Teapot. "map" is a map, "book" n a chapter, "hat" wears it, "talk" n a site
// SEA is the same again for the Sea That Fell Up
static void atTheTeapot(char *list, bool sea) {
    for (char *s = strtok(list, ";"); s; s = strtok(NULL, ";")) {
        char name[40], what[20];
        int area, n;
        unsigned bits;
        float x, z, face, ex, ey, ez, ew, ep;
        checkedView(sscanf(s, "%39s %x %d %f %f %f %19s %d %f %f %f %f %f", name, &bits, &area, &x, &z, &face, what, &n, &ex, &ey, &ez, &ew, &ep) == 13);
        Save p = everywhere;
        p.teapot = sea ? FIFTH_UP * 2 - 1 : bits, p.wave = area >= DAWDLE ? (SAW_HIGH_TIDE * 2 - 1) | FOUND_SIXTH | SIXTH_UP : sea ? bits : 0, p.playtime = area >= TOPSY ? (IN_LINE * 2 - 1) | FOUND_SEVENTH | SEVENTH_UP : area >= DAWDLE ? bits : 0, p.topsy = area >= UM ? (SAW_TOPSIDE * 2 - 1) | FOUND_EIGHTH | EIGHTH_UP : area >= TOPSY ? bits : 0, p.um = area >= UM ? bits : 0, p.skyful = 0, p.area = area, p.x = x, p.z = z, p.yaw = face, p.clock = outside(area) ? 43200 : 21600;
        wearFinery(&p, area >= UM ? PROPELLER_CAP : area >= TOPSY ? HEAD_BOOT : area >= DAWDLE ? PAPER_CROWN : sea ? BROLLY_HAT : COZY_HAT, true);
        const bool finale = bits >> 24; // 1000000 and up is p->skyful, with everything before it done
        if (finale) {
            p.teapot = FIFTH_UP * 2 - 1, p.wave = (SAW_HIGH_TIDE * 2 - 1) | FOUND_SIXTH | SIXTH_UP, p.playtime = (IN_LINE * 2 - 1) | FOUND_SEVENTH | SEVENTH_UP;
            if (!strcmp(what, "supper")) // Everybody on the outing has been found
                p.heard[2] = ((1u << OUTING) - 1) << (OUT_BIT - 64);
            p.topsy = (SAW_TOPSIDE * 2 - 1) | FOUND_EIGHTH | EIGHTH_UP, p.um = (SAW_CUPBOARD * 2 - 1) | FOUND_NINTH | NINTH_UP, p.skyful = bits & SKYFUL_BITS;
            if (p.skyful & DREW_US)
                packUs(&p, (const signed char[US_STARS]){21, 11, 22, 24, 15, 25, 45, 41, 31}, 14);
            if (area == FIELD)
                p.clock = 18 * DAY_TICKS / 24;
            wearFinery(&p, STARRY_CAP, true);
        }
        static Game h;
        h = (Game){.p = p, .opt = {.mode = 1, .res = 2, .steady = true}};
        resume(&h, h.p);
        h.p = p, h.face = face, h.page = PLAY, h.notice = 0;
        if (!strcmp(what, "map"))
            h.page = MAP;
        else if (!strcmp(what, "hide"))
            h.skyful.hiding = n, h.skyful.grace = 0;
        else if (!strcmp(what, "rise"))
            h.skyful.rising = n;
        else if (!strcmp(what, "seen"))
            h.skyful.seen = 200, h.skyful.stone = n;
        else if (!strcmp(what, "stars"))
            h.page = STAR_PAGE, h.skyful.placed = n, h.skyful.cell = 47, h.skyful.name = 14, memcpy(h.skyful.at, (const signed char[US_STARS]){21, 11, 22, 24, 15, 25, 45, 41, 31}, US_STARS);
        else if (!strcmp(what, "pretty"))
            openFinery(&h, true), h.row = n;
        else if (!strcmp(what, "book"))
            h.page = BOOK, h.row = n;
        else if (!strcmp(what, "recap"))
            h.page = RECAP, h.row = n;
        else if (!strcmp(what, "talk"))
            interact(&h, n), h.speaking = 400;
        h.tick = 400;
        for (int t = 0; t < 40; t++) {
            h.poseTime = 400 + t;
            if (area == HALFWAY)
                teapotTick(&h);
            where = (V){ex, ey, ez}, toward = ew, tipped = ep, placed = ey != 0;
            __real_frame(&h);
            placed = false;
        }
        picture(name);
    }
}
// HILL="name hop x z yaw what n clock ex ey ez yaw pitch;..." is Hop Hill with those lessons done. "fly" n is that far into lesson one, "fetch" n and "puff" n
// are a moment later, "tall" n is the measuring post (1 for big), "talk" n a site, "road" n goes for a walk in that place, "friends" is her page.
// POST="..." is the same again for the old post roads, with p->post, and n a place or a site
static void onTheRoad(char *list) {
    for (char *s = strtok(list, ";"); s; s = strtok(NULL, ";")) {
        char name[40], what[20];
        int n, clock;
        unsigned bits;
        float x, z, face, ex, ey, ez, ew, ep;
        checkedView(sscanf(s, "%39s %x %f %f %f %19s %d %d %f %f %f %f %f", name, &bits, &x, &z, &face, what, &n, &clock, &ex, &ey, &ez, &ew, &ep) == 13);
        Save p = everywhere;
        p.hop = SAW_HILL | MET_BILLOW | EVERY_CLOCK | EVERY_FIND | EVERY_HILL_LAMP | STOOD_TALL, p.post = bits, p.warm = p.kinds = p.winds = p.peak = 0;
        p.area = !strcmp(what, "road") || !strcmp(what, "puff") || !strcmp(what, "end") ? OLD_ROAD : SORTING_ROOM, p.x = x, p.z = z, p.yaw = face, p.clock = clock;
        p.flags |= COMPANION, p.resting = 0;
        static Game h;
        h = (Game){.p = p, .opt = {.mode = 1, .res = 2, .steady = true}};
        resume(&h, h.p);
        h.p.x = x, h.p.z = z, h.p.yaw = h.face = face, h.page = PLAY;
        for (int t = 0; t < 40; t++)
            step(&h, (Cmd){0});
        if (!strcmp(what, "talk") || !strcmp(what, "end"))
            interact(&h, n), h.speaking = 400, h.post.joining = h.post.answer = 0;
        else if (!strcmp(what, "sort"))
            interact(&h, SORT_TABLE), h.post.letter = n, h.post.hole = 2, h.post.sorted = (1u << n) - 1;
        else if (!strcmp(what, "puff")) {
            interact(&h, POST_LAMP + n);
            for (int t = 0; t < 20; t++)
                step(&h, (Cmd){0});
        }
        h.notice = 0;
        for (int i = 0; i < 12; i++)
            __real_frame(&h);
        where = (V){ex, ey, ez}, toward = ew, tipped = ep, placed = ey != 0;
        __real_frame(&h);
        placed = false;
        picture(name);
    }
}
// SIX="..." is six kinds of dragon, with p->kinds. "watch" n is ten times who, and which act. "talk" n counts from KIND_SIT. u is how far through
static void withSix(char *list) {
    for (char *s = strtok(list, ";"); s; s = strtok(NULL, ";")) {
        char name[40], what[20];
        int n, clock, area;
        unsigned bits;
        float x, z, face, u, ex, ey, ez, ew, ep;
        checkedView(sscanf(s, "%39s %x %d %f %f %f %19s %d %d %f %f %f %f %f %f", name, &bits, &area, &x, &z, &face, what, &n, &clock, &u, &ex, &ey, &ez, &ew, &ep) == 15);
        Save p = everywhere;
        p.kinds = bits, p.area = area, p.x = x, p.z = z, p.yaw = face, p.clock = clock, p.sunrises = 1;
        p.flags |= COMPANION, p.resting = 0;
        static Game h;
        h = (Game){.p = p, .opt = {.mode = 1, .res = 2, .steady = true}};
        resume(&h, h.p);
        h.p.x = x, h.p.z = z, h.p.yaw = h.face = face, h.page = PLAY;
        for (int t = 0; t < 40; t++)
            step(&h, (Cmd){0});
        const bool watch = !strcmp(what, "watch"), talk = !strcmp(what, "talk");
        const int who = watch ? n / 10 : n;
        if (watch || (talk && who < KIND_COUNT)) {
            const Site *k = sites + KIND_SIT + who;
            h.p.area = k->area, h.p.x = k->x, h.p.z = k->z;
        }
        if (talk)
            interact(&h, KIND_SIT + n), h.speaking = 400, h.kinds.flash = h.kinds.flash ? (int)(PICTURE_TICKS * (1 - u)) : 0;
        else if (watch)
            h.page = WATCH_PAGE, h.kinds.who = who;
        else if (!strcmp(what, "map"))
            h.page = MAP;
        h.notice = 0;
        if (n >= 0 && who < KIND_COUNT)
            h.poseTime = KIND_TURN * (30 + (watch ? n % 10 : 0)) + KIND_REST + (int)(KIND_ACT * u) - 97 * who;
        for (int i = 0; i < 12; i++)
            __real_frame(&h);
        where = (V){ex, ey, ez}, toward = ew, tipped = ep, placed = ey != 0;
        __real_frame(&h);
        placed = false;
        picture(name);
    }
}
// WARM="..." is Warm Rock, with p->warm. "talk" n counts from WARM_RIDE, "class" is ten times the
// lesson and how far in, "nest" n is an egg A site number alone does not make a speaker appear. Use
// the right morning and the same prerequisites as the visit. Keep unrelated areas in their ordinary
// state, so the other camera studies stay comparable.
static bool bySea(int who) {
    return who == PINDA || who == TAVI || who == NETTY || who == VENN || who == HESTER;
}
static Save visitorForPortrait(int k, int who) {
    Save p = everywhere;
    p.area = sites[who].area;
    p.clock = 12000;
    if (who == SIVREN || who == MINCE || who == MALKA || who == RUSK_PORTER || who == VESKA) {
        p.ember |= ENTERED_EMBER;
        p.ashbank = FOUND_ASHBANK | FOUND_CUT | MET_SENNET | TRIED_ROAD | COURAGE_ROAD |
                    BASKET_READY | OVEN_COLD | MET_WINNOW | READ_CROWN | BREAD_RISEN;
        p.bellows = GREY_ARRIVAL | MET_PELLEN | OPENED_PACK | HELD_PACK | SEEN_BELLOWS |
                    SEEN_UPPER | BOTH_HEARTS | SAW_RETURN | MET_NERIS | BOX_OPEN | GREY_RETURN;
        p.debt = CASE_BEGUN;
        if (who == MALKA || who == RUSK_PORTER || who == VESKA) {
            p.debt = CASE_BEGUN | 15u * CASE_NOTE | DEBT_FIRE | DEBT_PEAL | ENTERED_NAVE |
                     UP_TO_PRISM | PRISM_STEP | AT_THE_WELL | 2 * GUTTER_STEP |
                     WEIGHED_DROP | DEBT_THEORY | BILL_STRUCK;
            p.furnace = TO_THE_WORKS | (who == RUSK_PORTER ? SAW_STORE : 0);
            if (who == VESKA) {
                p.furnace |= THREE_COLD | TWO_WARM | LOAD_DIVERTED | FIRST_JAW | TWIN_JAWS | WHEEL_STEP;
                p.audience = INTO_RELAY | SEEN_WALK;
            }
        }
        checkedView(validAshbank(&p) && validBellows(&p) && validDebt(&p) && folkAbout(&p, k));
    }
    if (who == PELLEN || who == NERIS) {
        p.ember |= ENTERED_EMBER;
        p.ashbank = FOUND_ASHBANK | FOUND_CUT | MET_SENNET | TRIED_ROAD | COURAGE_ROAD |
                    BASKET_READY | OVEN_COLD | MET_WINNOW | READ_CROWN | BREAD_RISEN;
        p.bellows = GREY_ARRIVAL;
        if (who == NERIS)
            p.bellows |= MET_PELLEN | OPENED_PACK | HELD_PACK | SEEN_BELLOWS;
        checkedView(validAshbank(&p) && validBellows(&p) && folkAbout(&p, k));
    }
    if (who == WINNOW || who == LINT || who == SENNET) {
        p.ember |= ENTERED_EMBER;
        p.ashbank = FOUND_ASHBANK | (who == SENNET ? FOUND_CUT : 0);
        checkedView(validAshbank(&p) && folkAbout(&p, k));
    }
    if (bySea(who)) {
        p.lamps = LAMPS_KEPT;
        p.passage = CASE_BEGUN | RIGGED | FED_CREW | ADRIFT | GUESSED_WEIGHT | NEEDLE_TEST |
                    TRUE_NORTH | ROUND_SPIT | FIRST_VOYAGE | IRON_DRAW | KEPT_COURSE | 63u * CASE_NOTE;
        p.tallrain = SAILED_EAST;
        if (who != PINDA) {
            p.tallrain |= FERRY_SHEET | TALL_CHART | THREE_MUFFLES | NEW_CHANNEL | FERRY_HOME;
            p.sundrift = FOUND_SANDS;
        }
        if (who == NETTY || who == VENN || who == HESTER) {
            // Both conversations follow the case. Earlier interactions
            // open the casebook instead of a portrait.
            p.sundrift |= MET_TAVI | TWIN_SHADE | UNDER_SAND | LATCH_FOUR | SPARE_TOOTH | LAMP_GARDEN;
            p.quay = CASE_BEGUN | 63u * CASE_NOTE | QUAY_LINKS | HOUSE_THEORY |
                     RED_THREAD | NAMES_DRY | NAME_PROW;
            checkedView(validQuay(&p));
            if (who == HESTER) {
                p.farstep = FOUND_FARSTEP;
                checkedView(validFarstep(&p));
            }
        }
        checkedView(validVoyage(&p) && validRain(&p) && validSands(&p) && folkAbout(&p, k));
    }
    if (who == CRESS) {
        p.lake |= SAW_OSIER;
        p.school = ENTERED_GLASS;
        checkedView(validSchool(&p) && schoolSite(&p, who));
    }
    if (who == SMITH) {
        // Talla opens the forge instead of greeting an armed visitor.
        p.flags &= ~ARMED;
        p.weapon = 0;
    }
    if (who == SHOW_JUDGE) {
        for (p.sunrises = 1; p.sunrises <= SHOW_JUDGES; ++p.sunrises)
            if (judgeToday(&p) == everybody[k].judge)
                break;
        checkedView(judgeToday(&p) == everybody[k].judge);
    }
    if ((who >= KIND_SIT && who <= KIND_END) || who == PICNICKERS || who == WOBBLE ||
        who == HANKY || who == BOOM_BOX || who == MUTTER_FOLK) {
        p.hop = SAW_HILL | MET_BILLOW | EVERY_CLOCK | EVERY_FIND | EVERY_HILL_LAMP | STOOD_TALL;
        p.post = POST_BITS;
        p.warm = WARM_BITS;
        p.kinds = KIND_BITS;
        if (who >= KIND_SIT && who <= KIND_END) {
            p.sunrises = who >= KIND_HOME ? 2 : 1;
            checkedView(kindSiteOpen(&p, who));
        } else {
            p.winds = WINDS_ASKED | EVERY_LABEL | EVERY_HOOK | SKY_PICKED | WINDS_TOLD;
            p.peak = who == MUTTER_FOLK ? PEAK_ASKED : PEAK_BITS;
            checkedView(windSiteOpen(&p, who));
        }
    }
    return p;
}
// The glasshouse has its own lens. Check the image it actually draws
// instead of relying on the general conversation camera's previous flag.
// Two eyes under the orange curls, and the green coat above the text.
static bool seeGardener(const Game *g) {
    if (g->page != TALK || g->dialog != CRESS || !(g->p.school & MET_CRESS))
        return false;
    enum { W = 192, H = 222 };
    static unsigned char ink[H][W][4];
    ReadPixels(214, 480-259, W, H, GL_RGBA, GL_UNSIGNED_BYTE, ink);
    int hair = 0, coat = 0, eyes[2] = {0};
    for (int y = 0; y < H; ++y) {
        for (int x = 0; x < W; ++x) {
            const unsigned char *c = ink[H-1-y][x];
            int px = 214+x, py = y+37;
            if (py < 180 && c[0] > 139 && c[1] < c[0]*.68f && c[2] < 88)
                ++hair;
            if (py > 198 && c[1] > c[0]+35 && c[1] > 80)
                ++coat;
            if (py > 121 && py < 171 && px > 267 && px < 347 &&
                c[0] > 135 && c[1] > 153 && c[2] > 161)
                ++eyes[px > 308];
        }
    }
    if (hair >= 4150 && coat >= 1620 && eyes[0] >= 5 && eyes[1] >= 5)
        return true;
    fprintf(stderr, "Glasshouse curls %d coat %d eyes %d and %d\n", hair, coat, eyes[0], eyes[1]);
    return false;
}
// The first visits and the post-launch visits use their own cameras. Look for
// the face, an open eye on each side and the scarf or apron below it on
// the composited surface. A page change alone cannot pass this test.
static bool seeSailor(int who) {
    enum { W = 148, H = 158 };
    static unsigned char ink[H][W][4];
    ReadPixels(247, 480 - 272, W, H, GL_RGBA, GL_UNSIGNED_BYTE, ink);
    int skin = 0, cloth = 0, eyes[2] = {0};
    bool map = who == PINDA;
    bool shade = who == NETTY || who == VENN || who == HESTER;
    int middle = map ? 338 : who == TAVI ? 313 : who == NETTY ? 333 : 326;
    for (int y = 0; y < H; y++)
        for (int x = 0; x < W; x++) {
            const unsigned char *c = ink[y][x];
            int i = x + 247, j = 271 - y, r = c[0], g = c[1], b = c[2];
            if (i >= middle - 28 && i < middle + 28 && j >= 122 && j < 185 &&
                r > (shade ? 86 : 165) && r > g + 22 &&
                r > b + 30 && g > (shade ? 45 : 82))
                skin++;
            if (i >= middle - 33 && i < middle + 33 && j >= (map ? 145 : who == TAVI ? 137 : 121) &&
                j < 164 && b > 128 && g > 145 && r > 130 && b + 18 > r)
                eyes[i >= middle]++;
            if (j >= 202 && j < 270 && (who == NETTY ? b > 53 && g > 53 && b > r*2 && g > r*2
                         : who == HESTER ? g > 50 && g > r+32 && b > r+25
                         : who == VENN ? r > 75 && r > g+26 && g > b+8 && b < 98
                         : map ? b > 85 && g > 80 && r + 38 < b && r + 38 < g
                                             : r > 125 && r > g + 50 && g > b + 16 && b < 107))
                cloth++;
        }
    if (skin >= 1450 && cloth >= 2200 && eyes[0] >= 5 && eyes[1] >= 5)
        return true;
    fprintf(stderr, "%s face %d cloth %d eyes %d and %d\n", sites[who].name, skin, cloth, eyes[0], eyes[1]);
    return false;
}
// At the ridge the lens looks out from under the canvas. A clear view
// of a hood can still leave both eyes hidden for the entire conversation.
static bool seeAshbank(int who) {
    enum { W = 54, H = 46 };
    unsigned char ink[H][W][4];
    int x = who == VESKA ? 339 : who == PELLEN ? 305 : who == NERIS ? 329 :
            who == WINNOW ? 323 : who == LINT ? 340 : 336;
    int y = who == VESKA ? 132 : who == PELLEN ? 143 : who == WINNOW ? 136 : who == LINT ? 158 : 140;
    ReadPixels(x - W/2, 480 - y - 30, W, H, GL_RGBA, GL_UNSIGNED_BYTE, ink);
    int face = 0, whites[2] = {0};
    for (int j = 0; j < H; j++)
        for (int i = 0; i < W; i++) {
            const unsigned char *c = ink[j][i];
            int r = c[0], g = c[1], b = c[2], dx = abs(i - W/2);
            if (r > 100 && r > g + 23 && r > b + 20 && g > 55)
                face++;
            // Keep the queen's silver hair and circlet out of the eye samples.
            bool eye = who == VESKA ? j >= 24 && j < 35 && dx >= 9 && dx < 24
                                    : j >= 20 && j < 38 && dx >= 3 && dx < 24;
            if (eye &&
                r > 137 && g > 149 && b > 140 && g + 15 > r && b + 19 > r)
                whites[i >= W/2]++;
        }
    if (face >= 1450 && whites[0] >= 5 && whites[1] >= 5)
        return true;
    fprintf(stderr, "%s face %d eyes %d and %d\n", sites[who].name, face, whites[0], whites[1]);
    return false;
}
// Everybody in the book, saying hello. CHAT="from to" are pages of it.
// Same Friends portrait at both ends of the road. Exercise actual
// prompts, including the first frame after the player presses A.
static void makerSeen(int k) {
    static Game h;
    for (int place = 0; place < 2; ++place) {
        int site = place ? BUCKET_STALL : JEMIMA_CART;
        const Site *s = sites + site;
        int ways = 0;
        unsigned angles = 0;
        for (int i = 0; i < 32; ++i) {
            float yaw = (i % 16) * PI / 8, range = i < 16 ? 1.2f : 1.9f;
            Save p = {.hp = 100, .clock = 12000, .area = s->area, .yaw = yaw,
                      .x = s->x - sinf(yaw) * range, .z = s->z - cosf(yaw) * range};
            if (place)
                p.wheel = MET_JEMIMA | RIM_UNIT * LIFT_RIM | ON_AXLE | CART_TICKS * CART_UNIT;
            if (solid(s->area, p.x, p.z, .42f))
                continue;
            h = (Game){.opt = {.mode = 1, .res = 2, .steady = true}};
            resume(&h, p);
            h.page = PLAY;
            for (int tick = 0; tick < 30; ++tick)
                step(&h, (Cmd){0});
            if (h.target != site)
                continue;
            step(&h, (Cmd){.held = A, .hit = A});
            checkedView(h.page == HAUL_PAGE && h.haul.mode == (place ? ON_WAY : CART_STOP) &&
                        h.lastHello == k + 1 && folkSite(&h.p, k) == site && valid(&h.p));
            __real_frame(&h);
            enum { W = 108, H = 178 };
            static unsigned char data[W * H][4];
            ReadPixels((place ? 24 : 32) + 70, 480 - (place ? 66 : 95) - 10 - H, W, H, GL_RGBA, GL_UNSIGNED_BYTE, data);
            int hair = 0, blue = 0;
            for (int j = 0; j < W * H; ++j) {
                const unsigned char *v = data[j];
                if (j >= W * 120 && v[0] > 95 && v[0] > v[1] + 28 && v[2] < 117)
                    ++hair;
                if (j < W * 72 && v[2] > v[0] + 30 && v[1] > v[0] + 24)
                    ++blue;
            }
            if (hair < 1350 || blue < 1480)
                fprintf(stderr, "HIDDEN %d %s from %.2f hair %d blue %d\n", k, s->name, yaw, hair, blue), exit(1);
            angles |= 1u << ((i % 16) / 4);
            ways++;
        }
        fprintf(stderr, "CART %s %d approaches around %d sides\n", place ? "market" : "mill", ways, __builtin_popcount(angles));
        checkedView(ways >= 8 && __builtin_popcount(angles) >= 3);
    }
    fprintf(stderr, "SEEN %d %s\n", k, sites[JEMIMA_CART].name);
}

static void helloAll(int from, int to) {
    for (int k = from; k < to && k < FOLK_PAGES; k++) {
        const int who = everybody[k].site;
        if (who < 0)
            continue;
        static Game h;
        if (who == JEMIMA_CART && getenv("SEEN")) {
            makerSeen(k);
            continue;
        }
        const Save ready = visitorForPortrait(k, who);
        h = (Game){.p = ready};
        const Site live = liveSite(&h, who), *s = &live;
        bool said = false;
        int ways = 0;
        bool ridge = who == WINNOW || who == LINT || who == SENNET || who == PELLEN || who == NERIS;
        int visits = ridge && getenv("SEEN") ? 2 : 1;
        for (int pass = 0; pass < visits * 16 && !said; pass++) {
            int i = pass % 16; // Whichever way there's room to stand
            const float turn = PI + (i + 1) / 2 * (i % 2 ? 1 : -1) * PI / 8, far = 1.9f;
            Save p = ready;
            p.area = s->area, p.x = s->x - sinf(turn) * far, p.z = s->z - cosf(turn) * far, p.yaw = turn, p.clock = 12000, p.resting = 0;
            if (solid(p.area, p.x, p.z, .42f))
                continue;
            if (pass >= 16) {
                // Say hello again with the parcel through, or interrupt
                // the warm brick handoff while the two face one another.
                if (who == PELLEN)
                    p.bellows |= MET_PELLEN | OPENED_PACK | HELD_PACK;
                else if (who == NERIS)
                    p.bellows |= MET_NERIS;
                else if (who == SENNET)
                    p.ashbank |= MET_SENNET | TRIED_ROAD | COURAGE_ROAD;
                else
                    p.clock = (ASH_BELL - DAWN_STOVE) * MINUTE_TICKS + 95;
                checkedView(validAshbank(&p) && validBellows(&p));
            }
            h = (Game){.p = p, .opt = {.mode = 1, .res = 2, .steady = true}};
            resume(&h, p);
            h.page = PLAY;
            for (int t = 0; t < 30; t++)
                step(&h, (Cmd){0});
            interact(&h, who);
            bool choice = (who == SENNET || who == PELLEN) && pass < 16;
            said = choice && who == PELLEN ? h.page == GREY_PAGE && h.grey.mode == GREY_INTRO && h.grey.site == who
                   : choice ? h.page == ASH_PAGE && h.bake.mode == ASH_POST && h.bake.site == who
                   : ridge ? h.page == TALK && h.dialog == who
                   : who == JEMIMA_CART ? h.page == HAUL_PAGE && h.haul.mode == CART_STOP
                   : who == VESKA ? h.page == AUDIENCE_PAGE && h.audience.mode == VESKA_GREETS
                   : who == PINDA ? h.page == RAIN_PAGE && h.rain.mode == RAIN_ASK
                   : who == TAVI ? h.page == SAND_PAGE && h.sand.mode == SAND_INTRO
                   : who == VENN ? h.page == QUAY_PAGE && h.quay.mode == QUAY_SEW
                   : who == HESTER ? h.page == TALK && h.dialog == HESTER && (h.p.farstep & HESTER_MET)
                   : who == NETTY ? h.page == TALK && h.dialog == NETTY && (h.p.quay & NETTY_ROUND)
                                 : h.page == TALK;
            if (ridge)
                checkedView(said);
            if (who == VESKA)
                checkedView(said && validAudience(&h.p) && (h.p.audience & MET_VESKA));
            if (who == MALKA || who == RUSK_PORTER)
                checkedView(said && h.dialog == who && validFurnace(&h.p) &&
                            (h.p.furnace & (who == MALKA ? MET_MALKA : MET_RUSK)));
            if (who == SIVREN || who == MINCE) {
                int row = who == SIVREN ? KEEPER_LEAF : MOUSE_LEAF;
                checkedView(said && h.dialog == who && (h.p.debt & (CASE_NOTE << row)));
            }
            if (said && getenv("SEEN")) { // Every way up to them, and no pictures
                // Even the first view must establish its own framing.
                heartToHeart = choice;
                __real_frame(&h);
                if (ridge)
                    checkedView(heartToHeart == !choice);
                if (who == VESKA)
                    checkedView(heartToHeart && seeAshbank(who));
                __real_frame(&h);
                bool visible = ridge ? (choice || heartToHeart) && seeAshbank(who)
                             : who == VESKA ? heartToHeart && seeAshbank(who)
                             : who == CRESS ? seeGardener(&h)
                             : bySea(who) ? seeSailor(who)
                             : heartToHeart || who == NELLS_WINDOW; // Nobody lives in the window
                if (!visible)
                    fprintf(stderr, "HIDDEN %d %s from %.2f\n", k, s->name, turn), exit(1);
                ways++;
                said = false;
            }
        }
        if (!said) {
            if (ridge && getenv("SEEN")) {
                checkedView(ways >= 2 && ways % 2 == 0);
                fprintf(stderr, "RIDGE %s %d approaches twice\n", who == SENNET ? "Sennet" :
                        who == PELLEN ? "Pellen" : who == NERIS ? "Neris" :
                        who == WINNOW ? "Winnow" : "Lint", ways/2);
            }
            if ((bySea(who)) && getenv("SEEN")) {
                checkedView(ways > 0);
                fprintf(stderr, "CROSSING %s %d approaches\n", who == PINDA ? "Pinda" :
                        who == TAVI ? "Tavi" : who == NETTY ? "Netty" : who == HESTER ? "Hester" : "Venn", ways);
            }
            if (who == VESKA && getenv("SEEN")) {
                checkedView(ways > 0);
                fprintf(stderr, "KEEPER %d approaches\n", ways);
            }
            if (who == CRESS && getenv("SEEN")) {
                checkedView(ways > 0);
                fprintf(stderr, "GLASSHOUSE %d approaches\n", ways);
            }
            fprintf(stderr, ways ? "SEEN %d %s\n" : "QUIET %d %s\n", k, s->name);
            continue;
        }
        for (int t = 0; t < 30; t++) {
            step(&h, (Cmd){0});
            __real_frame(&h);
        }
        char name[40];
        snprintf(name, sizeof name, "chat%03d", k);
        picture(name);
        fprintf(stderr, "CHAT %d %s\n", k, s->name);
    }
}
// WINGS="..." is Wings and Weather, with p->winds. Flying, "fly" n is who with, and x y z yaw is where. Otherwise n is who to talk to.
static void onTheRound(char *list) { // name winds what n clock x y z yaw ticks, and a camera if you want one
    for (char *s = strtok(list, ";"); s; s = strtok(NULL, ";")) {
        char name[40], what[20];
        int n, clock, ticks;
        unsigned bits;
        float x, y, z, face, ex, ey, ez, ew, ep;
        checkedView(sscanf(s, "%39s %x %19s %d %d %f %f %f %f %d %f %f %f %f %f", name, &bits, what, &n, &clock, &x, &y, &z, &face, &ticks, &ex, &ey, &ez, &ew, &ep) == 15);
        Save p = everywhere;
        p.hop = SAW_HILL | MET_BILLOW | EVERY_CLOCK | EVERY_FIND | EVERY_HILL_LAMP | STOOD_TALL | (n == ON_CINDER ? GROWN_UP : 0), p.post = POST_BITS, p.warm = WARM_BITS, p.kinds = KIND_BITS, p.winds = bits & 0x3ffff, p.peak = 0;
        const char *up = getenv("PEAK"); // With p->peak, and it's the other mountain
        if (up)
            p.peak = strtoul(up, NULL, 16);
        const bool round = !strcmp(what, "fly");
        p.area = !strcmp(what, "field") ? FIELD : !strcmp(what, "room") || !strcmp(what, "drawer") || !strcmp(what, "map") ? AIRING : HOP_HILL, p.clock = clock, p.flags |= COMPANION, p.resting = 0;
        if (round)
            p.x = 4.4f, p.z = 3.4f;
        else
            p.x = x, p.z = z;
        p.yaw = face;
        static Game h;
        h = (Game){.p = p, .opt = {.mode = 1, .res = 2, .steady = true}};
        resume(&h, h.p);
        h.p.x = p.x, h.p.z = p.z, h.p.yaw = h.face = face, h.page = PLAY;
        if (round) {
            leaveHill(&h);
            h.p.winds = (h.p.winds & ~(7u * LAST_FLYER)) | (unsigned)n * LAST_FLYER;
            if (p.peak & SAW_PEAK)
                enterPeak(&h);
            h.winds.x = x, h.winds.y = y, h.winds.z = z, h.winds.yaw = face, h.winds.speed = 11;
            h.winds.aboard = (bits & EVERY_LABEL) / LABEL_GOT & ~1u;
        }
        for (int t = 0; t < ticks; t++)
            step(&h, (Cmd){.z = round ? 1 : 0, .hit = round && t == ticks - 9 ? A : 0});
        h.notice = 0;
        if (!strcmp(what, "talk") || !strcmp(what, "room") ? n > 0 : !strcmp(what, "drawer"))
            interact(&h, n), h.speaking = 400;
        else if (!strcmp(what, "pick"))
            interact(&h, WIND_BOARD), h.winds.pick = n;
        else if (!strcmp(what, "map"))
            h.page = MAP;
        for (int i = 0; i < 12; i++)
            __real_frame(&h);
        where = (V){ex, ey, ez}, toward = ew, tipped = ep, placed = ey != 0;
        __real_frame(&h);
        placed = false;
        picture(name);
    }
}
static void atWarmRock(char *list) {
    for (char *s = strtok(list, ";"); s; s = strtok(NULL, ";")) {
        char name[40], what[20];
        int n, clock;
        unsigned bits;
        float x, z, face, ex, ey, ez, ew, ep;
        checkedView(sscanf(s, "%39s %x %f %f %f %19s %d %d %f %f %f %f %f", name, &bits, &x, &z, &face, what, &n, &clock, &ex, &ey, &ez, &ew, &ep) == 13);
        Save p = everywhere;
        p.hop = SAW_HILL | MET_BILLOW | EVERY_CLOCK | EVERY_FIND | EVERY_HILL_LAMP | STOOD_TALL, p.post = POST_BITS, p.warm = bits, p.kinds = p.winds = p.peak = 0;
        p.area = !strcmp(what, "ferry") ? OLD_ROAD : !strcmp(what, "map") && n ? n : WARM_ROCK, p.x = x, p.z = z, p.yaw = face, p.clock = clock;
        p.flags |= COMPANION, p.resting = 0;
        static Game h;
        h = (Game){.p = p, .opt = {.mode = 1, .res = 2, .steady = true}};
        resume(&h, h.p);
        h.p.x = x, h.p.z = z, h.p.yaw = h.face = face, h.page = PLAY;
        for (int t = 0; t < 40; t++)
            step(&h, (Cmd){0});
        if (!strcmp(what, "talk"))
            interact(&h, WARM_RIDE + n), h.speaking = 400, h.warm.look = n == WARM_EDGE - WARM_RIDE && !(bits & LAMPS_SEEN) ? 30 : 0;
        else if (!strcmp(what, "class"))
            h.page = CLASS_PAGE, h.warm.class_ = n / 10, h.warm.move = n % 10 + 1, h.warm.copy = classMoves[n / 10][n % 10], h.warm.wait = 26;
        else if (!strcmp(what, "map"))
            h.page = MAP;
        else if (!strcmp(what, "nest"))
            interact(&h, NEST_EGG + n), h.warm.choice = 2;
        h.notice = 0;
        for (int i = 0; i < 12; i++)
            __real_frame(&h);
        where = (V){ex, ey, ez}, toward = ew, tipped = ep, placed = ey != 0;
        __real_frame(&h);
        placed = false;
        picture(name);
    }
}
static void onTheHill(char *list) {
    for (char *s = strtok(list, ";"); s; s = strtok(NULL, ";")) {
        char name[40], what[20];
        int n, clock;
        unsigned bits;
        float x, z, face, ex, ey, ez, ew, ep;
        checkedView(sscanf(s, "%39s %x %f %f %f %19s %d %d %f %f %f %f %f", name, &bits, &x, &z, &face, what, &n, &clock, &ex, &ey, &ez, &ew, &ep) == 13);
        Save p = everywhere;
        p.hop = bits, p.area = !strcmp(what, "road") || !strcmp(what, "friends") ? n : HOP_HILL, p.x = x, p.z = z, p.yaw = face, p.clock = clock;
        p.flags |= COMPANION, p.resting = 0;
        static Game h;
        h = (Game){.p = p, .opt = {.mode = 1, .res = 2, .steady = true}};
        resume(&h, h.p);
        h.p.x = x, h.p.z = z, h.p.yaw = h.face = face, h.page = PLAY, h.notice = 0;
        for (int t = 0; t < 30; t++)
            step(&h, (Cmd){0});
        h.notice = 0;
        int wait = 0;
        if (!strcmp(what, "talk"))
            interact(&h, n), h.speaking = 400;
        else if (!strcmp(what, "fly"))
            interact(&h, TOP_STEP), wait = n;
        else if (!strcmp(what, "fetch"))
            interact(&h, HILL_FIND + n % 10), wait = n / 10 ? n / 10 : 70;
        else if (!strcmp(what, "puff"))
            interact(&h, HILL_LAMP + n), wait = 18;
        else if (!strcmp(what, "tall"))
            interact(&h, TALL_POST), h.hill.little = !n;
        else if (!strcmp(what, "friends"))
            h.page = BOOK, h.bookTab = FRIENDS, h.row = 1;
        else if (!strcmp(what, "road"))
            wait = 260;
        else
            wait = n;
        for (int t = 0; t < wait; t++)
            step(&h, (Cmd){0});
        h.notice = strcmp(what, "fly") ? 0 : h.notice;
        for (int i = 0; i < 12; i++)
            __real_frame(&h);
        where = (V){ex, ey, ez}, toward = ew, tipped = ep, placed = ey != 0;
        __real_frame(&h);
        placed = false;
        picture(name);
    }
}
// FAIR="name made area x z yaw what n clock ex ey ez yaw pitch;..." is the Midwinter Fair with those bits. "page" n is the feast, "stall" n a game
// with a shot in the air, "bench" n is a job (add 100 for halfway through it), "talk" n a site, and "walk" just stands there.
static void atTheFair(char *list) {
    for (char *s = strtok(list, ";"); s; s = strtok(NULL, ";")) {
        char name[40], what[20];
        int area, n, clock;
        unsigned bits;
        float x, z, face, ex, ey, ez, ew, ep;
        checkedView(sscanf(s, "%39s %x %d %f %f %f %19s %d %d %f %f %f %f %f", name, &bits, &area, &x, &z, &face, what, &n, &clock, &ex, &ey, &ez, &ew, &ep) == 14);
        Save p = everywhere;
        p.made = bits, p.fairBest = 0, p.area = area, p.x = x, p.z = z, p.yaw = face, p.clock = clock, p.gold = 240;
        int set = bits >> 12 & 3;
        if (set)
            p.outfit = setCoats[set - 1], wearFinery(&p, setHats[set - 1], true);
        static Game h;
        h = (Game){.p = p, .opt = {.mode = 1, .res = 2, .steady = true}};
        resume(&h, h.p);
        h.p = p, h.face = face, h.page = PLAY, h.notice = 0;
        if (!strcmp(what, "page"))
            h.page = TALK, h.dialog = FEAST_TABLE, h.fair.page = n, h.fair.turning = n == 1 ? 110 : 400, snprintf(h.msg, sizeof h.msg, "%s", feastLine(n)), h.speaking = 400;
        else if (!strcmp(what, "talk"))
            interact(&h, n), h.speaking = 400;
        else if (!strcmp(what, "stall")) {
            openStall(&h, n);
            h.fair.aim = .35f;
            for (int t = 0; t < 70; t++)
                h.poseTime++, step(&h, (Cmd){.hit = t == 50 ? A : 0});
            h.notice = 0;
        } else if (!strcmp(what, "shop")) {
            openShop(&h, n % 100), h.row = n / 100;
        } else if (!strcmp(what, "pretty")) {
            openFinery(&h, true), h.row = n;
        } else if (!strcmp(what, "bench")) {
            openBench(&h);
            h.fair.col = n % 100 / BENCH_ROWS, h.fair.row = n % 100 % BENCH_ROWS;
            if (n >= 100)
                h.fair.stroke = 3, h.fair.needle = .1f;
        }
        h.tick = 400;
        for (int t = 0; t < 40; t++) {
            h.poseTime = 400 + t;
            where = (V){ex, ey, ez}, toward = ew, tipped = ep, placed = ey != 0;
            __real_frame(&h);
            placed = false;
        }
        picture(name);
    }
}
// A width study, never loaded into a player slot. Include the widest
// possible traveler name and an estimated time after many years of play.
// Both settlements change the lights. Approach the same two viewing
// boards from the high walk and use the ordinary conversation camera.
static void winterWindows(void) {
    static Game h;
    static const char *const names[2][2] = {{"streetLoft", "streetTower"},
                                            {"watchLoft", "watchTower"}};
    for (int watch = 0; watch < 2; watch++)
        for (int tower = 0; tower < 2; tower++) {
            Save p = everywhere;
            upTheTower(&p);
            p.audience |= SEEN_WALK;
            p.area = HIGH_WALK;
            if (watch)
                p.palace = (p.palace & ~STREET_FIRES) | WATCHED_FIRE;
            int board = tower ? STEAM_RULE : LOFT_LIGHT;
            p.x = sites[board].x;
            p.z = sites[board].z - 1.3f;
            p.yaw = 0;
            checkedView(validAudience(&p) && validPalace(&p));
            h = (Game){.opt = {.mode = 1, .res = 2, .steady = true}};
            resume(&h, p);
            checkedView(nearest(&h) == board);
            step(&h, (Cmd){.hit = A});
            checkedView(h.page == TALK && h.dialog == board);
            __real_frame(&h);
            picture(names[watch][tower]);
        }
}

// Press the actual buttons for opening and comparing maps. The full shelf
// is for occasional art review, the smaller set for recurring coverage.
static void paperMaps(bool all) {
    static Game h;
    h = (Game){.opt = {.mode = 1, .res = 2, .steady = true}};
    Save p = everywhere;
    p.bells = FIRST_BELLS;
    p.moreBells = MORE_BELLS;
    resume(&h, p);
    h.page = MAP;
    h.row = 0;
    __real_frame(&h);
    picture("valley");
    journalInput(&h, (Cmd){.hit = X});
    checkedView(h.regionChart);
    __real_frame(&h);
    picture("region");
    journalInput(&h, (Cmd){.hit = Y});
    checkedView(h.peopleChart);
    __real_frame(&h);
    picture("town");
    journalInput(&h, (Cmd){.hit = START});
    checkedView(h.page == FAR_MAP);
    __real_frame(&h);
    picture("world");
    farMapInput(&h, R);
    farMapInput(&h, X);
    checkedView(h.far.look && h.page == MAP);
    __real_frame(&h);
    picture("preview");
    lookInput(&h, DOWN);
    __real_frame(&h);
    picture("previewSpot");
    lookInput(&h, B);
    farMapInput(&h, B);
    checkedView(h.page == MAP && !h.far.look);
    __real_frame(&h);
    picture("backToTown");
    openFarMap(&h);
    h.far.ring = true;
    farMapInput(&h, A);
    __real_frame(&h);
    picture("here");
    farMapInput(&h, R);
    __real_frame(&h);
    picture("there");
    farMapInput(&h, B);
    followSpot(&h, BETTANY);
    openFarMap(&h);
    checkedView(h.far.at == MAP_CITY && pinnedStop(&h) == MAP_CITY);
    __real_frame(&h);
    picture("mapBaker");
    farMapInput(&h, X);
    __real_frame(&h);
    picture("atRest");
    lookInput(&h, B);
    farMapInput(&h, B);
    pinDirection(&h, 0);
    openFarMap(&h);
    h.far.at = MAP_GULLY;
    __real_frame(&h);
    picture("mapWarning");
    char name[64];
    for (int i = 0; i < FAR_STOPS && all; i++) {
        h.far.at = i;
        h.notice = 0;
        h.far.ring = false;
        __real_frame(&h);
        snprintf(name, sizeof name, "world%02d", i);
        picture(name);
    }
    Save first = {.hp = 100, .z = -27, .tea = 2};
    h = (Game){.opt = {.mode = 1, .res = 2, .steady = true}};
    resume(&h, first);
    openFarMap(&h);
    __real_frame(&h);
    picture("firstMorning");
    for (int i = 0; i < AREAS; i++) {
        if (!all && i != BIRCH_LOFT && i != GALLEY && i != WINTER_TABLE &&
            i != TRESTLE && i != FARSTEP && i != DROWNED_STAGE)
            continue;
        h = (Game){.opt = {.mode = 1, .res = 2, .steady = true}};
        p.area = i;
        p.x = p.z = 0;
        resume(&h, p);
        h.page = MAP;
        h.row = 0;
        checkedView(h.p.area == i);
        __real_frame(&h);
        snprintf(name, sizeof name, "area%03d", i);
        picture(name);
    }
}

static int rowsOfText(const char *line, int width) {
    int count = 0;
    while (*line) {
        line = nextLine(line, lineSpan(line, width));
        count++;
    }
    return count;
}

// These messages are assembled before the HUD sees them. A later
// substitution in a copy of the menu cannot catch a shortened greeting.
static void namesAtHome(void) {
    static Game h;
    Save p = everywhere;
    int sign;
    wideNames(0, p.name, &p.drakeName, &sign);
    p.inn = (p.inn & ~((SIGNBOARDS - 1) * INN_NAME)) | sign * INN_NAME;
    char name[NAME_LETTERS + 1], shortName[8];
    travelerName(&p, name);
    nameText(p.drakeName, shortName);
    checkedView(validName(&p) && strlen(name) == NAME_LETTERS);
    p.area = BIG_ROOM;
    h = (Game){.opt = {.mode = 1, .res = 2, .steady = true}};
    resume(&h, p);
    placePets(&h);
    Site s = liveSite(&h, STELLUM);
    h.p.x = s.x;
    h.p.z = s.z - 1.35f;
    h.p.yaw = 0;
    checkedView(!solid(p.area, h.p.x, h.p.z, .34f) && nearest(&h) == STELLUM);
    step(&h, (Cmd){.hit = A});
    checkedView(h.page == TALK && h.dialog == STELLUM);
    const char *next = h.msg;
    for (int i = 0; i < 3; ++i) {
        next = strstr(next, name);
        checkedView(next != NULL);
        next += strlen(name);
    }
    checkedView(strstr(next, "doing it too.") && rowsOfText(h.msg, 560) <= 4);
    for (int i = 0; i < 45; ++i)
        step(&h, (Cmd){0});
    __real_frame(&h);
    picture("stellumCalls");
    h.page = FINALE;
    h.endingFrom = 1;
    h.row = MEANWHILE;
    StoryCard news = finaleCard(&h.p, h.row, NULL);
    checkedView(strstr(news.memory, shortName) && strstr(news.memory, signboards[sign]));
    checkedView(rowsOfText(news.memory, 278) <= 10);
    __real_frame(&h);
    picture("namedNews");
    h.row = FINALE_PAGES - 1;
    StoryCard last = finaleCard(&h.p, h.row, NULL);
    checkedView(strstr(last.memory, name) && rowsOfText(last.memory, 278) <= 10);
    __real_frame(&h);
    picture("namedEnd");
}

static void bigNumbers(void) {
    static Game h;
    Save p = everywhere;
    p.xp = MAX_XP;
    p.gold = 9999;
    p.hp = 100;
    p.travels[LEDGER_SECONDS] = LEDGER_MAX;
    p.travels[LEDGER_SINCE] = 0;
    packName("WWWWWWWWWWWW", p.name);
    h = (Game){.p = p, .opt = {.mode = 1, .res = 2, .steady = true}};
    resume(&h, p);
    h.shelf.traveler[0] = p;
    h.shelf.stories[0] = QUEST_COUNT;
    h.slotState[0] = SLOT_READY;
    h.shelf.traveler[1] = p;
    h.slotState[1] = SLOT_RECOVERED;
    h.slotLevel[1] = FIRST_XP / 50 + 1;
    h.slotLevel[0] = 1 + p.xp / 50;
    h.page = TITLE;
    __real_frame(&h);
    picture("longJourney");
    h.shelf.mode = SHELF_ERASE;
    __real_frame(&h);
    picture("longName");
    h.page = PAUSE;
    __real_frame(&h);
    picture("longPause");
    h.page = BOOK;
    h.bookTab = PACK;
    __real_frame(&h);
    picture("equipment");
    h.p.weapon = 0;
    __real_frame(&h);
    picture("traveler");
    h.p.here = TRAVEL_TIME_MAX;
    h.p.active = TRAVEL_TIME_MAX - 610;
    h.visit.session = TRAVEL_TIME_MAX;
    h.page = TRAVELS;
    __real_frame(&h);
    picture("hoursAndDays");
    h.visit.showTime = true;
    __real_frame(&h);
    picture("clockOpen");
    h.page = TITLE;
    h.shelf.mode = SHELF_TRAVELS;
    __real_frame(&h);
    picture("clockShelf");
}
#include "callview.h"
bool __wrap_frame(Game *g) {
    if (getenv("FIRST_BLOW"))
        allCalls(g->opt.res, atoi(getenv("FIRST_BLOW")));
    if (getenv("MAP_BOOK")) {
        paperMaps(*getenv("MAP_BOOK") != 0);
        exit(0);
    }
    if (getenv("WINTER_WINDOWS")) {
        winterWindows();
        exit(0);
    }
    if (getenv("WAGON_PAGES")) {
        // Seed from an earned Amber, Merchant or Basket recording.
        static Game h;
        Save s;
        checkedView(load(0, &s) == SLOT_READY && (s.amber & AMBER_RETURN));
        resume(&h, s);
        h.page = BOOK;
        h.bookTab = QUESTS;
        h.row = Q_AMBER;
        h.hint = 1;
        __real_frame(&h);
        picture("page");
        h.page = RECAP;
        int count = recapCount(&s);
        for (h.row = 0; h.row < count && storyCard(&s, h.row).quest != Q_AMBER; ++h.row)
            ;
        checkedView(h.row < count);
        __real_frame(&h);
        picture("memory");
        exit(0);
    }
    if (getenv("NAMES_AT_HOME")) {
        namesAtHome();
        exit(0);
    }
    if (getenv("BIG_NUMBERS")) {
        bigNumbers();
        paperMaps(false);
        exit(0);
    }
    if (getenv("SEA")) {
        atTheTeapot(strdup(getenv("SEA")), true);
        exit(0);
    }
    if (getenv("POT")) {
        atTheTeapot(strdup(getenv("POT")), false);
        exit(0);
    }
    if (getenv("CHAT")) {
        int from, to;
        checkedView(sscanf(getenv("CHAT"), "%d %d", &from, &to) == 2);
        helloAll(from, to);
        exit(0);
    }
    if (getenv("SIX")) {
        withSix(strdup(getenv("SIX")));
        exit(0);
    }
    if (getenv("WINGS")) {
        onTheRound(strdup(getenv("WINGS")));
        exit(0);
    }
    if (getenv("WARM")) {
        atWarmRock(strdup(getenv("WARM")));
        exit(0);
    }
    if (getenv("POST")) {
        onTheRoad(strdup(getenv("POST")));
        exit(0);
    }
    if (getenv("HILL")) {
        onTheHill(strdup(getenv("HILL")));
        exit(0);
    }
    if (getenv("FAIR")) {
        atTheFair(strdup(getenv("FAIR")));
        exit(0);
    }
    if (getenv("LAKE")) {
        toOsier(strdup(getenv("LAKE")));
        exit(0);
    }
    if (getenv("TWO")) {
        forTwo(atoi(getenv("TWO")));
        exit(0);
    }
    if (getenv("PET")) {
        atHome(strdup(getenv("PET")));
        exit(0);
    }
    if (getenv("SPY")) { // SPY="name which spotted;..." is a page of Ivi's book
        for (char *v = strtok(strdup(getenv("SPY")), ";"); v; v = strtok(NULL, ";")) {
            char name[40];
            unsigned k, seen;
            checkedView(sscanf(v, "%39s %u %u", name, &k, &seen) == 3);
            Save p = everywhere;
            p.spied = seen;
            static Game h;
            h = (Game){.p = p, .opt = {.mode = 1, .res = 2, .steady = true}};
            resume(&h, h.p);
            h.notice = 0, h.page = FIELD_GUIDE, h.folioView = LEAF_SPY, h.spying = k;
            for (int t = 0; t < 4; t++)
                __real_frame(&h);
            picture(name);
        }
        exit(0);
    }
    if (getenv("WALK")) {
        walkAbout(strdup(getenv("WALK")));
        exit(0);
    }
    if (getenv("TABLETOP")) { // Buttons pressed at the round table, and ! for a picture
        static Game h;
        Save p = everywhere;
        if (getenv("SNUG"))
            sscanf(getenv("SNUG"), "%i,%i", (int *)&p.snug, (int *)&p.games);
        p.area = SNUG, p.x = 2, p.z = -3;
        h = (Game){.p = p, .opt = {.mode = 1, .res = 2, .steady = true}};
        resume(&h, h.p);
        h.p.x = 2, h.p.z = -3;
        openGames(&h);
        int n = 0;
        for (const char *k = getenv("TABLETOP"); *k; k++) {
            static const char keys[] = "abudlr";
            static const int press[] = {A, B, UP, DOWN, LEFT, RIGHT};
            const char *at = strchr(keys, *k);
            if (*k == 'c')
                h.page = SWATCHES;
            else if (*k == '!') {
                char name[16];
                snprintf(name, sizeof name, "t%d", n++);
                h.poseTime = 400;
                for (int t = 0; t < 3; t++)
                    __real_frame(&h);
                picture(name);
            } else if (h.page == SWATCHES)
                swatchInput(&h, at ? press[at - keys] : 0);
            else
                for (int t = 0; t < (*k == 'w' ? 60 : 1); t++)
                    gamesInput(&h, at ? press[at - keys] : 0);
            if (h.notice)
                h.notice--;
        }
        exit(0);
    }
    const char *faces = getenv("FACES");
    while (faces && *faces) {
        char *end;
        long k = strtol(faces, &end, 10);
        if (end == faces || k < 0 || k >= FOLK_PAGES)
            exit(2);
        helloAll((int)k, (int)k + 1);
        faces = end;
    }
    char *list = strdup(getenv("SIGHTS"));
    for (char *s = strtok(list, ";"); s; s = strtok(NULL, ";")) {
        char name[40];
        int area, clock;
        float y;
        checkedView(sscanf(s, "%39s %d %f %f %f %f %f %d", name, &area, &where.x, &y, &where.z, &toward, &tipped, &clock) == 8);
        Save p = everywhere;
        if (getenv("SNUG")) // The fire, the colors, and what's on the wall
            sscanf(getenv("SNUG"), "%i,%i", (int *)&p.snug, (int *)&p.games);
        if (getenv("YEAR"))
            p.year = WHEEL_SEEN | 7 * YEAR_FOUND | 7 * YEAR_HUNG | YEAR_TURNS | atoi(getenv("YEAR")) << YEAR_NOW;
        if (getenv("DRAWER"))
            p.threads = strtoul(getenv("DRAWER"), NULL, 0);
        if (getenv("HOLLOW")) // How far through Dot's book
            sscanf(getenv("HOLLOW"), "%i,%i", (int *)&p.second, (int *)&p.thanks);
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
            if (getenv("FOE") && hollowOf(area) >= 0) { // How whatever's in there is feeling: wind pulse move stun chill drive quiet song
                Enemy *e = h.enemy + HOLLOW_FOES + hollowOf(area);
                int f[8] = {0};
                sscanf(getenv("FOE"), "%d %d %d %d %d %d %d %d", f, f + 1, f + 2, f + 3, f + 4, f + 5, f + 6, f + 7);
                e->wind = f[0], e->windLength = 52, e->pulse = f[1], e->move = f[2], e->stun = f[3], e->chill = f[4], e->drive = f[5], h.hollow.quiet = f[6], h.hollow.song = f[7], h.p.weapon = STAFF;
                if (f[5])
                    for (int i = 0; i < 9; i++)
                        h.hollow.furrow[i] = (Furrow){{e->x + .3f, e->z + 1 + .9f * i}, 80 - 7 * i};
            }
            if (getenv("FISHES")) // A page of the fish book, with a few caught
                h.page = FISH_BOOK, h.row = atoi(getenv("FISHES")), h.p.longest = 41, h.p.tackle = MET_FATHOM, h.p.shoal[0] = 7 | 52 << 7;
            if (getenv("SAYING"))
                h.page = TALK, h.dialog = atoi(getenv("SAYING")), h.speaking = 200;
            __real_frame(&h);
        }
        placed = false;
        (void)worst;
        picture(name);
    }
    (void)g;
    exit(0);
}
