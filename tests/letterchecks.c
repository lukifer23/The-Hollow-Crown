#include "charge.h"
#include "roadtime.h"
#include <string.h>

// These are the reachable entries in the post book, written out
// independently of the reader. The first delivery fixes the order.
static void bookWords(void) {
    static const unsigned arrivals[] = {0, 1, 3, 5, 11, 13, 15, 29, 31, 61, 63};
    for (int signedRoad = 0; signedRoad < 2; ++signedRoad) {
        Save p = {.area = FIELD, .hp = 100};
        postVisitFixture(&p, signedRoad, signedRoad);
        for (unsigned i = 0; i <= 2 * LETTER_BITS + 1; ++i) {
            p.postscript = i;
            bool expected = !i;
            for (int j = 1; j < COUNT(arrivals); ++j)
                if (signedRoad && arrivals[j] == i)
                    expected = true;
            assert(validLetters(&p) == expected && valid(&p) == expected);
        }
        p.postscript = 0;
        p.tracked = Q_POSTSCRIPT;
        assert(!valid(&p));
        p.leads = onePage(Q_POSTSCRIPT);
        assert(valid(&p) == signedRoad);
        if (signedRoad) {
            p.roadLamps = 0;
            assert(!valid(&p));
        }
    }
}

static Save byCloth(unsigned k) {
    Save p = {.area = HARES_TURN, .hp = 100, .xp = 240, .gold = 21, .flags = HEARD,
              .x = BREAKFAST_X, .z = BREAKFAST_Z + 1.2f,
              .postscript = k, .tracked = Q_POSTSCRIPT, .leads = onePage(Q_POSTSCRIPT)};
    postVisitFixture(&p, false, true);
    assert(valid(&p));
    return p;
}
static void fold(Game *t, unsigned key) {
    assert(t->page == HAUL_PAGE);
    haulInput(t, (Cmd){.hit = key});
    assert(valid(&t->p));
}
static void table(Game *t, int site, int mode) {
    assert(t->page == PLAY && siteStands(t, site));
    assert(!letterVisit(t, site));
    assert(t->page == HAUL_PAGE && t->haul.mode == mode);
    haulInput(t, (Cmd){.held = A});
    assert(t->page == HAUL_PAGE && t->haul.mode == mode && !t->haul.score);
}

static void roadSigns(Game *t, int choice, bool east) {
    Save p = byCloth(0);
    p.guideChoice = choice;
    if (east)
        p.turn = (p.turn & ~DRY_WALK) | MAIL_COACH;
    resume(t, p);
    assert(nearest(t) == GOOSE_TABLE && goal(t)->site == GOOSE_TABLE);
    assert(strstr(hintFor(t, Q_POSTSCRIPT), "blue cloth"));
    table(t, GOOSE_TABLE, GOOSE_PICKUP);
    fold(t, RIGHT);
    fold(t, A | B);
    assert(t->page == PLAY && !t->save && !t->p.postscript);
    table(t, GOOSE_TABLE, GOOSE_PICKUP);
    fold(t, east ? DOWN : UP);
    fold(t, A);
    assert(t->p.postscript == (east ? 3u : 1u) && t->save && t->page == PLAY);
    assert(goal(t)->site == (east ? TURN_FALLS : TURN_HOME));
    assert(strstr(hintFor(t, Q_POSTSCRIPT), east ? "east gate" : "west gate"));
    pinDirection(t, AREA_PIN - (east ? FIELD : BELLWATER));
    assert(goal(t)->site == (east ? TURN_HOME : TURN_FALLS));
    pinDirection(t, 0);
    assert(t->p.tracked == Q_POSTSCRIPT && goal(t)->site == (east ? TURN_FALLS : TURN_HOME));

    for (int sent = 0; sent < 2; ++sent) {
        int box = east ? ROADHOUSE_BOX : KETTLE_BOX;
        p = t->p;
        p.area = sites[box].area;
        p.x = sites[box].x;
        p.z = sites[box].z;
        resume(t, p);
        assert(goal(t)->site == box && strstr(hintFor(t, Q_POSTSCRIPT), east ? "blue" : "red"));
        assert(letterAsk(t, INNKEEPER) && !letterAsk(t, HETTIE));
        table(t, box, GOOSE_SORT);
        if (!sent) {
            fold(t, east ? UP : DOWN);
            fold(t, A);
            assert(t->haul.score && !t->save && t->p.postscript == p.postscript);
            fold(t, X);
            fold(t, X);
            assert(t->haul.turn[1] == 2);
            fold(t, B);
            table(t, box, GOOSE_SORT);
        }
        fold(t, east ? RIGHT : LEFT);
        fold(t, A);
        assert(t->haul.mode == GOOSE_REPLY && t->save && !completed(&t->p, Q_POSTSCRIPT));
        fold(t, B);
        assert(goal(t)->site == (east ? TURN_RIVERSIDE : TURN_WAYSIDE));
        assert(strstr(hintFor(t, Q_POSTSCRIPT), "hare post"));
        resume(t, t->p);
        unsigned written = t->p.postscript;
        table(t, box, GOOSE_REPLY);
        fold(t, A);
        assert(!t->save && t->p.postscript == written && t->p.guideChoice == (unsigned)choice);
        p = t->p;
        p.area = HARES_TURN;
        p.x = BREAKFAST_X;
        p.z = BREAKFAST_Z + 1.2f;
        resume(t, p);
        east = !east;
        assert(goal(t)->site == (sent ? GOOSE_TABLE : east ? TURN_FALLS : TURN_HOME));
    }
}

static void welcome(Game *t) {
    Save p = byCloth(GOOSE_BAG);
    // A new lead after shelving the completed survey, including the
    // same label twice. Picking it while following a pin leaves it alone.
    p.tracked = Q_TURN;
    resume(t, p);
    pinDirection(t, AREA_PIN - FIELD);
    int pin = t->pin;
    table(t, GOOSE_TABLE, GOOSE_PICKUP);
    fold(t, A);
    assert(t->pin == pin && pin && t->p.tracked == Q_TURN);
    pinDirection(t, 0);
    resume(t, t->p);
    table(t, GOOSE_TABLE, GOOSE_PICKUP);
    fold(t, A);
    assert(!t->pin && t->save && t->p.tracked == Q_POSTSCRIPT);
    p = t->p;
    p.area = BELLWATER;
    p.x = sites[HETTIE].x;
    p.z = sites[HETTIE].z;
    resume(t, p);
    interact(t, HETTIE);
    assert(t->page == TALK && (t->p.inn & MET_HETTIE) && strstr(t->msg, "blue box"));
    assert(!(t->p.inn & (SAW_INN | OWN_INN)));
    p.postscript = GOOSE_BAG | BOTH_DELIVERED | SHARED_MORNING;
    resume(t, p);
    interact(t, HETTIE);
    assert(t->page == TALK && t->p.inn == MET_HETTIE && strstr(t->msg, "breakfast"));
    p.inn = MET_HETTIE | READ_SALE | SAW_INN | OWN_INN | INN_OPENED | MENDED * 7;
    assert(valid(&p) && dinahVisiting(&p));
    resume(t, p);
    assert(!letterAsk(t, HETTIE));
    interact(t, HETTIE);
    assert(t->page == TALK && strstr(t->msg, "Dinah") && t->p.inn == p.inn);
    p.area = FIELD;
    p.x = sites[INNKEEPER].x;
    p.z = sites[INNKEEPER].z;
    p.picked = 15;
    resume(t, p);
    assert(needsDawn(&t->p) && !letterAsk(t, INNKEEPER));
    interact(t, INNKEEPER);
    assert(t->page == TALK && strstr(t->msg, "dawn"));
    p.picked = 0;
    p.tracked = Q_BELL;
    resume(t, p);
    interact(t, INNKEEPER);
    assert(t->page == TALK && strstr(t->msg, "spoons"));
}

static void morning(Game *t, int clock, bool wait, int xp) {
    Save p = byCloth(GOOSE_BAG | BOTH_DELIVERED);
    p.clock = clock;
    p.sunrises = 99999;
    p.xp = xp;
    assert(valid(&p) && betweenBreakfasts(&p) == wait);
    for (int stop = -1; stop < MENU_PAGES - 1; ++stop) {
        resume(t, p);
        table(t, GOOSE_TABLE, GOOSE_MEET);
        if (stop >= 0) {
            fold(t, A);
            assert(t->haul.mode == GOOSE_GUESTS && !betweenBreakfasts(&t->p));
            for (int i = 0; i < stop; ++i)
                fold(t, A);
            assert(t->haul.row == stop && t->p.clock == (wait ? 0 : clock));
        }
        fold(t, B);
        assert(t->page == PLAY && t->p.postscript == p.postscript && t->p.xp == xp);
        assert(t->p.sunrises == (stop >= 0 && wait ? 0 : 99999));
        assert(!completed(&t->p, Q_POSTSCRIPT));
    }
    resume(t, t->p);
    table(t, GOOSE_TABLE, GOOSE_MEET);
    for (int i = 0; i < MENU_PAGES; ++i)
        fold(t, A);
    int award = xp > MAX_XP - 90 ? MAX_XP - xp : 90;
    assert(t->save && completed(&t->p, Q_POSTSCRIPT));
    assert(t->p.xp == xp + award && t->haul.xp == award && t->p.gold == 21);
    fold(t, A);
    resume(t, t->p);
    assert(!letterTask(&t->p, Q_POSTSCRIPT));
    table(t, GOOSE_TABLE, GOOSE_GUESTS);
    assert(t->haul.turn[2] && !t->haul.row);
    fold(t, X);
    assert(t->haul.turn[1] == 1);
    fold(t, B);
    assert(t->page == HAUL_PAGE && !t->haul.turn[1] && !t->haul.row);
    fold(t, X);
    fold(t, A);
    assert(t->haul.turn[1] == 2);
    fold(t, B);
    assert(t->page == HAUL_PAGE && !t->haul.turn[1] && !t->haul.row);
    for (int i = 0; i < MENU_PAGES; ++i)
        fold(t, A);
    assert(t->page == PLAY && t->p.xp == xp + award && !t->save);
}

static void twoKitchens(Game *t, bool tea) {
    Save p = byCloth(GOOSE_BAG | EAST_FIRST | BOTH_DELIVERED | SHARED_MORNING);
    int box = tea ? ROADHOUSE_BOX : KETTLE_BOX;
    int other = tea ? KETTLE_BOX : ROADHOUSE_BOX;
    p.area = sites[box].area;
    p.x = sites[box].x;
    p.z = sites[box].z;
    resume(t, p);
    t->energy = t->mana = 100;
    table(t, box, GOOSE_KITCHEN);
    fold(t, tea ? DOWN : UP);
    fold(t, A);
    assert(!t->save && t->haul.score == 1 && t->p.postscript == p.postscript);
    fold(t, B);
    t->p.hp = 33;
    t->energy = t->mana = 39;
    table(t, box, GOOSE_KITCHEN);
    fold(t, tea ? RIGHT : LEFT);
    fold(t, A);
    assert(t->p.hp == (tea ? 48 : 78) && t->mana == (tea ? 100 : 39) && t->energy == (tea ? 39 : 100));
    assert(t->save && t->haul.score == 2 && t->p.postscript == (p.postscript | HOT_PLATE));
    fold(t, A);
    p = t->p;
    p.area = sites[other].area;
    p.x = sites[other].x;
    p.z = sites[other].z;
    resume(t, p);
    table(t, other, GOOSE_KITCHEN);
    fold(t, A);
    assert(!t->save && t->p.gold == 21 && t->p.hp == p.hp && (t->p.postscript & HOT_PLATE));
    passTime(&t->p, DAY_TICKS - 1);
    assert(t->p.postscript == p.postscript);
    passTime(&t->p, 1);
    assert(t->p.postscript == (p.postscript & ~HOT_PLATE));
    table(t, other, GOOSE_KITCHEN);
    fold(t, tea ? UP : DOWN);
    fold(t, A);
    assert(t->p.hp == 93 && t->p.xp == p.xp && t->p.gold == 21 && t->p.postscript == p.postscript);
}

void lastPostChecks(Game *t) {
    bookWords();
    welcome(t);
    for (int choice = USE_HANDHELD; choice < GUIDE_CHOICES; ++choice)
        for (int east = 0; east < 2; ++east)
            roadSigns(t, choice, east);
    int ten = 240 * MINUTE_TICKS;
    morning(t, DAY_TICKS - 1, true, 240);
    morning(t, 0, false, MAX_XP);
    morning(t, ten - 1, false, MAX_XP - 2);
    morning(t, ten, true, 0);
    twoKitchens(t, false);
    twoKitchens(t, true);
    puts("PASS two addresses, five guidance settings, missed mornings, seven pages and one helping across two inns");
}
