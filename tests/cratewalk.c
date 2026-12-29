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
    if (!old)
        mark("bucketArrival");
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
    printf("PASS The Wheel That Went Ahead, %x, %d XP, %d coins\n", g.p.wheel, g.p.xp, g.p.gold);
}
