#include "conversations.h"
#include "pilot.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Um, end to end. The cards never cheat, the needle never lies, and nobody has to fight a rabbit.
enum { ISLES_DONE = LOOKED_UP * 2 - 1, POT_DONE = FIFTH_UP * 2 - 1, SEA_DONE = (SAW_HIGH_TIDE * 2 - 1) | FOUND_SIXTH | SIXTH_UP, PLAY_DONE = (IN_LINE * 2 - 1) | FOUND_SEVENTH | SEVENTH_UP, TOPSY_DONE = (SAW_TOPSIDE * 2 - 1) | FOUND_EIGHTH | EIGHTH_UP,
       ALL_OF_IT = SAW_CUPBOARD * 2 - 1, JUST_MET = MET_WHATSERNAME * 2 - 1 };
static Save tongue(unsigned um, int area, float x, float z) { // Eight stars up, and a feeling
    Save p = {.hp = 100, .area = area, .x = x, .z = z, .xp = 900, .flags = ARMED | BOSS | HATCH | PAID | DEED, .puzzle = 3, .weapon = SWORD,
              .knock = ENTERED_BOUGH | MET_JOSS, .frost = FROST_KNOWN, .crypt = CRYPT_BITS, .briar = BRIAR_BITS, .wild = WILD_BITS, .court = COURT_BITS,
              .inn = INN_OPENED | (CELLAR_HOARD * 2 - READ_CELLAR) | (HIRED_FIG * 2 - 1), .hold = HOLD_BITS, .march = MARCH_BITS, .marchSites = MARCH_SIGHTS,
              .choir = (CHOIR_BITS & ~BELL_CHOSEN) | BELL_HOME, .ember = EMBER_BITS & ~SEAM_TODAY, .deep = DEEP_BITS, .coast = COAST_BITS, .city = CITY_BITS,
              .table = TABLE_BITS & ~RETURNED_HOURS, .sunrises = 1, .snow = MET_YARA | WOKE_RIME | RANG_GONG, .suns = SUNS_ALL, .isles = ISLES_DONE, .teapot = POT_DONE, .wave = SEA_DONE, .playtime = PLAY_DONE, .topsy = TOPSY_DONE, .um = um};
    return p;
}
static void shut(void) {
    for (int i = 0; i < 12 && g.page == TALK; i++)
        press(B);
    assert(g.page == PLAY);
}
static void hear(int site, const char *words) {
    press(A);
    if (g.page != TALK || g.dialog != site || (words && !strstr(g.msg, words)))
        fprintf(stderr, "At %d wanted '%s'. Page %d, dialog %d, '%s', nearest %d, at %.1f %.1f\n", site, words ? words : "", g.page, g.dialog, g.msg, nearest(&g), g.p.x, g.p.z);
    assert(g.page == TALK && g.dialog == site && (!words || strstr(g.msg, words)) && strlen(g.msg) <= 157);
}
static void headFor(float x, float z, float stop, unsigned hit) {
    float dx = x - g.p.x, dz = z - g.p.z, d = fmaxf(.01f, dist(dx, dz)), c = cosf(g.p.yaw), q = sinf(g.p.yaw), k = d > stop ? 1 : 0;
    cmd((Cmd){.x = k * (dx * c - dz * q) / d, .z = k * (dx * q + dz * c) / d, .hit = hit});
}
static void flyTo(int area, const char *picture) { // Whichever line of the menu it's on
    if (g.page == POT_CHOICE) {
        int at[POT_PLACES], n = potPlaces(&g.p, at);
        for (int i = 0; i < n && at[g.row] != area; i++)
            press(DOWN);
        assert(at[g.row] == area);
        if (picture)
            mark(picture);
        press(A);
    }
    assert(potFlying(&g) && g.p.area == area && valid(&g.p));
    pauseSteps(200);
    press(B);
    assert(g.page == PLAY);
}
static int siteOf(const Task *t) {
    return t ? t->site : -1;
}
static void turnThemAll(bool pictures) { // Just go where the needle says. It's got a good memory
    int turned = 0;
    while (!umBack(&g.p)) {
        const unsigned before = g.p.um;
        const int tries = g.um.tries, i = siteOf(goal(&g)) - UM_CARD;
        assert(i >= 0 && i < UM_CARDS && ++turned < 20);
        strollTo(UM_CARD + i);
        press(A);
        if (g.page == TALK) {
            assert(g.p.um != before && strlen(g.msg) <= 157);
            pauseSteps(BLOOM_TICKS * 5 / 9);
            if (pictures && umBack(&g.p))
                mark("allOfIt");
            else if (pictures && !(before & ALL_BACK))
                mark("twoTheSame");
            shut();
            if (pictures && !(before & ALL_BACK)) {
                pauseSteps(BLOOM_TICKS + 10);
                go(0, -6.4f);
                look(0, 6, -.1f);
                pauseSteps(20);
                mark("aQuarterOfIt");
            }
        } else if (pictures && g.um.tries > tries && tries == 0) {
            pauseSteps(CARD_TURN + 6);
            mark("notTheSame");
        }
    }
    assert(ownsFinery(&g.p, PROPELLER_CAP));
}
// From Nought to the ninth star, by way of a very small name
void umWalk(bool neighbor) {
    assert(completed(&g.p, Q_TOPSY) && !g.p.um && g.p.area == STARLESS && valid(&g.p) && !completed(&g.p, Q_UM));
    go(-.9f, 3.4f);
    look(sites[NOUGHT].x, sites[NOUGHT].z, .06f);
    hear(NOUGHT, "tip of my tongue");
    shut();
    assert(g.p.tracked == Q_UM && g.p.um == ASKED_UM && goal(&g)->site == POT_STEP);
    go(-3, .8f);
    go(-5, 2.8f);
    look(-4.4f, 5, .06f);
    use(POT_STEP);
    strollTo(POT_WHEEL);
    press(A);
    assert(g.page == POT_CHOICE);
    flyTo(UM, "justSayUm");
    pauseSteps(170);
    go(.6f, -9);
    look(0, 5, -.12f);
    pauseSteps(30);
    mark("um");
    strollTo(CUPBOARD_DOOR); // Not yet
    hear(CUPBOARD_DOOR, "won't open");
    shut();
    strollTo(WHATSERNAME);
    hear(WHATSERNAME, "I'm Whatsername");
    mark("whatsername");
    shut();
    if (neighbor) {
        strollTo(DOOHICKEY);
        hear(DOOHICKEY, "I'm Doohickey");
        shut();
        strollTo(SOANDSO);
        hear(SOANDSO, "Mr. So-and-So");
        mark("differentThursday");
        shut();
    }
    turnThemAll(true);
    pauseSteps(BLOOM_TICKS);
    strollTo(WHATSERNAME);
    hear(WHATSERNAME, NULL);
    shut();
    assert(goal(&g)->site == CUPBOARD_DOOR);
    strollTo(CUPBOARD_DOOR);
    use(CUPBOARD_DOOR);
    assert(g.p.area == BACK_CUPBOARD && g.p.um & SAW_CUPBOARD && valid(&g.p));
    pauseSteps(40);
    mark("biggerInside");
    for (int i = 0; i <= STAR_BOX; i++) {
        assert(goal(&g)->site == LOST_BOX + i);
        strollTo(LOST_BOX + i);
        hear(LOST_BOX + i, (const char *const[]){"COLD", "WARMER", "HOT", "You came!"}[i]);
        if (i >= STAR_BOX - 1)
            pauseSteps(24), mark(i == STAR_BOX ? "youCameForMe" : "youreHot");
        shut();
    }
    strollTo(DUST_SIGN);
    hear(DUST_SIGN, "DANGER");
    shut();
    go(.9f, 2.6f);
    look(-3, 11, -.04f);
    pauseSteps(60);
    mark("underTheRug");
    strollTo(CUPBOARD_OUT);
    use(CUPBOARD_OUT);
    strollTo(DOOHICKEY);
    hear(DOOHICKEY, "FLOPS");
    shut();
    strollTo(CUPBOARD_DOOR);
    use(CUPBOARD_DOOR);
    strollTo(DUST_SIGN);
    hear(DUST_SIGN, "That's ME");
    shut();
    assert(g.p.um & NAMED_BUNNY && !(g.p.um & HAS_LABEL) && valid(&g.p));
    pauseSteps(STILL_TICKS + 60);
    strollTo(BUNNY_FRIEND);
    hear(BUNNY_FRIEND, NULL);
    mark("flops");
    shut();
    strollTo(BUTTON_TIN);
    hear(BUTTON_TIN, "button tin");
    shut();
    strollTo(CUPBOARD_OUT);
    use(CUPBOARD_OUT);
    assert(g.p.area == UM);
    if (neighbor) {
        strollTo(SOANDSO);
        hear(SOANDSO, "hat");
        mark("hatAfterAll");
        shut();
    }
    strollTo(UM_POT);
    press(A);
    flyTo(STARLESS, NULL);
    go(-3, .8f);
    go(-.9f, 3.4f);
    look(sites[NOUGHT].x, sites[NOUGHT].z, .06f);
    hear(NOUGHT, "EVERYBODY");
    shut();
    assert(completed(&g.p, Q_UM) && g.um.rising > 0);
    look(-1.2f, 6, -.2f);
    pauseSteps(44);
    mark("numberNine");
    pauseSteps(RISING_TICKS);
    Save kept = safeProfile(&g), back;
    assert(valid(&kept) && writeSave(g.slot, &kept) && load(g.slot, &back) == SLOT_READY && back.um == g.p.um);
    puts("PASS four pairs, a very big cupboard, and the star who went first");
}
static void fightBunny(int mode, int hp) {
    Save p = tongue(ALL_OF_IT, BACK_CUPBOARD, 0, 5.4f);
    p.hp = hp;
    p.tea = 3;
    resume(&g, p);
    g.opt.mode = mode;
    assert(!tuneHeard(&g.p, M_BUNNYHOP));
    int hides = 0, wasUnder = 0, pops = 0;
    for (int n = 0; n < 24000 && g.enemy[BUNNY_FOE].hp > 0; n++) {
        Enemy *e = g.enemy + BUNNY_FOE;
        hides += g.um.under && !wasUnder;
        pops += !g.um.under && wasUnder;
        wasUnder = g.um.under;
        assert(!solid(BACK_CUPBOARD, g.p.x, g.p.z, .3f) && !(g.um.under && e->wind));
        if (g.page != PLAY)
            press(B);
        else if (g.p.hp < 55 && g.p.tea)
            drinkTea();
        else if (e->wind && e->wind < 10 && g.energy > 20 && dist(e->x - g.p.x, e->z - g.p.z) < 5)
            headFor(g.p.x - (e->x - g.p.x), g.p.z - (e->z - g.p.z), .1f, B);
        else
            headFor(e->x, e->z, 1.9f, n % 6 == 0 ? X : 0);
        if (g.p.area != BACK_CUPBOARD)
            break;
    }
    fprintf(stderr, "     mode %d, entry %d, the Dust Bunny has %d left, traveler %d, %d cups, hid %d times and popped out %d\n", mode, hp, g.enemy[BUNNY_FOE].hp, g.p.hp, g.p.tea, hides, pops);
    assert(g.p.um & BEAT_BUNNY && hides > 1 && pops > 1 && valid(&g.p) && research(&g.p, LEAF_BUNNY) == FIELD_NOTE);
    for (int n = DUST_FOES; n < DUST_END; n++)
        assert(g.enemy[n].hp <= 0);
    assert(tuneHeard(&g.p, M_BUNNYHOP));
    assert(hp == 100 || g.p.tea < 3);
}

void umChecks(void) {
    // The bits come in the right order, or not at all
    for (unsigned k = 0; k <= UM_BITS; k++) {
        Save p = tongue(k, FIELD, 0, -27);
        bool calm = k & (BEAT_BUNNY | NAMED_BUNNY);
        bool fine = !k || (k & ASKED_UM && (k == ASKED_UM || k & SAW_UM) && (!(k & ALL_BACK) || k & MET_WHATSERNAME) && (!(k & SAW_CUPBOARD) || (k & ALL_BACK) == ALL_BACK) &&
                           (!(k & (FOUND_NINTH | SAW_BUNNY)) || k & SAW_CUPBOARD) && (!(k & HAS_LABEL) || (k & SAW_BUNNY && !calm)) && (!calm || k & SAW_BUNNY) &&
                           !(k & BEAT_BUNNY && k & NAMED_BUNNY) && (!(k & BUTTONS_FOUND) || calm) && (!(k & NINTH_UP) || k & FOUND_NINTH));
        assert(validUm(&p) == fine);
    }
    Save p = tongue(UM_BITS + 1, FIELD, 0, -27);
    assert(!valid(&p));
    p = tongue(ASKED_UM, FIELD, 0, -27);
    p.topsy = TOPSY_DONE & ~EIGHTH_UP;
    assert(!valid(&p)); // Number eight first
    p = tongue(ASKED_UM, UM, 0, -11);
    assert(!valid(&p));
    p = tongue(CAKES_BACK * 2 - 1, BACK_CUPBOARD, 0, -18);
    assert(!valid(&p)); // Not till you've opened it
    // Two of each, and never two the same next to one another
    int each[UM_KINDS] = {0};
    for (int i = 0; i < UM_CARDS; i++) {
        each[umCards[i]]++;
        assert(umCards[i] != umCards[(i + 1) % UM_CARDS]);
    }
    for (int k = 0; k < UM_KINDS; k++)
        assert(each[k] == 2);
    // Follow the needle from any two cards you like, and it's never more than sixteen more
    int longest = 0;
    for (int first = 0; first < UM_CARDS; first++)
        for (int second = 0; second < UM_CARDS; second++) {
            static Game t;
            t = (Game){.page = PLAY, .p = tongue(JUST_MET, UM, 0, 0)};
            t.p.tracked = Q_UM;
            umVisit(&t, UM_CARD + first), umVisit(&t, UM_CARD + second);
            int turns = 0;
            for (; !umBack(&t.p); turns++) {
                const Task *now = umNow(&t) ? umNow(&t) : &umChapter(&t.p)->task;
                assert(turns < 17 && !(t.p.um >> (3 + umCards[now->site - UM_CARD]) & 1));
                const char *said = umVisit(&t, now->site);
                assert(!said || strlen(said) <= 157);
                if (turns % 3 == 0) // Hurrying and waiting are both all right
                    for (int k = 0; k < CARD_TICKS + 2; k++)
                        t.page = PLAY, umTick(&t);
            }
            longest = turns > longest ? turns : longest;
            assert(valid(&t.p));
        }
    // And any old how, for as long as you like. Nothing you've found ever goes away again
    unsigned dice = 7;
    for (int round = 0; round < 60; round++) {
        static Game t;
        t = (Game){.page = PLAY, .p = tongue(JUST_MET, UM, 0, 0)};
        int turns = 0;
        for (unsigned had = 0; !umBack(&t.p) && turns < 4000; turns++) {
            dice = dice * 1103515245u + 12345u;
            umVisit(&t, UM_CARD + (dice >> 16) % UM_CARDS);
            assert((t.p.um & had) == had && valid(&t.p));
            assert(!t.um.up[1] || umCards[t.um.up[0] - 1] != umCards[t.um.up[1] - 1]);
            had = t.p.um;
            for (unsigned k = 0; k < (dice >> 8) % 200; k++)
                t.page = PLAY, umTick(&t);
        }
        assert(umBack(&t.p));
    }
    fprintf(stderr, "     following the needle never takes more than %d cards\n", longest);
    // Every box is as warm as it says
    const UmThing *star = cupThings + STAR_BOX;
    for (int i = 0; i < LOST_BOXES; i++) {
        static Game t;
        t = (Game){.page = PLAY, .p = tongue(ALL_OF_IT, BACK_CUPBOARD, 0, -18)};
        const char *said = umVisit(&t, LOST_BOX + i);
        float far = dist(cupThings[i].x - star->x, cupThings[i].z - star->z);
        assert(strlen(said) <= 157 && strstr(said, i == STAR_BOX ? "You came!" : far > 16 ? "COLD" : far > 14 ? "Colder" : far > 8.8f ? "WARMER" : "HOT"));
        assert(!!(t.p.um & FOUND_NINTH) == (i == STAR_BOX));
    }
    // Anybody can walk, run or jump all day and stay on, in the gray or in the cupboard
    for (int area = UM; area <= BACK_CUPBOARD; area++)
        for (int k = 0; k < 24; k++) {
            p = tongue(ALL_OF_IT, area, 0, area == UM ? -9 : -15);
            p.yaw = k * PI / 12;
            resume(&g, p);
            for (int n = 0; n < 600; n++) {
                step(&g, (Cmd){.z = n < 420, .held = SPRINT, .hit = n % 60 == 30 ? Y : 0});
                assert(area == UM ? dist(g.p.x, g.p.z) < UM_ROUND : fabsf(g.p.x) < CUP_WIDE && fabsf(g.p.z) < CUP_DEEP);
                if (g.page != PLAY)
                    break;
            }
            Save kept = safeProfile(&g);
            assert(valid(&kept) && !solid(area, kept.x, kept.z, .3f));
        }
    // The gold line, in all three modes. Nothing goes over it, either way
    for (int mode = 0; mode < 3; mode++)
        for (int at = -1; at <= 1; at++) {
            resume(&g, tongue(ALL_OF_IT, BACK_CUPBOARD, 2.4f * at, DUST_LINE - 1.6f));
            g.opt.mode = mode;
            int hp = g.enemy[BUNNY_FOE].hp;
            assert(hostile(&g, BUNNY_FOE) && g.um.under);
            for (int i = 0; i < 1500; i++) {
                step(&g, (Cmd){0});
                for (int n = DUST_FOES; n < DUST_END; n++)
                    assert(g.enemy[n].hp <= 0 || g.enemy[n].z > DUST_LINE);
                assert(g.p.hp == 100);
            }
            strike(&g, BUNNY_FOE, BOW, 60);
            assert(g.enemy[BUNNY_FOE].hp == hp && g.um.under);
        }
    // Keep the original Adventure fight. Repeat the whole room from
    // below the quick-use threshold on each difficulty.
    fightBunny(1, 100);
    for (int mode = 0; mode < 3; ++mode)
        fightBunny(mode, 54);
    // Either way it's the same rabbit, and the same tin, once
    for (int way = 0; way < 2; way++) {
        resume(&g, tongue(ALL_OF_IT | SAW_BUNNY | (way ? BEAT_BUNNY : NAMED_BUNNY), BACK_CUPBOARD, 0, 5.4f));
        assert(!hostile(&g, BUNNY_FOE) && !g.um.under);
        strollTo(BUNNY_FRIEND);
        hear(BUNNY_FRIEND, NULL);
        shut();
        strollTo(BUTTON_TIN);
        int gold = g.p.gold;
        hear(BUTTON_TIN, "tooth");
        shut();
        assert(g.p.gold == gold + 55 && stock(&g.p, SKY_GLASS) == 2);
        hear(BUTTON_TIN, "spare");
        shut();
        assert(g.p.gold == gold + 55);
    }
    // You can finish the story and never go near the gold line
    resume(&g, tongue(JUST_MET, UM, 0, -9));
    g.p.tracked = Q_UM;
    turnThemAll(false);
    strollTo(CUPBOARD_DOOR);
    use(CUPBOARD_DOOR);
    strollTo(LOST_BOX + STAR_BOX); // Straight to it, if you like
    hear(LOST_BOX + STAR_BOX, "You came!");
    shut();
    assert(!(g.p.um & SAW_BUNNY) && g.p.hp == 100 && goal(&g)->site == CUPBOARD_OUT);
    // Leave with one card turned over. It's turned back when you come back, and what's found stays found
    resume(&g, tongue(JUST_MET | BOATS_BACK, UM, 0, -9));
    strollTo(UM_CARD);
    press(A);
    assert(g.um.up[0] == 1);
    Save kept = safeProfile(&g);
    resume(&g, kept);
    assert(!g.um.up[0] && valid(&g.p) && g.p.um == (JUST_MET | BOATS_BACK));
    // Everywhere that the teapot goes, from everywhere it stops
    static const int from[] = {SEA_POT, HALF_POT, POT_WHEEL, PLAY_POT, TOPSY_POT, UM_POT};
    for (int i = 0; i < COUNT(from); i++) {
        p = tongue(ALL_OF_IT | FOUND_NINTH | NINTH_UP, sites[from[i]].area, 0, from[i] == POT_WHEEL ? -3 : from[i] == HALF_POT ? -9 : -11.2f);
        assert(valid(&p));
        int at[POT_PLACES], n = potPlaces(&p, at);
        assert(n == 5 && n <= POT_PLACES);
        for (int k = 0; k < n; k++) {
            resume(&g, p);
            strollTo(from[i]);
            press(A);
            assert(g.page == POT_CHOICE);
            flyTo(at[k], NULL);
            assert(!solid(at[k], g.p.x, g.p.z, .32f));
        }
    }
    // Everybody, three times round, says something that fits. Before, during and after
    static const int island[] = {WHATSERNAME, DOOHICKEY, SOANDSO};
    static const int inside[] = {LOST_BOX, LOST_BOX + 1, LOST_BOX + 2, LOST_BOX + 3, LOST_BOX + 4, DUST_SIGN};
    static const unsigned when[] = {SAW_UM * 2 - 1, JUST_MET, JUST_MET | TRAINS_BACK, CAKES_BACK * 2 - 1, ALL_OF_IT | FOUND_NINTH | SAW_BUNNY | NAMED_BUNNY | NINTH_UP};
    for (int w = 0; w < COUNT(when); w++) {
        resume(&g, tongue(when[w], UM, 0, -9));
        for (int i = 0; i < COUNT(island) * 3; i++) {
            strollTo(island[i % COUNT(island)]);
            hear(island[i % COUNT(island)], NULL);
            shut();
        }
    }
    for (int w = 0; w < 2; w++) {
        resume(&g, tongue(w ? when[4] : (unsigned)ALL_OF_IT, BACK_CUPBOARD, 0, -17));
        for (int i = 0; i < COUNT(inside) * 3; i++) {
            strollTo(inside[i % COUNT(inside)]);
            hear(inside[i % COUNT(inside)], NULL);
            shut();
        }
    }
    puts("PASS 64 ways to start with the cards, five boxes, and a rabbit that only wanted its name back");
}
