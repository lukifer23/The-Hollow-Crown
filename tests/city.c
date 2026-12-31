#include "conversations.h"
#include "pilot.h"
#include <stdlib.h>
#include <string.h>

// One letter into one hand, one voice twice, three rings, and a chair with
// nobody in it. Walked with buttons, then counted.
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
static void through(int site, int area) {
    travelTo(site);
    use(site);
    assert(g.p.area == area && valid(&g.p) && !solid(area, g.p.x, g.p.z, .31f));
    pauseSteps(20);
}
static void takeLead(void) {
    press(SELECT);
    if (g.page != BOOK)
        press(SELECT);
    press(SPRINT);
    assert(g.page == CONTENTS && g.index.leads);
    for (int i = 0; i < g.index.count && g.index.ids[g.index.cursor] != Q_CITY; i++)
        press(DOWN);
    assert(g.index.ids[g.index.cursor] == Q_CITY);
    press(X);
    if (g.page == BOOK)
        press(B);
    assert(g.page == PLAY && g.p.tracked == Q_CITY && !g.p.city);
}
static void crossOver(void) {
    // From wherever you left it, the sea has to be in.
    if (g.p.coast & SEA_OUT) {
        assert(goal(&g)->site == BEACH_SHELL);
        travelTo(CITY_RAFT);
        signSays(CITY_RAFT, "wants the tide in", NULL);
        assert(g.p.area == GLASS_COAST);
        resumeTrip();
        travelTo(BEACH_SHELL);
        use(BEACH_SHELL);
        pauseSteps(TIDE_TURN + 10);
    }
    travelTo(CITY_RAFT);
    assert(goal(&g)->site == CITY_RAFT);
    look(6.2f, 4, .05f);
    pauseSteps(20);
    mark("bigRaft");
    use(CITY_RAFT);
    assert(g.p.area == KINGS_REST && g.p.city == ENTERED_CITY && g.p.tracked == Q_CITY && valid(&g.p));
    pauseSteps(20);
}
void cityWalk(void) {
    int xp = g.p.xp;
    takeLead();
    crossOver();
    lookAt(-1, 4, "kingsRestQuay");
    // Read what you like first. The palace would rather you met people.
    hears(WARM_PIPE, "waving at you", NULL);
    hears(PALACE_DOOR, "who lives here", NULL);
    hears(QUAY_CAT, "chin done", "quayCat");
    assert(!(g.p.city & ~(unsigned)(ENTERED_CITY | MET_CAT)) && goal(&g)->site == POSY);
    hears(POSY, "Somebody came", "posy");
    hears(BETTANY, "lean on the pipe", NULL);
    travelTo(WARM_PIPE);
    look(-12, -5.4f, .1f);
    signSays(WARM_PIPE, "a hammer", "warmPipe");
    resumeTrip();
    hears(BETTANY, "freeze in the oven", "bettany");
    hears(CITY_CLOCK, "five to midnight", "cityClock");
    hears(YEAR_NOTICE, "very large balloon", NULL);
    travelTo(PALACE_DOOR);
    trailTo(0, 14);
    lookAt(0, 24, "palaceDoor");
    through(PALACE_DOOR, LONG_HALL);
    trailTo(0, -14);
    lookAt(0, 6, "palaceHall");
    hears(TAKE_NUMBER, "NOW SERVING 4", NULL);
    hears(VOICE_HORN, "polite", NULL);
    hears(LOFT_STAIRS, "STAFF ONLY", NULL);
    travelTo(QUILL);
    signSays(QUILL, "HE WILL SEND WORD", "palaceClerk");
    resumeTrip();
    assert(goal(&g)->site == QUILL);
    travelTo(QUILL);
    signSays(QUILL, "giving it to me", "readForty");
    resumeTrip();
    hears(LETTER_HOLES, "none of them opened", NULL);
    // The same words, and the same cough.
    travelTo(VOICE_HORN);
    look(-4, 12, .05f);
    signSays(VOICE_HORN, "send word", "theVoice");
    resumeTrip();
    assert(!(g.p.city & SAME_COUGH) && goal(&g)->site == VOICE_HORN);
    hears(VOICE_HORN, "The SAME cough", NULL);
    assert(goal(&g)->site == LOFT_STAIRS);
    through(LOFT_STAIRS, SUN_LOFT);
    trailTo(0, -7);
    lookAt(0, 2, "sunLoft");
    hears(LOFT_WINDOW, "five colors", NULL);
    static const int clicks[LID_RINGS] = {2, 3, 1};
    for (int i = 0; i < LID_RINGS; i++) {
        travelTo(RING_HANDLE + i);
        look(0, 1, .3f);
        for (int n = 0; n < clicks[i]; n++) {
            assert(!(g.p.city & LID_OPEN));
            use(RING_HANDLE + i);
            pauseSteps(RING_TICKS + 4);
        }
        if (i == 0)
            mark("bigRing");
    }
    assert(g.p.city & LID_OPEN);
    travelTo(LOFT_DOWN);
    lookAt(0, 3, "sunComesIn");
    through(LOFT_DOWN, LONG_HALL);
    assert(goal(&g)->site == GOLD_CHAIR);
    trailTo(0, 8);
    lookAt(0, 15, "curtainDown");
    travelTo(GOLD_CHAIR);
    signSays(GOLD_CHAIR, "He never did", "emptyThrone");
    resumeTrip();
    travelTo(QUILL);
    signSays(QUILL, "goes in the drawer", "stampDown");
    wearReward(LAMP_CAPE, "lampCapeFront", "lampCapeBack");
    resumeTrip();
    assert(completed(&g.p, Q_CITY) && g.p.xp == xp + 100 && canWear(&g.p, LAMP_CAPE) && valid(&g.p));
    through(PALACE_OUT, KINGS_REST);
    trailTo(-3, 10);
    trailTo(-3, -17);
    lookAt(0, 0, "stripeOfSun");
}
void armoryWalk(void) {
    travelTo(ARMORY_GATE);
    look(19.2f, 16.4f, .1f);
    signSays(ARMORY_GATE, "never need to go in", "armorySign");
    assert(g.p.area == KINGS_REST && !(g.p.city & ENTERED_ARMORY));
    press(A);
    assert(g.p.area == ARMORY && (g.p.city & ENTERED_ARMORY));
    int health = g.p.hp;
    for (int i = 0; i < 300; i++) {
        cmd((Cmd){0});
        assert(g.p.hp >= health);
    }
    trailTo(0, -14);
    lookAt(0, 0, "armoryLine");
    trailTo(0, -10);
    winAgainst(ARMOR_FOES, "tinGuard", NULL);
    winAgainst(ARMOR_FOES + 4, "mothlight", NULL);
    for (int n = ARMOR_FOES; n < EMPTY_FOE; n++)
        if (g.enemy[n].hp > 0)
            winAgainst(n, NULL, NULL);
    hears(POLISH_CHEST, "dusters", NULL);
    hears(HELMET_CHEST, "biscuit", NULL);
    hears(ARMORY_LAMP, "tin of polish", NULL);
    trailTo(0, -10);
    for (int n = ARMOR_FOES; n < EMPTY_FOE; n++)
        if (g.enemy[n].hp > 0)
            winAgainst(n, NULL, NULL);
    int gold = g.p.gold;
    trailTo(0, 5);
    // No blows at all. Shield up, and stand still until it sees the point.
    for (int i = 0; i < 4000 && !(g.p.city & BEAT_ARMOR); i++) {
        const Enemy *e = g.enemy + EMPTY_FOE;
        if (i == 60)
            mark("emptyArmor");
        if (g.manners == 1 && e->stun == STATUE_TICKS / 2)
            mark("standingStill");
        cmd((Cmd){.held = L});
    }
    assert((g.p.city & BEAT_ARMOR) && g.p.gold == gold + 70 && g.p.hp > 0);
    pauseSteps(60);
    trailTo(-1.4f, 12);
    lookAt(0, 16.6f, "offDuty");
    hears(LAST_ARMOR, "unbuckles", NULL);
    assert(g.p.city & SPARE_STRAP);
    trailTo(0, 5);
    trailTo(0, -10);
    through(ARMORY_OUT, KINGS_REST);
    resumeTrip();
    assert(g.p.city == CITY_BITS);
    puts("PASS a red sign, seven on duty and one who only wanted to be told");
}
void cityOpens(void) {
    init(&g);
    assert(g.slotState[0] == SLOT_READY); // Asleep on the beach, next to a raft with one bathtub.
    press(A);
    Save old = g.p;
    assert(g.page == PLAY && g.p.area == GLASS_COAST && !solid(GLASS_COAST, g.p.x, g.p.z, .31f) && !old.city && (old.coast & TOLD_MARRAM));
    assert(hasPage(availableLeads(&old), Q_CITY) && journalRow(&old, Q_CITY) < 0);
    takeLead();
    crossOver();
    through(QUAY_RAFT, GLASS_COAST);
    resumeTrip();
    resumeTrip();
    assert(g.p.city == ENTERED_CITY && (g.p.coast | SEA_OUT) == (old.coast | SEA_OUT) && g.p.deep == old.deep && g.p.ember == old.ember &&
           g.p.gold == old.gold && g.p.xp == old.xp && g.p.inn == old.inn && g.p.court == old.court && g.p.choir == old.choir &&
           g.p.outfit == old.outfit && samePages(finishedStories(&g.p), finishedStories(&old)) && !memcmp(g.p.jobs, old.jobs, sizeof old.jobs));
    puts("PASS a finished 0.84 traveler goes to sea in a second bathtub and keeps every earlier record");
}

static Game t;
static const Save caller = {.hp = 100, .area = KINGS_REST, .z = -20, .gold = 60, .flags = ARMED, .weapon = SWORD,
                            .ember = EMBER_BITS & ~SEAM_TODAY, .deep = DEEP_BITS, .coast = COAST_BITS, .city = ENTERED_CITY};
static void stand(Save p) {
    resume(&t, p);
    t.page = PLAY;
}
static void rings(void) {
    // From every way the lid can be, each handle in order brings it home without ever going back to an earlier one.
    int homes = 0, most = 0;
    for (int s = 0; s < RING_STEPS * RING_STEPS * RING_STEPS; s++) {
        LidPanel lid = {{s % RING_STEPS, s / RING_STEPS % RING_STEPS, s / (RING_STEPS * RING_STEPS)}};
        homes += lidClear(&lid);
        int turns = 0;
        for (int i = 0; i < LID_RINGS; i++)
            while (lidStep(&lid, i)) {
                turnRing(&lid, i);
                turns++;
                assert(turns <= 21);
            }
        assert(lidClear(&lid));
        most = turns > most ? turns : most;
    }
    assert(homes == 1 && most == 21);
    // Nobody has touched it for three hundred years. Six turns, and any order will do.
    static const int clicks[LID_RINGS] = {2, 3, 1};
    Save p = caller;
    p.area = SUN_LOFT;
    p.z = -6;
    p.city = 1023;
    assert(valid(&p));
    for (int first = 0; first < LID_RINGS; first++) {
        stand(p);
        assert(!lidClear(&t.lid));
        for (int k = 0; k < LID_RINGS; k++)
            for (int n = 0; n < clicks[(first + k) % LID_RINGS]; n++) {
                assert(!(t.p.city & LID_OPEN));
                cityVisit(&t, RING_HANDLE + (first + k) % LID_RINGS);
            }
        assert((t.p.city & LID_OPEN) && valid(&t.p) && cityVisit(&t, RING_HANDLE));
    }
    puts("PASS three rings, every way they can sit, and one stripe of sun");
}
static bool fair(unsigned k) {
    bool ok = !k || (k & ENTERED_CITY);
    ok &= !(k & (FELT_PIPE | MET_BETTANY)) || (k & MET_POSY);
    ok &= !(k & ENTERED_HALL) || ((k & FELT_PIPE) && (k & MET_BETTANY));
    ok &= !(k & (MET_QUILL | READ_HOLES)) || (k & ENTERED_HALL);
    static const unsigned chain[] = {MET_QUILL, GAVE_LETTER, HEARD_VOICE, SAME_COUGH, ENTERED_LOFT, LID_OPEN, SAW_THRONE, TOLD_QUILL};
    for (int i = 1; i < COUNT(chain); i++)
        ok &= !(k & chain[i]) || (k & chain[i - 1]);
    ok &= !(k & SAW_HOMEWARD) || (k & ENTERED_LOFT);
    ok &= !(k & ENTERED_ARMORY) || (k & READ_ARMORY);
    ok &= !(k & (SAW_GUARD | SAW_MOTHLIGHT | SAW_EMPTY | POLISH_HOARD | HELMET_HOARD)) || (k & ENTERED_ARMORY);
    for (int i = 0; i < 3; i++)
        ok &= !(k & (unsigned)BEAT_GUARD << i) || (k & (unsigned)SAW_GUARD << i);
    ok &= !(k & SPARE_STRAP) || (k & BEAT_ARMOR);
    return ok;
}
static void records(void) {
    Save p = caller, disk;
    p.area = FIELD;
    p.z = 20;
    int good = 0;
    for (unsigned story = 0; story < 1u << 16; story++) {
        p.city = story;
        assert(validCity(&p) == fair(story));
        good += fair(story);
    }
    for (unsigned den = 0; den < 1u << 12; den++) {
        p.city = ENTERED_CITY | den << 16;
        assert(validCity(&p) == fair(p.city));
        good += fair(p.city);
    }
    assert(good > 100);
    p.city = CITY_BITS + 1u;
    assert(!valid(&p));
    for (int area = KINGS_REST; area <= ARMORY; area++) {
        p = caller;
        p.area = area;
        p.z = area == SUN_LOFT ? -7 : area == KINGS_REST ? -20 : -15;
        p.city = CITY_BITS;
        assert(valid(&p) && writeSave(0, &p) && load(0, &disk) == 1 && disk.city == CITY_BITS && disk.area == area);
        p.coast &= ~(unsigned)TOLD_MARRAM;
        assert(!valid(&p));
        p.coast = COAST_BITS;
        p.city = 0;
        assert(!valid(&p));
        p.city = ENTERED_CITY;
        assert(valid(&p) == (area == KINGS_REST));
    }
    printf("PASS %d fair records of one city, and none of the others\n", good);
}
static void guidance(void) {
    static const unsigned order[] = {ENTERED_CITY, MET_POSY, FELT_PIPE, MET_BETTANY, ENTERED_HALL, MET_QUILL, GAVE_LETTER, HEARD_VOICE, SAME_COUGH,
                                     ENTERED_LOFT, LID_OPEN, SAW_THRONE, TOLD_QUILL};
    unsigned k = 0;
    int asked = 0;
    for (int i = 0; i <= COUNT(order); i++) {
        for (int out = 0; k && out < 2; out++)
            for (int area = 0; area < AREAS; area++) {
                Save p = caller;
                p.city = k | READ_ARMORY | ENTERED_ARMORY;
                p.coast = COAST_BITS & ~(out ? 0u : (unsigned)SEA_OUT);
                p.area = area;
                p.tracked = Q_CITY;
                p.z = area == GLASS_COAST ? -18 : area == FIELD ? 20 : -6;
                if ((area < EMBERFALL && !outside(area)) || !valid(&p))
                    continue;
                stand(p);
                const Task *way = goal(&t);
                assert(way && *hintFor(&t, Q_CITY));
                if (area >= UNDERDEEP && way->site >= 0) {
                    assert(sites[way->site].area == area && cityOpen(&t.p, way->site));
                    if (area == GLASS_COAST) // The needle asks for the tide first, if it's out.
                        assert(way->site == (completed(&p, Q_CITY) ? COAST_OUT : out ? BEACH_SHELL : CITY_RAFT));
                }
                asked++;
            }
        if (i < COUNT(order))
            k |= order[i];
    }
    assert(asked > 150);
    Save p = caller;
    p.city = k;
    assert(validCity(&p) && completed(&p, Q_CITY) && cityChapter(&p)->task.site < 0);
    // The notice waits until there's a second bathtub.
    p = caller;
    p.area = FIELD;
    p.z = 20;
    p.city = 0;
    assert(valid(&p) && hasPage(availableLeads(&p), Q_CITY));
    p.coast &= ~(unsigned)TOLD_MARRAM;
    assert(valid(&p) && !hasPage(availableLeads(&p), Q_CITY));
    // Every door from every room, all the way back to the Pillow.
    for (int from = PILLOW; from <= ARMORY; from++)
        for (int to = PILLOW; to <= ARMORY; to++) {
            if (from == UNLIT_ROOMS || to == UNLIT_ROOMS)
                continue;
            p = caller;
            p.city = CITY_BITS;
            p.area = from;
            p.z = from == GLASS_COAST ? -18 : -9;
            stand(p);
            int hops = 0;
            while (t.p.area != to && hops++ < 12) {
                const Task *way = overWater(&t.p, roadTo(t.p.area, to));
                assert(way && sites[way->site].area == t.p.area);
                t.p.x = sites[way->site].x; // Walked there
                t.p.z = sites[way->site].z;
                way->site < COAST_OUT ? deepVisit(&t, way->site) : way->site < CITY_RAFT ? coastVisit(&t, way->site) : cityVisit(&t, way->site);
                assert(t.page == PLAY && valid(&t.p) && !solid(t.p.area, t.p.x, t.p.z, .31f) && !seaStops(&t.p, t.p.x, t.p.z, .3f));
            }
            assert(t.p.area == to);
        }
    printf("PASS thirteen steps asked %d ways, and a raft that waits for the tide\n", asked);
}
static void tinManners(void) {
    const unsigned inside = ENTERED_CITY | READ_ARMORY | ENTERED_ARMORY;
    Save p = caller;
    p.city = inside;
    p.area = ARMORY;
    for (int mode = 0; mode < 3; mode++) {
        p.z = ARMORY_LINE - 1.2f;
        assert(valid(&p));
        stand(p);
        t.opt.mode = mode;
        for (int i = 0; i < 1800; i++) {
            t.tick++;
            combat(&t, (Cmd){0});
            for (int n = ARMOR_FOES; n < ARMOR_END; n++)
                assert(!hostile(&t, n) || t.enemy[n].z > ARMORY_LINE);
        }
        assert(t.p.hp == 100);
        for (int n = ARMOR_FOES; n < ARMOR_END; n++) {
            int hp = t.enemy[n].hp;
            strike(&t, n, BOW, 60);
            assert(t.enemy[n].hp == hp);
        }
    }
    // Dong. A tray in front, nothing behind, and nothing at all just after a swing.
    p.z = -8;
    stand(p);
    Enemy *tin = t.enemy + ARMOR_FOES, *big = t.enemy + EMPTY_FOE;
    t.p.x = tin->x;
    t.p.z = tin->z - 1.5f;
    tin->yaw = PI;
    strike(&t, ARMOR_FOES, SWORD, 20);
    assert(tin->hp == 54 - 5);
    tin->stagger = tin->stun = 0;
    tin->yaw = 0;
    strike(&t, ARMOR_FOES, SWORD, 20);
    assert(tin->hp == 54 - 25);
    tin->stagger = tin->stun = 0;
    tin->yaw = PI;
    tin->state = RECOVER;
    strike(&t, ARMOR_FOES, SWORD, 20);
    assert(tin->hp == 54 - 45);
    // It does whatever you did last.
    t.opt.mode = 0; // Every blow at its plain strength
    static const int with[] = {SWORD, BOW, STAFF, BOW, SWORD};
    for (int i = 0; i < COUNT(with); i++) {
        big->hp = 200;
        strike(&t, EMPTY_FOE, with[i], 10);
        emptyMood(&t, EMPTY_FOE, 3);
        assert(big->hp == 190 && big->pulse == (with[i] == STAFF) && big->move == (with[i] == BOW ? BLOTS : 0));
        emptyMood(&t, EMPTY_FOE, 9);
        assert(!big->pulse && big->move == (with[i] == SWORD ? 0 : BLOTS));
    }
    // Nothing, three times. A fidget starts that one again.
    p.z = 6;
    for (int mode = 0; mode < 3; mode++) {
        stand(p);
        t.opt.mode = mode;
        for (int n = ARMOR_FOES; n < EMPTY_FOE; n++)
            t.enemy[n].hp = 0;
        int i = 0;
        for (; i < 600; i++) {
            step(&t, (Cmd){.x = i % 90 < 4 ? 1 : i % 90 < 8 ? -1 : 0});
            assert(!t.manners);
        }
        for (i = 0; i < 4000 && !(t.p.city & BEAT_ARMOR); i++) {
            t.p.hp = 100;
            step(&t, (Cmd){.held = L});
        }
        assert((t.p.city & BEAT_ARMOR) && t.p.gold == 130 && valid(&t.p) && i < 1200);
    }
    // The spare strap takes two off the price of a block, and never makes one free.
    Save q = caller;
    int before = guardCost(&q);
    q.city = CITY_BITS;
    assert(guardCost(&q) == before - 2 && guardCost(&q) > 0);
    q.crypt = CRYPT_BITS;
    for (int i = 0; i < 4000; i++) { // As good at it as anybody gets
        t.p = q;
        train(&t, DEFENSE, 100);
        q = t.p;
    }
    assert(guardCost(&q) > 0);
    // Losing costs nothing. Winning ends it for good.
    p.gold = 77;
    stand(p);
    t.p.hp = 0;
    assert(!combat(&t, (Cmd){0}) && t.p.area == ARMORY && t.p.z < ARMORY_LINE && t.p.hp == 100 && t.p.gold == 77);
    stand(p);
    strike(&t, EMPTY_FOE, SWORD, 900);
    assert((t.p.city & BEAT_ARMOR) && t.p.gold == 147 && valid(&t.p));
    Save won = t.p;
    stand(won);
    assert(!hostile(&t, EMPTY_FOE) && hostile(&t, ARMOR_FOES) && cityOpen(&t.p, LAST_ARMOR));
    for (int area = KINGS_REST; area <= SUN_LOFT; area++) {
        won.area = area;
        assert(!inDanger(&won) && !signedDanger(area));
        for (int n = 0; n < ENCOUNTERS; n++)
            assert(encounters[n].area != area);
    }
    won.area = ARMORY;
    stand(won);
    while (changeStock(&t.p, SKY_GLASS, 1))
        ;
    while (changeStock(&t.p, NECTAR, 1))
        ;
    int gold = t.p.gold;
    cityVisit(&t, POLISH_CHEST);
    cityVisit(&t, HELMET_CHEST);
    assert(!(t.p.city & (POLISH_HOARD | HELMET_HOARD)) && t.p.gold == gold);
    puts("PASS a tray, a mirror made of manners, and a free second try");
}
static void ledgers(void) {
    int seen = 0;
    Save p = caller;
    p.area = FIELD;
    p.z = 20;
    for (p.sunrises = 0; p.sunrises < 16; p.sunrises++)
        for (int slot = 0; slot < JOB_SLOTS; slot++)
            assert(!cityJob(offeredJob(&p, slot)));
    p.city = CITY_BITS;
    for (p.sunrises = 0; p.sunrises < 16; p.sunrises++)
        for (int slot = 0; slot < JOB_SLOTS; slot++) {
            int id = offeredJob(&p, slot);
            if (cityJob(id))
                seen |= 1 << (id - CORNER_BUNS);
        }
    assert(seen == 7);
    for (int id = CORNER_BUNS; id < TABLE_FLOWERS; id++) {
        const Job *j = jobAt(id);
        for (int k = 0; k < j->count && j->kind != GATHER; k++)
            assert(!solid(j->where[k], j->stop[k].x, j->stop[k].z, .33f));
    }
    puts("PASS three slips with an answer in them");
}
// The street and the files are optional readings. Neither is required to
// deliver the letter. Neither can give it away before it changes hands.
static void beforeTheStamp(void) {
    for (int read = 0; read < 2; read++) {
        Save p = caller;
        p.city |= MET_POSY;
        stand(p);
        if (read)
            assert(strstr(cityVisit(&t, CITY_CLOCK), "five to midnight"));
        const char *bun = cityVisit(&t, BETTANY);
        assert(strstr(bun, "lean on the pipe") && strstr(bun, "dough") && !strstr(bun, "nearly six"));
        assert(!!strstr(bun, "midnight") == read && !(t.p.city & MET_BETTANY));
        assert(strstr(cityVisit(&t, WARM_PIPE), "a hammer"));
        assert(strstr(cityVisit(&t, BETTANY), "freeze in the oven"));
        p = t.p;
        p.area = LONG_HALL;
        p.z = -14;
        p.city |= ENTERED_HALL;
        assert(valid(&p));
        stand(p);
        if (read)
            assert(strstr(cityVisit(&t, LETTER_HOLES), "none of them opened"));
        assert(strstr(cityVisit(&t, QUILL), "HE WILL SEND WORD") && !(t.p.city & GAVE_LETTER));
        p = t.p;
        stand(p);
        const char *hand = cityVisit(&t, QUILL);
        assert(strstr(hand, "Please could you stop. It is asleep, and it hurts.") && strlen(hand) < 158);
        assert(!!strstr(hand, "pass the rack") == read && t.p.city == (p.city | GAVE_LETTER));
        assert(valid(&t.p));
        p = t.p;
        stand(p);
        assert(!strstr(cityVisit(&t, QUILL), "giving it to me") && t.p.city == p.city);
        assert(strstr(cityVisit(&t, VOICE_HORN), "send word"));
        assert(strstr(cityVisit(&t, VOICE_HORN), "drill in Emberfall"));
        assert((t.p.city & SAME_COUGH) && valid(&t.p));
    }
    puts("PASS Bettany by the dough and letter forty-two delivered once, with or without the clock and rack");
}
// Both the crack and the climb are available as soon as the song ends.
// Follow the letter when neither return visit happens on the way out.
static void theLongWay(void) {
    Save p = caller;
    p.area = PILLOW;
    p.z = -6;
    p.city = p.coast = 0;
    p.ember &= ~TOLD_ONDRA;
    p.deep &= ~TOLD_NOD;
    assert(valid(&p) && !completed(&p, Q_DEEP) && !completed(&p, Q_EMBER));
    stand(p);
    assert(!deepVisit(&t, SEA_CRACK) && t.p.area == GLASS_COAST && t.save && valid(&t.p));
    assert(t.notice && strstr(t.msg, "Nod") && strstr(t.msg, "letter"));
    assert(!completed(&t.p, Q_DEEP) && !canWear(&t.p, NIGHTCOAT));
    stand(t.p);
    assert(!coastVisit(&t, COAST_OUT) && !deepVisit(&t, SEA_CRACK));
    assert(!strstr(t.msg, "letter") && !completed(&t.p, Q_DEEP));

    for (int when = 0; when < 3; when++) {
        p = caller;
        p.deep &= ~TOLD_NOD;
        p.area = GLASS_COAST;
        p.z = -18;
        p.city = 0;
        assert(valid(&p));
        assert(strstr(cityChapter(&p)->story, "rope"));
        p.area = LONG_HALL;
        p.z = -14;
        p.city = ENTERED_CITY | MET_POSY | FELT_PIPE | MET_BETTANY | ENTERED_HALL | MET_QUILL;
        assert(valid(&p));
        if (when) {
            stand(p);
            assert(strstr(cityVisit(&t, QUILL), "Please could you stop"));
            p = t.p;
            assert((p.city & GAVE_LETTER) && !completed(&p, Q_DEEP));
        }
        if (when == 2) {
            p.city = CITY_BITS;
            p.table = ASKED_CHAIRS;
        }
        p.area = UNDERDEEP;
        p.z = -14;
        assert(valid(&p));
        stand(p);
        const char *line = deepVisit(&t, NOD);
        assert(strlen(line) < 158 && strstr(line, "nightcoat") && strstr(line, "night light"));
        assert(!!strstr(line, "Quill") == !!when);
        assert(!!strstr(line, "rope") == !when);
        assert(t.p.xp == p.xp + 100 && canWear(&t.p, NIGHTCOAT) && t.p.city == p.city && valid(&t.p));
        stand(t.p);
        assert(!strstr(deepVisit(&t, NOD), "nightcoat") && t.p.xp == p.xp + 100);
        assert(!!strstr(deepChapter(&t.p)->story, "in my pocket") == !when);
        assert(!!strstr(deepChapter(&t.p)->story, "Quill") == !!when);
    }
    puts("PASS first climb without the nightcoat, late visits before and after the letter and invitation");
}
void cityChecks(void) {
    beforeTheStamp();
    theLongWay();
    rings();
    records();
    guidance();
    tinManners();
    ledgers();
}
