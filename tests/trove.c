#include "pilot.h"
#include "platform.h"
#include <stdlib.h>
#include <string.h>

// Treasures. First a journey for everything that there is to find: twelve odd
// things, four trails and twenty-four small ones, each by its own needle, and
// home with the lot. Then the rules, and what the four new weapons really do.
static void word(int site, const char *has, const char *frame) {
    assert(nearest(&g) == site);
    press(A);
    if (g.page != TALK || !strstr(g.msg, has))
        fprintf(stderr, "Site %d, %s, page %d, says: %s\n", site, sites[site].name, g.page, g.msg);
    assert(g.page == TALK && g.dialog == site && strstr(g.msg, has));
    if (site == ODD_PLACE + armTrails[NUMBER_NINE].steps[ARM_STEPS - 1] && panInHand(&g.p))
        mark("foundPan");
    if (site == ODD_PLACE + HALF_TICKET && treasured(&g.p, HALF_TICKET)) {
        assert(strstr(g.msg, "Travel an hour"));
        mark("inkAtDawn");
    }
    if (site == ODD_PLACE + ROYAL_LIST && treasured(&g.p, ROYAL_LIST)) {
        assert(strstr(g.msg, "one coin more"));
        mark("niceForOthers");
    }
    if (frame)
        pauseSteps(24), mark(frame);
    press(A);
    assert(g.page == PLAY && valid(&g.p));
}
static bool standBy(int site, float far) { // Somewhere clear, with a look at it
    const Site *s = sites + site;
    float from = atan2f(g.p.x - s->x, g.p.z - s->z);
    for (int i = 0; i < 24; i++) {
        float a = from + (i % 2 ? 1 : -1) * (i + 1) / 2 * PI / 12;
        Point p = {s->x + far * sinf(a), s->z + far * cosf(a)};
        if (!solid(s->area, p.x, p.z, .36f) && !occupied(&g, s->area, p.x, p.z, .34f) && walkableLine(s->area, (Point){g.p.x, g.p.z}, p, .32f)) {
            trailTo(p.x, p.z);
            look(s->x, s->z, .1f);
            return true;
        }
    }
    return false;
}
// Squared paper, eighty meters across. Good enough to get round a pillar, a stand and a mole.
enum { PAPER = 321 };
static bool blocked(Point p) {
    return solid(g.p.area, p.x, p.z, .33f) || poolBlocks(&g.p, p.x, p.z, .34f) || occupied(&g, g.p.area, p.x, p.z, .35f);
}
static bool plain(Point a, Point b) {
    int n = 1 + (int)(dist(b.x - a.x, b.z - a.z) * 5);
    for (int i = 1; i <= n; i++)
        if (blocked((Point){a.x + (b.x - a.x) * i / n, a.z + (b.z - a.z) * i / n}))
            return false;
    return true;
}
static bool windAgain(float x, float z, int tries) {
    static int from[PAPER * PAPER], queue[PAPER * PAPER];
    Point here = {g.p.x, g.p.z}, to = {x, z};
    if (blocked(to))
        return false;
    memset(from, -1, sizeof from);
    int head = 0, tail = 0, end = -1, mid = PAPER * PAPER / 2;
#define CELL(k) ((Point){here.x + ((k) % PAPER - PAPER / 2) * .25f, here.z + ((k) / PAPER - PAPER / 2) * .25f})
    from[mid] = mid;
    queue[tail++] = mid;
    while (head < tail && end < 0) {
        int k = queue[head++];
        Point at = CELL(k);
        if (dist(at.x - x, at.z - z) < .4f && plain(at, to))
            end = k;
        static const int by[] = {1, -1, PAPER, -PAPER};
        for (int i = 0; i < 4; i++) {
            int n = k + by[i];
            if ((unsigned)n >= PAPER * PAPER || from[n] >= 0 || (i < 2 && n / PAPER != k / PAPER) ||
                // The first walk can start inside the paper's broad margin.
                // On a retry go round even the first neighbor. Walking straight
                // across a colliding post a second time won't shift the post.
                (blocked(CELL(n)) && (tries || dist(CELL(n).x - here.x, CELL(n).z - here.z) > .9f))) // Somebody's elbow doesn't count
                continue;
            from[n] = k;
            queue[tail++] = n;
        }
    }
    if (end < 0) {
        float a = 99, b = -99;
        for (int i = 0; i < tail; i++)
            a = fminf(a, CELL(queue[i]).x), b = fmaxf(b, CELL(queue[i]).x);
        fprintf(stderr, "No path to %.1f %.1f: %d squares, x from %.1f to %.1f\n", x, z, tail, a, b);
        return false;
    }
    static Point way[PAPER * PAPER];
    int count = 0;
    way[count++] = to;
    for (int k = end; k != mid; k = from[k])
        way[count++] = CELL(k);
    for (int at = count; at > 0;) { // As far along as you can see, each time
        Point now = {g.p.x, g.p.z};
        int next = 0;
        while (next < at - 1 && !plain(now, way[next]))
            next++;
        for (int n = 0; dist(way[next].x - g.p.x, way[next].z - g.p.z) > .18f; n++) {
            if (n == 240) // Somebody's strolled into the way. Look again from here
                return tries < 6 && windAgain(x, z, tries + 1);
            float dx = way[next].x - g.p.x, dz = way[next].z - g.p.z, d = dist(dx, dz), a = sinf(g.p.yaw), c = cosf(g.p.yaw);
            cmd((Cmd){.x = (dx * c - dz * a) / d, .z = (dx * a + dz * c) / d, .held = SPRINT});
            assert(g.page == PLAY);
        }
        at = next;
    }
    return true;
}
bool wind(float x, float z) { // Round whatever's in the way
    return windAgain(x, z, 0);
}
// By the needle over any distance, and then the last few steps to wherever there's room to stand.
static void visitAt(int site, Site there) {
    const Site *s = &there;
    if (g.p.area != s->area)
        travelTo(site);
    // The far shores have their own skies and no overland route. Their
    // opposite landings can still be farther apart than our 40 m local search.
    else if ((outside(s->area) || s->area == TALLRAIN || s->area == SUNDRIFT || s->area == TRESTLE || s->area == FARSTEP) && dist(g.p.x - s->x, g.p.z - s->z) > 14) {
        approachSite(site, 11);
    }
    for (float r = .9f; r < 2.5f; r += .3f) {
        float from = atan2f(g.p.x - s->x, g.p.z - s->z);
        for (int i = 0; i < 16; i++) {
            float a = from + (i % 2 ? 1 : -1) * (i + 1) / 2 * PI / 8;
            if (!wind(s->x + r * sinf(a), s->z + r * cosf(a)))
                continue;
            look(s->x, s->z, .1f);
            if (nearest(&g) == site)
                return;
        }
    }
    int shut = 0;
    for (int i = 0; i < 16; i++)
        shut += blocked((Point){s->x + 1.5f * sinf(i * PI / 8), s->z + 1.5f * cosf(i * PI / 8)});
    fprintf(stderr, "%d of 16 are taken. Nowhere to stand by %s, %d in %s, from %.1f %.1f, nearest %d\n", shut, s->name, site, places[s->area].name, g.p.x, g.p.z, nearest(&g));
    assert(0);
}
static void visit(int site) {
    Site there = sites[site];
    if (site >= SMALL_CLOUD && site < SMALL_CLOUD + SMALL_CLOUDS && g.p.area == there.area)
        there = liveSite(&g, site); // They trot off
    visitAt(site, there);
}
void catchUp(int site) { // Somebody who walks about. They might have moved on by the time you get there
    if (g.p.area != sites[site].area)
        travelTo(site);
    for (int i = 0; i < 6 && nearest(&g) != site; i++)
        visitAt(site, liveSite(&g, site));
}
void strollTo(int site) {
    visit(site);
}
static void toArea(int area) {
    if (g.p.area != area && farStopOf(g.p.area) != farStopOf(area))
        ringFor(farStopOf(area));
}
static void openProp(int k, const char *closed, const char *opened) {
    int site = ODD_PLACE + k, asks = propAsks(k);
    const Site *s = sites + site;
    toArea(s->area);
    visit(site);
    if (closed)
        standBy(site, 2.4f), pauseSteps(12), mark(closed), visit(site);
    assert(nearest(&g) == site && !propOpen(&g, k));
    if (asks <= ASKS_STILL) {
        press(A);
        assert(g.page == TALK);
        press(A);
        assert(g.page == PLAY);
    }
    switch (asks) {
    case ASKS_ROUND: {
        float a = atan2f(g.p.x - s->x, g.p.z - s->z);
        for (int i = 0; i < 24 && !propOpen(&g, k); i++) {
            a += PI / 9;
            go(s->x + 1.5f * sinf(a), s->z + 1.5f * cosf(a));
        }
        break;
    }
    case ASKS_HOPS:
        for (int i = 0; i < 3; i++) {
            press(Y);
            for (int w = 0; w < 200 && g.y > 0; w++)
                cmd((Cmd){0});
            pauseSteps(3);
        }
        break;
    case ASKS_STILL:
        for (int i = 0; i < 260 && !propOpen(&g, k); i++)
            cmd((Cmd){0});
        break;
    default: { // Once by the button that it's really for, and then by asking nicely
        static int asked;
        bool cast = asks == ASKS_FROST ? !(asked & 1) : asks == ASKS_GLOW ? !(asked & 2) : false;
        if (cast) {
            pauseSteps(120);
            Cmd c = asks == ASKS_FROST ? (Cmd){.held = L | A, .hit = L | A} : (Cmd){.held = L | Y, .hit = L | Y};
            cmd(c);
            pauseSteps(40);
            asked |= asks == ASKS_FROST ? 1 : 2;
        } else
            press(A);
    }
    }
    if (!propOpen(&g, k))
        fprintf(stderr, "%s in %s never opened: round %.2f, hops %d, still %d, at %.1f %.1f\n", s->name, places[s->area].name, g.trove.round, g.trove.hops,
                g.trove.still, g.p.x, g.p.z);
    assert(propOpen(&g, k) && !propDone(&g.p, k));
    if (asks == ASKS_FROST) { // Out across the ice
        assert(!solid(s->area, s->x + 1.1f, s->z, .3f));
        for (int i = 0; i < 90 && dist(g.p.x - s->x, g.p.z - s->z) > 1.2f; i++)
            go(g.p.x + .3f * (s->x - g.p.x), g.p.z + .3f * (s->z - g.p.z));
    } else
        visit(site);
    pauseSteps(30);
    if (opened) {
        look(s->x, s->z, .16f);
        mark(opened);
    }
}
static void treasure(int k, const char *closed, const char *opened) {
    openProp(k, closed, opened);
    int gold = g.p.gold, had = treasuresFound(&g.p);
    word(ODD_PLACE + k, k == LEFT_BOOT ? "Left Boot" : k == LAST_SUMMER ? "Last Summer" : "", NULL);
    assert(treasured(&g.p, k) && treasuresFound(&g.p) == had + 1 && g.p.gold == gold + 25);
}
static void trail(int arm, int step, const char *opened) {
    // The needle, from the notice board, whichever step it's on
    int prop = armTrails[arm].steps[step];
    assert(armStep(&g.p, arm) == step && sideOpen(&g.p, SIDE_BODKIN + arm) && sideSite(&g.p, SIDE_BODKIN + arm) == ODD_PLACE + prop);
    openProp(prop, NULL, opened);
    word(ODD_PLACE + prop, "", NULL);
    assert(armStep(&g.p, arm) == step + 1);
}
static void small(int area) { // Every little thing in one place
    toArea(area);
    for (int k = 0; k < SETS * SET_SIZE; k++) {
        if (sites[KEEPING + k].area != area)
            continue;
        visit(KEEPING + k);
        int had = onShow(&g.p);
        word(KEEPING + k, "", NULL);
        assert(g.p.keeping >> k & 1 && onShow(&g.p) == had + 1 && !siteStands(&g, KEEPING + k));
    }
}
static void home(void) {
    toArea(FIELD);
    visit(COTTAGE);
    use(COTTAGE);
    assert(g.p.area == HOME);
    visit(CELLAR_HATCH);
}
void cellarWalk(void) {
    assert(g.p.area == HOME && (g.p.flags & DEED) && !g.p.arms && sideOpen(&g.p, SIDE_TREASURES) && sideOpen(&g.p, SIDE_KEEPING));
    visit(CELLAR_HATCH);
    look(-2.7f, -3.9f, .2f);
    pauseSteps(20);
    mark("underTheRug");
    use(CELLAR_HATCH);
    assert(g.p.area == TREASURE_HALL && g.p.arms == SAW_CELLAR && valid(&g.p));
    pauseSteps(40);
    look(0, 4, .02f);
    mark("emptyHall");
    trailTo(2.4f, -6);
    word(VELVET_MOLE, "I'm Velvet", "velvet");
    word(VELVET_MOLE, "bucket", NULL);
    visit(PLINTH + LEFT_BOOT);
    word(PLINTH + LEFT_BOOT, "SOMETHING FROM", NULL);
    visit(ARM_ARCH + BODKIN);
    word(ARM_ARCH + BODKIN, "PIPKIN", NULL);
    visit(CELLAR_OUT);
    use(CELLAR_OUT);
    assert(g.p.area == HOME);
    go(0, -2.4f);
    use(LEAVE);
    assert(g.p.area == FIELD && nextTreasure(&g.p) == LEFT_BOOT && sideSite(&g.p, SIDE_TREASURES) == ODD_PLACE + LEFT_BOOT);
    treasure(LEFT_BOOT, "smartBoot", "bootSteps");
    small(FIELD);
    assert(setCount(&g.p, LOST_BELLS) && setCount(&g.p, ODD_SOCKS) && setCount(&g.p, PAINTED_STONES));
    home();
    use(CELLAR_HATCH);
    visit(PLINTH + LEFT_BOOT);
    word(PLINTH + LEFT_BOOT, "nearly got there", "bootAtHome");
    visit(SET_WALL + LOST_BELLS);
    word(SET_WALL + LOST_BELLS, "of 8", NULL);
    trailTo(-3, -5.8f);
    word(CELLAR_GUEST, "", "firstGuest");
    assert(valid(&g.p) && onShow(&g.p) >= 4);
    puts("PASS a palace under a rug, a mole with a duster, and one very smart boot");
}
// Back from four trails. Learn a recipe at the Copper Kettle and
// take it out on the road, with no stove or developer setup.
static void panSupper(void) {
    assert(g.p.area == FIELD && !knowsDish(&g.p, STAR_JAM) && !bears(&g.p, POCKET_STOVE));
    strollTo(TRADER);
    press(A);
    for (int i = 0; i < 4 && g.page != SHOP; i++)
        press(A);
    assert(g.page == SHOP && g.shop == BUY);
    int cost = 0, coins = g.p.gold;
    press(DOWN);
    while (g.p.herbs < 2) {
        press(A);
        cost += 3;
        assert(cost <= 6);
    }
    press(DOWN);
    if (!g.p.honey)
        press(A), cost += 5;
    assert(g.p.gold == coins - cost && g.p.honey);
    press(B);
    strollTo(DOOR);
    use(DOOR);
    go(0, 1.65f);
    use(HEARTH);
    press(Y);
    assert(g.page == STEWPOT && !panBook(&g));
    press(A);
    press(A);
    press(DOWN);
    press(A);
    press(Y);
    assert(g.stew.which == STAR_JAM && knowsDish(&g.p, STAR_JAM));
    mark("learnJam");
    press(B);
    press(B);
    press(B);
    assert(g.page == PLAY);
    go(0, -3);
    use(RETURN);
    go(-6, -3);
    go(0, -6);
    for (int i = 0; i < ARMS && !panInHand(&g.p); ++i)
        press(RIGHT);
    assert(panInHand(&g.p));
    pauseSteps(26);
    mark("giantPan");
    press(SELECT);
    press(RIGHT);
    assert(g.page == BOOK);
    unsigned arms = g.p.arms;
    static const char *const rare[] = {"foundBlade", "foundBow", "foundStaff", "panTip"};
    static const char *const plain[] = {"oldBlade", "oldBow", "oldStaff", "oldMaul"};
    for (int i = 0; i < ARMS; ++i) {
        for (int j = 0; j < ARMS && g.row != i; ++j)
            press(DOWN);
        int id = gear[i].id;
        assert(g.row == i && holds(&g.p, id));
        if (g.p.weapon != id)
            press(A);
        assert(g.p.weapon == id && holds(&g.p, id));
        mark(rare[i]);
        int base = damage(&g, id);
        press(A);
        assert(!holds(&g.p, id) && damage(&g, id) > base);
        mark(plain[i]);
        press(A);
        assert(holds(&g.p, id) && g.p.arms == arms && damage(&g, id) == base);
    }
    assert(panInHand(&g.p));
    press(Y);
    assert(g.page == SUPPLIES);
    mark("panBag");
    press(Y);
    assert(g.page == STEWPOT && panBook(&g) && !g.row);
    mark("panBook");
    int herbs = g.p.herbs, honey = g.p.honey, xp = g.p.xp, gold = g.p.gold;
    press(A);
    mark("panMeal");
    press(B);
    assert(!mealToday(&g.p) && g.p.herbs == herbs && g.p.honey == honey);
    press(A);
    press(A);
    assert(fedOn(&g.p, STAR_JAM) && g.p.herbs == herbs - 2 && g.p.honey == honey - 1);
    assert(g.p.xp == xp && g.p.gold == gold && !ordersSent(&g.p));
    mark("jamRoad");
    press(B);
    press(SELECT);
    assert(g.page == PLAY);
    resumeTrip();
    assert(g.page == PLAY && valid(&g.p) && panInHand(&g.p) && armsOwned(&g.p) == ARMS);
    assert(fedOn(&g.p, STAR_JAM) && g.p.herbs == herbs - 2 && g.p.honey == honey - 1);
    assert(g.p.xp == xp && g.p.gold == gold && !ordersSent(&g.p));
    puts("PASS Gran Tottle's pan, inn recipe, supper outdoors, title and Continue");
}

void treasuresWalk(void) {
    // A maul from Talla first, if there isn't one, and the cottage.
    toArea(FIELD);
    fprintf(stderr, "Setting off with %d coins, maul %d, deed %d, paid %d, honey %d, glass %d, story %x\n", g.p.gold, g.p.maul, !!(g.p.flags & DEED),
            !!(g.p.flags & PAID), g.p.honey, g.p.glass, g.p.flags);
    if (!g.p.maul) {
        trailTo(3.7f, -8);
        use(TRADER);
        press(DOWN);
        press(DOWN);
        press(A);
        assert(g.p.honey == 1 && g.p.glass >= 2);
        press(B);
        visitReader(SMITH, NULL);
        use(SMITH); // A sword for nothing
        if (g.page != PLAY)
            press(B);
        visitReader(SMITH, NULL);
        use(SMITH);
        assert(g.page == SHOP);
        press(UP);
        press(A);
        assert(g.p.maul && g.p.weapon == MAUL);
        press(B);
        press(RIGHT);
    }
    treasure(LEFT_BOOT, NULL, NULL);
    small(FIELD);
    assert(sideOpen(&g.p, SIDE_NUMBER_NINE));
    // COLD, by the river. This one with the real thing.
    int rock = armTrails[NUMBER_NINE].steps[0], site = ODD_PLACE + rock;
    visit(site);
    while (g.p.weapon != MAUL)
        press(RIGHT);
    standBy(site, 2.2f);
    pauseSteps(20);
    mark("coldRock");
    cmd((Cmd){.held = X, .hit = X});
    pauseSteps(40);
    assert(propOpen(&g, rock));
    visit(site);
    word(site, "COLD", "bigSpoon");
    small(WINDMERE);
    treasure(LAST_SUMMER, "molehill", "jarOfSummer");
    trail(HOPSCOTCH, 0, "chalkArcher");
    small(BELLWATER);
    treasure(KNOWING_FISH, "blackPool", "iceToFish");
    trail(BODKIN, 0, NULL);
    small(BLACKROOT);
    treasure(SPARE_EAR, "logEyes", NULL);
    trail(NUMBER_NINE, 1, NULL);
    small(BELLBOUGH);
    treasure(ACORN_NO, NULL, "acorn");
    toArea(OWLHOLD);
    treasure(OLD_BISCUIT, NULL, "chalkBiscuit");
    trail(HOPSCOTCH, 1, NULL);
    small(SPINE);
    treasure(PROUD_PEBBLE, NULL, "proudPebble");
    trail(BODKIN, 1, NULL);
    small(MARCH);
    treasure(HALF_TICKET, "waitingPost", NULL);
    trail(BODKIN, 2, "bodkinPool");
    assert(ownsArm(&g.p, BODKIN) && holds(&g.p, SWORD) && !strcmp(gearName(&g.p, SWORD), "Bodkin"));
    toArea(EMBERFALL);
    small(EMBERFALL);
    treasure(BOTTLED_SNEEZE, NULL, "sneeze");
    trail(NUMBER_NINE, 2, "hotPan");
    assert(ownsArm(&g.p, NUMBER_NINE) && holds(&g.p, MAUL));
    small(UNDERDEEP);
    treasure(POCKET_DARK, NULL, "pocketDark");
    small(GLASS_COAST);
    treasure(STAYED_WAVE, NULL, "stayedWave");
    trail(COME_BACK, 0, NULL);
    small(KINGS_REST);
    treasure(ROYAL_LIST, "nervousDrain", "royalList");
    trail(COME_BACK, 1, "chalkWizard");
    for (int a = 0; a < AREAS; a++) // And wherever else the wind's been
        for (int k = 0; k < SETS * SET_SIZE; k++)
            if (sites[KEEPING + k].area == a && !(g.p.keeping >> k & 1))
                small(a);
    toArea(FIELD);
    trail(COME_BACK, 2, NULL);
    trail(HOPSCOTCH, 2, "duckPicture");
    assert(armsOwned(&g.p) == ARMS && treasuresFound(&g.p) == ODDITIES && onShow(&g.p) == ODDITIES + ARMS + SETS * SET_SIZE && valid(&g.p));
    for (int k = SIDE_BODKIN; k <= SIDE_TREASURES; k++)
        assert(sideDone(&g.p, k) && !sideOpen(&g.p, k));
    assert(valid(&g.p));
    puts("PASS twelve odd things, four trails, twenty-four small ones, and all of it on show");
    assert(!verifyRun(&g, "treasures")); // The old stopping point misses supper.
    panSupper();
}

// Somebody who's been everywhere and picked up everything takes it all home at once.
void fullHallWalk(void) {
    Save p = {.hp = 100, .area = FIELD, .x = 10, .z = -19, .gold = 100, .xp = 900, .clock = 15000, .flags = ARMED | FORGED | WOOD | BOSS | HATCH | PAID | DEED, .puzzle = 3,
              .weapon = SWORD, .maul = 1, .upgrades = 3, .tea = 2, .arms = 0xff, .oddities = 0xfff, .keeping = 0xffffff};
    assert(valid(&p) && writeSave(0, &p));
    init(&g);
    press(A);
    assert(g.page == PLAY && g.p.keeping == 0xffffff && valid(&g.p));
    home();
    use(CELLAR_HATCH);
    trailTo(2.4f, -6);
    word(VELVET_MOLE, "I'm Velvet", NULL);
    for (int k = 0; k < SETS; k++) {
        int gold = g.p.gold;
        assert(sideSite(&g.p, SIDE_KEEPING) == SET_WALL + k);
        visit(SET_WALL + k);
        word(SET_WALL + k, "ight", NULL);
        if (k == LOST_BELLS)
            pauseSteps(220);
        standBy(SET_WALL + k, 2.6f);
        pauseSteps(30);
        mark(k == LOST_BELLS ? "bellTree" : k == ODD_SOCKS ? "sockLine" : "fountainUp");
        assert(setShown(&g.p, k) && g.p.gold == gold + 60);
    }
    assert(sideDone(&g.p, SIDE_KEEPING));
    visit(CELLAR_OUT);
    look(0, 4, .02f);
    mark("fullHall");
    visit(ARM_ARCH + HOPSCOTCH);
    look(-2.5f, 12, .04f);
    mark("fourArches");
    // Each label gives you back the benefit you read about on the road.
    static const char *const clue[] = {
        "dodge", "sun tea", "mana", "maul", "arrows", "stamina", "40 health", "sunrise",
        "staff", "Glow", "Frost", "extra coin",
    };
    _Static_assert(COUNT(clue) == ODDITIES, "one label for every oddity");
    int paid = g.p.gold;
    for (int k = 0; k < ODDITIES; ++k) {
        visit(PLINTH + k);
        word(PLINTH + k, clue[k], k == ROYAL_LIST ? "shoppingList" : k == HALF_TICKET ? "ferryFare" : NULL);
        assert(g.p.gold == paid && g.p.oddities == p.oddities);
    }
    // The pack, and which of the pair
    press(SELECT);
    for (int i = 0; i < 9 && g.bookTab != PACK; i++)
        press(RIGHT);
    g.row = 0;
    assert(g.page == BOOK && g.bookTab == PACK && g.p.weapon);
    while (gear[g.row].id != SWORD)
        press(DOWN);
    press(A);
    if (!holds(&g.p, SWORD))
        press(A);
    assert(holds(&g.p, SWORD));
    pauseSteps(10);
    mark("packBodkin");
    press(A);
    assert(!holds(&g.p, SWORD) && g.p.weapon == SWORD && ownsArm(&g.p, BODKIN));
    press(A);
    press(B);
    resumeTrip();
    visit(CELLAR_OUT);
    use(CELLAR_OUT);
    go(0, -2.4f);
    use(LEAVE);
    trailTo(10, -22);
    look(10, -15, .08f);
    pauseSteps(20);
    mark("facesOnThePath");
    travelTo(bellSite(MAP_WINDMERE));
    wind(-3, 20.4f);
    look(-3, 24, .06f);
    pauseSteps(20);
    mark("fourOddSocks");
    assert(valid(&g.p));
    puts("PASS every stand, every hook, eight faces up a path and four socks on a horse");
}

static Game t;
static const Save owner = {.hp = 100, .area = FIELD, .z = -30, .gold = 100, .xp = 900, .flags = ARMED | FORGED | WOOD | BOSS | HATCH | PAID | DEED, .puzzle = 3,
                           .weapon = SWORD, .maul = 1, .upgrades = 3};
static void stand(Save p) {
    resume(&t, p);
    t.page = PLAY;
}
static void beat(Cmd c) {
    step(&t, c);
}
static bool may(unsigned arms, unsigned odd, unsigned keep) {
    Save p = owner;
    p.arms = arms, p.oddities = odd, p.keeping = keep;
    return valid(&p);
}
static void rules(void) {
    enum { IN = SAW_CELLAR };
    assert(may(0, 0, 0) && may(0x0003, 1, 1) && may(0x01ff, 0xfff, 0xffffff) && may(IN | MET_VELVET, 0, 0xffffff | 7u * SET_SHOWN | SOCKS_OFF));
    assert(!may(ARM_READY, 0, 0) && !may(0x0002 | ARM_READY, 0, 0) && !may(MET_VELVET, 0, 0) && !may(IN, 0, SET_SHOWN) && !may(IN, 0, 0xffffff | SOCKS_OFF) &&
           !may(0, 0, 0xffffff | SET_SHOWN) && !may(1 << 14, 0, 0) && !may(0, 1u << (ODDITIES + COLD_POOLS), 0) && !may(0, 0, 1u << 28));
    Save p = owner;
    p.area = TREASURE_HALL, p.z = -8;
    assert(!valid(&p)); // Nobody's shown you yet
    p.arms = SAW_CELLAR;
    assert(valid(&p));
    p.flags &= ~DEED;
    assert(!valid(&p));
    // It's all kept, exactly.
    p = owner;
    p.arms = SAW_CELLAR | MET_VELVET | 0xff | 5 * ARM_READY, p.oddities = ODD_BITS & ~4, p.keeping = 0xffffff | 5u * SET_SHOWN;
    Save back;
    init(&g);
    assert(valid(&p) && writeSave(g.slot, &p) && load(g.slot, &back) == SLOT_READY && back.arms == p.arms && back.oddities == p.oddities && back.keeping == p.keeping);
    // Every sentence in the whole business fits in its box.
    int said = 0;
    for (int full = 0; full < 3; full++)
        for (int site = ODD_PLACE; site <= CELLAR_GUEST; site++)
            for (int again = 0; again < 5; again++) {
                if (site == CELLAR_OUT || site == CELLAR_HATCH)
                    continue;
                p = owner;
                p.arms = SAW_CELLAR | (full ? MET_VELVET : 0) | (full == 2 ? 0xff : full * 0x55);
                p.oddities = full == 2 ? 0xfff : 0, p.keeping = full == 2 ? 0xffffff : full ? 0x111111 : 0;
                if (full)
                    p.frost = FROST_KNOWN & ~0, p.knock = ENTERED_BOUGH | MET_JOSS, p.hold = 0;
                p.sunrises = again;
                p.area = sites[site].area, p.x = sites[site].x, p.z = sites[site].z;
                stand(owner);
                t.p = p;
                t.trove.remark = again;
                for (int twice = 0; twice < 3; twice++) {
                    const char *line = troveVisit(&t, site);
                    if (line && strlen(line) > 157)
                        fprintf(stderr, "%d letters: %s\n", (int)strlen(line), line);
                    assert(!line || (*line && strlen(line) <= 157));
                    said += line != NULL;
                }
            }
    for (int k = 0; k < ARMS; k++) {
        assert(strlen(armTrails[k].trick) < 80);
        for (int i = 0; i < ARM_STEPS; i++)
            assert(strlen(armTrails[k].found[i]) <= 157);
    }
    printf("PASS %d sentences, one kind of box, and nothing on show that nobody found\n", said);
}
static void pools(void) {
    // Water stops you until it's ice. The rock in the middle always does.
    int n = 0;
    for (int k = 0; k < PROPS; k++) {
        if (propAsks(k) != ASKS_FROST)
            continue;
        const Site *s = sites + ODD_PLACE + k;
        Save p = owner;
        p.area = s->area;
        assert(poolBlocks(&p, s->x + 1.2f, s->z, .3f) && poolBlocks(&p, s->x, s->z, .3f) && !poolBlocks(&p, s->x + 2.3f, s->z, .3f));
        p.oddities = (ODD_BITS >> ODDITIES) << ODDITIES;
        assert(!poolBlocks(&p, s->x + 1.2f, s->z, .3f) && poolBlocks(&p, s->x, s->z, .3f));
        n++;
    }
    assert(n == COLD_POOLS);
    // Every hiding place wants the thing that it wants, and nothing else will do.
    for (int k = 0; k < PROPS; k++)
        for (int asks = ASKS_FROST; asks <= ASKS_RING; asks++) {
            const Site *s = sites + ODD_PLACE + k;
            stand(owner);
            t.p.area = s->area, t.p.x = s->x + 1, t.p.z = s->z;
            askProps(&t, asks, 3);
            assert((t.trove.open == k + 1) == (asks == propAsks(k)));
        }
    printf("PASS %d pools you can't walk on until you can, and %d places that know what they want\n", n, PROPS);
}
// One small foe on its own, wherever it's put, with nobody else about.
static int alone(float x, float z, int hp) {
    int who = -1;
    for (int j = 0; j < ENCOUNTERS; j++) {
        if (who < 0 && encounters[j].area == FIELD && encounters[j].kind == HOUND) {
            who = j;
            t.enemy[j].x = x, t.enemy[j].z = z, t.enemy[j].hp = hp, t.enemy[j].under = 0;
            t.enemy[j].wait = 999;
        } else if (hostile(&t, j) && dist(t.enemy[j].x - t.p.x, t.enemy[j].z - t.p.z) < 30)
            t.enemy[j].hp = 0;
    }
    return who;
}
static Point lawn; // Somewhere flat with nothing in the way for ten good steps
static void findLawn(void) {
    for (int i = 0; i < 9000; i++) {
        lawn = (Point){-45 + i % 90, -45 + i / 90};
        bool good = true;
        for (int k = 0; k < 14 && good; k++)
            for (int j = -1; j <= 4 && good; j++)
                good = !solid(FIELD, lawn.x + j, lawn.z + k - 1, .6f) && fabsf(surface(FIELD, lawn.x + j, lawn.z + k - 1) - surface(FIELD, lawn.x, lawn.z)) < .5f;
        if (good)
            return;
    }
    assert(!"a lawn");
}
static Save armed(int id, bool other) {
    Save p = owner;
    p.area = FIELD, p.x = lawn.x, p.z = lawn.z, p.weapon = id;
    p.arms = 0xff | (other ? (unsigned)ARM_READY << armOf(id) : 0);
    return p;
}
static void tricks(void) {
    findLawn();
    // Nobody gives up what they've always had. The old four stay the stronger hitters.
    for (int k = 0; k < ARMS; k++) {
        int id = gear[k].id;
        stand(armed(id, false));
        int heavy = damage(&t, id), slow = weaponDelay(&t.p, id);
        float reach = weaponReach(&t.p, id);
        const char *old = gearName(&t.p, id);
        assert(!holds(&t.p, id) && reach == weapon(id)->reach && !strcmp(pairName(&t.p, id), armTrails[k].name));
        swapArm(&t.p, id);
        assert(holds(&t.p, id) && valid(&t.p) && damage(&t, id) < heavy && weaponDelay(&t.p, id) <= slow && !strcmp(pairName(&t.p, id), old));
        swapArm(&t.p, id);
        assert(damage(&t, id) == heavy && weaponReach(&t.p, id) == reach);
        Save p = armed(id, false); // Not found, so not swapped
        p.arms = 0;
        swapArm(&p, id);
        assert(!p.arms);
    }
    // Bodkin: sooner, further, and a step in.
    int soon[2];
    float went[2];
    for (int other = 0; other < 2; other++) {
        stand(armed(SWORD, other));
        int foe_ = alone(lawn.x, lawn.z + 3.1f, 500);
        assert(foe_ >= 0);
        t.p.yaw = t.face = 0;
        soon[other] = 0;
        int hp = t.enemy[foe_].hp;
        for (int i = 0; i < 60 && t.enemy[foe_].hp == hp; i++, soon[other]++) {
            t.enemy[foe_].x = lawn.x, t.enemy[foe_].z = lawn.z + 3.1f;
            beat((Cmd){.held = X, .hit = i ? 0 : X});
        }
        went[other] = t.p.z - lawn.z;
    }
    assert(soon[1] < soon[0] && went[1] > went[0] + .25f);
    // Hopscotch: one arrow, three foes. An ordinary one stops at the first.
    for (int other = 0; other < 2; other++) {
        stand(armed(BOW, other));
        t.p.yaw = t.face = 0;
        int foes[3], n = 0;
        static const Point at[3] = {{0, 5}, {3.4f, 7}, {.4f, 9.6f}};
        Point o = lawn;
        for (int j = 0; j < ENCOUNTERS; j++)
            if (encounters[j].area == FIELD) {
                if (n < 3 && encounters[j].kind == HOUND) {
                    foes[n] = j;
                    t.enemy[j].x = o.x + at[n].x, t.enemy[j].z = o.z + at[n].z, t.enemy[j].hp = 500, t.enemy[j].under = 0;
                    n++;
                } else
                    t.enemy[j].hp = 0;
            }
        assert(n == 3);
        fire(&t, -1, BOW, o.x, o.z, 0, 16, 20);
        for (int i = 0; i < 90; i++) {
            for (int k = 0; k < 3; k++)
                t.enemy[foes[k]].x = o.x + at[k].x, t.enemy[foes[k]].z = o.z + at[k].z;
            beat((Cmd){0});
        }
        int hit = 0, last = 0;
        for (int k = 0; k < 3; k++) {
            int lost = 500 - t.enemy[foes[k]].hp;
            hit += lost > 0;
            assert(!k || lost < last || !other); // Softer each time
            last = lost;
        }
        if (hit != (other ? 3 : 1))
            fprintf(stderr, "arrow %d: %d foes, left with %d %d %d\n", other, hit, t.enemy[foes[0]].hp, t.enemy[foes[1]].hp, t.enemy[foes[2]].hp);
        assert(hit == (other ? 3 : 1));
    }
    // Come-Back: twice, once each way, and home again with some of the mana.
    for (int other = 0; other < 2; other++) {
        stand(armed(STAFF, other));
        int foe_ = alone(lawn.x, lawn.z + 4.0f, 500);
        t.p.yaw = t.face = 0;
        t.mana = 60;
        int blows = 0, hp = 500, gone = 0;
        beat((Cmd){.held = X, .hit = X});
        float low = t.mana;
        for (int i = 0; i < 200; i++) {
            t.enemy[foe_].x = lawn.x, t.enemy[foe_].z = lawn.z + 4.0f;
            beat((Cmd){0});
            low = fminf(low, t.mana);
            if (t.enemy[foe_].hp < hp)
                blows++, hp = t.enemy[foe_].hp;
            bool flying = false;
            for (int k = 0; k < PROJECTILES; k++)
                flying |= t.fight.shots[k].left > 0;
            gone = flying ? i : gone;
        }
        if (blows != (other ? 2 : 1) || gone >= 199)
            fprintf(stderr, "staff %d: %d blows, gone at %d, foe has %d\n", other, blows, gone, t.enemy[foe_].hp);
        assert(blows == (other ? 2 : 1) && gone < 199);
    }
    // Number Nine: a dong, a daze and a return to sender.
    for (int other = 0; other < 2; other++) {
        stand(armed(MAUL, other));
        int foe_ = alone(lawn.x, lawn.z + 2.0f, 500);
        t.p.yaw = t.face = 0;
        beat((Cmd){.hit = X});
        int stun = 0;
        for (int i = 0; i < 40; i++) {
            t.enemy[foe_].x = lawn.x, t.enemy[foe_].z = lawn.z + 2.0f;
            beat((Cmd){0});
            stun = t.enemy[foe_].stun > stun ? t.enemy[foe_].stun : stun;
        }
        assert(t.enemy[foe_].hp < 500 && stun >= (other ? 30 : 16));
        stand(armed(MAUL, other));
        foe_ = alone(lawn.x, lawn.z + 8.0f, 500);
        t.p.yaw = t.face = 0;
        t.fight.shots[0] = (Missile){.owner = foe_, .weapon = STAFF, .damage = 9, .x = lawn.x, .z = lawn.z + 4, .dz = -1, .left = 12, .origin = {lawn.x, lawn.z + 8}};
        bool back = false;
        bool dong = false;
        for (int i = 0; i < 60 && !back; i++) {
            float d = t.fight.shots[0].z - t.p.z;
            beat((Cmd){.hit = !t.attack && d < 4.6f ? X : 0});
            dong |= t.sound == PAN_DONG;
            for (int k = 0; k < PROJECTILES; k++)
                back |= t.fight.shots[k].left > 0 && t.fight.shots[k].reflected;
        }
        assert(back == other && dong == other);
    }
    puts("PASS a quick sword, an arrow round a corner, a light that comes home and a very loud pan");
}
static void gifts(void) {
    // Twelve small presents, and each of them does what it says.
    Save p = owner;
    stand(p);
    float ease = dodgeEase(&t.p);
    int bow = damage(&t, BOW), staff = damage(&t, STAFF), maul = damage(&t, MAUL), sword = damage(&t, SWORD);
    int tea = teaHealing(&t.p);
    for (int k = 0; k < ODDITIES; ++k) {
        t.p.oddities = 1u << k;
        assert(teaHealing(&t.p) == tea + (k == LAST_SUMMER ? 10 : 0));
        assert(damage(&t, BOW) == bow + (k == SPARE_EAR ? 2 : 0));
        assert(damage(&t, STAFF) == staff + (k == BOTTLED_SNEEZE ? 2 : 0));
        assert(damage(&t, MAUL) == maul + (k == PROUD_PEBBLE ? 3 : 0));
        assert(damage(&t, SWORD) == sword);
        assert(dodgeEase(&t.p) == (k == LEFT_BOOT ? .8f : 1));
    }
    t.p.oddities = 0xfff;
    assert(dodgeEase(&t.p) < ease && damage(&t, BOW) > bow && damage(&t, STAFF) > staff && damage(&t, MAUL) > maul && damage(&t, SWORD) == sword);
    int gold = t.p.gold;
    troveMorning(&t.p);
    assert(t.p.gold == gold + 3);
    assert(t.p.ferryWalk == FERRY_WALK);
    for (int room = 0; room <= 3; ++room) {
        t.p.ferryWalk = 0;
        t.p.gold = MAX_COINS - room;
        const char *label = troveVisit(&t, PLINTH + HALF_TICKET);
        assert(strstr(label, room < 3 ? "as will fit" : "dry each stamp"));
        troveMorning(&t.p);
        assert(t.p.gold == MAX_COINS && valid(&t.p));
        assert(t.p.ferryWalk == (room ? FERRY_WALK : 0));
        assert(strstr(troveVisit(&t, PLINTH + HALF_TICKET), room ? "Wet ink" : "as will fit"));
        t.p.gold -= 5;
        troveMorning(&t.p);
        assert(t.p.gold == MAX_COINS - (room ? 5 : 2));
    }
    float mana[2], puff[2];
    int health[2];
    for (int k = 0; k < 2; k++) {
        p.oddities = k ? 0xfff : 0;
        p.hp = 20;
        stand(p);
        t.mana = 10;
        t.energy = 10;
        for (int i = 0; i < 300; i++)
            beat((Cmd){0});
        mana[k] = t.mana, puff[k] = t.energy, health[k] = t.p.hp;
    }
    assert(mana[1] > mana[0] && puff[1] > puff[0] && health[1] > health[0]);
    // Three out of the ordinary, by the buttons
    int hop = ODD_PLACE + LAST_SUMMER, eyes_ = ODD_PLACE + SPARE_EAR;
    p = owner;
    p.area = WINDMERE, p.x = sites[hop].x + 1.4f, p.z = sites[hop].z;
    stand(p);
    troveVisit(&t, hop);
    for (int k = 1; k <= 3; k++) {
        assert(!propOpen(&t, LAST_SUMMER));
        t.y = .5f;
        troveTick(&t);
        t.y = 0;
        troveTick(&t);
    }
    assert(propOpen(&t, LAST_SUMMER));
    p.area = BLACKROOT, p.x = sites[eyes_].x + 1.4f, p.z = sites[eyes_].z;
    stand(p);
    troveVisit(&t, eyes_);
    for (int i = 0; i < 400; i++) { // One wriggle and you start again
        t.moving = i % 150 == 149;
        troveTick(&t);
        assert(!propOpen(&t, SPARE_EAR));
    }
    puts("PASS twelve small presents, three hops and one very long stare");
}
static void hall(void) {
    // There's room to get right round everything, and nobody's left standing in a stand.
    for (int k = 0; k < ODDITIES; k++) {
        const Site *s = sites + PLINTH + k;
        Game full = {.p = {.oddities = 1u << k}}, bare = {0}; // Called after what's on it
        assert(!strcmp(liveSite(&full, PLINTH + k).name, oddities[k].name) && !strcmp(liveSite(&bare, PLINTH + k).name, s->name));
        for (int i = 0; i < 12; i++)
            assert(!solid(TREASURE_HALL, s->x + 1.05f * sinf(i * PI / 6), s->z + 1.05f * cosf(i * PI / 6), .32f));
    }
    for (int i = 0; i < 24; i++)
        assert(!solid(TREASURE_HALL, 2.5f * sinf(i * PI / 12), 2.5f * cosf(i * PI / 12), .32f));
    for (int x = -11; x <= 11; x++) // A clear walk along the four arches
        assert(!solid(TREASURE_HALL, x * .8f, 9.2f, .32f));
    // Somebody new every morning, once there's something to see
    Save p = owner;
    p.arms = SAW_CELLAR | MET_VELVET;
    assert(!cellarGuest(&p));
    p.oddities = 7;
    int seen = 0;
    for (p.sunrises = 0; p.sunrises < 8; p.sunrises++)
        assert(cellarGuest(&p)), seen |= 1 << guestToday(&p);
    assert(seen == (1 << GUESTS_SHOWN) - 1);
    puts("PASS a hall with room all the way round everything in it");
}
static void earlyCollector(void) {
    Save p = owner;
    p.keeping = 0xffffff; // All three sets before ever visiting the cottage.
    p.flags &= ~(PAID | DEED);
    p.flags |= HEARD | PRINTS | OPEN;
    for (int i = 0; i < 3; i++) {
        assert(valid(&p) && sideOpen(&p, SIDE_KEEPING));
        stand(p);
        trackQuest(&t, Q_LAMP);
        followSide(&t, SIDE_KEEPING, false);
        Point to;
        int site = i == 0 ? KEEPER : COTTAGE;
        assert(goal(&t)->site == site && siteStands(&t, site) && destination(&t, &to));
        assert(spotPin(&t) == SET_WALL && t.p.tracked == Q_LAMP);
        assert(areaPin(&t) == TREASURE_HALL && valid(&t.p));
        p.flags |= i ? DEED : PAID;
    }
}
void troveChecks(void) {
    earlyCollector();
    rules();
    pools();
    tricks();
    gifts();
    hall();
}
