#include "charge.h"
#include "country.h"
#include <string.h>

static void key(Game *g, unsigned hit) {
    haulInput(g, (Cmd){.hit = hit, .held = hit});
}

static void roadSurface(void) {
    CartPose last = cartOnRoad(0), feet = pullingCart(last, 0);
    assert(dist(feet.x - sites[JEMIMA_CART].x, feet.z - sites[JEMIMA_CART].z) < .02f);
    int crossings = 0;
    for (int i = 0; i <= CART_TICKS; ++i) {
        CartPose c = cartOnRoad(i * CART_UNIT);
        assert(c.area == (i >= 416 ? FIELD : WINDMERE));
        CartPose lead = pullingCart(c, i * CART_UNIT);
        assert(!solid(lead.area, lead.x, lead.z, .40f) && isfinite(lead.yaw));
        assert(!solid(c.area, c.x, c.z, .90f) && isfinite(surface(c.area, c.x, c.z)));
        if (last.area != c.area)
            crossings++;
        else {
            assert(dist(last.x - c.x, last.z - c.z) < .045f);
            assert(dist(feet.x - lead.x, feet.z - lead.z) < .06f);
            assert(fabsf(remainderf(feet.yaw - lead.yaw, 2 * PI)) < .05f);
        }
        int count;
        const uint16_t *ids = nearbySites(c.area, c.x, c.z, &count);
        for (int j = 0; j < count; j++) {
            int s = ids[j];
            if (s == JEMIMA_CART || s == BUCKET_STALL || s == WEST_ROAD || s == WIND_BACK)
                continue;
            assert(dist(c.x - sites[s].x, c.z - sites[s].z) > 1.2f);
            assert(dist(lead.x - sites[s].x, lead.z - sites[s].z) > 1.2f);
        }
        last = c;
        feet = lead;
    }
    assert(crossings == 1 && last.x == sites[BUCKET_STALL].x && last.z < sites[BUCKET_STALL].z - 2);
    assert(dist(feet.x - sites[BUCKET_STALL].x, feet.z - sites[BUCKET_STALL].z) < 1);
}

static void fresh(Game *g, int id) {
    *g = (Game){.page = PLAY};
    const Site *s = &sites[id];
    g->p = (Save){.area = s->area, .x = s->x, .z = s->z + 1, .hp = 80};
    assert(validWheel(&g->p));
}
static void stripe(Game *g) {
    int joined = 0;
    for (int i = 0; i < 64; i++) {
        fresh(g, JEMIMA_CART);
        wheelVisit(g, JEMIMA_CART);
        key(g, DOWN);
        key(g, A);
        assert(g->haul.mode == SAW_RIM);
        for (int j = 0; j < 3; j++) {
            for (int n = (i >> (2 * j)) & 3; n; n--)
                key(g, RIGHT);
            key(g, DOWN);
        }
        bool lined = hubOffset(&g->haul, 0) == hubOffset(&g->haul, 1) &&
                     hubOffset(&g->haul, 0) == hubOffset(&g->haul, 2);
        key(g, A);
        assert((rimFrom(g->p.wheel) == CRATE_RIM) == lined);
        assert(g->haul.mode == (lined ? FOUND_RIM : SAW_RIM));
        joined += lined;
    }
    assert(joined == 4);
}

static void threeBoards(Game *g) {
    fresh(g, JEMIMA_CART);
    assert(wheelStands(g, JEMIMA_CART) && wheelStands(g, MILL_RIM) && !wheelStands(g, BUCKET_STALL));
    wheelVisit(g, JEMIMA_CART);
    key(g, B);
    assert(g->page == PLAY && !g->p.wheel);
    wheelVisit(g, JEMIMA_CART);
    key(g, DOWN);
    key(g, A);
    key(g, A);
    assert(!rimFrom(g->p.wheel) && g->haul.score);
    key(g, RIGHT);
    key(g, DOWN);
    key(g, LEFT);
    key(g, LEFT);
    key(g, DOWN);
    key(g, LEFT);
    key(g, A);
    assert(g->haul.mode == FOUND_RIM && rimFrom(g->p.wheel) == CRATE_RIM && !g->p.gold);
    assert(validWheel(&g->p) && !wheelStands(g, BENT_RUT) && !wheelStands(g, MILL_RIM));
    key(g, A);
    wheelVisit(g, JEMIMA_CART);
    key(g, B);
    assert(!(g->p.wheel & ON_AXLE));
    g->p.clock = DAY_TICKS - 28;
    g->p.sunrises = 99999;
    wheelVisit(g, JEMIMA_CART);
    key(g, A);
    assert(g->p.wheel & ON_AXLE);
    assert(!wheelStands(g, JEMIMA_CART) && wheelStands(g, BUCKET_STALL));
    passTime(&g->p, 83);
    assert(cartAge(g->p.wheel) == 83 && !g->p.sunrises && g->p.clock == 55);
    passTime(&g->p, DAY_TICKS);
    unsigned arrived = g->p.wheel;
    assert(cartAge(arrived) == CART_TICKS);
    passTime(&g->p, DAY_TICKS);
    assert(arrived == g->p.wheel);
    g->p.area = FIELD;
    g->p.xp = MAX_XP - 6;
    g->p.gold = MAX_COINS;
    wheelVisit(g, BUCKET_STALL);
    key(g, A);
    assert(completed(&g->p, Q_WHEEL) && g->haul.xp == 6 && g->p.gold == MAX_COINS);
    assert(g->p.xp == MAX_XP && validWheel(&g->p));
    g->p.carriage = CART_DELIVERED;
    assert(!wheelAsk(g, TRADER) && !(g->p.wheel & VICO_RECEIPT));
    assert(cartThanks(g) && g->p.carriage == CART_OPEN);
    const char *delivery = wheelAsk(g, TRADER);
    assert(delivery && strstr(delivery, "red cart") && strstr(delivery, "honey cordial"));
    assert(!wheelAsk(g, TRADER) && stallRows(&g->p, BUY) == 5);
    assert(!wheelAsk(g, SMITH) && !(g->p.wheel & TALLA_ORDER));
    g->p.flags |= ARMED;
    g->band.concert = 1;
    assert(!wheelAsk(g, SMITH) && !(g->p.wheel & TALLA_ORDER));
    g->band.concert = 0;
    assert(wheelAsk(g, SMITH) && !wheelAsk(g, SMITH));
    assert(validWheel(&g->p));
}

static void spare(Game *g) {
    fresh(g, JEMIMA_CART);
    g->p.gold = RIM_PRICE - 1;
    wheelVisit(g, JEMIMA_CART);
    key(g, DOWN);
    key(g, DOWN);
    key(g, A);
    key(g, A);
    assert(g->haul.mode == BUY_RIM && g->p.gold == RIM_PRICE - 1 && !rimFrom(g->p.wheel));
    key(g, B);
    g->p.gold = RIM_PRICE;
    key(g, DOWN);
    key(g, DOWN);
    key(g, A);
    assert(g->haul.mode == BUY_RIM && g->p.gold == RIM_PRICE);
    key(g, A);
    assert(!g->p.gold && rimFrom(g->p.wheel) == SPARE_RIM && validWheel(&g->p));
}

static void shortcuts(Game *g) {
    fresh(g, MILL_RIM);
    g->p.tracked = Q_WHEEL;
    assert(wheelAsk(g, AMA) && !wheelAsk(g, AMA));
    assert(wheelTask(&g->p, Q_WHEEL)->site == MILL_RIM);
    wheelVisit(g, MILL_RIM);
    assert(rimFrom(g->p.wheel) == APPLE_RIM && validWheel(&g->p));
    fresh(g, BENT_RUT);
    g->p.pets = WALKIES | (MET_PET << SASHA_PET);
    wheelVisit(g, BENT_RUT);
    key(g, Y);
    assert(g->haul.mode == DOG_STOP);
    key(g, A);
    g->p.pets &= ~WALKIES;
    assert(rimFrom(g->p.wheel) == DOG_RIM && validWheel(&g->p));
    Save bad = g->p;
    bad.wheel &= ~BENT_RUSH;
    assert(metPet(&bad, SASHA_PET) && !validWheel(&bad));
    for (int hand = 0; hand < HANDS; ++hand) {
        fresh(g, MILL_RIM);
        fieldMagic(g, hand);
        assert(!g->p.wheel);
        g->p.school = SCHOOL_LESSONS | ROOT_REACH;
        if (hand == GREEN_HAND) {
            g->mana = 80;
            castGrowing(g);
            assert(g->mana == 80 - ROOT_COST);
        } else
            fieldMagic(g, hand);
        assert(rimFrom(g->p.wheel) == COOL_RIM + hand && validWheel(&g->p));
        int first = g->p.wheel;
        fieldMagic(g, (hand + 1) % HANDS);
        assert(g->p.wheel == (unsigned)first);
        g->p.wheel = 0;
        g->p.x += 16;
        fieldMagic(g, hand);
        assert(!g->p.wheel);
    }
    fresh(g, RAIN_CUPS);
    bool dry = false, wet = false;
    for (int m = 0; m < DAY_TICKS && !wet; m += 30 * MINUTE_TICKS) {
        g->p.clock = m;
        if (wheelStands(g, RAIN_CUPS)) {
            assert(weatherAt(&g->p).rain >= .2f);
            wheelVisit(g, RAIN_CUPS);
            key(g, A);
            key(g, B);
            wet = true;
        } else
            dry = true;
    }
    g->p.clock = 0;
    assert(dry && wet && wheelStands(g, RAIN_CUPS) && g->p.wheel == RAIN_EAR);
    assert(!completed(&g->p, Q_WHEEL) && !laterBegun(&g->p, Q_WHEEL));
    assert(hasPage(pendingStories(&g->p), Q_WHEEL));
    g->p.tracked = Q_WHEEL;
    assert(!validWheel(&g->p));
    g->p.leads = onePage(Q_WHEEL);
    assert(validWheel(&g->p));
}

static void yardRecovery(Game *g) {
    fresh(g, HOOP_SIGN);
    wheelVisit(g, HOOP_SIGN);
    key(g, A);
    assert(onActionFloor(g));
    controllerAway(g);
    controllerAway(g);
    assert(!onActionFloor(g) && g->haul.mode == YARD_REST);
    key(g, B);
    assert(!g->p.wheel && g->page == PLAY);
    for (int i = 0; i < 2; ++i) {
        g->opt.mode = i;
        wheelVisit(g, HOOP_SIGN);
        key(g, A);
        assert(onActionFloor(g) && g->haul.iron.hearts == (i ? 3 : 5));
        for (int t = 0; t < 1500 && onActionFloor(g); t++)
            key(g, 0);
        assert(g->haul.mode == HOOP_RESULT && !g->haul.iron.hearts && !g->p.wheel);
        key(g, A);
        assert(onActionFloor(g) && g->p.hp == 80);
        key(g, START);
        key(g, B);
    }
    int arms[] = {0, SWORD, BOW, STAFF, MAUL};
    for (int i = 0; i < COUNT(arms); ++i) {
        g->p.weapon = arms[i];
        if (g->page == HAUL_PAGE) {
            key(g, START);
            key(g, B);
        }
        wheelVisit(g, HOOP_SIGN);
        key(g, A);
        assert(onActionFloor(g));
        IronHoop *r = &g->haul.iron;
        r->phase = IRON_OPEN;
        r->span = 80;
        r->aimed = 2;
        r->lane = 1;
        key(g, X);
        int hits = arms[i] == BOW || arms[i] == STAFF || arms[i] == MAUL;
        assert(r->pins == 3 - hits);
    }
}

static void anotherLoad(Game *g) {
    fresh(g, HOOP_SIGN);
    g->p.wheel = MET_JEMIMA | LIFT_RIM * RIM_UNIT | ON_AXLE | CART_TICKS * CART_UNIT;
    wheelVisit(g, HOOP_SIGN);
    assert(g->haul.mode == YARD_STOP);
    key(g, X);
    assert(g->haul.mode == YARD_STOP);
    key(g, B);
    g->p.honey = 2;
    assert(!tradeAtRack(&g->p) && g->p.honey == 2 && !g->p.cordial);
    g->p.wheel |= GOODS_IN;
    unsigned delivery = g->p.wheel;
    assert(validWheel(&g->p));
    for (int skill = 0; skill < 2; skill++) {
        g->opt.mode = skill;
        wheelVisit(g, HOOP_SIGN);
        assert(g->haul.mode == RACK_OFFER);
        key(g, Y);
        assert(g->haul.mode == YARD_STOP);
        key(g, A);
        assert(onActionFloor(g) && !g->haul.iron.rack);
        key(g, START);
        key(g, B);
        wheelVisit(g, HOOP_SIGN);
        key(g, A);
        assert(onActionFloor(g) && g->haul.iron.rack);
        for (int i = 0; i < 1900 && onActionFloor(g); ++i)
            key(g, 0);
        assert(g->haul.mode == HOOP_RESULT && !g->haul.iron.hearts && g->p.hp == 80);
        key(g, A);
        assert(onActionFloor(g) && g->haul.iron.rack && g->haul.iron.pins == 3);
        controllerAway(g);
        key(g, B);
        assert(g->page == PLAY && g->p.wheel == delivery && !g->save);
    }
    // Leave at each shelf. Then complete the work and check the bag
    // both when the offer opens and again when the player accepts.
    for (int i = 0; i < 6; ++i) {
        g->save = 0;
        g->p.honey = i == 0 ? 1 : 2;
        g->p.cordial = i == 1 ? 99 : 98;
        wheelVisit(g, HOOP_SIGN);
        for (int j = 0; j < 3; j++) {
            key(g, X);
            assert(g->haul.mode == RACK_BRACE && !g->haul.score);
            for (int t = 0; t < j; ++t) {
                key(g, t ? LEFT : RIGHT);
                if (t)
                    key(g, LEFT);
                key(g, A);
                assert(g->haul.score == t + 1);
            }
            key(g, B);
            assert(g->haul.mode == RACK_OFFER && !g->save);
        }
        key(g, X);
        for (int j = 0; j < 3; ++j) {
            key(g, A);
            assert(g->haul.mode == RACK_BRACE && g->haul.score == j && g->haul.turn[0]);
            key(g, j == 1 ? LEFT : RIGHT);
            if (j == 1)
                key(g, LEFT);
            key(g, A);
        }
        assert(g->haul.mode == RACK_TRADE && !g->save);
        if (i == 2)
            g->p.cordial = 99;
        if (i == 3)
            g->p.honey = 0;
        Save before = g->p;
        key(g, i == 4 ? B : A);
        if (i == 5) {
            assert(g->save && g->haul.mode == RACK_RECEIPT);
            key(g, A);
            before.cordial++;
            before.honey -= 2;
        } else if (i != 4) {
            assert(!g->save && g->haul.mode == RACK_TRADE);
            key(g, B);
        }
        assert(g->page == PLAY && g->p.honey == before.honey && g->p.cordial == before.cordial);
        assert(g->p.wheel == delivery && !g->p.gold && !g->p.xp && (g->save != 0) == (i == 5));
    }
    puts("PASS high rack, both failures, old drill, three exits, full bag and last place");
}

static void eitherRoad(Game *g) {
    for (int choice = GUIDE_EXPLORER; choice < GUIDE_CHOICES; choice++) {
        for (int i = 0; i < 2; i++) {
            int gate = i ? FALLS_BACK : WIND_BACK;
            fresh(g, gate);
            g->p.guideChoice = choice;
            const Task *back = goal(g);
            assert(back->site == gate && strstr(back->goal, i ? "west" : "east"));
            assert(strstr(back->goal, "Orrin") && questStep(g, Q_BELL) == back);
            assert(showNeedle(g) == (choice != GUIDE_EXPLORER));
            followSpot(g, SMITH);
            assert(showNeedle(g) && goal(g)->site == gate && !strstr(goal(g)->goal, "Orrin"));
            pinDirection(g, 0);
            assert(goal(g) == back);
            g->p.flags |= HEARD;
            assert(goal(g)->site == gate && !strstr(goal(g)->goal, "Orrin"));
        }
    }
}

void wheelChecks(void) {
    static Game g;
    eitherRoad(&g);
    roadSurface();
    stripe(&g);
    threeBoards(&g);
    spare(&g);
    shortcuts(&g);
    yardRecovery(&g);
    anotherLoad(&g);
    unsigned invalid[] = {0x80000000u, 1u << 15, RIMS * RIM_UNIT, ON_AXLE, CART_UNIT, GOODS_IN,
                          RIM_UNIT * DOG_RIM, RIM_UNIT * YARD_RIM, HOOP_QUIET, TALLA_ORDER, WATER_MUSIC,
                          ON_AXLE | MET_JEMIMA | RIM_UNIT | CART_UNIT * (CART_TICKS + 1)};
    for (int i = 0; i < COUNT(invalid); ++i)
        assert(!validWheel(&(Save){.wheel = invalid[i]}));
    puts("PASS wheel, cart clearance, rain, Sasha, three hands, both markets and yard recovery");
}
