#include "pilot.h"
#include <string.h>

// Snaffle Gully, twice. Once with a sword, a wet sheet and three things that
// get stuck, and once with a hot trout and nothing else at all.
static void hears(int site, const char *word, const char *frame) {
    travelTo(site);
    signSays(site, word, frame);
    resumeTrip();
}
static void upTheMountain(void) {
    travelTo(bellSite(MAP_SPINE));
    trailTo(-1.7f, -9);
    use(YARA);
    assert(g.p.snow & MET_YARA);
    resumeTrip();
    assert(sideOpen(&g.p, SIDE_GULLY) && farState(&g.p, MAP_GULLY) == PLACE_NEW && sideSite(&g.p, SIDE_GULLY) < 0);
    // The needle, off the notice board
    Game scout = g;
    followArea(&scout, sideArea(&g.p, SIDE_GULLY));
    assert(goal(&scout)->site == GULLY_GATE);
    travelTo(GULLY_GATE);
    look(sites[GULLY_GATE].x, sites[GULLY_GATE].z + 2, .1f);
    signSays(GULLY_GATE, "never need to go in", "gullySign");
    resumeTrip();
    assert(g.p.area == SPINE && g.p.gully == READ_GULLY);
    use(GULLY_GATE);
    assert(g.p.area == GULLY && (g.p.gully & ENTERED_GULLY) && valid(&g.p));
    int health = g.p.hp;
    for (int i = 0; i < 300; i++) { // Nobody comes over the line
        cmd((Cmd){0});
        assert(g.p.hp >= health);
    }
    trailTo(0, -15);
    look(0, 0, .06f);
    mark("goldLineSnow");
}
static void everythingHome(void) {
    static const char *const word[BORROWED] = {"rolling pin", "blue cup", "left glove", "tea cozy", "odd sock"};
    assert(gullySettled(&g.p) && sideSite(&g.p, SIDE_GULLY) == HEAP);
    hears(MA_STAND, "belongs to somebody", "maAtTheTub");
    travelTo(HEAP);
    look(sites[HEAP].x, sites[HEAP].z + 2, .12f);
    mark("theHeap");
    for (int i = 0; i < BORROWED; i++) {
        int gold = g.p.gold;
        assert(!gullyDone(&g.p));
        signSays(HEAP, word[i], NULL);
        assert(g.p.gold == gold + 12 && gaveBack(&g.p) == i + 1);
        resumeTrip();
    }
    assert(gullyDone(&g.p) && sideDone(&g.p, SIDE_GULLY) && !sideOpen(&g.p, SIDE_GULLY));
    signSays(HEAP, "SORRY", "heapGone");
    resumeTrip();
    travelTo(MA_STAND);
    use(MA_STAND);
    resumeTrip();
    hears(POCKET, "backwards", "backwardLookout");
}
void supperWalk(void) {
    init(&g);
    press(A);
    press(A);
    go(4, -18);
    use(HERB1);
    go(0, -8);
    go(0, 19);
    go(-2, 19);
    use(SHEPHERD);
    go(-6, 22.9f);
    landFish();
    go(0, 20);
    go(0, -8);
    go(3.7f, -8);
    use(TRADER);
    press(LEFT);
    press(DOWN);
    press(DOWN);
    press(A);
    press(B);
    assert(g.p.fish == 1 && g.p.honey == 1 && !g.p.supper && !g.p.weapon);
    go(0, -5);
    go(-6, -3);
    go(-11, 0);
    use(DOOR);
    go(0, 1.6f);
    use(HEARTH);
    for (int i = 0; i < 8 && !g.p.supper; i++) {
        press(A);
        if (!g.p.supper)
            press(DOWN);
    }
    assert(g.p.supper == 1 && !g.p.fish && !g.p.honey);
    press(B);
    travelTo(RETURN);
    use(RETURN);
    upTheMountain();
    hears(POCKET, "comes to supper", "lookout");
    int gold = g.p.gold;
    signSays(POCKET, "WIPE YOUR FEET", NULL);
    resumeTrip();
    assert((g.p.gully & HAD_SUPPER) && !(g.p.gully & BEAT_MA) && !g.p.supper && g.p.gold == gold + 60 && !g.p.weapon);
    pauseSteps(STILL_TICKS + 4);
    for (int n = GULLY_FOES; n < GULLY_END; n++)
        assert(hostile(&g, n) == (encounters[n].kind == GRUMBLE));
    trailTo(0, -6);
    trailTo(0, 9);
    look(4, 21, .06f);
    mark("comeIn");
    everythingHome();
    assert(g.p.hp == 100 && !g.p.weapon && research(&g.p, LEAF_SNAFFLER) == FIELD_NOTE && research(&g.p, LEAF_SLINGER) == FIELD_NOTE &&
           research(&g.p, LEAF_MA) == FIELD_NOTE);
    travelTo(GULLY_OUT);
    use(GULLY_OUT);
    assert(g.p.area == SPINE && valid(&g.p));
    puts("PASS one trout, no sword, and everybody's things sent home");
}
void snafflesWalk(void) {
    ringFor(MAP_VALE);
    visitReader(SMITH, NULL);
    use(SMITH);
    if (g.page != PLAY)
        press(B);
    assert(g.p.weapon == SWORD);
    upTheMountain();
    hears(POCKET, "comes to supper", NULL);
    if (!g.p.supper)
        hears(POCKET, "No supper", NULL);
    trailTo(0, -10);
    winAgainst(GULLY_FOES, "snafflerSwing", "snafflerGone");
    winAgainst(GULLY_FOES + 1, NULL, NULL);
    trailTo(0, -5.6f);
    winAgainst(GULLY_FOES + 4, "slingerWhirl", NULL);
    winAgainst(GULLY_FOES + 7, "grumbleRush", "grumbleAsleep");
    hears(GULLY_LAMP, "nailed down", NULL);
    trailTo(0, -10);
    for (int n = GULLY_FOES; n < MA_FOE; n++)
        if (g.enemy[n].hp > 0)
            winAgainst(n, NULL, NULL);
    int gold = g.p.gold;
    hears(GULLY_CHEST, "HOLIDAY MONEY", "sockBox");
    assert(g.p.gold == gold + 45);
    hears(GULLY_LAMP, "nailed down", NULL);
    // Stand by the middle line until she's under it.
    travelTo(PEG + 2);
    assert(hostile(&g, MA_FOE));
    int waited = 0;
    while (dist(g.enemy[MA_FOE].x - washLines[2].x, g.enemy[MA_FOE].z - washLines[2].z) > SHEET_REACH - .3f && waited++ < 1200)
        cmd((Cmd){.held = L});
    assert(nearest(&g) == PEG + 2);
    press(A);
    assert(g.enemy[MA_FOE].stun > 100 && g.sheets[2]);
    pauseSteps(10);
    look(g.enemy[MA_FOE].x, g.enemy[MA_FOE].z, .08f);
    mark("wetSheet");
    winAgainst(MA_FOE, NULL, "maSaysSorry");
    assert((g.p.gully & BEAT_MA) && !(g.p.gully & HAD_SUPPER) && valid(&g.p));
    for (int k = LEAF_SNAFFLER; k <= LEAF_MA; k++)
        assert(research(&g.p, k) == FIELD_NOTE);
    everythingHome();
    travelTo(GULLY_OUT);
    use(GULLY_OUT);
    assert(g.p.area == SPINE && valid(&g.p));
    puts("PASS a gang, three boulders, one wet sheet and an apology");
}

static Game t;
static const Save visitor = {.hp = 100, .area = GULLY, .z = -16, .gold = 60, .flags = ARMED, .weapon = SWORD, .snow = MET_YARA, .gully = READ_GULLY | ENTERED_GULLY};
static void stand(Save p) {
    resume(&t, p);
    t.page = PLAY;
}
static bool may(unsigned gully) {
    Save p = visitor;
    p.gully = gully;
    if (!(gully & ENTERED_GULLY))
        p.area = SPINE, p.z = -20;
    assert(validGully(&p) == !!valid(&p));
    return valid(&p);
}
static void bellFromTheGully(void) {
    // A personal marker from a sign can survive an excursion or a reload.
    // The lookout is interesting, but isn't the way to Brindlewick.
    Save p = visitor;
    p.followFlag = HOME_BELL + 1;
    assert(valid(&p));
    for (int style = 0; style < GUIDE_CHOICES; ++style) {
        p.guideChoice = style;
        stand(p);
        assert(flagIndex(&t) == HOME_BELL && showNeedle(&t));
        TripNote n;
        tripNote(&t, false, &n);
        if (goal(&t)->site != GULLY_OUT)
            fprintf(stderr, "In the gully, following %s but sent to %s\n", n.title, n.step);
        assert(goal(&t)->site == GULLY_OUT && !strcmp(n.title, flagName(HOME_BELL)));
        assert(safeProfile(&t).followFlag == HOME_BELL + 1);
        t.page = MAP;
        t.row = 0;
        journalInput(&t, (Cmd){.hit = A});
        assert(t.page == PLAY && !t.pin && !safeProfile(&t).followFlag && goal(&t)->site == POCKET);
    }
}
void gullyChecks(void) {
    bellFromTheGully();
    enum { IN = READ_GULLY | ENTERED_GULLY };
    assert(may(0) && may(READ_GULLY) && may(IN) && may(IN | MET_POCKET | HAD_SUPPER) && may(IN | SAW_MA | BEAT_MA | 5 * GAVE_BACK));
    assert(!may(ENTERED_GULLY) && !may(READ_GULLY | MET_POCKET) && !may(IN | BEAT_MA) && !may(IN | HAD_SUPPER) && !may(IN | GAVE_BACK) &&
           !may(IN | SAW_MA | BEAT_MA | MET_POCKET | HAD_SUPPER) && !may(IN | SAW_MA | BEAT_MA | 6 * GAVE_BACK) && !may(1 << 16));
    // It's a long way from a road, and from anybody's door.
    const Site *gate = sites + GULLY_GATE;
    for (int a = -8; a <= 8; a++)
        assert(!onTrail(SPINE, gate->x + a, gate->z, .5f));
    Point inside[] = {{0, -21.6f + 3.13f}, {gate->x, gate->z - 3.13f}};
    assert(!solid(GULLY, inside[0].x, inside[0].z, .4f) && !solid(SPINE, inside[1].x, inside[1].z, .4f));
    // The same gold line as everywhere else, in all three modes.
    for (int mode = 0; mode < 3; mode++)
        for (int at = -1; at <= 1; at++) {
            Save p = visitor;
            p.x = 4 * at, p.z = GULLY_LINE - 1.2f;
            stand(p);
            t.opt.mode = mode;
            for (int i = 0; i < 1800; i++) {
                t.tick++;
                combat(&t, (Cmd){0});
                gullyTick(&t);
                for (int n = GULLY_FOES; n < GULLY_END; n++)
                    assert(!hostile(&t, n) || t.enemy[n].z > GULLY_LINE);
            }
            assert(t.p.hp == 100);
            for (int n = GULLY_FOES; n < GULLY_END; n++) {
                int hp = t.enemy[n].hp;
                strike(&t, n, BOW, 60);
                assert(t.enemy[n].hp == hp);
            }
        }
    // Showing off costs them. A sheet catches whoever is under it, and nobody else.
    Save p = visitor;
    p.z = -6;
    stand(p);
    t.opt.mode = 0;
    Enemy *e = t.enemy + GULLY_FOES;
    int hp = e->hp;
    strike(&t, GULLY_FOES, SWORD, 10);
    assert(e->hp == hp - 10);
    e->state = RECOVER, e->wait = 30;
    assert(showingOff(&t, GULLY_FOES));
    strike(&t, GULLY_FOES, SWORD, 10);
    assert(e->hp == hp - 25);
    for (int i = 0; i < PEGS; i++) {
        stand(p);
        Enemy *ma = t.enemy + MA_FOE;
        gullyVisit(&t, PEG + i);
        assert(!ma->stun && t.sheets[i] == SHEET_DOWN);
        ma->x = washLines[i].x, ma->z = washLines[i].z;
        gullyVisit(&t, PEG + i); // It has to be hung up again first.
        assert(!ma->stun);
        for (int k = 0; k < SHEET_DOWN; k++)
            gullyTick(&t);
        assert(!t.sheets[i]);
        gullyVisit(&t, PEG + i);
        assert(ma->stun == TUCKED_UP && !t.enemy[GULLY_FOES].stun);
    }
    // The twins only come once, and everybody stops when she does.
    stand(p);
    assert(!hostile(&t, MA_GANG) && !hostile(&t, MA_GANG + 1));
    t.enemy[MA_FOE].hp = encounters[MA_FOE].hp / 2;
    gullyTick(&t);
    assert(hostile(&t, MA_GANG) && hostile(&t, MA_GANG + 1));
    t.enemy[MA_GANG].hp = t.enemy[MA_GANG + 1].hp = 0;
    gullyTick(&t);
    assert(!hostile(&t, MA_GANG));
    strike(&t, MA_FOE, SWORD, 900);
    assert((t.p.gully & BEAT_MA) && t.p.gold == 120 && valid(&t.p));
    for (int n = GULLY_FOES; n < GULLY_END; n++)
        assert(hostile(&t, n) == (encounters[n].kind == GRUMBLE));
    // Falling down costs nothing.
    stand(p);
    t.p.hp = 0;
    assert(!combat(&t, (Cmd){0}) && t.p.area == GULLY && t.p.z < GULLY_LINE && t.p.hp == 100 && t.p.gold == 60);
    // A full bag loses nothing, and nothing pays twice.
    while (changeStock(&t.p, SKY_GLASS, 1))
        ;
    gullyVisit(&t, GULLY_CHEST);
    assert(!(t.p.gully & GULLY_HOARD) && t.p.gold == 60);
    changeStock(&t.p, SKY_GLASS, -4);
    gullyVisit(&t, GULLY_CHEST);
    gullyVisit(&t, GULLY_CHEST);
    assert((t.p.gully & GULLY_HOARD) && t.p.gold == 105 && valid(&t.p));
    // Supper works on the second hello, once, and only takes one.
    p = visitor;
    p.supper = 2;
    stand(p);
    followSide(&t, SIDE_GULLY, false);
    assert(goal(&t)->site == POCKET);
    gullyVisit(&t, POCKET);
    assert(t.p.supper == 2 && !gullySettled(&t.p));
    assert(goal(&t)->site == POCKET && strstr(goal(&t)->goal, "supper"));
    gullyVisit(&t, POCKET);
    gullyVisit(&t, POCKET);
    assert(t.p.supper == 1 && (t.p.gully & HAD_SUPPER) && t.p.gold == 120 && valid(&t.p) && gullyOpen(&t.p, HEAP) && !gullyOpen(&t.p, PEG));
    reachArea(&t);
    assert(spotPin(&t) == HEAP && goal(&t)->site == HEAP);
    Save supper = safeProfile(&t), disk;
    assert(supper.followNotice == SIDE_GULLY + 1 && valid(&supper));
    assert(writeSave(0, &supper) && load(0, &disk) == SLOT_READY);
    resume(&t, disk);
    for (int i = 0; i < 9; i++) {
        if (!gullyDone(&t.p)) {
            t.target = HEAP;
            reachSpot(&t);
            assert(spotPin(&t) == HEAP && goal(&t)->site == HEAP);
        }
        gullyVisit(&t, HEAP);
    }
    assert(!safeProfile(&t).followNotice);
    assert(gullyDone(&t.p) && t.p.gold == 180 && valid(&t.p));
    Save back, kept = t.p;
    assert(writeSave(g.slot, &kept) && load(g.slot, &back) == SLOT_READY && back.gully == kept.gully && back.area == GULLY);
    // Starch. The same knock, before and after. Both travelers start
    // behind the gold line. Set both beside the same awake Grumblestone.
    int loss[2], stone = GULLY_FOES + 6;
    for (int k = 0; k < 2; k++) {
        stand(k ? kept : p);
        t.opt.mode = 1;
        t.invul = 0;
        assert(t.p.hp == 100 && !inDanger(&t.p) && hostile(&t, stone));
        hurt(&t, stone, false);
        assert(t.p.hp == 100 && !t.invul);
        t.p.x = t.enemy[stone].x;
        t.p.z = t.enemy[stone].z - 1.2f;
        assert(inDanger(&t.p) && !solid(GULLY, t.p.x, t.p.z, .3f));
        hurt(&t, stone, false);
        loss[k] = 100 - t.p.hp;
    }
    assert(loss[0] == 13 && loss[1] == 12);
    puts("PASS the refuge stops both knocks, Starch takes one off thirteen in the gully");
    puts("PASS a gold line, three wet sheets, a paid-up sock box and both ways to say sorry");
}
