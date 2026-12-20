#include "pilot.h"
#include "conversations.h"
#include "memories.h"

static void greet(int id, const char *name) {
    Site s = liveSite(&g, id);
    look(s.x, s.z, .122f);
    pauseSteps(15);
    if (g.target != id)
        seek(id, NULL);
    press(A);
    assert(g.dialog == id && g.page == TALK && metBefore(&g.p, id));
    pauseSteps(46);
    if (name)
        mark(name);
}

static void topic(const char *contains, const char *frame) {
    press(R);
    assert(g.stories.mode == QUESTIONS);
    int n = questionCount(&g);
    for (int i = 0; i < n && !strstr(questionAt(&g, g.stories.topic).question, contains); ++i)
        press(DOWN);
    assert(strstr(questionAt(&g, g.stories.topic).question, contains));
    press(A);
    pauseSteps(59);
    assert(g.stories.mode == ANSWERING);
    if (frame)
        mark(frame);
    press(A);
}

static void remember(int who, const char *frame) {
    press(X);
    assert(g.stories.reader == memoryIndex(who) && g.stories.mode == ASK);
    press(A);
    assert(g.stories.mode == QUOTE);
    press(A);
    press(A);
    pauseSteps(52);
    if (frame)
        mark(frame);
    press(X);
    assert(patchSide(&g.p, memoryIndex(who)));
    press(B);
    assert(g.page == PLAY);
}

static void light(int site, const char *name, bool reload) {
    int level = g.p.lamps;
    assert(g.page == PLAY && nearest(&g) == site && goal(&g)->site == site);
    look(sites[site].x, sites[site].z, .094f);
    if (reload) {
        press(A);
        pauseSteps(10);
        assert(g.tern.call > 0 && g.p.lamps == level);
        resumeTrip();
        assert(g.p.lamps == level && g.tern.call == 0 && g.tern.distance < 1);
    }
    press(A);
    assert(g.tern.call && g.page == PLAY);
    int i = 0;
    while (g.p.lamps == level && ++i < 560) {
        cmd((Cmd){0});
        if (g.tern.call == 23 && site == REED_BEACON)
            mark("firstSpark");
        if (g.tern.call == 55 && site == KITE_BEACON)
            mark("highNote");
        if (g.tern.call == 63 && site == LOFT_BEACON)
            mark("plume");
    }
    assert(i < 560 && g.p.lamps == level + 1 && valid(&g.p));
    pauseSteps(6);
    if (name)
        mark(name);
    int xp = g.p.xp;
    use(site);
    assert(g.page == PLAY && g.p.xp == xp && g.p.lamps == level + 1);
}

static void pourTea(bool returning) {
    if (g.p.z > -595)
        stroll(53, -601, SPRINT);
    stroll(48.5f, -604, 0);
    assert(nearbyPlace(&g) == LAMP_LOFT);
    press(A);
    if (g.page == TALK)
        press(Y);
    assert(g.page == WAYSIDE && g.inspected == LAMP_LOFT);
    mark("loftWait");
    press(Y);
    assert(g.page == TALK && g.stories.mode == SALT_TEA && coastalTea(&g));
    int time = g.p.clock;
    for (int k = 0; k < 4; k++) {
        pauseSteps(68);
        assert(g.dialog == (k % 2 ? BESS : KIT));
        if (!k)
            mark("littleCloud");
        if (k == 1)
            mark("saltSteps");
        if (k == 2)
            mark("theLeap");
        if (k == 3) {
            assert(strstr(g.msg, returning ? "Two shoes" : "hand behind"));
            mark(returning ? "walkHome" : "noHands");
        }
        press(A);
    }
    assert(teaChoice(&g));
    mark("shelfPaint");
    press(RIGHT);
    press(A);
    assert(g.p.teaSet == CUP_STARS && g.p.clock == time);
    pauseSteps(37);
    mark("extraPoint");
    press(B);
    resumeTrip();
    assert(g.p.teaSet == CUP_STARS);
    stroll(52, -606.5f, 0);
    assert(g.target == BESS || g.target == KIT);
    press(A);
    assert(canTakeTea(&g));
    press(Y);
    assert(strstr(g.msg, "chip"));
    for (int i = 0; i < 4; i++)
        press(A);
    assert(teaChoice(&g));
    press(LEFT);
    press(B);
    assert(g.p.teaSet == CUP_STARS && g.page == PLAY);
    press(A);
    press(Y);
    assert(g.stories.mode == SALT_TEA);
    for (int i = 0; i < 4; i++)
        press(A);
    press(LEFT);
    press(A);
    press(A);
    press(A);
    assert(g.page == PLAY && g.p.teaSet == CUP_SUN);
    resumeTrip();
    assert(g.p.teaSet == CUP_SUN);
    look(52.1f, -608, .134f);
    press(SELECT);
    press(A);
    press(Y);
    press(UP);
    assert(g.peopleChart && residentAt(&g.p, g.row) == KIT);
    mark("teaTime");
    press(B);
    press(B);
    press(B);
    assert(g.page == PLAY);
    stroll(52.2f, -603.6f, 0);
    look(52.1f, -608, .126f);
    pauseSteps(59);
    mark("teaCoast");
}
void ternWalk(bool returning) {
    int xp = 0;
    if (!returning) {
        init(&g);
        pauseSteps(25);
        press(A);
        press(RIGHT);
        press(A);
        walkToPass();
        stroll(-10.6f, -492, 0);
        look(-7.9f, -495.7f, .024f);
        pauseSteps(36);
        mark("warmFeet");
        stroll(-9.5f, -494.17f, 0);
        assert(!g.p.lamps && g.target == SALT_ROOST && !g.p.line);
    } else {
        xp = g.p.xp;
        assert((g.p.line & WIRE_LETTER) && !metWriter(&g.p));
        visitReader(BESS, "saltVoices");
        greet(BESS, "letterOnTheSill");
        topic("letter", "aShout");
        assert(metWriter(&g.p) && strstr(chapter(&g.p, Q_CABLE)->story, "jam"));
        topic("inside", "beaks");
        topic("Dad", "bothShoes");
        press(B);
        resumeTrip();
        visitReader(KIT, NULL);
        greet(KIT, NULL);
        topic("bell from", "buckets");
        topic("fog", "saltSpill");
        press(B);
        assert(g.p.lamps == LAMP_RUMOR);
        press(SELECT);
        for (int i = 0; i < QUEST_COUNT && g.row != Q_TERN; i++)
            press(DOWN);
        assert(g.row == Q_TERN);
        press(X);
        seek(SALT_ROOST, NULL);
    }
    press(A);
    assert(g.page == TALK && g.dialog == SALT_ROOST);
    mark("brassTag");
    press(A);
    assert(g.p.lamps == TERN_SENT && g.p.tracked == Q_TERN);
    if (!returning) {
        pauseSteps(188);
        assert(!g.tern.waiting && dist(g.p.x - g.tern.at.x, g.p.z - g.tern.at.z) < 13);
        press(SELECT);
        assert(g.row == Q_TERN);
        mark("followBird");
        press(B);
    }
    approach(REED_BEACON, 21, "betweenHills");
    seek(REED_BEACON, NULL);
    light(REED_BEACON, "reedGold", !returning);
    approach(KITE_BEACON, 26, "lowOverReeds");
    seek(KITE_BEACON, NULL);
    light(KITE_BEACON, "twoFins", false);
    approach(LOFT_BEACON, 49, "towardCourt");
    approach(LOFT_BEACON, 19, "runHome");
    seek(LOFT_BEACON, NULL);
    light(LOFT_BEACON, "threeLights", false);
    resumeTrip();
    assert(g.p.lamps == LOFT_LIT && g.p.xp == xp && g.tern.leg == 3);
    seek(BESS, "findBess");
    greet(BESS, "lampMaker");
    assert(g.p.lamps == LAMPS_KEPT && completed(&g.p, Q_TERN));
    if (!returning) {
        press(R);
        assert(questionCount(&g) == 1 && !metWriter(&g.p));
        mark("noSpoiler");
        remember(BESS, "rainbow");
        visitReader(KIT, "runnerPatch");
        greet(KIT, "saltRunner");
        topic("losing salt", "fullSack");
        remember(KIT, "kitBoots");
        assert(townSize(&g.p) >= 13);
    } else {
        press(B);
        assert(metWriter(&g.p));
        press(SELECT);
        press(SHOT);
        assert(g.page == CONTENTS && g.index.totals[LIST_DONE] == Q_POTS &&
               strstr(loosePage(&g.p), "teapot"));
        mark("allTwentyFour");
        press(B);
        press(X);
        assert(g.page == BOOK && g.hint == 2 && strstr(loosePage(&g.p), "teapot"));
        mark("sideways");
        press(B);
    }
    resumeTrip();
    assert(g.p.lamps == LAMPS_KEPT && g.p.xp == xp + 25 && metBefore(&g.p, BESS) &&
           metBefore(&g.p, KIT));
    visitReader(BESS, NULL);
    greet(BESS, "visitLoft");
    press(B);
    assert(g.p.xp == xp + 25);
    resumeTrip();
    pourTea(returning);
    assert(g.p.xp == xp + 28 && g.p.teaSet == CUP_SUN);
    press(START);
    press(DOWN);
    press(Y);
    assert(g.page == RECAP && recapCount(&g.p) == (returning ? 12 : 2));
    press(LEFT);
    assert(storyCard(&g.p, g.row).quest == Q_TERN);
    mark("coastPrint");
    if (returning) {
        press(LEFT);
        assert(strstr(storyCard(&g.p, g.row).memory, "shoes"));
        mark("letterPrint");
        press(LEFT);
        mark("mealPrint");
    }
    press(B);
    press(B);
    assert(g.page == PLAY);
    printf("PASS Salt lamp relay, returning=%d, last light saved and no duplicate keepsake\n",
           returning);
}

void talkAboutCups(void) {
    // The history of the cracked cup and its link to the fort is
    // local news. The traveler has to carry it between the two.
    const int who[] = {BESS, KIT, BESS, BESS};
    const char *const prompt[] = {"Whose mugs", "Did Tarn", "Where does Tarn", "Where does Tarn"};
    const char *const scene[] = {"weddingGold", "snails", "farGlass", "fiveSuns"};
    for (int i = 0; i < 4; i++) {
        visitReader(who[i], NULL);
        greet(who[i], NULL);
        topic(prompt[i], scene[i]);
        assert(g.stories.mode == QUESTIONS);
        assert(questionAt(&g, g.stories.topic).heard);
        press(B);
        if (g.page == TALK)
            press(B);
        assert(g.page == PLAY);
        resumeTrip();
    }
    assert(valid(&g.p));
}
void ternHistory(bool after) {
    init(&g);
    assert(g.slotState[0] == SLOT_READY);
    cmd((Cmd){.held = A, .hit = A});
    Save *p = &g.p;
    assert(g.page == PLAY && valid(p) && !p->lamps && !p->teaSet && !metBefore(p, KIT) &&
           !metBefore(p, BESS) && !metWriter(p) && journalRow(p, Q_TERN) < 0);
    if (p->line) {
        assert(p->line == WIRE_ALL && p->xp == 1327 && p->gold == 191 && p->woven &&
               p->breakfast == TABLE_DOOR && finishedStories(p) == (1u << Q_TERN) - 1);
        assert(strstr(loosePage(p), "feather"));
        assert(strstr(storyCard(p, recapCount(p) - 1).question, "lamps"));
    } else {
        assert(!p->xp && !p->flags && p->flagsOnMap[0].set && p->flagsOnMap[0].x == 45 &&
               p->flagsOnMap[0].z == -592);
    }
    if (!after)
        assert(writeSave(0, p));
    else {
        resumeTrip();
        assert(valid(p) && !p->lamps && !p->teaSet && !metWriter(p));
    }
}

void ternChecks(void) {
    // Unit tests start directly on the road. The two controller traces get
    // there on foot and earn each conversation, light and reward in play.
    Game t = {0};
    for (int leg = 0; leg < 3; leg++) {
        const Site *s = sites + REED_BEACON + leg;
        Save seed = {
            .hp = 100, .x = s->x, .z = s->z + .63f, .lamps = TERN_SENT + leg, .tracked = Q_TERN};
        resume(&t, seed);
        assert(nearest(&t) == REED_BEACON + leg);
        step(&t, (Cmd){.hit = A});
        assert(t.tern.call);
        int wait = 0;
        while (!t.tern.waiting && wait++ < 500) {
            Point old = t.tern.at;
            step(&t, (Cmd){0});
            assert(dist(t.tern.at.x - old.x, t.tern.at.z - old.z) < .201f);
            assert(t.tern.height >= TERN_REST - .001f && t.tern.height < TERN_REST + 1.2f);
            assert(valid(&t.p) && t.p.lamps == seed.lamps);
        }
        assert(wait < 500);
        // Leave during the note and try again. The bird waits at this
        // post but progress only records the last completed duet.
        t.p.x += 4;
        step(&t, (Cmd){0});
        assert(!t.tern.call && t.p.lamps == seed.lamps);
        t.p = seed;
        step(&t, (Cmd){.hit = A});
        for (int i = 0; i < 105; i++)
            step(&t, (Cmd){0});
        assert(t.p.lamps == seed.lamps + 1 && valid(&t.p));
        resume(&t, t.p);
        assert(!t.tern.call && t.tern.leg == leg + 1 && !t.p.xp);
    }
    // A traveler can go to tea without ever meeting Brass.
    for (int tick = 0; tick < DAY_TICKS; tick += MINUTE_TICKS * 15) {
        resume(&t, (Save){.hp = 100, .x = 48.5f, .z = -604, .clock = tick});
        assert(nearbyPlace(&t) == LAMP_LOFT);
        readPlace(&t, LAMP_LOFT);
        waitForTea(&t);
        assert(coastalTea(&t) && t.stories.mode == SALT_TEA);
        if (tick == 0) {
            teaInput(&t, B);
            assert(t.page == PLAY && !t.p.teaSet);
            readPlace(&t, LAMP_LOFT);
            waitForTea(&t);
        }
        for (int i = 0; i < 5; i++)
            teaInput(&t, A);
        assert(t.p.teaSet == CUP_SUN && !t.p.lamps && valid(&t.p));
    }
    puts("PASS all three interrupted lamp calls and unaccompanied tea at 96 arrival times");
}
