#include "charge.h"
#include "market.h"
#include <string.h>

static Game desk;
enum { BOTH_LOADS = BOTH_LABELS | NEW_PLATE | BOTH_FITTED };

static void key(unsigned hit) {
    assert(desk.page == PARCEL_PAGE);
    parcelInput(&desk, (Cmd){.hit = hit, .held = hit});
}

// The order book uses two eight-bit masks. A return may never
// appear without its outgoing load.
static void slips(void) {
    Save p = shopper();
    int admitted = 0;
    for (unsigned out = 0; out <= 255; ++out)
        for (unsigned back = 0; back <= 255; ++back) {
            p.parcels = BOTH_LOADS | out * TRADE_SENT | back * RETURN_BOUGHT;
            bool allowed = validParcels(&p);
            assert(allowed == !(back & ~out));
            admitted += allowed;
        }
    assert(admitted == 6561);
    p.parcels = ADDRESS_MASK;
    assert(valid(&p));
    p.parcels |= ADDRESS_MASK + 1;
    assert(!valid(&p));
    p = (Save){.hp = 100, .z = -5, .parcels = BOTH_LOADS};
    assert(valid(&p));
    for (int row = 0; row < BUSINESSES; ++row) {
        assert(!!orderFor(&p, row) == (row < FIRST_SHOP));
        p.parcels = BOTH_LOADS | (TRADE_SENT << row);
        assert(valid(&p) == (row < FIRST_SHOP));
    }
    assert(!orderFor(&p, -1) && !orderFor(&p, BUSINESSES));
    puts("PASS all 65536 pairs of order masks, 6561 legitimate sets and six locked suppliers");
}

// In either order, leaving and returning cannot duplicate the work.
// The first visit to the press alone must leave the chosen destination.
static void labelOrder(void) {
    Save p = shopper();
    p.flags |= HEARD;
    resume(&desk, p);
    followSpot(&desk, SAGE);
    int pin = desk.pin;
    assert(pin && parcelAsk(&desk, PRESS_CASE));
    assert(hasLead(&desk.p, Q_ADDRESS) && desk.pin == pin && desk.p.tracked == Q_BELL);
    for (int start = 0; start < 2; ++start)
        for (int finish = 0; finish < 2; ++finish) {
            resume(&desk, p);
            followSpot(&desk, SAGE);
            for (int i = 0; i < 2; ++i) {
                int site = (i ^ start) ? INN_CASE : ORCHARD_CASE;
                int other = site == INN_CASE ? ORCHARD_CASE : INN_CASE;
                assert(desk.save && guidedTravel(&desk));
                desk.save = 0; // The previous pin requested its own save.
                openParcel(&desk, site);
                key(A | B);
                assert(desk.page == PLAY && !desk.save);
                openParcel(&desk, site);
                key(A);
                assert(desk.save && !desk.p.xp && valid(&desk.p));
                assert(desk.p.tracked == Q_BELL && desk.pin == pin);
                assert(parcelChapter(&desk.p)->task.site == (i ? PRESS_CASE : other));
                key(B);
                Save read = desk.p;
                resume(&desk, read);
                openParcel(&desk, site);
                assert(desk.parcel.mode == READ_RECEIPT);
                key(A);
                assert(!desk.save && desk.p.parcels == read.parcels);
                if (!i) {
                    assert(parcelAsk(&desk, PRESS_CASE));
                    followSpot(&desk, SAGE);
                }
            }
            assert(!parcelAsk(&desk, PRESS_CASE));
            openParcel(&desk, PRESS_CASE);
            key(A);
            assert(!desk.save && desk.parcel.message == BAD_CUT);
            key(B);
            openParcel(&desk, PRESS_CASE);
            key(LEFT);
            key(DOWN);
            key(RIGHT);
            key(DOWN);
            key(LEFT);
            key(A);
            assert(desk.save && desk.p.xp == 30 && valid(&desk.p));
            key(X);
            assert(!desk.pin && desk.p.tracked == Q_ADDRESS);
            for (int i = 0; i < 2; ++i) {
                int site = (i ^ finish) ? INN_CASE : ORCHARD_CASE;
                int other = site == INN_CASE ? ORCHARD_CASE : INN_CASE;
                resume(&desk, desk.p);
                openParcel(&desk, site);
                assert(desk.parcel.mode == DELIVERY_FIT);
                key(A);
                assert(desk.save && desk.p.xp == (i ? 120 : 55) && valid(&desk.p));
                if (!i)
                    assert(parcelChapter(&desk.p)->task.site == other);
                assert(completed(&desk.p, Q_ADDRESS) == i);
                key(A);
                resume(&desk, desk.p);
                openParcel(&desk, site);
                assert(desk.parcel.mode == (i ? ORDER_BOOK : READ_RECEIPT));
                key(B);
                assert(!desk.save && desk.p.xp == (i ? 120 : 55));
            }
            assert(!parcelTask(&desk.p, Q_ADDRESS));
        }
    puts("PASS press first, two label orders by two fitting orders, pin ownership, repeated visits");
}

// Confirmations are quotes. Keep each leg cancellable until it is
// signed, and check that a held A never buys the return load.
static void counter(int row) {
    Save s = shopper();
    s.parcels = BOTH_LOADS;
    const WorkOrder *o = orderFor(&s, row);
    assert(o && o->need != o->back && o->units > 0 && o->pay > 0);
    for (int i = 0; i < stalls[SELL].count; ++i) {
        const Deal *sale = stalls[SELL].deals + i;
        if (sale->item == o->back)
            assert(o->price - 2 > sale->coins);
        if (sale->item == o->need)
            assert(o->pay > sale->coins * o->units);
    }
    assert(changeStock(&s, o->need, o->units - 1));
    resume(&desk, s);
    showOrders(&desk, PRESS_CASE, row);
    key(A);
    assert(!desk.save && desk.parcel.mode == ORDER_BOOK && desk.notice && desk.p.gold == s.gold);
    assert(changeStock(&desk.p, o->need, 1));
    desk.p.gold = MAX_COINS - o->pay + 1;
    key(A);
    assert(!desk.save && desk.parcel.mode == ORDER_BOOK && stock(&desk.p, o->need) == o->units);
    desk.p.gold--;
    assert(!orderProblem(&desk.p, row));
    key(A);
    assert(!desk.save && desk.parcel.mode == ORDER_CONFIRM);
    key(A | B);
    assert(!desk.save && desk.parcel.mode == ORDER_BOOK && desk.p.gold == MAX_COINS - o->pay);
    key(A);
    key(A | X);
    assert(!desk.save && desk.parcel.mode == ORDER_CONFIRM);
    key(A);
    unsigned sent = s.parcels | (TRADE_SENT << row);
    assert(desk.save && desk.p.parcels == sent && desk.p.gold == MAX_COINS);
    assert(!stock(&desk.p, o->need) && !stock(&desk.p, o->back) && valid(&desk.p));
    desk.save = 0;
    for (int n = 0; n < 90; ++n)
        step(&desk, (Cmd){.held = A});
    assert(desk.parcel.mode == READ_RECEIPT && !desk.save && desk.p.parcels == sent);
    key(A);
    assert(desk.parcel.mode == ORDER_BOOK && desk.parcel.row == row);
    int price = returnPrice(&desk.p, row);
    assert(price == o->price);
    desk.p.gold = price - 1;
    key(A);
    assert(!desk.save && desk.parcel.mode == ORDER_BOOK && desk.p.gold == price - 1);
    desk.p.gold++;
    assert(changeStock(&desk.p, o->back, 99));
    key(A);
    assert(!desk.save && desk.parcel.mode == ORDER_BOOK && desk.p.gold == price);
    assert(changeStock(&desk.p, o->back, -1));
    key(A);
    assert(!desk.save && desk.parcel.mode == RETURN_CONFIRM);
    key(B);
    assert(!desk.save && desk.parcel.mode == ORDER_BOOK && desk.p.gold == price);
    key(A);
    key(A);
    assert(desk.save && !desk.p.gold && stock(&desk.p, o->back) == 99 && valid(&desk.p));
    assert(desk.p.parcels == (sent | (RETURN_BOUGHT << row)));
    resume(&desk, desk.p);
    showOrders(&desk, ORCHARD_CASE, row);
    assert(changeStock(&desk.p, o->back, -1));
    desk.p.gold = price;
    key(A);
    key(A);
    assert(!desk.save && desk.p.gold == price && stock(&desk.p, o->back) == 98);

    // From Money this is always a preview. Pin the press, never
    // offer a sale at a distance, even with everything in the pack.
    assert(changeStock(&s, o->need, 1));
    resume(&desk, s);
    showOrders(&desk, -1, row);
    key(A);
    assert(desk.page == PLAY && goal(&desk)->site == PRESS_CASE && desk.pin);
    assert(desk.save && guidedTravel(&desk) && desk.p.parcels == BOTH_LOADS && desk.p.gold == s.gold &&
           stock(&desk.p, o->need) == o->units);
    Save pinned = safeProfile(&desk);
    assert(valid(&pinned) && pinned.followNotice == SIDE_ORDERS + 1);
    resume(&desk, pinned);
    assert(goal(&desk)->site == PRESS_CASE && desk.p.parcels == BOTH_LOADS);
}

static void rates(void) {
    Save p = shopper();
    p.parcels = BOTH_LOADS;
    p.amber = amberHousehold() | BOOT_MARK;
    p.partnership = 1;
    p.inn = READ_SALE | MET_HETTIE | SAW_INN | OWN_INN | MENDED * 7 | INN_OPENED;
    for (int i = 0; i < TRADES_OPEN; ++i)
        buyShare(&p, i);
    assert(valid(&p));
    for (int n = 0; n < BUSINESSES; ++n) {
        const WorkOrder *o = orderFor(&p, n);
        assert(o && business(&p, n).owned && !returnRoute(&p, n));
        assert(returnPrice(&p, n) == o->price - 1);
    }
    p.crop = 3601;
    assert(returnRoute(&p, FIRST_SHOP + SWEET_TRADE) && returnRoute(&p, FIRST_SHOP + BAKERY_TRADE));
    int row = FIRST_SHOP + BAKERY_TRADE;
    p.parcels |= TRADE_SENT << row;
    resume(&desk, p);
    showOrders(&desk, INN_CASE, row);
    key(A);
    assert(desk.parcel.focus == orderFor(&p, row)->price - 2);
    desk.p.crop = 0;
    key(A);
    assert(!desk.save && desk.p.gold == p.gold && desk.p.parcels == p.parcels);
    assert(desk.parcel.mode == ORDER_BOOK && desk.notice);
    key(A);
    assert(desk.parcel.focus == orderFor(&p, row)->price - 1);
    key(A);
    assert(desk.save && desk.p.gold == p.gold - (orderFor(&p, row)->price - 1));

    Save works = shopper();
    keepKey(&works);
    works.parcels = BOTH_LOADS;
    row = FIRST_SHOP + TOAST_TRADE;
    for (int hour = 0; hour < 24; ++hour) {
        works.clock = hour * 60 * MINUTE_TICKS;
        assert(valid(&works));
        assert(!!returnRoute(&works, row) == (hour < 6));
        assert(!!returnRoute(&works, FIRST_SHOP + COCOA_TRADE) == (hour < 6));
        assert(returnPrice(&works, row) == orderFor(&works, row)->price - (hour < 6));
    }
    puts("PASS eight partners, live garden quote, drying hours, resale and exact change");
}

// Names enter the order book on a visit. In the meantime use exactly
// the same shop door as Money and keep distant unknown places private.
static void localKnowledge(void) {
    Save p = {.hp = 100, .z = -5, .parcels = BOTH_LOADS};
    assert(valid(&p));
    int doors = 0, hidden = 0;
    for (int n = FIRST_SHOP; n < BUSINESSES; ++n) {
        resume(&desk, p);
        openMoney(&desk);
        desk.row = n;
        moneyInput(&desk, A);
        int pin = desk.pin;
        resume(&desk, p);
        showOrders(&desk, -1, n);
        key(A);
        assert(desk.pin == pin && !desk.p.gold && desk.p.parcels == p.parcels);
        if (pin) {
            assert(desk.page == PLAY && spotPin(&desk) >= 0 && spotPin(&desk) != PRESS_CASE);
            ++doors;
        } else {
            assert(desk.page == PARCEL_PAGE && desk.notice && !desk.save);
            ++hidden;
        }
    }
    assert(doors && hidden);
    resume(&desk, p);
    assert(strstr(innVisit(&desk, HETTIE), "Hettie Larch"));
    assert(strstr(innVisit(&desk, HETTIE), "bees"));
    desk.p.parcels |= TRADE_SENT << INN_TRADE;
    assert(strstr(innVisit(&desk, HETTIE), "cat"));
    assert(valid(&desk.p));
    p = beenEverywhere();
    p.parcels = BOTH_LOADS | TRADE_SENT;
    p.area = SNUG;
    p.x = p.z = 0;
    p.snug = SAW_SNUG | LIT_ONCE | FIRE_LIT;
    for (int day = 0; day < SNUG_CALLERS; ++day) {
        p.sunrises = day;
        if (callerSite(snugCaller(&p)) == SMITH)
            break;
    }
    assert(callerSite(snugCaller(&p)) == SMITH && valid(&p));
    resume(&desk, p);
    assert(strstr(snugVisit(&desk, SNUG_GUEST), "your glass"));
    assert(!strstr(snugVisit(&desk, SNUG_GUEST), "your glass"));
    puts("PASS heard-of shops, unknown towns, guest bells, trout for supper and Talla by the fire");
}

static void oldGround(void) {
    // Approach the forge from the square, on foot or on horseback.
    for (int i = 0; i <= 38; ++i) {
        float x = 2 + .1f * i;
        assert(!solid(FIELD, x, 1, .49f));
        assert(!solid(FIELD, x, x / 3 - 2, .49f));
    }
    for (int site = ORCHARD_CASE; site <= PRESS_CASE; ++site) {
        Site spot = sites[site];
        float x = spot.x, z = spot.z + (site == INN_CASE ? -.79f : .79f);
        Save p = {.hp = 100, .gold = 23, .area = spot.area, .x = x, .z = z};
        assert(solid(p.area, x, z, .31f) && !valid(&p));
        assert(recoverPosition(&p) && valid(&p));
        assert(p.area == spot.area && dist(p.x - x, p.z - z) < 1.5f);
        assert(p.gold == 23 && !p.parcels && !solid(p.area, p.x, p.z, .32f));
        assert(!solid(p.area, spot.x, spot.z, .32f));
    }
    puts("PASS the forge lane and older resting places at both crates and the press");
}

// The first coach waits for dawn. The order at the press, the garden,
// the cart in Brindlewick and the story underneath a pin have separate
// owners. None of them gets to rewind the others on a change of region.
static void marketAtDawn(int wait) {
    const int row = FIRST_SHOP + SWEET_TRADE;
    Save p = shopper();
    postVisitFixture(&p, true, true);
    p.turn = (p.turn & ~DRY_WALK) | MAIL_COACH;
    p.area = BELLWATER;
    p.x = RIVERSIDE_X + 1.6f;
    p.z = RIVERSIDE_Z;
    p.flags |= HEARD;
    p.tracked = Q_BELL;
    p.clock = DAY_TICKS - wait;
    p.sunrises = 99999;
    p.wheel = MET_JEMIMA | LIFT_RIM * RIM_UNIT | ON_AXLE | (CART_TICKS - 181) * CART_UNIT;
    p.crop = 3601 - 181;
    p.catchWait = 181;
    p.parcels = BOTH_LOADS | (TRADE_SENT << row);
    const WorkOrder *o = orderFor(&p, row);
    p.gold = o->price - 1;
    assert(changeStock(&p, o->back, 99));
    assert(valid(&p) && !returnRoute(&p, row) && orderProblem(&p, row));

    resume(&desk, p);
    showOrders(&desk, -1, row);
    key(A);
    Save waiting = safeProfile(&desk);
    assert(waiting.followNotice == SIDE_ORDERS + 1 && valid(&waiting));
    resume(&desk, waiting);
    assert(nearest(&desk) == TURN_RIVERSIDE && !turnVisit(&desk, TURN_RIVERSIDE));
    haulInput(&desk, (Cmd){.hit = DOWN});
    haulInput(&desk, (Cmd){.hit = A});
    assert(desk.page == PLAY && desk.p.area == FIELD && nearest(&desk) == TURN_WAYSIDE);
    Save arrived = safeProfile(&desk);
    assert(valid(&arrived) && !arrived.sunrises && arrived.clock == 5 * MINUTE_TICKS);
    assert(arrived.turn == p.turn && arrived.roadLamps == p.roadLamps && arrived.lateCart == p.lateCart);
    assert(arrived.followNotice == waiting.followNotice && arrived.tracked == Q_BELL);
    assert(arrived.parcels == p.parcels && arrived.gold == p.gold);
    assert(cartAge(arrived.wheel) == CART_TICKS && !(arrived.wheel & GOODS_IN));
    assert(arrived.crop == 3601 && !arrived.catchWait && returnRoute(&arrived, row));
    // Ordinary ticks must agree with waiting out the night and crossing
    // the valley, even one tick either side of the morning boundary.
    for (int i = 0; i < wait + 5 * MINUTE_TICKS; ++i)
        passTime(&p, 1);
    assert(arrived.wheel == p.wheel && arrived.clock == p.clock && arrived.sunrises == p.sunrises);
    assert(arrived.crop == p.crop && arrived.catchWait == p.catchWait);

    resume(&desk, arrived);
    assert(goal(&desk)->site == PRESS_CASE);
    showOrders(&desk, PRESS_CASE, row);
    key(A);
    assert(!desk.save && desk.parcel.mode == ORDER_BOOK && desk.p.gold == p.gold);
    assert(changeStock(&desk.p, o->back, -1));
    key(A);
    assert(desk.parcel.mode == RETURN_CONFIRM && desk.parcel.focus == p.gold);
    key(A);
    assert(desk.save && !desk.p.gold && stock(&desk.p, o->back) == 99);
    Save paid = safeProfile(&desk);
    assert(valid(&paid) && paid.tracked == Q_BELL && paid.parcels == (p.parcels | (RETURN_BOUGHT << row)));
    resume(&desk, paid);
    assert(!desk.save && desk.p.parcels == paid.parcels && desk.p.wheel == arrived.wheel);
}

void parcelChecks(void) {
    init(&desk);
    oldGround();
    slips();
    labelOrder();
    for (int row = 0; row < BUSINESSES; ++row)
        counter(row);
    rates();
    marketAtDawn(1);
    marketAtDawn(8 * MINUTE_TICKS + 7);
    marketAtDawn(12 * 60 * MINUTE_TICKS);
    puts("PASS dawn coach, wheel, garden, full pack, press pin and last coins through reload");
    localKnowledge();
    puts("PASS eight orders, full purse, full pack, previews, holds, cancellations and retries");
}
