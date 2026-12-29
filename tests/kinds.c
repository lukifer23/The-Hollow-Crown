#include "conversations.h"
#include "dragonroads.h"
#include <stdlib.h>
#include <string.h>

// Six kinds of dragon, three things each, and one of them's going to sneeze.
static Game t;
static void start(unsigned bits, int area) {
    Save p = beforeCrosswinds();
    p.hop = SAW_HILL | MET_BILLOW | EVERY_CLOCK | EVERY_FIND | EVERY_HILL_LAMP, p.post = POST_BITS, p.warm = WARM_BITS, p.kinds = bits, p.winds = p.peak = 0, p.sunrises = 1;
    p.area = area, p.x = 0, p.z = area == WARM_ROCK ? -15.6f : area == HOP_HILL ? -9 : 0, p.yaw = 0;
    const Save want = p;
    t = (Game){.p = p, .opt = {.mode = 1}};
    resume(&t, t.p);
    t.p.area = want.area, t.p.x = want.x, t.p.z = want.z, t.p.sunrises = 1, t.page = PLAY;
    step(&t, (Cmd){0});
}
static void readable(const char *line) {
    if (strlen(line) > 157 || strchr(line, '%')) {
        fprintf(stderr, "%d letters: %s\n", (int)strlen(line), line);
        abort();
    }
    for (const char *c = line; *c; c++)
        assert(*c >= ' ' && *c <= '~');
}
static void at(int site) {
    const Site s = sites[site];
    t.p.area = s.area, t.p.x = s.x, t.p.z = s.z, t.page = PLAY;
    assert(kindSiteOpen(&t.p, site));
    interact(&t, site);
    if (t.page == TALK)
        readable(t.msg);
}
// Ivi already has something to give the traveler. A newly available
// dragon lesson should wait until the job on the needle has been heard.
static void returningToIvi(void) {
    start(0, FIELD);
    t.p.listener = DRUM_TAPPED | 3 | BAND_READ | ROOT_FOUND | WHITE_SKETCH |
                   (LAST_STOP << WALK_SHIFT) | WINTER_WORD;
    t.p.hillside = t.p.nightlight = kinds[KETTLE_CRAB].stamp;
    trackQuest(&t, Q_LISTENER);
    assert(valid(&t.p) && kindsOpen(&t.p) && goal(&t)->site == HEALER);
    int xp = t.p.xp;
    interact(&t, HEALER);
    assert(t.page == TALK && t.wild.ivi == IVI_CLOAK && completed(&t.p, Q_LISTENER) && !t.p.kinds &&
           t.p.xp == xp + 38 && strstr(t.msg, "cloak"));
    step(&t, (Cmd){.hit = B});
    interact(&t, HEALER);
    assert(t.p.kinds == KINDS_ASKED && t.p.xp == xp + 63 && strstr(t.msg, "DRAGON") &&
           t.wild.ivi == IVI_DRAGONS);
    step(&t, (Cmd){.hit = B});
    interact(&t, HEALER);
    assert(t.p.xp == xp + 63 && t.wild.ivi == IVI_CHAT);
    for (int i = 0; i < 3; ++i) {
        start(0, FIELD);
        t.p.hillside = kinds[KETTLE_CRAB].stamp;
        t.p.sketches = 15;
        t.p.softStep = i == 1;
        trackQuest(&t, i == 0 ? Q_WILD : i == 1 ? Q_TOR : Q_KINDS);
        assert(valid(&t.p) && goal(&t)->site == HEALER);
        interact(&t, HEALER);
        assert(t.page == TALK && (i == 2 ? t.p.kinds == KINDS_ASKED : !t.p.kinds));
        if (!i)
            assert(t.p.softStep && t.wild.ivi == IVI_STEPS);
        if (i == 1) {
            step(&t, (Cmd){.hit = Y});
            assert(t.page == FIELD_GUIDE && t.wild.binding);
            step(&t, (Cmd){.hit = A});
            assert(t.wild.ivi == IVI_LAMP && completed(&t.p, Q_TOR));
            int reward = t.p.xp;
            step(&t, (Cmd){.hit = Y});
            step(&t, (Cmd){.hit = A});
            assert(t.wild.ivi == IVI_PATTERN && t.p.xp == reward);
        }
    }
}

static void asking(void) {
    returningToIvi();
    start(0, FIELD);
    assert(kindsOpen(&t.p) && kindChapter(&t.p)->task.site == HEALER && !kindAsk(&t, SMITH));
    for (int i = KIND_SIT; i <= KIND_END; i++)
        assert(!kindSiteOpen(&t.p, i));
    for (int i = 0; i < KIND_COUNT; i++)
        assert(kindPlace(&t.p, i) == WARM_ROCK);
    const char *said = kindAsk(&t, HEALER);
    assert(said && t.p.kinds == KINDS_ASKED && t.p.tracked == Q_KINDS && !kindAsk(&t, HEALER) && valid(&t.p));
    readable(said);
    // Somewhere to stand by all of them, and nobody's landed on anything
    for (int i = 0; i < KIND_COUNT; i++) {
        const Site *s = sites + KIND_SIT + i;
        const KindSpot *k = kindSpots + i;
        t.p.area = s->area, t.p.x = s->x, t.p.z = s->z;
        if (occupied(&t, s->area, s->x, s->z, .32f) || solid(s->area, s->x, s->z, .32f) || (i != KIND_BLUEBELL && solid(s->area, k->x, k->z, 1.2f))) {
            fprintf(stderr, "%s is in the way\n", s->name);
            abort();
        }
        const float far = dist(s->x - k->x, s->z - k->z);
        assert(far > k->r + .32f && far < 2.9f);
        assert(kindSiteOpen(&t.p, KIND_SIT + i) && kindPlace(&t.p, i) == s->area);
        assert(i == KIND_BLUEBELL || (occupied(&t, s->area, k->x, k->z, .32f)));
        t.p.x = k->x, t.p.z = k->z; // If you're already there, they wait for you to move
        assert(i == KIND_BLUEBELL || !kindBlocks(&t, s->area, k->x + .1f, k->z, .32f));
    }
    start(0, FIELD); // It all comes after Warm Rock
    t.p.warm = GOT_REPLY;
    assert(!kindsOpen(&t.p) && !kindAsk(&t, HEALER) && kindTask(&t.p, Q_KINDS));
    t.p.kinds = KINDS_ASKED;
    assert(!validKinds(&t.p));
    puts("PASS six blank pages, and room for six dragons");
}
static void waitFor(int who, int act) { // They'll always do it again
    for (int n = 0; kindAct(t.poseTime + 97 * who) != act; n++) {
        assert(n < 2 * KIND_TURN * KIND_NOTES && t.page == WATCH_PAGE);
        step(&t, (Cmd){0});
    }
}
static void sitting(void) {
    start(KINDS_ASKED, FIELD);
    for (int n = 0; n < KIND_COUNT; n++) {
        const int i = KIND_COUNT - 1 - n; // Any order you like
        for (int k = 0; k < KIND_NOTES; k++)
            readable(kindNotes[i][k].clue), readable(kindNotes[i][k].note);
        at(KIND_SIT + i);
        assert(t.page == TALK && !kindNoted(&t.p, i));
        at(KIND_SIT + i);
        assert(t.page == WATCH_PAGE && t.kinds.who == i);
        step(&t, (Cmd){.hit = B}); // Later's fine
        assert(t.page == PLAY && !kindNoted(&t.p, i));
        at(KIND_SIT + i);
        waitFor(i, -1);
        step(&t, (Cmd){.hit = A}); // Only sitting
        assert(t.page == WATCH_PAGE && !kindNoted(&t.p, i) && t.kinds.wrong);
        for (int k = 0; k < KIND_NOTES; k++) {
            const int act = (k + n) % KIND_NOTES, xp = t.p.xp;
            waitFor(i, act);
            step(&t, (Cmd){.hit = A});
            assert(kindNoted(&t.p, i) >> act & 1 && t.p.xp > xp && valid(&t.p));
            if (k == KIND_NOTES - 1)
                break;
            step(&t, (Cmd){.hit = A}); // You've got that one
            assert(t.page == WATCH_PAGE && t.kinds.wrong && kindNoted(&t.p, i) != 7);
        }
        assert(t.page == TALK && t.dialog == KIND_SIT + i && kindNoted(&t.p, i) == 7);
        readable(t.msg);
        assert(folkMet(&t.p, 131 - 1) || i != KIND_SLEET);
        for (int k = 0; k < 4 && n < KIND_COUNT - 1; k++)
            at(KIND_SIT + i);
    }
    assert(kindNext(&t.p) < 0 && kindsGather(&t.p) && kindChapter(&t.p)->task.site == KIND_PICTURE);
    puts("PASS eighteen things to notice, and nothing you can get wrong");
}
static void picture(void) {
    start(KINDS_ASKED | EVERY_NOTE, HOP_HILL);
    assert(kindRowUp(&t) && !occupied(&t, HOP_HILL, sites[KIND_PICTURE].x, sites[KIND_PICTURE].z, .32f));
    for (int i = 0; i < KIND_COUNT; i++) {
        assert(kindPlace(&t.p, i) == HOP_HILL && !kindSiteOpen(&t.p, KIND_SIT + i));
        assert(occupied(&t, HOP_HILL, kindRow[i].x, kindRow[i].z, .3f) && !hillSolid(kindRow[i].x, kindRow[i].z, kindRow[i].r, 1));
    }
    const int gold = t.p.gold;
    at(KIND_PICTURE);
    assert(completed(&t.p, Q_KINDS) && t.p.kinds == KIND_BITS && t.p.gold == gold + 80 && valid(&t.p) && kindRowUp(&t));
    t.page = PLAY;
    at(KIND_PICTURE);
    assert(t.page == TALK && t.p.gold == gold + 80);
    for (int day = 0; day < 2; day++) { // Two homes, a day at a time
        t.p.sunrises = day, t.kinds.stay = false;
        for (int i = 0; i < KIND_COUNT; i++)
            assert(kindPlace(&t.p, i) == (day ? sites[KIND_SIT + i].area : WARM_ROCK));
        assert(kindSiteOpen(&t.p, RUSTY) == !day && kindSiteOpen(&t.p, KIND_SIT + KIND_RUSTY) == day && warmSiteOpen(&t.p, SCORCH) == !day);
        t.p.area = WARM_ROCK, t.p.x = 0, t.p.z = 0;
        for (int i = KIND_SIT; i < KIND_PICTURE; i++)
            if (kindSiteOpen(&t.p, i)) {
                const Site s = sites[i];
                t.p.area = s.area, t.p.x = s.x, t.p.z = s.z;
                assert(!occupied(&t, s.area, s.x, s.z, .32f) && !solid(s.area, s.x, s.z, .32f));
                at(i);
            }
    }
    puts("PASS one picture, one sneeze, and two homes each");
}
static void keeping(void) {
    Save back;
    start(KIND_BITS, FIELD);
    const Save kept = safeProfile(&t);
    assert(writeSave(1, &kept) && load(1, &back) > 0 && back.kinds == KIND_BITS);
    static const unsigned bad[] = {KIND_NOTED, EVERY_NOTE, KINDS_ASKED | KINDS_DRAWN, (KIND_BITS & ~KIND_NOTED), KIND_BITS + 1u};
    for (int i = 0; i < COUNT(bad); i++) {
        back.kinds = bad[i];
        assert(!validKinds(&back));
    }
}
void kindChecks(void) {
    asking();
    sitting();
    picture();
    keeping();
}

// All of it, on foot
static void shut(void) {
    for (int i = 0; i < 6 && g.page != PLAY; i++)
        press(g.page == TALK ? A : B);
    assert(g.page == PLAY);
}
static void sitWith(int i, int show, const char *name) {
    press(A);
    assert(g.page == TALK);
    pauseSteps(50);
    shut();
    press(A);
    assert(g.page == WATCH_PAGE);
    while (g.page == WATCH_PAGE) {
        const int clock = g.poseTime + 97 * i, act = kindAct(clock);
        if (act < 0 || kindNoted(&g.p, i) >> act & 1 || clock % KIND_TURN < KIND_REST + KIND_ACT / 2) {
            pauseSteps(1);
            continue;
        }
        if (act == show)
            mark(name);
        press(A);
    }
    assert(kindNoted(&g.p, i) == 7);
    pauseSteps(60);
}
void kindWalk(void) {
    static const struct {
        int who, show;
        const char *name;
    } round[] = {{KIND_PARCEL, 0, "countsTheLetters"}, {KIND_NAN, 0, "withoutLooking"}, {KIND_RUSTY, 1, "itsOctober"}, {KIND_FIZZ, 2, "veryLongTowel"}, {KIND_SLEET, 0, "aGardenOfFrost"}};
    assert(kindsOpen(&g.p) && !g.p.kinds);
    shut();
    oldRoadHome();
    ringFor(farStopOf(FIELD));
    catchUp(HEALER);
    press(A);
    assert(g.p.kinds == KINDS_ASKED);
    pauseSteps(50);
    mark("sixBlankPages");
    shut();
    for (int n = 0; n < COUNT(round); n++) {
        ringFor(farStopOf(sites[KIND_SIT + round[n].who].area));
        travelTo(KIND_SIT + round[n].who);
        if (!n)
            mark("somebodysAtTheFerry");
        sitWith(round[n].who, round[n].show, round[n].name);
        if (n == 2)
            mark("theNicestThing");
        shut();
    }
    upHopHill();
    travelTo(OFFICE_DOOR);
    press(A);
    strollTo(ROAD_DOOR);
    press(A);
    pauseSteps(20);
    travelTo(WARM_RIDE);
    press(A);
    pauseSteps(30);
    travelTo(BLUEBELL);
    sitWith(KIND_BLUEBELL, 1, "twiceTheSize");
    shut();
    assert(kindsGather(&g.p));
    oldRoadHome();
    upHopHill();
    travelTo(KIND_PICTURE);
    mark("everybodyKeepStill");
    press(A);
    pauseSteps(130);
    mark("nobodyKeptStill");
    shut();
    assert(completed(&g.p, Q_KINDS));
    press(A);
    pauseSteps(50);
    mark("seeAlsoEverybody");
    shut();
    Save kept = safeProfile(&g), back;
    assert(valid(&kept) && writeSave(g.slot, &kept) && load(g.slot, &back) == SLOT_READY && back.kinds == g.p.kinds);
    puts("PASS six kinds of dragon, eighteen notes and one enormous sneeze");
}

void twoHomes(void) {
    assert(g.p.area == HOP_HILL && completed(&g.p, Q_KINDS));
    assert(!(g.p.sunrises & 1));
    travelTo(OFFICE_DOOR);
    press(A);
    strollTo(ROAD_DOOR);
    press(A);
    pauseSteps(20);
    travelTo(WARM_RIDE);
    press(A);
    pauseSteps(30);
    assert(kindPlace(&g.p, KIND_RUSTY) == WARM_ROCK);
    const int xp = g.p.xp, gold = g.p.gold;
    static const char *const hello[] = {"rake Ama", "Hettie", "Yara"};
    static const char *const names[] = {"rustyHome", "fizzHome", "sleetHome"};
    for (int i = 0; i < KIND_HOMES; ++i) {
        int site = KIND_HOME + i;
        assert(kindSiteOpen(&g.p, site) && !kindSiteOpen(&g.p, KIND_SIT + KIND_RUSTY + i));
        travelTo(site);
        assert(nearest(&g) == site);
        press(A);
        assert(g.page == TALK && g.dialog == site);
        assert(strstr(g.msg, hello[i]));
        mark(names[i]);
        if (i == 0) {
            pauseSteps(62);
            mark("steamOnTheLeft");
            pauseSteps(112);
            mark("steamOnTheRight");
        }
        shut();
    }
    travelTo(KIND_HOME); // Rusty still has a question after visiting Fizz and Sleet.
    press(A);
    assert(g.page == TALK && g.dialog == KIND_HOME && strstr(g.msg, "sneeze"));
    shut();
    assert(g.p.xp == xp && g.p.gold == gold && g.p.kinds == KIND_BITS);
    puts("PASS three friends at their other address, one portrait reward");
}
