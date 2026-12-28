#include "conversations.h"
#include "pilot.h"
#include "roster.h"
#include <stdlib.h>
#include <string.h>

// Everybody heard. One more thing from everybody, nine visitors, and one for supper.
static Game t;
static Save starry(int name) { // Somebody who's been everywhere, and then further than that
    Save p = beenEverywhere();
    p.amber = amberHousehold();
    p.knock |= MET_TANSY;
    p.isles = LOOKED_UP * 2 - 1, p.teapot = FIFTH_UP * 2 - 1, p.wave = (SAW_HIGH_TIDE * 2 - 1) | FOUND_SIXTH | SIXTH_UP, p.playtime = (IN_LINE * 2 - 1) | FOUND_SEVENTH | SEVENTH_UP;
    p.topsy = (SAW_TOPSIDE * 2 - 1) | FOUND_EIGHTH | EIGHTH_UP, p.um = (SAW_CUPBOARD * 2 - 1) | FOUND_NINTH | NINTH_UP;
    p.skyful = ASKED_SKY | ALL_INVITED | SAW_DARK | HID_WELL | COUNTED_TEN | DREW_US;
    packUs(&p, (const signed char[US_STARS]){21, 11, 22, 24, 15, 25, 45, 41, 31}, name);
    memset(p.heard, 0, sizeof p.heard);
    return p;
}
static void readable(const char *line) {
    if (strlen(line) > 157 || strchr(line, '%')) {
        fprintf(stderr, "%d letters: %s\n", (int)strlen(line), line);
        abort();
    }
    for (const char *c = line; *c; c++)
        assert(*c >= ' ' && *c <= '~');
}
static bool standBy(int site) { // Anywhere with them in reach, and nobody nearer
    Site s = liveSite(&t, site);
    for (int r = 0; r < 7; r++)
        for (int k = 0; k < 32; k++) {
            float d = .7f + .28f * r, x = s.x + d * sinf(k * PI / 16), z = s.z + d * cosf(k * PI / 16);
            if (solid(s.area, x, z, .33f) || occupied(&t, s.area, x, z, .33f))
                continue;
            t.p.x = x, t.p.z = z, t.p.yaw = t.face = atan2f(s.x - x, s.z - z);
            if (nearest(&t) == site)
                return true;
        }
    return false;
}
static void beside(int site) {
    t.p.area = sites[site].area, t.p.x = sites[site].x, t.p.z = sites[site].z;
    resume(&t, t.p);
    t.page = PLAY;
    if (!siteStands(&t, site) || !standBy(site)) {
        fprintf(stderr, "Nobody can get to %s\n", sites[site].name);
        abort();
    }
}
static void everybodyHasAnOpinion(void) {
    // Whatever you called them, it fits, and no two people say the same thing
    int named = 0;
    char line[200];
    for (int name = 0; name < US_NAMES; name++) {
        Save p = starry(name);
        assert(valid(&p) && !strcmp(skyName(&p), usNames[name]));
        for (int i = 0; i < HEARD_FOLK; i++) {
            snprintf(line, sizeof line, "%s", skyLine(&p, i));
            readable(line);
            named += !name && strstr(line, usNames[0]) && strstr(line, "Us");
            assert(strcmp(line, newsLine(&p, i)));
            for (int j = 0; j < i && !name; j++)
                assert(strcmp(skyLine(&p, j), line));
        }
    }
    assert(named >= 9);
    // Theirs first if they've still got it, and then this, and then back to work
    for (int i = 0; i < HEARD_FOLK; i++) {
        const int site = newsSite(i);
        t = (Game){.p = starry(i % US_NAMES), .opt = {.mode = 1}};
        if (i % 2)
            memset(t.p.news, 0, sizeof t.p.news);
        beside(site);
        snprintf(line, sizeof line, "%s", skyLine(&t.p, i));
        const int xp = t.p.xp;
        bool said = false, fine = valid(&t.p);
        for (int n = 0; n < 7 && !said; n++) {
            assert(hasNews(&t.p, site));
            interact(&t, site);
            introduce(&t, site);
            said = t.page == TALK && !strcmp(t.msg, line);
            assert(!said || newsFrom(&t.p, site));
            t.page = PLAY;
        }
        if (!said) {
            fprintf(stderr, "%s never says it. Last words: %s\n", sites[site].name, t.msg);
            abort();
        }
        assert(!hasNews(&t.p, site) && skiesTold(&t.p) == 1 && skyTold(&t.p, i) && t.p.xp >= xp + 3 && (valid(&t.p) || !fine));
        interact(&t, site);
        assert(t.page != TALK || strcmp(t.msg, line));
    }
    // The needle can do the whole lot
    int n = 0;
    t = (Game){.p = starry(3), .opt = {.mode = 1}};
    assert(sideOpen(&t.p, SIDE_HEARD) && sideOpen(&t.p, SIDE_OUTING));
    for (int who; (who = nextSky(&t.p)) >= 0; n++) {
        const int site = newsSite(who);
        assert(n < HEARD_FOLK && sideSite(&t.p, SIDE_HEARD) == site && siteStands(&t, site));
        t.p.area = sites[site].area, t.p.x = sites[site].x, t.p.z = sites[site].z;
        const int gold = t.p.gold;
        tellSky(&t, who);
        assert(sideDone(&t.p, SIDE_HEARD) == (n + 1 >= ENOUGH_HEARD) && t.p.gold == gold + (n + 1 == ENOUGH_HEARD || n + 1 == HEARD_FOLK ? 60 : 0));
    }
    assert(n >= HEARD_FOLK - 1); // One of them might live with you
    // And before there was a sky, there's nothing to say about it
    Save early = starry(0);
    early.skyful = 0, early.us[0] = early.us[1] = 0;
    for (int i = 0; i < HEARD_FOLK; i++)
        assert(!hasSky(&early, i));
    assert(nextSky(&early) < 0 && nextOut(&early) < 0 && !sideOpen(&early, SIDE_HEARD) && !sideOpen(&early, SIDE_OUTING));
    printf("PASS %d people with something to say about the sky, %d of them by name, and sixteen names\n", HEARD_FOLK, named);
}
static void nineVisitors(void) {
    t = (Game){.p = starry(14), .opt = {.mode = 1}};
    for (int i = 0; i < OUTING; i++)
        for (int j = 0; j < i; j++) // A town each
            assert(sites[DAY_OUT + i].area != sites[DAY_OUT + j].area);
    for (int n = 0; n <= OUTING; n++) {
        // A cached town must admit the supper guest as soon as the
        // ninth story has been told. No trip out of the region required.
        for (int k = 0; k <= OUTING; ++k) {
            const Site *s = &sites[DAY_OUT + k];
            bool open = k != OUTING || n == OUTING;
            assert(!!(visitorsHere(&t.p, s->area) & (1u << k)) == open);
            assert(heardSiteOpen(&t.p, DAY_OUT + k) == open);
            assert(outingBlocks(&t.p, s->area, s->x, s->z, .32f) == open);
        }
        const int site = nextOut(&t.p), k = site - DAY_OUT;
        assert(site >= DAY_OUT && site <= SUPPER_GUEST && (site == SUPPER_GUEST) == (n == OUTING) && sideSite(&t.p, SIDE_OUTING) == site && sideArea(&t.p, SIDE_OUTING) == sites[site].area);
        assert(siteStands(&t, SUPPER_GUEST) == (n == OUTING) && !sideDone(&t.p, SIDE_OUTING));
        beside(site);
        assert(occupied(&t, t.p.area, sites[site].x, sites[site].z, .3f));
        const int gold = t.p.gold;
        step(&t, (Cmd){.hit = A, .held = A});
        step(&t, (Cmd){0});
        assert(t.page == TALK && t.dialog == site && valid(&t.p) && t.p.gold == gold + (n == OUTING ? 90 : 0) && (n == OUTING ? supperHad(&t.p) : outMet(&t.p, k) && outsMet(&t.p) == n + 1));
        readable(t.msg);
        char first[200];
        snprintf(first, sizeof first, "%s", t.msg);
        for (int again = 0; again < 4; again++) { // Something else to say, and only paid once
            t.page = PLAY, t.tick += 60;
            interact(&t, site);
            assert(t.page == TALK && strcmp(t.msg, first) && t.p.gold == gold + (n == OUTING ? 90 : 0));
            readable(t.msg);
        }
        t.page = PLAY;
    }
    assert(nextOut(&t.p) < 0 && sideDone(&t.p, SIDE_OUTING) && valid(&t.p));
    // It's all there tomorrow, and nobody can have come to supper first
    Save back;
    t.p.heard[0] = 0x80000001u, t.p.heard[1] = 7;
    assert(valid(&t.p) && writeSave(1, &t.p) && load(1, &back) > 0 && !memcmp(back.heard, t.p.heard, sizeof back.heard));
    memset(back.heard, 0, sizeof back.heard);
    back.heard[SUPPER_BIT/32] = 1u << (SUPPER_BIT%32);
    assert(!validHeard(&back));
    for (int k = HEARD_LAST; k < 32*HEARD_WORDS; k++) {
        back = t.p;
        back.heard[k/32] |= 1u << (k%32);
        assert(!validHeard(&back));
    }
    back = t.p, back.skyful = 0;
    assert(!validHeard(&back));
    printf("PASS %d visitors in %d towns, and Nought for supper\n", OUTING, OUTING);
}
void heardChecks(void) {
    everybodyHasAnOpinion();
    nineVisitors();
}
static void meet(int site, const char *picture) {
    strollTo(site);
    press(A);
    assert(g.page == TALK && g.dialog == site);
    pauseSteps(60);
    if (picture)
        mark(picture);
    for (int i = 0; i < 4 && g.page != PLAY; i++)
        press(A);
}
// Home from the isles. Somebody's been talking, and there's a teapot in the field.
void heardWalk(void) {
    static const char *const marks[OUTING] = {"onAnOuting", "waterInAHole", "goesInAndOut", "cloudFallenDown", "hungProperly", "bigStoneHoot", "havingASit", "hotDinners", "allGotNames"};
    assert(skyNamed(&g.p) && valid(&g.p) && !outsMet(&g.p) && !skiesTold(&g.p));
    if (g.p.area == STARLESS)
        backWithRime();
    ringFor(farStopOf(FIELD));
    travelTo(PIP);
    strollTo(PIP);
    for (int n = 0; n < 8 && !skiesTold(&g.p); n++) {
        press(A);
        if (skiesTold(&g.p)) {
            pauseSteps(60);
            mark("pipKnowsYou");
        }
        for (int k = 0; k < 6 && g.page != PLAY; k++)
            press(B);
    }
    assert(skiesTold(&g.p) == 1);
    static const int round[OUTING] = {0, 3, 1, 4, 5, 6, 7, 8, 2}; // Saltwake's the long walk, so it's last
    for (int i = 0; i < OUTING; i++) {
        ringFor(farStopOf(sites[DAY_OUT + round[i]].area));
        meet(DAY_OUT + round[i], marks[round[i]]);
        if (sites[DAY_OUT + round[i]].area == MARCH) // Round the cold pool, not through it
            go(-24, 17.6f), go(-38, 17.6f);
    }
    assert(outsMet(&g.p) == OUTING && supperOn(&g.p) && !supperHad(&g.p));
    ringFor(farStopOf(FIELD));
    const int gold = g.p.gold;
    meet(SUPPER_GUEST, "cameForSupper");
    assert(supperHad(&g.p) && g.p.gold == gold + 90 && valid(&g.p));
    press(START), press(DOWN), press(R);
    assert(g.page == TRAVELS);
    mark("everybodyHeard");
    press(B), press(B);
    assert(g.page == PLAY);
}
