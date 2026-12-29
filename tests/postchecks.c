#include "charge.h"
#include "roadtime.h"

static const Save postStart = {
    .area = FIELD, .x = WAYSIDE_X - 1.6f, .z = WAYSIDE_Z,
    .hp = 100, .gold = 21, .xp = 240, .flags = HEARD, .tracked = Q_BELL,
    .lateCart = AVIS_NOTE | AVIS_SIGN | AVIS_HERE | AVIS_HOME | 42 * AVIS_CART,
    .roadLamps = NIGHT_RUN | LAMP_AGREED | TIN_CUP * AT_KETTLE | TIN_MITT * AT_BELLWATER
};

// Other route checks also visit the road before and after signing.
void postVisitFixture(Save *p, bool east, bool open) {
    p->lateCart = postStart.lateCart;
    p->roadLamps = postStart.roadLamps;
    p->turn = TURN_HERE | (east ? TURN_EAST : 0);
    if (open)
        p->turn |= WITH_OLWEN | SAW_GLASS | SET_GLASS | READ_ENDS | PAIR_PRINT | DRY_WALK;
    assert(validTurn(p));
}

static void fitGlass(void) {
    // Every possible misalignment can be recovered in at most three
    // turns. Asking for a move doesn't make it or assume a fresh start.
    for (int state = 0; state < 27; ++state) {
        Haul w = {.turn = {state % 3, (state / 3) % 3, state / 9}};
        for (int i = 0; i < GLASSES; ++i) {
            int n = turnMoves(&w, i);
            assert(n >= -1 && n <= 1);
            if (n) {
                turnDisk(&w, i, n);
                assert(!turnMoves(&w, i));
            }
        }
        assert(w.turn[0] == 0 && w.turn[1] == 2 && w.turn[2] == 1);
    }
}

// Build the allowed records forward from a traveler who has used
// the night cart. Either stone can be seen before hiring anybody.
static void postRecords(void) {
    static bool ok[TURN_BITS + 1];
    ok[0] = true;
    for (int east = 0; east <= 1; ++east)
        for (unsigned seen = 0; seen < 4; ++seen) {
            unsigned base = TURN_HERE | (east ? TURN_EAST : 0) | (seen * TRIED_WEST);
            ok[base] = true;
            for (int who = 0; who < 2; ++who)
                for (int desk = 0; desk < 3; ++desk)
                    for (int bell = 0; bell < 3; ++bell) {
                        const unsigned mirrors[] = {0, SAW_GLASS, SAW_GLASS | SET_GLASS};
                        const unsigned hares[] = {0, WOUND_HARES, WOUND_HARES | STOPPED_HARES};
                        unsigned sheet = base | (who ? WITH_CORIN : WITH_OLWEN) | mirrors[desk] | hares[bell];
                        ok[sheet] = true;
                        if (desk == 2 || bell == 2) {
                            if (seen & 1)
                                ok[sheet | GOOSE_PRINT] = true;
                            if (seen & 2)
                                ok[sheet | POST_BELL_PRINT] = true;
                            if (seen == 3) {
                                ok[sheet | PAIR_PRINT] = true;
                                ok[sheet | PAIR_PRINT | MAIL_COACH] = true;
                                ok[sheet | PAIR_PRINT | DRY_WALK] = true;
                            }
                        }
                    }
        }
    Save p = postStart;
    assert(valid(&p));
    for (unsigned bits = 0; bits <= TURN_BITS; ++bits) {
        p.turn = bits;
        assert(validTurn(&p) == ok[bits]);
        Save early = p;
        early.roadLamps &= ~NIGHT_RUN;
        assert(validTurn(&early) == !bits);
    }
    p.turn = TURN_HERE | (TURN_BITS + 1);
    assert(!valid(&p));
    p.turn = 0;
    p.area = HARES_TURN;
    assert(!valid(&p));
}

static void tell(Game *t, unsigned hit) {
    assert(t->page == HAUL_PAGE);
    haulInput(t, (Cmd){.hit = hit});
    assert(valid(&t->p));
}

static void atSurvey(Game *t, int site, int mode) {
    t->p.x = sites[site].x;
    t->p.z = sites[site].z + (site == TURN_TABLE || site == TURN_BARROW ? 1.2f : -1.17f);
    walkTheLine(t, true);
    assert(nearest(t) == site);
    assert(!turnVisit(t, site));
    assert(t->page == HAUL_PAGE && t->haul.mode == mode);
}

static void signFor(Game *t, bool east, bool corin, bool firstBell, bool coach) {
    resume(t, postStart);
    if (east)
        enter(t, BELLWATER, RIVERSIDE_X + 1.6f, RIVERSIDE_Z);
    int post = east ? TURN_RIVERSIDE : TURN_WAYSIDE;
    int near = east ? TURN_FALLS : TURN_HOME;
    int far = east ? TURN_HOME : TURN_FALLS;
    assert(valid(&t->p) && nearest(t) == post);
    assert(!turnVisit(t, post));
    tell(t, B);
    assert(!t->p.turn);
    assert(!turnVisit(t, post));
    tell(t, A);
    assert(t->page == PLAY && goal(t)->site == near && t->p.tracked == Q_BELL);
    pinDirection(t, AREA_PIN - (east ? FIELD : BLACKROOT));
    assert(goal(t)->site == near);
    pinDirection(t, 0);
    assert(turnVisit(t, far) && t->p.area == HARES_TURN);
    assert(!turnVisit(t, near) && nearest(t) == post && valid(&t->p));
    assert(!turnVisit(t, post));
    tell(t, A);
    assert(turnVisit(t, TURN_GLASS) && turnVisit(t, TURN_CHALLENGE));
    atSurvey(t, TURN_TABLE, TURN_HELP);
    tell(t, corin ? DOWN : UP);
    tell(t, A);
    assert((t->p.turn & TURN_WITNESS) == (corin ? WITH_CORIN : WITH_OLWEN));
    atSurvey(t, TURN_GLASS, TURN_DISKS);
    tell(t, RIGHT);
    tell(t, B);
    resume(t, t->p);
    atSurvey(t, TURN_GLASS, TURN_DISKS);
    tell(t, LEFT);
    tell(t, UP);
    tell(t, RIGHT);
    tell(t, A);
    assert(t->p.turn & SET_GLASS);
    assert(!siteStands(t, TURN_BARROW) && !completed(&t->p, Q_TURN));
    for (int i = 0; i < 2; ++i) {
        int id = (firstBell != i) ? TURN_BELL : TURN_GOOSE;
        t->p.x = sites[id].x;
        t->p.z = TURN_ROAD_Z;
        walkTheLine(t, true);
        assert(nearest(t) == id && turnVisit(t, id) && turnSigned(t->p.turn) == i);
        resume(t, t->p);
        assert(turnChapter(&t->p)->task.site == (i ? TURN_TABLE : firstBell ? TURN_GOOSE : TURN_BELL));
    }
    atSurvey(t, TURN_TABLE, TURN_OFFER);
    tell(t, coach ? UP : DOWN);
    tell(t, A);
    assert(t->haul.mode == TURN_SEAL);
    tell(t, B);
    tell(t, B);
    resume(t, t->p);
    assert(!completed(&t->p, Q_TURN) && t->p.xp == 240);
    atSurvey(t, TURN_TABLE, TURN_OFFER);
    tell(t, coach ? UP : DOWN);
    tell(t, A);
    tell(t, A);
    assert(t->p.xp == 320 && completed(&t->p, Q_TURN));
    assert(t->p.turn & (coach ? MAIL_COACH : DRY_WALK));
    tell(t, A);
    resume(t, t->p);
    assert(siteStands(t, TURN_BARROW));
    assert(goal(t)->site == TURN_HOME && strstr(hintFor(t, Q_BELL), "west gate"));
    assert(questStep(t, Q_ROOTS)->site == TURN_FALLS && strstr(hintFor(t, Q_ROOTS), "east gate"));
    assert(t->p.area == HARES_TURN && t->p.tracked == Q_BELL);
    assert(roadTo(HARES_TURN, INN_CELLAR)->site == TURN_FALLS);
    assert(roadTo(HARES_TURN, WINDMERE)->site == TURN_HOME);
    assert(roadTo(HARES_TURN, CHOIR)->site == TURN_FALLS);
    assert(roadTo(HARES_TURN, CRYPT)->site == TURN_FALLS);
    assert(roadTo(CHOIR, HARES_TURN)->site == CHOIR_OUT);
    assert(roadTo(CRYPT, HARES_TURN)->site == CRYPT_OUT);
    pinDirection(t, AREA_PIN - BLACKROOT);
    assert(goal(t)->site == TURN_FALLS);
    pinDirection(t, 0);
    assert(t->p.tracked == Q_BELL && goal(t)->site == TURN_HOME);
    for (int quest = 0; quest < QUEST_COUNT; ++quest) {
        int gate = questStep(t, quest)->site;
        assert(t->p.area == HARES_TURN);
        if (quest == Q_POSTSCRIPT)
            assert(gate == GOOSE_TABLE);
        else
            assert(gate == TURN_HOME || gate == TURN_FALLS);
    }
    assert(strstr(lightVoice(&t->p, 1), coach ? "glass" : "supper"));
    assert(strstr(lightVoice(&t->p, 0), coach ? "coach" : "roof"));
    if (!coach) {
        atSurvey(t, TURN_BARROW, TURN_FOOD);
        tell(t, A);
        assert(!stock(&t->p, SUPPER) && t->p.gold == 21);
    }
    assert(changeStock(&t->p, TROUT, 1));
    int item = coach ? SKY_GLASS : SUPPER;
    assert(changeStock(&t->p, item, 99));
    atSurvey(t, TURN_BARROW, TURN_FOOD);
    tell(t, A);
    assert(t->p.gold == 21 && stock(&t->p, TROUT) == 1 && stock(&t->p, item) == 99);
    assert(changeStock(&t->p, item, -1));
    atSurvey(t, TURN_BARROW, TURN_FOOD);
    tell(t, A);
    assert(t->p.gold == (coach ? 13 : 17) && stock(&t->p, TROUT) == coach && stock(&t->p, item) == 99);
    resume(t, t->p);
    atSurvey(t, TURN_TABLE, TURN_OPEN);
    tell(t, A);
    assert(t->p.xp == 320 && t->p.tracked == Q_BELL);
    assert(!turnVisit(t, far) && t->p.area == (east ? FIELD : BELLWATER));
    assert(nearest(t) == (east ? TURN_WAYSIDE : TURN_RIVERSIDE));
    assert(!turnVisit(t, nearest(t)));
    tell(t, A);
    assert(!turnVisit(t, near) && nearest(t) == post);
    if (coach) {
        for (int i = 0; i < 2; ++i) {
            int minute = i ? 95 : 13 * 60;
            passTime(&t->p, ticksToMinute(&t->p, minute));
            assert(!turnVisit(t, nearest(t)));
            tell(t, DOWN);
            tell(t, A);
            assert(localMinute(&t->p) == (i ? 365 : 785) && t->p.gold == 13);
        }
        assert(nearest(t) == post);
    }
    assert(t->p.xp == 320 && t->p.tracked == Q_BELL && t->p.roadLamps == postStart.roadLamps);
}

static void leaveTheContest(Game *t) {
    Save s = postStart;
    s.area = HARES_TURN;
    s.x = LANTERN_X;
    s.z = LANTERN_Z;
    s.turn = TURN_HERE | WITH_CORIN | WOUND_HARES | TRIED_EAST;
    s.flags |= ARMED;
    s.weapon = SWORD;
    s.hp = 1;
    assert(valid(&s));
    resume(t, s);
    assert(hostile(t, SWIFT_FOE) && hostile(t, SURE_FOE));
    t->p.x = s.x;
    t->p.z = s.z;
    t->shield = 1;
    for (int i = 0; i < HARE_HOLD; ++i)
        haresTick(t);
    assert(t->hares.anchor == SURE_FOE && t->hares.runner == SWIFT_FOE);
    Enemy *e = &t->enemy[SWIFT_FOE];
    e->wind = 0;
    e->drive = 1;
    e->x = 3;
    e->z = LANTERN_Z;
    t->hares.phase = HARE_DASH;
    t->fight.glow = 120;
    haresTick(t);
    assert(hareVulnerable(t, SWIFT_FOE) && t->hares.left > HARE_BREATH);
    assert(!postHareBlow(t, SURE_FOE, 40));
    assert(postHareBlow(t, SWIFT_FOE, 11) == 11 && t->hares.phase == HARE_CROSS);
    assert(!postHareBlow(t, SWIFT_FOE, 11) && !strstr(t->msg, "Counter Swift"));
    t->p.z = HARE_LINE - .1f;
    float x = e->x;
    haresTick(t);
    assert(!t->hares.engaged && !t->fight.conflict && fabsf(e->x - x) < .15f);
    for (int i = 0; i < 160; ++i)
        haresTick(t);
    assert(e->x == -LANTERN_X && e->z == POST_HILL && e->hp == encounters[SWIFT_FOE].hp);
    t->p.z = LANTERN_Z;
    t->invul = t->shield = 0;
    hurt(t, SWIFT_FOE, false);
    assert(t->p.hp <= 0 && !combat(t, (Cmd){0}));
    assert(t->p.area == HARES_TURN && t->p.hp == 100 && !inDanger(&t->p));
    assert(t->p.turn == s.turn && t->p.gold == s.gold && t->p.xp == s.xp);
    // Leaving a fight doesn't close the peaceful route.
    atSurvey(t, TURN_GLASS, TURN_DISKS);
    tell(t, LEFT);
    tell(t, UP);
    tell(t, RIGHT);
    tell(t, A);
    resume(t, t->p);
    assert((t->p.turn & SET_GLASS) && turnChapter(&t->p)->task.site == TURN_GOOSE);
}

void postRoadChecks(void) {
    init(&g);
    fitGlass();
    postRecords();
    leaveTheContest(&g);
    for (int i = 0; i < 16; ++i)
        signFor(&g, i & 1, i & 2, i & 4, i & 8);
    lastPostChecks(&g);
    puts("PASS all survey words, 27 skies, 16 journeys, both gates and both stalls");
}
