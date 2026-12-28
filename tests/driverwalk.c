#include "charge.h"
#include "conversations.h"
#include "memories.h"
#include <stdio.h>

// Fold a paper boat, put it aboard, and choose whether to wear
// the name. The older traveler can pack two straight from experience.
static void twoAbout(void) {
    press(LEFT);
    press(A);
    assert(g.escort.mode == CART_LEAVES && g.escort.skill == BLADES);
    mark("sixSpokes");
    press(A);
    mark("looseThread");
    press(RIGHT);
    press(A);
    assert(g.escort.message == CART_RETRY && !g.escort.exercise);
    mark("knifeHint");
    press(LEFT);
    press(A);
    assert(g.escort.exercise == 1);
    press(LEFT);
    press(A);
    assert(g.escort.mode == CART_LEARNED && riderTaught(&g.p, BLADES));
    mark("aPaperBoat");
    press(X);
    assert(cartReady(&g.p, BLADES));
    press(Y);
    press(RIGHT);
    mark("wornOrNot");
    press(B);
    assert(!distinction(&g.p));
    press(Y);
    press(RIGHT);
    press(A);
    assert(distinction(&g.p) == BLADES + 1);
    press(B);
    press(RIGHT);
}

static void dryFeet(int leg, bool show) {
    static const int lane[][5] = {{0, 1, 2}, {2, 2, 1, 0}, {0, 1, 2, 1, 0}};
    Escort *e = &g.escort;
    if (show && !leg) {
        mark("aDryCrossing");
        press(Y);
        assert(e->moving);
        pauseSteps(40);
        assert(e->spent == (1u << BLADES) && !e->hurts);
        mark("aCutSnare");
        press(B);
        assert(!e->spent && !e->turn && !e->hurts);
    }
    for (int j = 0; j < leg + 3; ++j) {
        assert(e->turn == j && !e->moving);
        for (int k = 0; k < 2 && e->lane != lane[leg][j]; ++k) {
            press(e->lane < lane[leg][j] ? RIGHT : LEFT);
            pauseSteps(9);
        }
        assert(e->lane == lane[leg][j]);
        if (leg == 2 && !j)
            mark("yardBend");
        press(A);
        pauseSteps(15);
        if (leg == 1 && j == 1)
            mark("soupHalfway");
        pauseSteps(26);
    }
}

static void paddedOar(int leg, int skill, bool both) {
    Escort *e = &g.escort;
    if (both) {
        assert(watchSkill(&g.p, 0) == BLADES && watchSkill(&g.p, 1) == SORCERY);
        press(R);
        assert(e->active == 1);
    }
    for (int j = 0; j < 2400 && e->mode == CART_WALK; ++j) {
        if (leg == 2 && !e->turn && e->age == 15) {
            if (e->phase == LOWER_OAR)
                mark("catchOar");
            if (e->phase == FALSE_STEP)
                mark("noTurnYet");
            if (e->phase == SWEEP_STEP)
                mark("nextEnd");
            if (e->phase == REPLY_STEP)
                mark("cartReply");
        }
        Cmd c = {0};
        if (both && e->active && (e->spent & (1u << SORCERY))) {
            if (!leg)
                mark("coldTurn");
            c.hit = R;
        } else if (both && e->active && boatWindow(&g, SORCERY) && e->age >= 9)
            c.hit = Y;
        else if (skill >= 0 && boatWindow(&g, skill))
            c.hit = Y;
        else if (e->phase == LOWER_OAR && e->age + 6 >= e->length)
            c.held = L;
        else if (e->phase == REPLY_STEP && !e->strike && e->lane == e->side && !e->moving)
            c.hit = X;
        else if (e->age >= 9 && e->phase != FALSE_STEP && e->phase != SALUTE_STEP &&
                 !e->moving && e->side != e->lane)
            c.hit = e->side < e->lane ? LEFT : RIGHT;
        c.held |= c.hit;
        cmd(c);
    }
    assert(e->connects == watchTurns(leg));
    if (skill >= 0)
        assert(e->spent & (1u << skill));
    if (both)
        assert(e->spent == ((1u << BLADES) | (1u << SORCERY)));
}

void driverWalk(bool old) {
    if (old)
        ringFor(MAP_BELLBOUGH);
    assert(yardOpen(&g.p) && !g.p.convoy && g.p.area == BELLBOUGH);
    int before = g.p.xp;
    press(SELECT);
    press(SPRINT);
    assert(g.index.leads && g.page == CONTENTS);
    for (int k = 0; k < g.index.count && g.index.ids[g.index.cursor] != Q_DRIVER; ++k)
        press(UP);
    assert(g.index.ids[g.index.cursor] == Q_DRIVER);
    mark("oneBowlShort");
    press(X);
    assert(hasLead(&g.p, Q_DRIVER) && g.p.tracked == Q_DRIVER && goal(&g)->site == HOLD_DOOR);
    strollTo(HOLD_DOOR);
    use(HOLD_DOOR);
    assert(g.p.area == OWLHOLD && goal(&g)->site == YARD_GATE);
    strollTo(YARD_GATE);
    use(YARD_GATE);
    if (!old) {
        assert(g.page == YARD_PAGE && g.yard.mode == YARD_WELCOME);
        press(A);
    }
    assert(g.page == PLAY && g.p.area == DRILL_YARD);
    assert(g.p.tracked == Q_DRIVER && goal(&g)->site == SOUP_CART);
    pauseSteps(30);
    mark("owlThreshold");
    assert(nearest(&g) < 0);
    strollTo(SOUP_CART);
    pauseSteps(15);
    mark("onTwoWheels");
    use(SOUP_CART);
    Escort *e = &g.escort;
    assert(g.page == ESCORT_PAGE && e->mode == CART_WELCOME);
    assert(laterBegun(&g.p, Q_DRIVER) && !hasPage(activeLeads(&g.p), Q_DRIVER));
    mark("extraBowl");
    press(A);
    if (!old)
        twoAbout();
    else {
        press(LEFT);
        press(A);
        assert(trainedFor(&g.p, BLADES) && trainedFor(&g.p, SORCERY));
        press(X);
        press(DOWN);
        press(DOWN);
        press(X);
        assert(cartReady(&g.p, BLADES) && cartReady(&g.p, SORCERY));
        mark("twoByRight");
        press(B);
        press(RIGHT);
    }
    for (int k = 0; k < 3; ++k) {
        assert(g.page == ESCORT_PAGE && e->mode == CART_BOARD && !e->choice && e->leg == k);
        if (k == 0)
            mark("whichJourney");
        if (old) {
            press(RIGHT);
            if (k == 0)
                mark("guardDuty");
        }
        press(A);
        assert(e->mode == CART_RULES);
        if (!k)
            mark(old ? "oarLesson" : "quiltLesson");
        press(A);
        assert(e->mode == CART_WALK);
        if (old)
            paddedOar(k, BLADES, false);
        else
            dryFeet(k, true);
        assert(e->mode == CART_RESULT && e->won && e->clean && e->first && e->award == 30);
        assert(g.p.xp == before + 30 * (k + 1));
        if (!k) {
            mark("firstStamp");
            press(B);
            press(B);
            unsigned flags = g.p.convoy;
            resumeTrip();
            assert(g.p.convoy == flags && g.p.tracked == Q_DRIVER && goal(&g)->site == SOUP_CART);
            strollTo(SOUP_CART);
            use(SOUP_CART);
        } else
            press(A);
    }
    assert(watchStop(g.p.convoy) == 3 && !completed(&g.p, Q_DRIVER));
    mark("threeWheels");
    press(B);
    assert(g.page == PLAY && g.p.tracked == Q_DRIVER && goal(&g)->site == DRILL_OUT);
    strollTo(DRILL_OUT);
    use(DRILL_OUT);
    assert(g.p.area == OWLHOLD && goal(&g)->site == HOLD_STOVE);
    assert(nearest(&g) < 0);
    pauseSteps(18);
    mark("towardSoup");
    strollTo(HOLD_STOVE);
    pauseSteps(25);
    mark("lastPersonIn");
    assert(!strcmp(liveSite(&g, HOLD_STOVE).name, "Set out the spare bowl"));
    press(A);
    assert(g.page == TALK && g.p.xp == before + 170 && completed(&g.p, Q_DRIVER));
    mark("forWhoeverDrove");
    press(A);
    pauseSteps(33);
    mark("byTheStove");
    assert(!strcmp(liveSite(&g, HOLD_STOVE).name, "Have some soup"));
    use(HOLD_STOVE);
    assert(g.p.xp == before + 170 && watchTrust(&g.p) == 3);
    resumeTrip();
    assert(valid(&g.p) && completed(&g.p, Q_DRIVER));
    puts("PASS Driver's Supper, west door, a cup from Dot, reload and second helping");
}

// The soup is already served. Come back on guard, lose the first run,
// learn a second trick away from the cart and apply both in one turn.
// The bowl and the original peaceful telling must stay exactly as earned.
void scullWalk(void) {
    unsigned first = g.p.convoy;
    int xp = g.p.xp;
    strollTo(YARD_GATE);
    use(YARD_GATE);
    strollTo(SOUP_CART);
    use(SOUP_CART);
    Escort *e = &g.escort;
    assert(e->mode == CART_BOARD && watchTrust(&g.p) == 3);
    press(RIGHT);
    press(A);
    press(A);
    assert(e->mode == CART_WALK && e->armed);
    for (int j = 0; j < 1500 && e->mode == CART_WALK; ++j)
        cmd((Cmd){0});
    assert(e->mode == CART_RESULT && !e->won && e->hurts == 3 && g.p.convoy == first);
    mark("soupSpilt");
    press(A);
    assert(e->mode == CART_WALK && !e->turn && !e->hurts);
    press(START);
    assert(e->mode == CART_REST);
    mark("oarRest");
    press(B);
    press(B);
    resumeTrip();
    assert(g.page == PLAY && g.p.convoy == first && g.p.xp == xp);
    press(START);
    press(SPRINT);
    press(R);
    press(R);
    press(DOWN);
    press(DOWN);
    assert(g.page == PORTRAIT_PAGE && g.portrait.tab == PORTRAIT_SKILLS);
    mark("fromTheCoat");
    press(SPRINT);
    assert(g.page == ESCORT_PAGE && e->mode == CART_LEAVES && e->skill == SORCERY);
    press(A);
    press(LEFT);
    press(A);
    press(RIGHT);
    press(A);
    assert(e->mode == CART_LEARNED);
    press(X);
    assert(cartReady(&g.p, SORCERY));
    press(Y);
    press(LEFT);
    press(LEFT);
    assert(e->title == DRIVER_TITLE);
    press(A);
    press(B);
    assert(g.page == PORTRAIT_PAGE && g.portrait.tab == PORTRAIT_SKILLS);
    press(L);
    press(L);
    mark("keepACup");
    press(B);
    press(B);
    assert(g.page == PLAY && g.p.tracked == Q_DRIVER && distinction(&g.p) == DRIVER_TITLE);
    strollTo(SOUP_CART);
    use(SOUP_CART);
    for (int k = 0; k < 3; ++k) {
        for (int j = 0; j < k; ++j)
            press(DOWN);
        assert(e->leg == k && !e->choice);
        press(RIGHT);
        press(A);
        if (!k)
            mark("twoWaysBack");
        press(A);
        if (!k)
            mark("firstOar");
        paddedOar(k, BLADES, true);
        assert(e->won && e->clean && !e->first && !e->award && e->claimed);
        if (k == 2)
            mark("secondCourse");
        press(A);
    }
    mark("sixStars");
    press(B);
    strollTo(DRILL_OUT);
    use(DRILL_OUT);
    strollTo(HOLD_STOVE);
    assert(!(g.p.convoy & FINISHED_ON_GUARD));
    use(HOLD_STOVE);
    assert(g.p.xp == xp && g.p.hp == 100);
    strollTo(HOLD_OUT);
    use(HOLD_OUT);
    ringFor(MAP_VALE);
    visitReader(SMITH, "findTheForge");
    assert(nearest(&g) == SMITH);
    mark("atHerSide");
    press(L | A);
    assert(g.stories.mode == ASK);
    press(R);
    for (int k = 0; k < questionCount(&g) && !strstr(questionAt(&g, g.stories.topic).question, "scarf"); ++k)
        press(DOWN);
    assert(g.stories.mode == QUESTIONS && strstr(questionAt(&g, g.stories.topic).question, "scarf"));
    mark("tallaLesson");
    press(A);
    assert(g.stories.mode == ANSWERING && strstr(g.msg, "rim"));
    mark("steelAndWool");
    press(A);
    press(A);
    assert(strstr(g.msg, "knitting"));
    mark("woolOnWheels");
    press(B);
    resumeTrip();
    assert(g.p.xp == xp && !g.p.weapon && metBefore(&g.p, SMITH));
    puts("PASS a spill, pause, portrait, two boats, six stars, preserved first delivery and Talla's scarf");
}
