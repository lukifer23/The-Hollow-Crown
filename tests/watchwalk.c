#include "charge.h"
#include "valvebeat.h"
#include <stdlib.h>

// Follow the book up to each lesson. Only leave the needle for the
// optional foundry, the forge, the apple tree or the way home.
static void visitPost(int site, int result, bool guided) {
    if (guided) {
        assert(g.p.tracked == Q_WATCHFIRE);
        approach(site, 0, NULL);
    } else
        strollTo(site);
    if (nearest(&g) != site || g.target != site)
        fprintf(stderr, "At %s for %s, target %d, nearest %d\n", places[g.p.area].name,
                sites[site].name, g.target, nearest(&g));
    assert(g.target == site && nearest(&g) == site);
    press(A);
    assert(valid(&g.p));
    if (result < 0)
        assert(g.page == PLAY && g.p.area == -result);
    else
        assert(g.page == PALACE_PAGE && g.palace.mode == result);
}

static void copySled(bool old) {
    assert(practiceOpen(&g.p) && !completed(&g.p, Q_WATCHFIRE));
    press(SELECT);
    press(SHOT);
    assert(g.page == CONTENTS);
    press(SPRINT);
    assert(g.index.leads);
    for (int i = 0; i < g.index.count && g.index.ids[g.index.cursor] != Q_WATCHFIRE; i++)
        press(DOWN);
    assert(g.index.ids[g.index.cursor] == Q_WATCHFIRE);
    if (!old)
        mark("woodenPeople");
    press(X);
    assert(g.page == PLAY && g.p.tracked == Q_WATCHFIRE);
    visitPost(WHITE_ARCH, -ASHBANK, true);
    visitPost(KILN_GATE, -KILN_YARD, true);
    visitPost(IRON_STAIR, -FIRST_FURNACE, true);
    strollTo(MALKA);
    press(A);
    assert(g.page == TALK && g.dialog == MALKA && strstr(g.msg, "second watch"));
    if (!old)
        mark("dayOff");
    press(B);
    assert(g.page == PLAY);
    visitPost(WEST_FLUE, -WINTER_COURT, true);
    visitPost(COURT_RISE, -LOWER_GEAR, true);
}

static void sledTrip(bool high) {
    int site = high ? UPPER_CREW : LOWER_CREW;
    visitPost(site, WHITE_RULES, true);
    mark(high ? "needleKit" : "aLittleSled");
    if (high) {
        press(R);
        assert(g.palace.lesson.next);
        mark("aSilverLine");
    } else {
        press(X);
        assert(g.palace.mode == WATCH_MARKS);
        mark("fourTrials");
        press(B);
        assert(g.palace.mode == WHITE_RULES);
        press(Y);
        mark("noClock");
        press(A);
        mark("oneSmallHint");
        press(B);
    }
    press(A);
    assert(g.palace.mode == WHITE_RUN);
    if (!high) {
        mark("twoWatchers");
        press(LEFT);
        press(A);
        assert(!g.p.whiteTrip);
        press(UP);
        mark("firstStep");
        press(A);
        press(L);
        mark("keepMySled");
        press(B);
        press(X);
        assert(!g.p.whiteTrip && !g.palace.lesson.sled.moves);
    }
    const char *moves = high ? "UUURRDURRDDDL" : "UURRRDURDDD";
    for (int i = 0; moves[i]; ++i) {
        assert(g.palace.mode == WHITE_RUN && g.palace.lesson.sled.moves == i);
        press(moves[i] == 'U' ? UP : moves[i] == 'D' ? DOWN : moves[i] == 'L' ? LEFT : RIGHT);
        if (high && i == 12) {
            assert(needleCrossing(whiteChart(true), &g.palace.lesson.sled, SLED_LEFT));
            mark("lastDrift");
        }
        press(A);
        if (!high && i == 2) {
            unsigned tape = g.p.whiteTrip;
            assert(g.palace.lesson.sled.aboard == 1);
            press(B);
            assert(tape && g.page == PLAY);
            resumeTrip();
            assert(g.p.whiteTrip == tape && g.p.tracked == Q_WATCHFIRE);
            visitPost(site, WHITE_RULES, true);
            mark("whereILeftIt");
            press(A);
            mark("oneWatcher");
        }
        if (!high && i == 7) {
            assert(g.palace.lesson.sled.aboard == (1 | SLED_WREN));
            for (int n = 0; n < 14; n++)
                cmd((Cmd){0});
            mark("littleHat");
        }
    }
    assert(g.palace.mode == WATCH_RESULT && g.palace.lesson.star && g.palace.lesson.award);
    assert(!g.p.whiteTrip && !g.p.lastTrip && g.palace.lesson.sled.used == high);
    mark(high ? "twoHome" : "aRoadInMyPocket");
    press(Y);
    if (high)
        mark("twoStars");
    press(B);
    resumeTrip();
}

static void foundry(void) {
    visitPost(LOWER_OUT, -WINTER_COURT, false);
    visitPost(PLUMB_CHAIN, -PLUMB_CELLAR, false);
    if (!(g.p.palace & PLUMMET)) {
        visitPost(HANG_WEIGHT, TAKE_PLUMB, false);
        press(Y);
        mark("firstFireAgain");
        for (int i = 0; i < 3; i++) {
            press(A);
            if (g.page == PLAY)
                break;
            assert(g.palace.result);
            press(RIGHT);
        }
        assert(g.page == PLAY && (g.p.palace & PLUMMET));
    }
    visitPost(HANG_WEIGHT, BELL_FOUNDRY, false);
    mark("silentFoundry");
    press(Y);
    mark("oldClappers");
    press(B);
    press(A);
    press(RIGHT);
    press(RIGHT);
    cmd((Cmd){.held = A, .hit = A});
    assert(g.sound == BELL_DROP);
    cmd((Cmd){0});
    assert(!g.palace.result && !(g.p.watchfire & BELL_KEPT));
    press(LEFT);
    press(A);
    press(RIGHT);
    press(A);
    assert(g.palace.result == 1);
    mark("aCarriedNote");
    press(RIGHT);
    press(RIGHT);
    press(A);
    press(LEFT);
    press(A);
    assert(g.p.watchfire & BELL_KEPT);
    for (int i = 0; i < 28; i++)
        cmd((Cmd){0});
    mark("bellLip");
    press(A);
    assert(g.page == PLAY && g.p.area == LOWER_GEAR);
}

static void bellNote(bool read) {
    int chosen = g.p.tracked;
    press(SELECT);
    press(RIGHT);
    press(RIGHT);
    press(Y);
    assert(g.page == KEEPSAKES && keepsakes(&g.p) == 7);
    press(LEFT);
    press(LEFT);
    assert(g.row == VAULT_NOTE && !g.hint);
    press(Y);
    assert(g.hint && strstr(keepsakeStory(&g), "Glow"));
    assert(strstr(keepsakeStory(&g), read ? "L1 + Y" : "red sign"));
    mark(read ? "crystalLesson" : "soundTravels");
    press(B);
    press(B);
    assert(g.page == PLAY && g.p.tracked == chosen);
}

// After the final story this traveler has Tuck's spell, both rail
// marks and no plummet. Go back for both tools left in the vault.
// Return to Hearthvale without claiming a single chest or fighting for it.
static void toRails(void) {
    ringFor(MAP_EMBER);
    visitPost(WHITE_ARCH, -ASHBANK, false);
    visitPost(KILN_GATE, -KILN_YARD, false);
    visitPost(IRON_STAIR, -FIRST_FURNACE, false);
    visitPost(WEST_FLUE, -WINTER_COURT, false);
    visitPost(COURT_RISE, -LOWER_GEAR, false);
}

void distantBell(void) {
    assert(g.p.area == FIELD && (g.p.deep & KNOWS_GLOW) && !(g.p.deep & READ_UNLIT) &&
           !(g.p.palace & PLUMMET) && !(g.p.watchfire & BELL_KEPT));
    mark("oneMoreVisit");
    unsigned terms = g.p.palace, before = g.p.watchfire;
    int chosen = g.p.tracked, gold = g.p.gold, xp = g.p.xp;
    toRails();
    foundry();
    resumeTrip();
    assert(g.p.watchfire == (before | BELL_KEPT));
    bellNote(false);
    visitPost(LOWER_OUT, -WINTER_COURT, false);
    visitPost(FLUE_OUT, -FIRST_FURNACE, false);
    visitPost(WORKS_STAIR, -KILN_YARD, false);
    visitPost(YARD_LANE, -ASHBANK, false);
    visitPost(ASH_OUT, -EMBERFALL, false);
    travelTo(UNLIT_GATE);
    signSays(UNLIT_GATE, "never need to go in", "pastTheLastPage");
    press(A);
    assert(g.p.area == UNLIT_ROOMS && !inDanger(&g.p));
    bellNote(true);
    trailTo(0, -5.5f);
    look(9.4f, -2, .08f);
    assert(inDanger(&g.p) && !g.waker[1] && !inLight(&g, 9.4f, -2));
    mark("unlitFromHere");
    cmd((Cmd){.held = L, .hit = L});
    cmd((Cmd){.held = L | Y, .hit = Y});
    pauseSteps(24);
    assert(g.fight.glow && g.waker[1] > 0 && inLight(&g, 9.4f, -2) &&
           dist(g.p.x - 9.4f, g.p.z + 2) > GLOW_REACH);
    assert(g.notice && strstr(g.msg, "Crystal lit") && strstr(g.msg, "dazzled"));
    mark("lightFromHere");
    travelTo(UNLIT_OUT);
    use(UNLIT_OUT);
    assert(g.p.area == UNDERDEEP && !inLight(&g, 9.4f, -2));
    travelTo(MINE_UP);
    use(MINE_UP);
    ringFor(MAP_VALE);
    resumeTrip();
    assert(g.p.area == FIELD && g.p.tracked == chosen && g.p.xp == xp && g.p.gold == gold &&
           g.p.palace == (terms | DOWN_PLUMB | PLUMMET) && g.p.watchfire == (before | BELL_KEPT));
    mark("homeFromTheVault");
    puts("PASS the Last Bell, from the palace to the Unlit Rooms and back home after all 93 stories");
}

static void emptySuit(bool high, bool again) {
    // The first hint in the journal points to a peaceful lesson.
    visitPost(high ? UPPER_RAIL : LOWER_RAIL, SIGNED_RAIL, high && !again);
    mark(high ? "lanternRail" : "hollowForge");
    if (high) {
        press(Y);
        assert(g.palace.mode == SIGNED_RAIL && g.palace.advice);
        mark("aRingOfLight");
        press(A);
        assert(g.palace.mode == SIGNED_RAIL && !g.palace.advice);
        press(X);
        assert(g.palace.mode == WATCH_MARKS);
        press(X);
        assert(g.palace.mode == SIGNED_RAIL);
    }
    press(A);
    if (!high) {
        press(START);
        assert(g.palace.mode == GLOVE_BREAK);
        mark("aSafeRetreat");
        press(B);
        assert(g.page == PLAY && !g.p.watchfire);
        visitPost(LOWER_RAIL, SIGNED_RAIL, false);
        press(A);
    }
    if (again) {
        // A deliberate loss on the upper rail. Retry without returning
        // to the tower or refilling the traveler's actual health.
        int hp = g.p.hp;
        for (int i = 0; i < 1600 && g.palace.mode == GLOVE_FIGHT; ++i)
            cmd((Cmd){0});
        assert(g.palace.mode == GLOVE_LOST && g.p.hp == hp && !g.save);
        mark("oneMoreGo");
        press(A);
        assert(g.palace.mode == GLOVE_FIGHT && !g.palace.rail.spoiled &&
               g.palace.rail.lives == (g.opt.mode ? 3 : 5));
    }
    int start = routeTicks();
    int seen = 0;
    unsigned last = 0;
    for (int i = 0; i < 2300 && g.palace.mode == GLOVE_FIGHT; i++) {
        const RailFight *r = &g.palace.rail;
        unsigned key = meetGlove(&g);
        key &= ~((key & last & X) && g.p.weapon != BOW ? X : 0);
        Cmd c = {.held = key, .hit = key & ~last};
        last = key;
        if (!(seen & 1) && r->stage == DROP_GLOVE && r->tick == 4) {
            seen |= 1;
            markHeld(high ? "standFast" : "emptyHand", c);
        } else if (high && !(seen & 2) && g.palace.mirror && !gloveKnown(&g)) {
            seen |= 2;
            markHeld("twoBrightHands", c);
        } else if (high && !(seen & 4) && g.palace.mirror && r->stage == DROP_GLOVE &&
                   r->tick == 10) {
            seen |= 4;
            markHeld("thinBoards", c);
        } else
            cmd(c);
    }
    if (g.palace.mode != WATCH_RESULT || g.palace.lesson.star == again)
        fprintf(stderr,
                "Practice high %d lost, mode %d, catches %d, beat %d, lives %d, kit %d, seen %d\n",
                high, g.palace.mode, g.palace.rail.broken, g.palace.rail.beat, g.palace.rail.lives,
                g.p.weapon, seen);
    assert(g.palace.mode == WATCH_RESULT && !!g.palace.lesson.star == !again &&
           !!g.palace.lesson.award == !again);
    if (again) {
        assert(!g.palace.rail.spoiled && !g.palace.result && !g.save);
        printf("Upper rematch %d ticks after a loss, %d lives, weapon %d, no second award\n",
               routeTicks() - start, g.palace.rail.lives, g.p.weapon);
    }
    assert(seen == (high ? 7 : 1));
    mark(high ? "secondWatch" : "aSmallSpring");
    press(B);
    resumeTrip();
}

void returnToRail(int kit) {
    assert(g.p.area == CHOIR && (g.p.watchfire & GUARD_CLEAR));
    int xp = g.p.xp, gold = g.p.gold;
    unsigned record = g.p.watchfire;
    visitPost(CHOIR_OUT, -MARCH, false);
    visitPost(MARCH_OUT, -OWLHOLD, false);
    ringFor(MAP_VALE);
    returningHunt(kit);
    toRails();
    visitPost(LOWER_RISE, -UPPER_GEAR, false);
    emptySuit(true, true);
    assert(valid(&g.p) && g.page == PLAY && g.p.area == UPPER_GEAR);
    assert(g.p.xp == xp && g.p.gold == gold + 14 && g.p.watchfire == record && g.p.crypt == CRYPT_BITS);
}

static void silverLetter(void) {
    visitPost(ASH_ROAD, -CINDER_CUT, false);
    visitPost(HIGH_MILE, -GREY_MILE, false);
    strollTo(PELLEN);
    press(A);
    assert(g.page == TALK && strstr(g.msg, "Needle"));
    mark("gransCoat");
    press(B);
    strollTo(BRAZIER);
    press(A);
    assert(g.page == TALK && g.grey.thread == NEEDLE_SPAN);
    press(B);
    assert(goal(&g)->site == GHOST_KETTLE && strstr(hintFor(&g, Q_WATCHFIRE), "silver line"));
    look(7.2f, 7.35f, .15f);
    for (int tick = 0; tick < 24; ++tick)
        cmd((Cmd){0});
    mark("paperRunner");
    stroll(-1.2f, .62f, 0);
    assert(alongThread(&g, g.p.x, g.p.z));
    mark("aboveTheAsh");
    strollTo(GHOST_KETTLE);
    press(A);
    assert(g.page == TALK && !g.grey.thread && (g.p.watchfire & LETTER_LANDED));
    mark("sixPairs");
    press(B);
    resumeTrip();
    assert(!g.grey.thread && (g.p.watchfire & LETTER_LANDED) && goal(&g)->site == PELLEN);
    mark("receiptDue");
    strollTo(PELLEN);
    press(A);
    assert(g.page == TALK && strstr(g.msg, "postmark") && (g.p.watchfire & SOCKS_SENT));
    mark("twelveSocks");
    press(B);
    visitPost(MILE_OUT, -CINDER_CUT, false);
    visitPost(CUT_OUT, -ASHBANK, false);
}

static void frameWalk(bool old) {
    visitPost(UPPER_OUT, -LOWER_GEAR, false);
    visitPost(LOWER_OUT, -WINTER_COURT, false);
    visitPost(FLUE_OUT, -FIRST_FURNACE, false);
    visitPost(FIRE_JIG, FRAME_BENCH, false);
    press(A);
    assert(g.palace.lesson.message && !(g.p.watchfire & WINTER_FRAME));
    if (!old)
        mark("threeStops");
    press(LEFT);
    press(DOWN);
    press(RIGHT);
    if (!old)
        mark("bentIron");
    press(A);
    assert(g.p.watchfire & WINTER_FRAME);
    if (old)
        mark("winterGate");
    press(B);
    visitPost(WORKS_STAIR, -KILN_YARD, false);
    if (!old) {
        strollTo(SIVREN);
        press(A);
        assert(g.page == TALK && strstr(g.msg, "Last Bell"));
        mark("pitchOfTheBell");
        press(B);
    }
    visitPost(YARD_LANE, -ASHBANK, false);
    if (!old)
        silverLetter();
    visitPost(ASH_OUT, -EMBERFALL, false);
    if (old) {
        assert(g.p.school & APPLE_TREE);
        ringFor(MAP_WINDMERE);
        strollTo(APPLE_PIP);
        press(A);
        assert(g.page == TALK && (g.p.watchfire & APPLE_SHELTER));
        mark("beetleBoots");
        press(A);
        assert(g.page == PLAY);
        mark("orchardInWinter");
    }
    ringFor(MAP_VALE);
    resumeTrip();
}

// Both visits start outdoors on the walk back. Use the same bag as
// a new traveler. No gifts are put in it by the test.
static void toolsInTheCase(bool old) {
    int pin = g.pin, xp = g.p.xp;
    unsigned goods = g.p.watchfire;
    press(SELECT);
    press(RIGHT);
    press(RIGHT);
    assert(g.page == BOOK && g.bookTab == SKILLS);
    press(Y);
    assert(g.page == KEEPSAKES);
    int seen = 0, begin = g.row;
    do {
        assert(kept(&g.p, g.row) && !g.hint && g.spin == 0);
        int k = g.row;
        if (k >= SILVER_THREAD) {
            assert(keepsakeLead(&g) == Q_WATCHFIRE);
            const char *story = keepsakeStory(&g);
            if (k != ORCHARD_GATE || old)
                mark(k == SILVER_THREAD ? "silverEye" : k == RETURN_COIL ? "fourTurns"
                     : k == VAULT_NOTE ? "foundersCrack" : "appleBranches");
            press(Y);
            assert(g.page == KEEPSAKES && g.hint && g.row == k && keepsakeStory(&g) != story);
            for (int i = 0; i < 22; i++)
                cmd((Cmd){.held = R});
            assert(g.spin > .7f);
            mark(k == SILVER_THREAD ? "cheaperLine" : k == RETURN_COIL ? "fasterAnswer"
                 : k == VAULT_NOTE ? "carryANote" : old ? "restInTheShade" : "tryAPip");
        }
        press(RIGHT);
        assert(++seen <= KEEPS);
    } while (g.row != begin);
    assert(seen == keepsakes(&g.p));
    press(LEFT);
    assert(g.row == ORCHARD_GATE && !g.hint && g.spin == 0);
    press(A);
    assert(g.page == BOOK && g.bookTab == QUESTS && g.row == Q_WATCHFIRE && !g.hint);
    press(B);
    assert(g.page == PLAY && g.p.tracked == Q_WATCHFIRE && g.pin == pin &&
           g.p.xp == xp && g.p.watchfire == goods && valid(&g.p));
}

void practiceWalk(bool old) {
    assert(g.p.area == FIELD && g.page == PLAY && completed(&g.p, Q_WINTER));
    const char *volume = getenv("CROWN_WATCH_VOLUME");
    if (volume)
        setPilotVolume(volume);
    Save before = g.p;
    strollTo(bellSite(MAP_VALE));
    ringFor(MAP_EMBER);
    copySled(old);
    if (old)
        emptySuit(false, false);
    else {
        sledTrip(false);
        foundry();
    }
    assert(g.p.xp == before.xp + 55 && !completed(&g.p, Q_WATCHFIRE));
    visitPost(LOWER_RISE, -UPPER_GEAR, true);
    if (old)
        emptySuit(true, false);
    else
        sledTrip(true);
    assert(completed(&g.p, Q_WATCHFIRE) && !practiceTask(&g.p, Q_WATCHFIRE));
    frameWalk(old);
    unsigned stamps = old ? FORGE_CLEAR | GUARD_CLEAR : ROAD_CLEAR | SLED_CLEAR;
    unsigned exact = stamps | (stamps << 4) | WINTER_FRAME |
                     (old ? APPLE_SHELTER : BELL_KEPT | RESCUE_FIRST | LETTER_LANDED | SOCKS_SENT);
    assert(g.p.watchfire == exact && g.p.palace == before.palace &&
           g.p.audience == before.audience);
    assert(g.p.school == before.school && g.p.furnace == before.furnace);
    assert(g.p.area == FIELD && g.p.gold == before.gold && g.p.xp == before.xp + 145);
    assert(g.p.tracked == Q_WATCHFIRE);
    toolsInTheCase(old);
    if (volume) {
        Settings back;
        assert(options(&back, false) && back.volume == volume[0] - '0' && g.opt.volume == back.volume);
        printf("Both %s at volume %d after reload, 145 XP and no change of vote\n",
               old ? "rails" : "sleds", back.volume);
    }
    printf("Practice %x, gold %d XP %d\n", g.p.watchfire, g.p.gold, g.p.xp);
}
