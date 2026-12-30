#include "pilot.h"
#include "room.h"
#include "memories.h"
#include "conversations.h"

static void track(int id) {
    press(SELECT);
    for (int i = 0; i < QUEST_COUNT && g.row != id; i++)
        press(DOWN);
    assert(g.page == BOOK && g.row == id);
    press(X);
    assert(g.page == PLAY && g.p.tracked == id);
}
static void task(int id) {
    seek(id, NULL);
    use(id);
}
void askFriend(int who, const char *topic, const char *answer, const char *image) {
    visitReader(who, NULL);
    press(L | A);
    press(R);
    assert(g.stories.mode == QUESTIONS);
    int n = questionCount(&g);
    for (int j = 0; j < n && !strstr(questionAt(&g, g.stories.topic).question, topic); j++)
        press(DOWN);
    assert(strstr(questionAt(&g, g.stories.topic).question, topic));
    press(A);
    assert(g.stories.mode == ANSWERING && strstr(g.msg, answer));
    pauseSteps(35);
    mark(image);
    press(B);
}
static void spot(int id) {
    assert(g.page == ARRANGE && !g.room.confirm);
    if ((id >= BAY_FIRST) != (g.room.spot >= BAY_FIRST))
        press(R);
    for (int k = 0; k < BAY_LAST && id != g.room.spot; k++)
        press(RIGHT);
    assert(id == g.room.spot);
}
static void selectItem(int id) {
    for (int k = 0; k < FURNITURE_IDS && g.room.choice != id; k++)
        press(DOWN);
    assert(g.room.choice == id && g.page == ARRANGE);
}
static void placeItem(int id) {
    int at = g.room.spot;
    assert(!g.room.confirm && g.room.choice == id);
    press(A);
    assert(g.room.confirm);
    press(A);
    assert(g.page == ARRANGE && !g.room.confirm && onDisplay(&g.p, at) == id && valid(&g.p));
}
static void loom(void) {
    go(0, 2.455f);
    use(LOOM);
    assert(g.page == WEAVING);
    press(R);
    assert(g.page == ARRANGE && g.room.spot == BAY_FIRST);
}
static void closeRoom(void) {
    press(B);
    assert(g.page == WEAVING);
    press(B);
    assert(g.page == PLAY);
}
static void seeBothNooks(const char *name) {
    go(-1.96f, -2.41f);
    pauseSteps(130);
    viewSwitch();
    look(-5.66f, -2.41f, .18f);
    mark(name);
    viewSwitch();
    go(0, -1.875f);
}
// These are gifts earned long before the deed, not purchases at a loom.
void lateCottage(void) {
    assert(!(g.p.flags & (HEARD | PAID | DEED)));
    track(Q_BELL);
    for (int i = 0; i < 10 && g.p.area != FIELD; i++) {
        int site = goal(&g)->site;
        task(site);
    }
    assert(g.p.area == FIELD);
    seek(KEEPER, NULL);
    press(A);
    assert(g.page == TALK && g.dialog == KEEPER && (g.p.flags & HEARD));
    mark("orrinAfterDawn");
    press(A);
    task(TRACK);
    go(2, 40);
    fight(ROAD_HOUND);
    bellNest();
    for (int i = 0; i < 3 && !(g.p.flags & PAID); i++)
        task(KEEPER);
    assert(g.p.flags & PAID);
    task(COTTAGE);
    assert((g.p.flags & DEED) && knownDesign(&g.p, EXTRA_STOOL) && knownDesign(&g.p, NIGHT_LIGHT));
    assert(onDisplay(&g.p, BAY_FIRST) == SEED_CHEST && onDisplay(&g.p, BAY_FIRST + 1) == READING_CHAIR);
    seeBothNooks("firstNooks");
    int money = g.p.gold;
    loom();
    spot(BAY_FIRST);
    selectItem(NIGHT_LIGHT);
    placeItem(NIGHT_LIGHT);
    spot(BAY_FIRST + 1);
    selectItem(EXTRA_STOOL);
    placeItem(EXTRA_STOOL);
    closeRoom();
    resumeTrip();
    assert(g.p.gold == money && onDisplay(&g.p, BAY_FIRST) == NIGHT_LIGHT && onDisplay(&g.p, BAY_FIRST + 1) == EXTRA_STOOL);
    assert(g.p.room.item[SEED_CHEST] == PUT_AWAY && g.p.room.item[READING_CHAIR] == PUT_AWAY);
    seeBothNooks("giftsAtHome");
}
static void letSleep(int id) {
    press(SELECT);
    press(LEFT);
    assert(g.page == BOOK && g.bookTab == FRIENDS);
    for (int k = 0; k < FRIEND_PAGES && g.row != id; k++)
        press(DOWN);
    assert(g.row == id && following(&g.p, id));
    press(A);
    press(B);
    pauseSteps(9);
    assert(!following(&g.p, id) && g.page == PLAY);
}
void decoratorWalk(void) {
    // Breakfast before owning a cottage. The bellkeeper's key and all
    // supplies must come from the game's usual interactions.
    socialWalk();
    assert(g.p.area == INN && !(g.p.flags & DEED));
    go(0, -3);
    use(RETURN);
    track(Q_LAMP);
    seek(-3, NULL);
    use(g.target);
    task(SHEPHERD);
    task(BURROW);
    track(Q_BELL);
    task(KEEPER);
    task(SMITH);
    task(TRACK);
    go(2, 40);
    fight(ROAD_HOUND);
    go(4, 47);
    go(6.7f, 52);
    go(15.43f, 52);
    use(GLASS2);
    mark("mineBlue");
    go(6.7f, 52);
    go(4, 47);
    assert(g.p.steps == 1 && completed(&g.p, Q_SCORE));
    bellNest();
    task(KEEPER);
    task(COTTAGE);
    assert(g.p.flags & DEED);
    loom();
    mark("firstChest");
    spot(LEFT_LEDGE);
    assert(onDisplay(&g.p, LEFT_LEDGE) == BRASS_WORK);
    mark("duckArrived");
    selectItem(FOX_FRAME);
    mark("stillWrapped");
    selectItem(MOTH_SPINNER);
    mark("mothLocked");
    press(A);
    assert(!g.room.confirm);
    press(B);
    closeRoom();
    go(0, -3);
    use(LEAVE);
    askFriend(PIP, "cottage", "napkin", "pipPlan");
    assert(knowsMoth(&g.p));
    resumeTrip();
    go(0, 14);
    go(12.4f, 14.55f);
    use(HIVE2);
    mark("sealWax");
    assert(g.p.honey && g.p.glass);
    findCottage("homeNook");
    letSleep(HARE);
    letSleep(BELLWING);
    loom();
    int time = g.p.clock, craft = g.p.crafting;
    spot(BAY_FIRST + 1);
    mark("chairPreview");
    spot(BAY_LAST);
    selectItem(HARE_BASKET);
    mark("atRest");
    placeItem(HARE_BASKET);
    spot(BAY_FIRST + 2);
    selectItem(WING_NEST);
    placeItem(WING_NEST);
    mark("lowRoost");
    spot(SILL_FIRST);
    selectItem(MOTH_SPINNER);
    press(X);
    mark("mothCost");
    int h = g.p.honey, glass = g.p.glass;
    press(A);
    assert(g.room.confirm);
    mark("mothCheck");
    press(B);
    press(B);
    assert(g.p.honey == h && g.p.glass == glass && !g.p.room.item[MOTH_SPINNER]);
    selectItem(MOTH_SPINNER);
    press(X);
    placeItem(MOTH_SPINNER);
    assert(g.p.honey == h - 1 && g.p.glass == glass - 1 && g.p.crafting == craft + 1);
    mark("mothLeft");
    pauseSteps(45);
    mark("mothRight");
    // Face every shelf with the same model, including both sides of the door.
    for (int k = SILL_FIRST; k <= EAST_GLASS; k++) {
        spot(k);
        selectItem(MOTH_SPINNER);
        char shot[32];
        snprintf(shot, sizeof shot, "shelfView%d", k);
        mark(shot);
    }
    spot(LEFT_LEDGE);
    selectItem(MOTH_SPINNER);
    mark("willReplace");
    placeItem(MOTH_SPINNER);
    assert(!onDisplay(&g.p, SILL_FIRST) && g.p.room.item[BRASS_WORK] == PUT_AWAY);
    press(Y);
    press(A);
    assert(g.p.room.item[MOTH_SPINNER] == PUT_AWAY);
    spot(RIGHT_LEDGE);
    selectItem(BRASS_WORK);
    placeItem(BRASS_WORK);
    spot(WEST_GLASS);
    selectItem(MOTH_SPINNER);
    press(X);
    press(X);
    placeItem(MOTH_SPINNER);
    assert(g.p.honey == h - 1 && g.p.glass == glass - 1 && g.p.crafting == craft + 1);
    assert(g.p.clock == time && valid(&g.p));
    closeRoom();
    resumeTrip();
    assert(g.p.area == HOME && placedAt(&g.p, HARE_BASKET) == BAY_LAST &&
           placedAt(&g.p, WING_NEST) == BAY_FIRST + 2 &&
           placedAt(&g.p, MOTH_SPINNER) == WEST_GLASS &&
           placedAt(&g.p, BRASS_WORK) == RIGHT_LEDGE && g.p.resting == 3);
    go(0, -1.875f);
    pauseSteps(145);
    look(5.1f, -2.41f, .075f);
    mark("fullHouse");
    viewSwitch();
    look(5.1f, -2.41f, .141f);
    mark("duetRest");
    pauseSteps(117);
    mark("duetSnooze");
    look(.1f, -5, .009f);
    mark("southCabinet");
    viewSwitch();
    go(-3.82f, -1.368f);
    look(-5.75f, -1.2075f, .207f);
    mark("supperSeat");
    int watch = g.p.clock;
    use(STORY_CHAIR);
    assert(g.page == READING && !g.p.room.read && bedtimePage(&g).pages == 4);
    mark("chairTale");
    press(A);
    pauseSteps(8);
    mark("turnPage");
    press(B);
    assert(g.page == PLAY && !g.p.room.read && !orrinEnding(&g.p));
    use(STORY_CHAIR);
    press(R);
    assert(bedtimePage(&g).piece == BRASS_WORK && !bedtimePage(&g).read);
    mark("nailStart");
    press(A);
    mark("nailMiddle");
    press(A);
    pauseSteps(56);
    mark("nailHoliday");
    press(L);
    assert(g.p.room.read == 2 && bedtimePage(&g).bit == SIX_CHAIRS);
    press(A);
    press(RIGHT);
    mark("nextYear");
    press(A);
    pauseSteps(44);
    mark("pieEnd");
    assert(g.p.room.read == 3 && !orrinEnding(&g.p) && g.p.clock - watch <= 4);
    press(B);
    go(0, -3.15f);
    use(LEAVE);
    askFriend(PIP, "flaps", "back to front", "mothNews");
    resumeTrip();
    assert(g.page == PLAY && knowsMoth(&g.p) && g.p.crafting == craft + 1);
    assert(g.p.room.read == 3);
    askFriend(KEEPER, "cold pie", "short ending", "grandad");
    assert(orrinEnding(&g.p));
    resumeTrip();
    findCottage("lateSupper");
    loom();
    spot(BAY_FIRST + 1);
    press(Y);
    press(A);
    assert(!placedAt(&g.p, READING_CHAIR) && g.p.room.read == 3);
    closeRoom();
    go(-3.82f, -1.368f);
    assert(nearest(&g) != STORY_CHAIR);
    go(0, 0);
    loom();
    spot(BAY_FIRST);
    selectItem(READING_CHAIR);
    placeItem(READING_CHAIR);
    closeRoom();
    resumeTrip();
    assert(g.p.room.item[SEED_CHEST] == PUT_AWAY && placedAt(&g.p, READING_CHAIR) == BAY_FIRST);
    go(0, -2.56f);
    go(-3.84f, -3.568f);
    use(STORY_CHAIR);
    assert(g.page == READING && bedtimePage(&g).pages == 5);
    // Visit the extra page on a copy. Stop one page short, get up,
    // sit back down, then read it twice. Keep the actual recording.
    static Game chair;
    chair = g;
    chair.save = 0;
    for (int i = 0; i < 3; i++)
        readingInput(&chair, A);
    assert(chair.reader.leaf == 3 && strstr(bedtimePage(&chair).text, "cold"));
    readingInput(&chair, A | B);
    assert(chair.page == PLAY && orrinEnding(&chair.p) && !chair.save);
    sitDown(&chair);
    assert(chair.page == READING && !chair.reader.leaf && bedtimePage(&chair).pages == 5);
    for (int i = 0; i < 4; i++)
        readingInput(&chair, RIGHT);
    for (int i = 0; i < 2; i++) {
        assert(chair.reader.leaf == 4 && strstr(bedtimePage(&chair).text, "wood to spare"));
        readingInput(&chair, LEFT);
        readingInput(&chair, A);
    }
    readingInput(&chair, A);
    assert(chair.page == PLAY && !chair.save && !memcmp(&chair.p, &g.p, sizeof chair.p));
    for (int k = 0; k < 4; k++)
        press(A);
    assert(strstr(bedtimePage(&g).text, "wood to spare"));
    pauseSteps(67);
    mark("longEnding");
    press(A);
    assert(g.page == PLAY && g.p.room.read == 3 && g.p.xp == 293);
    assert(g.target != LOOM);
    int timeAtChair = g.p.clock;
    press(R);
    assert(g.page == ARRANGE && g.room.fromFloor);
    spot(BAY_LAST);
    assert(g.room.choice == HARE_BASKET);
    press(Y);
    assert(g.room.confirm && g.room.choice == NO_PIECE);
    mark("storeBasket");
    press(B);
    press(B);
    assert(g.room.choice == HARE_BASKET && !g.room.confirm);
    spot(WEST_GLASS);
    assert(g.room.choice == MOTH_SPINNER);
    mark("fromFloor");
    press(B);
    assert(g.page == PLAY && (g.p.clock - timeAtChair + DAY_TICKS) % DAY_TICKS <= 2 &&
           placedAt(&g.p, HARE_BASKET) == BAY_LAST);
    puts("PASS furniture from the reading chair, cancel storage and close at the same spot");
    puts("PASS the short ending, a story on a keepsake, the last page from Orrin and a moved "
         "reading chair");
    puts("PASS a gift before the deed, Pip's napkin, crafting, two beds, replacement, storage, "
         "return and a second conversation");
}

void decoratorReturn(void) {
    followHome();
    const Save *p = &g.p;
    assert(p->skyInk == 2 && !memcmp(&p->room, &(Layout){0}, sizeof p->room));
    assert(placedAt(p, BRASS_WORK) == LEFT_LEDGE && placedAt(p, SALT_LIGHT) == RIGHT_LEDGE &&
           placedAt(p, LOFT_CUPS) == EAST_GLASS);
    assert(!p->honey && !p->storedHoney && !p->glass && !p->storedGlass && p->herbs == 2 &&
           p->crafting == 35);
    look(0, 4, -.173f);
    pauseSteps(18);
    mark("doorframe");
    loom();
    spot(LEFT_LEDGE);
    mark("doorGift");
    spot(RIGHT_LEDGE);
    mark("littleLamp");
    spot(EAST_GLASS);
    mark("cupsHome");
    spot(WEST_GLASS);
    selectItem(FOX_FRAME);
    placeItem(FOX_FRAME);
    mark("letterHome");
    spot(BAY_LAST);
    selectItem(SADDLERY);
    placeItem(SADDLERY);
    mark("rowanHome");
    spot(BAY_FIRST + 2);
    selectItem(WRITING_DESK);
    mark("deskCost");
    press(A);
    assert(!g.room.confirm);
    press(B);
    closeRoom();
    go(0, -3);
    use(LEAVE);
    askFriend(PIP, "cottage", "napkin", "napkinHome");
    visitReader(TRADER, NULL);
    use(TRADER);
    assert(g.page == SHOP);
    if (g.shop == SELL)
        press(LEFT);
    press(DOWN);
    press(A);
    press(DOWN);
    for (int k = 0; k < 4; k++)
        press(A);
    press(DOWN);
    press(A);
    press(A);
    press(B);
    assert(g.p.gold == 146 && p->herbs == 3 && p->honey == 4 && p->glass == 2);
    findCottage("homeAgain");
    loom();
    spot(BAY_FIRST + 2);
    selectItem(WRITING_DESK);
    placeItem(WRITING_DESK);
    mark("newDesk");
    spot(SILL_LAST);
    selectItem(POT_LAMP);
    placeItem(POT_LAMP);
    mark("nightBorrower");
    spot(SILL_FIRST + 1);
    selectItem(BEE_CANDLE);
    placeItem(BEE_CANDLE);
    mark("waxLamps");
    spot(SILL_FIRST + 2);
    selectItem(TIDE_SHIP);
    placeItem(TIDE_SHIP);
    mark("shipModel");
    spot(SILL_LAST - 2);
    selectItem(MOTH_SPINNER);
    placeItem(MOTH_SPINNER);
    spot(SILL_LAST - 1);
    selectItem(OCHRE_JUG);
    placeItem(OCHRE_JUG);
    closeRoom();
    resumeTrip();
    assert(g.page == PLAY && valid(p) && p->crafting == 39 && placedAt(p, POT_LAMP) == SILL_LAST &&
           !p->glass && !p->honey && !p->herbs);
    go(0, .621f);
    viewSwitch();
    look(.07f, -5, .01f);
    pauseSteps(165);
    mark("allCabinets");
    look(5.71f, -2.19f, .107f);
    mark("study");
    look(.04f, 5, -.117f);
    mark("alongTheLoom");
    viewSwitch();
    go(-3.79f, -1.13f);
    use(STORY_CHAIR);
    assert(bedtimePage(&g).count == 5);
    for (int k = 0; k < 5; k++) {
        StoryLeaf t = bedtimePage(&g);
        assert(!t.read);
        for (int j = 1; j < t.pages; j++)
            press(A);
        pauseSteps(36);
        assert(bedtimePage(&g).read);
        if (t.piece == LOFT_CUPS)
            mark("invited");
        if (t.piece == TIDE_SHIP)
            mark("paperEnding");
        press(R);
    }
    press(B);
    resumeTrip();
    assert(p->room.read == FIRST_BOOK && g.page == PLAY && valid(p) && p->xp == 1399 &&
           p->gold == 146 && placedAt(p, POT_LAMP) == SILL_LAST);
    // Try a friend's sign, undo, then wear the kiln design earned
    // before returning here. The colors and the tale stay on this profile.
    go(0, 2.455f);
    use(LOOM);
    const int oldCoat = p->coat, equipment = p->outfit;
    press(Y);
    press(SELECT);
    press(UP);
    press(LEFT);
    press(LEFT);
    assert(g.page == DRESSING && p->stitching.sign == SIGN_WING);
    mark("wingThread");
    press(LEFT);
    assert(p->stitching.sign == SIGN_HARE);
    mark("reedThread");
    Save during = safeProfile(&g);
    assert(!during.stitching.sign && during.coat == oldCoat && during.outfit == equipment);
    press(B);
    assert(g.page == WEAVING && !p->stitching.sign && !g.trims);
    press(B);
    go(0, -.91f);
    go(2.413f, .084f);
    viewSwitch();
    look(3, 2, .06f);
    assert(nearest(&g) == STORE);
    look(5, 1.2075f, -.012f);
    assert(nearest(&g) == CLOSET);
    pauseSteps(18);
    mark("coatHook");
    viewSwitch();
    go(3.69f, .054f);
    look(5, .053f, -.022f);
    pauseSteps(12);
    mark("closet");
    use(CLOSET);
    assert(g.page == DRESSING && g.atCloset);
    press(UP);
    press(RIGHT);
    assert(p->outfit != equipment && canWear(p, p->outfit) && safeProfile(&g).outfit == equipment);
    mark("closetOutfit");
    press(B);
    assert(g.page == PLAY && p->outfit == equipment);
    use(CLOSET);
    press(SELECT);
    press(RIGHT);
    press(DOWN);
    press(LEFT);
    press(DOWN);
    press(LEFT);
    assert(p->stitching.sign == SIGN_KETTLE && p->stitching.cut == CLASSIC);
    mark("kettleThread");
    press(A);
    assert(g.page == PLAY && !g.atCloset);
    resumeTrip();
    assert(p->stitching.sign == SIGN_KETTLE && p->stitching.cut == CLASSIC &&
           p->stitching.trim == 1 && p->stitching.streak == THREAD_DYES - 1 && p->coat == oldCoat &&
           p->outfit == equipment && p->room.read == FIRST_BOOK && p->gold == 146 && p->xp == 1399);
    puts("PASS unlocked and canceled Reed and the hatchling, returned wearing Old Bell");
    puts(
        "PASS first 25 stories, returned from Saltwake, 4 recipes, 5 tales and 12 placed keepsakes "
        "on one profile");
}

// This recording predates the room book. Its existing gifts acquire
// default places without a new tag. A migrated save stays byte-compatible
// until the player actually rearranges something.
void roomHistory(bool after) {
    init(&g);
    assert(g.slotState[0] == SLOT_READY);
    cmd((Cmd){.hit = A, .held = A}); // Re-save before the first tick advances the clock.
    Save *p = &g.p;
    assert(g.page == PLAY && p->area == HOME && p->flags == 0xd7ff && p->xp == 1355 &&
           p->gold == 191 && p->teaSet == CUP_SUN && p->skyInk == 2 && p->breakfast == TABLE_DOOR &&
           p->crafting == 27 && metWriter(p) && !knowsMoth(p) && !orrinEnding(p) &&
           samePages(finishedStories(p), firstPages((Q_TERN + 1))) && valid(p));
    assert(!p->room.read);
    for (int k = 0; k < FURNITURE_IDS; k++)
        assert(!p->room.item[k]);
    assert(placedAt(p, BRASS_WORK) == LEFT_LEDGE && placedAt(p, SALT_LIGHT) == RIGHT_LEDGE &&
           placedAt(p, LOFT_CUPS) == EAST_GLASS && placedAt(p, SEED_CHEST) == BAY_FIRST);
    if (!after) {
        assert(writeSave(0, p));
        return;
    }
    loom();
    spot(LEFT_LEDGE);
    selectItem(FOX_FRAME);
    placeItem(FOX_FRAME);
    closeRoom();
    resumeTrip();
    assert(p->room.item[BRASS_WORK] == PUT_AWAY && placedAt(p, FOX_FRAME) == LEFT_LEDGE &&
           p->skyInk == 2 && p->teaSet == CUP_SUN && p->xp == 1355 && p->gold == 191);
    puts("PASS 0.58 home, all 24 stories and gifts before and after first rearrangement");
}

// Crossing a rank while making furniture deserves the same lesson as
// forging a fitting. No lesson for previewing or moving the same piece.
static void candleLesson(Save before) {
    Game t;
    const int skill[] = {4, 14, 34, 59, 99, 100};
    for (int i = 0; i < COUNT(skill); ++i) {
        before.crafting = skill[i];
        before.xp = 4950;
        before.knock = ENTERED_BOUGH;
        before.hold = HOLD_BITS;
        before.march = ENTERED_MARCH | ROW_SET | ANSWERED_BLUE | MARKET_SET | MET_POLLARD;
        before.marchCatch[0] = before.marchCatch[1] = 1;
        before.marchBest[0] = waters[QUAY_WATER].low;
        before.marchBest[1] = waters[STEP_WATER].low;
        assert(valid(&before) && learnedSoup(&before));
        t = (Game){.p = before, .page = WEAVING};
        openRoom(&t);
        roomInput(&t, R);
        t.room.choice = BEE_CANDLE;
        roomInput(&t, A);
        assert(t.room.confirm && !t.skillTimer && !t.save);
        roomInput(&t, A);
        assert(t.save && valid(&t.p) && !t.p.honey && !t.p.storedHoney);
        assert(t.p.crafting == skill[i] + (skill[i] < 100));
        assert(!!t.skillTimer == (skill[i] < 100));
        if (t.skillTimer)
            assert(t.skillUp == CRAFT && t.growthNotice == (skill[i] == 59));
        t.skillTimer = t.save = 0;
        roomInput(&t, X);
        roomInput(&t, A);
        roomInput(&t, A);
        assert(t.save && !t.skillTimer && t.p.crafting == skill[i] + (skill[i] < 100));
    }
}

void roomChecks(void) {
    Save before = {.hp = 94,
                   .area = HOME,
                   .puzzle = 3,
                   .flags = HATCH | BOSS | DEED | PAID | REED,
                   .honey = 1,
                   .storedHoney = 1,
                   .crafting = 99};
    candleLesson(before);
    assert(valid(&before) && !knownDesign(&before, MOTH_SPINNER) &&
           !knownDesign(&before, TIDE_SHIP));
    assert(!onDisplay(&before, LEFT_LEDGE) && onDisplay(&before, BAY_FIRST) == SEED_CHEST);
    Game t;
    resume(&t, before);
    int clock = t.p.clock;
    step(&t, (Cmd){.hit = R, .held = R});
    assert(t.page == ARRANGE && t.room.fromFloor && t.room.choice == SEED_CHEST &&
           t.loom.shelf == decor(&t.p).shelf && t.p.clock == clock);
    step(&t, (Cmd){.hit = DOWN});
    assert(t.room.choice == READING_CHAIR);
    step(&t, (Cmd){.hit = A});
    assert(t.room.confirm);
    for (int i = 0; i < 3; i++)
        step(&t, (Cmd){.hit = B});
    assert(t.page == PLAY && t.p.clock == clock && t.target == nearest(&t) &&
           onDisplay(&t.p, BAY_FIRST) == SEED_CHEST);
    step(&t, (Cmd){.hit = R});
    step(&t, (Cmd){.hit = DOWN});
    step(&t, (Cmd){.hit = A});
    step(&t, (Cmd){.hit = A});
    assert(t.page == ARRANGE && t.save && t.room.fromFloor &&
           onDisplay(&t.p, BAY_FIRST) == READING_CHAIR);
    step(&t, (Cmd){.hit = B});
    assert(t.page == PLAY && t.target == nearest(&t));
    puts("PASS arrange from inside the cottage, preview, undo, move and return");
    t = (Game){.p = before, .page = WEAVING};
    openRoom(&t);
    roomInput(&t, R);
    assert(t.page == ARRANGE && t.room.spot == SILL_FIRST);
    t.room.choice = BEE_CANDLE;
    roomInput(&t, A);
    assert(t.room.confirm && !t.save);
    roomInput(&t, B);
    assert(!t.room.confirm && !t.save && !t.p.room.item[BEE_CANDLE] && t.p.honey == 1 &&
           t.p.storedHoney == 1);
    roomInput(&t, A);
    roomInput(&t, A);
    assert(t.save && t.p.crafting == 100 && !t.p.honey && !t.p.storedHoney && valid(&t.p));
    for (int i = 0; i < 50; i++) {
        t.save = 0;
        roomInput(&t, X);
        roomInput(&t, A);
        roomInput(&t, A);
        assert(t.save && t.p.crafting == 100 && !t.p.honey && !t.p.storedHoney && valid(&t.p));
    }
    t.save = 0;
    roomInput(&t, A);
    assert(!t.room.confirm && !t.save);
    roomInput(&t, Y);
    roomInput(&t, A);
    assert(t.save && t.p.room.item[BEE_CANDLE] == PUT_AWAY && readyToMake(&t.p, BEE_CANDLE));
    t.p.room.item[OCHRE_JUG] = LEFT_LEDGE;
    tableFixture(&t.p, 4);
    t.p.breakfast = TABLE_DUCK;
    assert(valid(&t.p) && !placedAt(&t.p, BRASS_WORK) && knownDesign(&t.p, BRASS_WORK));
    t.p.room.item[BRASS_WORK] = LEFT_LEDGE;
    assert(!valid(&t.p));
    t.p = before;
    t.p.room.item[HARE_BASKET] = LEFT_LEDGE;
    assert(!valid(&t.p));
    t.p = before;
    t.p.room.read = 2;
    assert(!valid(&t.p));
    t.p = before;
    t.p.room.item[BEE_CANDLE] = PUT_AWAY + 256;
    assert(!valid(&t.p));
    t.p = before;
    t.p.room.item[FOX_FRAME] = PUT_AWAY;
    assert(!valid(&t.p));
    for (int spot = BAY_FIRST; spot <= BAY_LAST; spot++) {
        t = (Game){.page = PLAY, .p = before};
        t.p.room.item[READING_CHAIR] = spot;
        Site seat = liveSite(&t, STORY_CHAIR);
        t.p.x = seat.x * .873f;
        t.p.z = seat.z;
        assert(valid(&t.p) && nearest(&t) == STORY_CHAIR);
        interact(&t, STORY_CHAIR);
        assert(t.page == READING && bedtimePage(&t).pages == 4 && bedtimePage(&t).count == 1);
        for (int k = 0; k < 10; k++)
            readingInput(&t, L);
        assert(!t.reader.leaf && !t.reader.story);
        readingInput(&t, B);
        t.p.room.item[SEED_CHEST] = spot;
        t.p.room.item[READING_CHAIR] = PUT_AWAY;
        assert(valid(&t.p) && nearest(&t) != STORY_CHAIR);
    }
    t = (Game){.p = before, .page = PLAY};
    t.p.room.item[WING_NEST] = BAY_LAST;
    t.p.room.item[HARE_BASKET] = BAY_LAST - 1;
    follow(&t);
    assert(watchesTown(&t.p) && !t.party.pet[BELLWING].active && !t.party.pet[HARE].active);
    t.p.flags |= COMPANION;
    follow(&t);
    assert(following(&t.p, BELLWING) && !t.party.pet[BELLWING].active);
    enter(&t, FIELD, 0, -16);
    follow(&t);
    assert(t.party.pet[HARE].active && t.party.pet[BELLWING].active && !t.p.resting);
    puts("PASS room preview, pantry mix, fifty turns, later gift, duplicate slots, four chair "
         "positions and the bell choice");
}

void paperTreeHome(void) {
    assert(completed(&g.p, Q_TOR) && !hasTorTree(&g.p));
    askFriend(HEALER, "like the light", "offcuts", "torGift");
    assert(hasTorTree(&g.p) && knownDesign(&g.p, TOR_TREE) && !placedAt(&g.p, TOR_TREE));
    resumeTrip();
    askFriend(HEALER, "like the light", "Pip", "torName");
    findCottage("torPath");
    loom();
    spot(WEST_GLASS);
    int old = onDisplay(&g.p, WEST_GLASS);
    selectItem(TOR_TREE);
    mark("paperTree");
    press(A);
    press(B);
    assert(!placedAt(&g.p, TOR_TREE) && onDisplay(&g.p, WEST_GLASS) == old);
    press(X);
    placeItem(TOR_TREE);
    pauseSteps(60);
    mark("torHouse");
    closeRoom();
    resumeTrip();
    assert(placedAt(&g.p, TOR_TREE) == WEST_GLASS && displayTurn(&g.p, TOR_TREE) &&
           (!old || (knownDesign(&g.p, old) && !placedAt(&g.p, old))) && valid(&g.p));
    puts("PASS Tor's lamp, Ivi's reply, named pear tree, canceled preview, window display and "
         "reload");
}
void shepherdHome(void) {
    assert(!hasLenToy(&g.p) && !knownDesign(&g.p, SHEPHERD_TOY));
    askFriend(GUARD, "wire in", "paper kite", "fenWire");
    askFriend(SHEPHERD, "steal goats", "pitchfork", "lensEwe");
    askFriend(SHEPHERD, "whistle", "gran", "woodenWings");
    assert(hasLenToy(&g.p) && knownDesign(&g.p, SHEPHERD_TOY) && g.p.room.read == FIRST_BOOK);
    resumeTrip();
    findCottage("fromPass");
    loom();
    spot(SILL_FIRST);
    selectItem(SHEPHERD_TOY);
    press(X);
    pauseSteps(33);
    mark("littleWing");
    placeItem(SHEPHERD_TOY);
    closeRoom();
    resumeTrip();
    assert(placedAt(&g.p, SHEPHERD_TOY) == SILL_FIRST &&
           placedAt(&g.p, OCHRE_JUG) == SILL_LAST - 1 && displayTurn(&g.p, SHEPHERD_TOY));
    go(0, -.665f);
    go(-3.78f, -1.09f);
    use(STORY_CHAIR);
    assert(bedtimePage(&g).count == 6);
    press(L);
    StoryLeaf page = bedtimePage(&g);
    assert(page.bit == NINTH_TALE && !page.read);
    mark("ninthGoat");
    for (int i = 1; i < page.pages; i++) {
        pauseSteps(68);
        press(A);
    }
    assert(g.p.room.read == BEDTIME_BITS && valid(&g.p));
    mark("wetBoots");
    press(B);
    go(0, -1.13f);
    go(0, -3);
    use(LEAVE);
    askFriend(SHEPHERD, "wet boots", "brother", "trough");
    askFriend(SHEPHERD, "whistle", "left wing", "copperPatch");
    findCottage("theLongWayBack");
    puts("PASS wooden wings, Len's family tale, saved display and two return conversations");
}

void cartHome(void) {
    assert(g.p.area == HOME && knownDesign(&g.p, BARLEY_BOX));
    press(R);
    spot(SILL_FIRST + 1);
    selectItem(BARLEY_BOX);
    mark("vicoBox");
    placeItem(BARLEY_BOX);
    press(B);
    resumeTrip();
    assert(placedAt(&g.p, BARLEY_BOX) == SILL_FIRST + 1 && g.p.chimes == CART_SONG);
    press(R);
    spot(SILL_FIRST + 1);
    cmd((Cmd){.hit = A, .held = A});
    int notes = 0;
    for (int t = 0; t < 180; t++) {
        cmd((Cmd){0});
        if (g.sound >= TONE_LOW && g.sound <= TONE_TOP)
            notes++;
        if (t == 77)
            mark("sixBrakes");
    }
    assert(notes == 6 && !g.cart.songTime && g.page == ARRANGE);
    press(B);
    puts("PASS Vico's six brass teeth, shelf placement, reload, play the song at home");
}

void lampAtHome(void) {
    assert(g.p.area == HOME && knownDesign(&g.p, PENNY_LAMP));
    loom();
    spot(EAST_GLASS);
    int before = onDisplay(&g.p, EAST_GLASS);
    selectItem(PENNY_LAMP);
    pauseSteps(32);
    mark("glowFromIris");
    press(B);
    assert(onDisplay(&g.p, EAST_GLASS) == before && !placedAt(&g.p, PENNY_LAMP));
    selectItem(PENNY_LAMP);
    placeItem(PENNY_LAMP);
    closeRoom();
    resumeTrip();
    assert(placedAt(&g.p, PENNY_LAMP) == EAST_GLASS && (!before || !placedAt(&g.p, before)));
    puts("PASS Beetle lantern preview cancelled, displayed and kept through reload");
}

void displaySky(void) {
    assert(knownDesign(&g.p, NIGHT_GLASS) && hasSlide(&g.p, 3));
    unsigned before = g.p.printer;
    int cost = g.p.crafting;
    int old = onDisplay(&g.p, LEFT_LEDGE);
    loom();
    spot(LEFT_LEDGE);
    selectItem(NIGHT_GLASS);
    press(X);
    pauseSteps(28);
    mark("turnSky");
    placeItem(NIGHT_GLASS);
    assert(displayTurn(&g.p, NIGHT_GLASS) && (!old || !placedAt(&g.p, old)));
    mark("litSky");
    press(A);
    assert(g.page == STAR_SCOPE && !g.scope.image);
    mark("snailSky");
    press(RIGHT);
    assert(g.scope.image == 1);
    mark("aSeaAbove");
    press(RIGHT);
    assert(g.scope.image == 3);
    mark("nightMail");
    press(B);
    assert(g.page == ARRANGE && g.p.printer == before);
    press(A);
    press(LEFT);
    press(A);
    assert(favoriteSlide(&g.p) == 3);
    closeRoom();
    resumeTrip();
    assert(favoriteSlide(&g.p) == 3 && g.p.crafting == cost &&
           placedAt(&g.p, NIGHT_GLASS) == LEFT_LEDGE);
    assert(placedAt(&g.p, PENNY_LAMP) == EAST_GLASS);
    go(0, -2.1f);
    look(0, 4, -.24f);
    pauseSteps(120);
    mark("skyAtHome");
    resumeTrip();
}
