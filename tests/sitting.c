// Everybody's picture for the Book of Everybody. Each of them stands where they
// always stand, and everything that isn't them is left out.
//
//   SITTERS=folder build/sitting --hidden --bench x.csv --width 640 --seed DIR ...
//
// It writes one transparent-green picture each. tools/faces.py inks them.
#include "expression.h"
#include "humanoid.h"
#include "interface.h"
#include "gl.h"
#include "news.h"
#include "pets.h"
#include "room.h"
#include "skies.h"
#include "amber.h"
#include "petlook.h"
#include <SDL.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>

bool __real_frame(Game *g);
void __real_scene(Game *g);
extern float lensScale;
bool sitting;
static V at;
static float wide, tall;
// Everybody with two legs goes through here, so this knows where they really are
typedef struct {
    V feet;
    float angle;
    int from, to, printed, printedTo;
} Figure;
static Figure figures[60], who;
static int figureCount;
static int pet = -1;
static bool loose; // Anything that isn't a person: whatever is near the spot
static float side; // And which side to look from
void __real_skeleton(Rig *r, const Look *a, V feet, float angle, Pose p);
static void close_(void) {
    if (figureCount && !figures[figureCount - 1].to)
        figures[figureCount - 1].to = nv, figures[figureCount - 1].printedTo = printCount;
}
void __wrap_skeleton(Rig *r, const Look *a, V feet, float angle, Pose p) {
    if (sitting && figureCount < COUNT(figures)) {
        close_();
        figures[figureCount++] = (Figure){feet, angle, nv, 0, printCount, 0};
    }
    __real_skeleton(r, a, feet, angle, p);
}
static bool theirs(float x, float y, float z) {
    return dist(x - at.x, z - at.z) < wide && y > at.y - .3f && y < at.y + tall;
}
// The gold marker over something else to press, floating in front of somebody
static bool marker(const Game *g, const Vertex *v) {
    if (loose && pet < 0)
        for (int i = 0; i < SITES; i++)
            if (i != g->dialog && sites[i].area == g->p.area && dist(v[0].x - sites[i].x, v[0].z - sites[i].z) < .24f && dist(v[1].x - sites[i].x, v[1].z - sites[i].z) < .24f && dist(v[2].x - sites[i].x, v[2].z - sites[i].z) < .24f)
                return true;
    return false;
}
void __wrap_scene(Game *g) {
    figureCount = 0;
    __real_scene(g);
    if (!sitting)
        return;
    if (pet >= 0) {
        nv = printCount = figureCount = 0;
        petSitting(g, pet);
    }
    close_();
    int first = 0, last = nv, firstPrint = 0, lastPrint = printCount;
    float best = 3.2f;
    for (int i = 0; i < figureCount && !loose; i++) {
        const Figure *f = figures + i;
        float d = dist(f->feet.x - at.x, f->feet.z - at.z);
        if (d < best && dist(f->feet.x - g->p.x, f->feet.z - g->p.z) > .1f)
            best = d, who = *f, first = f->from, last = f->to, firstPrint = f->printed, lastPrint = f->printedTo;
    }
    if (loose)
        yaw = side;
    else if (best < 3.2f)
        at = who.feet, yaw = who.angle + PI - .3f;
    int n = 0;
    float low = 1e9f, high = -1e9f, left = 1e9f, right = -1e9f;
    for (int i = first; i + 2 < last; i += 3) {
        const Vertex *v = verts + i;
        if (!theirs(v[0].x, v[0].y, v[0].z) || !theirs(v[1].x, v[1].y, v[1].z) || !theirs(v[2].x, v[2].y, v[2].z) || marker(g, v))
            continue;
        for (int k = 0; k < 3; k++)
{
            float across = (v[k].x - at.x) * cosf(yaw) - (v[k].z - at.z) * sinf(yaw);
            low = fminf(low, v[k].y), high = fmaxf(high, v[k].y), left = fminf(left, across), right = fmaxf(right, across);
        }
        memmove(verts + n, v, 3 * sizeof *v);
        n += 3;
    }
    nv = n;
    n = 0;
    for (int i = firstPrint; i + 2 < lastPrint; i += 3)
        if (theirs(prints[i].point.x, prints[i].point.y, prints[i].point.z)) {
            memmove(prints + n, prints + i, 3 * sizeof *prints);
            n += 3;
        }
    printCount = n;
    float span = fminf(high - low, 1.5f), middle = high - span / 2 + .06f, r = 1.02f * span / (2 * .5515f) + .35f;
    if (loose) { // All of it, whatever shape it is
        float over = (left + right) / 2;
        r = 1.1f * fmaxf(high - low, .75f * (right - left)) / (2 * .5515f) + wide * .7f, middle = (high + low) / 2;
        at.x += over * cosf(yaw), at.z -= over * sinf(yaw);
    }
    pitch = .06f;
    lensScale = 1;
    eye = (V){at.x - r * sinf(yaw), middle + r * sinf(pitch), at.z - r * cosf(yaw)};
}
static void keep(const char *name) {
    static unsigned char ink[640 * 480 * 4];
    char path[300];
    snprintf(path, sizeof path, "%s/%s.bmp", getenv("SITTERS"), name);
    ReadPixels(0, 0, 640, 480, GL_RGBA, GL_UNSIGNED_BYTE, ink);
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 640, 480, 32, SDL_PIXELFORMAT_RGBA32);
    for (int j = 0; j < 480; j++)
        memcpy((char *)s->pixels + 2560 * j, ink + 2560 * (479 - j), 2560);
    SDL_SaveBMP(s, path);
    SDL_FreeSurface(s);
}
typedef struct {
    const char *name;
    int site, pet; // The pet, plus one
    V at;
    float wide, tall, side;
    int day;
} Extra;
static const Extra *extra;
static void sit(const Save *p, int site, const char *name) {
    static Game g;
    const char *only = getenv("SITTER");
    if (only && strcmp(only, name))
        return;
    loose = extra && extra->wide;
    g = (Game){.p = *p, .opt = {.mode = 1, .res = 2, .steady = true}};
    Site s = sites[site];
    g.p.area = s.area, g.p.x = s.x, g.p.z = s.z + 1.6f, g.p.yaw = PI;
    g.p.clock = 21600; // Mid-morning
    g.p.sunrises = extra ? extra->day : g.p.sunrises;
    g.p.amber |= MET_IRIS | IN_YARD;
    if (site >= OSIER_STEPS && site <= NELLS_WINDOW)
        g.p.lake = OSIER_BITS;
    if (site == SIVREN || site == MINCE || site == MALKA || site == RUSK_PORTER || site == VESKA) {
        g.p.ember |= ENTERED_EMBER;
        g.p.ashbank = FOUND_ASHBANK | MET_WINNOW | READ_CROWN | OVEN_COLD | FOUND_CUT |
                      MET_SENNET | TRIED_ROAD | BASKET_READY | COURAGE_ROAD | BREAD_RISEN;
        g.p.bellows = GREY_ARRIVAL | MET_PELLEN | OPENED_PACK | HELD_PACK | SEEN_BELLOWS |
                      SEEN_UPPER | BOTH_HEARTS | SAW_RETURN | MET_NERIS | BOX_OPEN | GREY_RETURN;
        g.p.debt = CASE_BEGUN;
        if (site == MALKA || site == RUSK_PORTER || site == VESKA) {
            g.p.debt = CASE_BEGUN | 15u * CASE_NOTE | DEBT_FIRE | DEBT_PEAL | ENTERED_NAVE |
                     UP_TO_PRISM | PRISM_STEP | AT_THE_WELL | 2 * GUTTER_STEP |
                     WEIGHED_DROP | DEBT_THEORY | BILL_STRUCK;
            g.p.furnace = TO_THE_WORKS | (site == RUSK_PORTER ? SAW_STORE : 0);
            if (site == VESKA) {
                g.p.furnace |= THREE_COLD | TWO_WARM | LOAD_DIVERTED | FIRST_JAW | TWIN_JAWS | WHEEL_STEP;
                g.p.audience = INTO_RELAY | SEEN_WALK;
            }
        }
    }
    if (site == PELLEN || site == NERIS) {
        g.p.ember |= ENTERED_EMBER;
        g.p.ashbank = FOUND_ASHBANK | MET_WINNOW | READ_CROWN | OVEN_COLD | FOUND_CUT |
                      MET_SENNET | TRIED_ROAD | BASKET_READY | COURAGE_ROAD | BREAD_RISEN;
        g.p.bellows = GREY_ARRIVAL | MET_PELLEN | HELD_PACK | OPENED_PACK | SEEN_BELLOWS;
    }
    if (site == WINNOW || site == LINT || site == SENNET) {
        g.p.ember |= ENTERED_EMBER;
        g.p.ashbank = FOUND_ASHBANK | (site == SENNET ? FOUND_CUT : 0);
    }
    if (site == CRESS) {
        g.p.lake |= SAW_OSIER;
        g.p.deep |= ENTERED_DEEP | MET_NOD | MET_TUCK | HUNG_PANS | KNOWS_GLOW;
        g.p.school = ENTERED_GLASS;
        assert(schoolOpen(&g.p));
    }
    if (site == MAUD) {
        g.p.lamps = LAMPS_KEPT;
        g.p.thirdCup = CASE_BEGUN | CASE_NOTES*CASE_NOTE | CUP_PAIRS | FOUND_HOIST |
            WEIGHED_IN | BOTH_THREADS | LEFT_DRUM | RIGHT_DRUM | LOWER_PIN | MAUD_SAFE;
    }
    if (site == SNOW_HEAP)
        g.p.skies |= 3u << SNOW_ROLLED;
    if (site == WINKLE || site == EBB)
        g.p.calls = 0;
    resume(&g, g.p);
    s = liveSite(&g, site);
    if (!loose && !(extra && extra->pet))
        g.p.x = s.x, g.p.z = s.z + 1.6f, g.view.x = g.p.x, g.view.z = g.p.z + 2;
    at = (V){s.x, surface(s.area, s.x, s.z), s.z};
    wide = .95f, tall = 2.6f;
    pet = extra ? extra->pet - 1 : -1;
    if (loose)
        at = extra->at, wide = extra->wide, tall = extra->tall, side = extra->side;
    g.page = TALK, g.dialog = site;
    snprintf(g.msg, sizeof g.msg, "Hold still.");
    who = (Figure){0};
    for (int i = 0; i < 3; i++) {
        if (who.from != who.to) { // Come closer, or they're only drawn the way they look from far off
            g.p.yaw = who.angle + PI - .3f, g.view.orbit = 0;
            g.view.x = who.feet.x - 1.7f * sinf(g.p.yaw), g.view.z = who.feet.z - 1.7f * cosf(g.p.yaw), g.view.y = who.feet.y + 1.4f;
        }
        g.poseTime = site == DABBLE ? 260 : site >= KIND_SIT && site < KIND_HOME ? KIND_TURN * KIND_NOTES * 2 + 66 - 97 * (site - KIND_SIT) : 200; // Mid-blink at the usual moment
        g.tick = 200;
        g.speaking = 200;
        g.folk[actorIndex(site) < 0 ? 0 : actorIndex(site)].at = (Point){s.x, s.z};
        sitting = true;
        if (!__real_frame(&g))
            fprintf(stderr, "No picture of %s\n", name);
    }
    keep(name);
    sitting = false;
}
// PAGES as well, and it reads the book instead. "row:view" each, or "sections".
static void read_(const Save *p, char *list) {
    static Game g;
    for (char *w = strtok(list, ","); w; w = strtok(NULL, ",")) {
        int row = 0, view = LEAF_SECTIONS;
        sscanf(w, "%d:%d", &row, &view);
        g = (Game){.p = *p, .opt = {.mode = 1, .res = 2, .steady = true}};
        resume(&g, g.p);
        if (view != LEAF_PAGE || row % 2) // Some of them known, to see both
            for (int k = 0; k < FOLK_PAGES; k++)
                g.p.folkMet[k / 32] |= (unsigned)(k * 7 % 10 < 7) << k % 32, g.p.folkKnown[k / 32] |= (unsigned)(k * 7 % 10 < 5) << k % 32;
        g.page = FIELD_GUIDE, g.row = row, g.folioView = view;
        __real_frame(&g);
        __real_frame(&g);
        char name[40];
        snprintf(name, sizeof name, "page_%d_%d", row, view);
        keep(name);
    }
}
bool __wrap_frame(Game *g) {
    if (!getenv("SITTERS"))
        return __real_frame(g);
    static Save p;
    assert(load(0, &p) == SLOT_READY);
    if (getenv("PAGES")) {
        for (int k = LEAF_FOLK; k < PLATE_COUNT; k++)
            folkFits(k);
        read_(&p, strdup(getenv("PAGES")));
        static Game h; // And the stand, by the cottage wall
        h = (Game){.p = p, .opt = {.mode = 1, .res = 2, .steady = true}};
        h.p.area = HOME, h.p.flags |= DEED, h.p.clock = 21600;
        h.p.folkMet[0] = h.p.folkMet[1] = ~0u;
        for (int id = 1; id < FURNITURE_IDS; id++)
            if ((h.p.room.item[id] & 255) >= BAY_FIRST)
                h.p.room.item[id] = PUT_AWAY;
        h.p.room.item[BOOK_STAND] = BAY_FIRST + 2;
        h.p.x = 3.3f, h.p.z = -.1f, h.p.yaw = 1.35f;
        resume(&h, h.p);
        for (int i = 0; i < 40; i++)
            __real_frame(&h);
        keep("stand");
        exit(0);
    }
    for (int i = 0; i < NEWS_FOLK; i++) {
        char name[40];
        snprintf(name, sizeof name, "%02d", i);
        sit(&p, newsSite(i), name);
    }
    static const Extra extras[] = {
        {"dace", DACE, .day = 1},
        {"maud", MAUD, .day = 1},
        {"cress", CRESS, .day = 1}, {"pinda", PINDA, .day = 1}, {"tavi", TAVI, .day = 1},
        {"netty", NETTY, .day = 1}, {"venn", VENN, .day = 1}, {"hester", HESTER, .day = 1},
        {"jemima", JEMIMA_CART, .day = 1},
        {"veska", VESKA, .day = 1},
        {"malka", MALKA, .day = 1}, {"rusk", RUSK_PORTER, .day = 1},
        {"sivren", SIVREN, .day = 1}, {"mince", MINCE, 0, {5.5f, 1.206f, -4.557f}, .83f, .81f, -.43f, 1},
        {"pellen", PELLEN, .day = 1}, {"neris", NERIS, .day = 1},
        {"winnow", WINNOW, .day = 1}, {"lint", LINT, .day = 1}, {"sennet", SENNET, .day = 1},
        {"judge0", SHOW_JUDGE, .day = 0}, {"judge1", SHOW_JUDGE, .day = 1}, {"judge2", SHOW_JUDGE, .day = 2}, {"judge4", SHOW_JUDGE, .day = 4}, {"judge5", SHOW_JUDGE, .day = 5},
        {"judge3", SHOW_JUDGE, 0, {-3.1f, .62f, -28.3f}, .5f, 1.35f, -.6f, 3},
        {"stellum", STELLUM, 1, {-.46f, .3f, 0}, 1, 2, .2f, 1}, {"claude", CLAUDE, 2, {-.46f, .3f, .1f}, 1, 2, .1f, 1},
        {"sasha", SASHA, 3, {-.46f, .3f, .3f}, 1.4f, 2, .3f, 1}, {"andarna", ANDARNA, 4, {-.46f, .3f, .2f}, 1.3f, 2, .1f, 1},
        {"gerald", WINKLE, 0, {-.9f, 1.231f, 1.65f}, .5f, .7f, -.1f, 1},
        {"old_moss", LULL, 0, {5.05f, .35f, -1}, 2.3f, 1.2f, 1.4f, 1},
        {"ebbs_cat", EBB, 0, {0, .47f, 3.75f}, .5f, .8f, .2f, 1},
        {"barometer", WEATHER_HEN, 0, {-35.1f, 1, -29.5f}, .5f, 1, .3f, 1},
        {"snowman", SNOW_HEAP, 0, {-39.5f, .3f, -31.6f}, 1.3f, 2.4f, PI - .2f, 8},
        {"pocket", POCKET, 0, {-5.6f, .85f, -16.2f}, .5f, 1.5f, PI + .4f, 1},
        {"nought", NOUGHT, 0, {0, 0, 0}, 1.4f, 2.4f, PI + .2f, 1},
        {"iris", IRIS_WAIN, .day = 1}, {"jory", JORY, .day = 1}, {"quaver", QUAVER, .day = 1},
        {"barley", BARLEY_KEEPER, .day = 1}, {"tumble", TUMBLE, .day = 1}, {"crumb", CRUMB_BAKER, .day = 1}, {"fret", FRET, .day = 1},
        {"galosh", GALOSH, .day = 1}, {"vellum", VELLUM, .day = 1}, {"plum", BOSUN_PLUM, .day = 1}, {"titter", TITTER, .day = 1},
        {"teasel", TEASEL, .day = 1}, {"rill", RILL_BUILDER, .day = 1}, {"rue", LITTLE_RUE, .day = 1}, {"nell", NELLS_WINDOW, .day = 1},
        {"parcel", PARCEL, 0, {4.4f, .03f, -14.2f}, 2.5f, 3.6f, PI - .75f, 1}, {"scorch", SCORCH, 0, {-3.4f, .03f, 10.8f}, 2.5f, 3.6f, PI + 2.95f, 1}, {"bluebell", BLUEBELL, 0, {14.2f, .03f, 9.6f}, 2.5f, 3.6f, PI - .55f, 1}, {"rusty", KIND_SIT + KIND_RUSTY, 0, {8.6f, .03f, 20}, 2.5f, 3.6f, PI - .35f, 1}, {"fizz", KIND_SIT + KIND_FIZZ, 0, {15.4f, .03f, 12.3f}, 2.5f, 3.6f, PI - .4f, 1}, {"sleet", KIND_SIT + KIND_SLEET, 0, {.6f, .03f, -8}, 2.5f, 3.6f, PI + .95f, 1}, {"little_ones", LITTLE_ONES, 0, {0, 0, 6.8f}, .55f, 1.35f, PI + .3f, 1},
        {"express", EXPRESS, 0, {-2.55f, 1, .7f}, .42f, .74f, -.75f, 1}, {"billow", BILLOW, .day = 1}, {"nutmeg", NUTMEG, .day = 1}, {"bobbin", BOBBIN, .day = 1}, {"quoits", QUOITS, .day = 1}, {"bodge", BODGE, .day = 1}, {"parsnip", PARSNIP, 0, {4.3f, 0, -12.6f}, .95f, 1.55f, .6f, 1},
        {"dabble", DABBLE, .day = 1}, {"tiddle", TIDDLE, .day = 1}, {"spout", MRS_SPOUT, .day = 1}, {"bilge", BILGE, .day = 1},
        {"thimble", THIMBLE, .day = 1}, {"grub", GRUB, .day = 1}, {"pockets", POCKETS, .day = 1}, {"whatsername", WHATSERNAME, .day = 1}, {"doohickey", DOOHICKEY, .day = 1}, {"soandso", SOANDSO, .day = 1}, {"overhead", OVERHEAD, .day = 1}, {"upsy", UPSY, .day = 1}, {"loft", UNCLE_LOFT, .day = 1}, {"puff", SMALL_CLOUD, 0, {4.4f, 0, -4.2f}, .75f, 1.25f, PI + .3f, 1},
        {"mizzle", MIZZLE, .day = 1}, {"rumble", RUMBLE, 0, {4.3f, .1f, 1.2f}, .5f, 1.5f, PI - .12f, 1},
        {"flannel", FLANNEL, 0, {-4.4f, .35f, -.3f}, 1.15f, 2, 2.04f + PI + .15f, 1}, {"hanky", HANKY, 0, {3.9f, .3f, -2.2f}, .75f, 1.3f, 1.35f, 1}, {"picnickers", PICNICKERS, 0, {8.25f, .02f, -4.9f}, 1.1f, .9f, 1.2f, 1}, {"dudgeon", BOOM_BOX, 0, {-5, 1.05f, 1.7f}, .95f, 1.9f, 2.02f + PI + .1f, 1}, {"wobble", WOBBLE, 0, {8.6f, .02f, .4f}, .8f, 1.6f, 1.2f, 1},
        {"trumpet", OSIER_GOOSE, 0, {2.5f, 0, 6.75f}, .55f, 1.3f, PI + .6f, 1}};
    for (int i = 0; i < COUNT(extras); i++) {
        Extra e = extras[i];
        p.kinds = e.site >= KIND_SIT && e.site < KIND_HOME ? KINDS_ASKED : e.site >= WIND_BOARD && e.site <= WIND_END ? KIND_BITS : 0; // Out visiting, or it's all steam
        p.winds = e.site >= WIND_BOARD && e.site <= WIND_END ? WINDS_ASKED | EVERY_LABEL : 0;
        p.peak = e.site == MUTTER_FOLK || e.site == BOOM_BOX ? PEAK_BITS : 0;
        if (p.peak)
            p.winds = WINDS_ASKED | EVERY_LABEL | EVERY_HOOK | SKY_PICKED | WINDS_TOLD | (e.site == BOOM_BOX ? SKY_STORMY * SKY_TODAY : 0);
        if (e.site == NOUGHT)
            e.at = (V){sites[NOUGHT].x, 0, sites[NOUGHT].z};
        if (sites[e.site].area == FIELD)
            e.at.y += ground(e.at.x, e.at.z);
        if (e.site == SHOW_JUDGE) {
            Save q = p;
            for (int who = e.day; q.sunrises = e.day, judgeToday(&q) != who;)
                e.day++;
        }
        extra = &e;
        sit(&p, e.site, e.name);
    }
    exit(0);
}
