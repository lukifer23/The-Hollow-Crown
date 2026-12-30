#include "pilot.h"
#include "friends.h"

static void friends(void) {
    press(SELECT);
    press(LEFT);
    assert(g.page == BOOK && g.bookTab == FRIENDS);
}

static void feed(void) {
    for (int i = 1; i <= 5; i++) {
        press(X);
        assert(bond(&g.p, g.row) == i && g.respond);
    }
    int n = stock(&g.p, g.row == HARE ? STARBLOOM : TROUT);
    press(X);
    assert(bond(&g.p, g.row) == 5 && stock(&g.p, g.row == HARE ? STARBLOOM : TROUT) == n);
}

static void shellSong(void) {
    Save egg = {.hp = 100, .area = VAULT, .x = 0, .z = 8.6f, .puzzle = 3, .flags = BOSS | OPEN};
    resume(&g, egg);
    use(NEST);
    press(A);
    press(A);
    assert(g.page == PLAY && following(&g.p, BELLWING));
    int xp = g.p.xp;
    use(NEST);
    assert(strstr(g.msg, "Cinder sings"));
    friends();
    assert(g.row == BELLWING);
    press(A);
    press(B);
    int slot = g.slot;
    assert(!following(&g.p, BELLWING));
    use(NEST);
    assert(strstr(g.msg, "village bell"));
    press(START);
    press(UP);
    press(A);
    assert(g.page == TITLE);
    init(&g);
    for (int i = 0; i < slot; i++)
        press(DOWN);
    press(A);
    assert(g.page == PLAY && g.p.area == VAULT && !following(&g.p, BELLWING));
    use(NEST);
    assert(strstr(g.msg, "village bell"));
    friends();
    press(A);
    press(B);
    use(NEST);
    assert(following(&g.p, BELLWING) && strstr(g.msg, "Cinder sings") && g.p.xp == xp);
    Save traveler = g.p;
    const int melody[] = {TONE_LOW, TONE_MIDDLE, TONE_TOP, TONE_HIGH, TONE_MIDDLE, TONE_LOW};
    for (int pass = 0; pass < 4; ++pass) {
        if (pass == 1)
            traveler.histories = 2;
        if (pass == 2) {
            traveler.histories = 3;
            traveler.tales = SCORE;
            traveler.drakeName = 321272406;
        }
        if (pass == 3) {
            traveler.tales |= PIPES;
            traveler.melody = VERSES;
        }
        assert(valid(&traveler));
        resume(&g, traveler);
        press(A);
        assert(g.page == TALK && g.dialog == NEST);
        assert(strstr(g.msg, pass == 3   ? "Pip"
                             : pass == 2 ? "Una"
                             : pass == 1 ? "chart"
                                         : "hollow"));
        assert(strstr(g.msg, pass >= 2 ? "Zzzzzz" : "Cinder"));
        int heard = 0, pausedAt = g.p.clock;
        for (int i = 0; i < 220; ++i) {
            cmd((Cmd){0});
            if (g.sound >= TONE_LOW && g.sound <= TONE_TOP) {
                assert(heard < 6 && (int)g.sound == melody[heard]);
                ++heard;
            }
        }
        assert(heard == (pass == 3 ? 6 : 3) && g.p.xp == xp);
        assert(g.p.melody == traveler.melody && g.p.clock == pausedAt);
        press(B);
    }
    puts("PASS empty shell after rest and reload, nickname, chart and both verses at the nest");
}

static void liftTheLatch(void) {
    for (int resting = 0; resting <= 1; resting++)
        for (int named = 0; named <= 1; named++)
            for (int herbs = 0; herbs <= 2; herbs++) {
                Save p = {.flags = FAVOR | REED, .tracked = Q_LAMP, .x = -20, .z = 19, .hp = 100,
                          .resting = resting, .rabbitName = named ? 321272406 : 0, .herbs = herbs};
                assert(valid(&p));
                resume(&g, p);
                interact(&g, LANTERN);
                assert(g.page == TALK && g.dialog == LANTERN && g.p.resting == resting && g.p.rabbitName == p.rabbitName);
                if (herbs < 2) {
                    assert(!(g.p.flags & BEACON) && g.p.herbs == herbs && !g.p.xp);
                    assert(strstr(g.msg, herbs ? "One more starbloom" : "two starblooms"));
                    assert(!!strstr(g.msg, "your thumb") == resting);
                    assert(!!strstr(g.msg, "Reed lifts") == (!resting && !named));
                    assert(!!strstr(g.msg, "Zzzzzz lifts") == (!resting && named));
                } else {
                    assert(g.p.flags & BEACON && !g.p.herbs && g.p.xp == 40 && g.p.gold == 18);
                    resume(&g, safeProfile(&g));
                    interact(&g, LANTERN);
                    assert(strstr(g.msg, "shines again") && g.p.xp == 40 && g.p.gold == 18);
                }
            }
}

void friendsChecks(void) {
    liftTheLatch();
    shellSong();
    char text[7];
    nameText(321272406, text);
    assert(!strcmp(text, "Zzzzzz"));
    nameText(0, text);
    assert(!*text);
    Save both = {.x = 0,
                 .z = -3.5f,
                 .hp = 30,
                 .flags = ARMED | REED | HATCH | BOSS | COMPANION | WOOD,
                 .weapon = SWORD,
                 .puzzle = 3,
                 .herbs = 6,
                 .fish = 6};
    resume(&g, both);
    for (int i = 0; i < 274; ++i) {
        cmd((Cmd){0});
        if (i == 114)
            assert(g.party.pet[HARE].settled == 1);
        if (i == 53 || i == 206)
            assert(g.party.pet[HARE].settled == 0);
    }
    const Buddy *drake = g.party.pet + BELLWING;
    const Buddy *hare = g.party.pet + HARE;
    assert(drake->active && hare->active && drake->settled == 1);
    assert(fabsf(remainderf(atan2f(hare->x - drake->x, hare->z - drake->z) - drake->yaw, 2 * PI)) <
           .01f);
    for (int i = 0; i < 24; i++)
        cmd((Cmd){.z = -1});
    assert(drake->settled == 0 && !drake->still);
    resume(&g, both);
    friends();
    assert(g.row == HARE);
    feed();
    press(Y);
    assert(g.page == NAMING);
    press(UP);
    press(LEFT);
    press(LEFT);
    for (int i = 0; i < 8; i++)
        press(A);
    assert(g.nickname == 321272406);
    press(X);
    press(Y);
    nameText(g.p.rabbitName, text);
    assert(g.page == BOOK && !strcmp(text, "Zzzzz"));
    press(A);
    assert(!following(&g.p, HARE));
    press(DOWN);
    feed();
    press(Y);
    press(A);
    press(RIGHT);
    press(A);
    press(Y);
    nameText(g.p.drakeName, text);
    assert(!strcmp(text, "Ab"));
    press(B);
    Save saved;
    assert(load(g.slot, &saved) == SLOT_READY && saved.herbs == 1 && saved.fish == 1 &&
           saved.rabbitBond == 5 && saved.drakeBond == 5 && saved.resting == 1 &&
           saved.rabbitName == g.p.rabbitName && saved.drakeName == g.p.drakeName);
    resume(&g, saved);
    friends();
    press(A);
    press(B);
    assert(following(&g.p, HARE) && following(&g.p, BELLWING));
    g.mana = g.energy = 0;
    cmd((Cmd){0});
    assert(g.energy > .38f && g.mana > .22f);
    go(0, 20);
    go(0, 30);
    go(-4, 33);
    go(0, 33);
    go(0, 20);
    // Avoid cutting across the river, and regain the traveler after
    // winding through houses and running against the town wall.
    for (int i = 0; i < 3700; i++) {
        cmd((Cmd){.z = .96f, .turn = .28f * sinf(i * .002f), .held = SPRINT});
        for (int k = 0; k < PETS; k++) {
            Buddy b = g.party.pet[k];
            assert(isfinite(b.bank) && fabsf(b.bank) < .54f && b.settled >= 0 && b.settled <= 1);
            assert(b.active && isfinite(b.yaw) && !solid(FIELD, b.x, b.z, .171f));
            assert(dist(g.p.x - b.x, g.p.z - b.z) < 10.84f);
        }
    }
    both.flags &= ~COMPANION;
    resume(&g, both);
    assert(watchesTown(&g.p) && !following(&g.p, BELLWING));
    friends();
    press(DOWN);
    press(A);
    feed();
    press(B);
    assert(watchesTown(&g.p) && !following(&g.p, BELLWING));
    for (int i = 0; i < 60; i++)
        cmd((Cmd){0});
    assert(g.p.hp == 37);
    resume(&g, (Save){.hp = 100, .z = -3.5f});
    friends();
    press(A);
    assert(g.page == PLAY && g.p.tracked == 1);
    for (int pet = 0; pet < HOUSE_PETS; ++pet) {
        friends();
        for (int i = 0; i < FRIEND_PAGES && g.row != FIRST_LODGER + pet; ++i)
            press(DOWN);
        assert(g.row == FIRST_LODGER + pet);
        assert(!g.p.pets);
        press(A);
        assert(g.page == PLAY && g.p.tracked == Q_BELL && !g.pin && goal(&g)->site == KEEPER);
    }
    puts("PASS pet nicknames, treats, rest, movement, magic and bell healing");
}

void lampWalk(void) {
    init(&g);
    press(A);
    press(A);
    friends();
    mark("empty");
    press(DOWN);
    press(DOWN);
    assert(g.row == FIRST_LODGER + STELLUM_PET);
    mark("aFeatherFirst");
    press(DOWN);
    assert(g.row == FIRST_LODGER + CLAUDE_PET);
    mark("aBrushFirst");
    press(DOWN);
    assert(g.row == FIRST_LODGER + SASHA_PET);
    mark("aHouseFirst");
    press(A);
    assert(g.page == PLAY && g.p.followFriend == SASHA_PET + 1 && g.p.tracked == Q_BELL);
    resumeTrip();
    assert(g.p.followFriend == SASHA_PET + 1 && goal(&g)->site == KEEPER);
    friends();
    press(UP);
    press(UP);
    assert(g.bookTab == FRIENDS && g.row == FIRST_LODGER + ANDARNA_PET && !g.p.pets);
    pauseSteps(16);
    mark("coastRoadClosed");
    press(A);
    assert(g.page == PLAY && g.p.tracked == Q_KNOCK && !g.pin && hasLead(&g.p, Q_KNOCK));
    resumeTrip();
    assert(!g.p.coast && !g.p.pets && !g.p.xp && g.p.tracked == Q_KNOCK);
    assert(g.p.followFriend == ANDARNA_PET + 1);
    press(START);
    press(SHOT);
    assert(g.page == MY_TRIP);
    mark("onMyWayToAndarna");
    press(B);
    press(B);
    friends();
    pauseSteps(16);
    mark("whoIsReed");
    press(A);
    assert(g.page == PLAY && g.p.tracked == Q_LAMP && goal(&g)->site == -3);
    assert(!g.p.followFriend);
    go(4, -18);
    use(HERB1);
    go(0, -6);
    go(-6, -4);
    use(HERB2);
    friends();
    mark("oneForLen");
    press(A);
    assert(goal(&g)->site == SHEPHERD);
    go(0, -4);
    go(0, 19);
    go(-2.2, 19);
    use(SHEPHERD);
    friends();
    mark("sameBank");
    press(A);
    assert(goal(&g)->site == BURROW);
    look(-10, 21, .128f);
    mark("longEars");
    go(-7.93f, 20.812f);
    mark("collar");
    use(BURROW);
    assert(following(&g.p, HARE));
    friends();
    press(X);
    mark("reed");
    assert(g.p.rabbitBond == 1);
    press(Y);
    press(LEFT);
    press(UP);
    press(LEFT);
    press(LEFT);
    press(A);
    press(DOWN);
    press(RIGHT);
    press(RIGHT);
    press(A);
    press(LEFT);
    press(LEFT);
    press(DOWN);
    press(A);
    press(Y);
    assert(g.p.rabbitName != 0);
    mark("named");
    Save reading = g.p;
    int elapsed = g.travels.ticks + 8;
    press(START);
    assert(g.page == BOOK && g.hint == 1 && g.row == HARE);
    mark("reedNotes");
    press(X);
    press(A);
    press(B);
    reading.travels[LEDGER_SECONDS] += elapsed / 60;
    assert(g.travels.ticks == elapsed % 60);
    assert(g.page == BOOK && !g.hint && !memcmp(&reading, &g.p, sizeof reading));
    // Ask a friend to rest before we own a home. Call them back
    // without spending a bloom needed for the lamp.
    press(A);
    assert(friendPlace(&g.p, HARE) == PET_AT_BURROW && beforeTreat(&g.p, HARE));
    pauseSteps(12);
    mark("backAtBurrow");
    press(X);
    assert(g.p.herbs == reading.herbs && g.p.rabbitBond == reading.rabbitBond);
    press(A);
    assert(following(&g.p, HARE) && g.p.tracked == reading.tracked);
    press(B);
    go(-3.6, 21);
    go(0, 20);
    go(0, -8);
    go(3.7, -8);
    use(TRADER);
    press(DOWN);
    press(A);
    assert(g.p.herbs == 1 && g.p.gold == 7);
    press(B);
    go(0, -6);
    go(0, 20);
    go(-10, 21);
    go(-14, 17);
    use(HERB3);
    go(-19.63f, 19);
    look(-21, 19, .028f);
    use(LANTERN);
    mark("beacon");
    assert(g.p.flags & BEACON && g.p.gold == 25 && !g.p.weapon);
    press(START);
    press(UP);
    press(A);
    assert(g.page == TITLE);
    init(&g);
    press(A);
    assert(g.page == PLAY && g.p.flags & BEACON && g.p.rabbitName && g.p.rabbitBond == 1 &&
           g.party.pet[HARE].active);
}
