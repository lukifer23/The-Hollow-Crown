#include "pilot.h"
#include "conversations.h"
#include <string.h>

// Two actual journeys, from empty pockets and after the long crossing.
// The walking tests use the live press/release path, including every
// tick of a move, before checking the next foothold.
static void scene(int mode) {
    if (g.page != FARSTEP_PAGE || g.foot.mode != mode || !valid(&g.p))
        fprintf(stderr, "Farstep wanted %d, got %d/%d in %d near %d, map %x, %s\n", mode, g.page,
                g.foot.mode, g.p.area, nearest(&g), g.p.farstep, g.msg);
    assert(g.page == FARSTEP_PAGE && g.foot.mode == mode && valid(&g.p));
}
static void knock(int site) {
    assert(g.page == PLAY && g.p.area == sites[site].area);
    strollTo(site);
    if (nearest(&g) != site)
        fprintf(stderr, "Trying for %s, nearest %d at %f %f\n", sites[site].name, nearest(&g),
                g.p.x, g.p.z);
    assert(nearest(&g) == site);
    press(A);
}
static void keepTrail(void) {
    Save before = g.p;
    resumeTrip();
    assert(g.p.farstep == before.farstep && g.p.quay == before.quay &&
           g.p.sundrift == before.sundrift && g.p.tallrain == before.tallrain &&
           g.p.school == before.school && g.p.weapon == before.weapon && g.p.hp == before.hp &&
           g.p.xp == before.xp && g.p.gold == before.gold && validFarstep(&g.p));
}
static void sailAcross(void) {
    knock(STEP_HORN);
    scene(STEP_OUT);
    press(A);
    assert(g.p.area == FARSTEP && g.p.farstep & FOUND_FARSTEP && g.page == PLAY);
}
static void leaveFarstep(void) {
    knock(STEP_LAND);
    scene(STEP_BACK);
    press(A);
    assert(g.page == PLAY && g.p.area == SHIP_DECK);
}
static void findLittle(bool quiet) {
    assert(!g.p.farstep && farstepOpen(&g.p));
    press(SELECT);
    assert(g.page == BOOK && journalRow(&g.p, Q_FARSTEP) < 0);
    press(SPRINT);
    for (int i = 0; i < g.index.count && g.index.ids[g.index.cursor] != Q_FARSTEP; i++)
        press(UP);
    assert(g.page == CONTENTS && g.index.ids[g.index.cursor] == Q_FARSTEP);
    mark("aNoteInside");
    press(X);
    keepTrail();
    assert(hasLead(&g.p, Q_FARSTEP) && goal(&g)->site == SALT_TENDER);
    knock(SALT_TENDER);
    press(A);
    assert(goal(&g)->site == STEP_HORN);
    knock(STEP_HORN);
    scene(STEP_OUT);
    mark("afterRail");
    press(B);
    assert(g.page == PLAY && !g.p.farstep);
    sailAcross();
    mark("fortyPines");
    assert(goal(&g)->site == HESTER);
    if (!quiet) {
        knock(FOREST_FORK);
        assert(g.page == TALK && !(g.p.farstep & FORK_READY));
        sayGoodbye();
        knock(LAST_TREE);
        assert(g.p.farstep & HEARD_SMALL);
        mark("youSneezed");
        sayGoodbye();
    }
    knock(HESTER);
    assert(g.page == TALK && (g.p.farstep & HESTER_MET));
    mark("redSignal");
    sayGoodbye();
    if (quiet) {
        assert(goal(&g)->site == LAST_TREE);
        knock(LAST_TREE);
        assert(g.p.farstep & HEARD_SMALL);
        sayGoodbye();
    }
    assert(goal(&g)->site == HEEL_ROCK && journalRow(&g.p, Q_FARSTEP) >= 0);
    int xp = g.p.xp;
    for (int i = 0; i < 3; i++) {
        int j = quiet ? i : 2 - i;
        knock(HEEL_ROCK + j);
        scene(STEP_TRACK);
        assert(g.p.farstep & (HEEL_SKETCH << j));
        mark((const char *[]){"theThreeToes", "forkedStave", "singingNest"}[j]);
        press(A);
        if (i == 0) {
            knock(HEEL_ROCK + j);
            press(B);
            keepTrail();
        }
        if (j == 1) {
            knock(MERCY_STONE);
            assert(g.page == TALK);
            sayGoodbye();
            if (!quiet) {
                knock(PINE_CONE);
                scene(STEP_NUT);
                mark("oneStepAhead");
                press(A);
            }
        }
    }
    assert(g.p.xp == xp + 30 && goal(&g)->site == FOREST_FORK);
    keepTrail();
    knock(FOREST_FORK);
    scene(STEP_GATE);
    mark("twoOrders");
    press(Y);
    scene(STEP_ATLAS);
    mark("heelAndFork");
    press(B);
    press(X);
    scene(STEP_RULES);
    mark("fourStraps");
    press(Y);
    assert(g.foot.notes == 1);
    mark("aRootPack");
    press(Y);
    assert(g.foot.notes == 2);
    mark("aRootRune");
    press(Y);
    assert(!g.foot.notes);
    press(B);
    scene(STEP_GATE);
}
static void rootSignal(int key) {
    press(key);
    for (int n = 0; g.foot.move && n < 24; n++)
        cmd((Cmd){0});
    assert(!g.foot.move);
}
static void lostStep(void) {
    press(A);
    scene(STEP_SONG);
    press(A);
    assert(g.foot.tip == CANNOT_STEP && !g.foot.place);
    press(L);
    assert(g.foot.tip >= 10);
    mark("aLowWhistle");
    press(X);
    int left = g.foot.move;
    assert(left);
    press(START);
    scene(STEP_HELP);
    for (int n = 0; n < 33; n++)
        cmd((Cmd){0});
    assert(g.foot.move == left);
    press(A);
    scene(STEP_SONG);
    while (g.foot.move)
        cmd((Cmd){0});
    press(B);
    assert(!g.foot.calls && !g.foot.place);
    press(SELECT);
    press(B);
    scene(STEP_GATE);
}
static void callWalk(bool firstPass) {
    static const char *const tune[] = {"XXAAYYA", "XXAXXXXXYAXA", "XXXAYYAA"};
    press(A);
    for (int i = 0; i < 3; i++) {
        scene(STEP_SONG);
        assert(g.foot.leg == i && !g.foot.calls && !g.foot.move);
        if (!i)
            mark("oneAndTwo");
        for (const char *p = tune[i]; *p; ++p) {
            int key = *p == 'A' ? A : *p == 'X' ? X : Y;
            if (p == tune[i] + 2 && i == 0) {
                mark("aFootMeets");
                press(key);
                assert(g.foot.move);
                for (int n = 0; n < 10; n++)
                    cmd((Cmd){0});
                mark("littleStride");
                for (int n = 0; g.foot.move && n < 24; n++)
                    cmd((Cmd){0});
            } else
                rootSignal(key);
        }
        if (i < 2) {
            scene(STEP_SONG);
            assert(g.foot.leg == i + 1);
            if (firstPass) {
                assert(g.p.farstep & (FIRST_LEDGE << i));
                press(SELECT);
                press(B);
                press(B);
                assert(g.page == PLAY && goal(&g)->site == FOREST_FORK);
                if (i == 0) {
                    leaveFarstep();
                    keepTrail();
                    sailAcross();
                }
                keepTrail();
                knock(FOREST_FORK);
                press(A);
                mark(i ? "theLastCall" : "secondLedge");
            }
        }
    }
    scene(STEP_WON);
    assert(!!(g.p.farstep & CALLED_ACROSS) == firstPass);
    if (!firstPass)
        assert((g.p.farstep & (CALLED_AGAIN | QUIET_WALK)) == (CALLED_AGAIN | QUIET_WALK));
    mark("fortyCuts");
    press(A);
}
// Read the line, then brace just before it arrives. Independent of
// power-ups and pets. Cut the buckle while the guard is grounded.
static Cmd standFast(const Game *s) {
    const HedgeFight *d = &s->hedge;
    float guard = dist(d->x - d->shieldX, d->z - d->shieldZ);
    float bolt = dist(d->x - d->shotX, d->z - d->shotZ);
    if ((d->shot && bolt < .91f) || (d->guards && d->watch == WATCH_RUN && guard < 1.43f))
        return (Cmd){.held = L, .hit = d->guard ? 0 : L};
    if (barkOpen(d, 0) && !d->delay && !d->stun && !d->swung) {
        if (guard <= woodReach(&s->p)) {
            if (s->p.weapon == BOW)
                return (Cmd){.held = d->draw < pullTime(bowLimb(&s->p)) ? X : 0,
                             .hit = d->draw ? 0 : X};
            return (Cmd){.hit = X, .held = X};
        }
        return (Cmd){.x = (d->shieldX - d->x) / guard, .z = (d->shieldZ - d->z) / guard};
    }
    return (Cmd){0};
}
static void fightWalk(bool practice) {
    press(X);
    scene(STEP_RULES);
    press(A);
    scene(STEP_BOUT);
    int before = g.p.hp;
    press(START);
    scene(STEP_PAUSE);
    HedgeFight old = g.hedge;
    press(Y);
    assert(g.foot.notes == 1);
    for (int i = 0; i < 30; i++)
        cmd((Cmd){0});
    assert(!memcmp(&g.hedge, &old, sizeof old));
    press(A);
    int poses = 0;
    for (int n = 0; n < 3800 && g.foot.mode == STEP_BOUT; n++) {
        const HedgeFight *d = &g.hedge;
        Cmd c = standFast(&g);
        if (!(n & 1)) {
            if (!(poses & 1) && d->watch == WATCH_SETTLE && d->age >= 30) {
                markHeld("doNotStandHere", c);
                poses |= 1;
            } else if (!(poses & 2) && d->shot && d->shotZ < 2.3f) {
                markHeld("theHook", c);
                poses |= 2;
            } else if (!(poses & 4) && d->parry > 10) {
                markHeld("atTheBuckle", c);
                poses |= 4;
            } else if (!(poses & 8) && d->drawTime == 82 && d->cords) {
                markHeld("markingTime", c);
                poses |= 8;
            }
        }
        cmd(c);
    }
    printf("Crossing with weapon %d, straps %d + %d, wounds %d, poses %x\n", g.p.weapon,
           g.hedge.guards, g.hedge.cords, g.hedge.wounds, poses);
    scene(STEP_WON);
    assert(g.p.hp == before && g.hedge.hits == 4 && g.foot.practice == practice);
    assert(g.p.farstep & (practice ? CUT_AGAIN : STRAPS_CUT));
    mark("theOpenHand");
    press(A);
}
static void leaveMark(bool horn) {
    keepTrail();
    assert(goal(&g)->site == MERCY_STONE);
    knock(MERCY_STONE);
    scene(STEP_TRAIL);
    press(DOWN);
    press(A);
    scene(STEP_SIGN);
    press(B);
    press(B);
    assert(g.page == PLAY && !(g.p.farstep & STEP_CHART));
    keepTrail();
    knock(MERCY_STONE);
    if (horn)
        press(RIGHT);
    mark("forTheNextOne");
    press(A);
    scene(STEP_SIGN);
    press(A);
    scene(STEP_CODA);
    assert((g.p.farstep & STEP_CHART) == (horn ? HORN_TRAIL : HEEL_TRAIL) &&
           completed(&g.p, Q_FARSTEP));
    mark(horn ? "aSecondNote" : "smallPrints");
    press(A);
    keepTrail();
    knock(MERCY_STONE);
    scene(STEP_CODA);
    press(A);
}
void farstepWalk(bool quiet) {
    int xp = g.p.xp, coins = g.p.gold;
    unsigned town = g.p.quay;
    findLittle(quiet);
    lostStep();
    if (quiet)
        callWalk(true);
    else
        fightWalk(false);
    assert(g.p.xp == xp + 110 && g.page == PLAY);
    leaveMark(!quiet);
    assert(g.p.xp == xp + 155);
    knock(FOREST_FORK);
    if (quiet)
        fightWalk(true);
    else
        callWalk(false);
    assert(g.page == PLAY);
    knock(HESTER);
    assert(g.page == TALK && g.p.farstep & HESTER_HOME);
    mark("byTheTent");
    sayGoodbye();
    leaveFarstep();
    knock(RAIN_PASSAGE);
    press(A);
    assert(g.p.area == TALLRAIN && g.page == PLAY);
    // A traveler who left Tallrain straight after the ferry is still
    // owed Pinda's earlier remark. Keep the old tea stops in front.
    if (!(g.p.tallrain & PINDA_POST)) {
        knock(PINDA);
        assert(g.page == TALK && g.dialog == PINDA && (g.p.tallrain & PINDA_POST));
        assert(!(g.p.farstep & PINDA_LEAF));
        sayGoodbye();
    }
    knock(PINDA);
    assert(g.page == TALK && g.dialog == PINDA && (g.p.farstep & PINDA_LEAF));
    mark("tinyHouses");
    sayGoodbye();
    knock(RAIN_JETTY);
    press(A);
    knock(SHIP_STERN);
    press(A);
    keepTrail();
    assert(g.p.area == FIELD && g.p.gold == coins && g.p.xp == xp + 155 && g.p.quay == town);
    printf("PASS Farstep map %x choices %d XP %d, gold %d\n", g.p.farstep, quiet, g.p.xp, g.p.gold);
}

// Work backwards from every possible landing, without the guide's
// assumption that it is always safe to step as soon as two roots meet.
static void eachStride(int leg) {
    int cost[4][8][8] = {{{0}}};
    for (int r = 0; r < 3; r++)
        for (int a = 0; a < 8; a++)
            for (int b = 0; b < 8; b++)
                cost[r][a][b] = 999;
    bool change;
    do {
        change = false;
        for (int r = 2; r >= 0; r--)
            for (int a = 0; a < 8; a++)
                for (int b = 0; b < 8; b++) {
                    const int tile[] = {shelterTrack(leg), rootTrack(a), rootTrack(b),
                                        shelterTrack(leg + 1)};
                    int best = tile[r] == tile[r + 1] ? cost[r + 1][a][b] : 999;
                    for (int j = 0; j < 2; j++) {
                        int left = (a + (j ? (leg == 2 ? 7 : 0) : 1)) % 8;
                        int right = (b + (j ? (leg == 2 ? 2 : 1) : leg != 0)) % 8;
                        if (cost[r][left][right] + 1 < best)
                            best = cost[r][left][right] + 1;
                    }
                    if (best < cost[r][a][b]) {
                        change = true;
                        cost[r][a][b] = best;
                    }
                }
    } while (change);
    const int minimum[] = {4, 9, 5};
    assert(cost[0][firstTrack(leg, 0)][firstTrack(leg, 1)] == minimum[leg]);
    Game t = {0};
    for (int r = 0; r < 3; r++)
        for (int a = 0; a < 8; a++)
            for (int b = 0; b < 8; b++) {
                t.foot = (Footpath){.mode = STEP_SONG, .leg = leg, .place = r, .beat = {a, b}};
                Footpath *f = &t.foot;
                int left = cost[r][a][b];
                assert(left < 999 && stepsLeft(f) == left);
                int hint = callHint(f);
                assert(hint >= 0 && hint <= 2);
                guideRoots(&t, L | X | Y);
                assert(f->marked && f->tip == 10 + hint && !f->move);
                if (hint) {
                    guideRoots(&t, A | X);
                    assert(f->tip == CANNOT_STEP && f->place == r && !f->calls);
                }
                guideRoots(&t, hint == 0 ? A : hint == 1 ? X : Y);
                assert(f->move == 24 && f->calls == !!hint && f->place == r + !hint);
                assert(cost[f->place][f->beat[0]][f->beat[1]] == left - !!hint);
                guideRoots(&t, START | B);
                assert(f->mode == STEP_HELP && f->move == 24);
                farstepInput(&t, (Cmd){.hit = A});
                assert(f->mode == STEP_SONG && f->move == 24);
                guideRoots(&t, X | A | Y);
                assert(f->move == 23 && f->calls == !!hint);
            }
    t.foot = (Footpath){.mode = STEP_SONG, .leg = leg, .calls = 999};
    guideRoots(&t, X | Y);
    assert(t.foot.calls == 999 && t.foot.beat[0] == 1 && t.foot.beat[1] == (leg != 0));
    for (int j = 0; j < 24; j++)
        guideRoots(&t, B);
    guideRoots(&t, B | A | X);
    assert(t.foot.marked && !t.foot.calls && t.foot.row == minimum[leg] && !t.foot.place);
}
// Synthetic positions isolate the line, windup and footing. Follow with
// full bouts from the same starting bell on both difficulty settings.
static void lineUp(Game *t, int weapon) {
    init(t);
    t->p.weapon = weapon;
    hedgeBegin(t);
    t->hedge.z = 0;
    t->hedge.shieldX = 1.82f;
    t->hedge.shieldZ = 0;
    t->hedge.watch = WATCH_SETTLE;
    t->hedge.age = 24;
}
static void hookAtFeet(Game *t) {
    HedgeFight *d = &t->hedge;
    d->shot = 4;
    d->shotX = d->x;
    d->shotZ = d->z;
    d->vx = d->vz = 0;
}
static void treeTools(void) {
    Game t;
    HedgeFight *d = &t.hedge;
    Cmd hit = {.hit = X, .held = X}, brace = {.held = L};
    lineUp(&t, MAUL);
    d->age--;
    hedgeInput(&t, hit);
    assert(!d->hits && d->reply == NO_OPENING);
    lineUp(&t, MAUL);
    hedgeInput(&t, hit);
    assert(d->hits == 1 && d->flash && d->watch == WATCH_FOLLOW);
    int heavy = d->delay;
    for (int fit = ORIGINAL_GRIP; fit <= HEAVY_GRIP; ++fit) {
        lineUp(&t, SWORD);
        t.p.trials = fit * FITTING;
        hedgeInput(&t, hit);
        assert(!d->hits && d->reply == NO_OPENING);
        assert(d->delay == yardDelay(fit) && d->delay < heavy);
        assert(woodWindow(&t) == yardParry(fit));
        float reach = woodReach(&t.p);
        t.p.sundrift = LENS_FITTED;
        assert(woodWindow(&t) == yardParry(fit) + 4 && woodReach(&t.p) < reach - .3f);
    }
    for (int clear = 0; clear < 2; ++clear) {
        lineUp(&t, BOW);
        d->shieldZ = 1.8f;
        d->shieldX = clear ? 2 : 0;
        d->archX = 0;
        d->breath = 10;
        d->draw = pullTime(bowLimb(&t.p));
        hedgeInput(&t, (Cmd){0});
        assert(d->bolt && d->cords == 2 - clear);
        assert(clear ? d->shock : d->reply == IN_WAY);
    }
    lineUp(&t, SWORD);
    d->shotX = d->shieldX;
    d->shotZ = d->shieldZ;
    d->shot = 7;
    hedgeInput(&t, (Cmd){0});
    assert(d->reply == BACKSHOT && d->guards == 1 && !d->shot);
    for (int shoe = 0; shoe < 2; ++shoe) {
        lineUp(&t, STAFF);
        t.p.tallrain = FAST_KNOT;
        hedgeInput(&t, brace);
        assert(!d->x);
        t.p.tallrain = SLIP_KNOT | (shoe ? RESIN_SHOES | SHOES_ON : 0);
        hedgeInput(&t, (Cmd){0});
        assert(shoe ? d->x > 0 && d->x < .02f : d->x > .08f);
        hookAtFeet(&t);
        hedgeInput(&t, (Cmd){.x = 1, .hit = B});
        assert(!d->wounds && d->dodge && (shoe ? d->delay > d->dodge : d->delay == d->dodge));
    }
    for (int frozen = 0; frozen < 2; ++frozen) {
        lineUp(&t, STAFF);
        d->watch = WATCH_RUN;
        d->age = 35;
        d->fromX = d->toX = 2;
        d->frost = frozen * 6;
        hedgeInput(&t, (Cmd){0});
        assert(d->watch == WATCH_REST);
        assert(fabsf(walkingRoot(d) - d->x) < .001f);
        assert(frozen ? !d->clock && !d->x : slidingRoot(d) < 0 && d->x > 0);
    }
    for (int dog = 0; dog <= 1; ++dog) {
        lineUp(&t, BOW);
        t.p.pets = dog ? WALKIES : 0;
        d->guards = 0;
        d->drawTime = 105;
        d->archX = 0;
        hedgeInput(&t, (Cmd){0});
        assert(!!d->pet == dog && d->archX > .08f);
        while (d->drawTime > 54)
            hedgeInput(&t, (Cmd){0});
        float line = d->aimX, post = d->archX;
        for (int n = 0; n < 53; ++n)
            hedgeInput(&t, (Cmd){.x = -1});
        assert(d->archX == post && d->aimX == line && fabsf(d->x - line) > 2);
    }
}
// Put the two keepers shoulder to shoulder at either end of the
// far rail, then finish a roll on every side of the narrow gap.
static void rolledBetween(void) {
    Game t;
    lineUp(&t, SWORD);
    for (int side = -1; side <= 1; ++side)
        for (int gap = -6; gap <= 6; ++gap)
            for (int x = -12; x <= 12; ++x)
                for (int z = 0; z < 15; ++z) {
                    hedgeBegin(&t);
                    HedgeFight *d = &t.hedge;
                    d->shieldX = 5.37f * side;
                    d->shieldZ = 2.34f;
                    d->archX = clamp(d->shieldX + gap * .2f, -5.17f, 5.17f);
                    d->x = clamp(d->shieldX + x * .12f, -5.73f, 5.73f);
                    d->z = clamp(2.05f + z * .1f, 0, 3.36f);
                    d->dodge = 1;
                    hedgeInput(&t, (Cmd){0});
                    assert(fabsf(d->x) <= 5.731f && d->z <= 3.361f);
                    assert(dist(d->shieldX - d->x, d->shieldZ - d->z) > 1.219f);
                    assert(dist(d->archX - d->x, 3.59f - d->z) > .969f);
                }
}
static void handAtFork(void) {
    Game t;
    HedgeFight *d = &t.hedge;
    const int cast[] = {A, Y, R};
    for (int i = 0; i < HANDS; ++i) {
        lineUp(&t, STAFF);
        Cmd spell = {.hit = cast[i]};
        hedgeInput(&t, spell);
        assert(d->reply == COLD_HAND && !d->cast && !d->cool);
        t.p.school = SCHOOL_LESSONS;
        hedgeInput(&t, spell);
        assert(d->school == i && d->cast && d->cool);
        int pause = d->cool;
        if (i == ICE_HAND) {
            int clock = d->clock;
            d->shot = 30;
            d->shotZ = 3;
            d->vz = -1;
            hedgeInput(&t, (Cmd){0});
            assert(d->clock == clock && d->shotZ > 2.9f && d->shotZ < 3);
        } else if (i == BRIGHT_HAND)
            assert(barkOpen(d, 0) && barkOpen(d, 1));
        else {
            hookAtFeet(&t);
            hedgeInput(&t, (Cmd){0});
            assert(!d->wounds && !d->vine && d->reply == IN_SHADE);
        }
        while (d->cast)
            hedgeInput(&t, (Cmd){0});
        hedgeInput(&t, spell);
        assert(d->reply == REST_HAND && d->cool < pause);
        lineUp(&t, SWORD);
        t.p.school = SCHOOL_LESSONS | HAS_CUFF | ((i + 1) * CUFF_RUNE);
        hedgeInput(&t, spell);
        assert(d->cool > pause);
        d->cast = 0;
        hookAtFeet(&t);
        hedgeInput(&t, (Cmd){.held = L});
        assert(d->parry && !d->wounds && d->cuff == CUFF_DELAY && d->school == i);
        d->safe = 0;
        hookAtFeet(&t);
        hedgeInput(&t, (Cmd){.held = L});
        assert(d->parry && !d->wounds && d->cuff == CUFF_DELAY - 1);
    }
}
static void takeOnTheWatch(void) {
    Game t;
    const int kit[] = {0, SWORD, SWORD, MAUL, BOW, STAFF, STAFF, STAFF};
    const int cast[] = {A, Y, R};
    for (int mode = 0; mode <= 1; ++mode)
        for (int k = 0; k < 8; ++k) {
            init(&t);
            t.opt.mode = mode;
            t.p.weapon = kit[k];
            if (k == 1 || k == 2)
                t.p.trials = k * FITTING;
            if (k >= 5)
                t.p.school = SCHOOL_LESSONS | HAS_CUFF | ((k - 4) * CUFF_RUNE);
            if (k == 7)
                t.p.pets = WALKIES;
            hedgeBegin(&t);
            HedgeFight *d = &t.hedge;
            for (int n = 0; n < 3800 && t.foot.mode == STEP_BOUT; ++n) {
                Cmd c = standFast(&t);
                // Riding the root can carry you right out of the line.
                // Rather than wait for a bolt that will never reach you,
                // close in after release or use Glow to find the strap.
                if (!d->guards && !d->shot && !d->delay && !d->stun && !d->cast) {
                    float x = d->archX - d->x, z = 3.59f - d->z;
                    if (dist(x, z) > woodReach(&t.p))
                        c = (Cmd){.x = x, .z = z};
                    else if (barkOpen(d, 1))
                        c = (Cmd){.hit = X,
                                  .held = k == 4 && d->draw >= pullTime(bowLimb(&t.p)) ? 0 : X};
                    else if (k == 6 && !d->cool)
                        c = (Cmd){.hit = Y};
                }
                if (!n && k >= 5)
                    c = (Cmd){.hit = cast[k - 5]};
                hedgeInput(&t, c);
                assert(d->wounds + d->lives == (mode ? 4 : 6));
                assert(d->hits + d->cords + d->guards == 4);
                assert(fabsf(d->x) <= 5.74f && d->z >= -4.13f && d->z <= 3.37f);
            }
            if (t.foot.mode != STEP_WON)
                fprintf(stderr, "Watch mode %d kit %d left %d/%d wounds %d\n", mode, k, d->guards,
                        d->cords, d->wounds);
            assert(t.foot.mode == STEP_WON && d->hits == 4 && t.p.xp == 80);
        }
    init(&t);
    t.p.farstep = FORK_READY | FIRST_LEDGE | FOUND_FARSTEP;
    hedgeBegin(&t);
    for (int n = 0; n < 3000 && t.foot.mode == STEP_BOUT; ++n)
        hedgeInput(&t, (Cmd){0});
    assert(t.foot.mode == STEP_LOST && !t.p.xp && !t.save);
    farstepInput(&t, (Cmd){.hit = B});
    farstepInput(&t, (Cmd){.hit = A});
    assert(t.foot.mode == STEP_SONG && t.foot.leg == 1 && !t.hedge.shot);
}
void farstepChecks(void) {
    treeTools();
    rolledBetween();
    handAtFork();
    takeOnTheWatch();
    puts("PASS 16 keeper bouts, footing, line of sight, timings, cuffs and retreat to calls");
    for (int leg = 0; leg < ROOT_SPANS; leg++)
        eachStride(leg);
    puts("PASS 576 stances on three spans. Every hint is a shortest way across");
}
