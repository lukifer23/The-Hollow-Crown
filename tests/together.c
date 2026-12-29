#include "conversations.h"
#include "pilot.h"
#include "friends.h"
#include "room.h"
#include <stdlib.h>
#include <string.h>

// Two hats, six good places, nine tricks and a very small circus.
Save beenEverywhere(void);
static const unsigned roommate[NEWCOMERS] = {1, 2, 3};
enum { FAVORITES = 7 | 63 * DID_FAVOR, FRIENDLY = 7u * MET_PET | (4u | 4u << 3 | 4u << 6) << BOND };

Save sharedHousehold(int who) { // Been everywhere, and somebody's moved in
    Save p = beenEverywhere();
    p.company = FAVORITES | roommate[who] * PARTNER | ALL_READY | MOVED_IN;
    p.pets = (p.pets & ~(7u * TREATED | 15u * CUDDLED | WALKIES | ON_SHOULDER)) | FRIENDLY;
    p.together = 0;
    p.riding = 0;
    p.followArea = p.followFlag = p.followPlace = p.followWork = 0;
    p.area = FIELD, p.x = sites[WALK_HATS].x, p.z = sites[WALK_HATS].z - 1.2f, p.yaw = 0;
    assert(valid(&p));
    return p;
}
static void readable(const char *line) {
    if (strlen(line) > 157)
        fprintf(stderr, "%d letters is too long: %s\n", (int)strlen(line), line);
    assert(line[0] && strlen(line) <= 157);
    for (const char *c = line; *c; c++)
        assert(*c >= ' ' && *c <= '~');
}
static void says(int site, const char *word) {
    if (nearest(&g) != site)
        fprintf(stderr, "Wanted %s, nearest is %d at %.1f %.1f in %s\n", sites[site].name, nearest(&g), g.p.x, g.p.z, places[g.p.area].name);
    assert(nearest(&g) == site);
    press(A);
    if (g.page != TALK || (word && !strstr(g.msg, word)))
        fprintf(stderr, "%s, page %d: %s\n", sites[site].name, g.page, g.msg);
    assert(g.page == TALK && g.dialog == site && (!word || strstr(g.msg, word)));
    readable(g.msg);
}
static void standBy(int site) { // Somewhere next to it that's open, and looking at it
    Site s = liveSite(&g, site);
    for (int r = 4; r < 9; r++)
        for (int k = 0; k < 16; k++) {
            Save p = g.p;
            p.area = s.area, p.x = s.x + .25f * r * sinf(k * PI / 8), p.z = s.z + .25f * r * cosf(k * PI / 8);
            p.yaw = atan2f(s.x - p.x, s.z - p.z);
            if (solid(p.area, p.x, p.z, .34f))
                continue;
            resume(&g, p);
            pauseSteps(2);
            if (nearest(&g) == site)
                return;
        }
    fprintf(stderr, "Nowhere to stand by %s\n", sites[site].name);
    abort();
}
// A proper walk, with corners in it. They never go through anything, never get
// lost, and never jump.
static float walkRound(int who) {
    resume(&g, sharedHousehold(who));
    standBy(WALK_HATS);
    says(WALK_HATS, "walk");
    press(A);
    assert(outWalking(&g.p) && walkingWithYou(&g.p) && !companyOpen(&g.p, GARDEN_MATE) && !companyOpen(&g.p, INDOOR_MATE) && companyOpen(&g.p, WALK_MATE));
    static const Point way[] = {{4, -24}, {-4, -24}, {-10, -23}, {-4, -24}, {4, -24}, {9, -22}};
    trailTo(8, -21); // Off the porch
    float furthest = 0, step = 0;
    for (int i = 0; i < COUNT(way); i++) {
        for (int n = 0; n < 900 && dist(way[i].x - g.p.x, way[i].z - g.p.z) > .5f; n++) {
            float x = g.together.x, z = g.together.z, off = remainderf(atan2f(way[i].x - g.p.x, way[i].z - g.p.z) - g.p.yaw, 2 * PI);
            cmd((Cmd){.z = fabsf(off) < .5f ? 1 : 0, .turn = clamp(off * 6, -1, 1)});
            assert(!solid(FIELD, g.together.x, g.together.z, .2f));
            step = fmaxf(step, dist(g.together.x - x, g.together.z - z));
            furthest = fmaxf(furthest, dist(g.together.x - g.p.x, g.together.z - g.p.z));
        }
        assert(dist(way[i].x - g.p.x, way[i].z - g.p.z) <= .5f);
    }
    assert(furthest < 5 && step < .16f);
    pauseSteps(200);
    float x = g.together.x, z = g.together.z;
    pauseSteps(30);
    assert(dist(x - g.p.x, z - g.p.z) < 2.6f && dist(g.together.x - x, g.together.z - z) < .01f && dist(x - g.p.x, z - g.p.z) > .5f); // Nobody fidgets
    for (int i = 0; i < 300 && fabsf(remainderf(atan2f(x - g.p.x, z - g.p.z) - g.p.yaw, 2 * PI)) > .1f; i++)
        cmd((Cmd){.turn = 1});
    look(x, z, .05f);
    assert(dist(g.together.x - x, g.together.z - z) < .01f); // They don't walk off round behind you
    assert(liveSite(&g, WALK_MATE).x == g.together.x && !strcmp(liveSite(&g, WALK_MATE).name, newNames[who]));
    for (int i = 0; i < 5; i++) {
        says(WALK_MATE, NULL);
        press(B);
        pauseSteps(3);
    }
    return furthest;
}
static void places2(int who, bool all) {
    int xp = g.p.xp;
    for (int k = 0; k < TWO_PLACES; k++) {
        assert(sideOpen(&g.p, SIDE_WALKS) && !sideDone(&g.p, SIDE_WALKS) && nextTwo(&g.p) == k && sideSite(&g.p, SIDE_WALKS) == TWO_PLACE + k);
        standBy(TWO_PLACE + k);
        assert(walkingWithYou(&g.p) && g.together.area == g.p.area);
        says(TWO_PLACE + k, NULL);
        assert(satAt(&g.p, k) && placesSat(&g.p) == k + 1);
        press(A);
        pauseSteps(2);
        assert(g.page == PLAY && g.notice && strstr(g.msg, k == TWO_PLACES - 1 ? "All six" : "chime")); // What you've brought back
        says(TWO_PLACE + k, NULL); // Again, and it's still nice
        assert(placesSat(&g.p) == k + 1);
        press(A);
        if (!all)
            break;
    }
    if (!all)
        return;
    assert(g.p.xp >= xp + 60 && sideDone(&g.p, SIDE_WALKS) && nextTwo(&g.p) < 0);
    standBy(SIX_CHIME);
    says(SIX_CHIME, "sounds like home");
    press(A);
    Save kept = safeProfile(&g), back;
    assert(valid(&kept) && writeSave(0, &kept) && load(0, &back) > 0 && back.together == g.p.together && partnerOf(&back) == who);
    standBy(WALK_HATS);
    press(A);
    assert(g.page == PLAY && !outWalking(&g.p) && !companyOpen(&g.p, WALK_MATE) && companyOpen(&g.p, GARDEN_MATE) != companyOpen(&g.p, INDOOR_MATE));
}
static void signal3(int k) {
    for (int i = 0; i < HAND_SIGNS; i++)
        press(petTricks[k].signal[i]);
}
static void learnThem(int pet, bool film) {
    static const char *const shot[ALL_TRICKS] = {"takeABow", "upsideDown", "theWiggle", "beALoaf", "slowBlink", "highPaw", "giveAPaw", "rollOver", "speak"};
    press(A);
    assert(g.page == TRICKS_PAGE && trickPet(&g) == pet && petTalk(&g) == pet + 1);
    if (pet == STELLUM_PET) {
        assert(g.pets.bird.perch == 0 && !g.pets.bird.flying);
        assert(fabsf(g.pets.look - stellumPerches[0].yaw) < .001f);
    }
    readable(g.msg);
    for (int t = 0; t < TRICKS_EACH; t++) {
        int k = pet * TRICKS_EACH + t, known = tricksKnown(&g.p), xp = g.p.xp;
        while (g.together.row != t)
            press(R);
        for (int i = 0; i < 4; i++) // The wrong signs are only the wrong signs
            press((unsigned[]){UP, DOWN, LEFT, RIGHT}[(k + i) % 4]);
        press(R), press(L);
        assert(g.together.row == t && !g.together.at);
        signal3(k);
        assert(!knowsTrick(&g.p, k) && !strcmp(g.msg, petTricks[k].nearly)); // Nobody gets it the first time
        readable(g.msg);
        pauseSteps(film ? 60 : 4);
        if (film && !t)
            mark(pet == STELLUM_PET ? "notQuite" : pet == CLAUDE_PET ? "paperwork" : "forgotten");
        signal3(k);
        assert(knowsTrick(&g.p, k) && tricksKnown(&g.p) == known + 1 && !strcmp(g.msg, petTricks[k].done) && g.p.xp == xp + 10);
        readable(g.msg);
        int mood = pet == STELLUM_PET ? g.pets.bird.mood : pet == CLAUDE_PET ? g.pets.cat.mood : g.pets.dog.mood;
        assert(mood == petTricks[k].mood);
        pauseSteps(film ? 100 : 4);
        if (film)
            mark(shot[k]);
        signal3(k); // And whenever you like, after that
        assert(tricksKnown(&g.p) == known + 1 && g.p.xp == xp + 10);
        pauseSteps(film ? 60 : 4);
    }
    press(B);
    assert(g.page == PLAY && valid(&g.p));
}
static void bigNight(bool film, bool first) {
    static const char *const shot[CIRCUS_ACTS] = {"everybodysHere", "stellumFirst", "aLoaf", "sashaNext", "theHoop", "theNoise"};
    int coins = g.p.gold, xp = g.p.xp;
    says(BIG_HOOP, "VERY SMALL CIRCUS");
    for (int act = 1; act <= CIRCUS_ACTS; act++) {
        if (!circusOn(&g) || g.together.act != act)
            fprintf(stderr, "Act %d, page %d: %s\n", g.together.act, g.page, g.msg);
        assert(circusOn(&g) && g.together.act == act);
        readable(g.msg);
        pauseSteps(film ? act == 5 ? 70 : 110 : 3);
        if (film)
            mark(shot[act - 1]);
        if (film && act == 5)
            pauseSteps(200);
        press(act % 2 ? A : B); // Either one turns the page
    }
    assert(g.page == PLAY && !circusOn(&g) && g.p.together & CIRCUS_DONE && valid(&g.p) && sideDone(&g.p, SIDE_TRICKS));
    assert(g.p.gold == coins + 40 * first && g.p.xp == xp + 60 * first);
}

void showAtHome(void) {
    const char *const print[ALL_TRICKS] = {"bookBow", "hungByToes", "waggle", "bookLoaf", "aLongBlink",
                                            "highFive", "offerPaw", "tummy", "aVeryLoudDog"};
    press(SELECT);
    press(LEFT);
    for (int i = 0; i < FRIEND_PAGES && g.row != FIRST_LODGER; i++)
        press(DOWN);
    Save original = g.p;
    int ticks = g.travels.ticks;
    for (int pet = 0; pet < HOUSE_PETS; pet++) {
        assert(g.page == BOOK && g.bookTab == FRIENDS && g.row == FIRST_LODGER + pet);
        press(START);
        assert(g.hint == 1 && nextOnPage(&g) == pet * TRICKS_EACH);
        if (pet == SASHA_PET)
            mark("yardStory");
        for (int i = 0; i < TRICKS_EACH; i++) {
            press(X);
            pauseSteps(26);
            int k = trickOnPage(&g);
            assert(k == pet * TRICKS_EACH + i && g.respond);
            mark(print[k]);
        }
        press(X);
        assert(trickOnPage(&g) == pet * TRICKS_EACH);
        press(B);
        assert(g.page == BOOK && !g.hint && !g.respond);
        press(DOWN);
    }
    // The journey ledger also counts reading time. Two ticks per
    // press and 26 more to see each trick. Nothing else can change.
    int elapsed = ticks + HOUSE_PETS * (8 + TRICKS_EACH * 28);
    original.travels[LEDGER_SECONDS] += elapsed / 60;
    assert(g.travels.ticks == elapsed % 60);
    assert(!memcmp(&original, &g.p, sizeof original));
    press(B);
    assert(g.page == PLAY);
    puts("PASS turn over three portraits and recall nine tricks without another lesson or reward");
}

void smallCircusWalk(void) { // Straight after petsWalk, with two of them out for the day
    assert(bestOfFriends(&g.p) && nextTrick(&g.p) == 0 && sideOpen(&g.p, SIDE_TRICKS) && sideSite(&g.p, SIDE_TRICKS) == TRICK_TIN);
    travelTo(COTTAGE);
    use(COTTAGE);
    strollTo(BIG_DOOR);
    use(BIG_DOOR);
    strollTo(STEP_UP);
    press(A);
    assert(!(g.p.pets & ON_SHOULDER));
    pauseSteps(60);
    strollTo(TRICK_TIN);
    pauseSteps(20);
    mark("trickTin");
    learnThem(STELLUM_PET, true);
    strollTo(TRICK_TIN + 1);
    learnThem(CLAUDE_PET, true);
    go(0, -2.3f);
    go(5.6f, -2.3f);
    use(YARD_DOOR);
    strollTo(DOG_LEAD);
    press(A);
    assert(!(g.p.pets & WALKIES));
    strollTo(BIG_HOOP);
    says(BIG_HOOP, "You've got 6"); // Three short
    press(A);
    pauseSteps(20);
    mark("bigHoop");
    strollTo(TRICK_TIN + 2);
    learnThem(SASHA_PET, true);
    assert(nextTrick(&g.p) < 0 && sideOpen(&g.p, SIDE_TRICKS) && sideSite(&g.p, SIDE_TRICKS) == BIG_HOOP);
    strollTo(BIG_HOOP);
    bigNight(true, true);
    pauseSteps(40);
    mark("afterTheShow");
    Save kept = safeProfile(&g), back;
    assert(valid(&kept) && writeSave(g.slot, &kept) && load(g.slot, &back) == SLOT_READY && back.together == g.p.together);
    puts("PASS nine tricks and a very small circus");
}
// The toast is delayed until after the conversation. At the ceiling
// the final XP total alone cannot tell how many points just arrived.
static void lastFeather(void) {
    const int left[] = {11, 10, 5, 1, 0};
    const char *const paid[] = {"+10 XP", "+10 XP", "+5 XP", "+1 XP", "XP full"};
    for (int i = 0; i < COUNT(left); i++) {
        Save p = sharedHousehold(0);
        p.xp = MAX_XP - left[i];
        p.together = ALONG;
        resume(&g, p);
        standBy(TWO_PLACE);
        says(TWO_PLACE, NULL);
        int after = left[i] > 10 ? p.xp + 10 : MAX_XP;
        assert(g.p.xp == after && g.together.brought);
        press(A);
        pauseSteps(2);
        assert(g.page == PLAY && g.notice && strstr(g.msg, paid[i]));
        assert(!g.together.walkXP && !g.together.brought);
        resumeTrip();
        assert(satAt(&g.p, 0) && g.p.xp == after);
        standBy(TWO_PLACE);
        says(TWO_PLACE, NULL);
        assert(!g.together.brought && g.p.xp == after);
    }
}

void togetherChecks(void) {
    lastFeather();
    float furthest = 0;
    for (int who = 0; who < NEWCOMERS; who++) {
        furthest = fmaxf(furthest, walkRound(who));
        places2(who, true);
        readable(g.msg);
    }
    // Alone, all six still have something to say, and so do the hook and the ring
    Save p = sharedHousehold(0);
    p.company = 0;
    for (int k = 0; k < TWO_PLACES; k++) {
        resume(&g, p);
        standBy(TWO_PLACE + k);
        says(TWO_PLACE + k, NULL);
        assert(!g.p.together);
    }
    resume(&g, p);
    standBy(WALK_HATS);
    says(WALK_HATS, "hasn't got a name");
    resume(&g, p);
    standBy(SIX_CHIME);
    says(SIX_CHIME, "willow");
    assert(!sideOpen(&p, SIDE_WALKS));
    // How it reads with any number of things on it
    for (int n = 0; n < 1 << TWO_PLACES; n++) {
        p = sharedHousehold(n % 3);
        p.together = (unsigned)n * SAT_AT;
        assert(validTogether(&p));
        resume(&g, p);
        const char *line = togetherVisit(&g, SIX_CHIME);
        readable(line);
    }
    // They wait outside anything with a roof on, or a long way off the ground, and they're there when you come out
    p = sharedHousehold(1);
    p.together = ALONG;
    static const int indoors[] = {HOME, INN, BIG_ROOM, STARLESS, MERIDIAN};
    for (int i = 0; i < COUNT(indoors); i++) {
        p.area = indoors[i];
        assert(!walkingWithYou(&p) && !companyOpen(&p, WALK_MATE));
    }
    p.area = FIELD, p.riding = 1;
    assert(!walkingWithYou(&p));
    p.riding = 0;
    p.x = 0, p.z = -20;
    resume(&g, p);
    pauseSteps(3);
    g.p.x = 9, g.p.z = -21; // By bell, or something like it
    pauseSteps(2);
    assert(dist(g.together.x - g.p.x, g.together.z - g.p.z) < 2 && !solid(FIELD, g.together.x, g.together.z, .2f));
    // Best friends only, and then nine tricks and a circus
    p = sharedHousehold(0);
    p.pets &= ~(7u << BOND | 7u << (BOND + 3) | 7u << (BOND + 6));
    p.area = BIG_ROOM, p.x = 0, p.z = -3;
    for (int pet = 0; pet < HOUSE_PETS; pet++) {
        resume(&g, p);
        standBy(TRICK_TIN + pet);
        says(TRICK_TIN + pet, "best friends");
    }
    assert(!sideOpen(&p, SIDE_TRICKS) && nextTrick(&p) < 0);
    p = sharedHousehold(0);
    resume(&g, p);
    for (int pet = 0; pet < HOUSE_PETS; pet++) {
        assert(sideOpen(&g.p, SIDE_TRICKS) && sideSite(&g.p, SIDE_TRICKS) == TRICK_TIN + pet);
        standBy(TRICK_TIN + pet);
        learnThem(pet, false);
        standBy(BIG_HOOP);
        if (pet < SASHA_PET) {
            says(BIG_HOOP, "NEEDED");
            press(B);
        }
    }
    standBy(BIG_HOOP);
    bigNight(false, true);
    standBy(BIG_HOOP);
    bigNight(false, false); // As often as they like
    // Things that can't have happened
    static const unsigned never[] = {1u << 17, CIRCUS_DONE, CIRCUS_DONE | 255u * KNOWS};
    p = sharedHousehold(0);
    for (int i = 0; i < COUNT(never); i++) {
        p.together = never[i];
        assert(!validTogether(&p) && !valid(&p));
    }
    for (int k = 0; k < ALL_TRICKS; k++) {
        p = sharedHousehold(0);
        p.pets -= 1u << (BOND + 3 * (k / TRICKS_EACH));
        p.together = (unsigned)KNOWS << k;
        assert(!validTogether(&p));
    }
    p = sharedHousehold(0);
    p.company = 0;
    for (int k = 0; k <= TWO_PLACES; k++) {
        p.together = 1u << k;
        assert(!validTogether(&p));
    }
    printf("PASS three people to walk with, never more than %.1f metres behind, six places for two and nine tricks\n", furthest);
}
