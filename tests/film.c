// Films everybody standing about: nobody near, somebody walking up, a chat, and
// then left alone again. It measures every hand, boot and head at every tick, so
// that nobody jumps, snaps round or skates.
//
//   FILM=folder [WHO=3,9] build/film --hidden --bench x.csv --width 480 --trace build/hunt.txt --frames 5
//
// Without WHO it only measures. With it there are pictures, every ninth of a second.
#include "catalogues.h"
#include "expression.h"
#include "manners.h"
#include "dungeon.h"
#include "humanoid.h"
#include "interface.h"
#include "gl.h"
#include "news.h"
#include "conversations.h"
#include "room.h"
#include <SDL.h>
#include <assert.h>
#include <stdlib.h>
#include <string.h>

bool __real_frame(Game *g);
void __real_scene(Game *g);
void __real_skeleton(Rig *r, const Look *a, V feet, float angle, Pose p);
extern float lensScale;
bool sitting;
enum { POINTS = 7 };
static V at;
static float home;
static int beast = -1; // BEASTS films the wild ones instead
static bool found, pictures, looking;
static float closest;
static int from, to, printed, printedTo;
static V spots[POINTS];
static float facing;
static bool talkingNow, seatedNow;

static void done(void) {
    if (from >= 0 && to < 0)
        to = nv, printedTo = printCount;
}
void __wrap_skeleton(Rig *r, const Look *a, V feet, float angle, Pose p) {
    __real_skeleton(r, a, feet, angle, p);
    if (!sitting)
        return;
    if (looking) {
        float d = dist(feet.x - at.x, feet.z - at.z);
        if (d < closest)
            closest = d, spots[0] = feet;
        return;
    }
    done();
    if (found || dist(feet.x - at.x, feet.z - at.z) > .06f)
        return;
    found = true;
    from = nv, printed = printCount, to = -1;
    facing = angle;
    talkingNow = p.talking, seatedNow = p.seated;
    const Joint *j = r->pose;
    spots[0] = transform(j + NECK, (V){0, 1.6f, .2f});
    spots[1] = grip(r, 0), spots[2] = grip(r, 1);
    spots[3] = transform(j + BOOT_L, (V){-.12f, .05f, .05f});
    spots[4] = transform(j + BOOT_R, (V){.12f, .05f, .05f});
    spots[5] = transform(j + RIBS, (V){0, 1.1f, .2f});
    spots[6] = transform(j + WAIST, (V){0, .85f, .15f});
}
void __wrap_scene(Game *g) {
    found = false, from = to = -1;
    __real_scene(g);
    if (!sitting)
        return;
    if (beast >= 0) { // One animal, and you going slowly past its nose
        float t = g->poseTime * DT, u = (g->poseTime % 1400) / 1400.f;
        nv = printCount = 0;
        beholder = (V){6 - 12 * u, 0, 2.2f};
        wildModel(beast, (V){0}, .5f, t, 0, 0, 1, (Point){0}, 0);
        lensScale = 1;
        yaw = PI, pitch = .16f;
        float back = beast == WIND_FAWN || beast == FLINT_IBEX ? 5.4f : 3.2f;
        eye = (V){0, back * .16f + (back > 4 ? 1.1f : .5f), back};
        return;
    }
    done();
    if (!pictures || from < 0)
        return;
    nv = to - from, printCount = printedTo - printed;
    memmove(verts, verts + from, nv * sizeof *verts);
    memmove(prints, prints + printed, printCount * sizeof *prints);
    lensScale = 1;
    yaw = home + PI - .5f, pitch = .1f;
    eye = (V){at.x - 2.5f * sinf(yaw), at.y + 1.2f, at.z - 2.5f * cosf(yaw)};
}
static void keep(int who, int n) {
    static unsigned char ink[640 * 480 * 4];
    char path[300];
    snprintf(path, sizeof path, "%s/%02d-%03d.bmp", getenv("FILM"), who, n);
    ReadPixels(0, 0, 640, 480, GL_RGBA, GL_UNSIGNED_BYTE, ink);
    SDL_Surface *s = SDL_CreateRGBSurfaceWithFormat(0, 640, 480, 32, SDL_PIXELFORMAT_RGBA32);
    for (int j = 0; j < 480; j++)
        memcpy((char *)s->pixels + 2560 * j, ink + 2560 * (479 - j), 2560);
    SDL_SaveBMP(s, path);
    SDL_FreeSurface(s);
}
static int missing;
static const char *const spotNames[] = {"head", "left hand", "right hand", "left boot", "right boot", "chest", "hips"};
static bool act(const Save *p, int who) {
    static Game g;
    int site = newsSite(who);
    printf("film %d is %s\n", who, sites[site].name);
    g = (Game){.p = *p, .opt = {.mode = 1, .res = 2, .steady = true}};
    g.p.clock = 21600;
    g.p.amber |= MET_IRIS | IN_YARD;
    Site s = sites[site];
    g.p.area = s.area, g.p.x = s.x, g.p.z = s.z + 1.6f, g.p.yaw = PI;
    resume(&g, g.p);
    s = liveSite(&g, site);
    int resident = actorIndex(site);
    float z = behindCounter(site, s.z);
    at = (V){s.x, surface(s.area, s.x, z), z};
    V last[POINTS];
    float was = 0, most[POINTS] = {0}, spin = 0, swing = 0, handsLow = 1e9f, handsHigh = -1e9f;
    int seen = 0, when[POINTS] = {0}, spoke = 0;
    sitting = true;
    // Some of them stand a little way from where you talk to them
    looking = true, closest = 2.6f;
    g.p.z = s.z + 7.5f, g.page = PLAY, g.poseTime = 200;
    // From over their heads. The game leaves out whoever's right in front of the lens
    g.view.x = at.x, g.view.z = at.z + 2.6f, g.view.y = at.y + 3;
    __real_frame(&g);
    looking = false;
    if (closest < 2.6f)
        at = spots[0];
    snprintf(g.msg, sizeof g.msg, "You came all this way? On foot? Sit down, sit down. I'll tell you the whole of it, and then you can tell me yours.");
    enum { APPROACH = 260, TALKING = 440, LEAVING = 900, END = 1700 };
    for (int t = 0; t < END; t++) {
        // Away, up to them, a chat, off again and round the side
        float far = t < 80 ? 7.5f : t < APPROACH ? 7.5f - 5.9f * (t - 80) / 180 : t < LEAVING ? 1.6f : 1.6f + 5.9f * fminf(1, (t - LEAVING) / 180.f);
        float side = t < LEAVING ? .4f : 1.5f;
        g.p.x = s.x + far * sinf(side), g.p.z = s.z + far * cosf(side), g.p.yaw = side + PI;
        g.view.x = at.x + 2.6f * sinf(side), g.view.z = at.z + 2.6f * cosf(side), g.view.y = at.y + 1.5f;
        bool chat = t >= TALKING && t < LEAVING;
        g.page = chat ? TALK : PLAY, g.dialog = chat ? site : -1, g.speaking = chat ? t - TALKING : 0;
        g.poseTime = 4000 + t, g.tick = 4000 + t;
        if (resident >= 0)
            g.folk[resident].at = (Point){s.x, s.z};
        __real_frame(&g);
        if (!found) {
            seen = 0;
            continue;
        }
        if (!t)
            home = facing;
        if (seen++ && (resident < 0 || (t != TALKING && t != LEAVING))) { // The picture cuts to their face, then
            for (int i = 0; i < POINTS; i++) {
                float d = sqrtf((spots[i].x - last[i].x) * (spots[i].x - last[i].x) + (spots[i].y - last[i].y) * (spots[i].y - last[i].y) + (spots[i].z - last[i].z) * (spots[i].z - last[i].z));
                if (d > most[i])
                    most[i] = d, when[i] = t;
            }
            float a = fabsf(remainderf(facing - was, 2 * PI));
            spin = fmaxf(spin, a), swing += a;
        }
        spoke += talkingNow;
        if (chat)
            for (int i = 1; i < 3; i++)
                handsLow = fminf(handsLow, spots[i].y - at.y), handsHigh = fmaxf(handsHigh, spots[i].y - at.y);
        memcpy(last, spots, sizeof last);
        was = facing;
        if (pictures && t % 7 == 0)
            keep(who, t);
    }
    sitting = false;
    if (seen < 2) {
        printf("film %d nobody drawn\n", who);
        missing++;
        return true;
    }
    bool fine = true;
    for (int i = 0; i < POINTS; i++) // Seven or eight meters a second, which is a quick wave
        if (most[i] > .13f) {
            printf("film %d %s jumps %.3f m at %d\n", who, spotNames[i], most[i], when[i]);
            fine = false;
        }
    if (spin > .13f) {
        printf("film %d snaps round %.2f rad in one tick\n", who, spin);
        fine = false;
    }
    if (site != EIDER && (!spoke || handsHigh - handsLow < .12f)) { // Eider's asleep
        printf("film %d talks like a post: spoke %d, hands %.2f to %.2f\n", who, spoke, handsLow, handsHigh);
        fine = false;
    }
    printf("film %d %s turn %.2f fastest %.3f head %.3f hands %.3f %.3f boots %.3f %.3f\n", who, fine ? "fine" : "BAD", swing, spin, most[0], most[1], most[2], most[3], most[4]);
    return fine;
}
static const Save everywhere = {.spied = (1u << OUTINGS) - 1, .news = TEST_NEWS, .pot = 63 << STAR_JAM, .show = BEEN_TO_SHOW | 6u << RED_RIBBONS | 3u << JUDGES_PLEASED, .showbook = RED_RIBBON << BEST_RIBBON, .tackle = MET_FATHOM | OWNS_FLOAT, // Ten fish, all of them small
                                .shoal = {4 | 30 << 7 | 14 << 14 | 20 << 21, 18 | 22 << 7 | 10 << 14 | 10 << 21, 12 | 12 << 7}, .cottage = 127, .company = 7 | 63 * DID_FAVOR, .club = IN_CLUB | 15u << CLUB_MARKS | 15u << (CLUB_MARKS + 7) | 15u << (CLUB_MARKS + 14), .homes = 63 | ALL_KITTENS | MET_TIBB | CATS_HOME, .z = -27, .hp = 100, .area = FIELD, .gold = 2000, .xp = 900, .flags = ARMED | BOSS | HATCH | PAID | DEED, .puzzle = 3, .weapon = SWORD,
                                .knock = ENTERED_BOUGH | MET_JOSS, .frost = FROST_KNOWN, .crypt = CRYPT_BITS, .briar = BRIAR_BITS, .wild = WILD_BITS, .court = COURT_BITS,
                                .inn = INN_OPENED | (CELLAR_HOARD * 2 - READ_CELLAR) | (HIRED_FIG * 2 - 1),
                                .hold = HOLD_BITS, .march = MARCH_BITS, .marchSites = MARCH_SIGHTS, .choir = (CHOIR_BITS & ~BELL_CHOSEN) | BELL_HOME, .ember = EMBER_BITS & ~SEAM_TODAY, .deep = DEEP_BITS,
                                .coast = COAST_BITS, .city = CITY_BITS, .table = TABLE_BITS & ~RETURNED_HOURS, .skies = 0x1ff, .pets = 15u * MET_PET | 4u << BOND | 4u << (BOND + 3) | 4u << (BOND + 6) | 3u << LESSONS, .heardTunes = TEST_TUNES, .bells = 1, .calls = 4095, .visits = TOAST_SHARE - 1, .sunrises = 1, .frames = FRAMES_BITS, .arms = SAW_CELLAR | MET_VELVET | 0xff, .oddities = ODD_BITS, .keeping = 0xffffff | 7u * SET_SHOWN, .snow = MET_YARA | WOKE_RIME | RANG_GONG, .suns = SUNS_ALL, .isles = LOOKED_UP * 2 - 1, .teapot = FIFTH_UP * 2 - 1, .gully = (GULLY_BITS & ~(HAD_SUPPER | 7 * GAVE_BACK)) | BORROWED * GAVE_BACK,
                                .wildLife = {WILLOWS_DISTRICT | ACTION_NOTED, GREYWATER | ACTION_NOTED, WHITE_SPINE | ACTION_NOTED, ROOT_EDGE | ACTION_NOTED,
                                             BOUGH_PATHS | ACTION_NOTED, EMBER_TOWN | ACTION_NOTED, SHINING_SHORE | ACTION_NOTED, CAPITAL_STREETS | ACTION_NOTED}};
bool __wrap_frame(Game *g) {
    if (!getenv("FILM"))
        return __real_frame(g);
    static Save p;
    if (load(0, &p) != SLOT_READY) // Somebody who's been everywhere
        p = everywhere;
    if (getenv("BEASTS")) {
        static Game h;
        h = (Game){.p = p, .opt = {.mode = 1, .res = 2, .steady = true}};
        h.p.clock = 21600;
        resume(&h, h.p);
        for (beast = 0; beast < KINDS; beast++)
            for (int t = 0; t < 1400; t += 14) {
                h.poseTime = h.tick = 1400 + t, h.page = PLAY;
                sitting = true;
                __real_frame(&h);
                keep(beast, t);
            }
        exit(0);
    }
    int bad = 0, count = 0;
    char *list = getenv("WHO");
    if (list) {
        pictures = !getenv("MEASURE");
        for (char *w = strtok(strdup(list), ","); w; w = strtok(NULL, ","))
            bad += !act(&p, atoi(w)), count++;
    } else
        for (int i = 0; i < NEWS_FOLK; i++)
            bad += !act(&p, i), count++;
    if (!list && missing > 12) { // Dragons and lamplighters have bones of their own
        printf("FAIL %d people couldn't be found to film\n", missing);
        bad++;
    }
    printf("%s %d people filmed, %d moved badly\n", bad ? "FAIL" : "PASS", count - missing, bad);
    exit(bad > 0);
}
