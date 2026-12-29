#include "fieldmagic.h"
#include "pilot.h"
#include <string.h>

// Arrival, departure and every lesson go through the ordinary controller.
// The long journey leaves Whorl alone. The short one takes all three bouts.
static void modeIs(int mode) {
    if (g.page != MILL_PAGE || g.mill.mode != mode || !valid(&g.p))
        fprintf(stderr, "Expected water table %d, page %d mode %d at %s, school %x: %s\n", mode,
                g.page, g.mill.mode, places[g.p.area].name, g.p.school, g.msg);
    assert(g.page == MILL_PAGE && g.mill.mode == mode && valid(&g.p));
}
static void attend(int site, const char *view) {
    assert(g.page == PLAY && g.p.area == sites[site].area);
    if (!siteStands(&g, site))
        fprintf(stderr, "Unavailable %s, school %x, lake %x\n", sites[site].name, g.p.school,
                g.p.lake);
    assert(siteStands(&g, site));
    strollTo(site);
    if (nearest(&g) != site)
        fprintf(stderr, "Expected %s at %.2f %.2f, got %d\n", sites[site].name, g.p.x, g.p.z,
                nearest(&g));
    assert(nearest(&g) == site);
    if (view) {
        pauseSteps(19);
        mark(view);
    }
}
static void turnTo(int site, const char *view) {
    attend(site, view);
    press(A);
}
static void showHands(void) {
    press(SELECT);
    assert(g.page == BOOK && g.bookTab == QUESTS);
    press(R);
    press(R);
    assert(g.bookTab == SKILLS);
    mark("skillsWithMagic");
    press(SPRINT);
    modeIs(MILL_NOTES);
    mark("threeHands");
    press(RIGHT);
    mark("lightNotes");
    press(LEFT);
    press(LEFT);
    mark("rootsInTheBook");
    press(B);
    assert(g.page == BOOK && g.bookTab == SKILLS);
    press(B);
    assert(g.page == PLAY);
}
static void followPacket(void) {
    assert(schoolOpen(&g.p) && !g.p.school);
    press(SELECT);
    assert(g.page == BOOK && g.bookTab == QUESTS && journalRow(&g.p, Q_SCHOOL) < 0);
    press(SPRINT);
    assert(g.page == CONTENTS && g.index.leads);
    for (int i = 0; i < g.index.count && g.index.ids[g.index.cursor] != Q_SCHOOL; i++)
        press(DOWN);
    assert(g.index.ids[g.index.cursor] == Q_SCHOOL);
    mark("urgentSeedPacket");
    press(X);
    if (g.page == BOOK)
        press(B);
    assert(hasLead(&g.p, Q_SCHOOL) && journalRow(&g.p, Q_SCHOOL) >= 0);
    assert(g.page == PLAY && g.p.tracked == Q_SCHOOL && !g.pin);
}
static void lesson(int h, bool other) {
    const int here[] = {FROST_RILL, TUCK_GLASS, PRACTICE_BED};
    const char *const plate[] = {"jossBoat", "polishedPans", "theFirstBed"};
    const char *const half[] = {"aYardOfIce", "bendTheLight", "feedTheShoot"};
    const char *const next[] = {"aLongSeal", "lightAndTime", "shelterOrReach"};
    const int path[][4] = {{A, X, A, A}, {A, RIGHT, RIGHT, A}, {LEFT, RIGHT, RIGHT, A}};
    int xp = g.p.xp;
    if (h == ICE_HAND) {
        attend(FROST_RILL, NULL);
        look(PAPER_BOAT_X, PAPER_BOAT_Z, .25f);
        mark("aBoatInTheTub");
    }
    turnTo(here[h], plate[h]);
    modeIs(MILL_LESSON);
    assert(g.mill.hand == h && !g.mill.race);
    press(A);
    modeIs(MILL_PUZZLE);
    if (h != BRIGHT_HAND) {
        if (h == ICE_HAND)
            mark("watchTheWater");
        press(h == ICE_HAND ? X : A);
        assert(!g.mill.step && g.mill.message);
        if (h == ICE_HAND) {
            assert(g.mill.message == RILL_POST && !g.mill.hint);
            mark("hitThePiles");
        }
        press(Y);
        assert(g.mill.hint == path[h][0]);
        press(path[h][0]);
        press(UP);
        assert(g.mill.step == 0);
    } else {
        press(LEFT);
        press(A);
        press(R);
        assert(g.mill.row == 0 && g.mill.mirrors == 5);
    }
    press(B);
    assert(g.page == PLAY && g.p.xp == xp);
    resumeTrip();
    turnTo(here[h], NULL);
    press(A);
    for (int j = 0; j < 4; j++) {
        modeIs(MILL_PUZZLE);
        if (j == 2)
            mark(half[h]);
        press(path[h][j]);
    }
    modeIs(MILL_LEARNED);
    assert(handLearned(g.p.school, h) && g.p.xp == xp + 15);
    press(X);
    modeIs(MILL_CHOICE);
    if (other)
        press(DOWN);
    mark(next[h]);
    press(A);
    modeIs(MILL_APPLIED);
    press(A);
    resumeTrip();
    assert(!!(g.p.school & (LONG_FROST << h)) == other);
    turnTo(here[h], NULL);
    press(A);
    for (int j = 0; j < 4; j++)
        press(path[h][j]);
    modeIs(MILL_LEARNED);
    assert(!g.mill.awarded && g.p.xp == xp + 15);
    press(X);
    modeIs(MILL_CHOICE);
    press(DOWN);
    press(B);
    assert(g.page == PLAY && !!(g.p.school & (LONG_FROST << h)) == other);
}
static void useHandAt(int site, int spell, const char *view) {
    attend(site, NULL);
    for (int i = 0;
         i < 1100 && (g.mana < 30 || g.attack || g.cool || g.y || (spell == Y && g.fight.glow) ||
                      (spell == WONDER && g.magic.roots));
         i++)
        cmd((Cmd){0});
    assert(g.page == PLAY && nearest(&g) == site);
    cmd((Cmd){.held = L, .hit = L});
    cmd((Cmd){.held = L | spell, .hit = spell});
    pauseSteps(34);
    if (view)
        mark(view);
    assert(g.page == PLAY);
}
static void receiptFromPipe(void) {
    ringFor(MAP_EMBER);
    int n = stock(&g.p, SKY_GLASS);
    turnTo(STEAM_VALVE, "redValve");
    assert(g.page == TALK && !g.magic.vent);
    press(B);
    useHandAt(STEAM_VALVE, A, "frostOnCopper");
    assert(g.magic.vent > 0);
    if (g.p.school & PAN_LESSON) {
        useHandAt(STEAM_VALVE, Y, NULL);
        assert(g.magic.vent == VENT_LIT);
        pauseSteps(620);
        assert(!g.magic.beacon && g.magic.vent == VENT_LIT);
        mark("sunInTheIce");
    }
    // A spell is temporary. A piece of sky glass is not.
    resumeTrip();
    assert(!g.magic.vent && !(g.p.school & VALVE_GLASS));
    if (g.p.school & PAN_LESSON) {
        useHandAt(STEAM_VALVE, Y, NULL);
        assert(g.magic.beacon && !g.magic.vent);
    }
    useHandAt(STEAM_VALVE, A, NULL);
    assert(g.magic.vent && (g.magic.vent == VENT_LIT) == !!(g.p.school & PAN_LESSON));
    turnTo(STEAM_VALVE, NULL);
    assert(g.page == TALK && (g.p.school & VALVE_GLASS));
    mark("valveClear");
    press(B);
    resumeTrip();
    assert(stock(&g.p, SKY_GLASS) == n + 1);
    turnTo(STEAM_VALVE, NULL);
    press(B);
    assert(stock(&g.p, SKY_GLASS) == n + 1);
}
static void stairVisit(void) {
    useHandAt(LAMP_STEPS, Y, "printsInFlour");
    assert(g.magic.beacon);
    turnTo(LAMP_STEPS, NULL);
    assert(g.page == TALK && (g.p.school & SAW_FOOTING));
    mark("tucksClue");
    press(B);
}
static void windfall(void) {
    ringFor(MAP_WINDMERE);
    if (loopDye(g.p.braid)) {
        assert(following(&g.p, BELLWING));
        pickFinder(FIND_CINDER, SEEK_PIP);
        assert(braidTarget(&g, SEEK_PIP) == APPLE_PIP);
        mark("aNoseForApples");
        press(A);
        assert(spotPin(&g) == APPLE_PIP && g.braid.scout == FIND_CINDER);
    } else
        assert(braidTarget(&g, SEEK_PIP) < 0);
    turnTo(APPLE_PIP, "theLastPip");
    assert(g.page == TALK && (g.p.school & FOUND_PIP));
    mark("aBrownPip");
    press(B);
    resumeTrip();
    useHandAt(APPLE_PIP, WONDER, NULL);
    assert(!(g.p.school & APPLE_TREE) && !g.magic.roots);
    useHandAt(APPLE_PIP, Y, "lightOnASeed");
    useHandAt(APPLE_PIP, WONDER, NULL);
    assert(g.p.school & APPLE_TREE);
    resumeTrip();
    assert(!g.magic.beacon && (g.p.school & APPLE_TREE));
    turnTo(APPLE_PIP, "appleSapling");
    mark("leafLikeAHand");
    press(B);
}
static void setGlass(int hand, const char *picture) {
    int n = stock(&g.p, SKY_GLASS);
    unsigned first = g.p.school;
    turnTo(BINDING_BENCH, NULL);
    modeIs(MILL_BENCH);
    for (int i = 0; i < 4 && g.mill.row != hand + 1; i++)
        press(DOWN);
    assert(g.mill.row == hand + 1);
    if (picture)
        mark(picture);
    press(A);
    modeIs(MILL_BIND);
    if (!(first & HAS_CUFF))
        mark("thePriceOfGlass");
    press(B);
    assert(stock(&g.p, SKY_GLASS) == n && first == g.p.school);
    press(A);
    press(A);
    modeIs(MILL_APPLIED);
    press(A);
    resumeTrip();
    assert(cuffHand(g.p.school) == hand && stock(&g.p, SKY_GLASS) == n - !(first & HAS_CUFF));
}
static void mend(int round) {
    const char *const plate[] = {"shadowOfTheCatch", "iceInTheReeds", "twoDrops"};
    const int move[][9] = {{A, RIGHT, A, RIGHT, A, RIGHT, A, RIGHT, A},
                           {X, X, X, A, X, X, A},
                           {LEFT, A, RIGHT, A, RIGHT, LEFT, LEFT}};
    turnTo(SLUICE_TABLE, round ? NULL : "leftOfWhorl");
    modeIs(MILL_RETURN);
    press(A);
    for (int j = 0; j < (round ? 7 : 9); j++) {
        modeIs(MILL_PUZZLE);
        if (j == 3) {
            if (round == 1) {
                assert(g.mill.at == 3 && g.mill.step == 3 && !g.mill.hint);
                mark("acrossTheFlow");
                press(X);
                assert(g.mill.message == RILL_POST && g.mill.at == 3 && g.mill.step == 3);
                press(UP);
                assert(g.mill.at == 2 && g.mill.step == 2 && !g.mill.message);
                press(X);
                assert(!g.mill.message && g.mill.at == 3 && g.mill.step == 3);
            }
            press(Y);
            assert(g.mill.hint);
            mark(plate[round]);
        }
        press(move[round][j]);
        if (round == 1 && j == 3) {
            assert(g.mill.at == 3 && g.mill.step == 4 && !g.mill.hint);
            mark("theWaterTurns");
        }
    }
    modeIs(MILL_MENDED);
    press(A);
}
static void duel(int round, bool repeat) {
    turnTo(WHORL, round || repeat ? NULL : "aMasterInPearl");
    modeIs(MILL_ROUND);
    if (repeat)
        press(LEFT);
    if (!round)
        mark("wakesForLettuce");
    press(A);
    modeIs(MILL_DUEL);
    Whorl *w = &g.shell;
    assert(w->round == round);
    if (!round && !repeat) {
        press(START);
        modeIs(MILL_HOLD);
        int age = w->age;
        pauseSteps(24);
        assert(w->age == age);
        press(X);
        assert(g.page == PLAY && !runsOpen(g.p.school));
        turnTo(WHORL, NULL);
        press(A);
    }
    bool saw = false, turned = false, space = false, cut = false;
    for (int i = 0; i < 2600 && g.mill.mode == MILL_DUEL; i++) {
        Cmd c = {0};
        float dx = w->sx - w->x, dz = w->sz - w->z, d = dist(dx, dz);
        float want = w->kind * 2.38f;
        bool edge = w->hand == BRIGHT_HAND || whirlSide(w);
        if (w->state == WHORL_OPEN) {
            if (d < finReach(g.p.weapon) - .11f) {
                if (!w->spell && !w->delay && !w->swing)
                    c.hit = X;
            } else {
                c.x = dx / d;
                c.z = dz / d;
            }
        } else if (w->state == WHORL_CHARGE ||
                   (w->state == WHORL_TELL && w->age + 5 >= w->duration)) {
            c.held = L;
        } else if (w->state == WHORL_CIRCLE || w->state == WHORL_TELL || w->state == WHORL_TURN) {
            c.x = clamp(dx + (edge ? want : 0), -1, 1);
            c.z = clamp(dz + (w->sz < 0 ? 2.31f : -2.31f), -1, 1);
            bool follow = repeat && w->hand == ICE_HAND && !w->returning;
            if (follow && w->state == WHORL_TURN && !turned) {
                turned = true;
                mark("firstCurrent");
            }
            if (!follow && whorlReady(w) && !whorlObstacle(&g) && !w->guard && d <= 4.37f &&
                (!edge || -dx * w->kind > .82f)) {
                c.hit = w->hand == BRIGHT_HAND ? Y : w->hand == ICE_HAND ? A : R;
                if (repeat && w->hand == ICE_HAND && w->returning && w->state == WHORL_TELL) {
                    assert(turned && !cut);
                    mark("catchTheReturn");
                    cut = true;
                }
                if (!saw && !repeat) {
                    const char *const marks[] = {"shineFromTheSide", "whenTheShellTurns",
                                                 "beforeTheSpring"};
                    mark(marks[round]);
                    saw = true;
                }
            }
        } else if (w->state == WHORL_REST && w->success && w->hits <= w->round && d > .1f) {
            if (d < WHORL_SPACE + .4f) {
                c.x = -dx / d;
                c.z = -dz / d;
            } else if (repeat && !space) {
                space = true;
                mark("aLongerTurn");
            }
        }
        c.held |= c.hit;
        cmd(c);
    }
    if (repeat)
        assert(space && turned && cut);
    if (g.mill.mode != (repeat ? MILL_PRACTICE : MILL_MENDED))
        fprintf(stderr,
                "Whorl stopped at %d, round %d, hit %d, state %d, turn %d, hand %d, life %d, %s\n",
                g.mill.mode, round, w->hits, w->state, w->turn, w->hand, w->life, whorlMessage(w));
    modeIs(repeat ? MILL_PRACTICE : MILL_MENDED);
    if (repeat) {
        assert((g.p.school & WON_WHIRL) && g.shell.repeat);
        pauseSteps(28);
        mark("looseLettuce");
        pauseSteps(58);
        mark("littleLunch");
    } else
        assert(saw);
    press(A);
}
void millraceWalk(bool fight) {
    assert(schoolOpen(&g.p) && !g.p.school);
    int gold = g.p.gold, xp = g.p.xp;
    ringFor(MAP_VALE);
    followPacket();
    turnTo(OSIER_STEPS, NULL);
    assert(g.p.area == OSIER_TOWN);
    turnTo(SEED_DOOR, "theGreenArch");
    assert(g.p.area == NURSERY && g.p.school == ENTERED_GLASS);
    look(0, 12, .075f);
    mark("glassInTheMorning");
    turnTo(CRESS, NULL);
    assert(g.page == TALK && (g.p.school & MET_CRESS));
    mark("cressCounts");
    press(B);
    resumeTrip();
    turnTo(WHORL, NULL);
    assert(g.page == TALK);
    press(B);
    turnTo(SLUICE_TABLE, NULL);
    assert(g.page == TALK);
    press(B);
    if (fight)
        lesson(GREEN_HAND, true);
    turnTo(NURSERY_OUT, NULL);
    ringFor(MAP_BELLBOUGH);
    // On the connected trip the new invitation is also the first
    // reason to learn Frost. The action route already knows it.
    if (!knowsFrost(&g.p)) {
        if (!(g.p.knock & MET_JOSS)) {
            turnTo(JOSS, NULL);
            assert(g.page == TALK);
            press(B);
        }
        turnTo(FROST_TUB, NULL);
        assert(g.page == TALK && knowsFrost(&g.p));
        mark("lateFrost");
        press(B);
        resumeTrip();
    } else if (fight) {
        // Revisit a familiar lesson from the far side of the village.
        // Unlike the first cast in Briar, look at the moving paper.
        attend(FROST_TUB, NULL);
        look(RAIN_TUB_X, RAIN_TUB_Z, .23f);
        press(A);
        assert(g.page == TALK && g.dialog == FROST_TUB && knowsFrost(&g.p));
        mark("jossAgain");
        press(B);
        float mana = g.mana;
        cmd((Cmd){.held = L, .hit = L});
        cmd((Cmd){.held = L | A, .hit = A});
        pauseSteps(22);
        assert(g.mana < mana && g.magic.ice > 0 && g.page == PLAY);
        mark("theSkater");
        pauseSteps(57);
        assert(!g.magic.ice);
    }
    lesson(ICE_HAND, !fight);
    if (!fight)
        receiptFromPipe();
    ringFor(MAP_HUSHWATER);
    lesson(BRIGHT_HAND, fight);
    stairVisit();
    if (fight) {
        receiptFromPipe();
        windfall();
    }
    ringFor(MAP_OSIER);
    turnTo(SEED_DOOR, NULL);
    if (!fight)
        lesson(GREEN_HAND, false);
    showHands();
    setGlass(BRIGHT_HAND, "threePieces");
    setGlass(-1, "aClearSetting");
    setGlass(fight ? GREEN_HAND : ICE_HAND, NULL);
    for (int round = 0; round < 3; round++) {
        if (fight)
            duel(round, false);
        else
            mend(round);
        assert(runsOpen(g.p.school) == round + 1);
        resumeTrip();
        if (!round) {
            turnTo(NURSERY_OUT, NULL);
            turnTo(SEED_DOOR, NULL);
        }
    }
    assert((g.p.school & SHELL_WINS) == (fight ? SHELL_WINS : 0));
    assert(!(g.p.school & WILLOW_ROOTS));
    useHandAt(WILLOW_BANK, WONDER, "cuttingsTake");
    assert(g.p.school & WILLOW_ROOTS);
    resumeTrip();
    turnTo(CRESS, NULL);
    modeIs(MILL_ANSWER);
    press(A);
    mark("twoThousandHoles");
    press(B);
    assert(!completed(&g.p, Q_SCHOOL));
    turnTo(CRESS, NULL);
    press(A);
    press(A);
    modeIs(MILL_WELCOME);
    mark("theBankAtDusk");
    press(A);
    resumeTrip();
    assert(completed(&g.p, Q_SCHOOL) && g.p.xp == xp + 180 && g.p.gold == gold + 30);
    turnTo(CRESS, NULL);
    press(B);
    if (fight)
        duel(2, true);
    else {
        turnTo(SLUICE_TABLE, NULL);
        press(LEFT);
        press(A);
        modeIs(MILL_PUZZLE);
        for (int i = 0; g.mill.mode == MILL_PUZZLE && i < 21; i++) {
            press(Y);
            press(g.mill.hint);
        }
        modeIs(MILL_PRACTICE);
        assert(!g.shell.repeat);
        pauseSteps(62);
        mark("whereItGoes");
        pauseSteps(66);
        mark("safePassage");
        press(A);
    }
    turnTo(NURSERY_OUT, NULL);
    turnTo(TEASEL, NULL);
    assert(g.page == TALK && (g.p.school & TEASEL_AFTER));
    press(B);
    if (!fight)
        windfall();
    ringFor(MAP_HUSHWATER);
    turnTo(TUCK, NULL);
    assert(g.page == TALK && (g.p.school & TUCK_AFTER));
    press(B);
    ringFor(MAP_BELLBOUGH);
    turnTo(JOSS, NULL);
    assert(g.page == TALK && (g.p.school & JOSS_AFTER));
    press(B);
    ringFor(MAP_VALE);
    resumeTrip();
    assert(g.p.area == FIELD && g.p.tracked == Q_SCHOOL && g.p.gold == gold + 30 &&
           g.p.xp == xp + 180);
    puts("PASS three schools, the three jams, lessons and settings after reload, a new bank and an "
         "apple tree");
}

static unsigned visited;
static int withHints(Millrace m) {
    ++visited;
    if (m.done)
        return 1;
    Millrace x = m;
    for (int i = 0; i < 40 && !x.done; i++) {
        millTry(&x, Y);
        assert(x.hint);
        millTry(&x, x.hint);
    }
    assert(x.done);
    if (m.hand == BRIGHT_HAND)
        return 1;
    int n = 0;
    const int taps[] = {A, X, LEFT, RIGHT};
    for (int i = 0; i < 4; i++) {
        x = m;
        millTry(&x, taps[i]);
        if (x.step > m.step)
            n += withHints(x);
    }
    return n;
}
// Try every next step, including dead ends and channels reached by
// neither of our recorded routes. A clear landing need not be a solution.
static void readRow(const Millrace *start) {
    int n = runLength(start);
    bool ice = start->hand == ICE_HAND;
    const int taps[] = {A, X, LEFT, RIGHT};
    for (int j = 0; j <= n; j++)
        for (int i = 0; i < 5; i++)
            for (int k = 0; k < COUNT(taps); k++) {
                int button = taps[k];
                if (button != A && ice != (button == X))
                    continue;
                Millrace x = *start;
                x.step = j;
                x.at = x.record[j] = i;
                int d = j == n || button == A ? 0
                        : button == X ? flowAt(&x, j)
                        : button == LEFT ? -1 : 1;
                int land = i + d;
                assert(rillAim(&x, j, i, button) == land);
                int block = j == n ? RILL_END
                            : (unsigned)land >= 5 ? RILL_BANK
                            : stakesAt(&x, j) & (1 << land) ? RILL_POST
                            : poolAt(&x, j) >= 0 && poolAt(&x, j) != land ? RILL_DRY
                                                                           : RILL_OPEN;
                assert(rillBlock(&x, j, land) == block);
                if (ice && button == X && j != n)
                    assert(strstr(millGuide(&x), d < 0 ? "left" : "right"));
                millTry(&x, button);
                assert(!x.hint && millGuide(&x)[0]);
                if (block) {
                    assert(x.step == j && x.at == i && x.message == block && !x.done);
                    continue;
                }
                assert(x.step == j + 1 && x.at == land);
                assert(x.done == (j + 1 == n && land == rillFlag(&x)));
                assert(x.message == (j + 1 == n && !x.done ? RILL_END : RILL_OPEN));
                if (!x.done) {
                    millTry(&x, UP);
                    assert(!x.message && x.step == j && x.at == i);
                }
            }
}
static void waterCourses(void) {
    visited = 0;
    for (int race = 0; race < 2; race++)
        for (int h = 0; h < HANDS; h++) {
            Millrace m = {.hand = h, .race = race};
            millStart(&m);
            if (h != BRIGHT_HAND) {
                assert(withHints(m) > 0);
                readRow(&m);
                continue;
            }
            int solved = 0;
            for (int i = 0; i < (1 << mirrorCount(&m)); i++)
                for (int j = 0; j < mirrorCount(&m); j++) {
                    m.mirrors = i;
                    m.row = j;
                    Beam b;
                    millBeam(&m, &b);
                    if (b.lit)
                        solved++;
                    else
                        withHints(m);
                }
            assert(solved >= mirrorCount(&m));
        }
    puts("PASS both banks, posts, drops, every next row, missed flags and undo");
    printf("PASS hints recover from %u positions across six water tables\n", visited);
}
static void schoolBank(Game *t) {
    Save bank = safeProfile(t), copy;
    assert(valid(&bank) && writeSave(2, &bank) && load(2, &copy) == SLOT_READY);
    assert(copy.area == bank.area && copy.school == bank.school && copy.gold == bank.gold &&
           copy.xp == bank.xp);
    assert(stock(&copy, SKY_GLASS) == stock(&bank, SKY_GLASS) && copy.weapon == bank.weapon);
    static Game fresh;
    init(&fresh);
    resume(&fresh, copy);
    assert(fresh.page == PLAY && !fresh.magic.roots && !fresh.magic.vent && !fresh.magic.beacon &&
           !fresh.shell.life);
}
static void guardBench(Game *t) {
    t->p.area = NURSERY;
    t->p.z = -13.25f;
    t->p.school = ENTERED_GLASS | MET_CRESS | SCHOOL_LESSONS;
    assert(valid(&t->p));
    for (int i = 0; i < 2; i++) {
        schoolVisit(t, BINDING_BENCH);
        millInput(t, (Cmd){.hit = DOWN});
        millInput(t, (Cmd){.hit = A});
        assert(t->mill.mode == MILL_BIND && cuffHand(t->p.school) < 0);
        millInput(t, (Cmd){.hit = A});
        assert(t->mill.message == 1 && t->mill.mode == MILL_BIND && !(t->p.school & HAS_CUFF));
        millInput(t, (Cmd){.hit = B});
        millInput(t, (Cmd){.hit = B});
    }
    assert(changeStock(&t->p, SKY_GLASS, 1));
    int xp = t->p.xp, gold = t->p.gold;
    for (int i = 0; i < 16; i++) {
        schoolVisit(t, BINDING_BENCH);
        millInput(t, (Cmd){.hit = DOWN});
        millInput(t, (Cmd){.hit = A});
        assert(t->mill.mode == MILL_BIND);
        millInput(t, (Cmd){.hit = A});
        assert(t->mill.mode == MILL_APPLIED && cuffHand(t->p.school) == (i + 1) % 4 - 1);
        assert((t->p.school & HAS_CUFF) && !stock(&t->p, SKY_GLASS));
        assert(t->p.gold == gold && t->p.xp == xp);
        millInput(t, (Cmd){.hit = B});
        millInput(t, (Cmd){.hit = B});
        schoolBank(t);
    }
}
static void valveGlass(Save p) {
    static Game t;
    init(&t);
    resume(&t, p);
    enter(&t, EMBERFALL, sites[STEAM_VALVE].x, sites[STEAM_VALVE].z);
    assert(changeStock(&t.p, SKY_GLASS, 99));
    assert(canCool(&t) && canReflect(&t));
    fieldMagic(&t, ICE_HAND);
    assert(t.magic.vent == VENT_TIME);
    for (int j = 0; j < VENT_TIME; j++)
        tickMagic(&t);
    assert(!t.magic.vent);
    // An old light in another part of the forge cannot hold this pipe.
    t.magic.beacon = 540;
    t.magic.bx = t.p.x + 4.01f;
    t.magic.bz = t.p.z;
    fieldMagic(&t, ICE_HAND);
    assert(t.magic.vent == VENT_TIME);
    fieldMagic(&t, BRIGHT_HAND);
    assert(t.magic.vent == VENT_LIT && !canReflect(&t));
    t.save = 0;
    assert(schoolVisit(&t, STEAM_VALVE));
    assert(!t.save && t.magic.vent == VENT_LIT && !(t.p.school & VALVE_GLASS));
    schoolBank(&t);
    // Make room while the pipe is still open. No refund on the second visit.
    assert(changeStock(&t.p, SKY_GLASS, -1));
    assert(schoolVisit(&t, STEAM_VALVE));
    assert(t.save && !t.magic.vent && !canCool(&t) && !canReflect(&t));
    assert((t.p.school & VALVE_GLASS) && stock(&t.p, SKY_GLASS) == 99);
    schoolBank(&t);
    assert(changeStock(&t.p, SKY_GLASS, -1));
    assert(schoolVisit(&t, STEAM_VALVE));
    assert(stock(&t.p, SKY_GLASS) == 98);
    puts("PASS a timed valve, a light in the wrong place, a full pack and one piece of glass");
}
static void recoverWhorl(Game *t) {
    unsigned before = t->p.school;
    t->opt.mode = 1;
    t->mill = (Millrace){0};
    whorlBegin(t);
    for (int i = 0; i < 1600 && t->mill.mode == MILL_DUEL; i++)
        millInput(t, (Cmd){0});
    assert(t->mill.mode == MILL_REST && t->p.school == before);
    millInput(t, (Cmd){.hit = A});
    assert(t->mill.mode == MILL_DUEL && t->shell.life == 3);
    millInput(t, (Cmd){.hit = START});
    Whorl held = t->shell;
    for (int i = 0; i < 90; i++)
        millInput(t, (Cmd){.hit = R | Y});
    assert(t->mill.mode == MILL_HOLD && !memcmp(&held, &t->shell, sizeof held));
    schoolBank(t);
    millInput(t, (Cmd){.hit = X});
    assert(t->page == PLAY && t->p.school == before);
    // A quiet repair, one turn on the floor and a quiet last repair.
    for (int n = 0; n < 3; n++) {
        int xp = t->p.xp;
        if (n == 1) {
            schoolVisit(t, WHORL);
            millInput(t, (Cmd){.hit = A});
            assert(t->shell.round == 1);
            Whorl *w = &t->shell;
            w->state = WHORL_TURN;
            w->sx = 0;
            w->sz = 0;
            w->z = -2.31f;
            w->x = .94f * w->kind;
            w->duration = 52;
            whorlStep(t, (Cmd){.hit = Y});
            assert(!w->success && w->message == WHIRL_WRONG);
            while (w->delay)
                whorlStep(t, (Cmd){0});
            whorlStep(t, (Cmd){.hit = A});
            assert(w->state == WHORL_OPEN);
            while (w->spell)
                whorlStep(t, (Cmd){0});
            whorlStep(t, (Cmd){.hit = X});
            assert(w->hits == 1);
            w->hand = GREEN_HAND;
            w->state = WHORL_TELL;
            w->duration = 81;
            w->age = 46;
            w->delay = w->swing = 0;
            whorlStep(t, (Cmd){.hit = R});
            assert(w->state == WHORL_OPEN);
            while (w->spell)
                whorlStep(t, (Cmd){0});
            whorlStep(t, (Cmd){.hit = X});
            while (w->state == WHORL_REST && t->mill.mode == MILL_DUEL)
                whorlStep(t, (Cmd){0});
        } else {
            schoolVisit(t, SLUICE_TABLE);
            millInput(t, (Cmd){.hit = A});
            for (int i = 0; i < 32 && t->mill.mode == MILL_PUZZLE; i++)
                millInput(t, (Cmd){.hit = millHint(&t->mill)});
        }
        assert(t->mill.mode == MILL_MENDED && t->p.xp == xp + 20 && runsOpen(t->p.school) == n + 1);
        schoolBank(t);
        millInput(t, (Cmd){.hit = B});
    }
    assert((t->p.school & SHELL_WINS) == (SHELL_WIN << 1));
}
// Ordinary enemies, ordinary slots. Long roots may not spend mana on
// a wall, an empty field or a pip that's still asleep.
static void defenseSchool(Save lesson) {
    static Game t;
    lesson.area = FIELD;
    lesson.x = 4;
    lesson.z = 43;
    lesson.weapon = SWORD;
    lesson.flags |= ARMED;
    lesson.school = ENTERED_GLASS | MET_CRESS | SCHOOL_LESSONS;
    assert(valid(&lesson));
    int base = 0;
    for (int hand = -1; hand < HANDS; hand++) {
        init(&t);
        resume(&t, lesson);
        t.opt.mode = 1;
        t.p.school |= HAS_CUFF | (hand + 1) * CUFF_RUNE;
        t.mana = t.energy = 100;
        Enemy *e = t.enemy + ROAD_HOUND;
        assert(canChill(&t, ROAD_HOUND));
        assert(t.invul);
        t.shield = 1;
        hurt(&t, ROAD_HOUND, false);
        assert(!t.magic.cooldown && t.p.hp == 100 && t.energy == 100);
        assert(!t.fight.hitTicks);
        t.invul = 0; // The first 90 steps after loading are safe.
        t.shield = t.dodge = 1;
        hurt(&t, ROAD_HOUND, false);
        assert(!t.magic.cooldown && t.p.hp == 100);
        assert(!t.fight.hitTicks);
        t.dodge = 0;
        t.shield = 1;
        t.energy = 0;
        t.fight.parry = 0;
        hurt(&t, ROAD_HOUND, false);
        assert(!t.magic.cooldown && !t.shield);
        assert(t.p.hp < 100 && t.fight.hitTicks == 48 && t.fight.beforeHit == 100);
        t.invul = t.fight.broken = 0;
        t.energy = 100;
        t.shield = 1;
        t.fight.parry = 4;
        hurt(&t, ROAD_HOUND, false);
        assert((t.magic.cooldown == CUFF_DELAY) == (hand >= 0));
        assert((e->chill > 0) == (hand == ICE_HAND));
        assert((t.magic.beacon > 0) == (hand == BRIGHT_HAND));
        assert((t.magic.shelter > 0) == (hand == GREEN_HAND));
        assert(t.mana == 100);
        if (hand >= 0) {
            tickMagic(&t);
            t.invul = 0;
            hurt(&t, ROAD_HOUND, false);
            assert(t.magic.cooldown == CUFF_DELAY - 1);
        }
        t.p.hp = 100;
        t.invul = t.shield = 0;
        hurt(&t, ROAD_HOUND, false);
        int loss = 100 - t.p.hp;
        if (hand < 0)
            base = loss;
        assert(base > 0 && loss == (hand == GREEN_HAND ? (base + 1) / 2 : base));
        assert(!t.magic.shelter);
        if (hand >= 0) {
            int cooldown = t.magic.cooldown;
            enter(&t, FIELD, 4, 43);
            assert(!t.magic.beacon && !t.magic.shelter && t.magic.cooldown == cooldown);
            for (int i = 0; i < cooldown; i++)
                tickMagic(&t);
            assert(!t.magic.cooldown);
        }
    }
    init(&t);
    resume(&t, lesson);
    t.p.school |= ROOT_REACH;
    t.mana = 100;
    Enemy *e = t.enemy + ROAD_HOUND;
    // A fan launched in empty air is free, including through the controller.
    e->hp = 0;
    t.p.yaw = t.face = 0;
    for (int j = 0; j < 51; ++j)
        step(&t, (Cmd){.held = L | (j == 8 ? A : 0), .hit = j == 0 ? L : j == 8 ? A : 0});
    assert(t.mana == 100 && t.magic.ice > 0 && !t.attack);
    castGrowing(&t);
    assert(!t.magic.roots && t.mana == 100);
    e->hp = 60;
    e->z = 50;
    castGrowing(&t);
    assert(!t.magic.roots && !e->stun && t.mana == 100);
    // The same gap across the post is out of sight, even at short range.
    bool behind = false;
    for (int x = -12; !behind && x < 12; x++)
        for (int z = -12; z < 12; z++) {
            if (solid(FIELD, x, z, .32f) || solid(FIELD, x + 5, z, .32f) ||
                clear(FIELD, x, z, x + 5, z))
                continue;
            t.p.x = x;
            t.p.z = z;
            e->x = x + 5;
            e->z = z;
            behind = true;
            t.face = PI / 2;
            frostSpell(&t);
            assert(!e->chill && t.mana == 100);
            castGrowing(&t);
            assert(!t.magic.roots && !e->stun && t.mana == 100);
            break;
        }
    assert(behind);
    t.p.x = e->x = 4;
    t.p.z = 43;
    e->z = 47;
    assert(clear(FIELD, t.p.x, t.p.z, e->x, e->z));
    t.face = PI;
    frostSpell(&t);
    assert(!e->chill && t.mana == 100);
    t.face = 0;
    frostSpell(&t);
    assert(e->chill && t.mana == 100 - frostCost(&t.p));
    e->chill = 0;
    t.mana = ROOT_COST - 1;
    castGrowing(&t);
    assert(!t.magic.roots && !e->stun && t.mana == ROOT_COST - 1);
    t.mana = 100;
    e->wind = 8;
    castGrowing(&t);
    assert(t.magic.roots == ROOT_TIME && t.mana == 100 - ROOT_COST && !t.magic.shelter);
    assert(!e->wind && e->state == RECOVER && e->stun == 87);
    castGrowing(&t);
    assert(t.mana == 100 - ROOT_COST);
    t.page = PAUSE;
    for (int i = 0; i < 250; i++)
        step(&t, (Cmd){0});
    assert(t.magic.roots == ROOT_TIME);
    for (int i = 0; i < ROOT_TIME; i++)
        tickMagic(&t);
    assert(!t.magic.roots);
    e->stun = 0;
    t.p.school &= ~ROOT_REACH;
    castGrowing(&t);
    assert(t.magic.shelter == WARD_TIME && !e->stun);
    for (int i = 0; i < WARD_TIME; i++)
        tickMagic(&t);
    assert(!t.magic.shelter);
    // A light in another corner cannot awaken the seed.
    enter(&t, WINDMERE, sites[APPLE_PIP].x, sites[APPLE_PIP].z);
    t.p.school |= FOUND_PIP;
    t.mana = 100;
    t.magic.beacon = 10;
    t.magic.bx = t.p.x + 4.01f;
    t.magic.bz = t.p.z;
    castGrowing(&t);
    assert(t.mana == 100 && !(t.p.school & APPLE_TREE) && !t.magic.roots);
    fieldMagic(&t, BRIGHT_HAND);
    castGrowing(&t);
    assert(t.p.school & APPLE_TREE);
    assert(t.magic.sap == 54 && t.mana == 100 - ROOT_COST);
    for (int i = 0; i < ROOT_TIME; i++)
        tickMagic(&t);
    castGrowing(&t);
    assert(!t.magic.sap);
    puts("PASS three bindings, guard breaks, recovery, reach and cover, paused spells and a single "
         "sapling");
}

static void shoulderView(void) {
    Game t = {.p = {.area = BELLBOUGH, .x = PAPER_BOAT_X, .z = PAPER_BOAT_Z - 1.6f,
                    .school = MET_CRESS},
              .opt = {.assist = 1}};
    updateCamera(&t, true);
    assert(t.view.orbit > .45f && t.view.lift > .7f && !t.p.yaw && !t.pitch);
    t.opt.steady = 1;
    updateCamera(&t, true);
    assert(!t.view.lift && !t.view.orbit);
    t.opt.steady = t.opt.assist = 0;
    updateCamera(&t, true);
    assert(!t.view.lift && !t.view.orbit);
    t.opt.assist = 1;
    t.p.area = EMBERFALL;
    t.p.school |= TUB_LESSON;
    t.p.x = OLD_VALVE_X;
    t.p.z = OLD_VALVE_Z - 2;
    updateCamera(&t, false);
    assert(t.view.orbit > 0 && t.view.orbit < .03f);
    updateCamera(&t, true);
    assert(t.view.orbit > .45f && t.view.lift > .7f);
    t.p.yaw = PI;
    updateCamera(&t, true);
    assert(!t.view.lift && !t.view.orbit);
    t.p.yaw = 0;
    t.opt.firstPerson = 1;
    updateCamera(&t, true);
    assert(!t.view.orbit && t.view.x == t.p.x && t.view.z == t.p.z);
}
// Rehearse a missed turn as well as a clean one. Use the actual update
// and the instruction on the floor. Never spend a real spell or a bell
// that belonged to another round.
static void secondRush(void) {
    static Game t;
    for (int mode = 0; mode < 3; ++mode) {
        for (int bank = -1; bank <= 1; ++bank) {
            for (int way = 0; way < 4; ++way) {
                t = (Game){.page = MILL_PAGE, .opt.mode = mode, .mana = 26, .energy = 70,
                           .p = {.hp = 58, .school = SCHOOL_LESSONS | OPEN_RUN, .weapon = SWORD}};
                whorlBegin(&t);
                Whorl *w = &t.shell;
                assert(w->round == 1 && !w->repeat && w->hand == ICE_HAND);
                // The teacher just finished his first dash at the center or either rail.
                w->state = WHORL_CHARGE;
                w->age = 23;
                w->duration = 24;
                w->sx = w->tx = w->ax = bank * 5.6f;
                w->sz = w->tz = w->az = 0;
                w->kind = bank ? -bank : millCurrent(0);
                w->x = w->sx;
                w->z = -2.13f;
                whorlStep(&t, (Cmd){0});
                assert(w->state == WHORL_TURN && !w->returning && whorlObstacle(&t) == WHIRL_EDGE);
                assert(strstr(whorlCue(&t), w->kind < 0 ? "left" : "right"));
                whorlStep(&t, (Cmd){.hit = A});
                assert(w->message == WHIRL_EDGE && w->state == WHORL_TURN);
                w->x += w->kind * 1.12f;
                while (w->delay)
                    whorlStep(&t, (Cmd){0});
                assert(!whorlObstacle(&t) && strstr(whorlCue(&t), "A   Ice"));
                if (way) {
                    while (w->state == WHORL_TURN)
                        whorlStep(&t, (Cmd){0});
                    assert(w->returning && w->state == WHORL_TELL);
                    assert(w->kind == (bank ? -bank : millCurrent(1)));
                    w->x = w->sx + w->kind * 1.12f;
                    assert(whorlObstacle(&t) == WHIRL_EARLY);
                    int ticks = w->duration / 3;
                    for (int i = 0; i < ticks; ++i)
                        whorlStep(&t, (Cmd){0});
                    assert(!whorlObstacle(&t) && strstr(whorlCue(&t), "Stop"));
                    millInput(&t, (Cmd){.hit = START});
                    Whorl still = *w;
                    for (int j = 0; j < 60; ++j)
                        millInput(&t, (Cmd){.held = A});
                    assert(!memcmp(w, &still, sizeof still) && t.mill.mode == MILL_HOLD);
                    millInput(&t, (Cmd){.hit = A});
                }
                if (way >= 2) {
                    if (way == 3)
                        t.p.school |= HAS_CUFF | CUFF_RUNE;
                    while (w->state == WHORL_TELL)
                        whorlStep(&t, (Cmd){0});
                    assert(w->state == WHORL_CHARGE);
                    w->x = w->sx;
                    w->z = w->sz;
                    while (w->state == WHORL_CHARGE)
                        whorlStep(&t, (Cmd){.held = L});
                    if (way == 2) {
                        assert(w->state == WHORL_TURN && w->spent && w->parried);
                        while (w->state == WHORL_TURN)
                            whorlStep(&t, (Cmd){0});
                        assert(w->state == WHORL_REST && !w->success && !w->hits);
                        continue; // There is no third rush.
                    }
                    assert(w->rune && w->message == WHIRL_RUNE);
                } else {
                    whorlStep(&t, (Cmd){.hit = A});
                }
                assert(w->state == WHORL_OPEN && whorlObstacle(&t) == WHIRL_WAIT);
                assert(!strstr(whorlCue(&t), "X "));
                whorlStep(&t, (Cmd){.hit = X});
                assert(!w->hits && w->message == WHIRL_WAIT);
                while (w->spell)
                    whorlStep(&t, (Cmd){0});
                w->x = w->sx;
                w->z = w->sz < 0 ? 4 : -4;
                assert(whorlObstacle(&t) == WHIRL_FAR && !strstr(whorlCue(&t), "X "));
                w->z = w->sz + (w->sz < 0 ? 2.1f : -2.1f);
                assert(!whorlObstacle(&t) && strstr(whorlCue(&t), "X "));
                whorlStep(&t, (Cmd){.hit = X});
                assert(w->hits == 1 && w->state == WHORL_REST);
                if (way)
                    w->z = w->sz < 0 ? 4 : -4;
                while (w->state == WHORL_REST || w->state == WHORL_CIRCLE)
                    whorlStep(&t, (Cmd){0});
                assert(!w->returning && w->room == !!way && w->state == WHORL_TELL);
                assert(w->duration == 77 + (mode ? 0 : 32) + (way ? 24 : 0));
                assert(w->life == (mode ? 3 : 5) && !t.save && t.p.hp == 58);
                assert(t.energy == 70 && t.mana == 26 && t.p.xp == 0);
            }
        }
    }
    puts("PASS two rushes, three banks and three modes, room to turn and a bound guard");
}

void millraceChecks(void) {
    secondRush();
    shoulderView();
    waterCourses();
    // The four new work surfaces occupy old standing positions.
    // A traveler may reach each without walking through the model.
    assert(solid(BELLBOUGH, PAPER_BOAT_X, PAPER_BOAT_Z, .3f));
    assert(solid(UNDERDEEP, PAN_RACK_X, PAN_RACK_Z, .3f));
    assert(solid(EMBERFALL, OLD_VALVE_X, OLD_VALVE_Z, .3f));
    assert(solid(OSIER_TOWN, GLASS_ARCH_X, GLASS_ARCH_Z, .3f));
    Game t = {.p = {.hp = 100, .area = OSIER_TOWN, .lake = SAW_OSIER, .z = -20.4f}};
    assert(!schoolOpen(&t.p) && !schoolSite(&t.p, SEED_DOOR));
    t.p.ember = EMBER_BITS & ~SEAM_TODAY;
    t.p.deep = ENTERED_DEEP | MET_NOD | MET_TUCK | HUNG_PANS | KNOWS_GLOW;
    t.p.knock = ENTERED_BOUGH | MET_JOSS;
    t.p.frost = FROST_KNOWN;
    assert(valid(&t.p) && schoolOpen(&t.p) && schoolSite(&t.p, SEED_DOOR));
    unsigned bad[] = {MET_CRESS,
                      BED_LESSON,
                      ENTERED_GLASS | CUFF_RUNE,
                      ENTERED_GLASS | MET_CRESS | ROOT_REACH,
                      ENTERED_GLASS | MET_CRESS | OPEN_RUNS,
                      ENTERED_GLASS | MET_CRESS | SCHOOL_LESSONS | (OPEN_RUN << 1),
                      ENTERED_GLASS | MET_CRESS | SCHOOL_LESSONS | SHELL_WIN,
                      ENTERED_GLASS | MET_CRESS | CUFF_RUNE | HAS_CUFF | BED_LESSON,
                      ENTERED_GLASS | MET_CRESS | BED_LESSON | APPLE_TREE,
                      ENTERED_GLASS | MET_CRESS | TUCK_AFTER,
                      SCHOOL_MASK + 1u,
                      ~0u};
    for (int i = 0; i < COUNT(bad); i++) {
        t.p.school = bad[i];
        assert(!validSchool(&t.p) && !valid(&t.p) && !writeSave(2, &t.p));
    }
    t.p.school = 0;
    schoolBank(&t);
    guardBench(&t);
    valveGlass(t.p);
    defenseSchool(t.p);
    recoverWhorl(&t);
    t.p.school = SCHOOL_MASK;
    schoolBank(&t);
    puts(
        "PASS three schools, invalid states, one setting, mixed repairs, retreat, rest and reload");
}
