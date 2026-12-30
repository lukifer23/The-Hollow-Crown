#include "catalogues.h"
#include "conversations.h"
#include "memories.h"
#include "pilot.h"
#include "room.h"
#include <stdlib.h>
#include <string.h>

// What happened next. Everybody has something new to say after the ending,
// whichever ending it was, and there's a chair in every town.
static Game t;
static void tap(unsigned b) {
    step(&t, (Cmd){.hit = b, .held = b});
    step(&t, (Cmd){0});
}
// Anywhere to stand that has them in reach and nobody nearer
static bool standBy(int site) {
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
static void readable(const char *line) {
    if (strlen(line) > 157) {
        fprintf(stderr, "%d letters is too long: %s\n", (int)strlen(line), line);
        abort();
    }
    for (const char *c = line; *c; c++)
        assert(*c >= ' ' && *c <= '~');
}
static void afterTheCart(Save p) {
    // Independent of either ending or any reward from the capital.
    p.area = FIELD;
    p.x = 2.24f;
    p.z = -6.95f;
    p.gold = 12;
    p.cordial = 8;
    assert(valid(&p) && journeyDone(&p) && !p.wheel && stallRows(&p, BUY) == 4);
    p.wheel = MET_JEMIMA | RIM_UNIT * CRATE_RIM | ON_AXLE | GOODS_IN | CART_UNIT * CART_TICKS;
    assert(valid(&p) && stallRows(&p, BUY) == 5);
    t = (Game){0};
    resume(&t, p);
    openShop(&t, BUY);
    tap(UP);
    assert(t.page == SHOP && t.row == 4);
    tap(A);
    assert(t.p.cordial == 9 && t.p.gold == 0 && t.p.xp == p.xp && t.p.table == p.table);
    assert(completed(&t.p, Q_WHEEL) && journeyDone(&t.p) && valid(&t.p));
    tap(B);
    assert(t.page == PLAY);
}

// Asking to shop during a greeting must not count as a second
// conversation. A visitor can still step away, even on a chord.
static int newsCounter(int site) {
    assert(t.page == TALK);
    int trade = -1;
    for (int k = 0; k < TRADES_OPEN; k++)
        if (business(&t.p, FIRST_SHOP + k).site == site)
            trade = k;
    assert(counterOffer(&t) == trade);
    if (trade < 0)
        return 0;
    t.stories.mode = QUESTIONS;
    assert(counterOffer(&t) < 0);
    t.stories.mode = 0;
    int area = t.p.area;
    t.p.area = FIELD;
    assert(counterOffer(&t) < 0);
    t.p.area = area;
    assert(sharedPlace(&t) < 0 && !canTakeTea(&t));
    int gold = t.p.gold, xp = t.p.xp;
    for (int i = 0; i < 2; i++) {
        t.page = TALK;
        t.speaking = i ? 600 : 0;
        tap(i ? Y : B | Y);
        if (i) {
            assert(t.page == SWEET_COUNTER && t.household.trade == trade);
            assert(!t.household.sure && t.row == 0);
            tap(B);
        }
        assert(t.page == PLAY && counterOffer(&t) < 0);
        assert(t.p.xp == xp && t.p.gold == gold && newsHeard(&t.p) == 1);
    }
    return 1 << trade;
}

static void everybodyHasNews(void) {
    int told = 0;
    for (int ending = 0; ending < 2; ending++) {
        Save p = beenEverywhere();
        int shops = 0;
        memset(p.news, 0, sizeof p.news);
    memset(p.heard, 255, sizeof p.heard), p.heard[2] >>= 96 - HEARD_LAST; // They've all had their say about the sky. See heard.c
        p.amber = amberHousehold(); // Hobb and Iris, home from under the hill
        p.knock |= MET_TANSY;
        if (ending)
            p.table ^= SHARED_DAWN | RETURNED_HOURS;
        assert(valid(&p));
        afterTheCart(p);
        for (int lamp = 0; lamp < 2; lamp++) {
            Game seat = {.p = p};
            seat.p.area = EMBERFALL;
            seat.p.palace = PLATE_STEP | (lamp ? WATCHED_FIRE : STREET_FIRES);
            assert(strstr(chairVisit(&seat, VISITOR_CHAIR + 8), "FOR WHOEVER"));
            int xp = seat.p.xp, gold = seat.p.gold;
            seat.save = 0;
            const char *line = chairVisit(&seat, VISITOR_CHAIR + 8);
            readable(line);
            assert(strstr(line, lamp ? "watch lamp" : "cart"));
            assert(strstr(line, (p.table & SHARED_DAWN) ? "dragon" : lamp ? "knitting" : "jumper"));
            assert(strstr(line, "restored") && !seat.save && seat.p.xp == xp && seat.p.gold == gold);
        }
        for (int i = 0; i < NEWS_FOLK; i++) {
            int site = newsSite(i);
            const char *line = newsLine(&p, i);
            readable(line);
            for (int j = 0; j < i; j++)
                assert(newsSite(j) != site && strcmp(newsLine(&p, j), line));
            t = (Game){.p = p, .opt = {.mode = 1}};
            t.page = PLAY;
            t.p.area = sites[site].area;
            t.p.x = sites[site].x, t.p.z = sites[site].z;
            resume(&t, t.p);
            t.page = PLAY;
            if (!standBy(site)) {
                fprintf(stderr, "Nobody can get to %s\n", sites[site].name);
                abort();
            }
            int xp = t.p.xp, gold = t.p.gold;
            bool fine = valid(&t.p), said = false; // A few rooms want more of the story than this traveler has
            for (int n = 0; n < 6 && !said; n++) { // Hello first, if you've never met
                assert(hasNews(&t.p, site));
                interact(&t, site);
                introduce(&t, site);
                said = t.page == TALK && !strcmp(t.msg, line);
                if (said)
                    shops |= newsCounter(site);
                t.page = PLAY;
            }
            if (!said) {
                fprintf(stderr, "%s never says it. Last words: %s\n", sites[site].name, t.msg);
                abort();
            }
            if (hasNews(&t.p, site) || newsHeard(&t.p) != 1 || t.p.xp < xp + 2 || t.p.gold < gold)
                fprintf(stderr, "%s: %d told, %d xp from %d\n", sites[site].name, newsHeard(&t.p), t.p.xp, xp);
            assert(!hasNews(&t.p, site) && newsHeard(&t.p) == 1 && t.p.xp >= xp + 2 && t.p.gold >= gold && (valid(&t.p) || !fine));
            interact(&t, site); // And then it's back to whatever they usually do
            assert(t.page != TALK || strcmp(t.msg, line));
            told++;
        }
        assert(shops == (1 << TRADES_OPEN) - 1);
    }
    // Before the bell nobody has any
    Save early = {.hp = 100, .z = -27, .tea = 2};
    for (int i = 0; i < NEWS_FOLK; i++)
        assert(!hasNews(&early, newsSite(i)));
    assert(nextNews(&early) < 0 && nextChair(&early) < 0);
    printf("PASS %d people with news, %d tellings over both endings, each said once\n", NEWS_FOLK, told);
}
// The needle has to be able to finish the list all by itself.
static void theNeedleFindsThem(void) {
    Save p = beenEverywhere();
    memset(p.news, 0, sizeof p.news);
    memset(p.heard, 255, sizeof p.heard), p.heard[2] >>= 96 - HEARD_LAST; // They've all had their say about the sky. See heard.c
    p.amber = amberHousehold();
    int n = 0;
    t = (Game){.p = p, .opt = {.mode = 1}};
    while (nextNews(&t.p) >= 0) {
        int who = nextNews(&t.p), site = newsSite(who);
        assert(n++ < NEWS_FOLK && siteStands(&t, site) && hasNews(&t.p, site));
        t.p.area = sites[site].area, t.p.x = sites[site].x, t.p.z = sites[site].z;
        t.p.news[who / 32] |= 1u << who % 32;
        assert(sideDone(&t.p, SIDE_NEWS) == (n >= ENOUGH_NEWS));
    }
    for (int i = 0; i < NEWS_FOLK; i++)
        if (hasNews(&t.p, newsSite(i)))
            fprintf(stderr, "%s hasn't been found\n", sites[newsSite(i)].name);
    assert(n >= NEWS_FOLK - 1); // One of them might live with you, and isn't lost
    printf("PASS the needle finds %d of them, one after another\n", n);
}
static void aTownAtRest(Save p) {
    static Game stop;
    p.parlors = p.palace = 0;
    for (int k = 0; k < CHAIRS; ++k) {
        int site = VISITOR_CHAIR + k;
        stop = (Game){.p = p};
        stop.p.area = sites[site].area;
        stop.p.x = sites[site].x, stop.p.z = sites[site].z;
        const char *morning = NULL, *night = NULL, *shower = NULL;
        for (int day = 0; day < 16; ++day)
            for (int hour = 6; hour <= 24; ++hour) {
                stop.p.clock = (hour - 6) * 60 * MINUTE_TICKS;
                stop.p.sunrises = day;
                stop.p.hp = stop.energy = stop.mana = 17;
                Weather w = weatherAt(&stop.p);
                const char *line = chairVisit(&stop, site);
                assert(strstr(line, "restored") && stop.p.hp == 100 && stop.energy == 100 && stop.mana == 100);
                assert(!stop.save && stop.p.xp == p.xp && stop.p.gold == p.gold);
                const char **text = (w.rain > .25f || (k == 4 && w.snow > .25f) || (k == 10 && w.fog > .25f)) ? &shower :
                                    w.sun > .3f ? &morning : &night;
                if (!*text) {
                    *text = line;
                    readable(line);
                } else
                    assert(!strcmp(*text, line));
            }
        assert(morning && night && strcmp(morning, night));
        if (k <= 5 || k >= 10) {
            if (!shower)
                fprintf(stderr, "No weather on seat %d\n", k);
            assert(shower && strcmp(shower, morning) && strcmp(shower, night));
        }
        if (k == 1 || k == 2) {
            stop.p.parlors = k == 1 ? SAW_PARLOR | MOUSE_WOKEN : (2 * SAW_PARLOR) | SOCKS_PAIRED;
            const char *heard = chairVisit(&stop, site);
            assert(strstr(heard, k == 1 ? "Nobody in it snores" : "Three pairs"));
            readable(heard);
        }
    }
    puts("PASS twelve towns by day and night, eight changes in weather, two working mills and no second reward");
}

static void twelveChairs(void) {
    Save p = beenEverywhere();
    p.news[2] &= TEST_WORD(NEWS_FOLK, 2);
    assert(valid(&p) && sideOpen(&p, SIDE_CHAIRS) && !knownDesign(&p, VISITORS_CHAIR));
    t = (Game){.p = p, .opt = {.mode = 1}};
    for (int k = 0; k < CHAIRS; k++)
        for (int j = 0; j < k; j++)
            assert(sites[VISITOR_CHAIR + k].area != sites[VISITOR_CHAIR + j].area || dist(chairPlace(k).x - chairPlace(j).x, chairPlace(k).z - chairPlace(j).z) > 400);
    for (int n = 0; n < CHAIRS; n++) {
        int k = nextChair(&t.p), site = VISITOR_CHAIR + k;
        assert((unsigned)k < CHAIRS && !chairTried(&t.p, k) && sideSite(&t.p, SIDE_CHAIRS) == site);
        t.p.area = sites[site].area;
        t.p.x = sites[site].x, t.p.z = sites[site].z;
        resume(&t, t.p);
        t.page = PLAY;
        Point at = chairPlace(k);
        assert(occupied(&t, t.p.area, at.x, at.z, .3f));
        if (!siteStands(&t, site) || !standBy(site)) {
            fprintf(stderr, "Nobody can sit in chair %d, in %s\n", k, places[t.p.area].name);
            abort();
        }
        t.p.hp = 40;
        int gold = t.p.gold;
        tap(A);
        assert(chairSat(&t) == k && chairsTried(&t.p) == n + 1 && t.p.hp == 100 && valid(&t.p));
        readable(t.msg);
        assert(!k || strstr(t.msg, "FOR WHOEVER'S NEXT") || strstr(t.msg, "for whoever's next"));
        assert(t.p.gold == gold + (n == CHAIRS - 1 ? 60 : 0));
        for (int i = 0; i < 4 && t.page != PLAY; i++)
            tap(A);
        gold = t.p.gold;
        tap(A);
        assert(chairSat(&t) == k && strstr(t.msg, "restored") && t.p.gold == gold);
        readable(t.msg);
        t.page = PLAY;
    }
    assert(nextChair(&t.p) < 0 && sideDone(&t.p, SIDE_CHAIRS) && knownDesign(&t.p, VISITORS_CHAIR));
    aTownAtRest(t.p);
    // And one more at home, for whoever comes by
    t.p.area = HOME, t.p.x = 0, t.p.z = 2.455f;
    resume(&t, t.p);
    t.page = PLAY;
    assert(valid(&t.p) && standBy(LOOM) && valid(&t.p));
    tap(A), tap(R);
    assert(t.page == ARRANGE && t.room.spot == BAY_FIRST);
    for (int n = 0; n < FURNITURE_IDS && t.room.choice != VISITORS_CHAIR; n++)
        tap(DOWN);
    assert(t.room.choice == VISITORS_CHAIR);
    tap(A), tap(A);
    assert(onDisplay(&t.p, BAY_FIRST) == VISITORS_CHAIR && valid(&t.p));
    // It's all still there tomorrow, and nobody can have sat down too early
    Save back;
    assert(writeSave(1, &t.p) && load(1, &back) > 0 && onDisplay(&back, BAY_FIRST) == VISITORS_CHAIR && !memcmp(back.news, t.p.news, sizeof back.news));
    back.table &= ~(RANG_HOME);
    assert(!validNews(&back));
    for (int k = NEWS_LAST; k < 32*NEWS_WORDS; k++) {
        back = t.p;
        back.news[k/32] |= 1u << (k%32);
        assert(!validNews(&back));
    }
    Save early = {.hp = 100, .z = -27, .tea = 2};
    t = (Game){.p = early, .opt = {.mode = 1}};
    for (int k = 0; k < CHAIRS; k++)
        assert(!siteStands(&t, VISITOR_CHAIR + k) && chairAt(&early, sites[VISITOR_CHAIR + k].area, chairPlace(k).x, chairPlace(k).z, .3f) < 0);
    printf("PASS %d chairs in %d towns, and one more for the cottage\n", CHAIRS, CHAIRS);
}
static void newsForTwo(void) {
    for (int who=0; who<NEWCOMERS; ++who)
        for (int place=0; place<3; ++place) {
            Save p=sharedHousehold(who);
            memset(p.news,0,sizeof p.news);
            int last=-1;
            for (int i=0; i<NEWS_FOLK; ++i)
                if (newsSite(i)==JUNIPER+who)
                    last=i;
                else
                    p.news[i/32]|=1u<<(i%32);
            assert(last>=0 && journeyDone(&p) && skyNamed(&p));
            for (int i=0; i<HEARD_FOLK; ++i)
                if (i!=last)
                    p.heard[i/32]|=1u<<(i%32);
            p.heard[last/32]&=~(1u<<(last%32));
            p.gold=0;
            int xp=p.xp;
            p.clock=(place ? 13 : 4)*60*MINUTE_TICKS;
            int site=place==0 ? GARDEN_MATE : place==1 ? INDOOR_MATE : WALK_MATE;
            if (place==2) {
                p.area=WINDMERE;
                p.together|=ALONG;
            }
            assert(nextNews(&p)==last && sideSite(&p,SIDE_NEWS)==site);
            t=(Game){.p=p};
            assert(!tellNews(&t,JUNIPER+who));
            const char *line=tellNews(&t,site);
            assert(line && !strcmp(line,newsLine(&p,last)) && t.save && newsHeard(&t.p)==NEWS_FOLK);
            assert(nextNews(&t.p)==-1 && t.p.gold==60 && t.p.xp==xp+2);
            // They also have a *different* story about your constellation.
            assert(nextSky(&t.p)==last && sideSite(&t.p,SIDE_HEARD)==site);
            line=tellNews(&t,site);
            assert(line && !strcmp(line,skyLine(&t.p,last)) && skiesTold(&t.p)==HEARD_FOLK);
            assert(nextSky(&t.p)==-1 && !tellNews(&t,site));
            assert(t.p.gold==120 && t.p.xp==xp+5);
        }
    puts("PASS the last piece of news follows all three friends home and on to Windmere");
}
void newsChecks(void) {
    newsForTwo();
    everybodyHasNews();
    theNeedleFindsThem();
    twelveChairs();
}
static const char *const chairMarks[CHAIRS] = {"chairGreen", "chairCrate", "chairWheel", "chairBoat", "chairSledge", "chairStump", "chairBarrel", "chairFerry", "chairIron", "chairCushions", "chairDrift", "chairYellow"};
static void sitIn(int k) {
    strollTo(VISITOR_CHAIR + k);
    Point c = chairPlace(k);
    for (int i = 0; i < 16; i++) { // Stand back and have a look at it first
        float a = chairFace(k) + (i & 1 ? -1 : 1) * (i + 1) / 2 * PI / 12;
        Point p = {c.x + 2.3f * sinf(a), c.z + 2.3f * cosf(a)};
        if (occupied(&g, g.p.area, p.x, p.z, .5f) || !walkableLine(g.p.area, (Point){g.p.x, g.p.z}, p, .36f))
            continue;
        go(p.x, p.z);
        char before[32];
        snprintf(before, sizeof before, "card%d", k);
        float to = atan2f(c.x - g.p.x, c.z - g.p.z) - .42f;
        look(g.p.x + 3 * sinf(to), g.p.z + 3 * cosf(to), .24f);
        mark(before);
        break;
    }
    strollTo(VISITOR_CHAIR + k);
    press(A);
    assert(chairSat(&g) == k);
    pauseSteps(60);
    mark(chairMarks[k]);
    for (int i = 0; i < 4 && g.page != PLAY; i++)
        press(A);
    int xp = g.p.xp, coins = g.p.gold;
    press(A);
    assert(chairSat(&g) == k && strstr(g.msg, "restored") && g.p.xp == xp && g.p.gold == coins);
    if (k == 1 || k == 2 || k == 3 || k == 11) {
        pauseSteps(30);
        mark(k == 1 ? "seatOrchard" : k == 2 ? "seatMill" : k == 3 ? "seatHarbor" : "seatPear");
    }
    for (int i = 0; i < 4 && g.page != PLAY; i++)
        press(A);
}
// The bell's still ringing. Round the village to hear all about it, and then
// off with the needle to see who else has put a chair out.
void whatsNextWalk(void) {
    assert(completed(&g.p, Q_MEETING) && g.p.area == FIELD && !newsHeard(&g.p) && valid(&g.p));
    if (g.pin)
        g.pin = 0;
    press(SELECT), press(A);
    assert(g.page == MAP);
    mark("chairsOnTheMap");
    press(B), press(B);
    assert(g.page == PLAY);
    sitIn(0);
    static const int folk[] = {HEALER, KEEPER, SMITH, TRADER};
    for (int i = 0; i < COUNT(folk); i++) {
        strollTo(folk[i]);
        for (int n = 0; n < 3 && hasNews(&g.p, folk[i]); n++) {
            press(A);
            if (i == 1 && !hasNews(&g.p, folk[i])) {
                pauseSteps(40);
                mark("orrinsNews");
            }
            for (int k = 0; k < 6 && g.page != PLAY; k++)
                press(B);
        }
        assert(!hasNews(&g.p, folk[i]) && valid(&g.p));
    }
    static const int round[] = {1, 4, 2, 5, 6, 7, 8, 9, 10, 11, 3}; // Saltwake's a long walk and no bell, so it's last
    for (int i = 0; i < COUNT(round); i++) {
        ringFor(farStopOf(sites[VISITOR_CHAIR + round[i]].area));
        sitIn(round[i]);
    }
    assert(chairsTried(&g.p) == CHAIRS && newsHeard(&g.p) == COUNT(folk) && valid(&g.p));
    press(START), press(DOWN), press(R);
    assert(g.page == TRAVELS);
    mark("newsSoFar");
    press(B), press(B);
    assert(g.page == PLAY);
    puts("PASS four friends' news and twelve chairs, one after another");
}
