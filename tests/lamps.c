#include "charge.h"
#include "roadtime.h"
#include <string.h>

static const Save homeByCart = {
    .hp = 100, .area = FIELD,
    .xp = 170, .gold = 17, .flags = HEARD, .tracked = Q_BELL,
    .lateCart = AVIS_NOTE | AVIS_SIGN | AVIS_HERE | AVIS_HOME | 42 * AVIS_CART
};

// Independent record grammar. A refusal, an agreement or both. Tin can
// only be hung after accepting. Only a pair can have a destination.
static void stencilRecords(void) {
    for (int gifts = 0; gifts < 3; ++gifts)
        for (int fire = 0; fire < 3; ++fire) {
            Save p = homeByCart;
            if (gifts)
                p.wheel = GOODS_IN;
            if (gifts == 2)
                p.lid = MARN_FED;
            if (fire)
                p.palace = DAWN_PLATE | (fire == 1 ? STREET_FIRES : WATCHED_FIRE);
            bool art[] = {true, true, true, true, gifts != 0, gifts == 2, fire == 1, fire == 2};
            bool words[2048] = {true};
            for (int wait = 0; wait <= 4; wait += 4) {
                words[wait + 1] = true;
                for (int yes = 2; yes <= 3; ++yes)
                    for (int a = 0; a < 8; ++a)
                        for (int b = 0; b < 8; ++b)
                            if (art[a] && art[b] && (!a || a != b)) {
                                int ways = a && b ? 4 : 1;
                                for (int ride = 0; ride < ways; ++ride)
                                    words[wait + yes + 8 * a + 64 * b + 512 * ride] = true;
                            }
            }
            for (int i = 0; i < 2048; i++) {
                p.roadLamps = i;
                assert(validLights(&p) == words[i]);
            }
            p.roadLamps = 2050;
            assert(!validLights(&p));
        }
}

static void tapLamp(Game *t, unsigned button) {
    assert(t->page == HAUL_PAGE);
    haulInput(t, (Cmd){.hit = button});
    assert(valid(&t->p));
}

static void atInn(Game *t, int east, int mode) {
    int id = east ? BELLWATER_LIGHT : KETTLE_LIGHT;
    assert(t->page == PLAY && nearest(t) == id);
    assert(!lightVisit(t, id) && t->page == HAUL_PAGE && t->haul.mode == mode);
}

static void pickTin(Game *t, int tin) {
    for (int j = 0; j < CUTOUTS && t->haul.row != tin; ++j)
        tapLamp(t, RIGHT);
    assert(t->haul.row == tin);
}

static void throughTheCut(Game *t, int choice, int east) {
    Save p = homeByCart;
    p.x = sites[KETTLE_LIGHT].x;
    p.z = sites[KETTLE_LIGHT].z - 1.46f;
    p.lateCart = AVIS_NOTE | AVIS_SIGN | AVIS_HERE | AVIS_RUBBINGS | AVIS_HOME;
    for (int j = 0; j < NIGHT_CARTS; ++j)
        p.lateCart |= (1 + ((choice >> j) & 1)) << (10 + 2 * j);
    assert(valid(&p));
    resume(t, p);
    if (east)
        enter(t, BELLWATER, sites[BELLWATER_LIGHT].x, sites[BELLWATER_LIGHT].z + 1.46f);
    int id = east ? BELLWATER_LIGHT : KETTLE_LIGHT;
    int far = east ? KETTLE_LIGHT : BELLWATER_LIGHT;
    assert(lightTask(&t->p, Q_RUFUS)->site == id);
    atInn(t, east, LIGHT_OFFER);
    tapLamp(t, DOWN);
    tapLamp(t, B);
    assert(!t->p.roadLamps);
    atInn(t, east, LIGHT_OFFER);
    tapLamp(t, DOWN);
    tapLamp(t, A);
    assert(t->p.roadLamps == LAMP_PASSED && t->p.tracked == Q_BELL);
    assert(strstr(lightAtTable(&t->p), "other plans"));
    passTime(&t->p, DAY_TICKS);
    assert(strstr(lightVoice(&t->p, east), "moon"));
    resume(t, t->p);
    atInn(t, east, LIGHT_OFFER);
    tapLamp(t, A);
    assert(t->p.roadLamps == 7 && t->p.tracked == Q_BELL);
    tapLamp(t, B);
    atInn(t, east, LIGHT_CUT);
    pickTin(t, TIN_CRESCENT);
    tapLamp(t, A);
    assert(lightChapter(&t->p)->task.site == far && t->haul.mode == LIGHT_BENCH);
    assert(lightDriver(&t->p, east) == 1 && lightDriver(&t->p, !east) < 0);
    tapLamp(t, B);
    enter(t, sites[far].area, sites[far].x, sites[far].z + (east ? -1.46f : 1.46f));
    assert(lightTask(&t->p, Q_RUFUS)->site == far);
    atInn(t, !east, LIGHT_CUT);
    for (int j = 0; j < 5; j++) {
        assert(t->haul.row == (j % 2 ? TIN_MITT : TIN_CUP));
        tapLamp(t, LEFT);
    }
    tapLamp(t, A);
    assert(bothSigns(t->p.roadLamps) && lightDriver(&t->p, east) == 1);
    tapLamp(t, A);
    assert(t->haul.mode == LIGHT_CALL);
    Save before = t->p;
    tapLamp(t, A);
    tapLamp(t, Y);
    assert(t->haul.score && t->haul.turn[0] && !memcmp(&before, &t->p, sizeof before));
    pickTin(t, TIN_CRESCENT);
    tapLamp(t, A);
    assert(t->haul.mode == LIGHT_CART && completed(&t->p, Q_RUFUS));
    assert(t->p.area == sites[id].area && t->p.xp == p.xp + 60 && t->p.gold == p.gold);
    assert(!lightTask(&t->p, Q_RUFUS) && localMinute(&t->p) == 18 * 60 + 30);
    assert(t->p.tracked == Q_BELL && lightDriver(&t->p, !east) < 0);
    if (choice & 1) {
        tapLamp(t, B);
        assert(t->haul.mode == LIGHT_WELCOME && t->haul.xp == 60);
        tapLamp(t, A);
    } else
        resume(t, t->p);
    atInn(t, east, LIGHT_BENCH);
    tapLamp(t, Y);
    tapLamp(t, LEFT);
    tapLamp(t, B);
    assert(windowSign(t->p.roadLamps, east) == TIN_CRESCENT);
    tapLamp(t, Y);
    pickTin(t, TIN_CUP);
    tapLamp(t, A);
    assert(windowSign(t->p.roadLamps, east) == TIN_CUP);
    tapLamp(t, A);
    tapLamp(t, A);
    assert(t->p.area == sites[far].area && t->p.xp == p.xp + 60 && t->p.gold == p.gold);
    assert(lightDriver(&t->p, !east) == 1 && lightDriver(&t->p, east) < 0);
    assert(localMinute(&t->p) == 19 * 60 && !t->haul.xp);
}

static void whoGotHome(Game *t) {
    Save p = homeByCart;
    p.x = sites[KETTLE_LIGHT].x;
    p.z = sites[KETTLE_LIGHT].z - 1.55f;
    p.lateCart = 0;
    for (int night = 0; night < 12; ++night)
        passTime(&p, DAY_TICKS);
    assert(valid(&p) && !lightOpen(&p) && !p.roadLamps && !lightTask(&p, Q_RUFUS));
    resume(t, p);
    assert(!siteStands(t, KETTLE_LIGHT) && !siteStands(t, BELLWATER_LIGHT));
    assert(!hasLead(&p, Q_RUFUS) && !hasPage(pendingStories(&p), Q_RUFUS));
    p.lateCart = homeByCart.lateCart | AVIS_WAIT | AVIS_DAWN;
    assert(lightOpen(&p) && strstr(lightAtTable(&p), "wait"));
    for (unsigned mode = USE_HANDHELD; mode < GUIDE_CHOICES; ++mode) {
        Save back = p;
        back.guideChoice = mode;
        resume(t, back);
        atInn(t, 0, LIGHT_OFFER);
        assert(strstr(lightVoice(&t->p, 0), "light"));
        tapLamp(t, A);
        tapLamp(t, A);
        assert(t->p.tracked == Q_BELL && t->p.guideChoice == mode);
        tapLamp(t, X);
        assert(t->p.tracked == Q_RUFUS && lightChapter(&t->p)->task.site == BELLWATER_LIGHT);
        assert(goal(t)->site == EAST_ROAD && lightTask(&t->p, Q_RUFUS)->site == EAST_ROAD);
        enter(t, BELLWATER, sites[BELLWATER_LIGHT].x, sites[BELLWATER_LIGHT].z + 1.55f);
        assert(goal(t)->site == BELLWATER_LIGHT && !lightAsk(t, HETTIE));
        assert(innVisit(t, HETTIE) && (t->p.inn & MET_HETTIE));
        assert(!lightAsk(t, HETTIE) && !(t->p.inn & OWN_INN));
        atInn(t, 1, LIGHT_CUT);
        tapLamp(t, A);
        tapLamp(t, A);
        pickTin(t, TIN_CUP);
        // The last half-hour of darkness belongs to the road.
        t->p.clock = DAY_TICKS - MINUTE_TICKS;
        int sunrise = t->p.sunrises;
        tapLamp(t, A);
        assert(t->p.sunrises == sunrise + 1 && localMinute(&t->p) == 389 && t->p.xp == p.xp + 60);
        assert(t->p.guideChoice == mode && (t->p.roadLamps & LAMP_DAWN) && completed(&t->p, Q_RUFUS));
        assert(!dinahVisiting(&t->p));
        assert((t->p.inn & MET_HETTIE) && !(t->p.inn & INN_OPENED));
    }
    // A friend can visit an open inn. Sitting with Dinah does not add
    // a paying guest and nobody is present both here and at the bowls.
    p.inn = MET_HETTIE | READ_SALE | SAW_INN | OWN_INN | INN_OPENED | MENDED * 7;
    int rate = innRate(&p);
    assert(valid(&p) && rate > 0 && !dinahVisiting(&p));
    p.roadLamps = LAMP_AGREED | NIGHT_RUN | TIN_CUP * AT_KETTLE | TIN_MITT * AT_BELLWATER;
    assert(valid(&p) && dinahVisiting(&p) && innRate(&p) == rate && strstr(lightAtTable(&p), "Hettie"));
    p.area = ROADHOUSE;
    p.x = 0;
    p.z = -4;
    resume(t, p);
    assert(innVisitor(&p, 0) == INN_DINAH && innVisitor(&p, 1) < 0 && innVisitor(&p, 2) < 0);
    t->p.clock = DAY_TICKS / 2;
    assert(strstr(innVisit(t, FIRST_GUEST), "shield"));
    t->p.lateCart = AVIS_NOTE | AVIS_SIGN | AVIS_HOME | AVIS_HERE | AVIS_RUBBINGS | 21 * AVIS_CART;
    assert(strstr(innVisit(t, FIRST_GUEST), "spring"));
}

// A walk from Marn's letter box used to slip between the pole and
// Rufus. At shoulder height the camera went right through the tin.
static void besideTheTin(Game *t, const Site *s) {
    for (int side = -1; side <= 1; side += 2) {
        // A traveler saved inside that old gap can still step out on
        // either side. Returning to the post slides along the broad edge.
        t->p.x = s->x + .51f;
        t->p.z = s->z + side * .024f;
        assert(occupied(t, t->p.area, t->p.x, t->p.z, .32f));
        for (int k = 0; k < 15; ++k)
            moveTraveler(t, 0, side * .06f);
        assert(!occupied(t, t->p.area, t->p.x, t->p.z, .32f));
        for (int k = 0; k < 10; ++k)
            moveTraveler(t, .034f, -side * .06f);
        assert(t->p.x > s->x + .83f && (t->p.z - s->z) * side > .64f);
        assert(nearest(t) == s - sites);
        for (int i = 0; i < 360; i += 5) {
            t->p.yaw = PI * i / 180;
            updateCamera(t, true);
            float x = t->view.x - s->x, z = t->view.z - s->z;
            assert(fabsf(x) > .71f || fabsf(z) > .25f);
            assert(dist(x - RUFUS_SEAT, z) > .44f);
        }
    }
}

static void turnRoundTheLamp(Game *t) {
    for (int side = 0; side < 2; ++side) {
        const Site *s = sites + (side ? BELLWATER_LIGHT : KETTLE_LIGHT);
        Save p = homeByCart;
        p.roadLamps = NIGHT_RUN | LAMP_AGREED | TIN_CUP * AT_KETTLE | TIN_MITT * AT_BELLWATER |
                      (side ? RUFUS_EAST : 0);
        p.x = s->x - .95f;
        p.z = s->z + (side ? 1.63f : -1.63f);
        p.area = s->area;
        assert(valid(&p));
        for (int steady = 0; steady < 2; ++steady) {
            resume(t, p);
            t->opt.steady = steady;
            assert(nearest(t) == s - sites && !occupied(t, p.area, p.x, p.z, .31f));
            assert(occupied(t, p.area, s->x, s->z, .31f));
            for (int i = 0; i < 360; ++i) {
                t->p.yaw = PI * i / 180;
                updateCamera(t, true);
                assert(isfinite(t->view.arm) && t->view.arm >= 0);
                for (int j = 1; j <= 10; ++j) {
                    float x = p.x + (t->view.x - p.x) * j / 10;
                    float z = p.z + (t->view.z - p.z) * j / 10;
                    assert(dist(x - s->x, z - s->z) > .82f);
                    assert(dist(x - s->x - RUFUS_SEAT, z - s->z) > .6f);
                }
            }
            besideTheTin(t, s);
        }
    }
}

void lampChecks(void) {
    init(&g);
    stencilRecords();
    whoGotHome(&g);
    turnRoundTheLamp(&g);
    for (int choice = 0; choice < 8; ++choice)
        for (int east = 0; east < 2; ++east)
            throughTheCut(&g, choice, east);
    puts("PASS the night cart, both lamps, all crossings, nine sets of pictures and one fare home");
}
