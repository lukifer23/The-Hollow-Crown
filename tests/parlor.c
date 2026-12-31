#include "pilot.h"
#include "conversations.h"
#include "room.h"
#include <stdlib.h>
#include <string.h>

// Eight doors that had always been there. Every one opens, every game can be
// won by anybody, none of them can be lost, and all of them pay once.
enum { ALL_IN = (1 << PARLORS) - 1 };
static const unsigned finish[PARLORS] = {MOUSE_WOKEN, SOCKS_PAIRED, BITER_FOUND, PEG_FOUND, COATS_DYED, STORY_BOUND, CRAB_FOUND, JOKES_TOLD};
static Save within(int k, unsigned bits) {
    Save p = beenEverywhere();
    p.area = callArea(FIRST_PARLOR + k), p.x = 0, p.z = -2.2f;
    p.gold = 2000;
    p.windows = 15;
    p.parlors = bits;
    return p;
}
static void readable(const char *line) {
    if (strlen(line) > 157) {
        fprintf(stderr, "%d letters is too long: %s\n", (int)strlen(line), line);
        abort();
    }
    for (const char *c = line; *c; c++)
        assert(*c >= ' ' && *c <= '~');
}
static void waitTicks(int n) {
    for (int i = 0; i < n; i++)
        step(&g, (Cmd){0});
}
static const char *tries(int site) {
    const char *line = parlorVisit(&g, site);
    if (line)
        readable(line);
    assert(valid(&g.p));
    return line;
}
static int gives(int k) { // Solves it, whatever way round it came out, and says what it paid
    int before = g.p.gold, c;
    switch (k + FIRST_PARLOR) {
    case WIND_MILL:
        c = g.call.jar;
        tries(SACK + (c + 1) % SACKS);
        tries(SACK + c);
        waitTicks(SCALE_TIPS + 2);
        break;
    case SOCK_MILL:
        for (int a = 0; a < DRUMS; a++)
            for (int b = a + 1; b < DRUMS; b++)
                if (drumSock(&g.call, a) == drumSock(&g.call, b))
                    tries(SOCK_DRUM + a), tries(SOCK_DRUM + b);
        break;
    case CRUMB_BAKERY:
        tries(MOONCAKE + g.call.jar);
        break;
    case LUTE_SHOP: {
        Point at = pegPlace(g.call.jar - 1);
        g.p.x = at.x + .3f, g.p.z = at.z;
        waitTicks(2);
        break;
    }
    case COAT_SHOP: {
        static const int dips[] = {1, 2, 0, 1, 2, 0};
        for (int i = 0; i < COUNT(dips); i++)
            tries(DYE_VAT + dips[i]);
        break;
    }
    case BOOK_BINDER:
        for (int i = 0; i < BOOK_PARTS; i++)
            tries(STORY_PART + i);
        tries(PARLOR_AGAIN + k);
        break;
    case THREE_BUCKETS:
        tries(BOSUN_PLUM);
        for (int round = 0; round < BUCKET_ROUNDS; round++) {
            for (int n = 0; n < 2000 && g.call.stage != CHOOSING; n++)
                waitTicks(1);
            for (int i = 0; i < PAILS; i++)
                if (g.call.peg[i] == g.call.jar) {
                    tries(BUCKET + i);
                    break;
                }
        }
        break;
    default:
        for (int i = 0; i < JOKES; i++)
            tries(PARLOR_AGAIN + k);
    }
    g.page = PLAY;
    return g.p.gold - before;
}
void parlorChecks(void) {
    // Everything anybody can say, before and after, whichever order it's tried in
    int said = 0;
    for (int after = 0; after < 2; after++)
        for (int first = PARLOR_AGAIN; first <= JOKE_CHAIR; first++)
            for (int then = PARLOR_AGAIN; then <= JOKE_CHAIR; then++) {
                if (sites[first].area != sites[then].area)
                    continue;
                resume(&g, within(callOf(sites[first].area) - FIRST_PARLOR, after ? 0xffffu | STORY_SHELF * (1 + (first + then) % 27) : ALL_IN));
                assert(valid(&g.p));
                for (int k = 0; k < 10; k++) {
                    said += tries(k % 2 ? then : first) != NULL;
                    assert(g.p.area == sites[first].area && strlen(g.msg) < sizeof g.msg);
                    g.page = PLAY;
                    waitTicks(20);
                    g.page = PLAY;
                }
                assert(!after || g.p.gold == 2000);
            }
    // In and out onto open ground, with the arrow right from everywhere
    for (int k = 0; k < PARLORS; k++) {
        int i = FIRST_PARLOR + k, room = callArea(i);
        resume(&g, within(k, ALL_IN));
        assert(callOf(room) == i && parlorAt(parlorDoor(k)) == k && callDoor(i) == parlorDoor(k));
        parlorVisit(&g, callOut(i));
        assert(g.p.area == callTown(i) && valid(&g.p));
        for (float d = 0; d < 1.6f; d += .1f)
            if (occupied(&g, g.p.area, g.p.x + d * sinf(g.p.yaw), g.p.z + d * cosf(g.p.yaw), .32f)) {
                fprintf(stderr, "%s: something's in the way, %.1f out, at %.1f %.1f\n", places[room].name, d, g.p.x, g.p.z);
                abort();
            }
        if (nearest(&g) != callDoor(i))
            fprintf(stderr, "Back outside %s at %.2f %.2f, and the nearest is %d\n", places[room].name, g.p.x, g.p.z, nearest(&g));
        assert(nearest(&g) == callDoor(i) && !strncmp(liveSite(&g, callDoor(i)).name, "Into ", 5));
        interact(&g, callDoor(i));
        assert(g.p.area == room && !occupied(&g, room, g.p.x, g.p.z, .32f));
        assert(areaWay(room, FIELD)->site == callOut(i) && areaWay(callTown(i), room)->site == callDoor(i));
        assert(farStopOf(room) == farStopOf(callTown(i)));
        for (int s = PARLOR_OUT; s <= JOKE_CHAIR; s++) // Room to stand in front of everything
            if (sites[s].area == room && occupied(&g, room, sites[s].x, sites[s].z, .32f)) {
                fprintf(stderr, "Can't stand at %s in %s\n", sites[s].name, places[room].name);
                abort();
            }
    }
    // The six old doors say what they always said, and then they open. In the
    // Blackroot nobody's home until the window's lit.
    for (int k = 0; k < PARLORS; k++) {
        Save p = beenEverywhere();
        const Site *s = sites + parlorDoor(k);
        p.parlors = 0;
        p.area = s->area, p.x = s->x, p.z = s->z;
        resume(&g, p);
        g.page = PLAY;
        if (parlorDoor(k) >= PARLOR_DOOR) {
            interact(&g, parlorDoor(k));
            assert(callOf(g.p.area) == FIRST_PARLOR + k);
            continue;
        }
        bool shop = parlorDoor(k) >= BAKER && parlorDoor(k) <= BINDERY;
        g.p.windows = 0;
        interact(&g, parlorDoor(k));
        if (shop) {
            assert(g.page == TALK && strstr(g.msg, "cold brass latch") && !parlorOpen(&g.p, k));
            g.page = PLAY;
            interact(&g, parlorDoor(k));
            assert(g.p.area == BLACKROOT);
            g.p.windows = 15;
            g.page = PLAY;
            interact(&g, parlorDoor(k));
        }
        assert(g.page == TALK && g.p.area == s->area && g.knocked == parlorDoor(k) && !g.p.parlors);
        g.page = PLAY;
        interact(&g, parlorDoor(k));
        assert(callOf(g.p.area) == FIRST_PARLOR + k && sawParlor(&g.p, k) && valid(&g.p));
    }
    // Every game, forty different ways. It pays the first time and not the second.
    int paid = 0;
    for (int k = 0; k < PARLORS; k++)
        for (int way = 0; way < 40; way++) {
            resume(&g, within(k, ALL_IN));
            g.tick += way * 37;
            waitTicks(1);
            int got = gives(k);
            assert(got == 20 && g.p.parlors & finish[k] && valid(&g.p) && g.save);
            paid += got;
            if (k == LUTE_SHOP - FIRST_PARLOR) {
                assert(!g.call.jar);
                tries(PARLOR_AGAIN + k); // Hidden again, and not under anybody
                assert(g.call.jar && lutesHum(&g) < 4);
            } else if (k == SOCK_MILL - FIRST_PARLOR)
                tries(PARLOR_AGAIN + k);
            else if (k == WIND_MILL - FIRST_PARLOR)
                continue;
            assert(gives(k) == 0 && valid(&g.p));
        }
    // Wrong answers cost nothing
    resume(&g, within(0, ALL_IN));
    waitTicks(1);
    int her = g.call.jar;
    tries(SACK + (her + 1) % SACKS);
    assert(strlen(tries(SACK + (her + 2) % SACKS)) && !g.call.filed && !(g.p.parlors & MOUSE_WOKEN));
    resume(&g, within(COAT_SHOP - FIRST_PARLOR, ALL_IN));
    tries(DYE_VAT), tries(DYE_VAT); // The same one twice is still the same color
    assert(g.call.filed == 1 && strstr(tries(DYE_VAT + 1), "ORANGE. Lovely") && !g.call.step && !g.call.filed);
    resume(&g, within(BOOK_BINDER - FIRST_PARLOR, ALL_IN));
    assert(strstr(tries(PARLOR_AGAIN + 5), "WHO") && !ownBook(&g.p));
    // The crab never leaves his bucket, and the swaps never get too quick to follow
    for (int round = 0; round < BUCKET_ROUNDS; round++)
        assert(bucketSwap(round) >= 36 && bucketSwaps(round) <= 5);
    // Every hiding place can be walked to, and somewhere is always cold
    resume(&g, within(LUTE_SHOP - FIRST_PARLOR, ALL_IN));
    for (int i = 0; i < pegPlaces(); i++)
        assert(!occupied(&g, LUTE_ROOM, pegPlace(i).x, pegPlace(i).z, .32f));
    // Every book that could be made is on the card, and reads right to the end
    for (int book = 1; book <= 27; book++) {
        Save p = within(BOOK_BINDER - FIRST_PARLOR, 0xffffu | (unsigned)book * STORY_SHELF), back;
        assert(valid(&p) && writeSave(0, &p) && load(0, &back) > 0 && back.parlors == p.parlors && ownBook(&back) == book);
        resume(&g, back);
        const char *line = tries(VELLUM);
        assert(strstr(line, "favorite") && strstr(line, "I cried."));
    }
    // Things that can't have happened
    Save p = within(0, 0);
    p.area = FIELD, p.x = 0, p.z = -20;
    for (int k = 0; k < PARLORS; k++) {
        p.parlors = finish[k] | (finish[k] == STORY_BOUND ? STORY_SHELF : 0);
        assert(!validParlors(&p));
        Save in = within(k, ALL_IN & ~(1u << k));
        assert(!validParlors(&in));
    }
    static const unsigned never[] = {1u << 21, ALL_IN | STORY_BOUND, ALL_IN | STORY_SHELF, ALL_IN | STORY_BOUND | 28 * STORY_SHELF};
    for (int i = 0; i < COUNT(never); i++) {
        p.parlors = never[i];
        assert(!validParlors(&p));
    }
    // The board names one that can be got to, and stops when they're all done
    p = beenEverywhere();
    p.parlors = 0;
    p.windows = 0;
    for (int k = 0; k < PARLORS; k++) {
        int next = nextParlor(&p);
        if (next < 0) { // Only the Blackroot's left, and it's dark
            assert(!sideOpen(&p, SIDE_PARLORS) && !sideDone(&p, SIDE_PARLORS));
            p.windows = 15;
            next = nextParlor(&p);
        }
        assert(next >= 0 && sideOpen(&p, SIDE_PARLORS) && sideSite(&p, SIDE_PARLORS) == BARLEY_KEEPER + next &&
               areaWay(callTown(FIRST_PARLOR + next), sideArea(&p, SIDE_PARLORS))->site == parlorDoor(next));
        visitNotice(p, SIDE_PARLORS, FIRST_PARLOR + next);
        p.parlors |= 1u << next;
        assert(nextParlor(&p) == next); // Looking in isn't the same as helping
        p.parlors |= finish[next] | (finish[next] == STORY_BOUND ? STORY_SHELF : 0);
    }
    assert(p.windows && sideDone(&p, SIDE_PARLORS) && nextParlor(&p) < 0 && validParlors(&p));
    printf("PASS %d things to hear behind eight old doors, %d coins, twenty-seven books and one crab\n", said, paid);
}

static void toTown(int stop) {
    if (stop != farStopOf(g.p.area) && !beenTo(&g.p, stop)) { // On foot, the first time
        travelTo(bellSite(stop));
        assert(beenTo(&g.p, stop));
    } else if (stop != farStopOf(g.p.area)) {
        strollTo(bellSite(farStopOf(g.p.area)));
        ringFor(stop);
    }
}
static void toBlackroot(void) {
    toTown(MAP_BLACKROOT);
}
static void lookBackAtMill(int k) {
    const Site *door = sites + parlorDoor(k);
    go(door->x, door->z - 4.8f);
    look(door->x, door->z, .18f);
    pauseSteps(50);
    mark(k ? "sixSocks" : "afterTheMouse");
    if (!k) {
        pauseSteps(144);
        mark("flourLift");
    }
}
static void toDoor(int k, const char *outside) {
    int door = parlorDoor(k);
    toTown(farStopOf(sites[door].area));
    if (k <= 1) {
        chooseVisit(SIDE_PARLORS, FIRST_PARLOR + k, k ? "Tumble" : "Barley", k ? "findTumble" : "findBarley");
        // Follow the actual notice. The long-distance branch of strollTo
        // would otherwise place its own destination at the door.
        assert(spotPin(&g) == BARLEY_KEEPER + k);
        approach(door, 11, NULL);
        assert(spotPin(&g) == BARLEY_KEEPER + k);
    }
    const Site *s = sites + door;
    float a = callFacing(FIRST_PARLOR + k);
    strollTo(door);
    look(s->x - sinf(a), s->z - cosf(a), .02f);
    pauseSteps(20);
    if (k <= 1)
        assert(spotPin(&g) == BARLEY_KEEPER + k && goal(&g)->site == door);
    if (outside)
        mark(outside);
    press(A);
    if (g.page == TALK) {
        pauseSteps(20);
        press(B);
        press(A);
    }
    if (callOf(g.p.area) != FIRST_PARLOR + k)
        fprintf(stderr, "Outside %s at %.1f %.1f: %s\n", places[callArea(FIRST_PARLOR + k)].name, g.p.x, g.p.z, g.msg);
    assert(callOf(g.p.area) == FIRST_PARLOR + k);
    pauseSteps(60);
}
static void says(int site, const char *word, const char *frame) {
    travelTo(site);
    const Site *s = sites + site;
    if (site == PARLOR_AGAIN + 5)
        look(0, .6f, .1f);
    else if (nearest(&g) != site)
        look(s->x, s->z + .5f, .1f);
    if (nearest(&g) != site)
        fprintf(stderr, "Wanted %s, nearest is %s\n", s->name, sites[nearest(&g)].name);
    assert(nearest(&g) == site);
    press(A);
    if (word && (g.page != TALK || !strstr(g.msg, word)))
        fprintf(stderr, "%s says: %s\n", s->name, g.msg);
    assert(!word || (g.page == TALK && strstr(g.msg, word)));
    pauseSteps(20);
    if (frame)
        mark(frame);
    if (g.page == TALK)
        press(B);
}
static void outAgain(int k) {
    travelTo(callOut(FIRST_PARLOR + k));
    press(A);
    assert(g.p.area == callTown(FIRST_PARLOR + k));
    pauseSteps(20);
}
void parlorWalk(void) {
    toDoor(0, "millDoor");
    mark("whiteWindmill");
    assert(goal(&g)->site == BARLEY_KEEPER && g.target == BARLEY_KEEPER);
    says(BARLEY_KEEPER, "SNORES", "barley");
    int her = g.call.jar, other = her ? 0 : 1;
    says(SACK + other, NULL, NULL);
    says(SACK + her, NULL, NULL);
    look(3.9f, -.7f, .05f);
    pauseSteps(10);
    mark("mouseScale");
    for (int i = 0; i < 200 && g.page == PLAY; i++)
        cmd((Cmd){0});
    assert(g.page == TALK && g.p.parlors & MOUSE_WOKEN);
    press(B);
    says(PARLOR_AGAIN, "horse", NULL);
    outAgain(0);
    lookBackAtMill(0);
    toDoor(1, "sockDoor");
    mark("sockMill");
    assert(goal(&g)->site == TUMBLE && g.target == TUMBLE);
    says(TUMBLE, "two drums", NULL);
    for (int a = 0; a < DRUMS; a++)
        for (int b = a + 1; b < DRUMS; b++)
            if (!(g.call.filed >> a & 1) && drumSock(&g.call, a) == drumSock(&g.call, b)) {
                says(SOCK_DRUM + a, NULL, NULL);
                says(SOCK_DRUM + b, NULL, NULL);
                if (__builtin_popcount(g.call.filed) == 4) {
                    trailTo(0, .6f);
                    look(0, 4, .06f);
                    pauseSteps(10);
                    mark("sockPairs");
                }
            }
    assert(g.p.parlors & SOCKS_PAIRED);
    says(PARLOR_AGAIN + 1, "Slosh", NULL);
    outAgain(1);
    mark("sockBank");
    lookBackAtMill(1);
    puts("PASS the notice for both millers, two marked entrances and what changed outside");
    // Nobody's in at Blackroot until there's a light in the window. Four rides on a leaf.
    toBlackroot();
    strollTo(OLD_TREE);
    press(A);
    for (int h = 0; h < 4; h++) {
        pauseSteps(22);
        assert(g.page == ROOT_RUN && g.leaf.door == h);
        rideBranch(h, false, false);
        pauseSteps(35);
        press(h < 3 ? A : B);
    }
    assert(g.p.windows == 15);
    pauseSteps(20);
    toDoor(2, "crumbDoor");
    mark("crumbBakery");
    says(CRUMB_BAKER, "one of those bites", NULL);
    her = g.call.jar;
    says(MOONCAKE + (her + 1) % CAKES, "big round bite", NULL);
    says(MOONCAKE + her, "silver dust", "tinyBites");
    says(PARLOR_AGAIN + 2, "ready for anything", NULL);
    outAgain(2);
    // The bakery is farther west than the very person we're looking
    // for. Reading the other page must leave the previous task alone.
    int followed = g.p.tracked;
    assert(g.p.area == BLACKROOT && g.p.x < sites[WICK].x && !g.p.wick);
    press(SELECT);
    for (int i = 0; i < QUEST_COUNT && g.row != Q_ROOTS; i++)
        press(DOWN);
    assert(g.page == BOOK && g.row == Q_ROOTS);
    press(Y);
    assert(g.hint && questStep(&g, Q_ROOTS)->site == WICK);
    assert(strstr(hintFor(&g, Q_ROOTS), "wide road east"));
    mark("fromTheBakery");
    press(B);
    assert(g.page == PLAY && g.p.tracked == followed);
    toDoor(3, NULL);
    mark("luteMaker");
    says(FRET, "high when", NULL);
    Point at = pegPlace(g.call.jar - 1);
    bool hummed = false;
    for (int n = 0; n < 900 && g.page == PLAY; n++) {
        float dx = at.x - g.p.x, dz = at.z - g.p.z, a = atan2f(dx, dz) - g.p.yaw;
        if (lutesHum(&g) == 3 && !hummed) {
            mark("lutesHum");
            hummed = true;
        }
        cmd(occupied(&g, LUTE_ROOM, g.p.x + .3f * sinf(a + g.p.yaw), g.p.z + .3f * cosf(a + g.p.yaw), .32f) ? (Cmd){.x = sinf(a + 1.4f), .z = cosf(a + 1.4f)} : (Cmd){.x = sinf(a), .z = cosf(a)});
    }
    assert(g.page == TALK && g.p.parlors & PEG_FOUND);
    press(B);
    says(PARLOR_AGAIN + 3, "big lute", NULL);
    outAgain(3);
    toDoor(4, "coatDoor");
    mark("raincoatRow");
    says(GALOSH, "GREEN", NULL);
    says(DYE_VAT + 1, NULL, NULL);
    says(DYE_VAT + 2, "GREEN", "greenFrog");
    says(DYE_VAT, NULL, NULL);
    says(DYE_VAT + 1, "ORANGE", NULL);
    says(DYE_VAT + 2, NULL, NULL);
    says(DYE_VAT, "PURPLE", NULL);
    assert(g.p.parlors & COATS_DYED);
    says(PARLOR_AGAIN + 4, "silver bells", NULL);
    outAgain(4);
    toDoor(5, NULL);
    mark("bookbinder");
    says(VELLUM, "Choose who", NULL);
    says(STORY_PART, NULL, NULL);
    says(STORY_PART + 1, NULL, NULL);
    press(A);
    says(STORY_PART + 2, NULL, NULL);
    press(A);
    says(PARLOR_AGAIN + 5, "Once there was a very small dragon who went under the sea", "ownBook");
    outAgain(5);
    // The first four lamps were lit before Wick's introduction. The
    // bakery and bindery are deliberate distractions. Come back through
    // the journal after a save and find him by the west road.
    assert(g.p.area == BLACKROOT && !g.p.wick && !g.p.secondFire);
    resumeTrip();
    assert(!strcmp(chapter(&g.p, Q_ROOTS)->task.goal, "Find the lamplighter"));
    assert(questStep(&g, Q_ROOTS)->site == WICK);
    press(SELECT);
    for (int i = 0; i < QUEST_COUNT && g.row != Q_ROOTS; i++)
        press(DOWN);
    assert(g.row == Q_ROOTS);
    mark("theFourthWindow");
    assert(g.p.x > sites[WICK].x && strstr(hintFor(&g, Q_ROOTS), "road west"));
    press(Y);
    assert(g.hint && g.p.tracked == followed);
    mark("fromTheBindery");
    press(Y);
    press(X);
    assert(g.page == PLAY && goal(&g)->site == WICK);
    strollTo(WICK);
    assert(nearest(&g) == WICK);
    mark("tailByTheRoad");
    assert(strstr(hintFor(&g, Q_ROOTS), "press A"));
    int xp = g.p.xp, coins = g.p.gold;
    press(A);
    assert(g.page == TALK && g.dialog == WICK && strstr(g.msg, "I'm Wick") &&
           strstr(g.msg, "Leafwing") && strstr(g.msg, "Hold Y"));
    char paid[64];
    assert(talkReceipt(&g, paid, sizeof paid) && !strcmp(paid, "+40 XP   +18 coins"));
    pauseSteps(18);
    mark("helloWick");
    press(A);
    assert(g.page == ROOT_RUN && g.leaf.state == MAP_OF_MARCH);
    pauseSteps(125);
    mark("theHiddenCity");
    press(B);
    assert(g.page == PLAY && completed(&g.p, Q_ROOTS));
    resumeTrip();
    assert(g.p.wick && g.p.secondFire && g.p.xp == xp + 40 && g.p.gold == coins + 18);
    strollTo(WICK);
    press(A);
    assert(g.page == TALK && g.dialog == WICK && !talkReceipt(&g, paid, sizeof paid));
    press(B); // Decline a second look at the city.
    assert(g.page == PLAY && g.p.xp == xp + 40 && g.p.gold == coins + 18);
    puts("PASS doors before Wick, book after four lights, Leafwing and one reward on return");
    toDoor(6, "bucketDoor");
    mark("threeBuckets");
    says(BOSUN_PLUM, "Nip", NULL);
    trailTo(0, .4f);
    look(0, 2.4f, .12f);
    pauseSteps(20);
    mark("nipShows");
    for (int round = 0; round < BUCKET_ROUNDS; round++) {
        for (int n = 0; n < 2000 && g.call.stage != CHOOSING; n++) {
            if (round == 1 && g.call.stage == SWAPPING && g.call.clock == bucketSwap(1) / 2 && !g.call.woke)
                mark("bucketSwap");
            cmd((Cmd){0});
        }
        for (int i = 0; i < PAILS; i++)
            if (g.call.peg[i] == g.call.jar) {
                says(BUCKET + i, "", NULL);
                break;
            }
    }
    assert(g.p.parlors & CRAB_FOUND);
    says(PARLOR_AGAIN + 6, "LAND HO", NULL);
    outAgain(6);
    toDoor(7, "knockDoor");
    mark("knockHouse");
    says(TITTER, "who's there", NULL);
    travelTo(PARLOR_AGAIN + 7);
    look(0, 2.4f, .05f);
    for (int i = 0; i < JOKES; i++) {
        press(A);
        assert(g.page == TALK);
        pauseSteps(20);
        if (i == 5)
            mark("knockKnock");
        press(B);
    }
    assert(g.p.parlors & JOKES_TOLD);
    says(JOKE_CHAIR, "PFFFFT", NULL);
    outAgain(7);
    assert(parlorsAllDone(&g.p) && sideDone(&g.p, SIDE_PARLORS) && valid(&g.p));
    printf("PASS eight old doors, a mouse, a moth and a crab, and a book with your own story in it\n");
}
