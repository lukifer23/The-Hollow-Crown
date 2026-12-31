#ifdef NDEBUG
#undef NDEBUG
#endif
#include "game.h"
#include <assert.h>

// Exercise the menus through simulation commands, also on ARM.
static void tap(Game *g, unsigned button) {
    step(g, (Cmd){.hit = button, .held = button});
    step(g, (Cmd){0});
}

static void chooseQuest(void) {
    Game v = {0};
    resume(&v,(Save){.hp=100,.flags=ARMED,.weapon=BOW,.z=-2,.x=-2});
    v.pin=nlandmarks+1+SHEPHERD;
    tap(&v, START);
    tap(&v, DOWN);
    int paused=v.p.clock, pin=v.pin;
    int saved = v.save;
    tap(&v, SHOT);
    assert(v.page == MY_TRIP && v.row == 1);
    TripNote n;
    tripNote(&v, false, &n);
    assert(strstr(n.title, "Len") && strstr(n.body, questTitle(Q_BELL)) &&
           !strcmp(n.step, mapGoal(&v)) && !*n.party);
    step(&v, (Cmd){.held = SHOT | Y, .hit = Y});
    for (int j = 0; j < 50; j++)
        step(&v, (Cmd){.held = SHOT | Y});
    assert(v.page == TRIP_CLUE);
    tap(&v, B | A | X);
    assert(v.page == PAUSE && v.row == 1 && v.pin == pin && v.p.clock == paused &&
           v.save == saved && !v.p.tracked);
    tap(&v, Y);
    assert(v.page == RECAP && v.row == 0 && recapCount(&v.p) == 1);
    assert(!strstr(storyCard(&v.p,0).memory, "Orrin"));
    tap(&v, LEFT);
    tap(&v, X);
    assert(!v.row && v.page == RECAP);
    tap(&v, B);
    assert(v.page == PAUSE && v.row == 1 && v.pin == pin && v.p.clock == paused);
    tap(&v, X);
    assert(v.page==CONTENTS && v.index.cursor==0 && !v.index.totals[LIST_DONE]);
    tap(&v, DOWN);
    tap(&v, B);
    assert(v.page==PAUSE && v.row==1 && v.pin==pin && v.p.clock==paused);
    tap(&v, X);
    tap(&v, DOWN);
    tap(&v, Y);
    assert(v.page==BOOK && v.row==Q_LAMP && v.hint && v.pin==pin && v.p.tracked==Q_BELL);
    tap(&v, SHOT);
    tap(&v, R);
    tap(&v, A);
    assert(v.row==Q_LAMP && !v.hint && v.pin==pin && v.p.clock==paused);
    // Browse an open lead with a different quest and a person pinned.
    // Holding A must not clear the pin on the next frame of the map.
    for (int i = 0; i < 2; i++) {
        unsigned buttons = i ? A | X : A;
        int saved = v.save;
        step(&v, (Cmd){.hit = buttons, .held = buttons});
        step(&v, (Cmd){.held = buttons});
        step(&v, (Cmd){0});
        assert(v.page == MAP && v.pin == pin && v.p.tracked == Q_BELL && v.save == saved);
        assert(strstr(mapAction(&v), "Clear pin"));
        tap(&v, START);
        assert(v.page == FAR_MAP && v.pin == pin);
        tap(&v, B);
        assert(v.page == MAP);
        tap(&v, B);
        assert(v.page == BOOK && v.row == Q_LAMP && !v.mapChapter && v.p.clock == paused);
        assert(v.pin == pin && v.p.tracked == Q_BELL && v.save == saved);
    }
    tap(&v, SHOT);
    tap(&v, X);
    assert(v.page==PLAY && v.p.tracked==Q_LAMP && !v.pin && v.save);
    assert(v.p.hp==100 && !v.fight.conflict && !v.attack);
    v.pin=-1;
    assert(!strcmp(mapGoal(&v),waymarks[0].name));
    assert(strstr(mapAction(&v),"Clear pin"));
    tap(&v,SELECT);
    tap(&v,SHOT);
    tap(&v,UP);
    tap(&v,SELECT);
    assert(v.page==PLAY && v.p.tracked==Q_LAMP && v.pin==-1);
    puts("PASS reading, hints, pin and pause restored, explicit follow without a stray attack");
}

// Row zero is you. In the sky A steers to the selected perch instead.
static void clearLocalMap(void) {
    static Game v;
    int kept = 0;
    for (int area = 0; area < AREAS; ++area) {
        if (area == KITE_SEA)
            continue;
        v = (Game){.p = {.area = area, .hp = 100, .tracked = Q_LAMP},
                   .pin = PERSONAL - HOME_BELL, .page = BOOK, .row = Q_BELL};
        journalInput(&v, (Cmd){.hit = A});
        assert(v.page == MAP && !v.row && v.pin == PERSONAL - HOME_BELL);
        journalInput(&v, (Cmd){.hit = A});
        if (v.pin || v.page != PLAY || v.p.tracked != Q_LAMP || !v.save) {
            if (!kept)
                fprintf(stderr, "First local map that kept the pin: %s\n", places[area].name);
            ++kept;
        }
    }
    if (kept)
        fprintf(stderr, "%d maps did not release the pin\n", kept);
    assert(!kept);
}
static void directionChoices(void) {
    Game v = {0};
    Save plain = {.hp = 100, .x = -2, .z = -2};
    const int src[] = {MY_TRIP, TRIP_CLUE, TRIP_STEP, OPTIONS};
    for (int type = 0; type < GUIDE_CHOICES; ++type) {
        plain.guideChoice = type;
        resume(&v, plain);
        v.save = 0;
        v.row = 1;
        v.opt.mode = 1;
        v.opt.assist = 0;
        v.opt.guide = !type;
        Settings old = v.opt;
        v.page = src[type % COUNT(src)];
        int from = v.page;
        unsigned enter = from == OPTIONS ? Y : SHOT;
        assert(storyGuide(&v) == (type != GUIDE_EXPLORER));
        assert(steadyTrail(&v) == (type >= GUIDE_PATHFINDER));
        tap(&v, enter);
        assert(v.page == MY_GUIDE && v.guideRow == type);
        tap(&v, UP);
        assert(v.guideRow == (type + GUIDE_CHOICES - 1) % GUIDE_CHOICES);
        tap(&v, A | B);
        assert(v.page == from && v.row == 1 && v.p.guideChoice == (unsigned)type && !v.save);
        tap(&v, enter);
        tap(&v, A);
        assert(v.page == from && !v.save);
        tap(&v, enter);
        tap(&v, DOWN);
        tap(&v, A);
        assert(v.page == from && v.row == 1 && v.save &&
               v.p.guideChoice == (unsigned)(type + 1) % GUIDE_CHOICES);
        assert(!memcmp(&old, &v.opt, sizeof old));
        assert(!v.p.xp && !v.p.gold && !v.pin && v.p.tracked == Q_BELL);
    }
    v.p.guideChoice = GUIDE_EXPLORER;
    assert(!showNeedle(&v));
    pinDirection(&v, PERSONAL - HOME_BELL);
    assert(showNeedle(&v));
    pinDirection(&v, 0);
    assert(!showNeedle(&v));
    lightTheWay(&v);
    assert(showNeedle(&v) && !steadyTrail(&v));
    v.p.guideChoice = GUIDE_CHOICES;
    assert(!valid(&v.p));
    v.page = OPTIONS;
    v.shelf.settings = true;
    tap(&v, Y);
    assert(v.page == OPTIONS);
    puts("PASS directions belong to one traveler, previews, cancel, manual pins and shared default");
}

// Trace the narrow turn between the kitchen garden and the front wall.
// Steering, aiming and the option to look away belong to the traveler.
static void toTheDoor(void) {
    int pin = 0;
    for (int i = 0; i < nlandmarks; ++i)
        if (landmarks[i].site == COTTAGE)
            pin = i + 1;
    assert(pin);
    const Site *door = sites + COTTAGE;
    for (int sign = -1; sign <= 1; sign += 2) {
        Game u = {.opt = {.assist = 1}, .target = GARDEN, .pin = pin, .pitch = .2f};
        u.p = (Save){.area = FIELD, .hp = 100};
        for (int tick = 0; tick <= 82; ++tick) {
            // Come down the side, round the corner, walk along the step.
            float corner = clamp((tick - 20) / 24.f, 0, 1);
            float step = clamp((tick - 48) / 34.f, 0, 1);
            float across = 5.3f - .008f * tick - .7f * corner - 3.02f * step;
            u.p.x = door->x - sign * across;
            u.p.z = door->z + 3.9f - fminf(3.31f, .069f * tick) - .86f * step;
            u.p.yaw = sign * (3.033f - .33f * corner - .324f * clamp((tick - 48) / 14.f, 0, 1));
            if (across <= 2.1f)
                u.target = COTTAGE;
            if (across < 1.3f)
                u.pin = 0;
            float last = u.view.orbit, yaw = u.p.yaw;
            updateCamera(&u, !tick);
            assert(u.p.yaw == yaw && u.pitch == .2f);
            if (tick)
                assert(fabsf(u.view.orbit - last) <= .0291f);
            assert(u.view.arm > 3.9f);
        }
        for (int t = 0; t < 120; t++)
            updateCamera(&u, false);
        assert(!u.pin && sign * u.view.orbit > .9f && u.view.arm > 3.9f);
        u.p.yaw = -u.p.yaw;
        for (int t = 0; t < 135; t++)
            updateCamera(&u, false);
        assert(!u.view.orbit);
        u.p.yaw = -u.p.yaw;
        u.pin = pin;
        updateCamera(&u, true);
        assert(sign * u.view.orbit > .9f);
        u.opt.steady = 1;
        updateCamera(&u, true);
        assert(!u.view.orbit);
        u.opt.firstPerson = 1;
        u.opt.steady = 0;
        updateCamera(&u, true);
        assert(!u.view.orbit && !u.view.arm);
        u.opt.firstPerson = 0;
        u.opt.assist = 0;
        updateCamera(&u, true);
        assert(!u.view.orbit);
        u.opt.assist = 1;
        u.pin = 0;
        updateCamera(&u, true);
        assert(!u.view.orbit);
    }
    puts("PASS both turns at the cottage, reading at the door, looking away and manual camera");
}

// Request directions after finishing the bell. Looking and canceling
// must not put lights back on an Explorer's road. Asking explicitly should.
static void askForExit(void) {
    assert(!lightsAlong(2.70f) && lightsAlong(2.75f) == 1);
    for (int guide = 0; guide < GUIDE_CHOICES; ++guide) {
        Save home = {.hp = 100, .puzzle = 3, .flags = BOSS | HATCH | PAID | DEED,
                     .area = HOME, .z = 2.6f, .guideChoice = guide};
        Game u = {0};
        assert(valid(&home));
        resume(&u, home);
        tap(&u, START);
        tap(&u, SHOT);
        tap(&u, Y);
        tap(&u, Y);
        TripNote step;
        nextFootstep(&u, &step);
        assert(u.page == TRIP_STEP && step.free && !u.pin && !u.next.lights);
        assert(strstr(step.body, "follow the lights") && strstr(step.body, sites[LEAVE].name));
        tap(&u, B);
        assert(u.page == PAUSE && !u.next.lights);
        tap(&u, SHOT);
        tap(&u, Y);
        tap(&u, Y);
        tap(&u, A);
        Point dots[24], bend;
        float length;
        assert(u.page == PLAY && u.next.lights && showNeedle(&u));
        assert(goal(&u)->site == LEAVE && guideTurn(&u, &bend, &length));
        assert(wayLights(&u, dots, COUNT(dots)) > 0);
        assert(!u.pin && u.p.guideChoice == (unsigned)guide);
        assert(u.p.tracked == Q_BELL && completed(&u.p, Q_BELL));
        Save kept = safeProfile(&u);
        resume(&u, kept);
        assert(!u.next.lights && u.p.guideChoice == (unsigned)guide);
        u.p.area = FIELD;
        u.p.z = -24;
        u.page = TRIP_STEP;
        nextFootstep(&u, &step);
        assert(step.free && !strstr(step.body, "follow the lights"));
        tap(&u, A);
        assert(u.page == PLAY && !u.next.lights && !u.pin && completed(&u.p, Q_BELL));
    }
    puts("PASS the last step out after a finished story, all guides, cancel, return and no new trail");
}

// Reading Orla's letter on the way out must not discharge an invitation
// to visit someone else. The same host should still own the next save.
static void outOfTheCottage(void) {
    Game v = {0};
    Save morning = {.area = HOME, .z = -2.62f, .hp = 100, .puzzle = 3,
                    .flags = BOSS | HATCH | PAID | DEED};
    assert(valid(&morning));
    resume(&v, morning);
    step(&v, (Cmd){0});
    assert(v.target == LEAVE);
    followSide(&v, SIDE_FISH, false);
    assert(spotPin(&v) == FATHOM && goal(&v)->site == LEAVE);
    tap(&v, A);
    assert(v.p.area == FIELD && v.p.tracked == Q_BELL && v.noticeRoute == SIDE_FISH + 1);
    Save kept = safeProfile(&v);
    assert(kept.followNotice == SIDE_FISH + 1 && valid(&kept));
    resume(&v, kept);
    assert(spotPin(&v) == FATHOM && goal(&v)->site == FATHOM);
    resume(&v, morning);
    tap(&v, A);
    assert(v.p.area == FIELD && v.p.tracked == Q_RIVER);
    morning.followFriend = SASHA_PET + 1;
    assert(valid(&morning));
    resume(&v, morning);
    tap(&v, A);
    TripNote note;
    tripNote(&v, false, &note);
    assert(v.p.tracked == Q_BELL && strstr(note.body, "Friends"));
    trackQuest(&v, Q_RIVER);
    assert(!v.p.followFriend && !safeProfile(&v).followFriend);
}

void journalChecks(void) {
    outOfTheCottage();
    toTheDoor();
    askForExit();
    chooseQuest();
    directionChoices();
    clearLocalMap();
    Game g = {0};
    Save p = {.hp = 20, .flags = ARMED, .weapon = BOW, .z = -2, .tea = 2, .herbs = 1};
    resume(&g, p);
    Point point;
    assert(waypoint(&g, &point) && point.x == sites[KEEPER].x);
    for (int i = 0; i < 12; i++)
        step(&g, (Cmd){0});
    assert(discovered(&g.p) == 1 && g.p.exploration == 5 && rank(&g.p, EXPLORING) == 1);
    assert(g.skillUp == EXPLORING && g.skillTimer && g.save);
    tap(&g, SELECT);
    tap(&g, DOWN);
    tap(&g, Y);
    assert(g.hint && g.p.tracked == 0 && g.page == BOOK);
    tap(&g, X);
    assert(g.p.tracked == 1 && g.page == PLAY && goal(&g)->site == SHEPHERD);
    tap(&g, SELECT);
    tap(&g, A);
    assert(g.page == MAP && g.row == 0);
    tap(&g, UP);
    assert(g.row == mapRows(&g) - 1 && mapSpot(&g, g.row) >= 0 && wayTo(mapSpot(&g, g.row)) >= 0); // The ways out are last
    while (g.row > 1)
        tap(&g, UP);
    assert(mapLandmark(&g.p, g.row) == 0);
    tap(&g, A);
    assert(g.pin == 0); // marking an already reached destination clears it
    for (int i = 0; i < 90; i++)
        step(&g, (Cmd){.z = -1});
    tap(&g, SELECT);
    tap(&g, A);
    tap(&g, DOWN);
    tap(&g, A);
    assert(g.pin == 1 && waypoint(&g, &point) && point.x == sites[KEEPER].x);
    tap(&g, SELECT);
    tap(&g, RIGHT);
    assert(g.bookTab == PACK && g.p.weapon == BOW);
    tap(&g, UP);
    tap(&g, A);
    assert(g.p.weapon == STAFF);
    tap(&g, R);
    assert(g.bookTab == SKILLS);
    tap(&g, UP);
    assert(g.row == SKILL_COUNT - 1);
    tap(&g, B);
    int initial = damage(&g, STAFF);
    train(&g, SORCERY, 10);
    assert(damage(&g, STAFF) == initial + 2 && mastery(&g.p, SWORD) == 0);
    train(&g, CRAFT, 100000);
    tap(&g, DOWN);
    assert(g.p.hp == 95 && g.p.tea == 1);
    for (int i = 0; i < SKILL_COUNT; i++) {
        train(&g, i, INT32_MAX);
        assert(training(&g.p, i) == 100 && rank(&g.p, i) == 5 && !nextRank(rank(&g.p, i)));
    }
    Save bad = g.p;
    bad.tracked = QUEST_COUNT;
    assert(!valid(&bad));
    bad = g.p;
    bad.blades = 101;
    assert(!valid(&bad));
    assert(writeSave(0, &g.p));
    Save copy = {0};
    assert(load(0, &copy) == SLOT_READY && copy.tracked == 1 &&
           copy.discoveries == g.p.discoveries && copy.magic == 100);
    resume(&g, copy);
    assert(!g.pin && g.p.weapon == STAFF && goal(&g)->site == SHEPHERD);
    g.p.flags |= HEARD | PRINTS | WOOD;
    trackQuest(&g, 0);
    assert(waypoint(&g, &point) && point.x == 0 && point.z == 23);
    g.p.z = 24;
    g.p.x = -8;
    assert(waypoint(&g, &point) && point.x == 0 && point.z == 23);
    g.p.x = 0;
    assert(waypoint(&g, &point) && point.x == 0 && point.z == 33);
    g.p.z = 33;
    assert(waypoint(&g, &point) && point.x == sites[TOWER].x);
    for (int j = 0; j < nlandmarks; j++) {
        Landmark l = landmarks[j];
        if (l.site >= HALL_DOOR && l.site <= MESS_DOOR) {
            Save court = {.area = FIELD, .hp = 100};
            assert(!visibleMark(&court, j) && !l.flag);
            court.watch = WATCH_GLASS;
            assert(visibleMark(&court, j) && discovered(&court) == 4 &&
                   mapLandmark(&court, 1 + l.site - HALL_DOOR) == j);
            continue;
        }
        if (l.site >= CART_HIGH && l.site <= CART_LOW) {
            Save cart = {.hp = 100, .carriage = l.site - CART_HIGH};
            assert(!l.flag && !visibleMark(&cart, j));
            cart.carriage++;
            assert(visibleMark(&cart, j) && discovered(&cart) == (int)cart.carriage &&
                   mapLandmark(&cart, cart.carriage) == j);
            continue;
        }
        if (l.site >= BASS_ROOT && l.site <= BREAD_ROOT) {
            Save wood = {.hp = 100, .area = BLACKROOT, .x = -37, .z = 12};
            assert(!l.flag && !visibleMark(&wood, j) && !discovered(&wood));
            wood.listener = l.site == BASS_ROOT     ? DRUM_TAPPED
                            : l.site == COPPER_BAND ? BAND_READ
                                                    : ROOT_FOUND;
            assert(valid(&wood) && visibleMark(&wood, j) && discovered(&wood) == 1 &&
                   mapLandmark(&wood, 1) == j);
            continue;
        }
        if (l.site == TOLL_STAIR || l.site == BARGE_STAIR) {
            Save market = {.hp = 100, .area = FIELD};
            assert(!l.flag && !visibleMark(&market, j));
            market.amber = SAW_FAIR;
            assert(visibleMark(&market, j) == (l.site == TOLL_STAIR) && discovered(&market) == 1);
            market.amber |= HATCH_FREE;
            assert(visibleMark(&market, j) && discovered(&market) == 2 &&
                   mapLandmark(&market, 1 + (l.site == BARGE_STAIR)) == j);
            continue;
        }
        if (l.site == COURT_LIFT) {
            Save court = {.area = FIELD, .hp = 100};
            assert(!l.flag && !visibleMark(&court, j));
            court.keeper = LIFT_OPEN;
            assert(visibleMark(&court, j) && discovered(&court) == 1 &&
                   mapLandmark(&court, 1) == j);
            continue;
        }
        if (l.site == LOW_CALL || l.site == HIGH_CALL) {
            Save sky = {.area = FIELD, .hp = 100, .sail = HEARD_KID | FOUND_REEL | CUT_LOOSE};
            assert(!l.flag && !visibleMark(&sky, j) && !discovered(&sky));
            sky.sail = SKY_BITS;
            assert(visibleMark(&sky, j) && discovered(&sky) == 2 &&
                   mapLandmark(&sky, 1 + (l.site == HIGH_CALL)) == j);
            continue;
        }
        assert(l.flag && !(l.flag & (l.flag - 1)) && l.site >= 0 && l.site < SITES &&
               outside(sites[l.site].area));
        for (int k = 0; k < j; k++)
            assert((sites[landmarks[k].site].area != sites[l.site].area ||
                    landmarks[k].flag != l.flag) &&
                   landmarks[k].site != l.site);
        p.area = sites[l.site].area;
        p.x = sites[l.site].x;
        p.z = sites[l.site].z;
        if (solid(p.area, p.x, p.z, .32f))
            p.z -= p.area == BELLBOUGH ? 1.84f : 1.2f;
        assert(!solid(p.area, p.x, p.z, .32f));
        resume(&g, p);
        chart(&g);
        assert(visibleMark(&g.p, j) && discovered(&g.p) == 1);
    }
}

Save beenEverywhere(void);
void outfitChecks(void) {
    Game t = {.opt.mode = 1};
    Save base = {.z = -27, .hp = 100, .flags = ARMED, .weapon = SWORD};
    assert(valid(&base) && outfitRow(WAYFARER) >= 0 && !canWear(&base, 255));
    int count = 0;
    for (int i = 0; i < noutfits; i++) {
        const Outfit *o = outfits + i;
        assert(outfitRow(o->id) == i);
        if (o->id == WAYFARER)
            continue;
        // No quest goes to this one. Asking about it says so, and moves nothing.
        if (o->id == STORY_COAT) {
            resume(&t, base);
            t.page = BOOK;
            t.bookTab = OUTFITS;
            t.row = i;
            tap(&t, A);
            assert(t.page == PLAY && t.p.tracked == base.tracked && !t.p.outfit && strstr(t.msg, "another dawn"));
            continue;
        }
        // Nor the one in Owlhold's big chest. It says what to find out, in case you like finding out.
        if (o->quest == FROM_BROCK) {
            resume(&t, base);
            t.page = BOOK, t.bookTab = OUTFITS, t.row = i;
            tap(&t, A);
            assert(t.page == PLAY && t.p.tracked == base.tracked && !t.p.outfit && strstr(t.msg, "one lamp"));
            continue;
        }
        // Nor to the three you make. With a house, asking points up the lane. Without one, it says where.
        if (o->quest == BY_HAND) {
            for (int home = 0; home < 2; home++) {
                Save p = home ? beenEverywhere() : base;
                p.made = p.fairBest = p.outfit = 0;
                resume(&t, p);
                t.page = BOOK, t.bookTab = OUTFITS, t.row = i;
                tap(&t, A);
                assert(t.page == PLAY && !t.p.outfit && t.p.tracked == p.tracked && valid(&t.p));
                assert(home ? !!strstr(t.msg, "needle") : !!strstr(t.msg, "Midwinter Fair"));
            }
            continue;
        }
        Save locked = base;
        locked.outfit = o->id;
        assert(!valid(&locked));
        resume(&t, base);
        tap(&t, SELECT);
        tap(&t, LEFT);
        tap(&t, LEFT);
        for (int k = 0; k < i; k++)
            tap(&t, DOWN);
        assert(t.page == BOOK && t.bookTab == OUTFITS && t.row == i);
        tap(&t, X);
        tap(&t, Y);
        assert(t.closeUp && fabsf(fabsf(t.spin) - PI) < .01f && !t.p.outfit);
        tap(&t, A);
        assert(t.page == PLAY && t.p.tracked == (o->id == SUN_HERON     ? Q_SHADOW
                                                         : o->id == WARDEN_SASH || o->id == FERRY_COAT || o->id == SMITH_APRON || o->id == NIGHTCOAT || o->id == BEACH_COAT || o->id == LAMP_CAPE || o->id == DAWN_COAT || o->id == STAR_CAPE ? Q_KNOCK
                                                                                : o->quest) &&
               !t.p.outfit && valid(&t.p) && journalRow(&t.p, t.p.tracked) >= 0);
        ++count;
    }
    assert(count == noutfits - 6 && count == 15);
    // Check actual damage and parry opportunity before and after.
    resume(&t, base);
    t.invul = 0;
    hurt(&t, ROAD_HOUND, false);
    int loss = 100 - t.p.hp;
    step(&t, (Cmd){.hit = L, .held = L});
    int window = t.fight.parry;
    Save armor = base;
    armor.badges = GRADUATED;
    armor.outfit = FEATHER_MAIL;
    assert(valid(&armor));
    resume(&t, armor);
    t.invul = 0;
    hurt(&t, ROAD_HOUND, false);
    assert(100 - t.p.hp == (3 * loss + 2) / 4 && 100 - t.p.hp < loss);
    step(&t, (Cmd){.hit = L, .held = L});
    assert(t.fight.parry == window + 5);
    // Compare the same uninterrupted on-foot sprint on level ground.
    Game ref = {0};
    resume(&ref, base);
    Save post = base;
    post.apples = 7;
    post.sunhart = MET_AMA | FED_ROWAN | COURIER;
    post.outfit = POST_RIDER;
    assert(valid(&post));
    resume(&t, post);
    for (int i = 0; i < 68; i++) {
        Cmd c = {.z = 1, .held = SPRINT};
        step(&ref, c);
        step(&t, c);
    }
    assert(fabsf(t.gait.speed - ref.gait.speed * 1.12f) < .004f);
    assert(fabsf((100 - t.energy) - (100 - ref.energy) * .75f) < .002f);
    // A fresh wardrobe never gives out a locked set. Loadout effects
    // are applied after rank and forge changes.
    Save snow = base;
    snow.outfit = STORMWEAVE;
    snow.snow = MET_YARA | WOKE_RIME | RANG_GONG;
    snow.suns = SUNS_ALL;
    assert(valid(&snow));
    resume(&t, snow);
    assert(damage(&t, BOW) == damage(&ref, BOW) + 4 && damage(&t, STAFF) == damage(&ref, STAFF));
    t.energy = 18;
    step(&t, (Cmd){.hit = B});
    assert(!t.energy && t.dodge);
    puts("PASS locked tracking, five outfit gates, guard, sprint, stamina, bow and dodge");
}
