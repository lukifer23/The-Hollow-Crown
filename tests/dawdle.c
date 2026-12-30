#include "conversations.h"
#include "pilot.h"
#include <math.h>
#include <stdio.h>
#include <string.h>

// The Longest Playtime, end to end. Nobody can fall off, get lost, or has to fight a wind.
enum { ISLES_DONE = LOOKED_UP * 2 - 1, POT_DONE = FIFTH_UP * 2 - 1, SEA_DONE = (SAW_HIGH_TIDE * 2 - 1) | FOUND_SIXTH | SIXTH_UP, ALL_LINED_UP = IN_LINE * 2 - 1 };
static const char *const names[SMALL_CLOUDS] = {"Puff", "Drizzle", "Flurry", "Rumbly", "Mist", "Late"};
static Save yard(unsigned playtime, int area, float x, float z) { // Six stars up, and one of them has very good ears
    Save p = {.hp = 100, .area = area, .x = x, .z = z, .xp = 900, .flags = ARMED | BOSS | HATCH | PAID | DEED, .puzzle = 3, .weapon = SWORD,
              .knock = ENTERED_BOUGH | MET_JOSS, .frost = FROST_KNOWN, .crypt = CRYPT_BITS, .briar = BRIAR_BITS, .wild = WILD_BITS, .court = COURT_BITS,
              .inn = INN_OPENED | (CELLAR_HOARD * 2 - READ_CELLAR) | (HIRED_FIG * 2 - 1), .hold = HOLD_BITS, .march = MARCH_BITS, .marchSites = MARCH_SIGHTS,
              .choir = (CHOIR_BITS & ~BELL_CHOSEN) | BELL_HOME, .ember = EMBER_BITS & ~SEAM_TODAY, .deep = DEEP_BITS, .coast = COAST_BITS, .city = CITY_BITS,
              .table = TABLE_BITS & ~RETURNED_HOURS, .sunrises = 1, .snow = MET_YARA | WOKE_RIME | RANG_GONG, .suns = SUNS_ALL, .isles = ISLES_DONE, .teapot = POT_DONE, .wave = SEA_DONE, .playtime = playtime};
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
static void lineUp(const char *one, const char *all) {
    for (int i = 0; i < SMALL_CLOUDS; i++) {
        strollTo(SMALL_CLOUD + i);
        if (i < SMALL_CLOUDS - 1) {
            press(A);
            assert(g.page == PLAY && g.play.line == i + 1 && strstr(g.msg, names[i]) && cloudInLine(&g, i));
            if (one && i == 2)
                pauseSteps(24), mark(one);
        } else {
            hear(SMALL_CLOUD + i, "We're a LINE!");
            shut();
        }
    }
    assert(g.p.playtime & IN_LINE && ownsFinery(&g.p, PAPER_CROWN));
    pauseSteps(CLOUD_TROT + 10);
    if (all) {
        go(-2.6f, 1);
        look(0, 5, -.12f);
        pauseSteps(10);
        mark(all);
    }
}
static void upAndOver(const char *picture) { // Six small clouds, all at once
    float x = sites[BELL_TOWER].x, z = sites[BELL_TOWER].z;
    int hp = g.p.hp;
    for (int go_ = 0; go_ < 4 && !(g.p.playtime & FOUND_SEVENTH); go_++) {
        strollTo(SEESAW);
        look(x, z, .5f);
        press(A);
        assert(g.page == PLAY && g.play.seesaw);
        for (int n = 0; n < 260 && (g.play.seesaw || g.y > 0); n++) {
            if (picture && g.y > 3)
                mark(picture), picture = NULL;
            headFor(x, z, 1.6f, 0);
        }
    }
    if (!(g.p.playtime & FOUND_SEVENTH))
        fprintf(stderr, "Never dinged. At %.1f %.1f\n", g.p.x, g.p.z);
    assert(g.p.playtime & FOUND_SEVENTH && !picture && !solid(DAWDLE, g.p.x, g.p.z, .3f) && g.p.hp >= hp);
}
// From Nought to the seventh star, by way of a note that all six of them signed
void playWalk(void) {
    assert(completed(&g.p, Q_WAVE) && !g.p.playtime && g.p.area == STARLESS && valid(&g.p) && !completed(&g.p, Q_PLAY));
    go(-.9f, 3.4f);
    look(sites[NOUGHT].x, sites[NOUGHT].z, .06f);
    hear(NOUGHT, "ISN'T ringing");
    shut();
    assert(g.p.tracked == Q_PLAY && g.p.playtime == ASKED_BELL && goal(&g)->site == POT_STEP);
    go(-3, .8f);
    go(-5, 2.8f);
    look(-4.4f, 5, .06f);
    use(POT_STEP);
    strollTo(POT_WHEEL);
    press(A);
    assert(g.page == POT_CHOICE);
    flyTo(DAWDLE, "fiveMoreMinutes");
    pauseSteps(170);
    go(.4f, -8.6f);
    look(-1, 5, -.1f);
    pauseSteps(30);
    mark("dawdle");
    strollTo(THIMBLE);
    hear(THIMBLE, "playground duty");
    mark("missThimble");
    shut();
    strollTo(SMALL_CLOUD + 5); // Not first, it isn't
    hear(SMALL_CLOUD + 5, "always last");
    mark("late");
    shut();
    lineUp("onlyThree", "weAreALine");
    strollTo(GRUB);
    hear(GRUB, "pudding");
    mark("grub");
    shut();
    strollTo(POCKETS);
    hear(POCKETS, NULL);
    mark("mrPockets");
    shut();
    strollTo(BELL_TOWER);
    hear(BELL_TOWER, "trying not to laugh");
    shut();
    upAndOver("wheeee");
    strollTo(SCHOOL_DOOR);
    use(SCHOOL_DOOR);
    assert(g.p.area == LONG_HALLWAY && valid(&g.p));
    pauseSteps(20);
    mark("longHallway");
    strollTo(WIND_SIGN);
    hear(WIND_SIGN, "DANGER");
    shut();
    go(.8f, -2);
    look(0, 12, -.04f);
    pauseSteps(30);
    mark("comeInAtOnce");
    strollTo(HALLWAY_OUT);
    use(HALLWAY_OUT);
    assert(g.p.area == DAWDLE);
    strollTo(POCKETS);
    hear(POCKETS, "DEAR HEADWIND");
    shut();
    strollTo(SCHOOL_DOOR);
    use(SCHOOL_DOOR);
    strollTo(WIND_SIGN);
    hear(WIND_SIGN, "All SIX of them?");
    shut();
    assert(g.p.playtime & SAID_SORRY && !(g.p.playtime & HAS_NOTE) && valid(&g.p));
    pauseSteps(STILL_TICKS + 60);
    strollTo(WIND_FRIEND);
    hear(WIND_FRIEND, NULL);
    mark("justItsVoice");
    shut();
    strollTo(LOST_CHEST);
    hear(LOST_CHEST, "sandwich");
    shut();
    strollTo(HALLWAY_OUT);
    use(HALLWAY_OUT);
    strollTo(THIMBLE);
    hear(THIMBLE, NULL);
    shut();
    strollTo(PLAY_POT);
    press(A);
    flyTo(STARLESS, NULL);
    go(-3, .8f);
    go(-.9f, 3.4f);
    look(sites[NOUGHT].x, sites[NOUGHT].z, .06f);
    hear(NOUGHT, "DINGER");
    shut();
    assert(completed(&g.p, Q_PLAY) && g.play.rising > 0);
    look(-1.2f, 6, -.2f);
    pauseSteps(44);
    mark("numberSeven");
    pauseSteps(RISING_TICKS);
    Save kept = safeProfile(&g), back;
    assert(valid(&kept) && writeSave(g.slot, &kept) && load(g.slot, &back) == SLOT_READY && back.playtime == g.p.playtime);
    puts("PASS six small clouds in one line, a bell that wouldn't, and the seventh star");
}
static void fightHeadwind(int mode, int hp) {
    Save p = yard(ALL_LINED_UP, LONG_HALLWAY, 0, 1);
    p.hp = hp;
    p.tea = 3;
    resume(&g, p);
    g.opt.mode = mode;
    assert(!tuneHeard(&g.p, M_COMEIN));
    int puffed = 0, still = 0, aside = 0;
    Point was = {0};
    for (int n = 0; n < 24000 && g.enemy[HEADWIND_FOE].hp > 0; n++) {
        Enemy *e = g.enemy + HEADWIND_FOE;
        int desk = 0;
        float near = 1e9f;
        for (int i = 0; i < HALL_DESKS; i++) {
            float d = dist(hallDesks[i].x - g.p.x, hallDesks[i].z - g.p.z);
            if (d < near && hallDesks[i].z < e->z - 1)
                near = d, desk = i;
        }
        float dx = hallDesks[desk].x - e->x, dz = hallDesks[desk].z - e->z, d = fmaxf(.1f, dist(dx, dz));
        int dart = -1;
        for (int k = HALL_FOES; k < HEADWIND_FOE; k++)
            if (g.enemy[k].hp > 0 && !e->stun && !g.play.blowing && dist(g.enemy[k].x - g.p.x, g.enemy[k].z - g.p.z) < 3.4f)
                dart = k;
        puffed += e->stun == OUT_OF_PUFF - 1;
        assert(!solid(LONG_HALLWAY, g.p.x, g.p.z, .3f));
        still = dist(g.p.x - was.x, g.p.z - was.z) < .01f && e->stun && dist(e->x - g.p.x, e->z - g.p.z) > 3 ? still + 1 : 0;
        was = (Point){g.p.x, g.p.z};
        if (still > 8)
            aside = 40, still = 0;
        if (g.page != PLAY)
            press(B);
        else if (aside && aside--) // There's a desk in the way
            headFor(g.p.x + (g.p.x > hallDesks[desk].x ? 3 : -3), g.p.z, .1f, 0);
        else if (g.p.hp < 55 && g.p.tea)
            drinkTea();
        else if (dart >= 0)
            headFor(g.enemy[dart].x, g.enemy[dart].z, 1.3f, n % 6 == 0 ? X : 0);
        else if (e->stun && behindDesk(g.p.x, g.p.z, e->x, e->z)) // Round it, not through it
            headFor(hallDesks[desk].x + (hallDesks[desk].x > 1 ? -1.9f : 1.9f), hallDesks[desk].z, .1f, 0);
        else if (e->stun || (e->state == RECOVER && e->wait && !g.play.blowing))
            headFor(e->x, e->z, 1.9f, n % 6 == 0 ? X : 0);
        else
            headFor(hallDesks[desk].x + 1.4f * dx / d, hallDesks[desk].z + 1.4f * dz / d, .3f, !g.play.blowing && e->wind && e->wind < 10 && g.energy > 20 ? B : 0);
        if (g.p.area != LONG_HALLWAY)
            break;
    }
    fprintf(stderr, "     mode %d, entry %d, the Headwind has %d left, traveler %d, %d cups, out of puff %d times\n", mode, hp, g.enemy[HEADWIND_FOE].hp, g.p.hp, g.p.tea, puffed);
    assert(g.p.playtime & BEAT_HEADWIND && puffed && valid(&g.p) && research(&g.p, LEAF_HEADWIND) == FIELD_NOTE);
    for (int n = HALL_FOES; n < HALL_END; n++)
        assert(g.enemy[n].hp <= 0);
    assert(tuneHeard(&g.p, M_COMEIN));
    assert(hp == 100 || g.p.tea < 3);
}

void playChecks(void) {
    // The bits come in the right order, or not at all
    for (unsigned k = 0; k <= PLAYTIME_BITS; k++) {
        Save p = yard(k, FIELD, 0, -27);
        bool calm = k & (BEAT_HEADWIND | SAID_SORRY);
        bool fine = !k || (k & ASKED_BELL && (k == ASKED_BELL || k & SAW_DAWDLE) && (!(k & IN_LINE) || k & MET_THIMBLE) && (!(k & FOUND_SEVENTH) || k & IN_LINE) &&
                           (!(k & HAS_NOTE) || (k & IN_LINE && k & SAW_HEADWIND && !calm)) && (!calm || k & SAW_HEADWIND) && !(k & BEAT_HEADWIND && k & SAID_SORRY) &&
                           (!(k & SAID_SORRY) || k & IN_LINE) && (!(k & BLOWN_BACK) || calm) && (!(k & SEVENTH_UP) || k & FOUND_SEVENTH));
        assert(validPlaytime(&p) == fine);
    }
    Save p = yard(PLAYTIME_BITS + 1, FIELD, 0, -27);
    assert(!valid(&p));
    p = yard(ASKED_BELL, FIELD, 0, -27);
    p.wave = SEA_DONE & ~SIXTH_UP;
    assert(!valid(&p)); // Number six first
    for (int area = DAWDLE; area <= LONG_HALLWAY; area++) {
        p = yard(ASKED_BELL, area, 0, -11);
        assert(!valid(&p));
    }
    // The next direction must not point at a pupil already in line.
    static Game follow;
    follow = (Game){.p = yard(MET_THIMBLE * 2 - 1, DAWDLE, 0, -9), .page = PLAY};
    follow.p.tracked = Q_PLAY;
    for (int i = 0; i < SMALL_CLOUDS; i++) {
        for (int choice = 0; choice < GUIDE_CHOICES; choice++) {
            follow.p.guideChoice = choice;
            const Task *step = goal(&follow);
            int site = !i || i == SMALL_CLOUDS - 1 ? SMALL_CLOUD + i : THIMBLE;
            assert(step->site == site && questStep(&follow, Q_PLAY)->site == site);
            assert(showNeedle(&follow) == (choice >= GUIDE_TRAVELER));
            Point to;
            Site at = liveSite(&follow, site);
            assert(destination(&follow, &to) && dist(at.x - to.x, at.z - to.z) < .01f);
            const char *hint = hintFor(&follow, Q_PLAY);
            assert(hint && strstr(hint, !i ? "badge" : site == THIMBLE ? "at play" : "next step"));
        }
        playVisit(&follow, SMALL_CLOUD + i);
    }
    assert(goal(&follow)->site == SEESAW && !playNow(&follow));
    // Every order you could ask them in. A wrong one gives a clue.
    // Asking the teacher names the right one until that pupil joins.
    static const char *const after[SMALL_CLOUDS] = {"FRONT", "behind Puff", "behind Drizzle", "behind Flurry", "in front of Late", "always last"};
    int orders = 0;
    for (int code = 0; code < 720; code++, orders++) {
        int order[SMALL_CLOUDS], left[SMALL_CLOUDS] = {0, 1, 2, 3, 4, 5}, n = SMALL_CLOUDS;
        for (int i = 0, k = code; i < SMALL_CLOUDS; i++) {
            int at = k % n;
            k /= n;
            order[i] = left[at];
            for (int j = at; j < n - 1; j++)
                left[j] = left[j + 1];
            n--;
        }
        Game t = {.page = PLAY, .p = yard(MET_THIMBLE * 2 - 1, DAWDLE, 0, -9)};
        int rounds = 0;
        for (; !(t.p.playtime & IN_LINE); rounds++)
            for (int i = 0; i < SMALL_CLOUDS && !(t.p.playtime & IN_LINE); i++) {
                int line = t.play.line, who = order[i];
                bool standing = cloudInLine(&t, who);
                const char *said = playVisit(&t, SMALL_CLOUD + who);
                if (standing || who != line) {
                    assert(said && strlen(said) <= 157 && t.play.line == line && (standing || strstr(said, after[who])));
                    const char *help = playVisit(&t, THIMBLE);
                    const Task *now = playNow(&t);
                    assert(strlen(help) <= 157 && strstr(help, names[line]));
                    assert(now && now->site == SMALL_CLOUD + line && strstr(now->goal, names[line]));
                    assert(questStep(&t, Q_PLAY) == now);
                } else
                    assert(t.play.line == line + 1 && !t.play.calledNext);
            }
        assert(rounds <= SMALL_CLOUDS && valid(&t.p));
    }
    assert(orders == 720);
    // Anybody can walk, run or jump all day and stay inside the fence, and inside the school
    for (int area = DAWDLE; area <= LONG_HALLWAY; area++)
        for (int k = 0; k < 24; k++) {
            p = yard(ALL_LINED_UP, area, 0, area == DAWDLE ? -9 : -15);
            p.yaw = k * PI / 12;
            resume(&g, p);
            for (int n = 0; n < 600; n++) {
                step(&g, (Cmd){.z = n < 420, .held = SPRINT, .hit = n % 60 == 30 ? Y : 0});
                assert(area == DAWDLE ? dist(g.p.x, g.p.z) < DAWDLE_ROUND : fabsf(g.p.x) < HALL_WIDE && fabsf(g.p.z) < HALL_DEEP);
                if (g.page != PLAY)
                    break;
            }
            Save kept = safeProfile(&g);
            assert(valid(&kept) && !solid(area, kept.x, kept.z, .3f));
        }
    // The seesaw, steering any way at all. You always come down somewhere you can stand
    for (int k = 0; k < 32; k++) {
        resume(&g, yard(ALL_LINED_UP, DAWDLE, 4.8f, 5.6f));
        strollTo(SEESAW);
        press(A);
        assert(g.play.seesaw);
        float a = k * PI / 16, top = 0;
        for (int n = 0; n < 260 && (g.play.seesaw || g.y > 0); n++) {
            headFor(g.p.x + 9 * sinf(a), g.p.z + 9 * cosf(a), .1f, 0);
            top = fmaxf(top, g.y);
        }
        if (g.y > 0 || top <= BELL_HEIGHT - .4f || solid(DAWDLE, g.p.x, g.p.z, .3f))
            fprintf(stderr, "Way %d: up %.2f, now at %.2f %.2f %.2f\n", k, top, g.p.x, g.y, g.p.z);
        assert(g.y <= 0 && top > BELL_HEIGHT - .4f && !solid(DAWDLE, g.p.x, g.p.z, .3f) && g.p.hp == 100);
    }
    // Nobody can reach the bell just by jumping
    for (int n = 0; n < 2; n++) {
        resume(&g, yard(ALL_LINED_UP, DAWDLE, 6.6f, 9.2f));
        for (int i = 0; i < 600; i++)
            headFor(sites[BELL_TOWER].x, sites[BELL_TOWER].z, .1f, i % 40 == 0 ? Y : 0);
        assert(!(g.p.playtime & FOUND_SEVENTH));
    }
    // The gold line, in all three modes. Nothing goes over it, either way
    for (int mode = 0; mode < 3; mode++)
        for (int at = -1; at <= 1; at++) {
            resume(&g, yard(ALL_LINED_UP, LONG_HALLWAY, 2.4f * at, HALL_LINE - 1.6f));
            g.opt.mode = mode;
            int hp = g.enemy[HEADWIND_FOE].hp;
            assert(hostile(&g, HEADWIND_FOE));
            for (int i = 0; i < 1500; i++) {
                step(&g, (Cmd){0});
                for (int n = HALL_FOES; n < HALL_END; n++)
                    assert(g.enemy[n].hp <= 0 || g.enemy[n].z > HALL_LINE);
                assert(g.p.hp == 100 && !g.play.blowing);
            }
            strike(&g, HEADWIND_FOE, BOW, 60);
            assert(g.enemy[HEADWIND_FOE].hp == hp);
        }
    // The big one goes round a desk. It only pushes, and it never pushes you through anything
    for (int i = 0; i < HALL_DESKS; i++) {
        float ex = 0, ez = 12.4f, dx = hallDesks[i].x - ex, dz = hallDesks[i].z - ez, d = dist(dx, dz);
        assert(behindDesk(hallDesks[i].x + 1.4f * dx / d, hallDesks[i].z + 1.4f * dz / d, ex, ez));
        assert(!behindDesk(hallDesks[i].x - 1.4f * dx / d, hallDesks[i].z - 1.4f * dz / d, ex, ez));
    }
    // Keep the original Adventure fight. Repeat the whole room from
    // below the quick-use threshold on each difficulty.
    fightHeadwind(1, 100);
    for (int mode = 0; mode < 3; ++mode)
        fightHeadwind(mode, 54);
    // Either way it's the same wind, and the same box, once
    for (int way = 0; way < 2; way++) {
        resume(&g, yard(ALL_LINED_UP | SAW_HEADWIND | (way ? BEAT_HEADWIND : SAID_SORRY), LONG_HALLWAY, 0, 1));
        assert(!hostile(&g, HEADWIND_FOE));
        strollTo(WIND_FRIEND);
        hear(WIND_FRIEND, NULL);
        shut();
        strollTo(LOST_CHEST);
        int gold = g.p.gold;
        hear(LOST_CHEST, "sandwich");
        shut();
        assert(g.p.gold == gold + 45 && stock(&g.p, SKY_GLASS) == 2);
        hear(LOST_CHEST, "mitten");
        shut();
        assert(g.p.gold == gold + 45 && valid(&g.p));
    }
    // You can finish the story and never set foot in school
    resume(&g, yard(MET_THIMBLE * 2 - 1, DAWDLE, 0, -9));
    lineUp(NULL, NULL);
    upAndOver(NULL);
    assert(!(g.p.playtime & SAW_HEADWIND) && g.p.hp == 100 && goal(&g)->site == PLAY_POT);
    // Leave them half lined up, and they're off again when you come back. They're only small
    resume(&g, yard(MET_THIMBLE * 2 - 1, DAWDLE, 0, -9));
    strollTo(SMALL_CLOUD);
    press(A);
    assert(g.play.line == 1);
    g.p.tracked = Q_PLAY;
    assert(goal(&g)->site == THIMBLE);
    strollTo(THIMBLE);
    hear(THIMBLE, "Drizzle");
    shut();
    assert(goal(&g)->site == SMALL_CLOUD + 1);
    strollTo(SMALL_CLOUD + 5);
    hear(SMALL_CLOUD + 5, "always last");
    shut();
    assert(goal(&g)->site == SMALL_CLOUD + 1 && g.play.line == 1);
    pauseSteps(CLOUD_TROT + 10);
    go(1.5f, 7);
    look(0, linePlace(0).z, .1f);
    hear(SMALL_CLOUD, "standing SO nicely"); // Wherever it's standing now, that's where it is
    shut();
    Save kept = safeProfile(&g);
    resume(&g, kept);
    assert(!g.play.line && !g.play.calledNext && valid(&g.p) && playTask(&g.p, Q_PLAY)->site == SMALL_CLOUD);
    assert(goal(&g)->site == SMALL_CLOUD && strstr(hintFor(&g, Q_PLAY), "badge"));
    // Everywhere that the teapot goes, from everywhere it stops
    static const int from[] = {SEA_POT, HALF_POT, POT_WHEEL, PLAY_POT};
    for (int i = 0; i < COUNT(from); i++) {
        p = yard(ALL_LINED_UP | FOUND_SEVENTH | SEVENTH_UP, sites[from[i]].area, 0, from[i] == POT_WHEEL ? -3 : from[i] == HALF_POT ? -9 : -11.2f);
        assert(valid(&p));
        int at[POT_PLACES], n = potPlaces(&p, at);
        assert(n == 3);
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
    static const int town[] = {THIMBLE, GRUB, POCKETS, BELL_TOWER, CHALK_SQUARES, SMALL_CLOUD, SMALL_CLOUD + 3, SMALL_CLOUD + 5};
    static const unsigned when[] = {SAW_DAWDLE * 2 - 1, ALL_LINED_UP, ALL_LINED_UP | FOUND_SEVENTH};
    for (int w = 0; w < COUNT(when); w++) {
        resume(&g, yard(when[w], DAWDLE, 0, -9));
        for (int i = 0; i < COUNT(town) * 3; i++) {
            strollTo(town[i % COUNT(town)]);
            press(A); // The next small cloud only trots off, and says so
            assert(g.page == TALK ? g.dialog == town[i % COUNT(town)] && strlen(g.msg) <= 157 : g.play.line && !(g.p.playtime & IN_LINE));
            shut();
        }
    }
    puts("PASS 720 ways to ask six small clouds, one bell, and a wind that only wanted them to come in");
}
