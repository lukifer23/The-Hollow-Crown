#include "conversations.h"
#include "pilot.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

static Game t;
static void run(int n) {
    for (int i = 0; i < n; i++)
        step(&t, (Cmd){0});
}
static Save finished(bool share) { // Both endings lead up here, and neither is the right one
    Save p = {.hp = 100, .area = SPINE, .z = -13, .xp = 900, .flags = ARMED | BOSS | HATCH | PAID | DEED, .puzzle = 3, .weapon = SWORD,
              .knock = ENTERED_BOUGH | MET_JOSS, .frost = FROST_KNOWN, .crypt = CRYPT_BITS, .briar = BRIAR_BITS, .wild = WILD_BITS, .court = COURT_BITS,
              .inn = INN_OPENED | (CELLAR_HOARD * 2 - READ_CELLAR) | (HIRED_FIG * 2 - 1), .hold = HOLD_BITS, .march = MARCH_BITS, .marchSites = MARCH_SIGHTS,
              .choir = (CHOIR_BITS & ~BELL_CHOSEN) | BELL_HOME, .ember = EMBER_BITS & ~SEAM_TODAY, .deep = DEEP_BITS, .coast = COAST_BITS, .city = CITY_BITS,
              .table = TABLE_BITS & ~(share ? RETURNED_HOURS : SHARED_DAWN), .sunrises = 1, .snow = MET_YARA | WOKE_RIME | RANG_GONG, .suns = SUNS_ALL};
    assert(valid(&p) && journeyDone(&p));
    return p;
}
static const char *visitSite(Game *g, int site) {
    return site == YARA ? winterVisit(g, site) : site == ONDRA ? emberVisit(g, site) : site == MARRAM ? coastVisit(g, site) : site == NOD ? deepVisit(g, site) : islesVisit(g, site);
}
static bool says(int site, const char *words) {
    const char *s = visitSite(&t, site);
    if (!s || !strstr(s, words)) {
        fprintf(stderr, "At %d wanted '%s' and heard '%s'\n", site, words, s ? s : "nothing");
        return false;
    }
    return strlen(s) <= 157;
}
static void wholeChapter(bool share) {
    t = (Game){.page = PLAY, .p = finished(share)};
    assert(!completed(&t.p, Q_STARS) && !islesOpen(&t.p, HOMEWARD_LAMP));
    assert(says(YARA, "packed a lunch") && t.p.tracked == Q_STARS && islesOpen(&t.p, HOMEWARD_LAMP));
    assert(says(HOMEWARD_LAMP, "still needs"));
    // Any order will do
    static const int gives[3] = {NOD, ONDRA, MARRAM};
    static const unsigned what[3] = {GOT_WICK, GOT_RING, GOT_GLASS};
    for (int i = 0; i < 3; i++) {
        assert(visitSite(&t, gives[i]) && t.p.isles & what[i] && valid(&t.p));
        unsigned was = t.p.isles; // And they only give it once
        assert(visitSite(&t, gives[i]) && t.p.isles == was);
    }
    assert(goal(&t)->site == HOMEWARD_LAMP);
    assert(says(HOMEWARD_LAMP, share ? "winter share" : "candle ends") && !strcmp(liveSite(&t, HOMEWARD_LAMP).name, "Fly with Rime"));
    assert(!visitSite(&t, HOMEWARD_LAMP) && t.p.area == STARLESS && valid(&t.p) && goal(&t)->site == NOUGHT);
    t.page = PLAY;
    run(30);
    assert(t.y == 0 && !solid(STARLESS, t.p.x, t.p.z, .32f));
    assert(says(LAST_STAR, "eleventy") && !(t.p.isles & HEARD_COUNT)); // Manners first
    assert(says(NOUGHT, "Shh!") && goal(&t)->site == LAST_STAR);
    assert(says(LAST_STAR, "PLAYING") && goal(&t)->site == SNEEZY_BUCKET);
    assert(says(NOUGHT, "WEST") && says(SNEEZY_BUCKET, "ATCHOO") && !islesOpen(&t.p, SNEEZY_BUCKET) && islesOpen(&t.p, GAME_SPOT + 4));
    assert(goal(&t)->site == HIGH_STAR && says(NOUGHT, "UP") && says(HIGH_STAR, "jump!") && starsFound(&t.p) == 1);
    t.p.x = sites[HIGH_STAR].x, t.p.z = sites[HIGH_STAR].z - .4f, t.page = PLAY;
    run(4);
    step(&t, (Cmd){.hit = Y, .held = Y}); // It's only up. Anybody could have looked.
    float top = 0;
    int air = 0;
    for (; t.y > 0 && air < 400; air++) {
        run(1);
        top = fmaxf(top, t.y);
    }
    assert(top > 2 && air > 90 && air < 200 && starsFound(&t.p) == 2 && goal(&t)->site == RUNAWAY);
    for (int i = 0; i < CHASES - 1; i++) {
        t.p.x = sites[RUNAWAY + i].x - 1, t.p.z = sites[RUNAWAY + i].z;
        assert(islesOpen(&t.p, RUNAWAY + i));
        run(2);
        assert(!islesOpen(&t.p, RUNAWAY + i) && goal(&t)->site == RUNAWAY + i + 1);
    }
    assert(says(RUNAWAY + 2, "laughing") && starsFound(&t.p) == HIDING && goal(&t)->site == LAST_STAR);
    assert(says(NOUGHT, "all of them") && says(LAST_STAR, "next to nine") && t.isle.rising == RISING_TICKS && valid(&t.p));
    t.page = PLAY;
    run(RISING_TICKS + 5);
    assert(!t.isle.rising && !islesOpen(&t.p, LAST_STAR) && goal(&t)->site == ISLE_FLIGHT && !completed(&t.p, Q_STARS));
    assert(says(NOUGHT, "Go home, love"));
    int clock = t.p.clock;
    assert(!visitSite(&t, ISLE_FLIGHT) && t.p.area == FIELD && completed(&t.p, Q_STARS) && valid(&t.p));
    assert(canWear(&t.p, STAR_CAPE) && t.p.clock >= clock && t.p.clock >= 16 * 60 * MINUTE_TICKS && !solid(FIELD, t.p.x, t.p.z, .32f));
}
// Three stars, in six places, for as long as anybody wants to look.
static void games(void) {
    assert(islesOpen(&t.p, HOMEWARD_LAMP));
    t.page = PLAY;
    visitSite(&t, HOMEWARD_LAMP);
    assert(t.p.area == STARLESS && !hidingNow(&t));
    assert(says(NOUGHT, "secret") && !hidingNow(&t)); // Something to tell you, once, and it's back to the game
    t.p.teapot = FIFTH_UP * 2 - 1;
    t.p.wave = (SAW_DRIP_END * 2 - 1) | GOT_BROLLY | HEARD_DRIPS | RAIN_TUNE | SAW_HIGH_TIDE | FOUND_SIXTH | SIXTH_UP;
    t.p.playtime = (IN_LINE * 2 - 1) | FOUND_SEVENTH | SEVENTH_UP;
    t.p.topsy = (SAW_TOPSIDE * 2 - 1) | FOUND_EIGHTH | EIGHTH_UP;
    t.p.um = (SAW_CUPBOARD * 2 - 1) | FOUND_NINTH | NINTH_UP;
    t.p.skyful = ASKED_SKY | ALL_INVITED | SAW_DARK | HID_WELL | COUNTED_TEN | DREW_US;
    packUs(&t.p, (const signed char[US_STARS]){0, 1, 2, 3, 4, 5, 6, 7, 8}, 0);
    assert(valid(&t.p));
    unsigned seen = 0;
    int gold = t.p.gold, xp = t.p.xp;
    for (int n = 0; n < 40; n++) {
        t.tick += 331;
        assert(visitSite(&t, NOUGHT) && hidingNow(&t) == HIDING);
        seen |= t.isle.hid;
        assert(visitSite(&t, NOUGHT) && hidingNow(&t) == HIDING); // Asking again doesn't start again
        for (int i = 0; i < GAME_SPOTS; i++) {
            bool in = t.isle.hid >> i & 1;
            assert(islesOpen(&t.p, GAME_SPOT + i) && says(GAME_SPOT + i, in ? "FOUND me!" : ""));
            assert(!strstr(visitSite(&t, GAME_SPOT + i), "FOUND"));
        }
        assert(!hidingNow(&t) && gamesWon(&t.p) == n + 1 && valid(&t.p));
    }
    assert(seen == (1 << GAME_SPOTS) - 1 && t.p.gold == gold && t.p.xp == xp); // It's for fun
    t.p.isles |= 127u << GAMES_WON;
    visitSite(&t, NOUGHT);
    for (int i = 0; i < GAME_SPOTS; i++)
        visitSite(&t, GAME_SPOT + i);
    assert(gamesWon(&t.p) == 127 && valid(&t.p));
    assert(!visitSite(&t, ISLE_FLIGHT) && t.p.area == SPINE && !solid(SPINE, t.p.x, t.p.z, .32f));
    run(2);
    assert(!hidingNow(&t));
}
// Nobody is lost over the edge. Walk off it in every direction, and jump off it too.
static void nobodyFalls(void) {
    Save p = finished(true);
    p.isles = ASKED_YARA | LAMP_BITS | LIT_HOMEWARD | ON_ISLE;
    p.area = STARLESS;
    int puffs = 0;
    for (int i = 0; i < ISLETS; i++)
        for (int k = 0; k < 16; k++)
            for (int jump = 0; jump < 3; jump++) {
                p.x = islets[i].x + .5f * islets[i].r * sinf(k * PI / 8);
                p.z = islets[i].z + .5f * islets[i].r * cosf(k * PI / 8);
                if (isleSolid(p.x, p.z, .33f, 0))
                    continue;
                p.yaw = k * PI / 8;
                assert(valid(&p));
                t = (Game){.page = PLAY, .p = p};
                for (int n = 0; n < 420; n++) {
                    bool y = jump && n == 25 * jump;
                    step(&t, (Cmd){.z = n < 200, .held = SPRINT, .hit = y ? Y : 0});
                    puffs += t.isle.puff == PUFF_TICKS;
                    if (n % 7 == 0) { // And stopping the game half way across is no trouble either
                        Save kept = safeProfile(&t);
                        assert(valid(&kept) && !solid(STARLESS, kept.x, kept.z, .3f));
                    }
                }
                assert(t.y == 0 && !t.isle.puff && !solid(STARLESS, t.p.x, t.p.z, .3f) && t.p.hp == 100);
            }
    assert(puffs > 40);
}
// Every island can be got to, by somebody who isn't in any hurry.
static void everyStone(void) {
    const float reach = 2 * ISLE_JUMP / ISLE_FALL * 2.4f; // On foot, without running
    bool been[ISLETS] = {true};
    for (int pass = 0; pass < ISLETS; pass++)
        for (int i = 0; i < ISLETS; i++)
            for (int k = 0; k < ISLETS; k++)
                if (been[i] && dist(islets[i].x - islets[k].x, islets[i].z - islets[k].z) - islets[i].r - islets[k].r < .75f * reach)
                    been[k] = true;
    for (int i = 0; i < ISLETS; i++)
        assert(been[i]);
    for (int i = NOUGHT; i <= ISLE_EDGE; i++) { // With somewhere to stand by everything
        bool room = false;
        for (int k = 0; k < 16; k++)
            room |= !isleSolid(sites[i].x + .9f * sinf(k * PI / 8), sites[i].z + .9f * cosf(k * PI / 8), .32f, 0);
        assert(sites[i].area == STARLESS && room);
    }
}
static void guards(void) {
    Save p = finished(true);
    assert(!lampWords(&(Game){.p = {.hp = 100}}, YARA));
    p.isles = ASKED_YARA | LIT_HOMEWARD; // Lit, with nothing in it
    assert(!valid(&p));
    p.isles = ASKED_YARA | LAMP_BITS | LIT_HOMEWARD | ON_ISLE | MET_NOUGHT | HEARD_COUNT | STARS_UP;
    assert(!valid(&p));
    p.isles = (LOOKED_UP * 2 - 1);
    assert(valid(&p));
    p.isles |= 5u << GAMES_WON;
    assert(valid(&p));
    p.isles |= 1u << 21;
    assert(!valid(&p));
    p.isles = GOT_RING;
    assert(!valid(&p));
    p.isles = ASKED_YARA;
    assert(valid(&p));
    p.snow = MET_YARA; // It takes a dragon
    assert(!valid(&p));
    p = finished(false);
    p.area = STARLESS, p.x = 0, p.z = -19;
    assert(!valid(&p));
}
// Yara asks on the board, whichever way it ended, and asks for the right thing first.
static void askedFor(void) {
    for (int share = 0; share < 2; share++) {
        Save p = finished(share);
        assert(!hasLead(&p, Q_STARS) && hasPage(availableLeads(&p), Q_STARS));
        Save early = p;
        early.snow = 0, early.suns = 0;
        assert(valid(&early) && !hasPage(availableLeads(&early), Q_STARS));
        p.isles = LOOKED_UP * 2 - 1;
        assert(valid(&p) && completed(&p, Q_STARS));
    }
}
void islesChecks(void) {
    wholeChapter(true);
    games();
    wholeChapter(false);
    nobodyFalls();
    everyStone();
    guards();
    askedFor();
    puts("PASS a gap in the stars, nine stones and three hundred years of hiding");
}

static int under(void) {
    for (int i = 0; i < ISLETS; i++)
        if (dist(g.p.x - islets[i].x, g.p.z - islets[i].z) < islets[i].r)
            return i;
    return -1;
}
static void steer(float x, float z, unsigned hit) {
    float dx = x - g.p.x, dz = z - g.p.z, d = dist(dx, dz), s = sinf(g.p.yaw), c = cosf(g.p.yaw);
    float push = d < .25f ? 0 : 1;
    cmd((Cmd){.x = d > .01f ? push * (dx * c - dz * s) / d : 0, .z = d > .01f ? push * (dx * s + dz * c) / d : 0, .hit = hit, .held = hit});
}
void isleHop(int to, float x, float z) { // From wherever this is, to a place on another stone
    const Islet *a = islets + under(), *b = islets + to;
    float d = dist(b->x - a->x, b->z - a->z), k = (a->r - .7f) / d;
    look(b->x, b->z, .22f);
    go(a->x + (b->x - a->x) * k, a->z + (b->z - a->z) * k);
    look(b->x, b->z, .22f);
    steer(x, z, Y);
    assert(g.y > 0);
    for (int n = 0; n < 260 && g.y > 0; n++)
        steer(x, z, 0);
    assert(g.y <= 0 && !g.isle.puff);
    cmd((Cmd){0});
    assert(!g.isle.puff && under() == to);
}
void backWithRime(void) { // Back over the two steps, to whoever's been waiting
    go(.3f, 0);
    isleHop(2, 2.2f, -7.8f);
    isleHop(1, -1.7f, -11.6f);
    isleHop(0, 0, -17.4f);
    strollTo(ISLE_FLIGHT);
    use(ISLE_FLIGHT);
}
void rouseRime(void) { // Up the mountain, over the ice, and see to a dragon
    assert(!(g.p.snow & WOKE_RIME) && valid(&g.p));
    travelTo(SKATES);
    strollTo(YARA);
    use(YARA);
    go(0, 3);
    go(0, 10.6f);
    skatePond();
    go(0, 3);
    go(12, 4);
    go(24, -1);
    go(13, 3);
    go(21, 9);
    go(21, 26);
    go(24, 38);
    press(A);
    assert(g.dialog == RIME && g.wake); // She's a heavy sleeper
    pauseSteps(150);
    press(A);
    assert(g.p.snow & WOKE_RIME);
}
void readyOrNotWalk(void) {
    assert(completed(&g.p, Q_MEETING));
    rouseRime();
    starsWalk();
}
void starsWalk(void) {
    assert(completed(&g.p, Q_MEETING) && g.p.snow & WOKE_RIME && !(g.p.isles & ~(unsigned)ASKED_YARA));
    if (g.p.area != SPINE)
        travelTo(SKATES);
    strollTo(YARA);
    signSays(YARA, g.p.isles ? "Say it's for a dragon" : "packed a lunch", "gapInTheStars");
    press(SELECT); // It's in the book now, and picked from there
    for (int n = 0; n < QUEST_COUNT && g.row != Q_STARS; n++)
        press(DOWN);
    assert(g.page == BOOK && g.row == Q_STARS);
    pauseSteps(20);
    mark("starsPage");
    press(X);
    assert(g.p.tracked == Q_STARS && g.p.isles == ASKED_YARA);
    strollTo(ONDRA);
    signSays(ONDRA, "Don't tell the doors", "ringForARime");
    strollTo(MARRAM);
    signSays(MARRAM, "seagull", NULL);
    strollTo(NOD);
    signSays(NOD, "softest wool", NULL);
    travelTo(SKATES);
    strollTo(HOMEWARD_LAMP);
    signSays(HOMEWARD_LAMP, "Get ON", "rimesLamp");
    use(HOMEWARD_LAMP);
    assert(g.p.area == STARLESS);
    look(6.4f, -15.2f, .1f);
    pauseSteps(30);
    mark("lunchOnACloud");
    look(0, 0, .06f);
    pauseSteps(260);
    mark("starlessIsle");
    isleHop(1, -1.7f, -11.6f);
    isleHop(2, 2.2f, -7.8f);
    look(islets[3].x, islets[3].z, .18f);
    pauseSteps(20);
    mark("teaCozy");
    isleHop(3, .3f, -1.6f);
    go(-.9f, 3.4f);
    look(sites[NOUGHT].x, sites[NOUGHT].z, .06f);
    signSays(NOUGHT, "three hundred years", "nought");
    go(1.1f, 3.6f);
    look(sites[LAST_STAR].x, sites[LAST_STAR].z + 1.2f, .06f);
    signSays(LAST_STAR, "PLAYING", "lastStar");
    go(-3.4f, 1);
    isleHop(4, -11.6f, 3.4f);
    look(sites[SNEEZY_BUCKET].x, sites[SNEEZY_BUCKET].z + 1, .2f);
    signSays(SNEEZY_BUCKET, "ATCHOO", "atchoo");
    isleHop(3, -4.5f, 1);
    go(0, 1);
    go(.9f, 7.2f);
    isleHop(5, .6f, 14);
    look(.6f, 16, -.2f);
    pauseSteps(30);
    mark("upHigh");
    go(.6f, 14.6f);
    press(Y);
    while (g.y > 0)
        cmd((Cmd){0});
    assert(starsFound(&g.p) == 2);
    isleHop(3, .6f, 7.6f);
    go(.3f, 5.4f);
    go(1.4f, 3.4f);
    go(4.6f, 3.2f);
    isleHop(6, 10.8f, 4.4f);
    go(11.4f, 4.6f);
    isleHop(7, 13.2f, 10.8f);
    isleHop(8, 9.2f, 16.6f);
    look(sites[RUNAWAY + 2].x, sites[RUNAWAY + 2].z, .15f);
    signSays(RUNAWAY + 2, "laughing", "gotYou");
    assert(starsFound(&g.p) == HIDING);
    isleHop(5, 2.4f, 14.4f);
    isleHop(3, .6f, 7.6f);
    go(.3f, 5.4f);
    go(1.1f, 3.6f);
    look(sites[LAST_STAR].x, sites[LAST_STAR].z + 1.2f, .06f);
    signSays(LAST_STAR, "next to nine", NULL);
    look(1.5f, 6.2f, -.2f);
    pauseSteps(66);
    mark("allFour");
    pauseSteps(RISING_TICKS);
    backWithRime();
    assert(g.p.area == FIELD && completed(&g.p, Q_STARS));
    pauseSteps(90);
    mark("fourNewStars");
    wearReward(STAR_CAPE, "starCape", "starCapeBack");
    assert(valid(&g.p));
    puts("PASS ready or not");
}
