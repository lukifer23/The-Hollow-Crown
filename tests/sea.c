#include "conversations.h"
#include "pilot.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// The Sea That Fell Up, end to end. Nobody can fall off, get wet, or have to fight a fish.
enum { ISLES_DONE = LOOKED_UP * 2 - 1, POT_DONE = FIFTH_UP * 2 - 1, BEFORE_PLUG = SAW_HIGH_TIDE * 2 - 1 };
static Save soggy(unsigned wave, int area, float x, float z) { // Five stars up, and somebody mentioned splashing
    Save p = {.hp = 100, .area = area, .x = x, .z = z, .xp = 900, .flags = ARMED | BOSS | HATCH | PAID | DEED, .puzzle = 3, .weapon = SWORD,
              .knock = ENTERED_BOUGH | MET_JOSS, .frost = FROST_KNOWN, .crypt = CRYPT_BITS, .briar = BRIAR_BITS, .wild = WILD_BITS, .court = COURT_BITS,
              .inn = INN_OPENED | (CELLAR_HOARD * 2 - READ_CELLAR) | (HIRED_FIG * 2 - 1), .hold = HOLD_BITS, .march = MARCH_BITS, .marchSites = MARCH_SIGHTS,
              .choir = (CHOIR_BITS & ~BELL_CHOSEN) | BELL_HOME, .ember = EMBER_BITS & ~SEAM_TODAY, .deep = DEEP_BITS, .coast = COAST_BITS, .city = CITY_BITS,
              .table = TABLE_BITS & ~RETURNED_HOURS, .sunrises = 1, .snow = MET_YARA | WOKE_RIME | RANG_GONG, .suns = SUNS_ALL, .isles = ISLES_DONE, .teapot = POT_DONE, .wave = wave};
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
static void bounceUp(const char *picture) { // On to a jellyfish, and then up and down until there's a star
    const Point *j = jellies + JELLIES - 1;
    strollTo(HARBOR_LIGHT);
    go(11.2f, -14.4f);
    look(j->x, j->z, .1f);
    press(Y);
    for (int n = 0; n < 900 && !(g.p.wave & FOUND_SIXTH); n++) {
        bool on = g.y <= 0;
        headFor(on ? 11.2f : j->x, on ? -14.4f : j->z, on ? .25f : .1f, on && n % 40 == 0 ? Y : 0);
        if (picture && g.sea.bounce && g.y > .9f)
            mark(picture), picture = NULL;
    }
    if (!(g.p.wave & FOUND_SIXTH))
        fprintf(stderr, "Never got there. At %.1f %.1f, up %.2f, bounce %d\n", g.p.x, g.p.z, g.y, g.sea.bounce);
    assert(g.p.wave & FOUND_SIXTH && !picture);
    for (int n = 0; n < 400 && (g.y > 0 || dist(g.p.x - 10.6f, g.p.z + 12.2f) > .5f); n++) // And down again, off to one side
        headFor(10.6f, -12.2f, .3f, 0);
    assert(g.y <= 0 && !solid(HIGH_TIDE, g.p.x, g.p.z, .3f));
}
static void playTheTune(const char *picture) {
    for (int i = 0; i < GUTTERS; i++) {
        strollTo(GUTTER + i);
        for (int k = 0; k < GUTTER_WAYS && g.sea.gutter[i] != rainNotes[i]; k++) {
            use(GUTTER + i);
            pauseSteps(12);
        }
        assert(g.sea.gutter[i] == rainNotes[i]);
        if (picture && i == 1)
            mark(picture);
    }
    assert(g.p.wave & RAIN_TUNE);
}
// From Nought to the sixth star, by way of a mug of soup
void seaWalk(void) {
    assert(completed(&g.p, Q_TEAPOT) && !g.p.wave && g.p.area == STARLESS && valid(&g.p) && !completed(&g.p, Q_WAVE));
    go(-.9f, 3.4f);
    look(sites[NOUGHT].x, sites[NOUGHT].z, .06f);
    hear(NOUGHT, "splashing");
    shut();
    assert(g.p.tracked == Q_WAVE && g.p.wave == ASKED_WAVE && goal(&g)->site == POT_STEP);
    go(-3, .8f);
    go(-5, 2.8f);
    look(-4.4f, 5, .06f);
    use(POT_STEP);
    strollTo(POT_WHEEL);
    press(A);
    assert(g.page == POT_CHOICE);
    flyTo(DRIP_END, "whereTo");
    pauseSteps(170);
    go(.4f, -8);
    look(-2, 3, -.12f);
    pauseSteps(30);
    mark("dripEnd");
    strollTo(DABBLE);
    hear(DABBLE, "UMBRELLA");
    mark("dabble");
    shut();
    assert(ownsFinery(&g.p, BROLLY_HAT));
    strollTo(TIDDLE);
    hear(TIDDLE, "favorite tune");
    mark("tiddle");
    shut();
    playTheTune("threeGutters");
    go(0, -2);
    go(0, -1.6f);
    look(0, 1.6f, -.12f);
    pauseSteps(120);
    mark("waterspout");
    strollTo(MRS_SPOUT);
    hear(MRS_SPOUT, NULL);
    mark("mrsSpout");
    shut();
    strollTo(BILGE);
    hear(BILGE, NULL);
    mark("bilge");
    shut();
    strollTo(WATERSPOUT);
    use(WATERSPOUT);
    assert(g.p.area == HIGH_TIDE && goal(&g)->site == HARBOR_LIGHT);
    go(-1, -14);
    look(8, -14.5f, -.12f);
    pauseSteps(150);
    mark("highTide");
    strollTo(HARBOR_LIGHT);
    hear(HARBOR_LIGHT, "bouncy");
    shut();
    bounceUp("boing");
    strollTo(TIDE_SIGN);
    hear(TIDE_SIGN, "DANGER");
    shut();
    go(.6f, -1.6f);
    look(0, 11, -.05f);
    pauseSteps(30);
    mark("somebodyHasHiccups");
    strollTo(SPOUT_DOWN);
    use(SPOUT_DOWN);
    assert(g.p.area == DRIP_END);
    strollTo(MRS_SPOUT);
    hear(MRS_SPOUT, "poor lamb");
    shut();
    strollTo(WATERSPOUT);
    use(WATERSPOUT);
    strollTo(TIDE_SIGN);
    hear(TIDE_SIGN, "NICE");
    shut();
    assert(g.p.wave & FED_PLUG && !(g.p.wave & HAS_SOUP) && valid(&g.p));
    pauseSteps(STILL_TICKS + 60);
    strollTo(PLUG_FRIEND);
    hear(PLUG_FRIEND, NULL);
    mark("muchBetter");
    shut();
    strollTo(PLUG_CHEST);
    hear(PLUG_CHEST, "eleven odd earrings");
    shut();
    strollTo(SPOUT_DOWN);
    use(SPOUT_DOWN);
    strollTo(BILGE);
    hear(BILGE, NULL);
    shut();
    strollTo(SEA_POT);
    press(A);
    flyTo(STARLESS, NULL);
    go(-3, .8f);
    go(-.9f, 3.4f);
    look(sites[NOUGHT].x, sites[NOUGHT].z, .06f);
    hear(NOUGHT, "HARBOR LIGHT");
    shut();
    assert(completed(&g.p, Q_WAVE) && g.sea.rising > 0);
    look(.7f, 6, -.2f);
    pauseSteps(44);
    mark("numberSix");
    pauseSteps(RISING_TICKS);
    Save kept = safeProfile(&g), back;
    assert(valid(&kept) && writeSave(g.slot, &kept) && load(g.slot, &back) == SLOT_READY && back.wave == g.p.wave);
    puts("PASS three gutters, five jellyfish, a mug of soup and the sixth star");
}
static void fightPlug(int mode, int hp) {
    Save p = soggy(BEFORE_PLUG, HIGH_TIDE, 0, 0);
    p.hp = hp;
    p.tea = 3;
    resume(&g, p);
    g.opt.mode = mode;
    assert(!tuneHeard(&g.p, M_HICCUPS));
    for (int n = 0; n < 24000 && g.enemy[PLUG_FOE].hp > 0; n++) {
        Enemy *e = g.enemy + PLUG_FOE;
        int bed = 0;
        for (int i = 1; i < KELP_BEDS; i++)
            if (!g.sea.kelp[i] && (g.sea.kelp[bed] || dist(kelpBeds[i].x - g.p.x, kelpBeds[i].z - g.p.z) < dist(kelpBeds[bed].x - g.p.x, kelpBeds[bed].z - g.p.z)))
                bed = i;
        if (g.page != PLAY)
            press(B);
        else if (g.p.hp < 55 && g.p.tea)
            drinkTea();
        else if (e->stun || (e->state == RECOVER && e->wait))
            headFor(e->x, e->z, 1.9f, n % 6 == 0 ? X : 0);
        else if (!g.sea.kelp[bed] && dist(e->x - kelpBeds[bed].x, e->z - kelpBeds[bed].z) < KELP_REACH - .2f && nearest(&g) == KELP_BED + bed)
            press(A);
        else
            headFor(kelpBeds[bed].x, kelpBeds[bed].z - .8f, .4f, e->pulse && e->wind && e->wind < 12 ? Y : e->wind && e->wind < 10 && g.energy > 20 ? B : 0);
        if (g.p.area != HIGH_TIDE)
            break;
    }
    fprintf(stderr, "     mode %d, entry %d, the Plug has %d left, traveler %d, %d cups\n", mode, hp, g.enemy[PLUG_FOE].hp, g.p.hp, g.p.tea);
    assert(g.p.wave & BEAT_PLUG && valid(&g.p) && research(&g.p, LEAF_PLUG) == FIELD_NOTE);
    for (int n = SEA_FOES; n < SEA_END; n++)
        assert(g.enemy[n].hp <= 0);
    assert(tuneHeard(&g.p, M_HICCUPS));
    assert(hp == 100 || g.p.tea < 3);
}

void seaChecks(void) {
    { // Everywhere the tune's written down, it's the one that works
        static const char *const word[] = {"lowest", "low", "middle", "high"};
        char tune[40];
        snprintf(tune, sizeof tune, "%s, %s, %s", word[rainNotes[0]], word[rainNotes[1]], word[rainNotes[2]]);
        Save p = soggy(HEARD_DRIPS * 2 - 1, DRIP_END, 0, -9);
        assert(strcasestr(seaChapter(&p)->story, tune));
        resume(&g, p);
        for (int right = 0; right < GUTTERS; right++) {
            for (int i = 0; i < GUTTERS; i++)
                g.sea.gutter[i] = i < right ? rainNotes[i] : (rainNotes[i] + 1) % GUTTER_WAYS;
            assert(strcasestr(seaVisit(&g, TIDDLE), tune));
        }
    }
    // The bits come in the right order, or not at all
    for (unsigned k = 0; k <= WAVE_BITS; k++) {
        Save p = soggy(k, FIELD, 0, -27);
        bool plug = k & (BEAT_PLUG | FED_PLUG);
        bool fine = !k || (k & ASKED_WAVE && (k == ASKED_WAVE || k & SAW_DRIP_END) && (!(k & RAIN_TUNE) || (k & GOT_BROLLY && k & HEARD_DRIPS)) && (!(k & SAW_HIGH_TIDE) || k & RAIN_TUNE) &&
                           (!(k & (SAW_PLUG | FOUND_SIXTH)) || k & SAW_HIGH_TIDE) && (!plug || k & SAW_PLUG) && !(k & BEAT_PLUG && k & FED_PLUG) && !(k & FED_PLUG && k & HAS_SOUP) &&
                           (!(k & PLUG_HOARD) || plug) && (!(k & SIXTH_UP) || k & FOUND_SIXTH));
        assert(validSea(&p) == fine);
    }
    Save p = soggy(WAVE_BITS + 1, FIELD, 0, -27);
    assert(!valid(&p));
    p = soggy(ASKED_WAVE, FIELD, 0, -27);
    p.teapot = FOUND_FIFTH * 2 - 1;
    assert(!valid(&p)); // Number five first
    p = soggy(ASKED_WAVE, DRIP_END, 0, -11);
    assert(!valid(&p));
    p = soggy(RAIN_TUNE * 2 - 1, HIGH_TIDE, 0, -19);
    assert(!valid(&p));
    // Every combination of three gutters, and only one of them is the tune
    int tunes = 0;
    for (int k = 0; k < 64; k++) {
        Game t = {.page = PLAY, .p = soggy(HEARD_DRIPS * 2 - 1, DRIP_END, 0, -9)};
        for (int i = 0; i < GUTTERS; i++)
            for (int n = 0; n < (k >> 2 * i & 3); n++)
                if (!(t.p.wave & RAIN_TUNE))
                    seaVisit(&t, GUTTER + i);
        assert(valid(&t.p) && strlen(seaVisit(&t, TIDDLE)) <= 157);
        tunes += !!(t.p.wave & RAIN_TUNE);
    }
    assert(tunes == 3); // Middle, high, low, and it answers straight away, so twice more the last gutter never got any further
    // Anybody can walk, run or jump all day and stay on the island, and in the sea
    for (int area = DRIP_END; area <= HIGH_TIDE; area++)
        for (int k = 0; k < 24; k++) {
            p = soggy(BEFORE_PLUG, area, 0, area == DRIP_END ? -9 : -15);
            p.yaw = k * PI / 12;
            resume(&g, p);
            for (int n = 0; n < 600; n++) {
                step(&g, (Cmd){.z = n < 420, .held = SPRINT, .hit = n % 60 == 30 ? Y : 0});
                assert(area == DRIP_END ? dist(g.p.x, g.p.z) < DRIP_ROUND : fabsf(g.p.x) < REEF_WIDE && fabsf(g.p.z) < REEF_DEEP);
                if (g.page != PLAY)
                    break;
            }
            Save kept = safeProfile(&g);
            assert(valid(&kept) && !solid(area, kept.x, kept.z, .3f));
        }
    // The gold line, in all three modes. Nothing goes over it, either way.
    for (int mode = 0; mode < 3; mode++)
        for (int at = -1; at <= 1; at++) {
            resume(&g, soggy(BEFORE_PLUG, HIGH_TIDE, 3 * at, TIDE_LINE - 1.6f));
            g.opt.mode = mode;
            int hp = g.enemy[PLUG_FOE].hp;
            assert(hostile(&g, PLUG_FOE));
            for (int i = 0; i < 1500; i++) {
                step(&g, (Cmd){0});
                for (int n = SEA_FOES; n < SEA_END; n++)
                    assert(g.enemy[n].hp <= 0 || g.enemy[n].z > TIDE_LINE);
                assert(g.p.hp == 100);
            }
            strike(&g, PLUG_FOE, BOW, 60);
            assert(g.enemy[PLUG_FOE].hp == hp);
        }
    // Kelp only tangles it up close to. Then a sword counts for more
    resume(&g, soggy(BEFORE_PLUG, HIGH_TIDE, 0, 5));
    Enemy *e = g.enemy + PLUG_FOE;
    e->x = 0, e->z = 11;
    seaVisit(&g, KELP_BED);
    assert(!e->stun && g.sea.kelp[0]);
    int hp = e->hp;
    strike(&g, PLUG_FOE, SWORD, 12);
    int plain = hp - e->hp;
    e->x = kelpBeds[1].x, e->z = kelpBeds[1].z + 2;
    seaVisit(&g, KELP_BED + 1);
    assert(e->stun == SNAGGED);
    hp = e->hp;
    strike(&g, PLUG_FOE, SWORD, 12);
    assert(hp - e->hp > plain && plain > 0);
    // Keep the original Adventure fight. Repeat the whole room from
    // below the quick-use threshold on each difficulty.
    fightPlug(1, 100);
    for (int mode = 0; mode < 3; ++mode)
        fightPlug(mode, 54);
    // Either way it's the same fish, and the same chest, once
    for (int way = 0; way < 2; way++) {
        resume(&g, soggy(BEFORE_PLUG | SAW_PLUG | (way ? BEAT_PLUG : FED_PLUG), HIGH_TIDE, 0, 0));
        assert(!hostile(&g, PLUG_FOE));
        strollTo(PLUG_FRIEND);
        hear(PLUG_FRIEND, NULL);
        shut();
        strollTo(PLUG_CHEST);
        int gold = g.p.gold;
        hear(PLUG_CHEST, "earrings");
        shut();
        assert(g.p.gold == gold + 45 && stock(&g.p, SKY_GLASS) == 2);
        hear(PLUG_CHEST, "Occupied");
        shut();
        assert(g.p.gold == gold + 45 && valid(&g.p));
    }
    // You can finish the story and never go near it
    resume(&g, soggy(BEFORE_PLUG, HIGH_TIDE, 0, -19));
    bounceUp(NULL);
    assert(!(g.p.wave & SAW_PLUG) && g.p.hp == 100 && goal(&g)->site == SPOUT_DOWN);
    // Everywhere that the teapot goes, from everywhere it stops
    static const int from[] = {SEA_POT, HALF_POT, POT_WHEEL};
    for (int i = 0; i < COUNT(from); i++) {
        p = soggy(SIXTH_UP * 2 - 1 - (FED_PLUG | HAS_SOUP | PLUG_HOARD), sites[from[i]].area, 0, from[i] == POT_WHEEL ? -3 : from[i] == SEA_POT ? -11.2f : -9);
        p.wave = (SAW_HIGH_TIDE * 2 - 1) | FOUND_SIXTH | SIXTH_UP;
        assert(valid(&p));
        int at[POT_PLACES], n = potPlaces(&p, at);
        assert(n == 2);
        for (int k = 0; k < n; k++) {
            resume(&g, p);
            strollTo(from[i]);
            press(A);
            assert(g.page == POT_CHOICE);
            flyTo(at[k], NULL);
            assert(!solid(at[k], g.p.x, g.p.z, .32f));
        }
        resume(&g, p);
        strollTo(from[i]);
        press(A);
        press(B); // Or not
        assert(g.page == PLAY && g.p.area == p.area);
    }
    // Everybody, three times round, says something that fits
    static const int town[] = {DABBLE, TIDDLE, MRS_SPOUT, BILGE, SEA_BOAT};
    resume(&g, soggy(BEFORE_PLUG, DRIP_END, 0, -9));
    for (int i = 0; i < COUNT(town) * 3; i++) {
        strollTo(town[i % COUNT(town)]);
        hear(town[i % COUNT(town)], NULL);
        shut();
    }
    puts("PASS a sea on the ceiling, one tune in sixty-four, and a fish that only wanted some soup");
}
