#include "conversations.h"
#include "pilot.h"
#include <stdlib.h>
#include <string.h>

// A town with warm walls, a mountain with a splinter in it, and a machine that
// nobody had told to stop. Walked with buttons, then counted from every side.
static void lookAt(float x, float z, const char *frame) {
    look(x, z, .08f);
    pauseSteps(30);
    mark(frame);
}
static void hears(int site, const char *word, const char *frame) {
    travelTo(site);
    signSays(site, word, frame);
    resumeTrip();
}
static void workBellows(const char *frame) {
    travelTo(FORGE_BELLOWS);
    look(sites[FORGE_BELLOWS].x, sites[FORGE_BELLOWS].z, .1f);
    press(A);
    assert(g.page == FORGE_HEAT);
    for (int n = 0; n < 40 && g.page == FORGE_HEAT; n++) {
        int lever = 0, left = heatHint(heatBoards + g.heat.round, g.heat.heat, &lever);
        if (g.heat.wait || !left) {
            cmd((Cmd){0});
            n--;
            continue;
        }
        while (g.heat.lever != lever)
            press(RIGHT);
        if (frame && g.heat.round == 1 && g.heat.pulls == 1) {
            press(Y);
            pauseSteps(40);
            mark(frame);
            press(Y);
            frame = NULL;
        }
        press(A);
    }
    assert(!frame && g.page == TALK && g.dialog == FORGE_BELLOWS && (g.p.ember & LIT_FORGE));
    sayGoodbye();
}
static void loadCarts(const char *frame) {
    travelTo(CART_WEIGHTS);
    look(sites[CART_WEIGHTS].x, sites[CART_WEIGHTS].z, .1f);
    press(A);
    assert(g.page == CART_SCALES);
    for (int n = 0; n < 60 && g.page == CART_SCALES; n++) {
        int stone = 0, place = 0, left = cartHint(cartBoards + g.carts.round, g.carts.state, &stone, &place);
        if (g.carts.wait || !left) {
            cmd((Cmd){0});
            n--;
            continue;
        }
        while (g.carts.stone != stone)
            press(RIGHT);
        if (frame && g.carts.round == 2 && g.carts.moves > 1) {
            press(Y);
            pauseSteps(40);
            mark(frame);
            press(Y);
            frame = NULL;
        }
        while (g.page == CART_SCALES && !g.carts.wait && cartPlace(g.carts.state, stone) != place)
            press(cartPlace(g.carts.state, stone) + 1 == place ? A : DOWN);
    }
    assert(!frame && g.page == TALK && (g.p.ember & SET_CARTS));
    sayGoodbye();
}
static void pullTooth(const char *frame) {
    travelTo(DRILL_TOOTH);
    look(0, 17, .02f);
    press(A);
    assert(g.page == SLOW_PULL && !g.pull.notch && !breathingOut(&g.pull));
    press(A); // Too soon. Nothing happens, except that somebody tells you.
    assert(g.pull.early && !g.pull.notch);
    for (int i = 0; i < 2400 && g.page == SLOW_PULL; i++) {
        if (breathingOut(&g.pull) && !g.pull.pulled && !g.pull.done && g.pull.clock > 30) {
            if (frame && g.pull.notch == 3) {
                mark(frame);
                frame = NULL;
            }
            press(A);
        } else
            cmd((Cmd){0});
    }
    assert(!frame && g.page == TALK && (g.p.ember & PULLED_SPLINTER));
    pauseSteps(40);
    mark("tooth");
    sayGoodbye();
}

static void warmDoor(void) {
    for (int hop = 0; hop < 12 && goal(&g)->site != EMBER_GATE; hop++) {
        int site = goal(&g)->site;
        seek(site, NULL);
        use(site);
    }
    seek(EMBER_GATE, NULL);
    look(41, 24, .02f);
    pauseSteps(20);
    mark("warmDoor");
    use(EMBER_GATE);
    assert(g.p.area == EMBERFALL && g.p.ember == ENTERED_EMBER && valid(&g.p));
    pauseSteps(20);
    trailTo(0, -13.4f);
    lookAt(0, 6, "emberfall");
}
static void takeLead(void) {
    press(SELECT);
    if (g.page != BOOK)
        press(SELECT);
    press(SPRINT);
    assert(g.page == CONTENTS && g.index.leads);
    for (int i = 0; i < g.index.count && g.index.ids[g.index.cursor] != Q_EMBER; i++)
        press(DOWN);
    assert(g.index.ids[g.index.cursor] == Q_EMBER);
    press(X);
    if (g.page == BOOK)
        press(B);
    assert(g.page == PLAY && g.p.tracked == Q_EMBER && !g.p.ember);
}
void mendMountain(void) {
    takeLead();
    warmDoor();
    // The lift is asleep, and nobody minds you asking.
    hears(MINE_LIFT, "stone cold", NULL);
    assert(!(g.p.ember & ENTERED_MINE));
    hears(HOT_SPRING, "up to your knees", "footbath");
    hears(FIVE_HOOKS, "sixth hook", "sixHooks");
    hears(ONDRA, "not got patience", "ondra");
    assert(goal(&g)->site == FORGE_BELLOWS);
    workBellows("bellows");
    trailTo(0, 4.4f);
    lookAt(0, 13, "forgeLit");
    hears(ONDRA, "lift's awake", NULL);
    travelTo(MINE_LIFT);
    use(MINE_LIFT);
    assert(g.p.area == LISTENING_MINE && (g.p.ember & ENTERED_MINE));
    trailTo(0, -10);
    lookAt(0, 0, "standingBridge");
    // The gap is only ever something to look at.
    trailTo(0, -7);
    for (int i = 0; i < 90; i++)
        cmd((Cmd){.z = 1});
    assert(g.p.z < GAP_Z - GAP_HALF && g.p.hp > 0);
    hears(GLASS_SEAM, "One a day", "skySeam");
    assert(stock(&g.p, SKY_GLASS) >= 1);
    signSays(GLASS_SEAM, "gone dark", NULL);
    resumeTrip();
    loadCarts("twoCarts");
    trailTo(0, -8);
    lookAt(0, 0, "levelBridge");
    trailTo(0, 0);
    hears(DRILL_TOOTH, "isn't rock", NULL);
    hears(SHALE, "I listen", "shale");
    hears(LISTEN_WALL, "It IS the mountain", NULL);
    hears(DRILL_RIG, "Dig until I send word", "lightDrill");
    assert(goal(&g)->site == MINE_UP && !(g.p.ember & HAVE_TONGS));
    travelTo(ONDRA);
    signSays(ONDRA, "wait till they breathe out", NULL);
    resumeTrip();
    assert(g.p.ember & HAVE_TONGS);
    travelTo(DRILL_TOOTH);
    lookAt(0, 17, "breathingWall");
    pullTooth("slowPull");
    hears(DRILL_TOOTH, "plaster", NULL);
    hears(SHALE, g.p.choir & BELL_CHOSEN ? "bell" : "In. Out.", NULL);
}
void emberWalk(void) {
    int xp = g.p.xp;
    mendMountain();
    travelTo(ONDRA);
    signSays(ONDRA, "Brass outside. Good iron inside! Five hinges and a stool. We always make one extra. Nobody remembers why",
             "extraStool");
    wearReward(SMITH_APRON, "apronFront", "apronBack");
    resumeTrip();
    assert(completed(&g.p, Q_EMBER) && g.p.xp == xp + 100 && canWear(&g.p, SMITH_APRON) && valid(&g.p));
}
void workingsWalk(void) {
    hears(NUB, "painted the red sign", "nub");
    travelTo(WORKINGS_GATE);
    signSays(WORKINGS_GATE, "never need to go in", "nubsSign");
    assert(g.p.area == EMBERFALL && !(g.p.ember & ENTERED_WORKINGS));
    press(A);
    assert(g.p.area == OLD_WORKINGS && (g.p.ember & ENTERED_WORKINGS));
    int health = g.p.hp;
    for (int i = 0; i < 300; i++) {
        cmd((Cmd){0});
        assert(g.p.hp >= health);
    }
    hears(TALLY_BOARD, "one more", NULL);
    trailTo(0, -17);
    lookAt(0, -6, "workLine");
    trailTo(0, -12);
    winAgainst(WORK_FOES, "clinkerRoll", "clinkerCold");
    winAgainst(WORK_FOES + 3, "hufferPuff", NULL);
    trailTo(0, -9);
    trailTo(0, -17);
    hears(WORK_LAMP, "tin of soup", NULL);
    assert(g.p.hp == 100);
    trailTo(0, -9);
    for (int n = WORK_FOES; n < COLOSSUS_FOE; n++)
        if (g.enemy[n].hp > 0)
            winAgainst(n, NULL, NULL);
    hears(CLINKER_CHEST, "baker", NULL);
    hears(TOOL_CHEST, "smile", NULL);
    hears(WORK_LAMP, "tin of soup", NULL);
    trailTo(0, -9);
    for (int n = WORK_FOES; n < COLOSSUS_FOE; n++)
        if (g.enemy[n].hp > 0)
            winAgainst(n, NULL, NULL);
    int gold = g.p.gold;
    trailTo(0, 7);
    coolDown(COLOSSUS_FOE, "colossus", NULL);
    assert((g.p.ember & BEAT_COLOSSUS) && g.p.gold == gold + 50);
    pauseSteps(60);
    trailTo(0, 9);
    lookAt(3.4f, 16.6f, "bigSitDown");
    hears(COLOSSUS_SEAT, "for your pocket", NULL);
    assert(g.p.ember & WARM_STONE);
    puts("PASS a red sign, a gold line, five hot nuisances and one very large sit down");
    // Keep the warm stone through the climb out, a restart and a second
    // visit. The Colossus remembers the first visit and only gives it once.
    int paid = g.p.gold, xp = g.p.xp;
    unsigned history = g.p.ember;
    trailTo(0, 9);
    trailTo(0, -9);
    trailTo(0, -17);
    travelTo(WORKINGS_OUT);
    mark("outByTheLamp");
    use(WORKINGS_OUT);
    assert(g.p.area == EMBERFALL && g.p.ember == history);
    resumeTrip();
    assert(g.p.area == EMBERFALL && g.p.ember == history);
    travelTo(WORKINGS_GATE);
    use(WORKINGS_GATE);
    assert(g.p.area == OLD_WORKINGS && !g.enemy[COLOSSUS_FOE].hp);
    trailTo(0, -9);
    trailTo(0, 9);
    hears(COLOSSUS_SEAT, "warm as a loaf", "backToSit");
    resumeTrip();
    assert(g.p.ember == history && g.p.xp == xp && g.p.gold == paid);
}
void emberOpens(void) {
    init(&g);
    assert(g.slotState[0] == SLOT_MOVED); // Asleep on the path, where there's a rock now.
    press(A);
    Save old = g.p;
    assert(g.page == PLAY && g.p.area == SPINE && !solid(SPINE, g.p.x, g.p.z, .31f) && !old.ember);
    assert(hasPage(availableLeads(&old), Q_EMBER) && journalRow(&old, Q_EMBER) < 0);
    takeLead();
    warmDoor();
    travelTo(EMBER_OUT);
    use(EMBER_OUT);
    assert(g.p.area == SPINE);
    resumeTrip();
    resumeTrip();
    assert(g.p.ember == ENTERED_EMBER && g.p.gold == old.gold && g.p.xp == old.xp && g.p.inn == old.inn &&
           g.p.court == old.court && g.p.choir == old.choir && g.p.outfit == old.outfit &&
           samePages(finishedStories(&g.p), finishedStories(&old)) && !memcmp(g.p.jobs, old.jobs, sizeof old.jobs));
    puts("PASS a finished 0.81 traveler warms their hands and keeps every earlier record");
}

static Game t;
static const Save smith = {.hp = 100, .area = EMBERFALL, .z = -10, .gold = 60, .flags = ARMED, .weapon = SWORD, .ember = ENTERED_EMBER};
static void stand(Save p) {
    resume(&t, p);
    t.page = PLAY;
}
static void tap(int button) {
    step(&t, (Cmd){.hit = button, .held = button});
    step(&t, (Cmd){0});
}
static void puzzles(void) {
    int most = 0;
    for (int n = 0; n < HEAT_BOARDS; n++) {
        const HeatBoard *b = heatBoards + n;
        assert(b->start != b->want && b->want > 0 && b->want < HEAT_TOP);
        for (int h = 0; h <= HEAT_TOP; h++) { // No heat at all is a dead end.
            int lever = -1, left = heatHint(b, h, &lever), at = h;
            assert(left >= 0 && (left || h == b->want));
            for (int i = left; i > 0; i--) {
                assert(heatHint(b, at, &lever) == i);
                at = heatPull(b, at, lever);
            }
            assert(at == b->want);
            if (h == b->start) {
                assert(left > most); // Each is a little longer than the last.
                most = left;
            }
        }
        assert(heatPull(b, -1, 0) == -1 && heatPull(b, 0, 3) == -1 && heatPull(b, 0, 2) == 0);
    }
    assert(most <= 6);
    for (int n = 0; n < CART_BOARDS; n++) {
        const CartBoard *b = cartBoards + n;
        int level = 0, states = 1 << (2 * b->stones);
        assert(b->stones <= CART_STONES);
        for (int s = 0; s < states; s++) {
            int stone = 0, place = 0, left = cartHint(b, s, &stone, &place), at = s;
            assert((left >= 0) == cartValid(b, s));
            if (left < 0)
                continue;
            level += !left;
            assert(!left == cartLevel(b, s));
            for (; left > 0; left--) {
                at = cartMove(b, at, stone, place);
                assert(cartValid(b, at) && cartHint(b, at, &stone, &place) == left - 1);
            }
        }
        assert(level >= 1 && level <= 2 && !cartValid(b, states) && !cartValid(b, 3) && cartMove(b, 0, b->stones, 1) == -1);
    }
    puts("PASS thirteen heats, every load of stones, and always a way to the end of it");
}
static void breaths(void) {
    // At any age, pressing at the wrong moment costs nothing at all.
    for (int mode = 0; mode < 3; mode++) {
        Save p = smith;
        p.area = LISTENING_MINE;
        p.z = 12;
        p.ember = ENTERED_EMBER | MET_ONDRA | LIT_FORGE | ENTERED_MINE | SET_CARTS | MET_SHALE | HEARD_MOUNTAIN | READ_DRILL | HAVE_TONGS;
        assert(valid(&p));
        stand(p);
        t.opt.mode = mode;
        assert(!emberVisit(&t, DRILL_TOOTH) && t.page == SLOW_PULL);
        int i, wrong = 0;
        for (i = 0; i < 6000 && t.page == SLOW_PULL; i++) {
            bool press = i % 9 == 0;
            int before = t.pull.notch;
            bool open = breathingOut(&t.pull) && !t.pull.pulled;
            step(&t, press ? (Cmd){.hit = A, .held = A} : (Cmd){0});
            assert(t.pull.notch == before || (press && open && t.pull.notch == before + 1));
            wrong += press && !open;
        }
        assert(t.page == TALK && (t.p.ember & PULLED_SPLINTER) && t.p.hp == 100 && wrong > 20);
    }
    // The gentlest breath waits. Nobody has to be quick.
    PullPanel *q = &t.pull;
    t.page = SLOW_PULL;
    t.opt.mode = 0;
    *q = (PullPanel){0};
    for (int i = 0; i < 4000; i++)
        slowPull(&t, (Cmd){0});
    assert(breathingOut(q) && !q->notch);
    tap(B);
    assert(t.page == PLAY);
    puts("PASS five breaths out, a hundred wrong presses, and no harm done");
}
static bool fair(unsigned k) {
    bool ok = !k || (k & ENTERED_EMBER);
    ok &= !(k & LIT_FORGE) || (k & MET_ONDRA);
    ok &= !(k & ENTERED_MINE) || (k & LIT_FORGE);
    ok &= !(k & (SET_CARTS | SEAM_TODAY)) || (k & ENTERED_MINE);
    ok &= !(k & (MET_SHALE | READ_DRILL)) || (k & SET_CARTS);
    ok &= !(k & HEARD_MOUNTAIN) || (k & MET_SHALE);
    ok &= !(k & HAVE_TONGS) || ((k & HEARD_MOUNTAIN) && (k & READ_DRILL));
    ok &= !(k & PULLED_SPLINTER) || (k & HAVE_TONGS);
    ok &= !(k & TOLD_ONDRA) || (k & PULLED_SPLINTER);
    ok &= !(k & ENTERED_WORKINGS) || (k & READ_WORKINGS);
    ok &= !(k >> 14 & 255 || k & READ_TALLY) || (k & ENTERED_WORKINGS);
    for (int i = 0; i < 3; i++)
        ok &= !(k & (unsigned)BEAT_CLINKER << i) || (k & (unsigned)SAW_CLINKER << i);
    ok &= !(k & WARM_STONE) || (k & BEAT_COLOSSUS);
    return ok;
}
static void records(void) {
    Save p = smith, disk;
    p.area = FIELD;
    int good = 0;
    for (unsigned story = 0; story < 4096; story++) // All of the story, then all of the danger
        for (int extra = 0; extra < 4; extra++) {
            p.ember = story | (extra & 1 ? READ_HOOKS : 0) | (extra & 2 ? SEAM_TODAY : 0);
            assert(validEmber(&p) == fair(p.ember));
            good += validEmber(&p);
        }
    for (unsigned below = 0; below < 4096; below++) {
        p.ember = ENTERED_EMBER | below << 12;
        assert(validEmber(&p) == fair(p.ember));
        good += validEmber(&p);
    }
    assert(good > 300);
    p.ember = EMBER_BITS + 1u;
    assert(!valid(&p));
    // Full, on disk and back. A morning changes only the seam.
    for (int area = EMBERFALL; area <= OLD_WORKINGS; area++) {
        p = smith;
        p.area = area;
        p.ember = EMBER_BITS;
        assert(valid(&p) && writeSave(0, &p) && load(0, &disk) == 1 && disk.ember == EMBER_BITS && disk.area == area);
        p.ember = 0;
        assert(!valid(&p));
    }
    p.ember = EMBER_BITS;
    emberMorning(&p);
    assert(p.ember == (EMBER_BITS & ~SEAM_TODAY));
    // Nobody can have saved on the far side of a bridge that isn't there.
    p = smith;
    p.area = LISTENING_MINE;
    p.ember = ENTERED_EMBER | MET_ONDRA | LIT_FORGE | ENTERED_MINE;
    p.z = -10;
    assert(valid(&p));
    p.z = 6;
    assert(!valid(&p));
    printf("PASS %d fair records of one mountain, and none of the others\n", good);
}
static void guidance(void) {
    // From every step of the story, the needle always has somewhere sensible to point.
    static const unsigned order[] = {ENTERED_EMBER, MET_ONDRA, LIT_FORGE, ENTERED_MINE, SET_CARTS, MET_SHALE,
                                     HEARD_MOUNTAIN, READ_DRILL, HAVE_TONGS, PULLED_SPLINTER, TOLD_ONDRA};
    unsigned k = 0;
    for (int i = 0; i < COUNT(order); i++) {
        Save p = smith;
        p.ember = k;
        const Task *next = &emberChapter(&p)->task;
        assert(emberOpen(&p, next->site) && strlen(emberChapter(&p)->story) > 20);
        for (int area = 0; k && area <= OLD_WORKINGS; area++) {
            p.area = area;
            p.tracked = Q_EMBER;
            p.z = -10;
            if ((area < EMBERFALL && !outside(area)) || !validEmber(&p))
                continue;
            stand(p);
            const Task *way = goal(&t);
            assert(way && (sites[way->site].area == area || (area != SPINE && area < EMBERFALL)));
            assert(*hintFor(&t, Q_EMBER));
        }
        k |= order[i];
    }
    Save p = smith;
    p.ember = k;
    assert(validEmber(&p) && completed(&p, Q_EMBER) && emberChapter(&p)->task.site < 0);
    // The notice waits for the bell in the water. Walking there does not.
    p = smith;
    p.area = FIELD;
    p.ember = 0;
    p.knock = ENTERED_BOUGH, p.hold = HOLD_BITS, p.march = MARCH_BITS;
    p.choir = CHOIR_BITS & ~HEARD_BREATHER;
    if (valid(&p))
        assert(!hasPage(availableLeads(&p), Q_EMBER));
    puts("PASS eleven steps, three rooms, and the needle right in all of them");
}
static void seam(void) {
    Save p = smith;
    p.area = LISTENING_MINE;
    p.ember = ENTERED_EMBER | MET_ONDRA | LIT_FORGE | ENTERED_MINE;
    p.sunrises = 3;
    stand(p);
    int had = stock(&t.p, SKY_GLASS);
    for (int day = 0; day < 4; day++) {
        for (int i = 0; i < 5; i++)
            assert(emberVisit(&t, GLASS_SEAM));
        assert(stock(&t.p, SKY_GLASS) == had + day + 1);
        emberMorning(&t.p);
    }
    while (changeStock(&t.p, SKY_GLASS, 1))
        ;
    had = stock(&t.p, SKY_GLASS);
    emberVisit(&t, GLASS_SEAM);
    assert(stock(&t.p, SKY_GLASS) == had && !(t.p.ember & SEAM_TODAY));
    // A full bag never eats a chest either.
    p.ember |= READ_WORKINGS | ENTERED_WORKINGS;
    p.area = OLD_WORKINGS;
    Save full = t.p;
    full.ember = p.ember;
    full.area = OLD_WORKINGS;
    stand(full);
    int gold = t.p.gold;
    emberVisit(&t, CLINKER_CHEST);
    assert(!(t.p.ember & CLINKER_HOARD) && t.p.gold == gold);
    puts("PASS one bit of sky a day, and a full bag keeps its place");
}
static void workings(void) {
    Save p = smith;
    p.ember = ENTERED_EMBER | READ_WORKINGS | ENTERED_WORKINGS;
    p.area = OLD_WORKINGS;
    // South of the gold line nothing arrives and nothing leaves, in any mode.
    for (int mode = 0; mode < 3; mode++) {
        p.z = WORK_LINE - 1.2f;
        stand(p);
        t.opt.mode = mode;
        for (int i = 0; i < 1800; i++) {
            t.tick++;
            combat(&t, (Cmd){0});
            for (int n = WORK_FOES; n < WORK_END; n++)
                assert(!hostile(&t, n) || t.enemy[n].z > WORK_LINE);
        }
        assert(t.p.hp == 100);
        for (int n = WORK_FOES; n < WORK_END; n++) {
            int hp = t.enemy[n].hp;
            strike(&t, n, BOW, 60);
            assert(t.enemy[n].hp == hp);
        }
    }
    // Hot things hardly notice. Cold things crack.
    p.z = 2;
    stand(p);
    t.opt.mode = 0; // Every blow at its plain strength
    Enemy *e = t.enemy + COLOSSUS_FOE;
    int hp = e->hp;
    strike(&t, COLOSSUS_FOE, SWORD, 20);
    assert(e->hp == hp - 4);
    e->chill = 60;
    strike(&t, COLOSSUS_FOE, SWORD, 20);
    assert(e->hp == hp - 24);
    e->chill = 0;
    e->stun = 40; // No magic at all is needed. A pillar will do.
    strike(&t, COLOSSUS_FOE, SWORD, 20);
    assert(e->hp == hp - 44);
    Enemy *c = t.enemy + WORK_FOES;
    hp = c->hp;
    strike(&t, WORK_FOES, SWORD, 10);
    assert(c->hp == hp - 5);
    c->chill = 60;
    strike(&t, WORK_FOES, SWORD, 10);
    assert(c->hp == hp - 20);
    // A gust moves you, hurts once, and goes round a shield.
    for (int shield = 0; shield < 2; shield++) {
        p.z = 0;
        p.x = 0;
        stand(p);
        for (int n = WORK_FOES; n < WORK_END; n++)
            t.enemy[n].hp = n == WORK_FOES + 3 ? 48 : 0;
        Enemy *h = t.enemy + WORK_FOES + 3;
        h->x = 0;
        h->z = -3;
        h->aim = 0;
        h->drive = GUST;
        t.p.yaw = PI;
        t.shield = shield;
        t.fight.parry = t.invul = 0;
        while (h->drive)
            huff(&t, WORK_FOES + 3);
        assert(shield ? t.p.z < .01f && t.p.hp > 95 : t.p.z > 1.2f && t.p.hp < 100 && t.p.hp > 85);
        assert(!solid(OLD_WORKINGS, t.p.x, t.p.z, .31f));
    }
    // At half health it drops two more, once.
    stand(p);
    e->hp = encounters[COLOSSUS_FOE].hp / 2;
    workTick(&t);
    assert(e->toy && hostile(&t, SPILLED_FOES) && hostile(&t, SPILLED_FOES + 1));
    t.enemy[SPILLED_FOES].hp = 0;
    workTick(&t);
    assert(!hostile(&t, SPILLED_FOES));
    // Losing costs nothing. Winning ends it for good, and quietens its helpers.
    p.gold = 77;
    stand(p);
    t.p.hp = 0;
    assert(!combat(&t, (Cmd){0}) && t.p.area == OLD_WORKINGS && t.p.z < WORK_LINE && t.p.hp == 100 && t.p.gold == 77);
    p.ember |= SAW_COLOSSUS;
    stand(p);
    e->hp = 10;
    workTick(&t);
    e->stun = 40;
    strike(&t, COLOSSUS_FOE, SWORD, 900);
    assert((t.p.ember & BEAT_COLOSSUS) && t.p.gold == 127 && valid(&t.p) && !hostile(&t, SPILLED_FOES + 1));
    Save won = t.p;
    stand(won);
    assert(!hostile(&t, COLOSSUS_FOE) && hostile(&t, WORK_FOES));
    // The stone in your pocket is slow, stops at sixty and never works in a fight.
    won.ember |= WARM_STONE;
    won.area = EMBERFALL;
    won.hp = 40;
    stand(won);
    for (int i = 0; i < 60 * WARM_TICKS; i++)
        t.tick++, workTick(&t);
    assert(t.p.hp == WARM_LIMIT);
    t.p.hp = 40;
    t.fight.conflict = 90;
    for (int i = 0; i < 10 * WARM_TICKS; i++)
        t.tick++, workTick(&t);
    assert(t.p.hp == 40);
    // Emberfall and the mine are never dangerous.
    for (int area = EMBERFALL; area <= LISTENING_MINE; area++) {
        won.area = area;
        won.z = -10;
        stand(won);
        assert(!inDanger(&t.p) && !signedDanger(area));
        for (int n = 0; n < ENCOUNTERS; n++)
            assert(encounters[n].area != area);
    }
    puts("PASS a gold line, a cold answer to a hot stone, a free second try and a slow warm pocket");
}
static void ledgers(void) {
    // An attack remembers who it has met by a number under 64. No room may share one.
    for (int i = 0; i < ENCOUNTERS; i++)
        for (int j = i + 1; j < ENCOUNTERS; j++)
            assert(foe(i) != foe(j) || encounters[i].area != encounters[j].area);
    // The new slips come up at the bell, only once somebody down there knows you.
    int seen = 0;
    Save p = smith;
    p.area = FIELD;
    for (p.sunrises = 0; p.sunrises < 12; p.sunrises++)
        for (int slot = 0; slot < JOB_SLOTS; slot++)
            assert(!emberJob(offeredJob(&p, slot)));
    p.ember = ENTERED_EMBER | MET_ONDRA | LIT_FORGE | ENTERED_MINE | SET_CARTS | MET_SHALE;
    for (p.sunrises = 0; p.sunrises < 12; p.sunrises++)
        for (int slot = 0; slot < JOB_SLOTS; slot++)
            if (emberJob(offeredJob(&p, slot)))
                seen |= 1 << (offeredJob(&p, slot) - TWO_LENSES);
    assert(seen == 7);
    for (int id = TWO_LENSES; id < JOB_END; id++) {
        const Job *j = jobAt(id);
        for (int i = 0; j->kind != GATHER && i < j->count; i++)
            assert(!solid(j->where[i], j->stop[i].x, j->stop[i].z, .35f));
    }
    puts("PASS seventy-two names in a sixty-four hole rack, and three slips from under the hill");
}
void emberChecks(void) {
    puzzles();
    breaths();
    records();
    guidance();
    seam();
    workings();
    ledgers();
}
