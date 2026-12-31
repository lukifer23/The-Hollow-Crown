#include "pilot.h"
#include "standing.h"
#include "room.h"
#include <stdlib.h>
#include <string.h>

// Eight tunes, six instruments and one concert. Nothing anybody plays is ever
// wrong, and nobody's ever in two places at once.
static Game t;
static const unsigned keys[NOTE_KEYS] = {LEFT, DOWN, RIGHT, UP, Y, B, A, X};
static bool may(unsigned band) {
    Save p = beenEverywhere();
    p.band = band;
    return validBand(&p);
}
static void readable(const char *line, size_t most) {
    if (strlen(line) > most) {
        fprintf(stderr, "%d letters is too long: %s\n", (int)strlen(line), line);
        abort();
    }
    for (const char *c = line; *c; c++)
        assert(*c >= ' ' && *c <= '~');
}
static void stood(int site) {
    const Site *s = sites + site;
    t.p.area = s->area, t.p.x = s->x, t.p.z = s->z;
    resume(&t, t.p);
    t.page = PLAY;
    interact(&t, site);
}
// Len stops by a rabbit's burrow. If the arrow's sent you to Len, and you're
// looking at Len, then it's Len you'll talk to.
static void besideTheRabbit(void) {
    enum { REED_BURROW = 32 };
    Site rabbit = sites[REED_BURROW];
    memset(&t, 0, sizeof t);
    t.p = beenEverywhere();
    t.opt.guide = true;
    t.p.area = FIELD, t.p.x = rabbit.x - .28f, t.p.z = rabbit.z + .33f;
    resume(&t, t.p);
    t.page = PLAY;
    Neighbor *len = t.folk + actorIndex(SHEPHERD);
    len->station = "By the burrow";
    len->at = (Point){rabbit.x + .376f, rabbit.z + .823f};
    t.p.yaw = atan2f(len->at.x - t.p.x, len->at.z - t.p.z);
    assert(nearest(&t) == REED_BURROW);
    followSpot(&t, SHEPHERD);
    assert(goal(&t)->site == SHEPHERD && nearest(&t) == SHEPHERD);
    t.p.yaw += PI; // Turn round, and the rabbit gets a look in
    assert(nearest(&t) == REED_BURROW);
}
void bandChecks(void) {
    besideTheRabbit();
    const unsigned tunes = 255u * TUNE_KNOWN;
    assert(may(0) && may(BAND_MET) && may(BAND_MET | tunes) && may(BAND_MET | tunes | BAND_PLAYED | 5u << BAND_CHOICE));
    assert(!may(TUNE_KNOWN) && !may(BAND_MET | BAND_PLAYED) && !may(BAND_MET | 1u << BAND_CHOICE) && !may(BAND_MET | tunes | 6u << BAND_CHOICE) && !may(BAND_BITS + 1u) && !may(tunes));
    for (int k = 0; k < TUNE_KINDS; k++) {
        const BandTune *b = bandTunes + k;
        readable(b->asks, 157), readable(b->thanks, 157), readable(b->name, 26);
        assert(b->length >= 4 && b->length <= TUNE_LONGEST);
        for (int i = 0; i < b->length; i++)
            assert(b->note[i] >= 0 && b->note[i] < NOTE_KEYS);
        for (int j = 0; j < TUNE_KINDS; j++) { // None of them is hiding on the end of another
            if (j == k || bandTunes[j].length > b->length)
                continue;
            for (int at = 0; at + bandTunes[j].length <= b->length; at++)
                assert(memcmp(b->note + at, bandTunes[j].note, bandTunes[j].length));
        }
    }
    // Round means round, for feet and for the camera
    for (int i = 0; i < 24; i++) {
        float s = sinf(i * PI / 12), c = cosf(i * PI / 12);
        assert(solid(FIELD, STAND_X + 2.3f * s, STAND_Z + 2.3f * c, .33f) && cameraBlocked(FIELD, STAND_X + 2.3f * s, STAND_Z + 2.3f * c, 1.5f));
        assert(i == 10 || i == 11 || !solid(FIELD, STAND_X + 3 * s, STAND_Z + 3 * c, .33f)); // Quaver's just there
    }
    // Nobody's in the way of whoever's just come home by bell
    for (int s = QUAVER; s <= BANDSTAND; s++)
        assert(dist(sites[s].x - sites[WAYBELL + MAP_VALE].x, sites[s].z - sites[WAYBELL + MAP_VALE].z) > 2.4f);
    // Everybody can be reached, and the notice always says who's next.
    memset(&t, 0, sizeof t);
    t.p = beenEverywhere();
    t.p.band = 0;
    assert(bandSite(&t.p) == QUAVER && !tellTune(&t, KEEPER) && sideArea(&t.p, SIDE_BAND) == FIELD);
    stood(BANDSTAND);
    assert(t.page == TALK && !t.p.band);
    stood(QUAVER);
    assert(t.page == TALK && t.p.band == BAND_MET && instrumentsLent(&t.p) == 1);
    readable(t.msg, 157);
    int gold = t.p.gold;
    for (int n = 0; n < TUNE_KINDS; n++) {
        int site = bandSite(&t.p), k = nextTune(&t.p);
        assert(k >= 0 && bandTunes[k].teacher == site && !sideDone(&t.p, SIDE_BAND));
        assert(tellTune(&t, site) == bandTunes[k].asks && t.band.lesson == k + 1);
        t.page = TALK; // Not until they've finished talking
        t.dialog = site;
        bandTick(&t);
        assert(t.page == TALK);
        t.page = PLAY;
        bandTick(&t);
        assert(t.page == BAND_PAGE);
        if (n == 2) { // Put it away, and it can be asked for again
            bandInput(&t, START);
            assert(t.page == PLAY && !t.band.lesson && !tuneKnown(&t.p, k));
            bandTick(&t);
            // They've something else to say first. Then they'll ask again
            assert(t.page == PLAY && !tellTune(&t, site) && tellTune(&t, site));
            t.page = PLAY;
            bandTick(&t);
            assert(t.page == BAND_PAGE);
        }
        for (int i = 0; i < bandTunes[k].length; i++) {
            int right = bandTunes[k].note[i];
            for (int j = 0; j < NOTE_KEYS; j++) // Every other note's a nice one too, and the tune waits
                if (j != right) {
                    bandInput(&t, keys[j]);
                    assert(t.page == BAND_PAGE && t.band.at == i && t.sound == BAND_NOTE && !tuneKnown(&t.p, k));
                }
            bandInput(&t, keys[right]);
        }
        assert(t.page == TALK && t.dialog == site && tunesKnown(&t.p) == n + 1 && validBand(&t.p) && !t.band.lesson && t.save);
        assert(t.p.gold == (gold = gold + 15 > 9999 ? 9999 : gold + 15) && !tellTune(&t, site));
        t.page = PLAY;
        bandTick(&t);
        assert(t.page == PLAY);
    }
    // Orrin wants to teach a tune, and there's news for him. Somebody who
    // can't play the tune still gets home.
    for (int way = 0; way < 2; way++) {
        static Game home;
        init(&home);
        home.p.flags = HEARD | ARMED | PRINTS | WOOD | OPEN | BOSS | HATCH;
        home.p.band = BAND_MET;
        home.p.tracked = way ? Q_LAMP : Q_BELL;
        for (int asks = 0; asks <= way; asks++) {
            assert(!(home.p.flags & PAID));
            home.page = PLAY;
            interact(&home, KEEPER);
            assert(home.page == TALK);
        }
        assert(home.p.flags & PAID);
        // And the tune's still there to be learned
        for (int asks = 0; asks < 3 && !(home.band.lesson); asks++)
            home.page = PLAY, interact(&home, KEEPER);
        assert(home.band.lesson && !tuneKnown(&home.p, home.band.lesson - 1));
    }
    assert(instrumentsLent(&t.p) == INSTRUMENTS && bandSite(&t.p) == QUAVER && !sideDone(&t.p, SIDE_BAND));
    // Any tune you know, on anything you've got, sets everybody off
    t.page = BAND_PAGE;
    for (int i = 0; i < INSTRUMENTS + 2; i++) {
        assert(instrumentNow(&t.p) == i % INSTRUMENTS && validBand(&t.p));
        bandInput(&t, R);
    }
    for (int i = 0; i < 2; i++)
        bandInput(&t, L);
    assert(!instrumentNow(&t.p));
    for (int k = 0; k < TUNE_KINDS; k++) {
        t.band.dance = t.band.tune = 0;
        for (int i = 0; i < bandTunes[k].length; i++)
            bandInput(&t, keys[(int)bandTunes[k].note[i]]);
        assert(t.band.dance == DANCE_TICKS && t.band.tune == k + 1);
    }
    t.page = PLAY;
    stood(QUAVER);
    readable(t.msg, 157);
    // The concert, and everybody's either on the stand or at home, not both
    t.p.gold = 0;
    stood(BANDSTAND);
    readable(t.msg, 157);
    assert(t.p.band & BAND_PLAYED && t.p.gold == 100 && t.band.concert == CONCERT_TICKS && sideDone(&t.p, SIDE_BAND) && validBand(&t.p));
    for (int k = 0; k < TUNE_KINDS; k++) {
        int who = bandTunes[k].teacher;
        assert(onStage(&t, who) == (sites[who].area == FIELD) && siteStands(&t, who) != onStage(&t, who));
        if (onStage(&t, who)) { // The needle follows them, and so does anybody looking
            Site s = liveSite(&t, who);
            Point at = bandStool(k);
            Point pos;
            assert(residentAtSite(&t, FIELD, actorIndex(who), &pos));
            assert(pos.x == s.x && pos.z == s.z);
            Game guest = t;
            guest.page = PLAY;
            followSpot(&guest, who);
            reachSpot(&guest);
            assert(spotPin(&guest) == who && goal(&guest)->site == BANDSTAND);
            assert(strstr(goal(&guest)->goal, "finish"));
            guest.band.concert = 2;
            int xp = guest.p.xp, gold = guest.p.gold;
            guest.save = 0;
            assert(strstr(bandVisit(&guest, BANDSTAND), "last note"));
            assert(!guest.save && guest.band.concert == 2 && guest.p.gold == gold && guest.p.xp == xp);
            guest.page = BOOK;
            bandTick(&guest);
            assert(guest.band.concert == 2);
            guest.page = PLAY;
            bandTick(&guest);
            assert(goal(&guest)->site == BANDSTAND);
            bandTick(&guest);
            assert(siteStands(&guest, who) && spotPin(&guest) == who && goal(&guest)->site == who);
            assert(s.area == FIELD && dist(s.x - at.x, s.z - at.z) < .01f && dist(s.x - sites[BANDSTAND].x, s.z - sites[BANDSTAND].z) < 6);
        }
    }
    t.page = PLAY;
    for (int i = 0; i < CONCERT_TICKS; i++)
        bandTick(&t);
    assert(!t.band.concert && liveSite(&t, KEEPER).area == FIELD);
    stood(BANDSTAND); // Again, any time, but it only pays once
    assert(t.band.concert && t.p.gold == 100);
    t.p.x = 60;
    bandTick(&t);
    assert(!t.band.concert);
    stood(QUAVER); // And whatever you like, whenever you like, for ever after
    assert(t.page == TALK && t.band.yours);
    t.page = PLAY;
    bandTick(&t);
    assert(t.page == BAND_PAGE && !t.band.lesson && !t.band.yours);
    bandInput(&t, SELECT);
    bandTick(&t);
    assert(t.page == PLAY);
    for (int n = 0; n <= TUNE_KINDS; n++) { // However far you've got, Quaver has something to say
        t.p.band = BAND_MET | ((1u << n) - 1) * TUNE_KNOWN;
        stood(QUAVER);
        readable(t.msg, 157);
    }
}
static void toBell(int stop) { // Following the marker, like anybody else
    if (farStopOf(g.p.area) == stop)
        return;
    if (!beenTo(&g.p, stop)) { // The first time, you walk
        toBell(farStops[stop].from);
        travelTo(bellSite(stop));
        assert(beenTo(&g.p, stop));
        return;
    }
    strollTo(bellSite(farStopOf(g.p.area)));
    ringFor(stop);
}
static void onTo(int site) {
    toBell(farStopOf(sites[site].area));
    strollTo(site);
}
void bandWalk(void) {
    static const char *const shot[TUNE_KINDS] = {"bellTune", "cupTune", "hammerTune", "sheepTune", "appleTune", "wheelTune", "climbTune", "darkTune"};
    onTo(BANDSTAND);
    look(STAND_X, STAND_Z, .02f);
    mark("emptyChairs");
    onTo(QUAVER);
    press(A);
    assert(g.page == TALK && g.p.band == BAND_MET);
    pauseSteps(30);
    mark("quaver");
    press(B);
    for (int n = 0; n < TUNE_KINDS; n++) {
        int k = nextTune(&g.p);
        if (k < 0) // Quaver says to try the next place along the road
            for (k = 0; tuneKnown(&g.p, k);)
                k++;
        int who = bandTunes[k].teacher;
        toBell(farStopOf(sites[who].area));
        catchUp(who);
        for (int i = 0; i < 12 && g.page != BAND_PAGE; i++) // They might have news first
            press(g.page == PLAY ? A : B);
        assert(g.page == BAND_PAGE && g.band.lesson == k + 1);
        pauseSteps(20);
        press(keys[(bandTunes[k].note[0] + 1) % NOTE_KEYS]); // It's a nice note as well
        press(keys[(int)bandTunes[k].note[0]]);
        pauseSteps(5);
        mark(shot[k]);
        for (int i = 1; i < bandTunes[k].length; i++) {
            press(keys[(int)bandTunes[k].note[i]]);
            pauseSteps(14);
        }
        assert(tuneKnown(&g.p, k) && g.page == TALK);
        pauseSteps(20);
        press(B);
        pauseSteps(40);
        if (k == 0)
            mark("everybodyHops");
    }
    onTo(BANDSTAND);
    press(A);
    assert(g.page == TALK && g.p.band & BAND_PLAYED);
    pauseSteps(40);
    mark("allTogether");
    press(B);
    look(STAND_X, STAND_Z, .02f);
    pauseSteps(200);
    mark("concert");
    assert(!(g.p.flags & HEARD) && questStep(&g, Q_BELL)->site == BANDSTAND);
    assert(strstr(hintFor(&g, Q_BELL), "Close the book"));
    pauseSteps(CONCERT_TICKS);
    assert(!g.band.concert && valid(&g.p) && questStep(&g, Q_BELL)->site == KEEPER);
    onTo(QUAVER);
    press(A);
    press(B);
    assert(g.page == BAND_PAGE && !g.band.lesson);
    press(R);
    press(R);
    for (int i = 0; i < bandTunes[0].length; i++) {
        press(keys[(int)bandTunes[0].note[i]]);
        pauseSteps(12);
    }
    assert(g.band.tune == 1 && instrumentNow(&g.p) == SMALL_HARP);
    mark("yourOwn");
    press(R);
    press(R);
    press(R);
    press(keys[4]);
    pauseSteps(5);
    mark("brassHorn");
    press(L);
    press(L);
    press(keys[6]);
    pauseSteps(5);
    mark("fiddle");
    press(L);
    press(L);
    press(keys[2]);
    pauseSteps(5);
    mark("drum");
    press(START);
    assert(g.page == PLAY && valid(&g.p));
    printf("PASS a song for everyone\n");
}
