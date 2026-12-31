#include "compass.h"
#include "pilot.h"
#include <stdlib.h>
#include <string.h>

// Four new friends. Two days at home with a macaw, a cat and a dog, and then a
// walk with two of them. Andarna is a very long way off, so she's in the checks.
static void hears(int site, const char *has, const char *frame) {
    assert(nearest(&g) == site);
    press(A);
    if (g.page != TALK || !strstr(g.msg, has))
        fprintf(stderr, "%s, page %d, says: %s\n", sites[site].name, g.page, g.msg);
    assert(g.page == TALK && g.dialog == site && strstr(g.msg, has) && strlen(g.msg) <= 157);
    if (frame)
        pauseSteps(40), mark(frame);
    press(A);
    assert(g.page == PLAY && valid(&g.p));
}
// Wherever they've got to by now
static void meet(int site) {
    for (int tries = 0; tries < 40; tries++) {
        Site s = liveSite(&g, site);
        for (int r = 3; r < 9; r++)
            for (int k = 0; k < 16; k++) {
                float x = s.x + .22f * r * sinf(k * PI / 8), z = s.z + .22f * r * cosf(k * PI / 8);
                if (solid(s.area, x, z, .34f) || dist(x, z) > dist(s.x, s.z) + .1f)
                    continue;
                if (g.p.area == BIG_ROOM) // By way of the rug, like everybody
                    go(0, dist(g.p.x, g.p.z) < 1 ? g.p.z : .3f);
                go(x, z);
                if (nearest(&g) == site)
                    return;
            }
        pauseSteps(30);
    }
    fprintf(stderr, "%s won't be met\n", sites[site].name);
    abort();
}
static void restHere(void) {
    use(BED);
    for (int i = 0; i < 400 && g.page != PLAY; i++)
        cmd((Cmd){.hit = i % 40 == 39 ? A : 0});
    assert(g.page == PLAY && g.p.area == HOME);
}
static void indoors(bool first) {
    strollTo(BIG_DOOR);
    use(BIG_DOOR);
    assert(g.p.area == BIG_ROOM && g.p.pets & SAW_BIG_ROOM);
    pauseSteps(20);
    if (first)
        mark("bigRoom");
    meet(STELLUM);
    hears(STELLUM, first ? "I'm Stellum" : "", first ? "stellum" : NULL);
    assert(metPet(&g.p, STELLUM_PET));
    go(0, .3f);
    go(1.5f, 3.3f);
    strollTo(NUT_JAR);
    int coins = g.p.gold;
    hears(NUT_JAR, "", first ? "aNut" : NULL);
    assert(g.p.gold == coins && g.pets.bird.perch == 3 && g.pets.bird.mood == NIBBLING); // On the house
    go(0, 1);
    meet(CLAUDE);
    hears(CLAUDE, first ? "says CLAUDE" : "", first ? "claude" : NULL);
    go(0, -2);
    go(3, -4.2f);
    use(CAT_BRUSH);
    for (int i = 0; i < 2600 && g.pets.cat.mood != FLOP; i++)
        cmd((Cmd){0});
    assert(g.pets.cat.mood == FLOP && dist(g.pets.cat.x, g.pets.cat.z - .2f) < .2f);
    go(1.5f, -2);
    look(0, .2f, .3f);
    if (first)
        mark("brushed");
}
static void yard(bool first, bool cheer) {
    go(5.6f, -2.3f);
    use(YARD_DOOR);
    assert(g.p.area == BACK_YARD && openAir(BACK_YARD));
    pauseSteps(20);
    if (first)
        mark("backYard");
    meet(SASHA);
    hears(SASHA, first ? "It's SASHA" : "", first ? "sasha" : NULL);
    go(2, -5);
    strollTo(DOG_BOWL);
    hears(DOG_BOWL, "", NULL);
    for (int i = 0; i < 1500 && dist(g.pets.dog.x - 2.9f, g.pets.dog.z + 4.7f) > .3f; i++)
        cmd((Cmd){0});
    assert(dist(g.pets.dog.x - 2.9f, g.pets.dog.z + 4.7f) <= .3f && g.pets.dog.mood == EATING_DOG);
    pauseSteps(40);
    if (first)
        mark("dinner");
    strollTo(DOG_BALL);
    look(0, 3, .1f);
    press(A);
    assert(g.page == PLAY && g.pets.dog.ball && g.pets.dog.mood == FETCHING);
    unsigned bond = g.p.pets;
    if (cheer) {
        pauseSteps(80);
        assert(!g.pets.dog.carrying && g.target == DOG_BALL);
        press(A);
        assert(g.page == PLAY && !strcmp(g.msg, "Go on, Sasha!") && g.pets.dog.happy);
        mark("goOn");
    }
    for (int i = 0; i < 1500 && !g.pets.dog.carrying; i++)
        cmd((Cmd){0});
    assert(g.pets.dog.carrying);
    pauseSteps(12);
    if (first)
        mark("fetch");
    if (cheer) {
        pauseSteps(20);
        assert(g.pets.dog.carrying && g.target == DOG_BALL);
        press(A);
        assert(g.page == PLAY && !strcmp(g.msg, "Good girl, Sasha!") && g.pets.dog.happy);
        mark("goodGirl");
    }
    for (int i = 0; i < 1500 && g.pets.dog.ball; i++)
        cmd((Cmd){0});
    assert(!g.pets.dog.ball && dist(g.pets.dog.x - g.p.x, g.pets.dog.z - g.p.z) < 1.8f);
    assert(!g.pets.dog.carrying && g.pets.dog.mood == PLAY_BOW && g.pets.dog.happy);
    assert(g.p.pets == bond);
    if (cheer)
        assert(!strcmp(g.msg, "Sasha brings it back. It's a bit wet."));
    // At the basket we're looking straight up the yard. No hiding the dog
    // behind the traveler just as she brings back the ball.
    assert(fabsf(cosf(g.p.yaw) * (g.pets.dog.x - g.p.x) - sinf(g.p.yaw) * (g.pets.dog.z - g.p.z)) > .9f);
}
static void homeAgain(void) {
    go(-1.5f, -6);
    go(0, -7.6f);
    use(YARD_OUT);
    assert(g.p.area == BIG_ROOM);
    go(0, -2.3f);
    go(-5.6f, -4.2f);
    use(BIG_OUT);
    assert(g.p.area == HOME);
}
// Continue from breakfast while the rest of the kingdom is finished.
// The sitter in the yard still doesn't know this traveler.
static void readAtHome(bool friends) {
    static const char *const stamps[] = {"myKey", "twoEars", "onDuty", "afterDark", "oneFold"};
    press(START);
    press(Y);
    press(LEFT);
    int pin = g.pin, bookmark = g.row, start = routeTicks(), ticks = g.travels.ticks;
    Save before = g.p;
    assert(g.page == RECAP && bookmark > 0);
    press(X);
    assert(g.page == FINALE && !g.row && g.endingFrom == bookmark + 1);
    if (friends) {
        pauseSteps(120);
        mark("myRoad");
    }
    press(Y);
    int more = lifePage(&g.p, 0, NULL), count = myRoad(&g.p, 0, NULL) - more;
    assert(count == (friends ? 5 : 4) && more > 2);
    for (int i = 0; i < count; i++) {
        int picture = i + (!friends && i >= 2);
        assert(g.page == FINALE && g.row == MY_ROAD + i);
        StoryCard card = finaleCard(&g.p, g.row, NULL);
        assert(card.plate == STEP_PRINT + picture);
        if (friends) {
            pauseSteps(240);
            mark(stamps[picture]);
        } else if (i == 2) {
            assert(strstr(card.memory, "Penny"));
            mark("beforePaw");
        }
        press(A);
    }
    // Then everything this traveler really did, and nothing they didn't.
    for (int i = 0; i < more; i++) {
        assert(g.page == FINALE && g.row == MY_ROAD + count + i);
        StoryCard card = finaleCard(&g.p, g.row, NULL), same;
        assert(lifePage(&g.p, i, &same) == more && same.plate == card.plate && !strcmp(same.title, card.title));
        if (friends) {
            char stamp[16];
            snprintf(stamp, sizeof stamp, "life%d", i + 1);
            pauseSteps(240);
            mark(stamp);
            printf("life%d %s: %s\n", i + 1, card.title, card.memory);
        }
        press(A);
    }
    assert(!g.row && g.page == FINALE);
    press(X);
    assert(g.page == RECAP && g.row == bookmark && g.pin == pin && !g.endingFrom);
    int elapsed = ticks + routeTicks() - start;
    before.travels[LEDGER_SECONDS] += elapsed / 60;
    assert(g.travels.ticks == elapsed % 60 && !memcmp(&before, &g.p, sizeof before));
    if (friends)
        mark("samePlace");
    press(B);
    press(B);
    assert(g.page == PLAY);
}

void fenceWalk(void) {
    Save back;
    assert(load(0, &back) == SLOT_READY && valid(&back) && back.area == SNUG);
    assert(samePages(finishedStories(&back), firstPages(QUEST_COUNT)) && !petBond(&back, SASHA_PET));
    init(&g);
    pauseSteps(2);
    continueTrip(&back);
    readAtHome(false);
    strollTo(SNUG_OUT);
    use(SNUG_OUT);
    for (int day = 0; day < 2; day++) {
        assert(g.p.area == BIG_ROOM);
        go(0, .3f);
        yard(false, day == 1);
        assert(petBond(&g.p, SASHA_PET) == 2 * (day + 1));
        assert(myRoad(&g.p, 0, NULL) == 4 + day + lifePage(&g.p, 0, NULL));
        mark(day ? "friendsAtLast" : "firstBall");
        homeAgain();
        if (!day) {
            go(1.2f, 3);
            go(0, 1);
            go(-1.5f, 1.62f);
            restHere();
            resumeTrip();
            strollTo(BIG_DOOR);
            use(BIG_DOOR);
        }
    }
    resumeTrip();
    assert(g.p.table == back.table && petBond(&g.p, SASHA_PET) == BEST_OF_FRIENDS);
    readAtHome(true);
    resumeTrip();
    assert(myRoad(&g.p, 0, NULL) == 5 + lifePage(&g.p, 0, NULL) && samePages(finishedStories(&g.p), finishedStories(&back)));
    puts("PASS a friend after all 93 stories, two days, three reloads, four pages then five and the same book");
}

void petsWalk(void) {
    assert(g.p.area == HOME && g.p.flags & DEED && !g.p.pets && sideOpen(&g.p, SIDE_FRIENDS) && !sideOpen(&g.p, SIDE_SAGE) && sideSite(&g.p, SIDE_FRIENDS) == STELLUM);
    int xp = g.p.xp;
    for (int day = 0; day < BEST_OF_FRIENDS / 2; day++) {
        indoors(!day);
        yard(!day, false);
        for (int k = 0; k < HOUSE_PETS; k++)
            assert(petBond(&g.p, k) == 2 * day + 2);
        // Twice is enough. They'd still love it a third time.
        meet(SASHA);
        press(A);
        assert(g.page == TALK && petBond(&g.p, SASHA_PET) == 2 * day + 2);
        press(A);
        assert(sideSite(&g.p, SIDE_FRIENDS) == BED || day);
        homeAgain();
        go(1.2f, 3);
        go(0, 1);
        go(-1.5f, 1.62f);
        restHere();
        assert(!(g.p.pets & (7u * TREATED | 15u * CUDDLED)));
    }
    assert(bestOfFriends(&g.p) && sideDone(&g.p, SIDE_FRIENDS) && !sideOpen(&g.p, SIDE_FRIENDS) && g.p.xp >= xp + 3 * (3 * 5 + 25));
    // Out for the day with two of them. Claude's busy.
    strollTo(BIG_DOOR);
    use(BIG_DOOR);
    go(-3.6f, 1.2f);
    strollTo(STEP_UP);
    press(A);
    assert(g.page == PLAY && g.p.pets & ON_SHOULDER && !petsOpen(&g.p, STELLUM));
    go(0, .3f);
    go(5.6f, -2.3f);
    use(YARD_DOOR);
    strollTo(DOG_LEAD);
    press(A);
    assert(g.page == PLAY && g.p.pets & WALKIES && !petsOpen(&g.p, SASHA));
    homeAgain();
    go(1.2f, 3);
    go(0, 0);
    go(0, -2.4f);
    use(LEAVE);
    assert(g.p.area == FIELD);
    float furthest = 0;
    int away = 0;
    static const Point way[] = {{8, -21}, {4, -24}, {-4, -24}, {-10, -23}, {-4, -24}, {4, -24}, {6, -20}};
    for (int i = 0; i < COUNT(way); i++) {
        go(way[i].x, way[i].z);
        float d = dist(g.pets.dog.x - g.p.x, g.pets.dog.z - g.p.z);
        furthest = fmaxf(furthest, d);
        away += d > 5;
        assert(!solid(FIELD, g.pets.dog.x, g.pets.dog.z, .2f));
    }
    pauseSteps(180);
    assert(!away && dist(g.pets.dog.x - g.p.x, g.pets.dog.z - g.p.z) < 2.6f);
    mark("walkies");
    Save coat = g.p;
    press(START);
    press(SPRINT);
    assert(g.page == PORTRAIT_PAGE && sittingCount(&g.p) == 2 &&
           sittingWith(&g.p, g.portrait.row) == SITTING_DOG);
    mark("onTheRug");
    press(DOWN);
    assert(sittingWith(&g.p, g.portrait.row) == SITTING_BIRD);
    mark("onMyShoulder");
    press(A);
    mark("twoFaces");
    press(B);
    press(B);
    assert(g.page == PAUSE && !memcmp(&g.p, &coat, sizeof coat));
    press(B);
    assert(g.page == PLAY);
    fprintf(stderr, "Never more than %.1f metres behind\n", furthest);
    // It's all still so after a save.
    Save kept = safeProfile(&g), back;
    assert(valid(&kept) && writeSave(g.slot, &kept) && load(g.slot, &back) == SLOT_READY && back.pets == g.p.pets && back.pets & WALKIES && back.pets & ON_SHOULDER);
    puts("PASS a macaw, a cat, a dog and a walk with two of them");
}

static Game t;
static const Save owner = {.hp = 100, .area = HOME, .z = -2, .gold = 5, .xp = 900, .flags = ARMED | FORGED | WOOD | BOSS | HATCH | PAID | DEED, .puzzle = 3, .weapon = SWORD, .homes = 63};
static void steps(int n, Cmd c) {
    while (n--)
        step(&t, c);
}
static void records(void) {
    Save p = owner;
    p.pets = MET_PET;
    assert(valid(&p));
    p.flags &= ~DEED;
    assert(!valid(&p)); // It's your cottage that they live in
    p = owner;
    p.pets = 1u << BOND;
    assert(!valid(&p)); // Nobody's fond of a stranger
    p.pets = MET_PET | 5u << BOND;
    assert(!valid(&p));
    p.pets = MET_PET | 3u << BOND | ON_SHOULDER;
    assert(!valid(&p));
    p.pets = MET_PET | 4u << BOND | ON_SHOULDER;
    assert(valid(&p) && petBond(&p, STELLUM_PET) == 4);
    p.pets = (unsigned)MET_PET << SASHA_PET | 4u << (BOND + 6) | WALKIES;
    assert(valid(&p));
    p.pets = 1u << LESSONS;
    assert(!valid(&p));
    p.pets = PETS_BITS + 1;
    assert(!valid(&p));
    // A best friend after a year away is still a best friend.
    p.pets = 15u * MET_PET | 7u * TREATED | 15u * CUDDLED | 4u << BOND | 4u << (BOND + 3) | 4u << (BOND + 6) | ON_SHOULDER | WALKIES | 3u << LESSONS | SAW_BIG_ROOM;
    assert(valid(&p) && writeSave(2, &p));
    Save q;
    assert(load(2, &q) == SLOT_READY && q.pets == p.pets);
    for (int day = 0; day < 365; day++)
        petsMorning(&q);
    assert(bestOfFriends(&q) && lessonsLearned(&q) == ALL_LESSONS && q.pets & WALKIES && !(q.pets & (7u * TREATED | 15u * CUDDLED)) && valid(&q));
    puts("PASS four friends in a save, and nobody forgets you");
}
static void words(void) {
    // Everything that any of them can say, on any day, in a box that it fits.
    static const int who[] = {STELLUM, NUT_JAR, CLAUDE, CAT_BRUSH, SASHA, DOG_BOWL};
    int said = 0;
    char heard[80][160];
    for (int round = 0; round < 900; round++)
        for (int k = 0; k < COUNT(who); k++) {
            if (round % 90 == 0 && !k) {
                t = (Game){0};
                Save p = owner;
                p.area = BIG_ROOM;
                p.sunrises = round;
                p.clock = round % 180 ? 16 * 60 * MINUTE_TICKS : 3 * 60 * MINUTE_TICKS;
                packName("MMMMMMMMMMMM", p.name);
                p.pets = round ? 7u * MET_PET | 4u << BOND | 4u << (BOND + 3) | 4u << (BOND + 6) : 0;
                resume(&t, p);
                placePets(&t);
            }
            t.p.area = k < 4 ? BIG_ROOM : BACK_YARD;
            const char *line = petsVisit(&t, who[k]);
            if (strlen(line) > 157)
                fprintf(stderr, "%zu: %s\n", strlen(line), line);
            assert(strlen(line) <= 157);
            int i = 0;
            while (i < said && strncmp(heard[i], line, 159))
                i++;
            if (i == said && said < COUNT(heard))
                snprintf(heard[said++], sizeof *heard, "%s", line);
        }
    assert(said >= 60);
    printf("PASS more than %d different things to hear, and they all fit\n", said - 1);
}
static void days(void) {
    // Ten hours of being left to themselves. Nobody goes through anything, and
    // everybody can be reached whenever you come in.
    int spots = 0, perches = 0, moods = 0, leaps = 0, naps = 0;
    t = (Game){0};
    Save p = owner;
    p.area = BIG_ROOM, p.x = -5.2f, p.z = -4.2f;
    p.pets = 7u * MET_PET;
    resume(&t, p);
    for (int i = 0; i < 24 * 60 * 60; i++) {
        t.p.clock = (int)((long long)i * DAY_TICKS / (24 * 60 * 60));
        float x = t.pets.cat.x, z = t.pets.cat.z;
        int up = t.pets.cat.leap;
        petsTick(&t);
        assert(!i || dist(t.pets.cat.x - x, t.pets.cat.z - z) < (up ? .08f : .03f)); // Quicker, but never from nowhere
        leaps += t.pets.cat.leap == LEAP_TICKS;
        naps |= 1 << t.pets.cat.mood;
        if (t.pets.cat.mood == SIT_CAT || t.pets.cat.mood == NAP) // Wherever he lands, that's exactly where he meant to be
            assert(dist(t.pets.cat.x - claudeSpots[t.pets.cat.spot].x, t.pets.cat.z - claudeSpots[t.pets.cat.spot].z) < .07f && fabsf(t.pets.cat.y - claudeSpots[t.pets.cat.spot].y) < .01f);
        assert(fabsf(t.pets.cat.x) < BIG_WIDE - .5f && fabsf(t.pets.cat.z) < BIG_DEEP - .5f && t.pets.cat.y >= 0 && t.pets.cat.y < 1.5f);
        spots |= 1 << t.pets.cat.spot, perches |= 1 << t.pets.bird.perch, moods |= 1 << t.pets.bird.mood;
        assert(t.p.hp == 100);
    }
    assert(spots == 31 && perches == 31 && !(~moods & (1 << SIT | 1 << TALKING | 1 << PREEN | 1 << DANCE | 1 << STRETCH | 1 << UPSIDE_DOWN | 1 << RUFFLE | 1 << BIRD_NAP)));
    assert(leaps >= 4 && !(~naps & (1 << LOAF | 1 << WASH | 1 << SIT_CAT | 1 << NAP | 1 << LONG_STRETCH | 1 << WALKING_CAT)));
    // The dog, for a day, with somebody standing in the way
    p.area = BACK_YARD, p.x = 0, p.z = 2;
    resume(&t, p);
    int went = 0, did = 0;
    for (int i = 0; i < 24 * 60 * 60; i++) {
        t.p.clock = (int)((long long)i * DAY_TICKS / (24 * 60 * 60));
        if (i % 9000 == 4500) {
            t.p.yaw = i;
            petsVisit(&t, i % 2 ? DOG_BOWL : DOG_BALL);
            t.page = PLAY;
        }
        petsTick(&t);
        const float x = t.pets.dog.x, z = t.pets.dog.z;
        if (petsSolid(BACK_YARD, x, z, .3f, 0))
            fprintf(stderr, "Sasha's in something at %.1f %.1f, %d\n", x, z, t.pets.dog.mood);
        assert(!petsSolid(BACK_YARD, x, z, .3f, 0) && fabsf(x) < YARD_WIDE - 1 && fabsf(z) < YARD_DEEP - 1);
        went |= 1 << ((x > 0) + 2 * (z > 0));
        did |= 1 << t.pets.dog.mood;
    }
    assert(went == 15 && !(~did & (1 << LIE | 1 << STROLL | 1 << SIT_DOG | 1 << DOG_NAP | 1 << SHAKE_DOG | 1 << PLAY_BOW | 1 << GREETING)));
    puts("PASS a day in the life of all three");
}
// Throw towards the whole fence. Turn as she comes back, walk out to meet
// her, or back up until the fence rules out a side approach.
static void anotherThrow(void) {
    for (int turn = 0; turn < 24; turn++)
        for (int way = 0; way < 4; way++) {
            t = (Game){0};
            Save p = owner;
            p.area = BACK_YARD, p.x = -2, p.z = -5.2f, p.yaw = PI * turn / 12;
            p.pets = MET_PET << SASHA_PET;
            resume(&t, p);
            petsTick(&t); // Let the yard open before throwing.
            assert(t.pets.area == BACK_YARD && t.pets.dog.mood == GREETING);
            petsVisit(&t, DOG_BALL);
            assert(t.pets.dog.ball && t.pets.dog.mood == FETCHING);
            bool carried = false;
            for (int i = 0; i < 1200 && t.pets.dog.ball; i++) {
                if (way == 1)
                    t.p.yaw += .04f;
                if (way == 2)
                    t.p.z = fminf(2, t.p.z + .033f);
                if (way == 3)
                    t.p.z = fmaxf(-9.4f, t.p.z - .05f);
                assert(!solid(BACK_YARD, t.p.x, t.p.z, .3f));
                petsTick(&t);
                carried |= t.pets.dog.carrying;
                assert(!solid(BACK_YARD, t.pets.dog.x, t.pets.dog.z, .3f));
            }
            if (!carried || t.pets.dog.ball || t.pets.dog.carrying)
                fprintf(stderr, "Throw %d route %d: carried %d, mood %d, %.2f away\n", turn, way, carried, t.pets.dog.mood, dist(t.pets.dog.x - t.p.x, t.pets.dog.z - t.p.z));
            assert(carried && !t.pets.dog.ball && !t.pets.dog.carrying);
            assert(t.pets.dog.mood == PLAY_BOW && t.pets.dog.happy && t.sound == SQUEAK);
            assert(dist(t.pets.dog.x - t.p.x, t.pets.dog.z - t.p.z) < 1.4f);
            assert(t.p.pets == p.pets);
        }
    puts("PASS 96 returns to the basket, a moving traveler, a turning camera and the fence");
}
// If it says that she gives you a paw, she gives you a paw.
static void wordsAndDeeds(void) {
    static const struct {
        int site, mood;
        const char *says;
    } does[] = {{STELLUM, UPSIDE_DOWN, "looks at you upside down"}, {STELLUM, RUFFLE, "Stellum puffs up"}, {STELLUM, BLUSHING, "Stellum blushes"}, {STELLUM, BOWING, "leans over"}, {STELLUM, DANCE, "small dance"},
                {CLAUDE, KNEAD, "orange paw"}, {CLAUDE, KNEAD, "against your hand"}, {CLAUDE, SLOW_BLINK, "very slowly"}, {CLAUDE, SNEEZE, "sneezes"},
                {SASHA, GIVE_PAW, "gives you a paw"}, {SASHA, THUMP, "back leg"}, {SASHA, TUMMY, "rolls over"}, {SASHA, SIT_DOG, "both arms"}};
    unsigned seen = 0;
    for (int k = 0; k < HOUSE_PETS; k++)
        for (int i = 0; i < 160; i++) {
            Save p = owner;
            p.area = k == SASHA_PET ? BACK_YARD : BIG_ROOM, p.x = 0, p.z = -3, p.clock = 9000 + 7 * i;
            p.pets = 7u * MET_PET | 2u << BOND | 2u << (BOND + 3) | 2u << (BOND + 6);
            t = (Game){0};
            resume(&t, p);
            placePets(&t);
            int site = k == STELLUM_PET ? STELLUM : k == CLAUDE_PET ? CLAUDE : SASHA;
            const char *line = petsVisit(&t, site);
            assert(line);
            t.page = PLAY;
            for (int j = 0; k == STELLUM_PET && j < 110; j++)
                petsTick(&t);
            int mood = k == STELLUM_PET ? t.pets.bird.mood : k == CLAUDE_PET ? t.pets.cat.mood : t.pets.dog.mood;
            for (unsigned j = 0; j < COUNT(does); j++)
                if (does[j].site == site && strstr(line, does[j].says)) {
                    if (mood != does[j].mood)
                        fprintf(stderr, "Mood %d: %s\n", mood, line);
                    assert(mood == does[j].mood);
                    seen |= 1u << j;
                }
        }
    assert(seen == (1u << COUNT(does)) - 1);
    puts("PASS everybody does what it says they do");
}
// Everybody has a page in the Friends book, met or not, and every page can take you there.
// Use the book before meeting either friend. A flower may have been sold,
// and a traveler half way to the coast may not have copied any notices.
static void askingAround(void) {
    Save p = {.area = FIELD, .hp = 100, .z = -8};
    const int targets[] = {-3, INNKEEPER, SHEPHERD, BURROW};
    for (int i = 0; i < 4; i++) {
        p.picked = i == 1 ? 15 : i >= 2;
        p.herbs = i == 2;
        p.flags = i == 3 ? FAVOR : 0;
        resume(&t, p);
        t.page = BOOK;
        t.bookTab = FRIENDS;
        t.row = HARE;
        followSpot(&t, KEEPER);
        handleFriends(&t, (Cmd){.hit = A});
        assert(t.page == PLAY && t.p.tracked == Q_LAMP && !t.pin);
        assert(t.p.herbs == p.herbs && t.p.flags == p.flags && !t.p.pets);
        assert(goal(&t)->site == targets[i]);
    }
    p = (Save){.area = FIELD, .hp = 100, .z = -8};
    int stories[] = {Q_KNOCK, Q_LIGHT, Q_WATERBELL, Q_KEEPER, Q_EMBER, Q_DEEP};
    for (int i = 0; i <= 6; i++) {
        p.knock = i >= 1 ? RETURN_WIRE : 0;
        p.hold = i >= 2 ? OWL_BADGE : 0;
        p.march = i >= 3 ? CARRIED_WORD : 0;
        p.choir = i >= 4 ? HEARD_BREATHER : 0;
        p.ember = i >= 5 ? PULLED_SPLINTER : 0;
        p.deep = i >= 6 ? SANG_LOW : 0;
        resume(&t, p);
        t.page = BOOK;
        t.bookTab = FRIENDS;
        t.row = FIRST_LODGER + ANDARNA_PET;
        handleFriends(&t, (Cmd){.hit = A});
        assert(t.page == PLAY && !t.p.pets && !t.p.coast && !t.p.xp && !t.p.gold);
        assert(goal(&t) && goal(&t)->site >= 0);
        if (i == 6) {
            assert(spotPin(&t) == ANDARNA && areaPin(&t) == GLASS_COAST);
            t.p.area = PILLOW;
            assert(goal(&t)->site == areaWay(PILLOW, GLASS_COAST)->site);
            t.p.area = GLASS_COAST;
            assert(goal(&t)->site == ANDARNA);
        } else {
            assert(!t.pin && t.p.tracked == stories[i] && hasLead(&t.p, stories[i]));
            assert(journalRow(&t.p, stories[i]) >= 0 && t.save);
            Save kept = safeProfile(&t);
            assert(kept.followFriend == ANDARNA_PET + 1 && !kept.followArea);
            resume(&t, kept);
            TripNote note;
            tripNote(&t, false, &note);
            assert(strstr(note.source, "Andarna") && !strcmp(note.title, questTitle(stories[i])));
            if (!i)
                assert(valid(&t.p));
        }
    }
    puts("PASS four leads to Reed, six steps to the coast and a first visit to Andarna");
}
static void friendPages(void) {
    static Game t;
    for (int met = 0; met < 2; met++)
        for (int pet = 0; pet < ALL_PETS; pet++) {
            Save p = {.hp = 100, .area = FIELD, .z = -8, .flags = ARMED | FORGED | WOOD | BOSS | HATCH | PAID | DEED | FOUND, .puzzle = 3, .weapon = SWORD};
            p.pets = met ? 15u * MET_PET : 0;
            resume(&t, p);
            t.page = BOOK;
            t.bookTab = FRIENDS;
            t.row = HARE;
            handleFriends(&t, (Cmd){.hit = UP});
            assert(t.row == PETS); // The quilt's still one press away
            int seen = 0;
            for (int i = 0; i < FRIEND_PAGES; i++) {
                seen |= 1 << t.row;
                handleFriends(&t, (Cmd){.hit = DOWN});
            }
            assert(seen == (1 << FRIEND_PAGES) - 1 && t.row == PETS);
            for (int i = 0; i < FRIEND_PAGES && t.row != FIRST_LODGER + pet; i++)
                handleFriends(&t, (Cmd){.hit = UP});
            unsigned was = t.p.pets;
            handleFriends(&t, (Cmd){.hit = X});
            assert(t.p.pets == was && !!t.respond == met); // A hello in a book doesn't earn a heart
            bool can = petFindable(&t.p, pet);
            assert(can || (pet == ANDARNA_PET && !met));
            handleFriends(&t, (Cmd){.hit = A});
            assert(t.page == PLAY && t.p.pets == was);
            if (can) {
                assert(spotPin(&t) == petSite(pet));
                Save kept = safeProfile(&t);
                resume(&t, kept);
                assert(spotPin(&t) == petSite(pet));
            } else
                assert(t.p.tracked == Q_KNOCK && hasLead(&t.p, Q_KNOCK) && !t.pin && t.save);
        }
    Save p = {.flags = DEED, .pets = 7u * MET_PET | 4u << BOND | 4u << (BOND + 6) | ON_SHOULDER | WALKIES};
    assert(!petFindable(&p, STELLUM_PET) && petFindable(&p, CLAUDE_PET) && !petFindable(&p, SASHA_PET)); // They're right here
    p.flags = 0, p.pets = 0;
    assert(!petFindable(&p, STELLUM_PET));
}
static void lessons(void) {
    for (int out = 0; out < 2; out++) { // Dry feet, all the way round her, whatever the sea's doing
        Save beach = {.area = GLASS_COAST, .coast = out ? SEA_OUT : 0};
        for (int i = 0; i < 16; i++) {
            float x = sites[ANDARNA].x + 2 * sinf(i * PI / 8), z = sites[ANDARNA].z + 2 * cosf(i * PI / 8);
            assert(!solid(GLASS_COAST, x, z, .34f) && !seaStops(&beach, x, z, .34f));
        }
    }
    // Andarna. Still, brave, kind, and then something wise every day.
    t = (Game){0};
    Save p = {.hp = 100, .area = GLASS_COAST, .flags = ARMED, .weapon = SWORD,
              .ember = EMBER_BITS & ~SEAM_TODAY, .deep = DEEP_BITS};
    p.x = sites[ANDARNA].x, p.z = sites[ANDARNA].z - 1.6f;
    p.coast = ENTERED_COAST;
    assert(valid(&p));
    resume(&t, p);
    steps(2, (Cmd){0});
    int xp = t.p.xp;
    steps(400, (Cmd){0});
    assert(!lessonsLearned(&t.p)); // You have to be introduced
    assert(nearest(&t) == ANDARNA && strstr(petsVisit(&t, ANDARNA), "I am Andarna") && metPet(&t.p, ANDARNA_PET));
    assert(strstr(petsVisit(&t, ANDARNA), "STILL"));
    for (int i = 0; i < 6; i++) {
        steps(120, (Cmd){0});
        steps(12, (Cmd){.x = i % 2 ? 1 : -1});
    }
    assert(!lessonsLearned(&t.p)); // That's fidgeting
    steps(310, (Cmd){0});
    assert(lessonsLearned(&t.p) == 1);
    assert(strstr(petsVisit(&t, ANDARNA), "BRAVE"));
    for (int i = 0; i < 3; i++) {
        assert(lessonsLearned(&t.p) == 1);
        step(&t, (Cmd){.hit = Y, .held = Y});
        steps(90, (Cmd){0});
    }
    assert(lessonsLearned(&t.p) == 2);
    // Finish by talking at the rock. Even the very last coin must
    // leave a playable bank, the lesson learned, and no second gift.
    assert(valid(&t.p));
    for (int room = 0; room <= 1; ++room) {
        Game visit = t;
        visit.p.gold = MAX_COINS - room;
        visit.save = 0;
        assert(nearest(&visit) == ANDARNA && valid(&visit.p));
        step(&visit, (Cmd){.hit = A, .held = A});
        assert(visit.page == TALK && visit.dialog == ANDARNA && visit.save);
        assert(visit.receipt.coins == room && visit.receipt.purseFull == !room);
        assert(visit.p.gold == MAX_COINS && visit.p.xp == t.p.xp + 60);
        Save kept = safeProfile(&visit), back;
        assert(valid(&kept) && writeSave(2, &kept) && load(2, &back) == SLOT_READY);
        assert(sideDone(&back, SIDE_SAGE) && lessonsLearned(&back) == ALL_LESSONS);
        assert(back.gold == MAX_COINS && back.xp == kept.xp);
        resume(&visit, back);
        assert(nearest(&visit) == ANDARNA);
        step(&visit, (Cmd){.hit = A, .held = A});
        assert(visit.page == TALK && visit.dialog == ANDARNA && visit.p.gold == back.gold);
        assert(visit.p.xp == back.xp && !visit.receipt.purseFull && valid(&visit.p));
    }
    assert(strstr(petsVisit(&t, ANDARNA), "Here's a coin") && t.p.gold == 1 && lessonsLearned(&t.p) == 2);
    assert(strstr(petsVisit(&t, ANDARNA), "KIND") && t.p.gold == 2 && lessonsLearned(&t.p) == ALL_LESSONS);
    assert(t.p.xp >= xp + 90 && sideDone(&t.p, SIDE_SAGE) && validPets(&t.p));
    const char *line = NULL;
    for (int day = 0; day < 400; day++) { // She'll always point at somebody who's waiting
        t.p.sunrises = day;
        line = petsVisit(&t, ANDARNA);
        if (strlen(line) > 157)
            fprintf(stderr, "%zu: %s\n", strlen(line), line);
        assert(strlen(line) <= 157 && t.p.gold == 2);
    }
    puts("PASS three lessons from a very small dragon");
}
// The last starbloom is picked. Wait at the bend with each possible
// helper, then all three. Looking at something never counts as using it.
static void listenAtBend(void) {
    for (int who = FIND_REED; who <= FIND_DOG; ++who) {
        t = (Game){0};
        Save p = owner;
        p.flags |= COMPANION | FAVOR | REED;
        p.pets = 7u * MET_PET | 4u << BOND | 4u << (BOND + 3) | 4u << (BOND + 6) | WALKIES;
        p.resting = who == FIND_REED ? 0 : who == FIND_CINDER ? 1 : 3;
        p.area = FIELD;
        p.x = -14;
        p.z = 17;
        p.tracked = Q_LAMP;
        p.picked = 15;
        p.herbs = 2;
        p.guideChoice = GUIDE_PATHFINDER;
        resume(&t, p);
        steps(48, (Cmd){0});
        assert(t.page == PLAY && goal(&t)->site == LANTERN && t.target < 0);
        lightTheWay(&t);
        steps(110, (Cmd){0});
        const Buddy *pet = t.party.pet + (who == FIND_REED ? HARE : BELLWING);
        float x = who == FIND_DOG ? t.pets.dog.x : pet->x;
        float z = who == FIND_DOG ? t.pets.dog.z : pet->z;
        float face = who == FIND_DOG ? t.pets.dog.yaw : pet->yaw;
        float to = atan2f(sites[LANTERN].x - x, sites[LANTERN].z - z);
        float want = 0;
        assert(companionGlance(&t, who, x, z, &want) && fabsf(to - want) < .001f);
        assert(fabsf(remainderf(face - to, 2 * PI)) < (who == FIND_DOG ? .35f : .06f));
        for (int other = who + 1; other <= FIND_DOG; ++other)
            assert(!companionGlance(&t, other, x, z, &want));
        assert(t.target < 0 && t.p.herbs == p.herbs && t.p.x == p.x && t.p.z == p.z);
        t.braid.ahead = 1;
        assert(!companionGlance(&t, who, x, z, &want));
        t.braid.ahead = 0;
        t.fight.conflict = true;
        assert(!companionGlance(&t, who, x, z, &want));
        t.fight.conflict = false;
        t.p.guideChoice = GUIDE_EXPLORER;
        assert(!companionGlance(&t, who, x, z, &want));
        t.p.guideChoice = GUIDE_HAND;
        assert(companionGlance(&t, who, x, z, &want));
        t.moving = 1;
        assert(!companionGlance(&t, who, x, z, &want));
        t.moving = 0;
        t.target = HERB3;
        assert(!companionGlance(&t, who, x, z, &want));
        t.target = -1;
        t.p.x += 5;
        assert(!companionGlance(&t, who, x + 5, z, &want));
    }
    puts("PASS Reed listens, Cinder banks and Sasha turns at heel on request");
}
static void walks(void) {
    // Through every sort of door she's still there, and never inside a wall.
    t = (Game){0};
    Save p = owner;
    p.pets = 7u * MET_PET | 4u << BOND | 4u << (BOND + 3) | 4u << (BOND + 6) | WALKIES | ON_SHOULDER;
    p.area = FIELD, p.x = 8, p.z = -25;
    resume(&t, p);
    steps(30, (Cmd){0});
    for (int a = 0; a < 4; a++) {
        static const int place[] = {HOME, BIG_ROOM, FIELD, BACK_YARD};
        enter(&t, place[a], place[a] == BIG_ROOM ? -5.2f : place[a] == FIELD ? 8 : 0, place[a] == BIG_ROOM ? -4.2f : place[a] == HOME ? -2 : place[a] == FIELD ? -25 : -7);
        steps(200, (Cmd){0});
        assert(dist(t.pets.dog.x - t.p.x, t.pets.dog.z - t.p.z) < 3 && t.p.hp == 100);
    }
    assert(!petsOpen(&t.p, SASHA) && !petsOpen(&t.p, DOG_BALL) && !petsOpen(&t.p, STELLUM) && petsOpen(&t.p, NUT_JAR));
    puts("PASS there and back with a dog and a parrot. Macaw");
}
// Nobody's feet slide, nobody's legs stop before the rest of them does, and nobody hangs in the air
static void onTheirFeet(void) {
    float slid = 0, went = 0;
    int strides = 0, still = 0;
    for (int way = 0; way < 3; way++) { // A stroll, a walk and a run, round and round
        t = (Game){0};
        Save p = owner;
        p.pets = 7u * MET_PET | 4u << BOND | 4u << (BOND + 3) | 4u << (BOND + 6) | WALKIES | ON_SHOULDER;
        p.area = FIELD, p.x = -2, p.z = -26;
        resume(&t, p);
        for (int i = 0; i < 1500; i++) {
            float x = t.pets.dog.x, z = t.pets.dog.z, step_ = t.pets.dog.step, turn = i * (way == 2 ? .012f : .02f);
            bool rest = i % 500 > 400;
            t.notice = 0;
            step(&t, rest ? (Cmd){0} : (Cmd){.x = (way ? 1 : .4f) * sinf(turn), .z = (way ? 1 : .4f) * cosf(turn), .held = way == 2 ? SPRINT : 0});
            float moved = dist(t.pets.dog.x - x, t.pets.dog.z - z), phase = t.pets.dog.step - step_, pace = t.pets.dog.pace;
            if (moved > 1) // Through a door
                continue;
            DogGait d = dogGait(pace);
            // How far a paw that's on the ground goes backward under her, and how far she went over it
            float back = 2 * d.reach * 1.4f * phase / (2 * PI * d.down);
            if (moved > .001f) {
                assert(phase > 0 && pace > .06f); // Never without her legs
                went += moved, slid += fmaxf(0, moved - back);
                strides++;
            }
            still = moved > .001f || phase > 0 ? 0 : still + 1;
            assert(still < 40 || pace < .06f); // And never with them, standing still
        }
    }
    if (strides < 1500 || slid > .06f * went)
        fprintf(stderr, "Sasha took %d steps and slid %.2f m of %.1f\n", strides, slid, went);
    assert(strides > 1500 && slid <= .06f * went);

    // Whatever page you turn to, she gets where she was flying to
    static const int pages[] = {PLAY, TALK, BOOK, SHOP};
    for (unsigned i = 0; i < COUNT(pages); i++) {
        t = (Game){0};
        Save p = owner;
        p.pets = 7u * MET_PET;
        p.area = BIG_ROOM, p.x = 0, p.z = 0;
        resume(&t, p);
        steps(3, (Cmd){0});
        t.page = pages[i], t.dialog = BIG_OUT;
        t.pets.bird.was = 0, t.pets.bird.perch = 2, t.pets.bird.flying = FLIGHT_TICKS, t.pets.bird.left = 500;
        t.pets.dog.pace = 1;
        for (int k = 0; k <= FLIGHT_TICKS; k++)
            petsTick(&t);
        assert(!t.pets.bird.flying && (pages[i] == PLAY || t.pets.dog.pace < .06f)); // At home she is out in the yard
    }
    puts("PASS no paw slides, no leg stops early, and nobody hangs in the air");
}
void petsChecks(void) {
    onTheirFeet();
    records();
    words();
    days();
    anotherThrow();
    wordsAndDeeds();
    friendPages();
    askingAround();
    lessons();
    listenAtBend();
    walks();
}
