#include "pilot.h"
#include "conversations.h"
#include <string.h>
#include "footpaths.h"

// Steer only toward the HUD needle, sampling it twice per four ticks of
// travel. No manually chosen via points or calls to the enemy navigator.
static int paths, peak;
static void followNeedle(Game *walk, int site, int mark) {
    Save *p = &walk->p;
    float x = p->x, z = p->z;
    assert(!solid(p->area, p->x, p->z, p->riding ? .49f : .32f));
    int area = p->area, pin = walk->pin;
    Point to = {0}, last = {x, z};
    float d = 0;
    int still = 0;
    paths++;
    for (int tick = 0; tick < 12000; tick += 2) {
        if ((pin == PERSONAL - HOME_BELL && !walk->pin) ||
            (mark >= 0 && nearbyPlace(walk) == mark) ||
            (site >= 0 &&
             (pin > 0 && pin <= nlandmarks ? dist(p->x - sites[site].x, p->z - sites[site].z) < 2.5f
                                           : nearest(walk) == site)))
            return;
        if (!guideTurn(walk, &to, &d) || !walk->guide.found || p->area != area ||
            walk->page != PLAY || !isfinite(d) || still >= 45)
            break;
        if (walk->guide.explored > peak)
            peak = walk->guide.explored;
        float dx = to.x - p->x, dz = to.z - p->z, r = dist(dx, dz);
        if (r < .001f)
            break;
        float c = cosf(p->yaw), s = sinf(p->yaw);
        Cmd go = {.x = (dx * c - dz * s) / r, .z = (dx * s + dz * c) / r, .held = SPRINT};
        step(walk, go);
        step(walk, go);
        assert(!solid(p->area, p->x, p->z, .32f));
        if (dist(p->x - last.x, p->z - last.z) > .28f) {
            last = (Point){p->x, p->z};
            still = 0;
        } else
            still++;
    }
    fprintf(stderr,
            "Lost %s: area %d from %.2f %.2f (%d) now %.2f %.2f area %d page %d toward %.2f %.2f "
            "distance %.2f, path %d/%d, visits %d, valid %d, target %d\n",
            mark >= 0 ? waymarks[mark].name : site >= 0 ? sites[site].name : "?", area, x, z, pin, p->x, p->z,
            p->area, walk->page, to.x, to.z, d, walk->guide.next, walk->guide.count,
            walk->guide.explored, walk->guide.found, nearest(walk));
    assert(0);
}
void followSign(Game *walk, int mark) {
    followNeedle(walk, -1, mark);
    assert(!walk->pin && !walk->viaSign);
    if (mark >= 0) {
        TripNote note;
        tripNote(walk, false, &note);
        assert(goal(walk)->site == -4 && !strcmp(note.source, "Here"));
        assert(!strcmp(note.title, waymarks[mark].name) && !strcmp(note.step, note.title));
    }
    assert(mark < 0 ? dist(walk->p.x - sites[CHIMES].x, walk->p.z + 2) < 2.4f
                    : visitedPlace(&walk->p, mark));
}

static void liftFixture(Save *p) {
    p->watch = WATCH_RECORDS;
    p->skyworks =
        SAW_ORRERY | SAW_CISTERN | SAW_RISE | SKY_FIVE | (2u << SKY_HAND) | (7u << SKY_BITE);
    p->keeper = SAW_HERON | FREE_WINGS | LIFT_OPEN;
}

void reachByGuide(int site) {
    // Start before and during each shift. Alternate on foot and Rowan.
    // Use an independent simulation so each route must reach a live greeting.
    bool cup = site >= COLD_CUP && site <= SALT_HATCH;
    bool lamp = site >= SALT_ROOST && site <= LOFT_BEACON;
    bool wing = site >= GILT_KID && site <= HIGH_CALL;
    bool court = site >= HALL_DOOR && site <= MESS_DOOR;
    bool lift = site == COURT_LIFT;
    bool trail = site >= HOOF_CHALK && site <= TOLL_STAIR;
    bool barge = site == BARGE_STAIR;
    bool hill = site == HILL_SEAT; // No arrow goes there. Somebody has to put a flag on it.
    bool stand = site >= CART_HIGH && site <= CART_LOW;
    bool door = (site >= CALL_DOOR && site < CALL_DOOR + SALT_CALLS) || (site >= PARLOR_DOOR && site < PARLOR_OUT);
    bool bank = site == FATHOM || site == FISH_SPOT + SALT_WATER - BELL_WATER;
    bool two = site == WALK_HATS || site == SIX_CHIME || (site >= TWO_PLACE && site < TWO_PLACE + TWO_PLACES);
    bool cord = site == TIN_SALT; // After freeing Knot, before taking the ticket
    bool tender = site == SALT_TENDER; // After lighting both lamps
    bool boat = site == OSIER_STEPS; // Once the bell's been talked about
    bool chair = site == VISITOR_CHAIR + 3; // Once there's been a last meeting
    bool ferry = site == BUTTON_TUB;
    bool cart = site >= THREE_BOWLS && site <= SLATE_ARCH;
    bool mile = site >= FIRST_MILE && site <= LAST_MILE;
    bool guest = site == DAY_OUT + 2 || site == SUPPER_GUEST; // Down for the day
    assert((actorIndex(site) >= 0 || cup || chair || guest || bank || lamp || wing || court || stand || lift || trail || barge || hill || door || two || boat || cord || tender || ferry || cart || mile) &&
           sites[site].area == FIELD);
    Game walk={0};
    Save p={.hp=100,.x=0,.z=-27,.flags=HEARD|ARMED|PRINTS|WOOD,.weapon=SWORD,
            .sunhart=MET_AMA|FED_ROWAN|COURIER,.apples=7};
    if (two)
        p.flags |= DEED, p.company = 7 | 63 * DID_FAVOR | PARTNER | ALL_READY | MOVED_IN, p.cottage = 127;
    int count=0;
    for(int minute=0;minute<24*60;minute+=60) {
        p.clock=minute*MINUTE_TICKS;
        p.riding=count%2;
        if (court && count % 2)
            p.watch = WATCH_GLASS;
        else if (court)
            p.watch = 0;
        if (lift)
            liftFixture(&p);
        resume(&walk,p);
        if (cup) {
            introduce(&walk, BESS);
            walk.p.lamps = LAMPS_KEPT;
            assert(valid(&walk.p));
        }
        if (hill) {
            walk.p.again = SECOND_DAWN | LAST_SHARED | 1 << JOURNEY_SHIFT | ALL_LIGHTS;
            walk.p.flagsOnMap[0] = (MapFlag){.x = 39, .z = -57, .set = true};
            walk.p.followFlag = 1;
            walk.pin = PERSONAL;
            assert(valid(&walk.p));
        } else if (chair) {
            Save after = beenEverywhere();
            after.clock = p.clock, after.riding = p.riding, after.sunhart = p.sunhart, after.apples = p.apples;
            after.news[2] = 0;
            resume(&walk, after);
            assert(valid(&walk.p));
            followSpot(&walk, site);
            assert(goal(&walk)->site == site);
        } else if (guest) {
            Save after = beenEverywhere();
            after.clock = p.clock, after.riding = p.riding, after.sunhart = p.sunhart, after.apples = p.apples;
            memset(after.heard, 0, sizeof after.heard);
            if (site == SUPPER_GUEST)
                after.heard[2] = ((1u << OUTING) - 1) << (OUT_BIT - 64);
            resume(&walk, after);
            assert(valid(&walk.p));
            followSpot(&walk, site);
            assert(goal(&walk)->site == site);
        } else if (cord) {
            walk.p.calls = (1u << TANGLE) | KNOT_DONE;
            trackQuest(&walk, Q_THURSDAY);
            assert(valid(&walk.p) && goal(&walk)->site == site);
        } else if (tender) {
            introduce(&walk, BESS);
            walk.p.lamps = LAMPS_KEPT;
            trackQuest(&walk, Q_VOYAGE);
            assert(valid(&walk.p) && goal(&walk)->site == site);
        } else if (boat) {
            Save after = beenEverywhere();
            after.clock = p.clock, after.riding = p.riding, after.sunhart = p.sunhart, after.apples = p.apples, after.lake = 0;
            after.x = 0, after.z = -27;
            resume(&walk, after);
            followSpot(&walk, site);
            assert(goal(&walk)->site == site);
        } else if (cart) {
            copyLead(&walk, Q_LAST_CART);
            if (site >= SCARLET_MITT)
                walk.p.lateCart |= AVIS_NOTE;
            if (site == SLATE_ARCH)
                walk.p.lateCart |= AVIS_WOOL;
            trackQuest(&walk, Q_LAST_CART);
            assert(goal(&walk)->site == site && valid(&walk.p));
        } else if (ferry) {
            copyLead(&walk, Q_BUTTON);
            trackQuest(&walk, Q_BUTTON);
            assert(goal(&walk)->site == site && valid(&walk.p));
        } else if (cup || door || bank || two || mile) { // From the map, or from the notice on the board
            followSpot(&walk, site);
            assert(goal(&walk)->site == site);
        } else if (trail) {
            walk.p.amber = site == HOOF_CHALK    ? HUB_MARK
                           : site == FERRY_BOOTS ? SAW_CHALK
                                                 : BOOT_MARK;
            trackQuest(&walk, Q_AMBER);
            assert(goal(&walk)->site == site && valid(&walk.p));
        } else if (court || stand || lift || barge) {
            if (barge)
                walk.p.amber = SAW_FAIR | HATCH_FREE;
            if (stand)
                walk.p.carriage = CART_OPEN;
            for (int i = 0; i < nlandmarks; ++i)
                if (landmarks[i].site == site)
                    walk.pin = i + 1;
            assert(walk.pin);
        } else if (wing) {
            walk.p.sail = site == LOW_CALL    ? SKY_BITS ^ WING_CALL
                          : site == HIGH_CALL ? SKY_BITS
                          : site == GILT_KID  ? FOUND_REEL
                                              : HEARD_KID;
            if (site == HIGH_CALL) {
                for (int i = 0; i < nlandmarks; ++i)
                    if (landmarks[i].site == site)
                        walk.pin = i + 1;
                assert(walk.pin);
            } else {
                trackQuest(&walk, Q_WINGS);
                assert(goal(&walk)->site == site);
            }
            assert(valid(&walk.p));
        } else if (lamp) {
            walk.p.lamps = LAMP_RUMOR + site - SALT_ROOST;
            trackQuest(&walk, Q_TERN);
            tendTern(&walk, true);
            assert(goal(&walk)->site == site);
        } else
            walk.pin = nlandmarks + 1 + site;
        followNeedle(&walk,site,-1);
        assert(nearest(&walk)==site);
        step(&walk,(Cmd){.hit=A,.held=A});
        if (cart) {
            assert(walk.page == TALK && walk.dialog == site && walk.p.tracked == Q_LAST_CART);
            assert(walk.p.lateCart == (unsigned)(2 << (site - THREE_BOWLS)) - 1 && valid(&walk.p));
            step(&walk, (Cmd){0});
            step(&walk, (Cmd){.hit = B});
            assert(walk.page == PLAY && walk.p.area == FIELD);
        } else if (ferry) {
            assert(walk.page == BUTTON_PAGE && walk.tub.mode == PLIMSOLLS_MAP && !walk.p.riding);
            step(&walk, (Cmd){.hit = B});
            assert(walk.page == PLAY && walk.p.tracked == Q_BUTTON && !walk.p.picnic &&
                   nearest(&walk) == site && valid(&walk.p));
        } else if (barge || site == TOLL_STAIR) {
            assert(walk.page == PLAY && walk.p.area == UNDERFAIR && !walk.p.riding &&
                   valid(&walk.p));
            assert(walk.p.amber & SAW_FAIR);
        } else if (court) {
            if (p.watch) {
                assert(walk.page == PLAY && walk.p.tracked == Q_BELL);
            } else {
                assert(walk.page == TALK && walk.dialog == site && offerWatch(&walk));
                step(&walk, (Cmd){.hit = Y});
                assert(walk.page == PLAY && walk.p.tracked == Q_SHADOW);
            }
            assert(!walk.pin && !walk.p.riding && valid(&walk.p));
            assert(walk.p.area == GREAT_HALL + (site - HALL_DOOR) &&
                   !solid(walk.p.area, walk.p.x, walk.p.z, .32f));
        } else if (chair) {
            assert(chairSat(&walk) == 3 && chairTried(&walk.p, 3) && !walk.p.riding && valid(&walk.p));
        } else if (guest) {
            assert(walk.page == TALK && walk.dialog == site && (site == SUPPER_GUEST ? supperHad(&walk.p) : outMet(&walk.p, 2)) && !walk.p.riding && valid(&walk.p));
        } else if (cord) {
            assert(walk.page == THURSDAY && walk.midway.mode == TIN_TALK &&
                   walk.p.thursday == KNOT_TICKET && !walk.p.riding && valid(&walk.p));
        } else if (tender) {
            assert(walk.page == SHIP_PAGE && walk.helm.mode == SEA_SIGN &&
                   !walk.p.passage && !walk.p.riding && valid(&walk.p));
        } else if (boat) {
            assert(walk.page == PLAY && walk.p.area == OSIER_TOWN && walk.p.lake == SAW_OSIER && !walk.p.riding && valid(&walk.p));
        } else if (door) {
            assert(walk.page == PLAY && walk.p.area == (site >= PARLOR_DOOR ? BUCKET_ROOM + site - PARLOR_DOOR : NET_LOFT + site - CALL_DOOR) && !walk.p.riding && valid(&walk.p));
        } else if (lift) {
            assert(walk.page == PLAY && walk.p.area == HOURWELL && !walk.p.riding &&
                   valid(&walk.p));
        } else if (stand) {
            assert(walk.page == CART_BOOK && walk.inspected == site && !walk.p.riding &&
                   valid(&walk.p));
        } else if (wing) {
            assert(walk.page == WIND_TALE && walk.inspected == site && valid(&walk.p));
        } else if (cup) {
            static const int clue[] = {CUP_RIM, KITE_SALT, LEDGER_CHALK, COPPER_TAP};
            assert(walk.page == TALK && walk.dialog == site && !walk.p.riding && !walk.pin);
            assert(walk.p.thirdCup == (CASE_BEGUN | ((unsigned)CASE_NOTE << clue[site - COLD_CUP])) &&
                   valid(&walk.p));
        } else if (lamp && site > SALT_ROOST) {
            assert(walk.page == PLAY && walk.tern.call);
            int start = walk.p.lamps;
            for (int i = 0; i < 500 && walk.p.lamps == start; i++)
                step(&walk, (Cmd){0});
            assert(walk.p.lamps == start + 1 && valid(&walk.p));
        } else if (hill) { // The flag is the player's own. It stays where it was put.
            assert(walk.page == TALK && walk.dialog == site && (walk.p.again & SAT_DOWN) && valid(&walk.p));
        } else
            assert(walk.page == TALK && walk.dialog == site && !walk.pin);
        count++;
    }
    printf("PASS %s reached from Brindlewick at %d departure times\n",sites[site].name,count);
}

static void pump(int area, float x, float z, int facts, int site) {
    Save p = {.area = area,
              .x = x,
              .z = z,
              .hp = 100,
              .placesRead = 1 << SPLIT_MILL,
              .works = UNDER_MILL | facts,
              .tracked = Q_WORKS};
    Game walk = {0};
    resume(&walk, p);
    assert(valid(&p));
    assert(goal(&walk)->site == site);
    followNeedle(&walk, site, -1);
    if (site == STAIR_DOOR) {
        step(&walk, (Cmd){.hit = A});
        assert(walk.p.area == RAIN_STAIR && valid(&walk.p));
        assert(goal(&walk)->site == DRIFTWOOD && walk.p.works == p.works);
    }
}
// Check the full stitched path at Rowan's clearance, independent
// of early corner turns. Include both directions around the orchard lake.
static void planChecks(Save p) {
    Game walk = {0};
    p.riding = 1;
    resume(&walk, p);
    Point start[NMARKS], next;
    float length;
    for (int i = 0; i < NMARKS; i++) {
        walk.pin = -1 - i;
        assert(guideTurn(&walk, &next, &length) && walk.guide.found);
        start[i] = walk.guide.bends[walk.guide.count - 1];
    }
    int count = 0, worst = 0;
    for (int i = 0; i < NMARKS; i++)
        for (int j = 0; j < NMARKS; j++) {
            if (i == j)
                continue;
            walk.p.x = start[i].x;
            walk.p.z = start[i].z;
            walk.pin = -1 - j;
            assert(nearbyPlace(&walk) == i);
            bool found = guideTurn(&walk, &next, &length) && walk.guide.found;
            if (!found)
                fprintf(stderr, "No plan %d to %d, %d nodes\n", i, j, walk.guide.explored);
            assert(found);
            Point a = start[i];
            for (int k = 0; k < walk.guide.count; k++) {
                Point b = walk.guide.bends[k];
                bool passable = footLine(FIELD, a, b, .49f);
                if (!passable)
                    fprintf(stderr, "Failed %d to %d via %.2f,%.2f -> %.2f,%.2f edge %d/%d\n",
                            i, j, a.x, a.z, b.x, b.z, k, walk.guide.count);
                assert(passable);
                a = b;
            }
            walk.p.x = a.x;
            walk.p.z = a.z;
            assert(nearbyPlace(&walk) == j);
            if (walk.guide.explored > worst)
                worst = walk.guide.explored;
            count++;
        }
    printf("PASS %d valley plans checked at gallop clearance, peak %d nodes per leg\n", count,
           worst);
}
// Pip and the bell form a narrow pinch point on the westward journey
// from the forge to the Kettle. The needle should turn before reaching it.
static void morningMarket(void) {
    Game walk = {0};
    Save p = {.hp=100, .clock=180*MINUTE_TICKS, .x=6.12f, .z=-.26f,
              .sunhart=MET_AMA|FED_ROWAN|COURIER, .apples=7};
    for(int mount=0;mount<2;mount++) {
        p.riding=mount;
        assert(valid(&p));
        resume(&walk,p);
        Site s=liveSite(&walk,PIP);
        assert(fabsf(s.x+1.52f)<.01f && fabsf(s.z+1.26f)<.01f);
        walk.pin=nlandmarks+1+INNKEEPER;
        followNeedle(&walk,INNKEEPER,-1);
        assert(nearest(&walk)==INNKEEPER);
    }
}
// The long recording takes the lift away from the Vault. Leave via
// the original stairs instead, with the star wheel still partly set.
static void backToTheDais(void) {
    Save midway = {.hp = 100, .area = ORRERY, .z = -14, .yaw = PI, .watch = WATCH_RECORDS,
                   .skyworks = SAW_ORRERY | SAW_CISTERN | SAW_RISE | SKY_FOUR | (2u << SKY_HAND)};
    assert(valid(&midway));
    Save falseFinish = midway;
    falseFinish.skyworks |= FIRED_POST;
    assert(!validSky(&falseFinish));
    Game walk = {0};
    resume(&walk, midway);
    assert(nearest(&walk) == SKY_STAIRS);
    step(&walk, (Cmd){.hit = A});
    assert(walk.p.area == GREAT_HALL && walk.page == PLAY && valid(&walk.p));
    assert(!occupied(&walk, GREAT_HALL, walk.p.x, walk.p.z, .32f));
    walk.p.yaw = PI / 2;
    for (int i = 0; i < 26 && nearest(&walk) != SUN_DAIS; ++i)
        step(&walk, (Cmd){.z = 1});
    assert(nearest(&walk) == SUN_DAIS);
    step(&walk, (Cmd){.hit = A});
    assert(walk.page == TALK && skyPass(&walk));
    step(&walk, (Cmd){.hit = Y});
    assert(walk.page == PLAY && walk.p.area == ORRERY && valid(&walk.p));
    assert(walk.p.skyworks == midway.skyworks && walk.p.watch == midway.watch && !walk.p.xp);
    assert(!occupied(&walk, ORRERY, walk.p.x, walk.p.z, .32f));
    puts("PASS leave and return under the sun dais with four lights and the wheel partly turned");
}

void walkingChecks(void) {
    morningMarket();
    backToTheDais();
    paths = peak = 0;
    for (int i = -1; i <= 1; i++) {
        pump(PUMP_HALL, 8 * i, i ? 0 : -10, 0, STAIR_DOOR);
        pump(PUMP_HALL, 8 * i, i ? 0 : -10, DRIFT_LIFTED | RAIN_RUNNING, LOCK_DOOR);
        pump(PUMP_HALL, 8 * i, i ? 0 : -10, DRIFT_LIFTED | BOTH_SEALS, ROYAL_SEAL);
        pump(PAPER_LOCK, i * 7, 11, 0, HELM);
        pump(PAPER_LOCK, i * 7, 11, POST_DELIVERED, LOCK_BACK);
        pump(FLOODGATE, i * 9, -10, DRIFT_LIFTED | BOTH_SEALS, SCHOOL_ROLL);
        pump(FLOODGATE, i * 9, -10, DRIFT_LIFTED | BOTH_SEALS | ROLL_READ, CHANNEL_FORK);
    }
    for (int i = -1; i <= 1; i += 2) {
        pump(RAIN_STAIR, 0, 10 * i, 0, DRIFTWOOD);
        pump(RAIN_STAIR, 5.2f, 6 * i, DRIFT_LIFTED, EAST_WHEEL);
        pump(RAIN_STAIR, -5.2f, 9 * i, DRIFT_LIFTED | RAIN_RUNNING, STAIR_BACK);
    }
    Game walk = {0};
    Save p = {.hp = 100,
              .x = 0,
              .z = -27,
              .flags = HEARD | ARMED | PRINTS | WOOD,
              .weapon = SWORD,
              .placesRead = (1 << BELL_CUT) - 1,
              .cutRead = (1 << (PASS_BOWL - BELL_CUT)) - 1,
              .shore = (1u << (LAUREL_POST - PASS_BOWL)) - 1,
              .passRead = (1u << (NMARKS - LAUREL_POST)) - 1};
    p.sunhart = MET_AMA | FED_ROWAN | COURIER;
    p.apples = 7;
    planChecks(p);
    for (int i = 0; i < NMARKS; i++) {
        p.riding = i % 2;
        resume(&walk, p);
        walk.pin = -1 - i;
        followNeedle(&walk, -1, i);
        walk.pin = 1;
        followNeedle(&walk, KEEPER, -1);
    }
    // Start off the gallop graph on ledges above the runners. The first
    // descent is one-way, the rest must use ordinary two-way trails.
    const Point crags[] = {{-60,-418},{-31,-354},{-35,-303},{67,-378},{-96,-382}};
    for (int i = 0; i < COUNT(crags); ++i) {
        p.x = crags[i].x;
        p.z = crags[i].z;
        for (int mounted = 0; mounted < 2; ++mounted) {
            p.riding = mounted;
            assert(valid(&p));
            resume(&walk, p);
            assert(walk.p.x == p.x && walk.p.z == p.z);
            walk.pin = -1 - BELL_CUT;
            followNeedle(&walk, -1, BELL_CUT);
        }
    }
    for (int i = 0; i < nlandmarks; i++) {
        int id = landmarks[i].site;
        p.area = sites[id].area;
        if (id == COURT_LIFT)
            liftFixture(&p);
        if (id == TOLL_STAIR || id == BARGE_STAIR)
            p.amber = SAW_FAIR | HATCH_FREE;
        if (id == LOW_CALL || id == HIGH_CALL)
            p.sail = SKY_BITS;
        if (id >= HALL_DOOR && id <= MESS_DOOR)
            p.watch = WATCH_GLASS;
        Point arrivalPoint = p.area == FIELD   ? (Point){0, -27}
                             : p.area == MARCH ? (Point){-47, 16}
                                               : arrival(gateAt(roadTo(p.area, FIELD)->site));
        // Walk the March once its three stairs have been set.
        p.march = p.area == MARCH ? 63 : 0;
        p.hold = p.area == MARCH ? HOLD_BITS : 0;
        if (p.march)
            p.knock |= ENTERED_BOUGH;
        p.x = arrivalPoint.x;
        p.z = arrivalPoint.z;
        p.riding = 0;
        resume(&walk, p);
        walk.pin = i + 1;
        followNeedle(&walk, id, -1);
    }
    p.area = FIELD;
    for (int i = 0; i <= STRANGER; i++) {
        p.x = 0;
        p.z = i % 2 ? -24 : 33;
        resume(&walk, p);
        walk.pin = nlandmarks + 1 + i;
        followNeedle(&walk, i, -1);
    }
    printf("PASS HUD: %d paths to selectable destinations, peak %d nodes\n", paths, peak);
}
