#ifdef NDEBUG
#undef NDEBUG
#endif
#include "room.h"
#include "pilot.h"
#include "charge.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

// Search connected free ground in 50 cm steps. Proximity alone isn't
// enough. A real player must be able to select each site from there.
enum { WIDTH = 256, POINTS = WIDTH * WIDTH };
static uint8_t seen[POINTS];
static int queue[POINTS];
// Too far for a flood. Each eighth of these is walked by a check of its own.
static int outlying[SITES], outlyingCount;
// The main reach check compares this inexpensive list with the actual
// flood, in site order. Each guide worker needs only its own walks.
static int fieldWalks(int *ids) {
    int count = 0;
    for (int i = 0; i < SITES; ++i)
        if (sites[i].area == FIELD &&
            (fabsf(sites[i].x) >= WIDTH / 4 || fabsf(sites[i].z - 25) >= WIDTH / 4))
            ids[count++] = i;
    return count;
}
// Used by the host Ledger only. Count direct prompts separately from
// conditional layout assertions, rowing tests and long guided walks.
static FILE *describeGrid;
static bool newOnes[SITES];
// Keep the first visit and the survey itself in the ordinary flood.
// After either settlement a traveler must be able to stand on the same
// connected ground and use the letter box or meet the goose, even with
// every older prompt still competing for A.
static bool breakfastAt(Game *g, int at, float x, float z) {
    g->p.x = x;
    g->p.z = z;
    unsigned turn = g->p.turn;
    bool ok = true;
    for (int coach = 0; coach < 2; ++coach) {
        g->p.turn = TURN_HERE | READ_ENDS | PAIR_PRINT |
                    (coach ? WITH_CORIN | SAW_GLASS | SET_GLASS | MAIL_COACH :
                             TURN_EAST | WITH_OLWEN | WOUND_HARES | STOPPED_HARES | DRY_WALK);
        assert(validTurn(&g->p) && lettersOpen(&g->p));
        ok &= !occupied(g, g->p.area, x, z, .32f) && nearest(g) == at;
    }
    g->p.turn = turn;
    return ok;
}

static void floodLayout(int area, float startZ, int chair) {
    int centerZ = outside(area) ? 25 : 0;
    int head = 0, tail = 0;
    memset(seen, 0, sizeof seen);
    // Snap the arrival to the nearest half-metre, not a whole metre
    // towards zero. Round the row before multiplying by the pitch.
    int start = (WIDTH / 2 + (int)roundf(2 * (startZ - centerZ))) * WIDTH + WIDTH / 2;
    assert((unsigned)start < POINTS);
    seen[start] = 1;
    queue[tail++] = start;
    Game g = {0};
    g.p.area = area;
    if (area == FIELD && !chair)
        g.p.amber = amberHousehold();
    if (area == UNDERFAIR) {
        g.p.amber =
            chair ? amberHousehold() & ~(IN_YARD | AMBER_RETURN | LED_ACROSS | COAXED | MET_IRIS)
                  : SAW_FAIR;
        settleFair(&g);
    }
    if (area == HOME) {
        g.p.flags = DEED | PAID | HATCH | BOSS;
        g.p.puzzle = 3;
        if (chair)
            g.p.room.item[READING_CHAIR] = chair;
    }
    if (area == INN) {
        g.p.x = sites[BLUE_JUG].x;
        g.p.z = sites[BLUE_JUG].z;
        assert(nearest(&g) != BLUE_JUG);
        tableFixture(&g.p, 4);
        assert(nearest(&g) == BLUE_JUG);
    }
    if (area == MERIDIAN)
        g.p.keeper = SAW_HERON | FREE_WINGS;
    if (inSkyworks(area) || area == NIGHT_ROOM) {
        g.p.keeper |=
            SAW_HERON | FREE_WINGS | HEARD_BARLEY | HEARD_THRONE | HEARD_BOTH | RAISED_WING;
        g.p.printer = SAW_NURSERY | BORROWED_GLASS;
    }
    g.p.watch |= MOULD_FREE | WATCH_GLASS;
    g.p.skyworks |= SAW_RISE | CATS_EYE;
    g.p.amber |= FAIR_SPAN;
    g.p.hold |= OWL_BADGE;
    g.p.tracks = TRACK_BITS;
    g.p.crypt = CRYPT_BITS;
    g.p.frost = FROST_BITS;
    g.p.briar = BRIAR_BITS;
    g.p.threads = DRAWER_OPEN; // Or nobody would be looking for a hat
    g.p.year = WHEEL_SEEN;
    g.p.wild = WILD_BITS;
    g.p.made = SAW_SNOWFAIR;
    g.p.flags |= HATCH; // Or nobody needs flying lessons
    // Early in the lessons, for the clocks. The office door has a check of its own.
    g.p.hop = area == HOP_HILL ? SAW_HILL | MET_BILLOW : area == SORTING_ROOM || area == OLD_ROAD || area == WARM_ROCK ? SAW_HILL | MET_BILLOW | EVERY_CLOCK | EVERY_FIND | EVERY_HILL_LAMP : 0;
    g.p.post = area == SORTING_ROOM || area == OLD_ROAD || area == WARM_ROCK ? POST_BITS : 0;
    g.p.warm = area == OLD_ROAD || area == WARM_ROCK ? WARM_BITS : 0;
    g.p.kinds = 0, g.p.winds = 0, g.p.peak = 0;
    g.p.roost = area == DRAGON_HOUSE ? ROOST_BUILT : 0;
    if (area == AIRING || area == REED_LOFT || area == DRAGON_HOUSE) {
        g.p.winds = WINDS_ASKED | EVERY_LABEL | EVERY_HOOK | SKY_PICKED | WINDS_TOLD;
        g.p.peak = PEAK_BITS;
        g.p.loft = FURL_ASKED | FURL_FOUND | FURL_HOME | REEDS_SING;
    }
    g.p.lake = SAW_OSIER | 7u * RAISED | 7u * SAW_LAKE | MY_BOAT;
    bool supper = area == INN || area == PEAR_YARD;
    bool returnVisit = area == NET_LOFT || area == GALLEY || supper;
    if (area == TALLRAIN || area == TRESTLE || area == FARSTEP || area == SHIP_DECK || area == SUNDRIFT || area == UNDERGLASS || returnVisit) {
        g.p.passage = CASE_BEGUN|RIGGED|FED_CREW|ADRIFT|GUESSED_WEIGHT|NEEDLE_TEST|TRUE_NORTH|
                      ROUND_SPIT|FIRST_VOYAGE|IRON_DRAW|KEPT_COURSE|63u*CASE_NOTE;
        g.p.tallrain = SAILED_EAST|FERRY_SHEET|TALL_CHART|THREE_MUFFLES|NEW_CHANNEL|FERRY_HOME;
        if (area == TRESTLE || area == FARSTEP || area == SHIP_DECK || returnVisit) {
            g.p.sundrift = FOUND_SANDS|MET_TAVI|TWIN_SHADE|UNDER_SAND|LATCH_FOUR|SPARE_TOOTH|SUN_GARDEN;
            if (area == TRESTLE)
                g.p.quay = CASE_BEGUN;
            if (area == FARSTEP || area == SHIP_DECK || returnVisit)
                g.p.quay = CASE_BEGUN | 63u*CASE_NOTE | QUAY_LINKS | HOUSE_THEORY | RED_THREAD | NAMES_DRY | NAME_PROW;
            if (area == FARSTEP)
                g.p.farstep = FOUND_FARSTEP;
            if (supper) {
                g.p.calls |= 1u << TANGLE;
                g.p.sleeve = HELD_THE_END | HOME_SLEEVE | TIDE_SLEEVE | SHIP_SLEEVE |
                             NETTLE_SAILED | SAILED_TOGETHER;
                g.p.pearYard = area == PEAR_YARD ? PEAR_GATE : 0;
            }
            if (returnVisit)
                g.p.farstep = FOUND_FARSTEP | FORK_READY | STRAPS_CUT | HORN_TRAIL;
        }
        if (area == SUNDRIFT || area == UNDERGLASS)
            g.p.sundrift = FOUND_SANDS|MET_TAVI|TWIN_SHADE|UNDER_SAND;
    }
    g.p.school=ENTERED_GLASS|MET_CRESS|SCHOOL_LESSONS;
    if (area == DROWNED_STAGE)
        g.p.curtain = TOOK_HOOD | REED_SPOOL | LIFELINE | SAW_STAGE;
    if (area == ASHBANK)
        g.p.ashbank = FOUND_ASHBANK;
    if (inPalace(area))
        upTheTower(&g.p);
    if (area == CINDER_CUT)
        g.p.ashbank = FOUND_ASHBANK | FOUND_CUT;
    if (inFurnace(area) || inAudience(area)) {
        g.p.ember |= ENTERED_EMBER;
        g.p.ashbank = BREAD_DELIVERED;
        g.p.bellows = GREY_DELIVERED;
        g.p.debt = HEARING_SETTLED;
        g.p.furnace = DAWN_JAWS | SAW_STORE | SAW_BEDS;
        g.p.audience = INTO_RELAY | SEEN_WALK;
    }
    if (inAbbey(area)) {
        g.p.ashbank = BREAD_DELIVERED;
        g.p.bellows = GREY_DELIVERED;
        g.p.debt = CASE_BEGUN | ENTERED_NAVE | UP_TO_PRISM | AT_THE_WELL;
    }
    if (greyWalk(area)) {
        g.p.ashbank = BREAD_DELIVERED;
        g.p.bellows = GREY_ARRIVAL | MET_PELLEN | HELD_PACK | OPENED_PACK | SEEN_BELLOWS |
                      SEEN_UPPER | MET_NERIS | BOTH_HEARTS | SAW_RETURN | SHORT_LIFT;
    }
    g.p.ember = EMBER_BITS;
    g.p.deep = DEEP_BITS;
    g.p.coast = COAST_BITS;
    g.p.city = CITY_BITS;
    g.p.minuteCase = CASE_BEGUN;
    g.p.trials = YARD_ENTERED;
    if (area == WEIGH_HOUSE || aboardShip(area) || area == TALLRAIN || area == TRESTLE || area == FARSTEP || area == SUNDRIFT || area == UNDERGLASS)
        g.p.lamps = LAMPS_KEPT;
    g.p.table = TABLE_BITS & ~RETURNED_HOURS;
    g.p.again = SECOND_DAWN;
    g.p.cottage = 127 | POND_DUG; // Porch, posts and all
    // One favor at a time. The pies are eaten long before the goose turns up.
    enum { ALL_FAVORS = 7 | 63 * DID_FAVOR, SETTLED = ALL_FAVORS | PARTNER | ALL_READY | MOVED_IN };
    g.p.club = IN_CLUB | 60u << (CLUB_MARKS + 14); // Every trail, rock and bed
    g.p.frames = READ_FRAMES;
    g.p.gully = READ_GULLY | ENTERED_GULLY | (area == GULLY && chair ? SAW_MA | BEAT_MA : 0); // Before, and after
    g.p.company = area == HOME || chair == -2 ? SETTLED : chair == -1 ? 7 | 2 * DID_FAVOR | DID_FAVOR << 2 : 7;
    if (chair == -2)
        g.p.clock = 4 * 60 * MINUTE_TICKS; // Ten o'clock, in the garden
    if (area == BIG_ROOM || area == BACK_YARD || area == HOME) // Everybody's friend, and nobody out for a walk
        g.p.flags |= DEED, g.p.pets = 7u * MET_PET | 4u << BOND | 4u << (BOND + 3) | 4u << (BOND + 6);
    if (area == BIG_ROOM || area == SNUG) // And a fire in, so that there's somebody to see
        g.p.flags |= DEED, g.p.snug = SAW_SNUG | LIT_ONCE | FIRE_LIT;
    g.p.second = hollowOf(area) >= 0 && chair ? SECOND_BITS : SECOND_BITS & ~(unsigned)(15 * SETTLED_IT | 15 * SANG_IT); // At work, and asleep
    if (area == TREASURE_HALL) // With things on show, and somebody come to look at them
        g.p.flags |= DEED, g.p.arms = SAW_CELLAR | MET_VELVET, g.p.oddities = 7, g.p.clock = 5 * 60 * MINUTE_TICKS;
    if (area == HOME) // Everybody in the book, and somewhere to read it
        g.p.room.item[BOOK_STAND] = chair == BAY_LAST ? BAY_FIRST : BAY_LAST;
    g.p.court = COURT_BITS;
    g.p.choir = CHOIR_BITS & ~(BELL_CHOSEN | TOLD_JOSS);
    if (area == MARCH) {
        // Both landings must be walkable and selectable in the survey.
        // A geometry flood by itself can cross a boat still out of place.
        g.p.march |= ENTERED_MARCH | ROW_SET;
        assert(siteStands(&g, QUAY_LINE) && !siteStands(&g, STEP_LINE));
        g.p.march |= ANSWERED_BLUE | MET_POLLARD | MARKET_SET;
        assert(siteStands(&g, QUAY_LINE) && siteStands(&g, STEP_LINE));
    }
    g.p.isles = LOOKED_UP * 2 - 1;
    g.p.teapot = MET_MIZZLE * 2 - 1;
    g.p.wave = area >= DAWDLE ? (SAW_HIGH_TIDE * 2 - 1) | FOUND_SIXTH | SIXTH_UP : SAW_HIGH_TIDE * 2 - 1;
    g.p.playtime = area >= TOPSY ? (IN_LINE * 2 - 1) | FOUND_SEVENTH | SEVENTH_UP : area >= DAWDLE ? MET_THIMBLE * 2 - 1 : 0;
    g.p.topsy = area >= UM ? (SAW_TOPSIDE * 2 - 1) | FOUND_EIGHTH | EIGHTH_UP : area >= TOPSY ? SAW_TOPSIDE * 2 - 1 : 0;
    g.p.um = area >= DARK_BIT ? (SAW_CUPBOARD * 2 - 1) | FOUND_NINTH | NINTH_UP : area >= UM ? SAW_CUPBOARD * 2 - 1 : 0;
    g.p.skyful = area >= DARK_BIT ? ASKED_SKY | ALL_INVITED | SAW_DARK : 0;
    // A separate survey with the table, practice line and both trays.
    // Check approach and collision with them all present together.
    if (area == FIELD && chair == -3) {
        g.p.flags |= DEED;
        g.p.riverCase = CASE_BEGUN;
        for (int i = RIVER_CASE; i <= SWEET_TRAY; ++i)
            assert(riverSite(&g.p, i));
    }
    // Invitations appear in older rooms and on familiar roads. Keep testing
    // the first visit on this flood. Try the same ground again with
    // the invitation present, including all the old competing prompts.
    int late = area == FIELD ? KETTLE_LIGHT : area == BELLWATER ? BELLWATER_LIGHT :
               area == ASHBANK ? BREAD_STOOL : area == FIRST_FURNACE ? WEST_FLUE :
               area == RELAY_ROOM ? BRASS_CRADLE : -1;
    int post = area == FIELD ? TURN_WAYSIDE : area == BELLWATER ? TURN_RIVERSIDE :
               area == HARES_TURN ? TURN_BARROW : -1;
    // Try both sides of the closest competing prompt. One lucky point
    // on the half-metre grid isn't enough for either interaction.
    const int nearby[] = {area == FIELD ? KETTLE_BOX : area == BELLWATER ? ROADHOUSE_BOX : GOOSE_TABLE,
                          area == FIELD ? DOOR : area == BELLWATER ? SALE_BOARD : TURN_TABLE};
    int stands[] = {0, 0};
    if (area == HARES_TURN) {
        g.p.lateCart = AVIS_NOTE | AVIS_SIGN | AVIS_HERE | AVIS_HOME | 42 * AVIS_CART;
        g.p.roadLamps = LAMP_AGREED | NIGHT_RUN | AT_KETTLE * TIN_MITT | AT_BELLWATER * TIN_CUP;
        g.p.turn = TURN_HERE;
    }
    Game arrived;
    if (late >= 0) {
        arrived = g;
        if (area == FIELD || area == BELLWATER)
            arrived.p.lateCart = AVIS_NOTE | AVIS_SIGN | AVIS_HERE | AVIS_HOME | 42 * AVIS_CART;
        else
            upTheTower(&arrived.p);
    }
    Game signedRoad;
    if (post >= 0) {
        signedRoad = late >= 0 ? arrived : g;
        signedRoad.p.roadLamps = LAMP_AGREED | NIGHT_RUN | AT_KETTLE * TIN_MITT | AT_BELLWATER * TIN_CUP;
        if (area == HARES_TURN)
            signedRoad.p.turn |= WITH_CORIN | SAW_GLASS | SET_GLASS | READ_ENDS | PAIR_PRINT | MAIL_COACH;
    }
    int direct[SITES] = {0};
    bool reached[SITES] = {0};
    bool excluded[SITES] = {0};
    for (int i = JUNIPER; i < SITES; i++) // Not today, but another layout has it
        reached[i] = !companyOpen(&g.p, i) || !clubOpen(&g.p, i) || !gullyOpen(&g.p, i) || !hollowOpen(&g.p, i) ||
                     (i >= RIVER_CASE && i <= SWEET_TRAY && !riverSite(&g.p, i));
    if (describeGrid)
        memcpy(excluded, reached, sizeof reached);
    static const int dir[] = {-1, 1, -WIDTH, WIDTH};
    while (head < tail) {
        int q = queue[head++];
        float x = (q % WIDTH - WIDTH / 2) * .5f, z = (q / WIDTH - WIDTH / 2) * .5f + centerZ;
        g.p.x = x;
        g.p.z = z;
        int site = nearest(&g);
        if (describeGrid && site >= 0) {
            assert(site < SITES);
            direct[site]++;
        }
        // Both places use ground reached by an ordinary walk. They
        // become selectable at different stages after the delivery.
        if (area == FIELD) {
            for (int i = DUCK_PRESS; i <= ONION_BENCH; ++i) {
                if (reached[i] || dist(x - sites[i].x, z - sites[i].z) >= TALK_RANGE)
                    continue;
                unsigned cart = g.p.wheel, lid = g.p.lid;
                g.p.wheel = MET_JEMIMA | RIM_UNIT * CRATE_RIM | ON_AXLE | GOODS_IN | CART_UNIT * CART_TICKS;
                g.p.lid = PIP_DESIGN | EXTRA_LID | (i == ONION_BENCH ? LID_LEVEL : 0);
                reached[i] = !occupied(&g, area, x, z, .32f) && nearest(&g) == i;
                if (i == ONION_BENCH && reached[i]) {
                    g.p.lid |= MARN_FED;
                    assert(nearest(&g) == i);
                }
                g.p.wheel = cart;
                g.p.lid = lid;
            }
        }
        int market = area == FIELD ? BUCKET_STALL : area == WINDMERE ? RAIN_CUPS : -1;
        if (market >= 0 && !reached[market] && dist(x - sites[market].x, z - sites[market].z) < TALK_RANGE) {
            unsigned k = g.p.wheel;
            g.p.wheel = area == FIELD ? MET_JEMIMA | LIFT_RIM * RIM_UNIT | ON_AXLE : RAIN_EAR;
            if (nearest(&g) == market) {
                if (area == FIELD) {
                    g.p.wheel |= GOODS_IN | CART_TICKS * CART_UNIT;
                    assert(nearest(&g) == market);
                }
                reached[market] = true;
            }
            g.p.wheel = k;
        }
        if (post >= 0) {
            assert(site != post);
            assert(site != nearby[0]);
            for (int i = 0; i < COUNT(nearby); ++i) {
                int at = nearby[i];
                if (stands[i] < 3 && dist(x - sites[at].x, z - sites[at].z) < TALK_RANGE)
                    stands[i] += breakfastAt(&signedRoad, at, x, z);
            }
            if (!reached[post] && dist(x - sites[post].x, z - sites[post].z) < TALK_RANGE) {
                signedRoad.p.x = x;
                signedRoad.p.z = z;
                reached[post] = !occupied(&signedRoad, area, x, z, .32f) && nearest(&signedRoad) == post;
            }
        }
        if (late >= 0) {
            assert(site != late);
            if (!reached[late] && dist(x - sites[late].x, z - sites[late].z) < TALK_RANGE) {
                arrived.p.x = x;
                arrived.p.z = z;
                reached[late] = !occupied(&arrived, area, x, z, .32f) && nearest(&arrived) == late;
            }
        }
        if (area == FIELD && !reached[SALT_TENDER] && fabsf(x-sites[SALT_TENDER].x) < TALK_RANGE &&
            fabsf(z-sites[SALT_TENDER].z) < TALK_RANGE) {
            int lamps = g.p.lamps;
            g.p.lamps = LAMPS_KEPT;
            reached[SALT_TENDER] = !occupied(&g, area, x, z, .32f) && nearest(&g) == SALT_TENDER;
            g.p.lamps = lamps;
        }
        // Try each cord with the cart in residence, from the original
        // connected ground. A traveling fair cannot open a shortcut.
        for (int i = TIN_SALT; i <= TIN_ECHO; ++i)
            if (area == sites[i].area && !reached[i] &&
                fabsf(sites[i].x - x) < TALK_RANGE && fabsf(sites[i].z - z) < TALK_RANGE) {
                unsigned calls = g.p.calls, ticket = g.p.thursday;
                g.p.calls |= (1u << TANGLE) | KNOT_DONE;
                g.p.thursday = KNOT_TICKET | SOCK_STAMP | ((unsigned)(i - TIN_SALT) * CART_TOWN);
                assert(validThursday(&g.p) && thursdaySite(&g.p, i));
                reached[i] = !occupied(&g, area, x, z, .32f) && nearest(&g) == i;
                g.p.calls = calls;
                g.p.thursday = ticket;
            }
        if (area == DRILL_YARD) {
            // Keep every unarmed stop. Then ask again on the very same
            // patch of connected ground with Talla's kit.
            assert(!(g.p.flags & ARMED) && site != HAMMER_TREAD);
            if (!reached[HAMMER_TREAD]) {
                g.p.flags |= ARMED;
                g.p.weapon = SWORD;
                assert(hammerOpen(&g.p));
                reached[HAMMER_TREAD] = !occupied(&g, area, x, z, .32f) && nearest(&g) == HAMMER_TREAD;
                g.p.flags &= ~ARMED;
                g.p.weapon = 0;
            }
        }
        // Each snow clue disappears when taken. Check the next from
        // connected ground with the real interaction priorities.
        if (area == SNOW_FAIR || area == SHED_ROOM) {
            const unsigned loop = FOX_MISSING | FOX_WOOL | LOOP_DYE;
            const unsigned when[] = {FOX_MISSING, FOX_MISSING, loop, loop | FOX_TUCK, loop | FOX_TUCK | FOX_PRINT};
            _Static_assert(COUNT(when) == FOX_DEN - BRAID_RACK + 1, "cover each stop");
            const unsigned flags = g.p.flags, before = g.p.braid;
            g.p.flags |= DEED;
            for (int i = BRAID_RACK; i <= FOX_DEN; ++i)
                if (area == sites[i].area && !reached[i]) {
                    g.p.braid = when[i - BRAID_RACK];
                    assert(validBraid(&g.p) && braidSite(&g.p, i));
                    reached[i] = !occupied(&g, area, x, z, .32f) && nearest(&g) == i;
                }
            g.p.flags = flags;
            g.p.braid = before;
        }
        if (area == WEIGH_HOUSE) {
            const unsigned first = CASE_BEGUN | CASE_NOTE * CASE_NOTES | CUP_PAIRS | FOUND_HOIST | WEIGHED_IN;
            const unsigned back = first | BOTH_THREADS | LOWER_PIN | LEFT_DRUM | RIGHT_DRUM |
                                  MAUD_SAFE | MAUD_SAID | TEA_TOGETHER;
            for (int i = SCALE_OUT; i <= BIRTH_TABLE; ++i)
                if (!reached[i]) {
                    g.p.thirdCup = i < MAUD ? first : i == BIRTH_TABLE ? back | DOOR_HUNG : back;
                    assert(validCup(&g.p) && thirdSite(&g.p, i));
                    reached[i] = !occupied(&g, area, x, z, .32f) && nearest(&g) == i;
                }
            g.p.thirdCup = 0;
        }
        if (area == FIELD && !reached[ROOST_DOOR]) {
            // Talla marks the site after the storm. Restore the original
            // village layout for every other house and job in the survey.
            unsigned flags = g.p.flags, peak = g.p.peak;
            g.p.flags |= DEED;
            g.p.peak = PEAK_BITS;
            reached[ROOST_DOOR] = nearest(&g) == ROOST_DOOR;
            g.p.peak = peak;
            g.p.flags = flags;
        }
        if (area == FIELD && !reached[SNOW_HEAP]) { // There's a heap when there's snow
            int clock = g.p.clock, day = g.p.sunrises;
            g.p.clock = 6 * 60 * MINUTE_TICKS, g.p.sunrises = 8;
            reached[SNOW_HEAP] = skyOpen(&g.p, SNOW_HEAP) && nearest(&g) == SNOW_HEAP;
            g.p.clock = clock, g.p.sunrises = day;
        }
        if (area == BELLWATER || area == ROADHOUSE) {
            // The sale board goes when the key does, and the garden arrives.
            g.p.inn = INN_BITS & ~(TEA_TODAY | BLOOM_TODAY);
            unsigned knock = g.p.knock, hold = g.p.hold;
            g.p.knock |= MET_TANSY | MET_JOSS;
            g.p.hold |= MET_DOT;
            int mine = nearest(&g);
            g.p.knock = knock;
            g.p.hold = hold;
            g.p.inn = area == ROADHOUSE ? SAW_INN : 0;
            if (mine >= 0)
                reached[mine] = true;
        }
        if (area >= KINGS_REST && area <= BAD_WINTER) {
            // Before everybody has been fetched, and again while they're all sitting down.
            const unsigned done = g.p.table, during[] = {ASKED_CHAIRS | ENTERED_ROUND, ((KING_WOKE << 1) - 1)};
            for (int k = 0; k < 2; k++) {
                g.p.table = during[k];
                int mine = nearest(&g);
                if (mine >= 0)
                    reached[mine] = true;
            }
            g.p.table = done;
        }
        if (blooming(area) || area == SPINE) { // Whichever season it is, and wherever the leaf's got to
            for (int k = 0; k < SEASONS + LEAF_HOPS; k++) {
                g.p.year = k < SEASONS ? WHEEL_SEEN | 7 * YEAR_FOUND | 7 * YEAR_HUNG | YEAR_TURNS | (unsigned)k << YEAR_NOW : WHEEL_SEEN;
                g.turning.hop = k < SEASONS ? 0 : k - SEASONS;
                int mine = nearest(&g);
                if (mine >= 0)
                    reached[mine] = true;
            }
            g.p.year = WHEEL_SEEN, g.turning.hop = 0;
        }
        if (area == HALFWAY) { // Before they're in, when they are, and when there are only six
            const unsigned done = g.p.teapot, when[] = {SHEEP_HOME * 2 - 1, FIFTH_UP * 2 - 1};
            for (int k = 0; k < 2; k++) {
                g.p.teapot = when[k];
                int mine = nearest(&g);
                if (mine >= 0)
                    reached[mine] = true;
            }
            g.p.teapot = done;
        }
        if (area == HOP_HILL || area == SORTING_ROOM || area == OLD_ROAD) { // The post, at every step
            const Save kept = g.p;
            g.p.warm = 0;
            const unsigned met = ASKED_POST | SAW_OFFICE | MET_SORTER, walking = met | SORTED_POST | SAW_OLD_ROAD;
            for (int k = -1; k < POST_LAMPS; k++) {
                if (k > 0 && area != OLD_ROAD)
                    break;
                g.p.hop = SAW_HILL | MET_BILLOW | EVERY_CLOCK | EVERY_FIND | EVERY_HILL_LAMP;
                g.p.post = k < 0 ? met : walking | (((unsigned)POST_LIT << k) - POST_LIT);
                int mine = occupied(&g, area, x, z, .32f) ? -1 : nearest(&g);
                if (mine >= 0)
                    reached[mine] = true;
            }
            g.p = kept;
        }
        if (area == WARM_ROCK) { // The taps, before anybody's comfortable
            const unsigned done = g.p.warm;
            g.p.warm = GOT_REPLY | SAW_WARM | MET_SCORCH;
            int mine = occupied(&g, area, x, z, .32f) ? -1 : nearest(&g);
            if (mine >= 0)
                reached[mine] = true;
            g.p.warm = done;
        }
        if (area == WARM_ROCK || area == HOP_HILL || area == BELLBOUGH || area == BLACKROOT || area == WINDMERE || area == BELLWATER || area == SPINE) { // Six dragons, out, up on the hill, and home
            static const unsigned when[] = {KINDS_ASKED, KINDS_ASKED | EVERY_NOTE, KIND_BITS};
            const unsigned done = g.p.kinds;
            const int day = g.p.sunrises;
            for (int k = 0; k < 3; k++) {
                g.p.kinds = when[k], g.p.sunrises = 0;
                int mine = occupied(&g, area, x, z, .32f) ? -1 : nearest(&g);
                if (mine >= 0)
                    reached[mine] = true;
            }
            g.p.kinds = done, g.p.sunrises = day;
        }
        if (area == HOP_HILL) { // And everybody who's been fetched down
            const unsigned done = g.p.winds;
            const unsigned calm = g.p.peak;
            g.p.winds = WINDS_ASKED | EVERY_LABEL, g.p.peak = PEAK_BITS;
            int mine = occupied(&g, area, x, z, .32f) ? -1 : nearest(&g);
            if (mine >= 0)
                reached[mine] = true;
            g.p.winds = done, g.p.peak = calm;
        }
        if (area == TRAINING) { // Once somebody's good enough for the best cap
            const Save kept = g.p;
            g.p.badges = GRADUATED, g.p.bestBout = 900, g.p.blades = 60;
            int mine = occupied(&g, area, x, z, .32f) ? -1 : nearest(&g);
            if (mine >= 0)
                reached[mine] = true;
            g.p = kept;
        }
        if (area == HIGH_TIDE) { // While it's cross, and when it isn't
            const unsigned done = g.p.wave;
            g.p.wave = (SAW_PLUG * 2 - 1) | FED_PLUG;
            int mine = nearest(&g);
            if (mine >= 0)
                reached[mine] = true;
            g.p.wave = done;
        }
        bool visited = false; // Whoever's down for the day, and Nought
        for (int i = DAY_OUT; i <= SUPPER_GUEST; i++)
            visited |= sites[i].area == area;
        if (visited) {
            const Save kept = g.p;
            g.p.skyful = DREW_US;
            g.p.heard[2] = ((1u << OUTING) - 1) << (OUT_BIT - 64);
            int mine = nearest(&g);
            if (mine >= 0)
                reached[mine] = true;
            g.p = kept;
        }
        if (area == DARK_BIT) {
            const unsigned done = g.p.skyful;
            g.p.skyful |= SAW_SHUSH | TOLD_SHUSH;
            int mine = nearest(&g);
            if (mine >= 0)
                reached[mine] = true;
            g.p.skyful = done;
        }
        if (area == BACK_CUPBOARD) {
            const unsigned done = g.p.um;
            g.p.um = (SAW_CUPBOARD * 2 - 1) | SAW_BUNNY | NAMED_BUNNY;
            int mine = nearest(&g);
            if (mine >= 0)
                reached[mine] = true;
            g.p.um = done;
        }
        if (area == TOPSIDE) {
            const unsigned done = g.p.topsy;
            g.p.topsy = (SAW_TOPSIDE * 2 - 1) | SAW_CHANDELIER | DANCED;
            int mine = nearest(&g);
            if (mine >= 0)
                reached[mine] = true;
            g.p.topsy = done;
        }
        if (area == LONG_HALLWAY) {
            const unsigned done = g.p.playtime;
            g.p.playtime = (IN_LINE * 2 - 1) | SAW_HEADWIND | SAID_SORRY;
            int mine = nearest(&g);
            if (mine >= 0)
                reached[mine] = true;
            g.p.playtime = done;
        }
        if (area == STARLESS) { // With everybody there: the gap, the counting and the drawing
            for (int k = 0; k < 3; k++) {
                const unsigned skies[] = {0, HID_WELL, HID_WELL | COUNTED_TEN};
                const Save kept = g.p;
                g.p.skyful = ASKED_SKY | ALL_INVITED | SAW_DARK | skies[k];
                int mine = nearest(&g);
                if (mine >= 0)
                    reached[mine] = true;
                g.p = kept;
            }
        }
        if (area == STARLESS) {
            const unsigned done = g.p.isles, met = HEARD_COUNT * 2 - 1; // While they're hiding, and while one's running
            for (int k = 0; k < CHASES; k++) {
                g.p.isles = met | k * RAN_OFF;
                int mine = nearest(&g);
                if (mine >= 0)
                    reached[mine] = true;
            }
            g.p.isles = done;
            const unsigned pot[] = {0, ASKED_POT}; // And while the kettle isn't on yet
            for (int k = 0; k < 2; k++) {
                g.p.teapot = pot[k];
                int mine = nearest(&g);
                if (mine >= 0)
                    reached[mine] = true;
            }
            g.p.teapot = MET_MIZZLE * 2 - 1;
            for (int i = 0; i < 4; i++) // From stone to stone. tests/isles.c does the jumping
                for (int k = 2; k <= 16; k++) {
                    int next = q + dir[i] * k;
                    float u = (next % WIDTH - WIDTH / 2) * .5f, v = (next / WIDTH - WIDTH / 2) * .5f + centerZ;
                    if (next < 0 || next >= POINTS || seen[next] || fabsf(u - x) > .5f * k || solid(area, u, v, .32f))
                        continue;
                    seen[next] = true;
                    queue[tail++] = next;
                }
        }
        if (area >= SWEET_SHOP && area <= CLOCK_ROOM) {
            // Before anybody has been found, when all but one have, and with everyone asleep.
            const unsigned during[] = {63, 63 | (ALL_KITTENS & ~((unsigned)FOUND_KITTEN << CAT_HOUSE)), 63 | ALL_KITTENS | MET_TIBB | CATS_HOME};
            for (int k = 0; k < 3; k++) {
                g.p.homes = during[k];
                int mine = nearest(&g);
                if (mine >= 0)
                    reached[mine] = true;
            }
        }
        if (area == MERIDIAN)
            for (int m = MOON_SOCKET; m <= SUN_SOCKET; m++)
                if (atMirror(m, x, z) && dist(sites[m].x - x, sites[m].z - z) < .5f)
                    reached[m] = true;
        if (site >= 0 && dock(site) && !reached[site]) {
            Point to = landing(site);
            assert(!solid(area, to.x, to.z, .32f));
            int node =
                (WIDTH / 2 + (int)roundf(to.z * 2)) * WIDTH + WIDTH / 2 + (int)roundf(to.x * 2);
            if (!seen[node]) {
                seen[node] = 1;
                queue[tail++] = node;
            }
        }
        if (site >= 0)
            reached[site] = true;
        for (int i = 0; i < 4; i++) {
            int next = q + dir[i];
            if (next < 0 || next >= POINTS || seen[next])
                continue;
            float u = (next % WIDTH - WIDTH / 2) * .5f,
                  v = (next / WIDTH - WIDTH / 2) * .5f + centerZ;
            if (fabsf(u - x) > .5f || solid(area, u, v, .32f) || occupied(&g,area, u, v, .32f) ||
                solid(area, (x + u) * .5f, (z + v) * .5f, .32f))
                continue;
            seen[next] = true;
            queue[tail++] = next;
        }
    }
    if (post >= 0) {
        for (int i = 0; i < COUNT(nearby); ++i) {
            if (stands[i] < 3)
                fprintf(stderr, "Only %d positions for %s on the open road\n", stands[i], sites[nearby[i]].name);
            assert(stands[i] >= 3);
        }
        reached[nearby[0]] = true;
    }
    for (int i = SWAN_FEATHER; area == OSIER_TOWN && i < SUNK_ROOF + SUNK_ROOFS; i++) // By boat. The rowing's in homecoming.c
        for (int k = 0; k < 16; k++)
            reached[i] |= boatClear(sites[i].x + 1.2f * sinf(k * PI / 8), sites[i].z + 1.2f * cosf(k * PI / 8));
    if (describeGrid) {
        fprintf(describeGrid, "Grid\t%d\t%d\t%d\n", area, chair, tail);
        for (int i = 0; i < SITES; i++)
            if (direct[i])
                fprintf(describeGrid, "Stand\t%d\t%d\t%d\t%d\n", area, chair, i, direct[i]);
            else if (reached[i] && !excluded[i] && sites[i].area == area)
                fprintf(describeGrid, "Alternate\t%d\t%d\t%d\n", area, chair, i);
    }
    for (int i = JUNIPER; i < SITES; i++)
        newOnes[i] |= companyOpen(&g.p, i) && clubOpen(&g.p, i) && gullyOpen(&g.p, i) && hollowOpen(&g.p, i) && sites[i].area == area &&
                      (i < RIVER_CASE || i > SWEET_TRAY || riverSite(&g.p, i));
    for (int i = 0; i < SITES; i++) {
        int home = i >= HOBB && i <= TOLL_RULE ? liveSite(&g, i).area : sites[i].area;
        if (home == area && !reached[i]) {
            // Preserve half-metre coverage in the central square. For
            // outlying sites walk there from the start with the live guide.
            if (area == FIELD && (fabsf(sites[i].x) >= WIDTH / 4 ||
                                   fabsf(sites[i].z - centerZ) >= WIDTH / 4)) {
                // The second layout changes only the people beside the
                // cart. The guide creates a fresh traveler of its own.
                if (!chair)
                    outlying[outlyingCount++] = i;
                continue;
            }
            fprintf(stderr, "No route to %s in area %d, layout %d\n", sites[i].name, area, chair);
            assert(reached[i]);
        }
    }
}

static void flood(int area, float startZ) {
    floodLayout(area, startZ, 0);
    if (area == HOME)
        for (int at = BAY_FIRST; at <= BAY_LAST; at++)
            floodLayout(area, startZ, at);
}

static void roadsCheck(void) {
    for (int i = 0; i < SITES; i++) {
        const Gate *gate = gateAt(i);
        if (!gate)
            continue;
        assert(gate->site == i && gateAt(gate->other) && gateAt(gate->other)->other == i);
        int area = sites[i].area;
        assert(outside(area) && gate->dx * gate->dx + gate->dz * gate->dz == 1);
        Point p = arrival(gate);
        assert(!solid(area, p.x, p.z, .66f) && !occupied(NULL,area, p.x, p.z, .66f));
        assert(clear(area, p.x, p.z, sites[i].x, sites[i].z));
        Save arriving = {.area = area, .x = p.x, .z = p.z};
        assert(nearbyDistrict(&arriving, 3.9f) == -1);
        assert(nearbyDistrict(&arriving, 4.1f) == sites[gate->other].area);
        assert(!gateBlocked(area, sites[i].x, sites[i].z, .49f));
        for (int side = -1; side <= 1; side += 2) {
            float x = sites[i].x + gate->dz * 2.085f * side;
            float z = sites[i].z + gate->dx * 2.085f * side;
            assert(gateBlocked(area, x, z, .32f));
            assert(!gateBlocked(area, x + gate->dx, z + gate->dz, .32f));
            assert(gateBlocked(area, x + gate->dx, z + gate->dz, .49f));
        }
    }
    for (int a = 0; a < AREAS; a++)
        for (int b = 0; b < AREAS; b++) {
            if (!outside(a) || !outside(b))
                continue;
            int here = a;
            for (int hop = 0; hop < AREAS && here != b; hop++) {
                int at = roadTo(here, b)->site;
                const Gate *step = gateAt(at);
                // The March has doors instead of an arch, one at each end of the fort.
                assert((step || at == HOLD_DOOR || at == MARCH_OUT) && sites[at].area == here);
                here = step ? sites[step->other].area : here == MARCH ? BELLBOUGH : MARCH;
            }
            assert(here == b);
        }
}
void reachChecks(void) {
    if (!describeGrid && getenv("CROWN_WALK_TABLE")) {
        describeGrid = fopen("reach.tsv", "wx");
        assert(describeGrid);
    }
    outlyingCount = 0;
    roadsCheck();
    flood(FIELD, -27);
    int ids[SITES];
    int count = fieldWalks(ids);
    assert(count == outlyingCount && count > 8);
    for (int i = 0; i < count; ++i) {
        assert(ids[i] == outlying[i]);
        if (describeGrid)
            fprintf(describeGrid, "Outer\t%d\n", ids[i]);
    }
    floodLayout(FIELD, -27, -1);
    floodLayout(FIELD, -27, -2);
    floodLayout(FIELD, -27, -3);
    floodLayout(UNDERFAIR, -14, 0);
    floodLayout(UNDERFAIR, -14, 1);
    flood(WINDMERE, 12);
    flood(BELLWATER, 12);
    flood(LEDGER, -11);
    flood(SPINE, -20);
    flood(BLACKROOT, 12);
    flood(BELLBOUGH, 16);
    flood(MARCH, 16);
    flood(CHOIR, -14);
    flood(CRYPT, -18);
    flood(OWLHOLD, -8);
    flood(BRIAR, -18);
    flood(THORNWILD, -23);
    flood(THORN_COURT, -14);
    flood(ROADHOUSE, -7);
    flood(INN_CELLAR, -11);
    flood(EMBERFALL, -14);
    flood(LISTENING_MINE, -14);
    flood(OLD_WORKINGS, -18);
    flood(UNDERDEEP, -15);
    flood(PILLOW, -13);
    flood(UNLIT_ROOMS, -18);
    flood(TIDE_CAVES, -11);
    flood(OBSERVATORY, -7);
    flood(LOOKING_ROOMS, -16);
    flood(KINGS_REST, -20);
    flood(LONG_HALL, -15);
    flood(SUN_LOFT, -7);
    flood(ARMORY, -15);
    flood(ROUND_ROOM, -7);
    flood(SUN_STORE, -9);
    flood(BAD_WINTER, -15);
    flood(TREASURE_HALL, -9);
    flood(BIG_ROOM, -3);
    flood(BACK_YARD, -7);
    flood(SNUG, -3);
    flood(GULLY, -15);
    flood(TOOTH_GAP, -13);
    flood(TOLL_CUT, SLATE_REFUGE);
    flood(HARES_TURN, HARE_HOME);
    flood(OSIER_TOWN, -20);
    flood(SNOW_FAIR, -18.6f);
    flood(SHED_ROOM, -3);
    flood(HALFWAY, -9);
    flood(TEAPOT_ROOM, -3);
    flood(DRIP_END, -11);
    flood(HIGH_TIDE, -19);
    flood(DAWDLE, -11);
    flood(LONG_HALLWAY, -18.4f);
    flood(TOPSY, -11);
    flood(TOPSIDE, -18.6f);
    flood(UM, -11);
    flood(BACK_CUPBOARD, -18.6f);
    flood(HOP_HILL, -18.5f);
    flood(SORTING_ROOM, -4);
    flood(OLD_ROAD, -31);
    flood(WARM_ROCK, -15.6f);
    flood(AIRING, -3.2f);
    flood(REED_LOFT, -5.7f);
    flood(DRAGON_HOUSE, -6.4f);
    flood(WEST_ROOM, -4.8f);
    flood(DRILL_YARD, -6.79f);
    flood(WEIGH_HOUSE, -6.783f);
    flood(DROWNED_STAGE, -9.44f);
    flood(NURSERY, -13.25f);
    flood(SHIP_DECK, -11.25f);
    flood(GALLEY, -.72f);
    flood(TALLRAIN, -31.f);
    flood(SUNDRIFT, -31.f);
    flood(TRESTLE, -18.f);
    flood(FARSTEP, -24.f);
    flood(INN, -2);
    flood(PEAR_YARD, -7.1f);
    flood(ASHBANK, -10.44f);
    flood(CINDER_CUT, -10.39f);
    flood(GREY_MILE, -17.4f);
    flood(BELLOWS_HALL, -8.62f);
    flood(BIRCH_LOFT, 8.11f);
    flood(REED_VAULT, -5.46f);
    flood(KILN_YARD, -8.96f);
    flood(GLASS_ABBEY, -8.18f);
    flood(CHOIR_LOFT, -5.8f);
    flood(SOUNDING_WELL, -7.03f);
    flood(FIRST_FURNACE, -12.88f);
    flood(SUNK_STORE, -7.95f);
    flood(CROCUS_RUN, -8.83f);
    flood(RELAY_ROOM, -10.05f);
    flood(HIGH_WALK, -11);
    flood(WINTER_COURT, -10.21f);
    flood(PLUMB_CELLAR, -4.36f);
    flood(LOWER_GEAR, -7.86f);
    flood(UPPER_GEAR, -7.86f);
    flood(WINTER_TABLE, -10.86f);
    flood(UNDERGLASS, -15.7f);
    flood(DARK_BIT, -17.5f);
    floodLayout(GULLY, -15, 1);
    for (int k = 0; k < HOLLOWS; k++)
        flood(CROOKED_FIELD + k, -13), floodLayout(CROOKED_FIELD + k, -13, 1);
    flood(STARLESS, -19);
    flood(VAULT, -10);
    flood(TRAINING, -5);
    flood(HOME, -2);
    flood(SCHOOLROOM, -3.84f);
    flood(COTTAGE_LOFT, -1.9f);
    flood(SUNROOM, -1.9f);
    for (int house = 0; house < HOUSEHOLDS; house++)
        flood(SWEET_SHOP + house, -2);
    for (int call = 0; call < ANY_CALL; call++)
        flood(callArea(call), -2);
    // The tide has a walk of its own, in coast.c. The bell there is just inside the gap.
    const Site *shelly = sites + WAYBELL + MAP_COAST;
    newOnes[WAYBELL + MAP_COAST] = clear(GLASS_COAST, 0, -22.4f, shelly->x, shelly->z) && !occupied(&g, GLASS_COAST, shelly->x, shelly->z, .32f);
    newOnes[WALK_MATE] = true; // Wherever you are. Three of them are walked with in together.c.
    for (int i = JUNIPER; i < SITES; i++) {
        if (sites[i].area == GLASS_COAST && i >= ODD_PLACE) // Every one of these is walked to in the treasure hunt
            continue;
        if (!newOnes[i])
            fprintf(stderr, "Nobody ever got to %d, %s in %s\n", i, sites[i].name, places[sites[i].area].name);
        assert(newOnes[i]);
    }
    flood(HUSH, -10);
    flood(RILL, -10);
    flood(ARCHIVE, -10);
    flood(MERIDIAN, -14);
    flood(HOURWELL, -11);
    flood(NIGHT_ROOM, -10);
    for (int a = ORRERY; a <= POST_LOFT; ++a)
        flood(a, a == ORRERY ? -12 : a == POST_LOFT ? -6 : -10);
    for (int a = GREAT_HALL; a <= WATCH_MESS; a++)
        flood(a, 0);
    for (int a = PUMP_HALL; a <= FLOODGATE; ++a)
        flood(a, -11);
    assert(solid(VAULT, 0, 11, .32f) && solid(VAULT, 4, -3, .32f) && solid(HOME, -3, 2, .32f));
    assert(visibleSite(NULL,0, 8.6f, NEST) && visibleSite(NULL,-1.4, 2, BED));
    assert(!clear(HOME, 1, 2, 4.1, 2));
    assert(surface(FIELD, 0, 28) == .08f);
    Game g = {0};
    resume(&g, (Save){.hp = 100, .area = HOME, .x = 0, .z = -3.8f});
    assert(g.view.arm < 1.05f && g.view.z > -4.8f);
    float before = g.view.arm;
    step(&g, (Cmd){.z = 1});
    assert(g.view.arm >= before && g.view.arm - before < .17f);
    for (int i = 0; i < 400; i++) {
        step(&g, (Cmd){.turn = .57f, .z = .55f, .tilt = .8f * cosf(i * .1f)});
        assert(!cameraBlocked(HOME, g.view.x, g.view.z, g.view.y));
        assert(g.view.arm <= 4.46f && g.view.arm >= 0);
    }
    g.opt.firstPerson = 1;
    step(&g, (Cmd){0});
    assert(!g.view.arm && g.view.x == g.p.x && g.view.z == g.p.z);
    // The shoulder may move around a nearby opponent, but the input
    // axes, manual aim and fixed camera must all retain their reference.
    g.opt.firstPerson = 0;
    g.opt.assist = 1;
    resume(&g, (Save){.hp = 100, .area = TRAINING, .z = -1});
    g.fight.focus = CAPTAIN;
    updateCamera(&g, true);
    float side = g.view.x;
    assert(side > 3.0f && g.view.orbit > .49f && g.p.yaw == 0);
    g.opt.assist = 0;
    updateCamera(&g, true);
    assert(!g.view.orbit && g.view.x < side && g.view.lift > 0);
    g.opt.steady = 1;
    g.opt.assist = 1;
    updateCamera(&g, true);
    assert(!g.view.lift && !g.view.orbit && !g.view.rise);
    g.opt.steady = 0;
    for (int i = 0; i < 360; i++) {
        float before = g.view.orbit;
        step(&g, (Cmd){.turn = .85f});
        assert(isfinite(g.view.pitch) && fabsf(g.view.orbit - before) < .0221f);
        assert(!cameraBlocked(TRAINING, g.view.x, g.view.z, g.view.y));
    }
    g.opt.firstPerson = 1;
    resume(&g, (Save){.hp = 100, .area = TRAINING, .z = -4.4f, .weapon = BOW});
    g.fight.focus = CAPTAIN;
    assert(assistedTarget(&g, BOW) == CAPTAIN && assistedTarget(&g, SWORD) == -1);
    for (int i = 0; i < 70; i++) {
        float old = g.view.pitch;
        updateCamera(&g, false);
        assert(fabsf(g.view.pitch - old) < .0141f);
    }
    assert(g.view.pitch < .053f && g.pitch == .22f && g.view.z == g.p.z);
    g.opt.steady = 1;
    updateCamera(&g, true);
    assert(g.view.pitch == g.pitch);
    g.opt.steady = g.opt.assist = 0;
    updateCamera(&g, true);
    assert(g.view.pitch == g.pitch && assistedTarget(&g, BOW) == -1);
    g.opt.assist = 1;
    resume(&g, (Save){.hp = 100, .x = .7f, .z = -5});
    for (int i = 0; i < 60; i++)
        step(&g, (Cmd){.z = 1});
    assert(!occupied(&g,FIELD, g.p.x, g.p.z, .31f) && nearest(&g) == KEEPER && g.p.z < -2.6f);
    if (describeGrid) {
        fprintf(describeGrid, "End\t%d\t%d\n", AREAS, SITES);
        assert(!ferror(describeGrid));
        if (describeGrid != stdout)
            assert(!fclose(describeGrid));
        describeGrid = NULL;
    }
    printf("PASS connected routes to %d interaction sites, collision and camera\n", SITES);
}
void ledgerGrid(void) {
    describeGrid = stdout;
    reachChecks();
    shoreline(stdout);
}

static void walkOutlying(int eighth) {
    int ids[SITES];
    int count = fieldWalks(ids);
    assert(count > 8);
    int walked = 0;
    for (int i = eighth; i < count; i += 8, walked++)
        reachByGuide(ids[i]);
    printf("PASS %d of %d outlying sites, by the needle\n", walked, count);
}
void outlying0(void) { walkOutlying(0); }
void outlying1(void) { walkOutlying(1); }
void outlying2(void) { walkOutlying(2); }
void outlying3(void) { walkOutlying(3); }
void outlying4(void) { walkOutlying(4); }
void outlying5(void) { walkOutlying(5); }
void outlying6(void) { walkOutlying(6); }
void outlying7(void) { walkOutlying(7); }
