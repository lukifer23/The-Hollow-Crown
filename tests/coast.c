#include "conversations.h"
#include "pilot.h"
#include "friends.h"
#include <stdlib.h>
#include <string.h>

// A beach made of old window, a sea that can be asked to move, five bits of
// glass and one small chair. Walked with buttons, then counted.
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
static void blowShell(int site, bool out, const char *frame) {
    travelTo(site);
    use(site);
    assert(g.page == PLAY && !(g.p.coast & SEA_OUT) == !out && g.tideTurn);
    pauseSteps(40);
    if (frame)
        mark(frame);
    pauseSteps(TIDE_TURN);
    assert(!g.tideTurn && valid(&g.p));
}
static void takeLead(void) {
    press(SELECT);
    if (g.page != BOOK)
        press(SELECT);
    press(SPRINT);
    assert(g.page == CONTENTS && g.index.leads);
    for (int i = 0; i < g.index.count && g.index.ids[g.index.cursor] != Q_COAST; i++)
        press(DOWN);
    assert(g.index.ids[g.index.cursor] == Q_COAST);
    press(X);
    if (g.page == BOOK)
        press(B);
    assert(g.page == PLAY && g.p.tracked == Q_COAST && !g.p.coast);
}
static void stepOut(void) {
    travelTo(SEA_CRACK);
    assert(goal(&g)->site == SEA_CRACK);
    if (!(g.p.deep & SAW_SEA)) {
        signSays(SEA_CRACK, "broken glass", NULL);
        assert(g.p.area == PILLOW);
    }
    use(SEA_CRACK);
    assert(g.p.area == GLASS_COAST && g.p.coast == ENTERED_COAST && g.p.tracked == Q_COAST && valid(&g.p));
    if (!(g.p.deep & TOLD_NOD)) {
        assert(g.notice && strstr(g.msg, "letter"));
        mark("letterOnRope");
    }
    pauseSteps(20);
}
// Wait for the whoosh, then walk.
static void pastSpouts(float x, float z, float to) {
    trailTo(x, z);
    for (int i = 0; i < 2 * SPOUT_ROUND; i++) {
        int nearest = 0;
        for (int k = 1; k < SPOUTS; k++)
            if (dist(spouts[k].x - x, spouts[k].z - z) < dist(spouts[nearest].x - x, spouts[nearest].z - z))
                nearest = k;
        if (!spoutClock(g.tick, nearest) && spoutClock(g.tick + 130, nearest) != 2 && spoutClock(g.tick + 60, nearest) != 2)
            break;
        cmd((Cmd){0});
    }
    trailTo(x, to);
}
void coastWalk(void) {
    int xp = g.p.xp;
    takeLead();
    stepOut();
    lookAt(0, 20, "glassCoast");
    // Everything can be looked at before anybody has explained it.
    hears(BEACH_SHELL, "ASK MARRAM FIRST", NULL);
    hears(SAFE_NET, "LEAVE THE RED ONE", NULL);
    hears(RAFT_OUT, "ask first", NULL);
    assert(!(g.p.coast & ~(unsigned)ENTERED_COAST));
    hears(MARRAM, "nineteen years", "marram");
    hears(BOOM, "GOOD MORNING", "uncleBoom");
    assert(goal(&g)->site == SAFE_NET); // The tide's in, so whatever wants the tide in comes first.
    hears(SAFE_NET, "hammer", "redGlass");
    travelTo(GULL_NEST);
    signSays(GULL_NEST, "not do anything at all", NULL);
    // Fidgeting doesn't help.
    for (int i = 0; i < 4; i++) {
        for (int k = 0; k < 8; k++)
            cmd((Cmd){.x = i % 2 ? 1 : -1});
        pauseSteps(100);
    }
    assert(!(g.p.coast & PIECE_WING));
    cmd((Cmd){.x = 1});
    look(12.6f, -12.6f, .2f);
    mark("patientGull");
    pauseSteps(GULL_TICKS);
    assert(g.p.coast & PIECE_WING);
    resumeTrip();
    // The lines on the post, then the sea, asked politely.
    hears(TIDE_MARKS, "Up to HERE", NULL);
    assert(goal(&g)->site == BEACH_SHELL);
    blowShell(BEACH_SHELL, true, "tideTurning");
    lookAt(4, 12, "lowTide");
    trailTo(6, 0);
    hears(ROCK_POOL, "river", "rockPool");
    trailTo(4, 4);
    trailTo(-8, 7);
    travelTo(CAVE_MOUTH);
    look(-21, 8.4f, .05f);
    pauseSteps(20);
    mark("caveMouth");
    use(CAVE_MOUTH);
    assert(g.p.area == TIDE_CAVES && (g.p.coast & ENTERED_CAVES));
    pauseSteps(20);
    trailTo(0, -10);
    lookAt(0, 0, "tideCaves");
    // Standing on one is wet, and that's all it is.
    trailTo(-1.2f, -7.8f);
    int health = g.p.hp;
    trailTo(-1.2f, -6.6f);
    bool wet = false;
    for (int i = 0; i < SPOUT_ROUND + 40 && !wet; i++) {
        if (spoutClock(g.tick, 0) == 2)
            mark("whoosh");
        cmd((Cmd){0});
        wet = g.p.z < -7.6f;
    }
    assert(wet && g.p.hp == health);
    pastSpouts(1.2f, -8.4f, -3);
    pastSpouts(-1.4f, .6f, 6);
    trailTo(-3, 9);
    hears(CAVE_LAMP, "shrimp", "caveLamp");
    trailTo(-3, 9);
    pastSpouts(-1.4f, 5.4f, 0);
    pastSpouts(1.2f, -3.6f, -9);
    through(CAVE_OUT, GLASS_COAST);
    assert(goal(&g)->site == MARRAM);
    trailTo(-8, 6);
    trailTo(-4, 0);
    hears(MARRAM, "wonky", "blowGlass");
    assert((g.p.coast & ALL_PIECES) == ALL_PIECES && goal(&g)->site == BEACH_SHELL);
    // The tide has to be in for the raft, and says so.
    travelTo(RAFT_OUT);
    signSays(RAFT_OUT, "looking patient", NULL);
    resumeTrip();
    blowShell(BEACH_SHELL, false, NULL);
    travelTo(RAFT_OUT);
    lookAt(13.6f, 4, "doorRaft");
    use(RAFT_OUT);
    assert(g.p.area == GLASS_COAST && g.p.z > CHANNEL_Z && valid(&g.p) && !solid(GLASS_COAST, g.p.x, g.p.z, .31f));
    pauseSteps(20);
    travelTo(LONG_VIEW);
    look(4.1f, 19.4f, 0);
    signSays(LONG_VIEW, "round shadow", "kingsRest");
    resumeTrip();
    travelTo(STAR_DOOR);
    lookAt(0, 20.6f, "starDoor");
    through(STAR_DOOR, OBSERVATORY);
    trailTo(0, -6);
    lookAt(0, 6, "observatory");
    hears(SUN_STAND, "nothing to point it at", NULL);
    travelTo(STAR_WINDOW);
    look(-4, 10.4f, 0);
    signSays(STAR_WINDOW, "wonky green one", "mendedWindow");
    resumeTrip();
    for (int i = 0; i < SUN_MIRRORS; i++) {
        travelTo(SUN_STAND + i);
        look(sunMirrors[i].x, sunMirrors[i].z, .05f);
        for (int n = 0; n < NOTCHES && !(g.p.coast & TURNED_SUN) && (!n || g.sunlight.turn[i] != sunNotch(i)); n++) {
            press(A);
            pauseSteps(6);
            if (i == 1 && n == 1)
                mark("turnedMirror");
        }
    }
    resumeTrip();
    assert(g.p.coast & TURNED_SUN);
    travelTo(OLD_PICTURE);
    trailTo(4.6f, 2);
    look(9.8f, 4.6f, 0);
    pauseSteps(30);
    mark("sixChairs");
    hears(OLD_PICTURE, "here next year", NULL);
    assert(g.p.coast & SAW_PICTURE);
    through(STAR_OUT, GLASS_COAST);
    assert(goal(&g)->site == RAFT_HOME);
    travelTo(RAFT_HOME);
    use(RAFT_HOME);
    assert(g.p.z < SHORE_Z && valid(&g.p) && !solid(GLASS_COAST, g.p.x, g.p.z, .31f));
    pauseSteps(20);
    travelTo(MARRAM);
    signSays(MARRAM, "EMPTY", "tellMarram");
    wearReward(BEACH_COAT, "beachCoatFront", "beachCoatBack");
    resumeTrip();
    assert(completed(&g.p, Q_COAST) && g.p.xp == xp + 100 && canWear(&g.p, BEACH_COAT) && valid(&g.p));
}
void lookingWalk(void) {
    blowShell(BEACH_SHELL, true, NULL);
    trailTo(-4, 3);
    trailTo(-12, 8);
    through(CAVE_MOUTH, TIDE_CAVES);
    pastSpouts(1.2f, -8.4f, -3);
    pastSpouts(-1.4f, .6f, 6);
    trailTo(2, 9);
    travelTo(LOOK_GATE);
    look(11.4f, 9, .1f);
    signSays(LOOK_GATE, "never need to go in", "lookSign");
    assert(g.p.area == TIDE_CAVES && !(g.p.coast & ENTERED_LOOK));
    press(A);
    assert(g.p.area == LOOKING_ROOMS && (g.p.coast & ENTERED_LOOK));
    int health = g.p.hp;
    for (int i = 0; i < 300; i++) {
        cmd((Cmd){0});
        assert(g.p.hp >= health);
    }
    trailTo(0, -15);
    lookAt(0, 0, "lookLine");
    trailTo(0, -11);
    winAgainst(LOOK_FOES, "bottlerSkid", "bottlerProud");
    winAgainst(LOOK_FOES + 3, "glimmer", NULL);
    for (int n = LOOK_FOES; n < LOOKING_FOE; n++)
        if (g.enemy[n].hp > 0)
            winAgainst(n, NULL, NULL);
    hears(SHELL_CHEST, "a lot of shells", NULL);
    hears(FRAME_CHEST, "a hat", NULL);
    hears(LOOK_LAMP, "jam jar", NULL);
    trailTo(0, -11);
    for (int n = LOOK_FOES; n < LOOKING_FOE; n++)
        if (g.enemy[n].hp > 0)
            winAgainst(n, NULL, NULL);
    int gold = g.p.gold;
    trailTo(5, -2);
    trailTo(5, 6);
    winAgainst(LOOKING_FOE, "tallMirror", "mirrorProud");
    assert((g.p.coast & BEAT_LOOKING) && g.p.gold == gold + 65);
    pauseSteps(60);
    trailTo(-1.4f, 13);
    lookAt(0, 17.6f, "calmMirror");
    hears(LAST_MIRROR, "hand mirror", NULL);
    assert(g.p.coast & HAND_MIRROR);
    trailTo(5, 6);
    trailTo(5, -2);
    trailTo(0, -11);
    through(LOOK_OUT, TIDE_CAVES);
    trailTo(2, 9);
    pastSpouts(-1.4f, 5.4f, 0);
    pastSpouts(1.2f, -3.6f, -9);
    through(CAVE_OUT, GLASS_COAST);
    resumeTrip();
    assert((g.p.coast | SEA_OUT) == COAST_BITS);
    puts("PASS a red sign, six reflections and one tall mirror who had never been told");
    press(SELECT);
    press(LEFT);
    assert(g.bookTab == FRIENDS);
    for (int i = 0; i < FRIEND_PAGES && g.row != FIRST_LODGER + ANDARNA_PET; i++)
        press(UP);
    assert(g.row == FIRST_LODGER + ANDARNA_PET && !metPet(&g.p, ANDARNA_PET));
    pauseSteps(16);
    mark("theBlueFlag");
    press(A);
    assert(g.page == PLAY && spotPin(&g) == ANDARNA && goal(&g)->site == ANDARNA);
    int beforeHello = g.p.xp;
    resumeTrip();
    assert(spotPin(&g) == ANDARNA && goal(&g)->site == ANDARNA && g.p.xp == beforeHello);
    approach(ANDARNA, 6, NULL);
    lookAt(sites[ANDARNA].x, sites[ANDARNA].z, "sunnyPerch");
    seek(ANDARNA, "dragonByTheSea");
    assert(g.target == ANDARNA && spotPin(&g) == ANDARNA && goal(&g)->site == ANDARNA);
    signSays(ANDARNA, "a dragon", "threeThings");
    assert(!g.pin && metPet(&g.p, ANDARNA_PET));
    resumeTrip();
    assert(spotPin(&g) < 0 && !g.p.followFriend);
    assert(metPet(&g.p, ANDARNA_PET) && !lessonsLearned(&g.p) && valid(&g.p));
    puts("PASS the blue flag, a first hello and a return to the same rock");
    const char *const picture[4] = {"learnStill", "learnBrave", "learnKind", "wiseRock"};
    int coins = g.p.gold;
    for (int n = 0; n <= ALL_LESSONS; n++) {
        assert(lessonsLearned(&g.p) == n);
        press(SELECT);
        press(LEFT);
        for (int i = 0; i < FRIEND_PAGES && g.row != FIRST_LODGER + ANDARNA_PET; i++)
            press(UP);
        press(START);
        assert(g.page == BOOK && g.hint == 1 && g.row == FIRST_LODGER + ANDARNA_PET);
        mark(picture[n]);
        press(B);
        press(B);
        assert(g.page == PLAY && nearest(&g) == ANDARNA);
        if (!n)
            pauseSteps(316);
        else if (n == 1)
            for (int jump = 0; jump < 3; jump++) {
                press(Y);
                pauseSteps(80);
            }
        else if (n == 2) {
            if (!coins)
                signSays(ANDARNA, "a coin", NULL);
            signSays(ANDARNA, "KIND", "returnCoin");
            resumeTrip();
        }
    }
    assert(sideDone(&g.p, SIDE_SAGE) && g.p.gold == (coins ? coins + 1 : 2));
    puts("PASS the three lessons beside Andarna and the last page after Continue");
}
void coastOpens(void) {
    init(&g);
    assert(g.slotState[0] == SLOT_READY); // Asleep beside a gap that only used to be for looking through.
    press(A);
    Save old = g.p;
    assert(g.page == PLAY && g.p.area == PILLOW && !solid(PILLOW, g.p.x, g.p.z, .31f) && !old.coast && (old.deep & SANG_LOW));
    assert(hasPage(availableLeads(&old), Q_COAST) && journalRow(&old, Q_COAST) < 0);
    takeLead();
    stepOut();
    through(COAST_OUT, PILLOW);
    resumeTrip();
    resumeTrip();
    assert(g.p.coast == ENTERED_COAST && (g.p.deep | SAW_SEA) == (old.deep | SAW_SEA) && g.p.ember == old.ember && g.p.gold == old.gold &&
           g.p.xp == old.xp && g.p.inn == old.inn && g.p.court == old.court && g.p.choir == old.choir && g.p.outfit == old.outfit &&
           samePages(finishedStories(&g.p), finishedStories(&old)) && !memcmp(g.p.jobs, old.jobs, sizeof old.jobs));
    puts("PASS a finished 0.83 traveler climbs out into the sun and keeps every earlier record");
}

static Game t;
static const Save paddler = {.hp = 100, .area = GLASS_COAST, .z = -18, .gold = 60, .flags = ARMED, .weapon = SWORD,
                             .ember = EMBER_BITS & ~SEAM_TODAY, .deep = DEEP_BITS, .coast = ENTERED_COAST};
static void stand(Save p) {
    resume(&t, p);
    t.page = PLAY;
}
// Dayout, seed 1513, save 157. The shell is on dry sand, but its
// interaction circle also reaches the part that floods at high tide.
static void dryFeet(void) {
    Save p = paddler, disk;
    p.coast |= MET_MARRAM | SEA_OUT;
    p.x = .63277f;
    p.yaw = -2.6754f;
    for (int i = 0; i < 2; ++i) {
        p.z = i ? SHORE_Z : 2.0667f;
        stand(p);
        assert(nearest(&t) == BEACH_SHELL && valid(&t.p));
        for (int k = 0; k < 2; ++k) {
            step(&t, (Cmd){.hit = A, .held = A});
            assert(t.p.coast == p.coast && !t.tideTurn && t.page == PLAY && valid(&t.p));
            assert(t.notice && strstr(t.msg, "beach"));
            step(&t, (Cmd){0});
        }
        Save at = safeProfile(&t);
        assert(writeSave(0, &at) && load(0, &disk) > 0 && disk.coast == p.coast && disk.z == p.z);
    }
    // Return on the same low tide. Step clear of the post and try again.
    stand(disk);
    t.p.x = -.1f;
    t.p.z = 1.5f;
    assert(nearest(&t) == BEACH_SHELL && valid(&t.p));
    step(&t, (Cmd){.hit = A, .held = A});
    assert(!(t.p.coast & SEA_OUT) && t.tideTurn && t.save && valid(&t.p));
    Save beach = safeProfile(&t);
    assert(writeSave(0, &beach) && load(0, &disk) > 0 && disk.coast == beach.coast);
    puts("PASS wait for dry feet, repeat, reload and call the tide back");
}

static void paddling(void) {
    // Where it's dry, where it's never dry, and where it depends.
    assert(!seaAt(0, 0, .3f, false) && seaAt(0, 6, .3f, false) && !seaAt(0, 6, .3f, true) && seaAt(12, 14, .3f, true) &&
           !seaAt(0, ISLE_Z, .3f, false) && !seaAt(0, ISLE_Z, .3f, true));
    // Push at the water's edge from every side for a long time. Nobody ever gets in.
    int tries = 0;
    for (int out = 0; out < 2; out++)
        for (int isle = 0; isle < 2; isle++)
            for (int a = 0; a < 24; a++) {
                Save p = paddler;
                p.coast = ENTERED_COAST | MET_MARRAM | (out ? SEA_OUT : 0);
                p.x = isle ? 0 : -18 + 1.5f * a;
                p.z = isle ? 15.6f : -.5f;
                if (solid(GLASS_COAST, p.x, p.z, .32f))
                    continue;
                p.yaw = isle ? a * PI / 12 : .6f * sinf(a);
                assert(valid(&p));
                stand(p);
                for (int i = 0; i < 420; i++) {
                    step(&t, (Cmd){.z = 1, .held = SPRINT, .hit = i % 50 == 20 ? Y : i % 70 == 5 ? B : 0});
                    assert(!seaAt(t.p.x, t.p.z, 0, out) && valid(&t.p) && t.p.hp == 100);
                }
                tries++;
            }
    assert(tries > 60);
    // Blow it from either side, as often as you like, and there's always a way back.
    Save p = paddler;
    p.coast |= MET_MARRAM;
    stand(p);
    for (int i = 0; i < 9; i++) {
        coastVisit(&t, i % 2 ? ISLE_SHELL : BEACH_SHELL);
        assert(valid(&t.p) && ((t.p.coast & SEA_OUT) != 0) == (i % 2 == 0));
    }
    assert(coastVisit(&t, RAFT_OUT) && t.p.z < SHORE_Z); // Sitting on the sand
    coastVisit(&t, BEACH_SHELL);
    assert(!coastVisit(&t, RAFT_OUT) && t.p.z > CHANNEL_Z && valid(&t.p) && !solid(GLASS_COAST, t.p.x, t.p.z, .31f));
    coastVisit(&t, ISLE_SHELL);
    assert(coastVisit(&t, RAFT_HOME) && overWater(&t.p, &coastChapter(&t.p)->task)->site == ISLE_SHELL);
    coastVisit(&t, ISLE_SHELL);
    assert(!coastVisit(&t, RAFT_HOME) && t.p.z < SHORE_Z && valid(&t.p));
    // Both shells stand on ground that's dry whatever the sea is doing.
    for (int out = 0; out < 2; out++)
        assert(!seaAt(sites[BEACH_SHELL].x, sites[BEACH_SHELL].z, .35f, out) && !seaAt(sites[ISLE_SHELL].x, sites[ISLE_SHELL].z, .35f, out));
    // A blowhole never costs anything, and never leaves you inside a rock.
    for (int i = 0; i < SPOUTS; i++)
        for (int side = -1; side <= 1; side += 2) {
            p = paddler;
            p.coast = ENTERED_COAST | MET_MARRAM | ENTERED_CAVES | SEA_OUT;
            p.area = TIDE_CAVES;
            p.x = spouts[i].x;
            p.z = spouts[i].z + .4f * side;
            stand(p);
            int wet = 0;
            for (int n = 0; n < 2 * SPOUT_ROUND; n++) {
                float z = t.p.z;
                step(&t, (Cmd){0});
                wet += fabsf(t.p.z - z) > 1;
                assert(t.p.hp == 100 && t.page == PLAY && valid(&t.p) && !solid(TIDE_CAVES, t.p.x, t.p.z, .3f));
            }
            assert(wet == 1);
        }
    printf("PASS %d paddles, two shells, five blowholes and dry socks\n", tries);
}
// Everything on the beach can be walked up to, with the sea out and with it in.
void shoreline(FILE *grid) {
    if (!grid && getenv("CROWN_WALK_TABLE")) {
        grid = fopen("shore.tsv", "wx");
        assert(grid);
    }
    enum { W = 88, D = 96 };
    static bool seen[W * D];
    static int queue[W * D];
    for (int way = 0; way < 4; way++) {
        bool out = way & 1, isle = way & 2, found[SITES] = {0};
        int positions[SITES] = {0};
        int linkedLight = 0;
        Save p = paddler;
        p.coast = COAST_BITS & ~(out ? 0u : (unsigned)SEA_OUT);
        stand(p);
        memset(seen, 0, sizeof seen);
        int head = 0, tail = 0;
        queue[tail++] = (int)((isle ? 15 : -18) * 2 + D / 2) * W + W / 2;
        seen[queue[0]] = true;
        while (head < tail) {
            int q = queue[head++], step4[] = {1, -1, W, -W};
            t.p.x = (q % W - W / 2) * .5f;
            t.p.z = (q / W - D / 2) * .5f;
            int site = nearest(&t);
            if (site >= 0) {
                found[site] = true;
                if (grid)
                    positions[site]++;
            }
            // The ordinary walk stays unchanged. Recheck only the patch of beach
            // near the memory on a linked dawn, before the light has been read.
            int light = DAWN_LIGHT + 6;
            if (dist(t.p.x - sites[light].x, t.p.z - sites[light].z) < 2) {
                unsigned was = t.p.again;
                t.p.again = SECOND_DAWN;
                linkedLight += nearest(&t) == light;
                t.p.again = was;
            }
            for (int i = 0; i < 4; i++) {
                int n = q + step4[i];
                if (n < 0 || n >= W * D || seen[n] || abs(n % W - q % W) > 1)
                    continue;
                float x = (n % W - W / 2) * .5f, z = (n / W - D / 2) * .5f;
                if (solid(GLASS_COAST, x, z, .32f) || seaAt(x, z, .32f, out) || solid(GLASS_COAST, (x + t.p.x) * .5f, (z + t.p.z) * .5f, .32f))
                    continue;
                seen[n] = true;
                queue[tail++] = n;
            }
        }
        assert(isle || linkedLight >= 3);
        if (grid) {
            fprintf(grid, "Grid\t%d\t%d\t%d\n", GLASS_COAST, way, tail);
            for (int i = 0; i < SITES; i++)
                if (positions[i])
                    fprintf(grid, "Stand\t%d\t%d\t%d\t%d\n", GLASS_COAST, way, i, positions[i]);
            if (linkedLight)
                fprintf(grid, "Alternate\t%d\t%d\t%d\n", GLASS_COAST, way, DAWN_LIGHT + 6);
        }
        for (int i = COAST_OUT; i <= LONG_VIEW; i++)
            if (coastOpen(&t.p, i) && (sites[i].z > CHANNEL_Z) == isle && !found[i]) {
                fprintf(stderr, "%s cannot be reached, sea %s, %s\n", sites[i].name, out ? "out" : "in", isle ? "island" : "beach");
                abort();
            }
    }
    if (grid && grid != stdout)
        assert(!ferror(grid) && !fclose(grid));
    puts("PASS fifteen places on one beach, with wet feet and without");
}
static void mirrors(void) {
    int homes = 0;
    for (int s = 0; s < NOTCHES * NOTCHES * NOTCHES; s++) {
        int turn[SUN_MIRRORS] = {s % NOTCHES, s / NOTCHES % NOTCHES, s / (NOTCHES * NOTCHES)};
        Point way[SUN_MIRRORS + 3];
        int n = sunPath(turn, way, COUNT(way));
        bool home = sunHome(turn);
        assert(n >= 3 && n <= SUN_MIRRORS + 2);
        for (int i = 0; i < n; i++)
            assert(fabsf(way[i].x) <= places[OBSERVATORY].width && fabsf(way[i].z) <= places[OBSERVATORY].depth);
        assert(home == (way[n - 1].x == sunWindow.x && way[n - 1].z == sunWindow.z));
        homes += home;
        // The beam leaves the way the little arrow points.
        int last = n - 3;
        if (!home) {
            float a = atan2f(way[n - 1].x - way[n - 2].x, way[n - 1].z - way[n - 2].z);
            assert(fabsf(remainderf(a - sunAim(last, turn[last]), 2 * PI)) < .02f && turn[last] != sunNotch(last));
        }
    }
    assert(homes == 1);
    // One at a time, in any order, never more than seven turns each.
    Save p = paddler;
    p.area = OBSERVATORY;
    p.z = -6;
    p.coast = ENTERED_COAST | MET_MARRAM | ENTERED_CAVES | ALL_PIECES | SAW_OBSERVATORY;
    assert(valid(&p));
    for (int first = 0; first < SUN_MIRRORS; first++) {
        stand(p);
        assert(coastVisit(&t, SUN_STAND) && !t.sunlight.turn[0]);
        coastVisit(&t, STAR_WINDOW);
        assert(t.p.coast & WINDOW_WHOLE);
        for (int k = 0; k < SUN_MIRRORS; k++) {
            int i = (first + k) % SUN_MIRRORS;
            for (int n = 0; n < NOTCHES && t.sunlight.turn[i] != sunNotch(i); n++)
                coastVisit(&t, SUN_STAND + i);
        }
        if (!(t.p.coast & TURNED_SUN)) // It noticed at the last mirror, or you go round once more.
            for (int n = 0; n < NOTCHES; n++)
                coastVisit(&t, SUN_STAND);
        assert((t.p.coast & TURNED_SUN) && valid(&t.p) && coastVisit(&t, SUN_STAND + 1));
    }
    puts("PASS five hundred and twelve ways to point three mirrors, and one of them is a picture");
}
static bool fair(unsigned k) {
    bool ok = !k || (k & ENTERED_COAST);
    ok &= !(k & ALL_PIECES) || (k & MET_MARRAM);
    ok &= !(k & (PIECE_LAMP | READ_LOOK)) || (k & ENTERED_CAVES);
    ok &= !(k & WINDOW_WHOLE) || ((k & ALL_PIECES) == ALL_PIECES && (k & SAW_OBSERVATORY));
    ok &= !(k & TURNED_SUN) || (k & WINDOW_WHOLE);
    ok &= !(k & SAW_PICTURE) || (k & TURNED_SUN);
    ok &= !(k & TOLD_MARRAM) || (k & SAW_PICTURE);
    ok &= !(k & ENTERED_LOOK) || (k & READ_LOOK);
    ok &= !(k >> 15 & 255) || (k & ENTERED_LOOK);
    for (int i = 0; i < 3; i++)
        ok &= !(k & (unsigned)BEAT_BOTTLER << i) || (k & (unsigned)SAW_BOTTLER << i);
    ok &= !(k & HAND_MIRROR) || (k & BEAT_LOOKING);
    return ok;
}
static void records(void) {
    Save p = paddler, disk;
    p.area = FIELD;
    int good = 0;
    for (unsigned story = 0; story < 8192; story++) // The story, the caves, and the shells
        for (int extra = 0; extra < 4; extra++) {
            p.coast = story | (extra & 1 ? READ_TIDEMARKS | SEA_OUT : 0) | (extra & 2 ? SAW_KINGS_REST | MET_BOOM : 0);
            assert(validCoast(&p) == fair(p.coast));
            good += validCoast(&p);
        }
    for (unsigned look = 0; look < 4096; look++) {
        p.coast = ENTERED_COAST | look << 12;
        assert(validCoast(&p) == fair(p.coast));
        good += validCoast(&p);
    }
    assert(good > 300);
    p.coast = COAST_BITS + 1u;
    assert(!valid(&p));
    for (int area = GLASS_COAST; area <= LOOKING_ROOMS; area++) {
        p = paddler;
        p.area = area;
        p.z = area == TIDE_CAVES ? -10 : area == OBSERVATORY ? -6 : -16;
        p.coast = COAST_BITS;
        assert(valid(&p) && writeSave(0, &p) && load(0, &disk) == 1 && disk.coast == COAST_BITS && disk.area == area);
        p.coast &= ~(unsigned)SEA_OUT; // Nobody can be in the caves with the tide in.
        assert(valid(&p) == (area == GLASS_COAST || area == OBSERVATORY));
        p.coast = COAST_BITS;
        p.deep &= ~(SANG_LOW | TOLD_NOD | SAW_SEA);
        assert(!valid(&p));
        p.deep = DEEP_BITS;
        p.coast = 0;
        assert(!valid(&p));
        p.coast = ENTERED_COAST;
        assert(valid(&p) == (area == GLASS_COAST));
    }
    p = paddler; // Or asleep in the sea.
    p.z = 6;
    assert(!valid(&p));
    p.coast |= SEA_OUT;
    assert(valid(&p));
    printf("PASS %d fair records of one beach, and none of the others\n", good);
}
static void guidance(void) {
    static const unsigned order[] = {ENTERED_COAST, MET_MARRAM, PIECE_HAMMER, PIECE_WING, PIECE_RIVER, ENTERED_CAVES, PIECE_LAMP, PIECE_GLASS,
                                     SAW_OBSERVATORY, WINDOW_WHOLE, TURNED_SUN, SAW_PICTURE, TOLD_MARRAM};
    unsigned k = 0;
    int asked = 0;
    for (int i = 0; i <= COUNT(order); i++) {
        for (int out = 0; k && out < 2; out++)
            for (int area = 0; area <= LOOKING_ROOMS; area++)
                for (int isle = 0; isle <= (area == GLASS_COAST); isle++) {
                    Save p = paddler;
                    p.coast = k | (out ? SEA_OUT : 0);
                    p.area = area;
                    p.tracked = Q_COAST;
                    p.z = isle ? 15.6f : area == GLASS_COAST ? -18 : -6;
                    if ((area < EMBERFALL && !outside(area)) || !valid(&p))
                        continue;
                    stand(p);
                    const Task *way = goal(&t);
                    assert(way && *hintFor(&t, Q_COAST));
                    if (area >= UNDERDEEP && way->site >= 0) {
                        const Site *s = sites + way->site;
                        assert(s->area == area && coastOpen(&t.p, way->site));
                        // Whatever it points to can be walked to from here without getting wet.
                        if (area == GLASS_COAST)
                            assert(isle == (s->z > CHANNEL_Z) && !seaAt(s->x, s->z, 0, out));
                    }
                    asked++;
                }
        if (i < COUNT(order))
            k |= order[i];
    }
    assert(asked > 90);
    Save p = paddler;
    p.coast = k;
    assert(validCoast(&p) && completed(&p, Q_COAST) && coastChapter(&p)->task.site < 0 && strlen(coastChapter(&p)->story) < 200);
    // The notice waits until there's a gap.
    p = paddler;
    p.area = FIELD;
    p.coast = 0;
    assert(valid(&p) && hasPage(availableLeads(&p), Q_COAST));
    p.deep &= ~(SANG_LOW | TOLD_NOD | SAW_SEA);
    assert(valid(&p) && !hasPage(availableLeads(&p), Q_COAST));
    // Every door from every room, with the tide wherever it needs to be.
    for (int from = PILLOW; from <= LOOKING_ROOMS; from++)
        for (int to = PILLOW; to <= LOOKING_ROOMS; to++) {
            if (from == UNLIT_ROOMS || to == UNLIT_ROOMS)
                continue;
            p = paddler;
            p.coast = COAST_BITS;
            p.area = from;
            p.z = from == GLASS_COAST ? -18 : -9;
            stand(p);
            int hops = 0;
            while (t.p.area != to && hops++ < 9) {
                const Task *way = overWater(&t.p, roadTo(t.p.area, to));
                assert(way && sites[way->site].area == t.p.area);
                t.p.x = sites[way->site].x; // Walked there
                t.p.z = sites[way->site].z;
                way->site < COAST_OUT ? deepVisit(&t, way->site) : coastVisit(&t, way->site);
                if (t.page != PLAY || !valid(&t.p) || solid(t.p.area, t.p.x, t.p.z, .31f) || seaStops(&t.p, t.p.x, t.p.z, .3f))
                    fprintf(stderr, "%d to %d by %s: page %d valid %d at %.2f %.2f in %d\n", from, to, sites[way->site].name, t.page, valid(&t.p), t.p.x, t.p.z, t.p.area);
                assert(t.page == PLAY && valid(&t.p) && !solid(t.p.area, t.p.x, t.p.z, .31f) && !seaStops(&t.p, t.p.x, t.p.z, .3f));
            }
            assert(t.p.area == to);
        }
    puts("PASS thirteen steps, two tides, and the needle never points into the sea");
}
static void patience(void) {
    Save p = paddler;
    p.coast |= MET_MARRAM;
    p.x = sites[GULL_NEST].x;
    p.z = sites[GULL_NEST].z;
    stand(p);
    for (int i = 0; i < 6 * GULL_TICKS; i++)
        step(&t, (Cmd){.x = i % 60 < 8 ? 1 : i % 60 < 16 ? -1 : 0});
    assert(!(t.p.coast & PIECE_WING));
    int i = 0;
    while (!(t.p.coast & PIECE_WING) && ++i < 400)
        step(&t, (Cmd){0});
    assert(i >= GULL_TICKS - 60 && i < GULL_TICKS + 5 && valid(&t.p));
    // She doesn't care how old you are, and reading a page doesn't count as waiting.
    stand(p);
    t.page = BOOK;
    for (i = 0; i < 400; i++)
        step(&t, (Cmd){0});
    assert(!(t.p.coast & PIECE_WING));
    puts("PASS one gull, in her own time");
}
static void looking(void) {
    Save p = paddler;
    p.coast = ENTERED_COAST | ENTERED_CAVES | READ_LOOK | ENTERED_LOOK | SEA_OUT;
    p.area = LOOKING_ROOMS;
    assert(valid(&p));
    for (int mode = 0; mode < 3; mode++) {
        p.z = LOOK_LINE - 1.2f;
        stand(p);
        t.opt.mode = mode;
        for (int i = 0; i < 1800; i++) {
            t.tick++;
            combat(&t, (Cmd){0});
            for (int n = LOOK_FOES; n < LOOK_END; n++)
                assert(!hostile(&t, n) || t.enemy[n].z > LOOK_LINE);
        }
        assert(t.p.hp == 100);
        for (int n = LOOK_FOES; n < LOOK_END; n++) {
            int hp = t.enemy[n].hp;
            strike(&t, n, BOW, 60);
            assert(t.enemy[n].hp == hp);
        }
    }
    // A bottle goes clink. Whoever has popped out of it doesn't.
    p.z = -8;
    stand(p);
    Enemy *b = t.enemy + LOOK_FOES, *tall = t.enemy + LOOKING_FOE;
    strike(&t, LOOK_FOES, SWORD, 20);
    assert(b->hp == 46 - 5);
    b->state = RECOVER;
    b->wait = 40;
    strike(&t, LOOK_FOES, SWORD, 20);
    assert(b->hp == 46 - 5 - 25);
    t.opt.mode = 0; // Every blow at its plain strength
    int hp = tall->hp;
    strike(&t, LOOKING_FOE, SWORD, 20);
    assert(tall->hp == hp - 5);
    tall->stun = 30;
    strike(&t, LOOKING_FOE, SWORD, 20);
    assert(tall->hp == hp - 30);
    hp = t.enemy[LOOK_FOES + 3].hp;
    strike(&t, LOOK_FOES + 3, SWORD, 10);
    assert(t.enemy[LOOK_FOES + 3].hp == hp - 10);
    // Swing, light, wave, and round again.
    static const int moods[] = {0, BLOTS, 2, 0, BLOTS, 2};
    for (int i = 0; i < COUNT(moods); i++) {
        tall->attacks = i;
        lookingMood(&t, LOOKING_FOE, 3);
        assert(moods[i] == 2 ? tall->pulse && !tall->move : !tall->pulse && tall->move == moods[i]);
    }
    // The little hand mirror makes a well-timed shield count for more, everywhere.
    for (int with = 0; with < 2; with++) {
        p.coast = with ? COAST_BITS : ENTERED_COAST | ENTERED_CAVES | READ_LOOK | ENTERED_LOOK | SEA_OUT;
        stand(p);
        t.shield = true;
        t.fight.parry = 5;
        t.invul = 0;
        t.p.x = 0, t.p.z = -10;
        hurt(&t, LOOK_FOES, false);
        assert(t.enemy[LOOK_FOES].stun == (with ? 84 : 60) && t.p.hp == 100);
    }
    // Losing costs nothing. Winning ends it for good.
    p.coast = ENTERED_COAST | ENTERED_CAVES | READ_LOOK | ENTERED_LOOK | SEA_OUT | SAW_LOOKING;
    p.gold = 77;
    stand(p);
    t.p.hp = 0;
    assert(!combat(&t, (Cmd){0}) && t.p.area == LOOKING_ROOMS && t.p.z < LOOK_LINE && t.p.hp == 100 && t.p.gold == 77);
    p.z = 9;
    stand(p);
    tall->stun = 30;
    strike(&t, LOOKING_FOE, SWORD, 900);
    assert((t.p.coast & BEAT_LOOKING) && t.p.gold == 142 && valid(&t.p));
    Save won = t.p;
    stand(won);
    assert(!hostile(&t, LOOKING_FOE) && hostile(&t, LOOK_FOES) && coastOpen(&t.p, LAST_MIRROR));
    // The beach, the caves and the observatory are never dangerous.
    for (int area = GLASS_COAST; area <= OBSERVATORY; area++) {
        won.area = area;
        assert(!inDanger(&won) && !signedDanger(area));
        for (int n = 0; n < ENCOUNTERS; n++)
            assert(encounters[n].area != area);
    }
    won.area = LOOKING_ROOMS;
    stand(won);
    while (changeStock(&t.p, SKY_GLASS, 1))
        ;
    while (changeStock(&t.p, NECTAR, 1))
        ;
    int gold = t.p.gold;
    coastVisit(&t, SHELL_CHEST);
    coastVisit(&t, FRAME_CHEST);
    assert(!(t.p.coast & (SHELL_HOARD | FRAME_HOARD)) && t.p.gold == gold);
    puts("PASS a gold line, two sorts of glass, one compliment and a free second try");
}
// Whoever charges has to be able to finish, wherever they live.
static void charges(void) {
    int runners = 0;
    for (int n = BRIAR_FOES; n < LOOK_END; n++) {
        if (!is(encounters[n].kind, CHARGER))
            continue;
        Save p = paddler;
        p.briar = 0;
        p.wild = 0;
        p.area = encounters[n].area;
        p.x = encounters[n].x;
        p.z = encounters[n].z + 3;
        p.coast = ENTERED_COAST | ENTERED_CAVES | READ_LOOK | ENTERED_LOOK | SEA_OUT;
        stand(p);
        Enemy *e = t.enemy + n;
        if (!hostile(&t, n))
            continue;
        e->drive = 20;
        e->aim = PI;
        float x = e->x, z = e->z;
        for (int i = 0; i < 40 && e->drive; i++) {
            t.tick++;
            combat(&t, (Cmd){0});
        }
        assert(!e->drive && dist(e->x - x, e->z - z) > .1f);
        runners++;
    }
    assert(runners >= 5);
    printf("PASS %d who charge, and all of them get where they're going\n", runners);
}
static void ledgers(void) {
    int seen = 0;
    Save p = paddler;
    p.area = FIELD;
    for (p.sunrises = 0; p.sunrises < 16; p.sunrises++)
        for (int slot = 0; slot < JOB_SLOTS; slot++)
            assert(!coastJob(offeredJob(&p, slot)));
    p.coast = COAST_BITS;
    for (p.sunrises = 0; p.sunrises < 32; p.sunrises++)
        for (int slot = 0; slot < JOB_SLOTS; slot++)
            if (coastJob(offeredJob(&p, slot)))
                seen |= 1 << (offeredJob(&p, slot) - FLASK_SOUP);
    assert(seen == 7);
    for (int id = FLASK_SOUP; id < CORNER_BUNS; id++) {
        const Job *j = jobAt(id);
        for (int i = 0; j->kind != GATHER && i < j->count; i++) // On the beach, where it's always dry
            assert(!solid(j->where[i], j->stop[i].x, j->stop[i].z, .35f) && (j->where[i] != GLASS_COAST || j->stop[i].z < SHORE_Z - .4f));
    }
    // On an errand on the island, the raft still comes first.
    p.area = GLASS_COAST;
    p.coast = COAST_BITS & ~(unsigned)SEA_OUT;
    p.x = 0, p.z = 15.6f;
    static const Task somewhere = {0, JOB_TARGET, ""};
    assert(valid(&p) && overWater(&p, &somewhere)->site == RAFT_HOME);
    puts("PASS three slips with sand in the envelope");
}
void coastChecks(void) {
    dryFeet();
    paddling();
    shoreline(NULL);
    mirrors();
    records();
    guidance();
    patience();
    looking();
    charges();
    ledgers();
}
