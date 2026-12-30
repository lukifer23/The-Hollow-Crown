#include "conversations.h"
#include "pilot.h"
#include "mixer.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// Here I come, end to end. Being found never spoils it, and nobody has to fight a secret.
enum { ISLES_DONE = LOOKED_UP * 2 - 1, POT_DONE = FIFTH_UP * 2 - 1, SEA_DONE = (SAW_HIGH_TIDE * 2 - 1) | FOUND_SIXTH | SIXTH_UP, PLAY_DONE = (IN_LINE * 2 - 1) | FOUND_SEVENTH | SEVENTH_UP, TOPSY_DONE = (SAW_TOPSIDE * 2 - 1) | FOUND_EIGHTH | EIGHTH_UP,
       UM_DONE = (SAW_CUPBOARD * 2 - 1) | FOUND_NINTH | NINTH_UP, ALL_HERE = ASKED_SKY | ALL_INVITED, IN_THE_DARK = ALL_HERE | SAW_DARK, ALL_OUT = IN_THE_DARK | HID_WELL | COUNTED_TEN };
static Save nine(unsigned sky, int area, float x, float z) { // Nine stars up, and it's very quiet
    Save p = {.hp = 100, .area = area, .x = x, .z = z, .xp = 900, .flags = ARMED | BOSS | HATCH | PAID | DEED, .puzzle = 3, .weapon = SWORD,
              .knock = ENTERED_BOUGH | MET_JOSS, .frost = FROST_KNOWN, .crypt = CRYPT_BITS, .briar = BRIAR_BITS, .wild = WILD_BITS, .court = COURT_BITS,
              .inn = INN_OPENED | (CELLAR_HOARD * 2 - READ_CELLAR) | (HIRED_FIG * 2 - 1), .hold = HOLD_BITS, .march = MARCH_BITS, .marchSites = MARCH_SIGHTS,
              .choir = (CHOIR_BITS & ~BELL_CHOSEN) | BELL_HOME, .ember = EMBER_BITS & ~SEAM_TODAY, .deep = DEEP_BITS, .coast = COAST_BITS, .city = CITY_BITS,
              .table = TABLE_BITS & ~RETURNED_HOURS, .sunrises = 1, .snow = MET_YARA | WOKE_RIME | RANG_GONG, .suns = SUNS_ALL, .isles = ISLES_DONE, .teapot = POT_DONE, .wave = SEA_DONE, .playtime = PLAY_DONE, .topsy = TOPSY_DONE, .um = UM_DONE, .skyful = sky};
    if (sky & DREW_US)
        packUs(&p, (const signed char[US_STARS]){21, 11, 22, 24, 15, 25, 45, 41, 31}, 14);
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
static void flyTo(int area, const char *picture) {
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
// Whichever way keeps a rock in between for longest. They only go round, so anybody who watches could do it
static void hideWell(const char *picture) {
    static Game t;
    float tx = g.p.x, tz = g.p.z;
    for (int n = 0; g.skyful.hiding; n++) {
        assert(n < HIDE_TICKS + 10 && g.page == PLAY && valid(&g.p));
        if (n % 12 == 0) {
            float best = -1;
            for (int k = 0; k <= 32; k++) {
                const float a = k * PI / 8, r = k == 32 ? 0 : k < 16 ? 1.4f : 3.2f, x = g.p.x + r * sinf(a), z = g.p.z + r * cosf(a);
                if (z > DARK_LINE - 1 || solid(DARK_BIT, x, z, .4f) || solid(DARK_BIT, (x + g.p.x) / 2, (z + g.p.z) / 2, .4f))
                    continue;
                t.skyful = g.skyful;
                float ok = 0;
                for (int ahead = 0; ahead < 200; ahead += 8) {
                    t.skyful.hiding = g.skyful.hiding - ahead > 1 ? g.skyful.hiding - ahead : 1;
                    const float u = r > 0 ? fminf(1, ahead * .055f / r) : 1;
                    t.p.x = g.p.x + (x - g.p.x) * u, t.p.z = g.p.z + (z - g.p.z) * u;
                    float near = 99;
                    for (int i = 0; i < SEEKERS; i++) {
                        float sx, sz, face;
                        seekerAt(&t, i, &sx, &sz, &face);
                        near = fminf(near, dist(sx - t.p.x, sz - t.p.z));
                        if (seekerSees(&t, i))
                            near = -20;
                    }
                    ok += near < 0 ? near : fminf(near, 7) * .2f;
                }
                ok -= .02f * r;
                if (best < ok || best == -1)
                    best = ok, tx = x, tz = z;
            }
        }
        headFor(tx, tz, .25f, 0);
        if (picture && n == 700)
            mark(picture);
    }
}
static void countToTen(bool pictures) {
    static const char *const word[] = {"ONE", "TWO", "THREE", "FOUR", "FIVE", "SIX", "SEVEN", "EIGHT", "NINE"};
    for (int i = 0; i < COUNT(word); i++) {
        press(A);
        assert(g.page == PLAY && g.skyful.count == i + 1 && strstr(g.msg, word[i]) && !(g.p.skyful & COUNTED_TEN));
        if (pictures && i == 3)
            pauseSteps(14), mark("sayItWithUs");
        pauseSteps(20);
    }
    hear(COUNT_STOOL, "HERE I COME");
    if (pictures)
        pauseSteps(RISING_TICKS * 3 / 5);
}
static void drawUs(const signed char at[US_STARS], int name, bool pictures) {
    press(A);
    assert(g.page == STAR_PAGE && !g.skyful.placed);
    for (int i = 0; i < US_STARS; i++) {
        while (g.skyful.cell % US_WIDE != at[i] % US_WIDE)
            press(at[i] % US_WIDE > g.skyful.cell % US_WIDE ? RIGHT : LEFT);
        while (g.skyful.cell / US_WIDE != at[i] / US_WIDE)
            press(at[i] / US_WIDE > g.skyful.cell / US_WIDE ? DOWN : UP);
        press(A);
        assert(g.skyful.placed == i + 1);
        if (pictures && i == 6)
            mark("joinThemUp");
    }
    while (g.skyful.name != name)
        press(DOWN);
    if (pictures)
        mark("whatsItCalled");
    press(A);
    assert(g.page == PLAY && g.p.skyful & DREW_US && valid(&g.p));
}
// From Nought to a skyful, by way of everybody
void skyfulWalk(void) {
    static const int who[SKY_GUESTS] = {MIZZLE, BILGE, POCKETS, OVERHEAD, DOOHICKEY}, stop[SKY_GUESTS] = {HALFWAY, DRIP_END, DAWDLE, TOPSY, UM}, pot[SKY_GUESTS] = {HALF_POT, SEA_POT, PLAY_POT, TOPSY_POT, UM_POT};
    static const char *const say[SKY_GUESTS] = {"nine sheep fall over", "PAAARP", "school bell", "GOODBYE", "train whistle"};
    assert(completed(&g.p, Q_UM) && !g.p.skyful && g.p.area == STARLESS && valid(&g.p) && !completed(&g.p, Q_SKYFUL));
    go(-.9f, 3.4f);
    look(sites[NOUGHT].x, sites[NOUGHT].z, .06f);
    hear(NOUGHT, "said the next bit");
    shut();
    assert(g.p.tracked == Q_SKYFUL && g.p.skyful == ASKED_SKY && goal(&g)->site == POT_STEP && nearest(&g) != DARK_GAP);
    go(-3, .8f);
    go(-5, 2.8f);
    look(-4.4f, 5, .06f);
    use(POT_STEP);
    strollTo(POT_WHEEL);
    for (int i = 0; i < SKY_GUESTS; i++) {
        press(A);
        flyTo(stop[i], NULL);
        assert(goal(&g)->site == who[i]);
        strollTo(who[i]);
        hear(who[i], say[i]);
        if (i == 0)
            pauseSteps(24), mark("somethingLoud");
        shut();
        assert(g.p.skyful & INVITED << i && valid(&g.p));
        strollTo(pot[i]);
    }
    press(A);
    flyTo(STARLESS, NULL);
    go(.6f, -3.1f);
    look(0, 4, -.06f);
    pauseSteps(20);
    mark("everybodyCame");
    go(1.6f, 1.2f);
    go(1.4f, 3.2f);
    strollTo(DARK_GAP);
    assert(goal(&g)->site == DARK_GAP);
    use(DARK_GAP);
    assert(g.p.area == DARK_BIT && g.p.skyful & SAW_DARK && goal(&g)->site == READY_STAR && valid(&g.p));
    pauseSteps(30);
    mark("theDarkBit");
    strollTo(HUSH_SIGN);
    hear(HUSH_SIGN, "DANGER");
    shut();
    go(1.2f, 3.2f);
    look(0, 12, -.04f);
    pauseSteps(40);
    mark("justEyes");
    strollTo(READY_STAR);
    press(A);
    assert(g.skyful.hiding);
    hideWell("shhh");
    assert(g.p.skyful & HID_WELL && valid(&g.p) && goal(&g)->site == DARK_OUT);
    strollTo(DARK_OUT);
    use(DARK_OUT);
    assert(g.p.area == STARLESS);
    go(-.9f, 3.4f);
    look(sites[NOUGHT].x, sites[NOUGHT].z, .06f);
    hear(NOUGHT, "it can stop now");
    shut();
    strollTo(DARK_GAP);
    use(DARK_GAP);
    strollTo(HUSH_SIGN);
    hear(HUSH_SIGN, "THOUSANDS");
    shut();
    assert(g.p.skyful & TOLD_SHUSH && !(g.p.skyful & HAS_WORD) && valid(&g.p));
    pauseSteps(STILL_TICKS + 60);
    strollTo(SHUSH_FRIEND);
    hear(SHUSH_FRIEND, NULL);
    mark("doYouKnowWhatElse");
    shut();
    strollTo(HUSH_JAR);
    hear(HUSH_JAR, "nobody was supposed to mention");
    shut();
    strollTo(DARK_OUT);
    use(DARK_OUT);
    strollTo(COUNT_STOOL);
    assert(goal(&g)->site == COUNT_STOOL);
    countToTen(true);
    mark("hereICome");
    shut();
    assert(g.p.skyful & COUNTED_TEN && ownsFinery(&g.p, STARRY_CAP));
    go(.6f, -3.1f);
    look(-.4f, 6, -.24f);
    pauseSteps(RISING_TICKS * 2 / 3);
    mark("everythingThereIs");
    pauseSteps(RISING_TICKS);
    strollTo(JOIN_STOOL);
    drawUs((const signed char[US_STARS]){21, 11, 22, 24, 15, 25, 45, 41, 31}, 14, true);
    assert(completed(&g.p, Q_SKYFUL));
    go(.6f, -3.1f);
    look(-.4f, 6, -.26f);
    pauseSteps(240);
    mark("theOnesThatAreUs");
    Save kept = safeProfile(&g), back;
    assert(valid(&kept) && writeSave(g.slot, &kept) && load(g.slot, &back) == SLOT_READY && back.skyful == g.p.skyful && back.us[0] == g.p.us[0] && back.us[1] == g.p.us[1]);
    puts("PASS five friends, ten numbers, one very good hiding place and a skyful");
}
static void fightShush(int mode, int hp) {
    Save p = nine(IN_THE_DARK, DARK_BIT, 0, 6.4f);
    p.hp = hp;
    p.tea = 3;
    resume(&g, p);
    g.opt.mode = mode;
    assert(!tuneHeard(&g.p, M_SHHH));
    int lit = 0, was = 0;
    for (int n = 0; n < 24000 && g.enemy[SHUSH_FOE].hp > 0; n++) {
        Enemy *e = g.enemy + SHUSH_FOE;
        lit += g.skyful.seen && !was;
        was = g.skyful.seen;
        int stone = 0;
        for (int i = 1; i < STAR_STONES; i++)
            if (g.skyful.rest[i] < g.skyful.rest[stone] || (g.skyful.rest[i] == g.skyful.rest[stone] && dist(g.p.x - starStones[i].x, g.p.z - starStones[i].z) < dist(g.p.x - starStones[stone].x, g.p.z - starStones[stone].z)))
                stone = i;
        if (g.page != PLAY)
            press(B);
        else if (g.p.hp < 55 && g.p.tea)
            drinkTea();
        else if (g.skyful.seen)
            headFor(e->x, e->z, 1.9f, n % 6 == 0 ? X : 0);
        else if (e->wind && e->wind < 10 && g.energy > 20 && dist(e->x - g.p.x, e->z - g.p.z) < 5)
            headFor(g.p.x - (e->x - g.p.x), g.p.z - (e->z - g.p.z), .1f, B);
        else
            headFor(starStones[stone].x * .8f, starStones[stone].z - 1.7f, .3f, 0);
        if (g.p.area != DARK_BIT)
            break;
    }
    fprintf(stderr, "     mode %d, entry %d, the Shush has %d left, traveler %d, %d cups, lit up %d times\n", mode, hp, g.enemy[SHUSH_FOE].hp, g.p.hp, g.p.tea, lit);
    assert(g.p.skyful & BEAT_SHUSH && lit > 1 && valid(&g.p) && research(&g.p, LEAF_SHUSH) == FIELD_NOTE);
    for (int n = HUSH_FOES; n < SHUSH_END; n++)
        assert(g.enemy[n].hp <= 0);
    assert(tuneHeard(&g.p, M_SHHH));
    assert(hp == 100 || g.p.tea < 3);
}

static void hidingPlace(void) {
    static Game t;
    Point pt;
    float d;
    for (int opt = USE_HANDHELD; opt < GUIDE_CHOICES; opt++) {
        t = g;
        t.p.guideChoice = opt;
        const Task *task = goal(&t);
        assert(task->site == READY_STAR && hidingSeconds(&t, task) == 40);
        assert(strstr(questStory(&t, Q_SKYFUL), "Shh") && strstr(hintFor(&t, Q_SKYFUL), "rocks"));
        assert(!waypoint(&t, &pt) && !destination(&t, &pt));
        assert(!guideTurn(&t, &pt, &d) && !t.guide.found && !t.guide.count);
        int left = t.skyful.hiding;
        assert(strstr(skyfulVisit(&t, READY_STAR), "No talking") && t.skyful.hiding == left);
        t.page = PAUSE;
        skyfulTick(&t);
        assert(t.skyful.hiding == left);
        t.page = PLAY;
        t.pin = SITE_PIN - DARK_OUT;
        assert(goal(&t)->site == DARK_OUT && !hidingSeconds(&t, goal(&t)) && destination(&t, &pt));
        skyfulTick(&t);
        assert(t.pin == SITE_PIN - DARK_OUT && t.p.tracked == Q_SKYFUL);
        t.pin = 0;
        t.skyful.hiding = 60;
        assert(hidingSeconds(&t, goal(&t)) == 1);
        t.p.z = DARK_LINE + .1f;
        skyfulTick(&t);
        assert(!skyfulNow(&t) && !hidingSeconds(&t, task) && !(t.p.skyful & HID_WELL));
        assert(goal(&t)->site == READY_STAR && destination(&t, &pt));
    }
    // At the south side of the second rock, looking away from it. Previously
    // the boom collapsed, hid the traveler and returned inside their hair.
    t = g;
    t.p.x = 5.1f;
    t.p.z = -11.93f;
    t.p.yaw = PI;
    t.pitch = .1f;
    assert(!solid(DARK_BIT, t.p.x, t.p.z, .3f));
    updateCamera(&t, true);
    assert(t.view.arm > 3 && !cameraBlocked(DARK_BIT, t.view.x, t.view.z, t.view.y));
    assert(darkSolid(5, -10, .3f, 0) && cameraBlocked(DARK_BIT, 5, -10, 1));
    t.opt.steady = true;
    updateCamera(&t, true);
    assert(t.view.lift == 0 && t.view.pitch == t.pitch);
    t.opt.firstPerson = true;
    updateCamera(&t, true);
    assert(t.view.x == t.p.x && t.view.z == t.p.z);
    assert(writeSave(2, &g.p));
    Save back;
    assert(load(2, &back) == SLOT_READY);
    resume(&t, back);
    assert(!skyfulNow(&t) && goal(&t)->site == READY_STAR && destination(&t, &pt));
}
static void musicAtHome(void) {
    static Game box;
    const int tunes[] = {M_HICCUPS, M_COMEIN, M_ONETWOTHREE, M_BUNNYHOP, M_HEREICOME, M_SHHH};
    Save p = nine(IN_THE_DARK, TREASURE_HALL, 0, -8);
    p.arms = SAW_CELLAR;
    assert(valid(&p));
    resume(&box, p);
    assert(!skyVisit(&box, MUSIC_BOX) && !box.p.boxTune && !tunesHeard(&box.p));
    for (int combat = 0; combat < 2; ++combat) {
        Save earned = p;
        earned.z = 5.04f; // Approach on the Weather Book walk
        earned.wave |= SAW_PLUG | (combat ? BEAT_PLUG : FED_PLUG);
        earned.playtime |= SAW_HEADWIND | (combat ? BEAT_HEADWIND : SAID_SORRY);
        earned.topsy |= SAW_CHANDELIER | (combat ? BEAT_CHANDELIER : DANCED);
        earned.um |= SAW_BUNNY | (combat ? BEAT_BUNNY : NAMED_BUNNY);
        earned.skyful |= HID_WELL | SAW_SHUSH | (combat ? BEAT_SHUSH : TOLD_SHUSH);
        for (int pressKey = 0; pressKey < 2; ++pressKey) {
            assert(valid(&earned) && writeSave(2, &earned));
            Save back;
            assert(load(2, &back) == SLOT_READY && !tunesHeard(&back));
            for (int i = 0; i < COUNT(tunes); ++i) {
                resume(&box, back);
                assert(!tuneHeard(&box.p, tunes[i]));
                if (pressKey) {
                    // The first tick also samples the room before dispatch.
                    assert(nearest(&box) == MUSIC_BOX);
                    assert(listenTo(&box).theme == (i ? tunes[i - 1] : M_TREASURE));
                    assert(tunesHeard(&box.p) == i + (i > 0));
                    step(&box, (Cmd){.hit = A, .held = A});
                    assert(box.page == PLAY && tuneHeard(&box.p, M_TREASURE));
                } else {
                    assert(tunesHeard(&box.p) == i);
                    assert(!skyVisit(&box, MUSIC_BOX));
                }
                assert(box.save && box.p.boxTune == tunes[i] + 1 && listenTo(&box).theme == tunes[i]);
                assert(tunesHeard(&box.p) == i + 1 + pressKey && tuneHeard(&box.p, tunes[i]));
                assert(valid(&box.p) && writeSave(2, &box.p) && load(2, &back) == SLOT_READY);
                assert(back.boxTune == box.p.boxTune && back.xp == p.xp && back.gold == p.gold);
                assert(back.skyful == earned.skyful && back.wave == earned.wave && back.playtime == earned.playtime);
                assert(back.topsy == earned.topsy && back.um == earned.um);
            }
            assert(!skyVisit(&box, MUSIC_BOX) && !box.p.boxTune);
            assert(!skyVisit(&box, MUSIC_BOX) && box.p.boxTune == (pressKey ? M_TREASURE : tunes[0]) + 1);
            assert(tunesHeard(&box.p) == COUNT(tunes) + pressKey);
        }
    }
}

void skyfulChecks(void) {
    musicAtHome();
    // The bits come in the right order, or not at all
    for (unsigned k = 0; k <= SKYFUL_BITS; k++) {
        Save p = nine(k, FIELD, 0, -27);
        const bool calm = k & (BEAT_SHUSH | TOLD_SHUSH), all = (k & ALL_INVITED) == ALL_INVITED;
        const bool fine = !k || (k & ASKED_SKY && (!(k & (SAW_DARK | HID_WELL)) || all) && (!(k & (HID_WELL | SAW_SHUSH)) || k & SAW_DARK) && (!(k & HAS_WORD) || (k & SAW_SHUSH && !calm)) && (!calm || k & SAW_SHUSH) &&
                                 !(k & BEAT_SHUSH && k & TOLD_SHUSH) && (!(k & JAR_FOUND) || calm) && (!(k & COUNTED_TEN) || k & HID_WELL) && (!(k & DREW_US) || k & COUNTED_TEN));
        assert(validSkyful(&p) == fine);
    }
    Save p = nine(ASKED_SKY, FIELD, 0, -27);
    p.um = UM_DONE & ~NINTH_UP;
    assert(!valid(&p));
    p = nine(ALL_HERE, DARK_BIT, 0, -16);
    assert(!valid(&p));
    p = nine(ALL_OUT, FIELD, 0, -27);
    assert(valid(&p));
    p.us[0] = 1;
    assert(!valid(&p)); // A star that nobody put there
    // Any nine different places and any name come back just as they went in, and nothing else does
    unsigned dice = 11;
#define ROLL(n) ((dice = dice * 1103515245u + 12345u) >> 16) % (n)
    for (int round = 0; round < 4000; round++) {
        signed char at[US_STARS];
        int back[US_STARS], name = ROLL(US_NAMES), told;
        for (int i = 0; i < US_STARS; i++)
            for (bool again = true; again;) {
                at[i] = ROLL(US_WIDE * US_DEEP), again = false;
                for (int j = 0; j < i; j++)
                    again |= at[j] == at[i];
            }
        p = nine(ALL_OUT | DREW_US, FIELD, 0, -27);
        packUs(&p, at, name);
        unpackUs(&p, back, &told);
        assert(validSkyful(&p) && told == name && p.us[0] && p.us[1]);
        for (int i = 0; i < US_STARS; i++)
            assert(back[i] == at[i]);
        const int one = ROLL(4), two = 5 + ROLL(4);
        at[one] = at[two];
        packUs(&p, at, name);
        assert(!validSkyful(&p)); // Two in the same place
    }
    // Any buttons at all on the page with the stars. It can't be broken, and it never forgets the old one till there's a new one
    static const unsigned keys[] = {A, A, A, A, UP, DOWN, LEFT, RIGHT, B, X, START, A | LEFT, UP | X};
    int drawn = 0;
    resume(&g, nine(ALL_OUT | DREW_US, STARLESS, 0, 0));
    for (int n = 0; n < 60000; n++) {
        if (g.page != STAR_PAGE)
            g.page = PLAY, skyfulVisit(&g, JOIN_STOOL);
        assert(g.page == STAR_PAGE);
        const unsigned was0 = g.p.us[0], was1 = g.p.us[1];
        const int placed = g.skyful.placed;
        starInput(&g, keys[ROLL(COUNT(keys))]);
        assert(g.skyful.placed >= 0 && g.skyful.placed <= US_STARS && g.skyful.cell >= 0 && g.skyful.cell < US_WIDE * US_DEEP && validSkyful(&g.p));
        assert((g.p.us[0] == was0 && g.p.us[1] == was1) || (placed == US_STARS && g.page == PLAY));
        drawn += g.page == PLAY && placed == US_STARS;
    }
    assert(drawn > 50);
    // Five people, asked in every order there is
    static const int who[SKY_GUESTS] = {MIZZLE, BILGE, POCKETS, OVERHEAD, DOOHICKEY};
    for (int order = 0; order < 3125; order++) {
        static Game t;
        int at[SKY_GUESTS], k = order;
        unsigned mask = 0;
        for (int i = 0; i < SKY_GUESTS; i++, k /= 5)
            mask |= 1u << (at[i] = k % 5);
        if (mask != 31)
            continue;
        t = (Game){.page = PLAY, .p = nine(ASKED_SKY, UM, 0, 0)};
        for (int i = 0; i < SKY_GUESTS; i++) {
            const char *said = skyfulInvite(&t, who[at[i]]);
            assert(said && strlen(said) <= 157 && !skyfulInvite(&t, who[at[i]]) && valid(&t.p));
        }
        assert(skyfulChapter(&t.p)->task.site == DARK_GAP);
    }
    // You can hide well enough never to be found. You can stand in the open and be found all day. It ends either way
    for (int way = 0; way < 3; way++) {
        resume(&g, nine(IN_THE_DARK, DARK_BIT, 0, -16));
        g.p.tracked = Q_SKYFUL;
        strollTo(READY_STAR);
        press(A);
        assert(g.skyful.hiding && siteOf(goal(&g)) == READY_STAR);
        hidingPlace();
        assert(!tuneHeard(&g.p, M_HEREICOME));
        if (way == 0)
            hideWell(NULL);
        else
            for (int n = 0; g.skyful.hiding; n++) {
                assert(n < HIDE_TICKS + 10 && g.p.hp == 100);
                way == 1 ? cmd((Cmd){0}) : headFor(5 * sinf(n * .01f), -7 + 5 * cosf(n * .013f), .3f, n % 90 == 0 ? Y : 0);
            }
        assert(tuneHeard(&g.p, M_HIDEANDSEEK) && tuneHeard(&g.p, M_HEREICOME));
        Save back;
        assert(writeSave(2, &g.p) && load(2, &back) == SLOT_READY && tuneHeard(&back, M_HEREICOME));
        fprintf(stderr, "     hiding %s: found %d times\n", way == 0 ? "well" : way == 1 ? "in plain sight" : "by running about", g.skyful.found);
        assert(way == 0 ? g.skyful.found == 0 : g.skyful.found > 0);
        assert(g.p.skyful & HID_WELL && valid(&g.p) && siteOf(goal(&g)) == DARK_OUT);
        assert(!hidingSeconds(&g, goal(&g)) && destination(&g, &(Point){0}));
        const int xp = g.p.xp;
        strollTo(READY_STAR);
        press(A); // And again, just for fun
        while (g.skyful.hiding)
            cmd((Cmd){0});
        assert(g.p.xp == xp);
    }
    // Nobody gets found through a rock
    for (int k = 0; k < 40000; k++) {
        static Game t;
        t.skyful.hiding = 1 + ROLL(HIDE_TICKS);
        t.p.x = (ROLL(2400)) * .01f - 12, t.p.z = (ROLL(2300)) * .01f - 19;
        if (darkSolid(t.p.x, t.p.z, .3f, 0))
            continue;
        for (int i = 0; i < SEEKERS; i++) {
            float x, z, face;
            seekerAt(&t, i, &x, &z, &face);
            assert(!darkSolid(x, z, .3f, 0) && z < DARK_LINE);
            if (!seekerSees(&t, i))
                continue;
            for (int s = 1; s < 30; s++)
                assert(!darkSolid(x + (t.p.x - x) * s / 30, z + (t.p.z - z) * s / 30, -.05f, 0));
        }
    }
    // Anybody can walk, run or jump all day and stay in
    for (int k = 0; k < 24; k++) {
        p = nine(IN_THE_DARK, DARK_BIT, 0, -15);
        p.yaw = k * PI / 12;
        resume(&g, p);
        for (int n = 0; n < 600; n++) {
            step(&g, (Cmd){.z = n < 420, .held = SPRINT, .hit = n % 60 == 30 ? Y : 0});
            assert(fabsf(g.p.x) < DARK_WIDE && fabsf(g.p.z) < DARK_DEEP);
            if (g.page != PLAY)
                break;
        }
        Save kept = safeProfile(&g);
        assert(valid(&kept) && !solid(DARK_BIT, kept.x, kept.z, .3f));
    }
    // The gold line, in all three modes. Nothing goes over it, either way
    for (int mode = 0; mode < 3; mode++)
        for (int at = -1; at <= 1; at++) {
            resume(&g, nine(IN_THE_DARK, DARK_BIT, 2.4f * at, DARK_LINE - 1.6f));
            g.opt.mode = mode;
            const int hp = g.enemy[SHUSH_FOE].hp;
            assert(hostile(&g, SHUSH_FOE));
            for (int i = 0; i < 1500; i++) {
                step(&g, (Cmd){0});
                for (int n = HUSH_FOES; n < SHUSH_END; n++)
                    assert(g.enemy[n].hp <= 0 || g.enemy[n].z > DARK_LINE);
                assert(g.p.hp == 100);
            }
            strike(&g, SHUSH_FOE, BOW, 60);
            assert(g.enemy[SHUSH_FOE].hp == hp);
        }
    // Keep the original Adventure fight. Repeat the whole room from
    // below the quick-use threshold on each difficulty.
    fightShush(1, 100);
    for (int mode = 0; mode < 3; ++mode)
        fightShush(mode, 54);
    // Either way it's got a lot to say, and it's the same jar, once
    for (int way = 0; way < 2; way++) {
        resume(&g, nine(IN_THE_DARK | SAW_SHUSH | (way ? BEAT_SHUSH : TOLD_SHUSH), DARK_BIT, 0, 6.4f));
        assert(!hostile(&g, SHUSH_FOE));
        for (int k = 0; k < 3; k++) {
            strollTo(SHUSH_FRIEND);
            hear(SHUSH_FRIEND, NULL);
            shut();
        }
        strollTo(HUSH_JAR);
        const int gold = g.p.gold;
        hear(HUSH_JAR, "60 coins");
        shut();
        assert(g.p.gold == gold + 60 && stock(&g.p, SKY_GLASS) == 2);
        hear(HUSH_JAR, "nobody in there");
        shut();
        assert(g.p.gold == gold + 60);
    }
    // You can finish the story and never read the sign. Then you can move them all, as often as you like
    resume(&g, nine(IN_THE_DARK | HID_WELL, STARLESS, 1.4f, 3));
    g.p.tracked = Q_SKYFUL;
    strollTo(COUNT_STOOL);
    countToTen(false);
    shut();
    strollTo(JOIN_STOOL);
    drawUs((const signed char[US_STARS]){0, 9, 50, 59, 5, 15, 25, 35, 45}, 3, false);
    assert(!(g.p.skyful & SAW_SHUSH) && completed(&g.p, Q_SKYFUL));
    const int xp = g.p.xp;
    drawUs((const signed char[US_STARS]){1, 2, 3, 4, 5, 6, 7, 8, 59}, 0, false);
    assert(g.p.xp == xp);
    // Nought's got something to say all the way through
    static const unsigned when[] = {0, ASKED_SKY, ASKED_SKY | INVITED, ALL_HERE, IN_THE_DARK | SAW_SHUSH, IN_THE_DARK | SAW_SHUSH | HAS_WORD, IN_THE_DARK | HID_WELL, ALL_OUT, ALL_OUT | DREW_US};
    for (int w = 0; w < COUNT(when); w++) {
        resume(&g, nine(when[w], STARLESS, -.9f, 3.2f));
        for (int i = 0; i < 3; i++) {
            strollTo(NOUGHT);
            hear(NOUGHT, NULL);
            shut();
        }
    }
    // The stories say the name you gave them
    p = nine(ALL_OUT | DREW_US, FIELD, 0, -27);
    for (int k = 0; k < US_NAMES; k++) {
        packUs(&p, (const signed char[US_STARS]){21, 11, 22, 24, 15, 25, 45, 41, 31}, k);
        assert(valid(&p) && strlen(usNames[k]) < 24);
    }
#undef ROLL
    puts("PASS 120 orders to ask in, a hiding place that works, and a secret that's out");
}
