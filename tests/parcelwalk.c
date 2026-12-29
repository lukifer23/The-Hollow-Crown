#include "charge.h"

// After reading either label, follow only the current needle to the next
// action. The expected site checks the answer. It never steers the sticks.
static void findParcel(int site) {
    for (int n = 0; n < 4; ++n) {
        const Task *t = goal(&g);
        assert(t && t->site >= 0 && g.p.tracked == Q_ADDRESS && !g.pin);
        int step = t->site;
        if (step != site && step != WEST_ROAD && step != WIND_BACK && step != EAST_ROAD && step != FALLS_BACK) {
            fprintf(stderr, "Off the road, want %d, got %s at %d\n", site, t->goal, step);
            assert(0);
        }
        seek(step, NULL);
        assert(nearest(&g) == step && g.target == step);
        if (step == site)
            return;
        use(step);
    }
    assert(0);
}

static void stopAt(int site, int mode) {
    assert(g.page == PLAY && nearest(&g) == site);
    press(A);
    if (g.page != PARCEL_PAGE || g.parcel.mode != mode)
        fprintf(stderr,"At %d page %d not %d, mode %d not %d\n",site,g.page,PARCEL_PAGE,g.parcel.mode,mode);
    assert(g.page == PARCEL_PAGE && g.parcel.mode == mode);
}

static void seeBench(const char *frame) {
    // Step back from the end of the press to see the face and receipts.
    stroll(3.39f, -3.87f, 0);
    look(3.39f, -1.11f, .2f);
    mark(frame);
}

static void setType(void) {
    findParcel(PRESS_CASE);
    mark("atThePress");
    if (!(g.p.parcels & INN_FIRST)) {
        seeBench("emptyBench");
        findParcel(PRESS_CASE);
    }
    stopAt(PRESS_CASE, PLATE_FIT);
    mark("oldAddress");
    int before = g.p.xp;
    press(A);
    mark("wrongCut");
    assert(g.parcel.message == BAD_CUT && g.p.xp == before);
    press(Y);
    mark("readTheCuts");
    press(LEFT);
    press(B);
    assert(!(g.p.parcels & NEW_PLATE) && g.page == PLAY);
    stopAt(PRESS_CASE, PLATE_FIT);
    press(LEFT);
    press(DOWN);
    press(RIGHT);
    press(DOWN);
    press(LEFT);
    mark("newAddresses");
    press(A);
    assert(g.parcel.mode == READ_RECEIPT && g.p.xp == before + 30);
    mark("underTheInk");
    press(A);
    resumeTrip();
    assert(g.p.parcels & NEW_PLATE);
}

// Find the slot even if the crate defaults to a different local customer.
static void pickRow(int row) {
    assert(g.page == PARCEL_PAGE && g.parcel.mode == ORDER_BOOK);
    for (int i = 0; i < BUSINESSES && g.parcel.row != row; i++)
        press(UP);
    assert(g.parcel.row == row);
}

static void sendLoad(int site, int row) {
    stopAt(site, ORDER_BOOK);
    pickRow(row);
    mark("firstOrder");
    const WorkOrder *o = orderFor(&g.p, row);
    int have = stock(&g.p, o->need), gold = g.p.gold;
    unsigned saved = g.p.parcels;
    assert(have >= o->units && !orderProblem(&g.p, row));
    press(A);
    assert(g.parcel.mode == ORDER_CONFIRM);
    mark("readThePrice");
    press(B);
    assert(g.p.gold == gold && stock(&g.p, o->need) == have && g.p.parcels == saved);
    press(A);
    press(A);
    assert(g.p.gold == gold + o->pay && stock(&g.p, o->need) == have - o->units);
    assert(g.parcel.mode == READ_RECEIPT && g.p.parcels == (saved | (TRADE_SENT << row)));
    mark("paidInFull");
    press(A);
    mark(business(&g.p, row).owned ? "returningPartner" : "returnTrip");
    int price = returnPrice(&g.p, row);
    press(A);
    if (g.p.gold < price) {
        assert(g.parcel.mode == ORDER_BOOK && g.notice);
        mark("keptAside");
    } else {
        int before = stock(&g.p, o->back);
        assert(g.parcel.mode == RETURN_CONFIRM);
        mark("buyOneParcel");
        press(B);
        assert(g.p.gold == gold + o->pay && stock(&g.p, o->back) == before);
        press(A);
        press(A);
        assert(g.p.gold == gold + o->pay - price && stock(&g.p, o->back) == before + 1);
        assert(g.p.parcels & (RETURN_BOUGHT << row));
        mark("sentHome");
        press(A);
        press(A);
        assert(g.parcel.mode == ORDER_BOOK && g.notice && stock(&g.p, o->back) == before + 1);
        mark("bothReceipts");
    }
    press(B);
    int coins = g.p.gold;
    unsigned receipts = g.p.parcels;
    resumeTrip();
    assert(g.p.gold == coins && g.p.parcels == receipts && stock(&g.p, o->need) == have - o->units);
}

void parcelWalk(bool old, bool inn) {
    if (old) {
        strollTo(HOLD_OUT);
        use(HOLD_OUT);
        ringFor(MAP_VALE);
    } else {
        init(&g);
        press(A);
        press(A);
        if (inn) {
            strollTo(FISH);
            landFish();
            assert(g.p.fish == 1);
        }
    }
    assert(g.page == PLAY && g.p.area == FIELD && !g.p.parcels && !hasLead(&g.p, Q_ADDRESS));
    const int glass = g.p.glass;
    int xp = g.p.xp, gold = g.p.gold, first = inn ? INN_CASE : ORCHARD_CASE;
    int other = inn ? ORCHARD_CASE : INN_CASE;
    strollTo(inn ? EAST_ROAD : WEST_ROAD);
    use(inn ? EAST_ROAD : WEST_ROAD);
    strollTo(first);
    mark("crateByRoad");
    stopAt(first, LABEL_COPY);
    mark("firstString");
    press(B);
    assert(g.page == PLAY && !g.p.parcels && g.p.xp == xp);
    stopAt(first, LABEL_COPY);
    press(A);
    assert(g.parcel.mode == READ_RECEIPT);
    mark("copiedString");
    press(X);
    assert(g.page == PLAY && g.p.tracked == Q_ADDRESS && g.p.parcels == (inn ? INN_FIRST | INN_LABEL : BEE_LABEL));
    resumeTrip();
    findParcel(other);
    mark("otherCrate");
    stopAt(other, LABEL_COPY);
    mark("underTheKnot");
    press(A);
    mark("bothStrings");
    press(B);
    if (!old && !inn) {
        assert(g.p.area == BELLWATER && !g.p.glass);
        strollTo(GLASS_BANK);
        use(GLASS_BANK);
        assert(g.p.glass == 1 && g.p.tracked == Q_ADDRESS);
        mark("glassForThePress");
    }
    setType();
    assert(g.p.xp == xp + 30 && g.p.gold == gold);
    findParcel(first);
    mark("straightHome");
    stopAt(first, DELIVERY_FIT);
    mark("newFittings");
    press(A);
    assert(!completed(&g.p, Q_ADDRESS) && g.p.xp == xp + 55);
    mark("hungUp");
    press(A);
    resumeTrip();
    findParcel(other);
    stopAt(other, DELIVERY_FIT);
    press(A);
    assert(completed(&g.p, Q_ADDRESS) && g.p.xp == xp + 120 && g.p.gold == gold);
    mark("supperForSix");
    press(A);
    pauseSteps(20);
    mark("lastFitting");
    assert(sideOpen(&g.p, SIDE_ORDERS) && !sideDone(&g.p, SIDE_ORDERS));
    if (old) {
        assert(g.p.glass == glass && glass > 0 && !g.p.tea);
        assert(g.p.partnership && completed(&g.p, Q_TRESTLE));
        assert(returnPrice(&g.p, WAGON_TRADE) == 6);
    }
    sendLoad(other, !old && inn ? INN_TRADE : WAGON_TRADE);
    assert(sideDone(&g.p, SIDE_ORDERS) && !sideOpen(&g.p, SIDE_ORDERS));
    press(SELECT);
    if (g.page != BOOK)
        press(SELECT);
    while (g.bookTab != PACK)
        press(R);
    press(SPRINT);
    assert(g.page == MONEY);
    mark("moneyAndGoods");
    press(X);
    pickRow(old ? FIRST_SHOP : inn ? INN_TRADE : WAGON_TRADE);
    mark("awayFromThePress");
    if (inn) {
        press(B);
        assert(g.page == MONEY && !g.pin);
        press(B);
        press(B);
        assert(g.page == PLAY);
    } else {
        press(A);
        assert(g.page == PLAY && spotPin(&g) == PRESS_CASE && goal(&g)->site == FALLS_BACK);
        resumeTrip();
        assert(spotPin(&g) == PRESS_CASE && goal(&g)->site == FALLS_BACK);
        seek(FALLS_BACK, NULL);
        use(FALLS_BACK);
        assert(spotPin(&g) == PRESS_CASE && goal(&g)->site == PRESS_CASE);
        seek(PRESS_CASE, NULL);
        mark("paidPress");
        stopAt(PRESS_CASE, ORDER_BOOK);
        assert(g.p.parcels & RETURN_BOUGHT);
        press(B);
        seeBench("workingBench");
    }
    resumeTrip();
    assert(g.p.tracked == Q_ADDRESS && completed(&g.p, Q_ADDRESS) && valid(&g.p));
    printf("PASS crossed labels, %s first, area %d xp %d coins %d, receipts %x\n",
           inn ? "inn" : "orchard",g.p.area,g.p.xp,g.p.gold,g.p.parcels);
}
