#include "conversations.h"
#include "pilot.h"
#include "charge.h"
#include <stdlib.h>
#include <string.h>

// A town that whispers, a lake with its lamps out, one very large eye, and some
// dark that nobody had come back for. Walked with buttons, then counted.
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
static void hangPans(const char *frame) {
    travelTo(PAN_SHELF);
    look(10.4f, -5, .1f);
    press(A);
    assert(g.page == PAN_STACK);
    // A big one on a small one is caught before it lands.
    press(A);
    press(RIGHT);
    press(A);
    press(A);
    assert(g.pans.holding == 1);
    press(A);
    assert(!g.pans.holding); // Changed your mind.
    press(LEFT);
    press(A);
    press(RIGHT);
    press(A);
    assert(g.pans.clang && g.pans.holding == 2);
    pauseSteps(20);
    mark("caughtIt");
    press(X);
    for (int n = 0; n < 60 && g.page == PAN_STACK; n++) {
        int from = 0, to = 0, left = panHint(panBoards + g.pans.round, g.pans.state, &from, &to);
        if (g.pans.wait || !left) {
            cmd((Cmd){0});
            n--;
            continue;
        }
        while (g.pans.hook != from)
            press(RIGHT);
        press(A);
        while (g.pans.hook != to)
            press(RIGHT);
        if (frame && g.pans.round == 2 && g.pans.moves == 2) {
            press(Y);
            pauseSteps(40);
            mark(frame);
            press(Y);
            frame = NULL;
        }
        press(A);
    }
    assert(!frame && g.page == TALK && g.dialog == PAN_SHELF && (g.p.deep & HUNG_PANS));
    sayGoodbye();
}
static void wakeWater(const char *frame) {
    travelTo(LAKE_STONE);
    look(0, LAKE_Z, .1f);
    press(A);
    assert(g.page == LAKE_LIGHTS);
    for (int n = 0; n < 40 && g.page == LAKE_LIGHTS; n++) {
        int at = 0, left = lakeHint(lakeBoards + g.lake.round, g.lake.state, &at);
        if (g.lake.wait || !left) {
            cmd((Cmd){0});
            n--;
            continue;
        }
        while (g.lake.at != at)
            press(RIGHT);
        if (frame && g.lake.round == 2 && g.lake.touches == 1) {
            press(Y);
            pauseSteps(40);
            mark(frame);
            press(Y);
            frame = NULL;
        }
        press(A);
    }
    assert(!frame && g.page == TALK && g.dialog == LAKE_STONE && (g.p.deep & LIT_LAKE));
    sayGoodbye();
}
static void singLow(const char *frame, const char *eye) {
    travelTo(LOW_SEAT);
    look(0, 14, .02f);
    press(A);
    assert(g.page == LOW_SONG && !g.song.line && !sleeperOut(&g.song));
    int hush = 1; // The first line goes by without a hum. Nothing comes of it.
    for (int i = 0; i < 4000 && g.page == LOW_SONG; i++) {
        bool hum = sleeperOut(&g.song) && !hush && !g.song.done && g.song.hum < humNeeded(&g.song);
        hush -= hush && g.song.tries == 1;
        if (frame && g.song.line == 2 && g.song.hum == 50) {
            markHeld(frame, (Cmd){.held = A});
            frame = NULL;
        } else
            cmd((Cmd){.held = hum ? A : 0});
        if (eye && g.song.eye > .9f) {
            mark(eye);
            eye = NULL;
        }
    }
    assert(!frame && !eye && !hush && g.page == TALK && (g.p.deep & SANG_LOW));
    sayGoodbye();
}

static void takeLead(void) {
    press(SELECT);
    if (g.page != BOOK)
        press(SELECT);
    press(SPRINT);
    assert(g.page == CONTENTS && g.index.leads);
    for (int i = 0; i < g.index.count && g.index.ids[g.index.cursor] != Q_DEEP; i++)
        press(DOWN);
    assert(g.index.ids[g.index.cursor] == Q_DEEP);
    press(X);
    if (g.page == BOOK)
        press(B);
    assert(g.page == PLAY && g.p.tracked == Q_DEEP && !g.p.deep);
}
static void knockLid(void) {
    if (g.p.area == LISTENING_MINE) {
        mark("backAcross");
        seek(DEEP_LID, NULL);
    } else
        travelTo(DEEP_LID);
    assert(goal(&g)->site == DEEP_LID);
    lookAt(10.8f, -15, "knittedLid");
    use(DEEP_LID);
    assert(g.p.area == UNDERDEEP && g.p.deep == ENTERED_DEEP && valid(&g.p));
    pauseSteps(20);
    trailTo(0, -13);
    lookAt(0, 3, "hushwater");
}
void throughLullaby(void) {
    takeLead();
    knockLid();
    // Everything can be asked about before its turn, and nobody minds.
    hears(TUCK, "Nod does the hellos", NULL);
    hears(LETTER_RACK, "say hello to somebody first", NULL);
    hears(PAN_SHELF, "ask before touching", NULL);
    hears(NOD, "slippers on", "nod");
    hears(TUCK, "I'm on pans", "tuck");
    assert(goal(&g)->site == PAN_SHELF);
    hears(LAKE_STONE, "black as ink", NULL);
    hangPans("quietPans");
    assert(!(g.p.deep & KNOWS_GLOW));
    hears(TUCK, "You know Glow", NULL);
    trailTo(0, -8);
    lookAt(-3.4f, LAKE_Z, "darkLake");
    // The new light works right where it was taught.
    float mana = g.mana;
    while (g.p.weapon != SWORD)
        press(RIGHT);
    cmd((Cmd){.held = L, .hit = L});
    cmd((Cmd){.held = L | Y, .hit = L | Y});
    pauseSteps(30);
    assert(g.fight.glow && g.mana < mana && !g.y);
    mark("firstGlow");
    wakeWater("lakePatch");
    trailTo(0, -9);
    lookAt(-3.4f, LAKE_Z, "blueLake");
    hears(PILLOW_DOOR, "Not yet. Nearly", NULL);
    assert(!(g.p.deep & ENTERED_PILLOW));
    hears(LETTER_RACK, "HE WILL SEND WORD", "letterRack");
    hears(SEVEN_STEPS, "Seven doorsteps", "sevenSteps");
    g.p.hp = 60;
    hears(WARM_BED, "put a blanket on you", NULL);
    assert(g.p.hp == 100);
    travelTo(PILLOW_DOOR);
    use(PILLOW_DOOR);
    assert(g.p.area == PILLOW && (g.p.deep & ENTERED_PILLOW));
    trailTo(0, -9);
    lookAt(0, 12, "thePillow");
    hears(EIDER, "I'm on till morning", "eider");
    singLow("lowSong", "goldEye");
    trailTo(7, 1.6f);
    lookAt(12, 1.6f, "newGap");
    hears(SEA_CRACK, "broken glass", NULL);
    hears(EIDER, g.p.histories ? "little dragon" : "asleep standing up", "eiderAsleep");
}
void deepWalk(void) {
    int xp = g.p.xp;
    throughLullaby();
    travelTo(NOD);
    signSays(NOD, "letter forty-two", "letterFortyTwo");
    wearReward(NIGHTCOAT, "nightcoatFront", "nightcoatBack");
    resumeTrip();
    assert(completed(&g.p, Q_DEEP) && g.p.xp == xp + 100 && canWear(&g.p, NIGHTCOAT) && valid(&g.p));
}
void unlitWalk(void) {
    travelTo(UNLIT_GATE);
    look(17.2f, 13.6f, .1f);
    signSays(UNLIT_GATE, "never need to go in", "smallSign");
    assert(g.p.area == UNDERDEEP && !(g.p.deep & ENTERED_UNLIT));
    press(A);
    assert(g.p.area == UNLIT_ROOMS && (g.p.deep & ENTERED_UNLIT));
    int health = g.p.hp;
    for (int i = 0; i < 300; i++) {
        cmd((Cmd){0});
        assert(g.p.hp >= health);
    }
    hears(UNLIT_WALL, "It is lost", NULL);
    trailTo(0, -17);
    lookAt(0, -6, "unlitLine");
    trailTo(0, -12.4f);
    winAgainst(DEEP_FOES, "dimlingHop", "dimlingLit");
    trailTo(-3.6f, -11.6f);
    lookAt(-3.6f, -9, "wakerAwake");
    winAgainst(DEEP_FOES + 4, "snufferPuff", NULL);
    for (int n = DEEP_FOES; n < BIG_DIM_FOE; n++)
        if (g.enemy[n].hp > 0)
            winAgainst(n, NULL, NULL);
    hears(LANTERN_CHEST, "Left the dark", NULL);
    hears(BLANKET_CHEST, "since spring", NULL);
    hears(UNLIT_LAMP, "goodnight", NULL);
    trailTo(0, -12.4f);
    for (int n = DEEP_FOES; n < BIG_DIM_FOE; n++)
        if (g.enemy[n].hp > 0)
            winAgainst(n, NULL, NULL);
    int gold = g.p.gold;
    trailTo(0, 9);
    winAgainst(BIG_DIM_FOE, "bigDim", NULL);
    assert((g.p.deep & BEAT_BIG_DIM) && g.p.gold == gold + 60);
    pauseSteps(60);
    trailTo(-1.8f, 14);
    lookAt(-2.6f, 18.6f, "smallDim");
    hears(SMALL_DIM, "half as long again", NULL);
    assert(g.p.deep & SPARE_LIGHT);
    // Stay beside a crystal on the way out. Check both halves of the
    // old blink cycle, then the actual expiry and its first dozing beat.
    trailTo(-3.6f, -11.6f);
    look(-3.6f, -9, .08f);
    assert(g.waker[0] > 90);
    mark("wholeRim");
    pauseSteps(g.waker[0] - 67);
    assert(inLight(&g, -3.6f, -10));
    mark("lastGlimmer");
    pauseSteps(8);
    assert(inLight(&g, -3.6f, -10));
    mark("stillLit");
    pauseSteps(g.waker[0] - 3);
    assert(g.waker[0] == 3 && inLight(&g, -3.6f, -10));
    mark("oneSpark");
    pauseSteps(4);
    assert(g.waker[0] < 0 && !inLight(&g, -3.6f, -10));
    mark("darkAtLast");
    travelTo(DEEP_LID);
    trailTo(0, -7);
    trailTo(0, 0);
    travelTo(DARK_NICHE);
    look(12, 12.6f, .1f);
    signSays(DARK_NICHE, "half a biscuit", NULL);
    pauseSteps(20);
    mark("darkNiche");
    resumeTrip();
    assert(g.p.deep == DEEP_BITS);
    puts("PASS a small red sign, six sleepy crystals and one very large shadow with its own lamp");
}
void deepOpens(void) {
    init(&g);
    assert(g.slotState[0] == SLOT_MOVED); // Asleep in the mine, where there's a lid now.
    press(A);
    Save old = g.p;
    assert(g.page == PLAY && g.p.area == LISTENING_MINE && !solid(LISTENING_MINE, g.p.x, g.p.z, .31f) && !old.deep);
    assert(hasPage(availableLeads(&old), Q_DEEP) && journalRow(&old, Q_DEEP) < 0);
    takeLead();
    knockLid();
    travelTo(DEEP_UP);
    use(DEEP_UP);
    assert(g.p.area == LISTENING_MINE);
    resumeTrip();
    resumeTrip();
    assert(g.p.deep == ENTERED_DEEP && g.p.ember == old.ember && g.p.gold == old.gold && g.p.xp == old.xp &&
           g.p.inn == old.inn && g.p.court == old.court && g.p.choir == old.choir && g.p.outfit == old.outfit &&
           samePages(finishedStories(&g.p), finishedStories(&old)) && !memcmp(g.p.jobs, old.jobs, sizeof old.jobs));
    puts("PASS a finished 0.82 traveler knocks on the lid and keeps every earlier record");
}

static Game t;
static const Save sleepy = {.hp = 100, .area = UNDERDEEP, .z = -14, .gold = 60, .flags = ARMED, .weapon = SWORD,
                            .ember = EMBER_BITS & ~SEAM_TODAY, .deep = ENTERED_DEEP};
static void stand(Save p) {
    resume(&t, p);
    t.page = PLAY;
}
static void puzzles(void) {
    int most = 0;
    for (int n = 0; n < PAN_BOARDS; n++) {
        const PanBoard *b = panBoards + n;
        assert(b->pans <= MOST_PANS);
        for (int s = 0; s < 1 << (2 * b->pans); s++) {
            int from = -1, to = -1, left = panHint(b, s, &from, &to), at = s;
            assert((left >= 0) == panValid(b, s));
            if (left < 0)
                continue;
            if (s == b->start) {
                assert(left > most); // Each is a little longer than the last.
                most = left;
            }
            for (; left > 0; left--) {
                at = panMove(b, at, from, to);
                assert(panValid(b, at) && panHint(b, at, &from, &to) == left - 1);
            }
            for (int i = 0; i < b->pans; i++)
                assert(panAt(at, i) == SHELF_HOOK);
            // Never a bigger pan on a smaller one, from anywhere to anywhere.
            for (int f = 0; f < PAN_HOOKS; f++)
                for (int h = 0; h < PAN_HOOKS; h++) {
                    int up = topPan(b, s, f), under = topPan(b, s, h), next = panMove(b, s, f, h);
                    assert((next >= 0) == (f != h && up >= 0 && (under < 0 || up < under)));
                }
        }
        assert(panMove(b, -1, 0, 1) == -1 && !panValid(b, 3) && !panValid(b, 1 << (2 * b->pans)));
    }
    assert(most == 9);
    for (int n = 0, last = 0; n < LAKE_BOARDS; n++) {
        const LakeBoard *b = lakeBoards + n;
        for (int i = 0; i < b->crystals; i++)
            for (int j = 0; j < b->crystals; j++) // Friends both ways, so the lines tell the truth.
                assert((b->joined[i] >> i & 1) && (b->joined[i] >> j & 1) == (b->joined[j] >> i & 1));
        for (int m = 0; m < 1 << b->crystals; m++) { // Everywhere a child can get to
            int s = b->start, at = -1;
            for (int i = 0; i < b->crystals; i++)
                if (m >> i & 1)
                    s = lakeTouch(b, s, i);
            int left = lakeHint(b, s, &at);
            assert(left >= 0 && !left == lakeAwake(b, s));
            for (; left > 0; left--) {
                s = lakeTouch(b, s, at);
                assert(lakeHint(b, s, &at) == left - 1);
            }
            assert(lakeAwake(b, s));
        }
        int at, left = lakeHint(b, b->start, &at);
        assert(left > last && left <= 5 && lakeTouch(b, 0, b->crystals) == -1 && lakeTouch(b, 1 << b->crystals, 0) == -1);
        last = left;
    }
    puts("PASS every stack of pans, every patch of lake, and always a quiet way to the end");
}
static void song(void) {
    // At any age, with the button held all night, or never touched, or anything between.
    for (int mode = 0; mode < 3; mode++)
        for (int way = 0; way < 3; way++) {
            Save p = sleepy;
            p.area = PILLOW;
            p.z = 9;
            p.deep = ENTERED_DEEP | MET_NOD | MET_TUCK | HUNG_PANS | KNOWS_GLOW | LIT_LAKE | READ_LETTERS | ENTERED_PILLOW | MET_EIDER;
            assert(valid(&p));
            stand(p);
            t.opt.mode = mode;
            assert(!deepVisit(&t, LOW_SEAT) && t.page == LOW_SONG);
            bool eye = false;
            int i, held = 0;
            for (i = 0; i < 12000 && t.page == LOW_SONG; i++) {
                bool hum = way == 0 ? true : way == 1 ? i % 40 < 9 : (!mode || t.song.tries > 0) && sleeperOut(&t.song);
                held += hum && !sleeperOut(&t.song);
                int line = t.song.line;
                step(&t, (Cmd){.held = hum ? A : 0});
                assert(t.song.line >= line && t.song.line <= LOW_LINES);
                eye |= t.song.eye > .9f;
            }
            assert(t.page == TALK && (t.p.deep & SANG_LOW) && eye && t.p.hp == 100 && t.p.gold == 60);
            assert(way != 0 || held > 100); // Humming at the wrong time wakes nobody.
        }
    // Gently, the breath waits. Two short lines and Eider takes most of it.
    t.page = LOW_SONG;
    t.opt.mode = 0;
    t.song = (SongPanel){0};
    for (int i = 0; i < 4000; i++)
        lowSong(&t, (Cmd){0});
    assert(sleeperOut(&t.song) && !t.song.line);
    t.song.tries = 2;
    assert(humNeeded(&t.song) == HUM_HELPED);
    step(&t, (Cmd){.hit = B, .held = B});
    assert(t.page == PLAY);
    puts("PASS five lines, nine ways to sing them, and one gold eye every time");
}
static bool fair(unsigned k) {
    bool ok = !k || (k & ENTERED_DEEP);
    ok &= !(k & (MET_TUCK | READ_LETTERS)) || (k & MET_NOD);
    ok &= !(k & HUNG_PANS) || (k & MET_TUCK);
    ok &= !(k & KNOWS_GLOW) || (k & HUNG_PANS);
    ok &= !(k & (LIT_LAKE | NICHE_FIND)) || (k & KNOWS_GLOW);
    ok &= !(k & ENTERED_PILLOW) || ((k & LIT_LAKE) && (k & READ_LETTERS));
    ok &= !(k & MET_EIDER) || (k & ENTERED_PILLOW);
    ok &= !(k & SANG_LOW) || (k & MET_EIDER);
    ok &= !(k & (TOLD_NOD | SAW_SEA)) || (k & SANG_LOW);
    ok &= !(k & ENTERED_UNLIT) || (k & READ_UNLIT);
    ok &= !(k >> 14 & 255 || k & READ_CHALK) || (k & ENTERED_UNLIT);
    for (int i = 0; i < 3; i++)
        ok &= !(k & (unsigned)BEAT_DIMLING << i) || (k & (unsigned)SAW_DIMLING << i);
    ok &= !(k & SPARE_LIGHT) || (k & BEAT_BIG_DIM);
    return ok;
}
static void records(void) {
    Save p = sleepy, disk;
    p.area = FIELD;
    int good = 0;
    for (unsigned story = 0; story < 4096; story++) // All of the story, then all of the dark
        for (int extra = 0; extra < 4; extra++) {
            p.deep = story | (extra & 1 ? NICHE_FIND : 0) | (extra & 2 ? SAW_SEA : 0);
            assert(validDeep(&p) == fair(p.deep));
            good += validDeep(&p);
        }
    for (unsigned below = 0; below < 4096; below++) {
        p.deep = ENTERED_DEEP | below << 12;
        assert(validDeep(&p) == fair(p.deep));
        good += validDeep(&p);
    }
    assert(good > 300);
    p.deep = DEEP_BITS + 1u;
    assert(!valid(&p));
    for (int area = UNDERDEEP; area <= UNLIT_ROOMS; area++) {
        p = sleepy;
        p.area = area;
        p.deep = DEEP_BITS;
        assert(valid(&p) && writeSave(0, &p) && load(0, &disk) == 1 && disk.deep == DEEP_BITS && disk.area == area);
        p.ember &= ~(PULLED_SPLINTER | TOLD_ONDRA); // The lid was still shut.
        assert(!valid(&p));
        p = sleepy;
        p.area = area;
        p.deep = 0;
        assert(!valid(&p));
        p.deep = ENTERED_DEEP;
        assert(valid(&p) == (area == UNDERDEEP));
    }
    printf("PASS %d fair records of one quiet town, and none of the others\n", good);
}
static void guidance(void) {
    static const unsigned order[] = {ENTERED_DEEP, MET_NOD, MET_TUCK, HUNG_PANS, KNOWS_GLOW, LIT_LAKE, READ_LETTERS,
                                     ENTERED_PILLOW, MET_EIDER, SANG_LOW, TOLD_NOD};
    unsigned k = 0;
    int asked = 0;
    for (int i = 0; i < COUNT(order); i++) {
        Save p = sleepy;
        p.deep = k;
        const Task *next = &deepChapter(&p)->task;
        assert(deepOpen(&p, next->site) && strlen(deepChapter(&p)->story) > 20 && strlen(deepChapter(&p)->story) < 200);
        for (int area = 0; k && area <= UNLIT_ROOMS; area++) {
            p.area = area;
            p.tracked = Q_DEEP;
            p.x = 0;
            p.z = -13;
            if ((area < EMBERFALL && !outside(area)) || !valid(&p))
                continue;
            stand(p);
            const Task *way = goal(&t);
            assert(way && (sites[way->site].area == area || (area != SPINE && area < EMBERFALL)));
            assert(*hintFor(&t, Q_DEEP));
            asked++;
        }
        k |= order[i];
    }
    assert(asked > 40);
    Save p = sleepy;
    p.deep = k;
    assert(validDeep(&p) && completed(&p, Q_DEEP) && deepChapter(&p)->task.site < 0);
    // The small notice waits until the sore bit has been seen to.
    p = sleepy;
    p.area = FIELD;
    p.deep = 0;
    assert(valid(&p) && hasPage(availableLeads(&p), Q_DEEP));
    p.ember &= ~(PULLED_SPLINTER | TOLD_ONDRA | WARM_STONE);
    assert(valid(&p) && !hasPage(availableLeads(&p), Q_DEEP));
    // Three doors in a row, and the needle right on the way in and on the way out.
    for (int from = LISTENING_MINE; from <= UNLIT_ROOMS; from++)
        for (int to = LISTENING_MINE; to <= UNLIT_ROOMS; to++) {
            int at = from, hops = 0;
            while (at != to && hops < 6) {
                const Task *way = roadTo(at, to);
                assert(way && sites[way->site].area == at);
                Save q = sleepy;
                q.area = at;
                q.deep = DEEP_BITS;
                stand(q);
                way->site < DEEP_LID ? emberVisit(&t, way->site) : deepVisit(&t, way->site);
                if (t.p.area == at || !valid(&t.p) || solid(t.p.area, t.p.x, t.p.z, .31f)) fprintf(stderr, "from %d by %d to %d at %.2f %.2f valid %d %s\n", at, way->site, t.p.area, t.p.x, t.p.z, valid(&t.p), t.msg);
                assert(t.p.area != at && valid(&t.p) && !solid(t.p.area, t.p.x, t.p.z, .31f));
                at = t.p.area;
                hops++;
            }
            assert(at == to);
        }
    puts("PASS eleven steps, five rooms, and the needle right in all of them");
}
static void lights(void) {
    // Glow, everywhere it can and cannot be asked for.
    Save p = sleepy;
    p.deep = ENTERED_DEEP | MET_NOD | MET_TUCK | HUNG_PANS;
    stand(p);
    Cmd c = {.held = L | Y, .hit = Y};
    assert(!askGlow(&t, &c) && (c.hit & Y)); // Not taught yet. Y is a jump.
    p.deep |= KNOWS_GLOW;
    stand(p);
    c = (Cmd){.held = Y, .hit = Y};
    assert(!askGlow(&t, &c) && (c.hit & Y)); // No shield button, so a jump
    c = (Cmd){.held = L | Y, .hit = Y};
    assert(askGlow(&t, &c) && !(c.hit & Y));
    p.area = FIELD;
    stand(p);
    c = (Cmd){.held = L | Y, .hit = Y};
    assert(!askGlow(&t, &c)); // Nothing to light up on a sunny day
    // Costs sixteen, lasts seven seconds, and half as long again with the spare.
    for (int spare = 0; spare < 2; spare++) {
        p = sleepy;
        p.deep = spare ? DEEP_BITS : DEEP_BITS & ~SPARE_LIGHT;
        p.area = UNDERDEEP;
        stand(p);
        t.mana = 100;
        step(&t, (Cmd){.held = L | Y, .hit = L | Y});
        assert(t.mana < 100 && !t.y);
        int first = 0, on = 0;
        for (int i = 0; i < 900; i++) {
            step(&t, (Cmd){0});
            on += t.fight.glow > 0;
            first += !on;
        }
        assert(!first && abs(on - (spare ? 630 : 420)) < 3);
    }
    // In the unlit rooms it's a proper spell, with a swing to it.
    p.area = UNLIT_ROOMS;
    p.z = -18;
    stand(p);
    t.mana = 100;
    step(&t, (Cmd){.held = L | Y, .hit = L | Y});
    assert(t.attack && t.fight.action.form == GLOW_RING && !t.fight.glow && !t.y);
    for (int i = 0; i < 40; i++)
        step(&t, (Cmd){0});
    assert(t.fight.glow);
    // Not enough mana says so, and does nothing.
    t.fight.glow = 0;
    t.mana = 0;
    step(&t, (Cmd){.held = L | Y, .hit = L | Y});
    for (int i = 0; i < 40; i++)
        step(&t, (Cmd){0});
    assert(!t.fight.glow && !t.fight.askGlow);
    puts("PASS a round of light that knows when it's wanted");
}
static void onlyCrystal(int which) {
    for (int i = 0; i < WAKERS; i++)
        assert((t.waker[i] > 0) == (i == which));
}

static void bellLight(void) {
    Save p = sleepy;
    upTheTower(&p);
    p.palace |= PLATE_STEP | PLUMMET;
    p.watchfire = FORGE_CLEAR;
    p.area = UNLIT_ROOMS;
    p.deep |= READ_UNLIT | ENTERED_UNLIT | MET_NOD | MET_TUCK | HUNG_PANS | KNOWS_GLOW;
    p.x = p.z = p.yaw = 0;
    Cmd cast = {.held = L | Y, .hit = L | Y};
    for (int with = 0; with < 2; with++) {
        if (with)
            p.watchfire |= BELL_KEPT;
        assert(valid(&p));
        stand(p);
        assert(!inLight(&t, 1, 7.4f));
        t.mana = 100;
        step(&t, cast);
        assert(t.attack && !t.fight.glow && t.mana < 85 && t.mana >= 84);
        onlyCrystal(-1);
        for (int i = 0; i < 40 && !t.fight.glow; i++)
            step(&t, (Cmd){0});
        assert(t.fight.glow && inLight(&t, 0, 0));
        onlyCrystal(with ? 3 : -1);
        assert(inLight(&t, 1, 7.4f) == with);
        // At the same distance a dimling can be hit by a bow for
        // full damage only on the lit floor. The Bell adds no damage.
        Enemy *dim = t.enemy + DEEP_FOES;
        *dim = (Enemy){.hp = 40, .x = 1, .z = 7.4f};
        t.opt.mode = 0;
        strike(&t, DEEP_FOES, BOW, 10);
        assert(dim->hp == (with ? 25 : 36));
    }
    // A second note cannot extend the timer, cut a nap short or
    // keep a crystal on across a departure.
    t.waker[3] = 17;
    glowSpell(&t);
    assert(t.waker[3] == 17);
    for (int i = 0; i < 17; i++) {
        assert(inLight(&t, 1, 7.4f));
        deepTick(&t);
    }
    assert(t.waker[3] == -DOZE_TICKS && !inLight(&t, 1, 7.4f));
    glowSpell(&t);
    onlyCrystal(-1);
    for (int i = 0; i < DOZE_TICKS; i++)
        deepTick(&t);
    glowSpell(&t);
    onlyCrystal(3);
    stand(p);
    onlyCrystal(-1);
    t.mana = 0;
    step(&t, cast);
    assert(!t.attack && !t.fight.glow);
    onlyCrystal(-1);

    // Facing away, under cover, beyond reach and on the safe side.
    const Point at[] = {{0, 0}, {9.4f, -10}, {0, -5}, {-3.6f, UNLIT_LINE}};
    for (int i = 0; i < COUNT(at); i++) {
        p.x = at[i].x;
        p.z = at[i].z;
        p.yaw = i ? 0 : PI * .75f;
        stand(p);
        glowSpell(&t);
        assert(t.fight.glow);
        onlyCrystal(-1);
    }
    // Same crystal, same direction, just past the wall.
    p.x = 9.4f;
    p.z = -5;
    stand(p);
    glowSpell(&t);
    onlyCrystal(1);
    p.area = UNDERDEEP;
    stand(p);
    glowSpell(&t);
    onlyCrystal(-1);
    puts("PASS Last Bell sends Glow to one crystal, past no walls or safe lines");
}

static void unlit(void) {
    Save p = sleepy;
    p.deep = ENTERED_DEEP | READ_UNLIT | ENTERED_UNLIT;
    p.area = UNLIT_ROOMS;
    assert(valid(&p));
    // South of the gold line nothing arrives and nothing leaves, in any mode.
    for (int mode = 0; mode < 3; mode++) {
        p.z = UNLIT_LINE - 1.2f;
        stand(p);
        t.opt.mode = mode;
        for (int i = 0; i < 1800; i++) {
            t.tick++;
            combat(&t, (Cmd){0});
            for (int n = DEEP_FOES; n < DEEP_END; n++)
                assert(!hostile(&t, n) || t.enemy[n].z > UNLIT_LINE);
        }
        assert(t.p.hp == 100);
        for (int n = DEEP_FOES; n < SHADE_FOES; n++) {
            int hp = t.enemy[n].hp;
            strike(&t, n, BOW, 60);
            assert(t.enemy[n].hp == hp);
        }
    }
    // Shadows are only solid in the light, and a crystal is enough. No magic needed.
    p.z = 2;
    stand(p);
    Enemy *dim = t.enemy + DEEP_FOES, *big = t.enemy + BIG_DIM_FOE;
    t.opt.mode = 0; // Every blow at its plain strength
    int hp = big->hp;
    strike(&t, BIG_DIM_FOE, SWORD, 20);
    assert(big->hp == hp - 4);
    strike(&t, DEEP_FOES, SWORD, 9);
    assert(dim->hp == 40 - 3);
    dim->hp = 40;
    dim->x = wakers[3].x + 1;
    dim->z = wakers[3].z;
    t.p.x = wakers[3].x;
    t.p.z = wakers[3].z - 1.6f;
    deepTick(&t);
    assert(t.waker[3] > 0 && inLight(&t, dim->x, dim->z));
    strike(&t, DEEP_FOES, SWORD, 10);
    assert(dim->hp == 25);
    big->x = 0, big->z = 9;
    hp = big->hp;
    strike(&t, BIG_DIM_FOE, SWORD, 20);
    assert(big->hp == hp - 20);
    // A crystal dozes off, has its nap and can always be woken again.
    int naps = 0, was = 1;
    for (int i = 0; i < 4 * (AWAKE_TICKS + DOZE_TICKS + 2); i++) {
        deepTick(&t);
        naps += was > 0 && t.waker[3] <= 0;
        was = t.waker[3];
    }
    assert(naps == 4);
    // A snuffer's puff costs you the light, and a shield saves it.
    for (int shield = 0; shield < 2; shield++) {
        stand(p);
        t.fight.glow = 200;
        t.shield = shield;
        t.p.yaw = 0;
        t.enemy[DEEP_FOES + 4].x = 0;
        t.enemy[DEEP_FOES + 4].z = 4;
        t.invul = 0;
        hurt(&t, DEEP_FOES + 4, false);
        assert(!t.fight.glow == !shield);
    }
    // Twice it hides. A decoy cannot hurt anybody, or be hurt, or stay in the light.
    p.z = 9;
    stand(p);
    big = t.enemy + BIG_DIM_FOE;
    for (int turn = 0; turn < 2; turn++) {
        big->hp = encounters[BIG_DIM_FOE].hp * (2 - turn) / 3 - 1;
        deepTick(&t);
        assert(big->toy == turn + 1 && hostile(&t, SHADE_FOES) && hostile(&t, SHADE_FOES + 1) && !t.fight.glow);
        assert(hostile(&t, CURIOUS_FOES) == (turn == 1));
        for (int k = SHADE_FOES; k < CURIOUS_FOES; k++) {
            t.p.hp = 100, t.invul = 0;
            hurt(&t, k, false);
            hurt(&t, k, true);
            strike(&t, k, SWORD, 900);
            assert(t.p.hp == 100 && hostile(&t, k) && dist(t.enemy[k].x - big->x, t.enemy[k].z - big->z) > 4);
            assert(!solid(UNLIT_ROOMS, t.enemy[k].x, t.enemy[k].z, .9f));
        }
        assert(!solid(UNLIT_ROOMS, big->x, big->z, 1));
        t.p.x = t.enemy[SHADE_FOES].x;
        t.p.z = t.enemy[SHADE_FOES].z - 3;
        t.fight.glow = 100;
        deepTick(&t);
        assert(!hostile(&t, SHADE_FOES) && big->hp > 0);
        t.p.x = t.enemy[SHADE_FOES + 1].x;
        t.p.z = t.enemy[SHADE_FOES + 1].z - 3;
        deepTick(&t);
        assert(!hostile(&t, SHADE_FOES + 1) && big->hp > 0);
    }
    // Losing costs nothing. Winning ends it for good, and sends the small ones home.
    p.gold = 77;
    stand(p);
    t.p.hp = 0;
    assert(!combat(&t, (Cmd){0}) && t.p.area == UNLIT_ROOMS && t.p.z < UNLIT_LINE && t.p.hp == 100 && t.p.gold == 77);
    p.deep |= SAW_BIG_DIM;
    stand(p);
    big->hp = 10;
    deepTick(&t);
    deepTick(&t);
    t.p.x = big->x;
    t.p.z = big->z - 2;
    t.fight.glow = 200;
    strike(&t, BIG_DIM_FOE, SWORD, 900);
    assert((t.p.deep & BEAT_BIG_DIM) && t.p.gold == 137 && valid(&t.p));
    for (int n = SHADE_FOES; n < DEEP_END; n++)
        assert(!hostile(&t, n));
    Save won = t.p;
    stand(won);
    assert(!hostile(&t, BIG_DIM_FOE) && hostile(&t, DEEP_FOES));
    // The town and the Pillow are never dangerous.
    for (int area = UNDERDEEP; area <= PILLOW; area++) {
        won.area = area;
        assert(!inDanger(&won) && !signedDanger(area));
        for (int n = 0; n < ENCOUNTERS; n++)
            assert(encounters[n].area != area);
    }
    // A full bag keeps its place in every box.
    won.area = UNLIT_ROOMS;
    stand(won);
    while (changeStock(&t.p, SKY_GLASS, 1))
        ;
    while (changeStock(&t.p, NECTAR, 1))
        ;
    int gold = t.p.gold;
    deepVisit(&t, LANTERN_CHEST);
    deepVisit(&t, BLANKET_CHEST);
    assert(!(t.p.deep & (LANTERN_HOARD | BLANKET_HOARD)) && t.p.gold == gold);
    puts("PASS a gold line, six crystals, two pretend shadows and a free second try");
}
static void ledgers(void) {
    for (int i = 0; i < ENCOUNTERS; i++)
        for (int j = i + 1; j < ENCOUNTERS; j++)
            assert(foe(i) != foe(j) || encounters[i].area != encounters[j].area);
    int seen = 0;
    Save p = sleepy;
    p.area = FIELD;
    for (p.sunrises = 0; p.sunrises < 16; p.sunrises++)
        for (int slot = 0; slot < JOB_SLOTS; slot++)
            assert(!deepJob(offeredJob(&p, slot)));
    p.deep = DEEP_BITS;
    for (p.sunrises = 0; p.sunrises < 32; p.sunrises++)
        for (int slot = 0; slot < JOB_SLOTS; slot++)
            if (deepJob(offeredJob(&p, slot)))
                seen |= 1 << (offeredJob(&p, slot) - SOFT_FEET);
    assert(seen == 7);
    for (int id = SOFT_FEET; id < FLASK_SOUP; id++) {
        const Job *j = jobAt(id);
        for (int i = 0; j->kind != GATHER && i < j->count; i++)
            assert(!solid(j->where[i], j->stop[i].x, j->stop[i].z, .35f));
    }
    puts("PASS a hundred and six names in a sixty-four hole rack, and three very quiet slips");
}
void deepChecks(void) {
    puzzles();
    song();
    records();
    guidance();
    lights();
    bellLight();
    unlit();
    ledgers();
}
