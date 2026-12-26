#include "pilot.h"
#include "conversations.h"
#include <string.h>

static void at(int site, const char *view) {
    assert(g.page == PLAY && g.p.area == sites[site].area);
    if (site == KIT || site == BESS || site == MAUD)
        catchUp(site);
    else
        strollTo(site);
    assert(nearest(&g) == site);
    if (view) {
        if (site == SALT_HATCH)
            look(71.58f, -606.21f, .046f);
        if (site == COLD_CUP)
            look(55.12f, -604.95f, .23f);
        pauseSteps(29);
        mark(view);
    }
    press(A);
}
static void onPage(int mode) {
    assert(g.page == CASE_PAGE && g.file.kind == SALT_FILE && (int)g.file.mode == mode);
    assert(!onPlank(&g) && valid(&g.p));
}
static void journal(bool open) {
    press(SELECT);
    assert(g.page == BOOK && g.bookTab == QUESTS);
    for (int i = 0; i < QUEST_COUNT && g.row != Q_THIRD; i++)
        press(DOWN);
    assert(g.row == Q_THIRD);
    if (open) {
        press(Y);
        onPage(FILE_NOTES);
    } else {
        press(X);
        assert(g.page == PLAY && g.p.tracked == Q_THIRD);
    }
}
static void readNote(int note) {
    assert(g.file.mode == FILE_NOTES || g.file.mode == FILE_PAIR);
    for (int i = 0; i < CUP_NOTES && g.file.row != note; ++i)
        press(DOWN);
    assert(g.file.row == note);
    press(A);
}
static void linkNotes(int a, int b, int link) {
    unsigned old = g.p.thirdCup;
    readNote(a);
    onPage(FILE_PAIR);
    readNote(b);
    onPage(link ? FILE_PROOF : FILE_SHOW);
    assert(g.p.thirdCup == (old | link));
    press(A);
    onPage(FILE_NOTES);
}
static void takeNote(int n, const char *view) {
    int site = cupNotes[n].site;
    assert(!(g.p.thirdCup & (CASE_NOTE << n)));
    at(site, view);
    for (int t = 0; t < 5 && g.page == TALK && !(g.p.thirdCup & (CASE_NOTE << n)); ++t) {
        press(B);
        at(site, NULL);
    }
    assert(g.page == TALK && (g.p.thirdCup & (CASE_NOTE << n)));
    static const char *const names[] = {"underTheCup", "aSecondSlice", "twoNumbers",
                                        "theLoftDoor", "anEmptyTin",   "inThePipe"};
    mark(names[n]);
    press(B);
    assert(g.page == PLAY);
}
static void crank(void) {
    for (int n = 0; n < 7 && !cupReady(g.p.thirdCup); ++n) {
        int key = hoistHint(g.p.thirdCup);
        assert(key == LEFT || key == RIGHT);
        press(key);
    }
    assert(cupReady(g.p.thirdCup));
}
static void invite(int n, bool fresh) {
    onPage(FILE_TABLE);
    for (int i = 0; i < 3 && g.file.row != n; i++)
        press(DOWN);
    press(A);
    onPage(FILE_DAY);
    if (fresh)
        mark(n == 0 ? "atSix" : n == 1 ? "noErrands" : "noScales");
    unsigned before = g.p.thirdCup;
    if (!birthdayAnswer(n))
        press(RIGHT);
    press(A);
    onPage(FILE_DAY);
    assert(g.p.thirdCup == before && g.file.text);
    for (int i = 0; i < 3 && g.file.row != birthdayAnswer(n); i++)
        press(RIGHT);
    press(A);
    onPage(FILE_HELP);
    press(A);
    assert(g.file.text == 2 && g.p.thirdCup == before);
    press(Y);
    if (!n) {
        bool across = g.p.thirdCup & OLD_ABOVE;
        int more = across ? RIGHT : UP, less = across ? LEFT : DOWN;
        assert(birthdayHint(&g) == more);
        press(across ? UP : RIGHT);
        press(more | less);
        assert(!g.file.row);
        press(more);
        press(more);
        pauseSteps(30);
        mark("asTallAsSix");
        press(more);
        mark("theLastNotch");
        press(more);
        assert(birthdayHint(&g) == less);
        press(less);
    } else if (n == 1) {
        press(RIGHT);
        assert(g.file.step == 0);
        press(LEFT);
        pauseSteps(30);
        if (fresh)
            mark("aFishInTheRoof");
        press(RIGHT);
        press(LEFT);
    } else {
        for (int i = 0; i < 4; i++)
            press(LEFT);
        assert(g.file.row == 8 && birthdayHint(&g) == X);
        press(X);
        press(RIGHT);
        press(LEFT);
        press(LEFT);
        press(A);
        press(LEFT);
        press(RIGHT);
        pauseSteps(30);
        mark("theSecondBoat");
        press(RIGHT);
    }
    assert(birthdayHint(&g) == A && g.p.thirdCup == before);
    press(A);
    onPage(FILE_GIFT);
    assert(g.file.second != fresh && g.p.thirdCup == (before | (BESS_DAY << n)));
    if (fresh) {
        pauseSteps(48);
        mark(n == 0 ? "tallestOfAll" : n == 1 ? "aBowForKit" : "mumsDayOff");
    }
    press(A);
    onPage(FILE_TABLE);
}
static int gifts(const Save *p) {
    return stock(p, STARBLOOM) + stock(p, COMB) + stock(p, TROUT) + stock(p, SKY_GLASS);
}
void thirdWalk(bool all) {
    assert(g.page == PLAY && g.p.area == FIELD && thirdOpen(&g.p) && !g.p.thirdCup);
    int xp = g.p.xp, gold = g.p.gold;
    int treats = gifts(&g.p);
    assert(!(g.p.hop & BROUGHT_ONE));
    mark("aMissingCup");
    takeNote(all ? CUP_RIM : COPPER_TAP, all ? "teaStools" : "weightFirst");
    // The long way from the cottage gives Cinder a full walk. On the
    // early route we haven't met her. A sunrise at tea clears her bit.
    if (!all) {
        assert(canFetch(&g.p) && following(&g.p, BELLWING) && (g.p.hop & BROUGHT_ONE));
        assert(gifts(&g.p) == treats + 1);
        xp += 5;
    }
    assert(g.p.xp == xp);
    journal(false);
    journal(true);
    mark("pencilledHeights");
    press(X);
    onPage(FILE_SHOW);
    press(B);
    readNote(KIT_SAID);
    assert(g.page == PLAY && spotPin(&g) == KIT);
    takeNote(KIT_SAID, "missedTheHorn");
    takeNote(KITE_SALT, "atTheFlyingFish");
    if (all)
        takeNote(BESS_SAID, "marksOnTheDoor");
    takeNote(LEDGER_CHALK, "weighBook");
    if (all)
        takeNote(COPPER_TAP, "belowTheChimneys");
    resumeTrip();
    journal(true);
    linkNotes(LEDGER_CHALK, KIT_SAID, 0);
    linkNotes(COPPER_TAP, LEDGER_CHALK, LIFT_BELL);
    if (all)
        linkNotes(BESS_SAID, CUP_RIM, OLD_OAK);
    linkNotes(KIT_SAID, KITE_SALT, TWO_CAKES);
    linkNotes(KITE_SALT, KIT_SAID, TWO_CAKES);
    mark("twoOrThree");
    press(X);
    onPage(FILE_WHERE);
    press(A);
    assert(!(g.p.thirdCup & FOUND_HOIST));
    mark("tryTheScales");
    press(DOWN);
    press(A);
    onPage(FILE_SHOW);
    assert(g.p.thirdCup & FOUND_HOIST);
    press(A);
    assert(spotPin(&g) == SALT_HATCH || (!g.pin && nearest(&g) == SALT_HATCH));
    at(SALT_HATCH, "theBlueHatch");
    onPage(FILE_START);
    mark("aVoiceBelow");
    press(A);
    assert(g.p.area == WEIGH_HOUSE);
    look(0, 5, .13f);
    pauseSteps(36);
    mark("theWeighHouse");
    assert(printKnown(&g.p, PIPE_PLATE) && !printKnown(&g.p, NOTCH_PLATE));
    at(SCALE_DRUM, "anEmptySocket");
    assert(g.page == TALK);
    press(B);
    int first = all ? SCALE_LEFT : SCALE_RIGHT;
    at(first, "aLooseRope");
    onPage(FILE_THREAD);
    mark("theRoundHandle");
    press(A);
    at(SCALE_OUT, NULL);
    resumeTrip();
    assert(g.p.area == FIELD && goal(&g)->site == SALT_HATCH);
    at(SALT_HATCH, NULL);
    assert(g.page == PLAY && goal(&g)->site != first);
    at(all ? SCALE_RIGHT : SCALE_LEFT, "aSecondRope");
    onPage(FILE_THREAD);
    mark("theSquareHandle");
    press(B);
    at(SCALE_DRUM, NULL);
    onPage(FILE_PANS);
    press(A);
    assert(!cupReady(g.p.thirdCup) && g.file.text == 2);
    press(Y);
    mark("howToLift");
    press(RIGHT);
    press(B);
    unsigned old = g.p.thirdCup;
    resumeTrip();
    assert(old == g.p.thirdCup);
    at(SCALE_DRUM, NULL);
    press(X);
    crank();
    mark("twoAndThree");
    press(A);
    assert(g.p.thirdCup & LOWER_PIN);
    press(LEFT);
    press(X);
    assert(panLoad(g.p.thirdCup, 0) == 2 && panLoad(g.p.thirdCup, 1) == 3);
    press(B);
    at(SCALE_OUT, NULL);
    resumeTrip();
    at(SALT_HATCH, NULL);
    at(SCALE_DRUM, NULL);
    onPage(FILE_PANS);
    assert(g.p.thirdCup & LOWER_PIN);
    crank();
    mark("oneAndOne");
    press(A);
    onPage(FILE_RETURN);
    pauseSteps(38);
    mark("yellowApron");
    pauseSteps(148);
    mark("upToTheLight");
    press(A);
    resumeTrip();
    at(MAUD, "aSecondTick");
    assert(g.page == TALK && g.p.thirdCup & MAUD_SAID);
    mark("cutItDown");
    press(A);
    at(SCALE_OUT, NULL);
    at(COLD_CUP, NULL);
    if (!all)
        assert(g.p.sunrises == 15 && roostGuest(&g.p) == KIND_BLUEBELL);
    onPage(FILE_MEET);
    mark("waitForMum");
    press(B);
    assert(!(g.p.thirdCup & TEA_TOGETHER));
    at(COLD_CUP, NULL);
    press(A);
    onPage(FILE_END);
    if (!all)
        assert(g.p.sunrises == 16 && roostGuest(&g.p) == KIND_RUSTY && !(g.p.hop & BROUGHT_ONE));
    assert(coastalTea(&g) && (g.p.thirdCup & TEA_TOGETHER));
    mark("backToBackAgain");
    pauseSteps(128);
    mark("turnRound");
    press(A);
    resumeTrip();
    at(SALT_HATCH, NULL);
    at(LONG_DOOR, "oneVeryTallMark");
    onPage(FILE_MEASURE);
    press(DOWN);
    mark("bothNames");
    if (!all)
        press(UP);
    press(A);
    onPage(FILE_END);
    pauseSteps(40);
    mark("aPlaceForTheDoor");
    assert(printKnown(&g.p, NOTCH_PLATE));
    press(A);
    resumeTrip();
    assert(completed(&g.p, Q_THIRD) && !!(g.p.thirdCup & OLD_ABOVE) == all);
    at(LONG_DOOR, NULL);
    assert(g.page == TALK);
    press(B);
    at(BIRTH_TABLE, "threePlaces");
    mark("anInvitation");
    invite(all ? 0 : 2, true);
    press(B);
    resumeTrip();
    at(BIRTH_TABLE, NULL);
    invite(1, true);
    invite(all ? 2 : 0, true);
    invite(1, false);
    press(B);
    assert((g.p.thirdCup & DAYS_DONE) == DAYS_DONE);
    at(MAUD, "apronFull");
    press(B);
    journal(true);
    press(X);
    onPage(FILE_LETTER);
    mark("oneMoreChair");
    press(B);
    press(B);
    press(B);
    assert(g.page == PLAY);
    at(SCALE_OUT, NULL);
    if (all) {
        at(KIT, NULL);
        assert(g.page == TALK && g.p.thirdCup & KIT_THANKS);
        press(B);
        at(BESS, NULL);
        assert(g.page == TALK && g.p.thirdCup & BESS_THANKS);
        press(B);
    }
    resumeTrip();
    assert(g.p.area == FIELD && g.p.xp == xp + 105 && g.p.gold == gold);
    assert(g.p.tracked == Q_THIRD && valid(&g.p));
    puts("PASS a missing weigher, two stops, the tallest mark and three invitations");
}

static unsigned match(unsigned notes) {
    unsigned pairs = 0;
    for (int a = 0; a < CUP_NOTES; ++a)
        for (int b = 0; b < CUP_NOTES; ++b) {
            int bit = cupMatch(a, b);
            assert(bit == cupMatch(b, a) && (a != b || !bit));
            if (((notes >> a) & (notes >> b) & 1) != 0)
                pairs |= bit;
        }
    return pairs;
}
void thirdChecks(void) {
    _Static_assert(Q_THIRD == 64, "first chapter above 64 stories");
    Game a = {.p = {.hp = 100, .area = FIELD, .lamps = LAMPS_KEPT, .z = -29}};
    introduce(&a, BESS);
    introduce(&a, KIT);
    assert(thirdOpen(&a.p) && valid(&a.p));
    int inferred = 0;
    for (unsigned bits = 0; bits < 1024; ++bits) {
        a.p.thirdCup = bits;
        unsigned possible = match((bits / CASE_NOTE) & CASE_NOTES);
        bool good = !bits || ((bits & CASE_BEGUN) && !(bits & CUP_PAIRS & ~possible));
        assert(validCup(&a.p) == good);
        if (!good || !bits)
            continue;
        assert(thirdChapter(&a.p) && thirdTask(&a.p, Q_THIRD));
        a.p.thirdCup |= FOUND_HOIST;
        bool enough = cupLinks(bits) >= 2;
        assert(validCup(&a.p) == enough);
        inferred += enough;
    }
    assert(inferred > 0);
    a.p.area = WEIGH_HOUSE;
    a.p.x = 0;
    a.p.z = -7;
    unsigned opened = CASE_BEGUN | CASE_NOTE * CASE_NOTES | CUP_PAIRS | FOUND_HOIST | WEIGHED_IN;
    a.p.thirdCup = opened;
    assert(valid(&a.p));
    for (int pin = 0; pin < 2; ++pin)
        for (int drums = 0; drums < 16; drums++) {
            a.p.thirdCup = opened | BOTH_THREADS | (pin * LOWER_PIN) | (drums * LEFT_DRUM);
            assert(validCup(&a.p));
            thirdVisit(&a, SCALE_DRUM);
            assert(a.file.mode == FILE_PANS);
            for (int j = 0; j < 7 && !cupReady(a.p.thirdCup); j++) {
                unsigned before = a.p.thirdCup;
                cupInput(&a, (Cmd){.hit = Y});
                assert(a.p.thirdCup == before);
                cupInput(&a, (Cmd){.hit = hoistHint(before)});
                assert(a.p.thirdCup != before && validCup(&a.p));
            }
            assert(cupReady(a.p.thirdCup));
            cupInput(&a, (Cmd){.hit = A});
            assert(validCup(&a.p) && !!(a.p.thirdCup & MAUD_SAFE) == pin);
            assert(a.p.thirdCup & LOWER_PIN);
        }
    unsigned safe = a.p.thirdCup;
    assert(valid(&a.p));
    // Walk the whole work day, and collide with the arrival station on a reload.
    int moves = 0;
    a.p.clock = 0;
    maudTick(&a, true);
    for (int i = 0; i < DAY_TICKS; i++) {
        a.p.clock = i;
        Point from = a.maud.at;
        maudTick(&a, false);
        assert(a.maud.station);
        Point at = a.maud.at;
        assert(!solid(WEIGH_HOUSE, at.x, at.z, .33f));
        assert(occupied(&a, WEIGH_HOUSE, at.x, at.z, .3f));
        assert(dist(at.x - from.x, at.z - from.z) < .026f);
        moves += a.maud.moving;
    }
    assert(moves > 800);
    a.p.x = a.maud.at.x;
    a.p.z = a.maud.at.z;
    maudTick(&a, true);
    assert(dist(a.p.x - a.maud.at.x, a.p.z - a.maud.at.z) > .97f);
    a.p.z = -7;
    a.p.x = 0;
    a.p.thirdCup = safe | MAUD_SAID | TEA_TOGETHER;
    assert(valid(&a.p));
    for (int i = 0; i < 2; i++) {
        Game b = a;
        thirdVisit(&b, LONG_DOOR);
        cupInput(&b, (Cmd){.hit = DOWN * i});
        cupInput(&b, (Cmd){.hit = A});
        assert(valid(&b.p) && completed(&b.p, Q_THIRD));
        assert(b.p.xp == 105 && !!(b.p.thirdCup & OLD_ABOVE) == i);
        unsigned k = b.p.thirdCup;
        for (int j = 0; j < 29; j++) {
            b.p.thirdCup = k ^ (1u << j);
            if ((1u << j) & (MAUD_SAFE | MAUD_SAID | BOTH_THREADS | TEA_TOGETHER | WEIGHED_IN |
                             LOWER_PIN | FOUND_HOIST | LOAD_MASK))
                assert(!validCup(&b.p));
        }
        b.p.thirdCup = k;
        for (int n = 0; n < CELEBRANTS; n++) {
            for (int which = 0; which < 3; which++) {
                unsigned prev = b.p.thirdCup;
                thirdVisit(&b, BIRTH_TABLE);
                b.file.row = n;
                cupInput(&b, (Cmd){.hit = A});
                b.file.row = which;
                cupInput(&b, (Cmd){.hit = A});
                bool wish = which == birthdayAnswer(n);
                assert((b.file.mode == FILE_HELP) == wish && b.p.thirdCup == prev);
                if (wish) {
                    Game leaving = b;
                    cupInput(&leaving, (Cmd){.hit = B | A});
                    assert(leaving.file.mode == FILE_TABLE && leaving.file.row == n &&
                           leaving.p.thirdCup == prev);
                    for (int taps = 0; taps < 12 && b.file.mode == FILE_HELP; taps++) {
                        cupInput(&b, (Cmd){.hit = Y});
                        assert(b.p.thirdCup == prev);
                        cupInput(&b, (Cmd){.hit = birthdayHint(&b)});
                    }
                    assert(b.file.mode == FILE_GIFT);
                }
                assert(b.p.thirdCup == (prev | (wish ? BESS_DAY << n : 0)));
                assert(valid(&b.p) && b.p.xp == 105 && !b.p.gold);
            }
        }
        assert((b.p.thirdCup & DAYS_DONE) == DAYS_DONE);
    }
    printf("PASS 1024 case records, %d deductions, 32 balances, %d walking ticks, two hangings and "
           "three birthdays\n",
           inferred, moves);
}
