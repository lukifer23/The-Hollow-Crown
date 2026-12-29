#include "charge.h"
#include <string.h>

// Walk onto a new road without selecting a story. On the long journey
// read the actual needle instead. Both must be offered the same deal.
static void callAt(int site, int mode, bool guided) {
    if (guided)
        seek(site, NULL);
    else
        strollTo(site);
    if (g.target != site || nearest(&g) != site)
        fprintf(stderr, "At %.2f %.2f, want %d, prompt %d, nearest %d\n", g.p.x, g.p.z, site,
                g.target, nearest(&g));
    assert(g.target == site && nearest(&g) == site);
    press(A);
    assert(g.page == HAUL_PAGE && g.haul.mode == mode && valid(&g.p));
}

static void lane(int goal) {
    for (int t = 0; t < 13 && g.haul.iron.step; ++t)
        cmd((Cmd){0});
    for (int n = 0; n < 2 && g.haul.iron.lane != goal; ++n) {
        press(g.haul.iron.lane < goal ? RIGHT : LEFT);
        for (int t = 0; t < 13 && g.haul.iron.step; ++t)
            cmd((Cmd){0});
    }
    assert(g.haul.iron.lane == goal);
}

static void waitPose(int phase) {
    for (int n = 0; n < 220 && g.haul.mode == HURTLING && g.haul.iron.phase != phase; n++)
        cmd((Cmd){0});
    assert(g.haul.mode == HURTLING && g.haul.iron.phase == phase);
}

static void threePosts(void) {
    strollTo(HOOP_SIGN);
    assert(g.target == HOOP_SIGN && nearest(&g) == HOOP_SIGN);
    mark("yardWarning");
    press(A);
    assert(g.page == HAUL_PAGE && g.haul.mode == YARD_STOP && valid(&g.p));
    mark("coopersRail");
    press(B);
    assert(g.page == PLAY && !g.p.wheel);
    callAt(HOOP_SIGN, YARD_STOP, false);
    press(A);
    assert(onActionFloor(&g));
    int hearts = g.haul.iron.hearts;
    for (int i = 0; i < 3; ++i) {
        waitPose(IRON_GATHER);
        int post = g.haul.iron.post;
        lane(post);
        waitPose(IRON_AIM);
        if (!i) {
            mark("rivetLock");
            press(START);
            assert(!onActionFloor(&g) && g.haul.mode == YARD_REST);
            press(START);
        }
        lane(post == 2 ? 1 : post + 1);
        waitPose(IRON_RETURN);
        if (!i)
            mark("offThePost");
        waitPose(IRON_OPEN);
        lane(post);
        if (!i)
            mark("loosePin");
        press(X);
        assert(g.haul.iron.pins == 2 - i && g.haul.iron.hearts == hearts);
    }
    assert(g.haul.mode == HOOP_RESULT && g.haul.score && g.p.wheel & HOOP_QUIET);
    mark("rivetWon");
    press(A);
}

static void hooks(void) {
    strollTo(SMITH);
    for (int i = 0; i < 6 && !(g.p.wheel & TALLA_ORDER); i++) {
        assert(nearest(&g) == SMITH);
        press(A);
        if (g.page == TALK) {
            if (g.p.wheel & TALLA_ORDER)
                mark("smithsHooks");
            for (int k = 0; k < 20; k++)
                cmd((Cmd){0});
            press(B);
        } else if (g.page != PLAY)
            press(B);
    }
    assert(g.page == PLAY && (g.p.wheel & TALLA_ORDER));
    callAt(BUCKET_STALL, AFTER_HAUL, false);
    press(A);
    assert(g.haul.mode == DRAW_ORDER);
    press(DOWN);
    press(RIGHT);
    press(DOWN);
    press(RIGHT);
    press(RIGHT);
    mark("threePails");
    press(A);
    assert(g.haul.mode == RING_PAILS && g.p.wheel & WATER_MUSIC);
    for (int i = 0; i < 111; ++i)
        cmd((Cmd){0});
    press(B);
    assert(g.page == PLAY);
    look(-.25f, -7.8f, .12f);
    mark("singingStall");
}

static void shelf(const char *name) {
    go(3.78f, -4.86f);
    viewSwitch();
    look(6.08f, -6.29f, .106f);
    assert(g.opt.firstPerson && g.target < 0 && nearest(&g) < 0);
    mark(name);
    viewSwitch();
}

static void cordialWalk(void) {
    // The pails carry more than rain. Sell two pieces of sky glass,
    // walk over to the pear tree and buy the first bottle from Vico.
    assert(!g.p.gold && !g.p.glass && !g.p.cordial && !(g.p.wheel & VICO_RECEIPT));
    int xp = g.p.xp;
    unsigned wheel = g.p.wheel | VICO_RECEIPT;
    strollTo(GLASS1);
    use(GLASS1);
    strollTo(GLASS2);
    use(GLASS2);
    assert(g.p.glass == 2 && !g.p.gold);
    catchUp(TRADER);
    press(A);
    assert(g.page == TALK && strstr(g.msg, "honey cordial") && g.p.wheel == wheel);
    mark("theSmallPail");
    press(A);
    assert(g.page == SHOP && g.shop == BUY && stallRows(&g.p, BUY) == 5);
    press(UP);
    press(A);
    assert(g.notice && !g.p.cordial && !g.p.gold && g.row == 4);
    mark("enoughForOne");
    press(RIGHT);
    for (int i = 0; i < 3; ++i)
        press(DOWN);
    press(A);
    press(A);
    assert(g.shop == SELL && !g.p.glass && g.p.gold == 12);
    press(B);
    resumeTrip();
    assert(g.p.gold == 12 && g.p.xp == xp && g.p.wheel == wheel);

    go(0, -3);
    go(0, 12);
    go(-2.23f, 8.89f);
    viewSwitch();
    look(-6.22f, 8.57f, .144f);
    waitUntil(15, 18);
    assert(!onDuty(&g, TRADER) && g.folk[TRADER].activity == BRING_ONIONS);
    mark("aPailForIvi");
    viewSwitch();
    catchUp(HEALER);
    press(A);
    assert(g.page == TALK && strstr(g.msg, "my honey cordial"));
    mark("aLittleLip");
    press(B);
    catchUp(TRADER);
    press(A);
    assert(g.page == TALK && strstr(g.msg, "wash my hands"));
    mark("twoCleanHands");
    press(A);
    assert(g.page == SHOP && stallRows(&g.p, BUY) == 5);
    press(UP);
    mark("ivisBottle");
    press(A);
    assert(g.page == SHOP && g.row == 4 && !g.p.gold && g.p.cordial == 1);
    mark("bottled");
    press(B);
    resumeTrip();
    assert(g.p.gold == 0 && g.p.cordial == 1 && g.p.wheel == wheel && g.p.xp == xp);
    go(0, 12);
    waitUntil(16, 27);
    assert(onDuty(&g, TRADER));
    go(0, -3);
    shelf("threeBottles");
    go(3.3f, -6.96f);
    viewSwitch();
    look(sites[BUCKET_STALL].x, sites[BUCKET_STALL].z, .165f);
    assert(g.target == BUCKET_STALL);
    mark("turnToJemima");
    look(sites[TRADER].x, sites[TRADER].z, .133f);
    assert(g.target == TRADER);
    mark("turnToVico");
    use(TRADER);
    assert(g.page == SHOP && g.shop == BUY && stallRows(&g.p, BUY) == 5);
    press(B);
    look(sites[BUCKET_STALL].x, sites[BUCKET_STALL].z, .165f);
    press(A);
    assert(g.page == HAUL_PAGE && g.haul.mode == AFTER_HAUL);
    mark("whereItWent");
    press(B);
    viewSwitch();
    resumeTrip();
    assert(g.p.cordial == 1 && g.p.wheel == wheel && g.p.xp == xp && !g.p.gold);
    puts("PASS both glass sales, the pear tree, one bottle and the return to Jemima");
}

static void returnToYard(void) {
    const unsigned wheel = g.p.wheel;
    const int xp = g.p.xp;
    assert(!g.p.honey && g.p.cordial == 1);
    strollTo(HIVE2);
    use(HIVE2);
    go(0, 12);
    go(-47, 12);
    use(WEST_ROAD);
    assert(g.p.area == WINDMERE && g.p.honey == 1);
    strollTo(HONEY_ORCHARD);
    use(HONEY_ORCHARD);
    assert(g.p.honey == 2);
    strollTo(HOOP_SIGN);
    go(29, 10.6f);
    viewSwitch();
    look(29, 7, .095f);
    mark("postAndPails");
    viewSwitch();
    callAt(HOOP_SIGN, RACK_OFFER, false);
    mark("anotherLoad");
    press(A);
    waitPose(IRON_AIM);
    press(START);
    assert(g.haul.mode == YARD_REST);
    press(B);
    resumeTrip();
    assert(g.p.honey == 2 && g.p.wheel == wheel);
    callAt(HOOP_SIGN, RACK_OFFER, false);
    press(X);
    press(A); // The center lane is blocked by a barrel.
    assert(g.haul.mode == RACK_BRACE && !g.haul.score);
    mark("aQuietAxle");
    press(RIGHT);
    press(A);
    press(LEFT);
    press(LEFT);
    press(A);
    assert(g.haul.score == 2);
    mark("theLastGap");
    press(RIGHT);
    press(A);
    assert(g.haul.mode == RACK_TRADE && g.p.honey == 2);
    press(B); // No charge for just helping.
    assert(g.page == PLAY && g.p.honey == 2 && g.p.cordial == 1);
    callAt(HOOP_SIGN, RACK_OFFER, false);
    press(A);
    IronHoop *r = &g.haul.iron;
    int hearts = r->hearts;
    for (int i = 0; i < 3; ++i) {
        waitPose(IRON_GATHER);
        int post = r->post;
        int bounce = post == 1 ? 2 : 1;
        lane(post);
        waitPose(IRON_AIM);
        if (!i)
            mark("loadLocked");
        lane(bounce);
        waitPose(IRON_RETURN);
        if (i == 1) { // Slip past the second bounce, then step to its new lane.
            lane(2);
        } else {
            while (r->tick < 14)
                cmd((Cmd){0});
            if (!i)
                mark("crossBounce");
            cmd((Cmd){.hit = L, .held = L});
            for (int t = 0; t < 7; ++t)
                cmd((Cmd){.held = L});
            assert(r->braced && r->aimed == bounce);
        }
        waitPose(IRON_OPEN);
        assert(r->aimed == (i == 1 ? bounce : post));
        if (!i)
            mark("turnedAside");
        lane(r->aimed);
        assert(r->hearts == hearts);
        press(X);
    }
    assert(g.haul.mode == RACK_TRADE && g.p.honey == 2 && g.p.cordial == 1);
    mark("aFairSwap");
    press(A);
    assert(g.haul.mode == RACK_RECEIPT && !g.p.honey && g.p.cordial == 2);
    mark("tuckedUnder");
    press(A);
    resumeTrip();
    assert(!g.p.honey && g.p.cordial == 2 && g.p.wheel == wheel && g.p.xp == xp && !g.p.gold);
    callAt(HOOP_SIGN, RACK_OFFER, false);
    press(B);
    assert(g.page == PLAY);
    strollTo(WIND_BACK);
    use(WIND_BACK);
    assert(g.p.area == FIELD);
    resumeTrip();
    puts("PASS another load, three braces, two parries and a sidestep, one swap");
}

void wheelWalk(bool old) {
    if (!old) {
        init(&g);
        press(A);
        press(A);
    }
    assert(g.page == PLAY && g.p.area == FIELD && !g.p.wheel);
    int xp = g.p.xp, gold = g.p.gold;
    if (old) {
        assert(g.p.tracked == Q_WHEEL && goal(&g)->site == WEST_ROAD);
        seek(WEST_ROAD, NULL);
    } else {
        go(0, 12);
        go(-47, 12);
    }
    use(WEST_ROAD);
    assert(g.p.area == WINDMERE && g.page == PLAY);
    if (!old) {
        go(41, 12);
        look(35, 15, .13f);
        mark("threeWheels");
        look(32, 13.5f, .12f);
        assert(g.p.tracked == Q_BELL && !g.pin && goal(&g)->site == WIND_BACK &&
               strstr(goal(&g)->goal, "For Orrin"));
        mark("downTheTrack");
        callAt(JEMIMA_CART, CART_STOP, false);
        mark("meetJemima");
        press(B);
        assert(g.page == PLAY && !g.p.wheel);
        threePosts();
        assert(rimFrom(g.p.wheel) == YARD_RIM);
    } else {
        callAt(JEMIMA_CART, CART_STOP, true);
        press(A);
        assert(g.page == PLAY && goal(&g)->site == BENT_RUT);
        callAt(BENT_RUT, TRACK_STOP, true);
        mark("readTheRut");
        press(A);
        assert(goal(&g)->site == MILL_RIM);
        resumeTrip();
        callAt(MILL_RIM, MILL_STOP, true);
        mark("aWheelAhead");
        for (int t = 0; t < 144 && g.haul.age % 144 < 127; ++t)
            cmd((Cmd){0});
        press(A);
        assert(g.haul.mode == FOUND_RIM && rimFrom(g.p.wheel) == LIFT_RIM);
        press(A);
    }
    assert(g.p.xp == xp && g.p.gold == gold && !completed(&g.p, Q_WHEEL));
    callAt(JEMIMA_CART, SEND_CART, old);
    if (!old) {
        assert(g.p.tracked == Q_BELL); // Looking into the yard was a detour.
        mark("fitAndFollow");
    }
    press(old ? A : X);
    assert(g.page == PLAY && g.p.wheel & ON_AXLE);
    assert(g.p.tracked == Q_WHEEL && goal(&g)->site == WIND_BACK);
    if (old)
        seek(WIND_BACK, NULL);
    else {
        look(45, 9, .14f);
        for (int i = 0; i < 149; i++)
            cmd((Cmd){0});
        mark("bucketRoad");
        go(40, 12);
        go(47, 12);
    }
    use(WIND_BACK);
    assert(g.page == PLAY && g.p.area == FIELD);
    assert(cartAge(g.p.wheel) > 0 && cartAge(g.p.wheel) < CART_TICKS);
    resumeTrip();
    assert(!wheelStands(&g, JEMIMA_CART) && wheelStands(&g, BUCKET_STALL));
    if (!old) {
        go(-34, 12);
        go(-18, 12);
        go(0, 12);
        go(0, -4);
        // Catch the first face turning back into view. Dropping pose history
        // outside the frame changes the greeting before the stall opens.
        mark("marketTurn");
    }
    callAt(BUCKET_STALL, ON_WAY, old);
    assert(cartAge(g.p.wheel) < CART_TICKS);
    if (!old)
        mark("firstToMarket");
    press(A);
    assert(g.haul.mode == ON_WAY && cartAge(g.p.wheel) == CART_TICKS && g.p.xp == xp);
    assert(g.lastHello > 0 && everybody[g.lastHello - 1].site == JEMIMA_CART);
    assert(folkMet(&g.p, g.lastHello - 1) && folkSite(&g.p, g.lastHello - 1) == BUCKET_STALL);
    if (!old) {
        mark("bucketArrival");
        // Jemima is here. Leave the stack on the cart for a while.
        press(B);
        assert(g.page == PLAY && !completed(&g.p, Q_WHEEL));
        resumeTrip();
        assert(stallRows(&g.p, BUY) == 4 && g.p.xp == xp);
        shelf("justFruit");
        callAt(BUCKET_STALL, ON_WAY, false);
    }
    press(A);
    assert(g.haul.mode == CART_PAY && g.haul.xp == 70 && completed(&g.p, Q_WHEEL));
    if (!old)
        mark("bucketPay");
    press(A);
    resumeTrip();
    assert(g.p.xp == xp + 70 && !wheelTask(&g.p, Q_WHEEL));
    if (!old) {
        hooks();
        assert(g.p.flags == ARMED && g.p.weapon == SWORD);
        xp += 5; // Talla gives out the starter set before the hooks.
    }
    callAt(BUCKET_STALL, AFTER_HAUL, false);
    press(B);
    assert(g.page == PLAY && g.p.xp == xp + 70 && g.p.gold == gold);
    assert(completed(&g.p, Q_WHEEL) && valid(&g.p));
    resumeTrip();
    assert(stallRows(&g.p, BUY) == 5);
    if (!old) {
        cordialWalk();
        returnToYard();
    }
    printf("PASS The Wheel That Went Ahead, %x, %d XP, %d coins\n", g.p.wheel, g.p.xp, g.p.gold);
}
