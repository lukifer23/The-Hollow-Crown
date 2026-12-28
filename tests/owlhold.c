#include "conversations.h"
#include "memories.h"
#include "pilot.h"
#include <stdlib.h>
#include <string.h>

static void tap(Game *t, unsigned hit) {
    roadInput(t, (Cmd){.hit = hit});
}
// Find the D-pad moves a player would use. No cursor is ever written directly.
static int pathTo(const Game *from, int post, unsigned *moves) {
    static const unsigned pad[] = {LEFT, RIGHT, UP, DOWN};
    static Game probe;
    int queue[POSTS], parent[POSTS], n = 1;
    unsigned by[POSTS] = {0};
    for (int i = 0; i < POSTS; i++)
        parent[i] = -1;
    queue[0] = from->road.post;
    parent[queue[0]] = queue[0];
    for (int i = 0; i < n; i++)
        for (int k = 0; k < 4; k++) {
            probe.road = from->road;
            probe.page = LAMP_TABLE;
            probe.road.post = queue[i];
            tap(&probe, pad[k]);
            int to = probe.road.post;
            if (parent[to] >= 0)
                continue;
            parent[to] = queue[i];
            by[to] = pad[k];
            queue[n++] = to;
        }
    if (parent[post] < 0)
        return -1;
    int count = 0;
    for (int i = post; i != queue[0]; i = parent[i])
        count++;
    int at = count;
    for (int i = post; i != queue[0]; i = parent[i])
        moves[--at] = by[i];
    return count;
}
static void lampAt(int post) {
    unsigned moves[POSTS];
    int n = pathTo(&g, post, moves);
    assert(n >= 0);
    for (int i = 0; i < n; i++) {
        press(moves[i]);
        pauseSteps(5);
    }
    assert(g.road.post == post);
    press(A);
    pauseSteps(8);
}
static void solveRoad(const char *blank, const char *solved, const char *told) {
    int road = g.road.road;
    assert(g.page == LAMP_TABLE && g.road.mode == HANG_LAMPS && road == roadsLit(&g.p));
    const NightRoad *r = nightRoads + road;
    if (blank)
        mark(blank);
    int answer = roadAnswer(r);
    for (int i = 0; i < r->posts; i++)
        if ((answer & (1 << i)) && !(g.road.lamps & (1 << i)))
            lampAt(i);
    assert(g.road.lamps == answer && roadReady(r, answer));
    if (solved)
        mark(solved);
    press(X);
    assert(g.page == TALK && g.dialog == ROAD_TABLE && roadsLit(&g.p) == road + 1);
    pauseSteps(24);
    if (told)
        mark(told);
    press(A);
    assert(g.page == PLAY);
}
static void readAt(int id, const char *word, const char *frame) {
    seek(id, NULL);
    press(A);
    assert(g.page == TALK && g.dialog == id && strstr(g.msg, word));
    pauseSteps(40);
    if (frame)
        mark(frame);
    press(A);
    assert(g.page == PLAY && g.card == CARD_OK);
}
// Look at something that isn't the current goal.
static void browse(float x, float z, int id, const char *word, const char *frame) {
    go(x, z);
    look(sites[id].x, sites[id].z, .1f);
    assert(nearest(&g) == id);
    press(A);
    assert(g.page == TALK && g.dialog == id && strstr(g.msg, word));
    pauseSteps(40);
    if (frame)
        mark(frame);
    press(A);
    assert(g.page == PLAY);
}
static void askThem(int who, const char *hello, const char *topic, const char *frame) {
    visitReader(who, NULL);
    greetReader(who, hello);
    if (topic)
        askReader(topic, frame);
    press(B);
    if (g.page == TALK)
        press(B);
    assert(g.page == PLAY);
}
static void crossTo(int site, int area) {
    assert(goal(&g)->site == site);
    seek(site, NULL);
    use(site);
    assert(g.p.area == area);
}

void owlholdWalk(bool returning) {
    int xp;
    if (!returning) {
        // No quest, no weapon and nobody's advice. The fort is simply there.
        init(&g);
        press(A);
        press(A);
        assert(journalRow(&g.p, Q_LIGHT) < 0 && !hasPage(availableLeads(&g.p), Q_LIGHT));
        xp = g.p.xp;
        press(SELECT);
        press(LEFT);
        press(UP);
        press(A);
        assert(g.page == ALBUM);
        for (int i = 0; i < PATCHES && g.stories.reader != memoryIndex(DOT); i++)
            press(RIGHT);
        mark("owlPatch");
        press(Y);
        assert(g.page == PLAY && visitingSite(&g) == DOT);
        crossTo(EAST_ROAD, BELLWATER);
        crossTo(FOREST_ROAD, BLACKROOT);
        crossTo(LARCH_GATE, BELLBOUGH);
    } else {
        xp = g.p.xp;
        press(SELECT);
        if (g.page != BOOK)
            press(SELECT);
        press(SPRINT);
        assert(g.page == CONTENTS && g.index.leads && g.index.count == 1 + sidesOpen(&g.p) + caseNotice() &&
               g.index.ids[0] == Q_LIGHT);
        mark("helpWanted");
        press(X);
        assert(g.p.tracked == Q_LIGHT && !g.p.hold && hasLead(&g.p, Q_LIGHT));
        if (g.page == BOOK)
            press(B);
        for (int hop = 0; hop < 4 && g.p.area != BELLBOUGH; hop++) {
            int site = goal(&g)->site;
            assert(gateAt(site));
            seek(site, NULL);
            use(site);
        }
    }
    assert(g.p.area == BELLBOUGH && goal(&g)->site == HOLD_DOOR && !g.p.hold);
    approach(HOLD_DOOR, 21, NULL);
    look(52, 15.5f, -.16f);
    mark("oneLamp");
    // Dumpling lies against the path. Bump into her and go round.
    go(37.4f, 15.7f);
    look(dumplingBed.x, dumplingBed.z, .24f);
    viewSwitch();
    look(dumplingBed.x, dumplingBed.z, .3f);
    mark("dumpling");
    viewSwitch();
    look(dumplingBed.x, dumplingBed.z, .24f);
    for (int i = 0; i < 90; i++)
        cmd((Cmd){.z = 1});
    assert(dist(g.p.x - dumplingBed.x, g.p.z - dumplingBed.z) > 1.1f);
    go(37.4f, 15.2f);
    approach(HOLD_DOOR, 7, NULL);
    look(49, 15.5f, -.24f);
    mark("owlFace");
    seek(HOLD_DOOR, NULL);
    press(A);
    assert(g.page == PLAY && g.p.area == OWLHOLD && g.p.hold == ENTERED_HOLD &&
           journalRow(&g.p, Q_LIGHT) >= 0 && !anyPages(activeLeads(&g.p)));
    if (!returning)
        assert(visitingSite(&g) == DOT && goal(&g)->site == DOT);
    pauseSteps(20);
    look(0, 6, -.05f);
    mark("longHall");
    if (returning) {
        resumeTrip();
        assert(g.p.area == OWLHOLD);
    } else {
        seek(DOT, NULL);
        greetReader(DOT, "ninePlus");
        assert(g.p.hold & MET_DOT);
        askReader("know all the wolves", "countEars");
        press(B);
        if (g.page == TALK)
            press(B);
        browse(8.4f, -3.7f, SOCK_PEGS, "Seven little pegs", "blueSock");
        go(8.2f, -6.4f);
        go(5.6f, -6.9f);
        go(0, -4.6f);
    }
    // Follow the new story from the journal.
    if (g.p.tracked != Q_LIGHT) {
        press(SELECT);
        for (int k = 0; k < QUEST_COUNT && g.row != Q_LIGHT; k++)
            press(UP);
        assert(g.page == BOOK && g.row == Q_LIGHT);
        mark("lightPage");
        press(X);
    }
    assert(g.page == PLAY && g.p.tracked == Q_LIGHT && goal(&g)->site == BROCK);
    seek(BROCK, NULL);
    greetReader(BROCK, "bootsOff");
    assert(g.p.hold & MET_BROCK);
    press(B);
    seek(ROAD_TABLE, NULL);
    press(A);
    if (!returning) {
        // One lamp too few, then a third that isn't on the shelf.
        press(X);
        assert(g.page == LAMP_TABLE && g.road.errors == 1 && g.road.issue == DARK_POST);
        lampAt(0);
        lampAt(3);
        lampAt(5);
        assert(g.road.issue == OUT_OF_LAMPS && g.road.wait);
        mark("noMoreLamps");
        press(X);
        assert(g.road.errors == 2 && g.road.help == !g.opt.mode);
        if (!g.road.help)
            press(Y);
        mark("starSaysLift");
        lampAt(3);
        lampAt(0);
        assert(!g.road.lamps);
    }
    solveRoad("nearRoad", "nearGold", "wolfYawns");
    if (!returning) {
        // Leave with the board half done. The lit road is kept, the lamps aren't.
        press(A);
        lampAt(0);
        press(B);
        assert(g.page == PLAY && roadsLit(&g.p) == 1);
        resumeTrip();
    }
    seek(ROAD_TABLE, NULL);
    press(A);
    if (!returning) {
        lampAt(7);
        press(X);
        assert(g.road.issue == LIGHT_IN_DEN);
        mark("growl");
        press(Y);
        lampAt(7);
        press(Y);
    }
    solveRoad("fordRoad", "fordGold", NULL);
    seek(ROAD_TABLE, NULL);
    press(A);
    solveRoad("longRoad", "longGold", "allTheWay");
    assert((g.p.hold & ROAD_LAMPS) == ROAD_LAMPS && goal(&g)->site == WATCH_LOG);
    resumeTrip();
    go(3.2f, 2.4f);
    browse(-3.9f, 6.3f, SLEDGE_GROOVE, "Two grooves", "barrelWide");
    if (!returning) {
        go(-1, 8.6f);
        browse(0, 9.2f, ROAD_LAMP, "square hole", "noHandle");
        go(3.4f, 6.4f);
        go(3.9f, 3.6f);
    }
    readAt(WATCH_LOG, "see nothing", "tiredVoice");
    if (!returning) {
        browse(5.6f, 3.4f, WATCH_LOG, "Seven children", "inSocks");
        assert(g.p.hold & TURNED_PAGE);
    }
    assert(goal(&g)->site == ROAD_LAMP);
    seek(ROAD_LAMP, NULL);
    look(0, 12, -.12f);
    mark("darkWindow");
    press(A);
    assert(g.page == LAMP_TABLE && g.road.mode == CHOOSE_BLINK && g.road.goodnight);
    if (returning)
        press(DOWN);
    mark(returning ? "sayAllClear" : "sayGoodnight");
    press(A);
    assert(g.page == TALK && g.dialog == ROAD_LAMP && (g.p.hold & ROAD_OPEN) &&
           !!(g.p.hold & SENT_GOODNIGHT) == !returning && !completed(&g.p, Q_LIGHT));
    pauseSteps(44);
    mark("blueAnswer");
    pauseSteps(150);
    mark("blueBlink");
    press(A);
    resumeTrip();
    assert(goal(&g)->site == BROCK && g.p.xp == xp);
    seek(BROCK, NULL);
    greetReader(BROCK, "knittedOwl");
    assert(completed(&g.p, Q_LIGHT) && g.p.xp == xp + 64);
    askReader("blinked back", "secondOwl");
    press(B);
    if (g.page == TALK)
        press(B);
    seek(HOLD_OUT, NULL);
    if (!returning) {
        go(-5.6f, -4.2f);
        go(-7.3f, -1.5f);
        look(-8.3f, -1.5f, .05f);
        press(A);
        assert(g.page == TALK && g.p.hp == 100);
        mark("potatoSoup");
        press(A);
        press(START);
        press(Y);
        press(LEFT);
        assert(g.page == RECAP && storyCard(&g.p, g.row).quest == Q_LIGHT &&
               storyCard(&g.p, g.row).plate == 22);
        mark("lampCut");
        press(SELECT);
        press(SELECT);
        press(A);
        assert(g.page == MAP);
        mark("hallPlan");
        press(B);
        press(B);
        go(-5.6f, -4.2f);
        go(0, -8);
        seek(HOLD_OUT, NULL);
    }
    use(HOLD_OUT);
    assert(g.p.area == BELLBOUGH && g.p.x < 46 && !solid(BELLBOUGH, g.p.x, g.p.z, .32f));
    go(38, 15.3f);
    go(41.3f, 16.4f);
    viewSwitch();
    look(41.5f, 21, .2f);
    mark("fourPotatoes");
    viewSwitch();
    // Nobody has to. Everybody does.
    Point wolf = dumplingAt(&g);
    for (int i = 0; i < 1500 && dist(wolf.x - g.p.x, wolf.z - g.p.z) > 2.2f; i++) {
        look(wolf.x, wolf.z, .12f);
        cmd((Cmd){.z = 1});
        wolf = dumplingAt(&g);
    }
    look(wolf.x, wolf.z, .12f);
    use(BIG_WOLF);
    assert(g.dumpling.joy && g.page == PLAY && !g.save);
    pauseSteps(30);
    mark("earScratch");
    go(37.2f, 12.4f);
    bool trotting = false;
    // She gets up in her own time and trots out to a lamp.
    for (int i = 0; i < 1600 && g.dumpling.mode != BY_LAMP; i++) {
        if (g.dumpling.mode == TROTTING && g.dumpling.leg && !trotting) {
            look(g.dumpling.at.x, g.dumpling.at.z, .1f);
            mark("wolfTrot");
            trotting = true;
        }
        cmd((Cmd){0});
    }
    assert(g.dumpling.mode == BY_LAMP && roadsLit(&g.p) == ROADS);
    pauseSteps(80);
    look(g.dumpling.at.x, g.dumpling.at.z, .1f);
    mark("underLamp");
    viewSwitch();
    go(36.2f, 14);
    look(g.dumpling.at.x, g.dumpling.at.z, .16f);
    pauseSteps(60);
    mark("wolfSits");
    viewSwitch();
    go(38, 15.3f);
    look(52, 15.5f, -.16f);
    mark("bothEyes");
    resumeTrip();
    assert(g.p.boughSites & 1024);
    if (returning) {
        askThem(TANSY, NULL, "A blue light answered", "stillAwake");
        askThem(JOSS, NULL, "dragged past Owlhold", "noLamps");
    }
    assert(valid(&g.p) && completed(&g.p, Q_LIGHT) && g.p.xp == xp + 64);
    puts(returning ? "PASS Owlhold after the call, all clear and two old friends"
                   : "PASS Owlhold on a first visit, three maps, log, great lamp and knitted owl");
}

static int openRules(unsigned k) {
    // An independent statement of what can follow what.
    static const unsigned need[][2] = {
        {MET_BROCK, ENTERED_HOLD},       {MET_DOT, ENTERED_HOLD},
        {NEAR_LIT, ENTERED_HOLD},        {FORD_LIT, NEAR_LIT},
        {LONG_LIT, FORD_LIT},            {READ_LOG, ENTERED_HOLD},
        {TURNED_PAGE, READ_LOG},         {SEEN_GROOVE, ENTERED_HOLD},
        {COUNTED_PEGS, ENTERED_HOLD},    {ROAD_OPEN, LONG_LIT | READ_LOG},
        {SENT_GOODNIGHT, ROAD_OPEN},     {OWL_BADGE, ROAD_OPEN | MET_BROCK}};
    for (int i = 0; i < COUNT(need); i++)
        if ((k & need[i][0]) && (k & need[i][1]) != need[i][1])
            return 0;
    return 1;
}
// Ten minutes of Dumpling's day with nobody near, then with somebody in her way.
static void wolfChecks(void) {
    static Game t;
    static const unsigned roads[] = {0, NEAR_LIT, NEAR_LIT | FORD_LIT, ROAD_LAMPS};
    int trips = 0;
    for (int lit = 0; lit <= ROADS; lit++) {
        Save p = {.hp = 73, .area = BELLBOUGH, .x = 25, .z = 14.5f, .knock = ENTERED_BOUGH};
        p.hold = ENTERED_HOLD | roads[lit];
        resume(&t, p);
        t.page = PLAY;
        int seen = 0, homes = 0, last = -1;
        Point before = dumplingAt(&t);
        assert(dist(before.x - (lit ? dumplingDen.x : dumplingBed.x),
                    before.z - (lit ? dumplingDen.z : dumplingBed.z)) < .001f);
        for (int i = 0; i < 36000; i++) {
            dumplingTick(&t);
            const Dumpling *b = &t.dumpling;
            assert(dist(b->at.x - before.x, b->at.z - before.z) < .04f);
            assert(!solid(BELLBOUGH, b->at.x, b->at.z, .45f));
            assert(b->lie >= 0 && b->lie <= 1 && b->sit >= 0 && b->sit <= 1 && b->awake >= 0 &&
                   b->awake <= 1 && fabsf(b->look) <= .851f);
            before = b->at;
            if (b->mode != last) {
                if (b->mode == BY_LAMP) {
                    seen |= 1 << b->spot;
                    // Never past the last lamp that has been lit.
                    assert(b->spot < lit && dist(b->at.x - roadPosts[b->spot].x,
                                                 b->at.z - roadPosts[b->spot].z) < 3.2f);
                    trips++;
                }
                homes += b->mode == AT_HOME;
                last = b->mode;
            }
        }
        assert(seen == (1 << lit) - 1 && (lit ? homes > 3 : last == ON_THE_PATH));
        assert(t.p.hp == 73 && !t.save && !memcmp(&t.p.hold, &p.hold, sizeof p.hold));
        // Leave and return. She starts from home, with nothing in the profile.
        t.p.area = OWLHOLD;
        dumplingTick(&t);
        assert(!t.dumpling.here);
        if (!lit)
            continue;
        // Stand still in the middle of her path. She stops short, sits, and
        // goes on only once there is room. Nobody is pushed or trapped.
        t.p.area = BELLBOUGH;
        t.p.x = 39.6f;
        t.p.z = 16.6f;
        bool waited = false;
        for (int i = 0; i < 6000; i++) {
            step(&t, (Cmd){0});
            float d = dist(t.p.x - t.dumpling.at.x, t.p.z - t.dumpling.at.z);
            assert(t.p.x == 39.6f && t.p.z == 16.6f && d > 1.18f && t.page == PLAY);
            waited |= t.dumpling.mode == HELD_UP;
        }
        assert(waited);
        t.p.x = 25;
        t.p.z = 14.5f;
        for (int i = 0; i < 2400 && t.dumpling.mode != BY_LAMP; i++)
            dumplingTick(&t);
        assert(t.dumpling.mode == BY_LAMP);
    }
    // A scratch behind the ears changes her mood and nothing in the save.
    const char *asleep, *home, *out;
    resume(&t, (Save){.hp = 100, .area = BELLBOUGH, .x = 38, .z = 16, .knock = ENTERED_BOUGH});
    Save same = t.p;
    asleep = patDumpling(&t);
    t.p.hold = same.hold = ENTERED_HOLD | NEAR_LIT;
    t.dumpling.here = false;
    home = patDumpling(&t);
    t.dumpling.mode = TROTTING;
    out = patDumpling(&t);
    assert(t.dumpling.mode == HELD_UP && strcmp(asleep, home) && strcmp(home, out) && !t.save &&
           !memcmp(&same, &t.p, sizeof same) && strlen(out) < 170 && strlen(home) < 170 &&
           strlen(asleep) < 170);
    for (int i = 0; i < ENCOUNTERS; i++)
        assert(encounters[i].area != BELLBOUGH || dist(encounters[i].x - 40, encounters[i].z - 17) > 8);
    printf("PASS Dumpling, %d lamp visits, never past the light, never pushing, home every time\n", trips);
}
// A traveler from before 0.75 may have saved exactly where the fort, a lamp
// post or the den now stands. Each of them has to wake beside it, on the side
// that leads home, and never behind the walls.
enum { GRID = 480 };
static void oldGround(void) {
    static unsigned char seen[GRID][GRID];
    static int queue[GRID * GRID];
    const float step = .25f, corner = -60, south = -35;
    int head = 0, tail = 0, tried = 0;
#define SPOT(i, j) corner + (i) * step, south + (j) * step
    int start = (int)((44 - corner) / step) * GRID + (int)((15.5f - south) / step);
    seen[start / GRID][start % GRID] = 1;
    queue[tail++] = start;
    while (head < tail) {
        int i = queue[head] / GRID, j = queue[head] % GRID;
        head++;
        for (int k = 0; k < 4; k++) {
            int u = i + (k == 0) - (k == 1), v = j + (k == 2) - (k == 3);
            if (u < 0 || v < 0 || u >= GRID || v >= GRID || seen[u][v] ||
                dist(corner + u * step, south + v * step - 25) > 59 ||
                solid(BELLBOUGH, SPOT(u, v), .31f))
                continue;
            seen[u][v] = 1;
            queue[tail++] = u * GRID + v;
        }
    }
    const float fresh[][4] = {{52.2f, 15.5f, 3.7f, 4.3f}, {33.5f, 17.9f, .6f, .6f},
                              {39.8f, 13.2f, .6f, .6f},   {46.2f, 12.9f, .6f, .6f},
                              {41.5f, 21.7f, 1.7f, 1.7f}};
    for (unsigned n = 0; n < sizeof fresh / sizeof *fresh; n++)
        for (float x = -fresh[n][2]; x <= fresh[n][2]; x += .1f)
            for (float z = -fresh[n][3]; z <= fresh[n][3]; z += .1f) {
                Save p = {.hp = 100, .area = BELLBOUGH, .knock = ENTERED_BOUGH,
                          .x = fresh[n][0] + x, .z = fresh[n][1] + z};
                if (!solid(BELLBOUGH, p.x, p.z, .31f) || dist(p.x, p.z - 25) > 59)
                    continue;
                if (!recoverPosition(&p) || !valid(&p)) {
                    printf("lost at %.2f %.2f\n", fresh[n][0] + x, fresh[n][1] + z);
                    abort();
                }
                int i = (int)roundf((p.x - corner) / step), j = (int)roundf((p.z - south) / step);
                bool home = false;
                for (int a = -1; a < 2; a++)
                    for (int b = -1; b < 2; b++)
                        home |= seen[i + a][j + b];
                if (!home) {
                    printf("cut off at %.2f %.2f from %.2f %.2f\n", p.x, p.z, fresh[n][0] + x,
                           fresh[n][1] + z);
                    abort();
                }
                tried++;
            }
#undef SPOT
    assert(tried > 2000 && tail > 20000);
    printf("PASS %d old resting places under the new fort, posts and den lead home\n", tried);
}
void owlholdChecks(void) {
    oldGround();
    wolfChecks();
    static Game t;
    for (int road = 0; road < ROADS; road++) {
        const NightRoad *r = nightRoads + road;
        int found = 0, answer = roadAnswer(r);
        for (int lamps = 0; lamps < 1 << r->posts; lamps++) {
            found += roadReady(r, lamps);
            // Starting from any legal muddle the star always ends at the answer.
            if (__builtin_popcount(lamps) > r->lamps)
                continue;
            int now = lamps, steps = 0;
            bool lift;
            for (int tip; (tip = roadTip(r, now, &lift)) >= 0; steps++) {
                assert(steps < 20 && lift == !!(now & (1 << tip)));
                now ^= 1 << tip;
                assert(__builtin_popcount(now) <= r->lamps);
            }
            assert(now == answer || (now & answer) == answer);
        }
        assert(found == 1 && !(answer & r->dens) && __builtin_popcount(answer) == r->lamps);
        for (int a = 0; a < r->posts; a++)
            for (int b = 0; b < r->posts; b++) {
                unsigned moves[POSTS];
                t.road = (RoadTable){.road = road, .post = a};
                assert(pathTo(&t, b, moves) >= 0);
            }
    }
    int good = 0;
    for (unsigned k = 0; k <= HOLD_BITS; k++) {
        Save p = {.hp = 100, .area = BELLBOUGH, .z = 60, .knock = ENTERED_BOUGH, .hold = k};
        assert(validHold(&p) == !!openRules(k) && valid(&p) == validHold(&p));
        good += validHold(&p);
        if (!validHold(&p))
            continue;
        p.area = OWLHOLD;
        p.z = -6;
        assert(valid(&p) == !!k);
        p.tracked = Q_LIGHT;
        assert(valid(&p) == !!k);
        if (!k)
            continue;
        // Every partial history has a next step in this very room.
        const Chapter *c = holdChapter(&p);
        assert(completed(&p, Q_LIGHT) == !!(k & OWL_BADGE) && strlen(c->story) < 240 &&
               strlen(c->hint) < 170);
        if (c->condition)
            assert(sites[c->task.site].area == OWLHOLD);
        assert(recapCount(&p) >= 2 && strlen(storyCard(&p, recapCount(&p) - 1).memory) < 170);
        p.knock = 0;
        assert(!valid(&p));
    }
    assert(good > 100);

    // A quieter step, only with the owl and only between dusk and dawn.
    for (int k = 0; k < 4; k++) {
        bool owl = k & 1, night = k & 2;
        Save p = {.hp = 100, .area = BELLBOUGH, .z = 60, .knock = ENTERED_BOUGH};
        p.hold = owl ? HOLD_BITS : ENTERED_HOLD;
        p.clock = night ? 38000 : 9000;
        assert(wardenNight(&p) == (owl && night));
        p.area = FIELD;
        int n = 0;
        while (encounters[n].kind != HOUND || encounters[n].area != FIELD)
            assert(++n < ENCOUNTERS);
        p.x = encounters[n].x;
        p.z = encounters[n].z;
        resume(&t, (Save){.hp = 100});
        t.p = p;
        populate(&t);
        t.page = PLAY;
        // Stand still at nine tenths of its hearing, wherever the line is clear.
        bool tried = false;
        for (int j = 0; j < 32 && !tried; j++) {
            Enemy *e = t.enemy + n;
            float a = j * PI / 16, d = .9f * species[HOUND].alert;
            Point at = {e->x + d * sinf(a), e->z + d * cosf(a)};
            if (solid(FIELD, at.x, at.z, .4f) ||
                !walkableLine(FIELD, (Point){e->x, e->z}, at, species[HOUND].radius))
                continue;
            t.p.x = at.x;
            t.p.z = at.z;
            t.invul = 0;
            step(&t, (Cmd){0});
            assert(t.page == PLAY && (e->memory > 0) == !(owl && night));
            tried = true;
        }
        assert(tried);
    }
    // Pay and pin survive every repeat visit.
    resume(&t, (Save){.hp = 100, .area = BELLBOUGH, .x = 44, .z = 15.5f, .knock = ENTERED_BOUGH});
    t.pin = nlandmarks + 1 + BROCK;
    assert(!holdVisit(&t, HOLD_DOOR) && t.p.area == OWLHOLD && visitingSite(&t) == BROCK && t.save);
    t.p.hold |= ROAD_LAMPS | READ_LOG | ROAD_OPEN;
    assert(holdVisit(&t, BROCK) && completed(&t.p, Q_LIGHT) && t.p.xp == 64);
    t.save = 0;
    assert(holdVisit(&t, BROCK) && t.p.xp == 64 && !t.save && holdVisit(&t, DOT) && t.save);
    // A recorded walk must use only its actual controls. Exercise
    // recovery from an injury separately, through the same stove.
    t.p.hp = 71;
    t.energy = 53;
    t.mana = 31;
    assert(holdVisit(&t, HOLD_STOVE) && t.p.hp == 100 && t.energy == 100 && t.mana == 100);
    assert(!holdVisit(&t, HOLD_OUT) && t.p.area == BELLBOUGH && visitingSite(&t) == BROCK);
    assert(visitGoal(&t.p, BROCK)->site == HOLD_DOOR && visitGoal(&t.p, DOT)->site == HOLD_DOOR);
    t.p.area = OWLHOLD;
    assert(visitGoal(&t.p, TANSY)->site == HOLD_OUT && visitGoal(&t.p, DOT)->site == DOT);
    printf("PASS three maps with one answer each, %d of 8192 fort histories, one pay, quiet owl "
           "only after dark\n",
           good);
}
