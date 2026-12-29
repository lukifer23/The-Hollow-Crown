#include "charge.h"

// One traveler asks at the board, another walks up with a different
// story selected. Either can leave the quay without losing the last landing.
static void sailAcross(bool first) {
    assert(g.page == BUTTON_PAGE && !listToRight(&g.tub));
    pauseSteps(27);
    if (!g.tub.again)
        mark(first ? "readyToGo" : "cupAndRug");
    press(A);
    assert(g.tub.mode == CAST_OFF && onActionFloor(&g));
    pauseSteps(ALL_ASHORE / 2 - g.tub.age);
    if (!g.tub.again)
        mark(first ? "halfway" : "secondCrossing");
    pauseSteps(ALL_ASHORE - g.tub.age);
    assert(g.page == BUTTON_PAGE && g.tub.mode == AT_FAR_BANK);
}
static void freshLook(void) {
    init(&g);
    press(A);
    press(A);
    strollTo(NOTICEBOARD);
    use(NOTICEBOARD);
    press(UP);
    assert(g.index.ids[g.index.cursor] == Q_LAST_CART);
    press(UP);
    assert(g.index.ids[g.index.cursor] == Q_BUTTON);
    mark("littleNotice");
    press(A);
    assert(g.page == MAP && g.p.tracked == Q_BUTTON && goal(&g)->site == BUTTON_TUB);
    press(B);
    assert(g.page == BOOK && g.row == Q_BUTTON);
    mark("theSurvey");
    press(B);
    assert(g.page == PLAY);
    seek(BUTTON_TUB, NULL);
    mark("byTheFlag");
}
void buttonWalk(bool old) {
    if (old) {
        assert(g.page == PLAY && g.p.area == WINDMERE && completed(&g.p, Q_ADDRESS));
        strollTo(WIND_BACK);
        use(WIND_BACK);
        strollTo(BUTTON_TUB);
        use(BUTTON_TUB);
        assert(g.page == PLAY && hasLead(&g.p, Q_BUTTON) && g.p.tracked == Q_ADDRESS);
        use(BUTTON_TUB);
        assert(g.page == BUTTON_PAGE);
        press(X);
        seek(BUTTON_TUB, NULL);
    } else
        freshLook();
    int xp = g.p.xp, coins = g.p.gold;
    assert(!g.p.picnic && g.p.tracked == Q_BUTTON && nearest(&g) == BUTTON_TUB);
    use(BUTTON_TUB);
    assert(g.page == BUTTON_PAGE && g.tub.mode == PLIMSOLLS_MAP);
    mark("tinyChart");
    press(A);
    pauseSteps(26);
    press(A);
    assert(g.tub.lean && !g.p.picnic);
    mark("lowSide");
    press(UP);
    assert(g.tub.guest == PICKLES && g.tub.pilot == CHIVE);
    if (!old) {
        press(A);
        pauseSteps(116);
        assert(g.tub.mode == CAST_OFF);
        press(B);
        assert(g.page == PLAY && !g.p.picnic && g.p.xp == xp);
        resumeTrip();
        seek(BUTTON_TUB, NULL);
        use(BUTTON_TUB);
        press(A);
        press(UP);
    }
    sailAcross(true);
    assert(g.p.picnic == 0x19 && g.p.xp == xp && !completed(&g.p, Q_BUTTON));
    mark("twoOnShore");
    press(B);
    resumeTrip();
    assert(g.p.tracked == Q_BUTTON && g.p.picnic == 0x19 && goal(&g)->site == BUTTON_TUB);
    seek(BUTTON_TUB, NULL);
    use(BUTTON_TUB);
    press(A);
    press(DOWN);
    assert(g.tub.pilot == SKEIN && g.tub.guest == TEACAKE);
    press(Y);
    pauseSteps(27);
    mark("littleHelp");
    press(RIGHT);
    if (!g.tub.wet)
        press(RIGHT);
    sailAcross(false);
    assert(g.p.picnic == 0x2f && completed(&g.p, Q_BUTTON) && g.p.xp == xp + 80);
    mark("theLongRug");
    press(A);
    assert(g.tub.mode == TEA_FOR_FIVE);
    mark("fivePlates");
    press(A);
    press(UP);
    sailAcross(true);
    press(B);
    assert(g.page == PLAY && g.p.picnic == 0x2f && g.p.xp == xp + 80 && g.p.gold == coins);
    resumeTrip();
    assert(g.p.picnic == 0x2f && g.p.xp == xp + 80 && g.p.gold == coins &&
           completed(&g.p, Q_BUTTON));
    look(TUB_X, TUB_Z, .26f);
    mark("picnic");
}
