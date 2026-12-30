#include "charge.h"
#include "valvebeat.h"
#include "room.h"
#include <string.h>

static void pushKey(Game *t, unsigned k) {
    palaceInput(t, (Cmd){.held = k, .hit = k});
}

static void afterBreakfast(Game *t, bool high, int weapon, bool hard) {
    *t = (Game){.page = PLAY,
                .opt = {.mode = hard},
                .p = {.area = high ? UPPER_GEAR : LOWER_GEAR,
                      .hp = 87,
                      .xp = 890,
                      .gold = 61,
                      .weapon = weapon,
                      .tracked = Q_WATCHFIRE}};
    upTheTower(&t->p);
    t->p.palace |= PLATE_STEP;
    if (high)
        t->p.watchfire = ROAD_CLEAR;
    assert(validPalace(&t->p) && validPractice(&t->p));
}

static void onRail(Game *t, bool high, int weapon, bool hard) {
    afterBreakfast(t, high, weapon, hard);
    assert(!palaceVisit(t, high ? UPPER_RAIL : LOWER_RAIL) && t->palace.mode == SIGNED_RAIL);
    pushKey(t, A);
    assert(onActionFloor(t) && t->palace.rail.stage == AIM_GLOVE);
}

static void blow(Game *t, int ticks) {
    RailFight *r = &t->palace.rail;
    for (int i = 0; i < 440 && (r->stage != DROP_GLOVE || r->tick != ticks); ++i)
        pushKey(t, 0);
    assert(r->stage == DROP_GLOVE && r->tick == ticks);
}

static void defendAll(Game *t) {
    unsigned previous = 0;
    for (int i = 0; i < 2600 && t->palace.mode == GLOVE_FIGHT; i++) {
        unsigned k = meetGlove(t);
        if ((previous & X) && t->p.weapon != BOW)
            k &= ~X;
        palaceInput(t, (Cmd){.held = k, .hit = k & ~previous});
        previous = k;
    }
    if (t->palace.mode != WATCH_RESULT || t->palace.rail.spoiled)
        fprintf(stderr, "Practice at %d weapon %d mode %d left %d tries and %d catches\n",
                t->p.area, t->p.weapon, t->opt.mode, t->palace.rail.lives, t->palace.rail.broken);
    assert(t->palace.mode == WATCH_RESULT && !t->palace.rail.spoiled);
}

static void everyRail(void) {
    Game t;
    const int arms[] = {0, SWORD, MAUL, BOW, STAFF};
    for (int high = 0; high < 2; ++high) {
        unsigned stamp = high ? GUARD_CLEAR : FORGE_CLEAR;
        for (int mode = 0; mode < 2; ++mode)
            for (int i = 0; i < COUNT(arms); ++i) {
                onRail(&t, high, arms[i], mode);
                unsigned old = t.p.palace;
                defendAll(&t);
                assert(t.p.palace == old && t.p.hp == 87 && t.p.gold == 61 && validPractice(&t.p));
                assert((t.p.watchfire & stamp) && (t.p.watchfire & (stamp << 4)));
                assert(t.palace.lesson.star && t.palace.lesson.award);
                assert(t.p.xp == 890 + (high ? 90 : 55) && t.save);
                assert(completed(&t.p, Q_WATCHFIRE) == high);
            }
        // Wait through two entire scores without taking a single hit
        // or striking a catch. Both scores have two extra practice beats.
        onRail(&t, high, 0, true);
        int count = high ? 10 : 8;
        for (int i = 0; i < 2 * count; i++) {
            assert(t.palace.rail.beat == i % count && (unsigned)t.palace.target < 3);
            blow(&t, 1);
            RailFight *r = &t.palace.rail;
            r->x = valveX(t.palace.target);
            r->z = railDepth(&t, t.palace.target);
            pushKey(&t, L);
            assert(r->parried && !r->broken && !r->spoiled);
        }
        assert(!t.save && !t.palace.rail.beat);
        pushKey(&t, SELECT);
        int tick = t.palace.rail.tick;
        for (int i = 0; i < 70; i++)
            pushKey(&t, 0);
        pushKey(&t, Y);
        pushKey(&t, B);
        assert(t.palace.mode == GLOVE_BREAK && !t.palace.advice && t.palace.rail.tick == tick);
        pushKey(&t, B);
        assert(t.page == PLAY && !t.save && t.p.hp == 87);
        onRail(&t, high, STAFF, true);
        for (int i = 0; i < 1200 && onActionFloor(&t); i++)
            pushKey(&t, 0);
        assert(t.palace.mode == GLOVE_LOST && t.p.hp == 87 && !t.save);
        assert(t.sound == HURT);
        pushKey(&t, A);
        assert(t.palace.rail.lives == 3 && !t.palace.rail.spoiled && !t.palace.rail.heat);
    }
}

// Same first impact, same difficulty, different preparations. A roll
// does not earn a blow. A vented glove or a rooted plate can open one.
static void preparations(void) {
    Game t;
    RailFight *r = &t.palace.rail;
    float reach = 0;
    for (int ring = 0; ring <= 1; ring++) {
        onRail(&t, true, SWORD, true);
        if (ring)
            t.p.ashbank |= BAKER_RING;
        else
            t.p.outfit = FEATHER_MAIL;
        for (int i = 0; i < 10; i++)
            pushKey(&t, LEFT);
        if (!ring)
            reach = -r->x;
        else
            assert(-r->x < reach);
        for (int i = 0; i < 52; i++)
            pushKey(&t, L);
        assert(ring ? (r->guard && !r->steam) : (r->steam && !r->guard));
        onRail(&t, true, SWORD, true);
        if (ring)
            t.p.ashbank |= BAKER_RING;
        t.p.watchfire |= FORGE_CLEAR;
        blow(&t, 1);
        r->delay = 22;
        pushKey(&t, L);
        assert(r->parried && r->delay == (ring ? 0 : 21));
        Game field = {.p = {.area = FIELD, .hp = 89, .weapon = SWORD}, .shield = 1, .cool = 16};
        field.p.watchfire = t.p.watchfire;
        field.p.ashbank = t.p.ashbank;
        field.fight.parry = 2;
        hurt(&field, ROAD_HOUND, false);
        assert(field.p.hp == 89 && field.cool == (ring ? 0 : 16));
        assert(field.fight.action.counter == (ring ? 72 : 50));
    }
    // The second arm is mirrored. Glow reveals it immediately; stand
    // firmly on the middle grate to turn it instead of running left.
    onRail(&t, true, STAFF, true);
    blow(&t, 1);
    pushKey(&t, L);
    assert(r->parried && t.palace.mirror && !gloveKnown(&t));
    t.p.school = PAN_LESSON;
    pushKey(&t, Y);
    assert(gloveKnown(&t) && r->flare && r->recover);
    blow(&t, 1);
    assert(overGrate(&t, 1) && !overGrate(&t, t.palace.target));
    pushKey(&t, 0);
    assert(t.palace.opening && !r->spoiled && !r->parried);
    // Move onto the seam. Roots alone are not a safe place to stand.
    for (int frame = 0; frame <= 1; frame++) {
        onRail(&t, true, 0, true);
        if (frame)
            t.p.watchfire |= GUARD_CLEAR | WINTER_FRAME;
        t.p.school = BED_LESSON;
        blow(&t, 25);
        pushKey(&t, R);
        for (int i = 0; i < 16; i++)
            pushKey(&t, LEFT);
        assert(r->vine && !overGrate(&t, 0) && !overGrate(&t, 1));
        blow(&t, 1);
        pushKey(&t, 0);
        assert(!!t.palace.opening == frame && r->spoiled == !frame);
    }
    for (int ice = 0; ice <= 1; ice++) {
        onRail(&t, true, SWORD, true);
        t.p.outfit = FEATHER_MAIL;
        if (ice)
            t.p.school = TUB_LESSON;
        blow(&t, 25);
        pushKey(&t, A);
        assert(!!r->chill == ice);
        blow(&t, 7);
        pushKey(&t, B | LEFT);
        blow(&t, 1);
        pushKey(&t, 0);
        assert(!overGrate(&t, 1) && !!r->spoiled == !ice && !t.palace.opening);
    }
    // The bell carries one distant blow. A failed approach cannot
    // leave a charge for a new attempt.
    for (int bell = 0; bell <= 1; bell++) {
        onRail(&t, true, SWORD, true);
        if (bell) {
            t.p.palace |= PLUMMET;
            t.p.watchfire |= BELL_KEPT;
        }
        blow(&t, 1);
        pushKey(&t, L);
        assert(t.palace.lesson.bell == bell);
        for (int n = 0; n < 31; n++)
            pushKey(&t, RIGHT);
        pushKey(&t, X);
        assert(r->broken == bell && !t.palace.lesson.bell);
        pushKey(&t, START);
        pushKey(&t, B);
        assert(t.page == PLAY && !t.save && validPractice(&t.p));
    }
    onRail(&t, true, SWORD, true);
    t.p.pets |= WALKIES;
    t.p.ashbank |= BAKER_RING;
    blow(&t, 35);
    assert(r->helper);
    defendAll(&t);
}

// Mixed solutions, a return to earn the optional star, a partial
// second sled and capped XP. A repeat can never change Malka's memory.
static void issueMarks(void) {
    Game t;
    afterBreakfast(&t, true, 0, false);
    t.p.watchfire = 0;
    assert(palaceVisit(&t, UPPER_RAIL) && t.page == PLAY && !t.save);
    assert(palaceVisit(&t, UPPER_CREW) && goal(&t)->site == UPPER_OUT);
    t.p.area = LOWER_GEAR;
    t.p.xp = MAX_XP - 2;
    unsigned ending = t.p.palace;
    for (int pass = 0; pass < 5; pass++) {
        bool high = pass == 1 || pass == 3;
        bool red = pass == 1 || pass == 4;
        int site = high ? (red ? UPPER_RAIL : UPPER_CREW) : (red ? LOWER_RAIL : LOWER_CREW);
        t.p.area = sites[site].area;
        t.save = 0;
        assert(!palaceVisit(&t, site));
        pushKey(&t, A);
        if (red)
            defendAll(&t);
        else {
            const char *path = pass == 0 ? "UURRRDRDD" : high ? "UURRURRDDDL" : "UURRRDURDDD";
            for (const char *p = path; *p; p++) {
                pushKey(&t, *p == 'U' ? UP : *p == 'R' ? RIGHT : *p == 'D' ? DOWN : LEFT);
                pushKey(&t, A);
            }
        }
        assert(t.palace.mode == WATCH_RESULT && t.palace.result == (pass == 0 ? 2 : 0));
        assert(t.p.xp == MAX_XP && t.p.gold == 61 && t.p.palace == ending);
        assert(t.palace.lesson.award == (pass != 2));
        assert(t.palace.lesson.star == (pass == 1 || pass == 2 || pass == 4));
        assert(completed(&t.p, Q_WATCHFIRE) == (pass != 0) && t.save && validPractice(&t.p));
        assert(!(t.p.watchfire & RESCUE_FIRST));
        pushKey(&t, B);
    }
    t.save = 0;
    t.p.area = UPPER_GEAR;
    unsigned kept = t.p.watchfire;
    assert((kept & FOUR_TRIALS) == FOUR_TRIALS);
    assert(!palaceVisit(&t, UPPER_RAIL));
    pushKey(&t, A);
    defendAll(&t);
    assert(!t.save && t.p.watchfire == kept && !t.palace.lesson.award && !t.palace.lesson.star);
    pushKey(&t, A);
    t.p.flags |= DEED;
    assert(knownDesign(&t.p, LIGHT_NEEDLE) && !knownDesign(&t.p, CRACKED_BELL));
    assert(!knownDesign(&t.p, ORCHARD_MODEL));
    t.p.palace |= PLUMMET;
    t.p.watchfire |= WINTER_FRAME | BELL_KEPT;
    assert(knownDesign(&t.p, CRACKED_BELL) && knownDesign(&t.p, ORCHARD_MODEL));
    assert(!palaceVisit(&t, UPPER_CREW));
    pushKey(&t, R);
    pushKey(&t, A);
    pushKey(&t, UP);
    pushKey(&t, A);
    unsigned trip = t.p.lastTrip;
    assert(trip == (THREAD_MODE | 4) && validPractice(&t.p));
    pushKey(&t, B);
    t.p.area = LOWER_GEAR;
    assert(!palaceVisit(&t, LOWER_CREW));
    pushKey(&t, A);
    pushKey(&t, RIGHT);
    pushKey(&t, A);
    assert(t.p.whiteTrip == 6 && t.p.lastTrip == trip);
    pushKey(&t, B);
    t.p.area = UPPER_GEAR;
    assert(!palaceVisit(&t, UPPER_CREW));
    pushKey(&t, R);
    pushKey(&t, A);
    assert(t.palace.lesson.sled.threaded && t.palace.lesson.sled.moves == 1);
    pushKey(&t, X);
    assert(!t.p.lastTrip && t.p.whiteTrip == 6 && t.palace.lesson.sled.threaded);
}

static void postRoad(void) {
    Game t;
    afterBreakfast(&t, false, 0, false);
    t.p.area = GREY_MILE;
    t.p.watchfire = ROAD_CLEAR;
    assert(greyVisit(&t, GHOST_KETTLE));
    assert(t.grey.thread == NEEDLE_SPAN && goal(&t)->site == BRAZIER);
    assert(strstr(hintFor(&t, Q_WATCHFIRE), "silver line"));
    followSpot(&t, LOW_SCREEN);
    assert(t.pin && goal(&t)->site == LOW_SCREEN && t.p.tracked == Q_WATCHFIRE);
    pinDirection(&t, 0);
    assert(goal(&t)->site == BRAZIER && t.save);
    t.save = 0; // The pin change requests a write. The gust and its shelter must not.
    // The same gust on and off the thread.
    t.p.x = -.415f;
    t.p.z = 1.25f;
    assert(!inShelter(t.p.x, t.p.z) && alongThread(&t, t.p.x, t.p.z));
    t.grey.wind = 242;
    greyStep(&t);
    assert(!t.grey.grace && t.p.z == 1.25f);
    t.p.x = 1.8f;
    t.grey.wind = 242;
    greyStep(&t);
    assert(t.grey.grace && t.p.z < 1.25f && !t.save);
    for (int i = 2; i < NEEDLE_SPAN; i++)
        greyStep(&t);
    assert(!t.grey.thread && goal(&t)->site == MILE_OUT && !t.save);
    assert(greyVisit(&t, GHOST_KETTLE) && greyVisit(&t, BRAZIER) && t.save);
    assert(goal(&t)->site == PELLEN && validPractice(&t.p));
    t.save = 0;
    assert(greyVisit(&t, PELLEN) && t.save && (t.p.watchfire & SOCKS_SENT));
    assert(goal(&t)->site == MILE_OUT);
    t.save = 0;
    assert(greyVisit(&t, BRAZIER) && greyVisit(&t, GHOST_KETTLE) && !t.save);
    assert(greyVisit(&t, BRAZIER) && t.grey.thread);
    assert(!greyVisit(&t, MILE_HATCH) && !t.grey.thread);
    assert(t.p.xp == 890 && t.p.gold == 61);
}

// Exercise the tray itself across gaps in either half, including the
// full case. These are display inputs. The two walks earn their own
// tools through the book, with and without the early keepsakes.
static void toolsAndNotes(void) {
    Game t;
    for (unsigned mask = 0; mask < (1u << KEEPS); mask++) {
        afterBreakfast(&t, false, SWORD, false);
        t.p.ledger = mask & (1u << GOLD_BAND) ? KEYSTONE : 0;
        t.p.firstFire = !!(mask & (1u << SNOW_SEAL));
        t.p.secondFire = !!(mask & (1u << LEAF_SEAL));
        t.p.skyInk = !!(mask & (1u << FOX_SEAL));
        t.p.palace |= PLUMMET;
        if (mask & (1u << SILVER_THREAD))
            t.p.watchfire |= ROAD_CLEAR;
        if (mask & (1u << RETURN_COIL))
            t.p.watchfire |= FORGE_CLEAR;
        if (mask & (1u << VAULT_NOTE))
            t.p.watchfire |= BELL_KEPT;
        if (mask & (1u << ORCHARD_GATE))
            t.p.watchfire |= GUARD_CLEAR | WINTER_FRAME;
        if (!validPractice(&t.p))
            continue;
        t.pin = SITE_PIN - PELLEN;
        t.p.tracked = Q_BELL;
        t.page = BOOK;
        t.bookTab = SKILLS;
        Save before = t.p;
        openKeepsakes(&t);
        if (!mask) {
            assert(t.page == BOOK && !keepsakes(&t.p));
            continue;
        }
        int first = t.row;
        for (int d = 0; d < 2; d++) {
            unsigned seen = 0;
            for (int i = 0; i < keepsakes(&t.p); i++) {
                assert(t.page == KEEPSAKES && t.row >= 0 && t.row < KEEPS);
                unsigned bit = 1u << t.row;
                assert((mask & bit) && !(seen & bit) && !t.hint);
                seen |= bit;
                if (t.row >= SILVER_THREAD) {
                    const char *story = keepsakeStory(&t);
                    keepsakeInput(&t, (Cmd){.hit = Y});
                    assert(t.hint && *story && *keepsakeStory(&t) &&
                           strcmp(story, keepsakeStory(&t)));
                    keepsakeInput(&t, (Cmd){.hit = Y});
                    assert(!t.hint && !strcmp(story, keepsakeStory(&t)));
                    keepsakeInput(&t, (Cmd){.hit = A});
                    assert(t.page == BOOK && t.row == Q_WATCHFIRE && t.bookTab == QUESTS &&
                           t.hint == !completed(&t.p, Q_WATCHFIRE));
                    t.bookTab = SKILLS;
                    openKeepsakes(&t);
                    for (int j = 0; j < i; j++)
                        keepsakeInput(&t, (Cmd){.hit = d ? LEFT : RIGHT});
                }
                keepsakeInput(&t, (Cmd){.hit = d ? LEFT : RIGHT});
            }
            assert(t.row == first && seen == mask);
        }
        keepsakeInput(&t, (Cmd){.hit = B});
        assert(t.page == BOOK && !t.hint && !t.spin && !t.save && t.pin == SITE_PIN - PELLEN);
        assert(!memcmp(&before, &t.p, sizeof before));
    }
    puts("PASS full and sparse cases both ways, reversible notes, current tracking and map pin");
}

void practiceChecks(void) {
    toolsAndNotes();
    fieldcraftChecks();
    everyRail();
    preparations();
    issueMarks();
    postRoad();
    puts("PASS two whole scores, all arms, four preparations, mixed marks, held routes and a paper "
         "courier");
}
