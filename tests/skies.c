#include "pilot.h"
#include "mixer.h"
#include <string.h>

// Whatever the weather. A week with Izzy and a hen, by sitting and waiting:
// every page of the book, a snowman and a musical box. Then the rules.
static void hears(int site, const char *has, const char *frame) {
    assert(nearest(&g) == site);
    press(A);
    if (g.page != TALK || !strstr(g.msg, has))
        fprintf(stderr, "%s, page %d, says: %s\n", sites[site].name, g.page, g.msg);
    assert(g.page == TALK && g.dialog == site && strstr(g.msg, has) && strlen(g.msg) <= 157);
    if (frame)
        pauseSteps(24), mark(frame);
    press(A);
    assert(g.page == PLAY && valid(&g.p));
}
static bool booked(int sky) {
    return g.p.skies >> sky & 1;
}
void weatherWalk(void) {
    assert(g.p.area == HOME && (g.p.flags & DEED) && sideOpen(&g.p, SIDE_SKIES) && sideOpen(&g.p, SIDE_TUNES) && sideSite(&g.p, SIDE_SKIES) == IZZY_BARR);
    strollTo(CELLAR_HATCH);
    use(CELLAR_HATCH);
    strollTo(MUSIC_BOX);
    pauseSteps(130); // Long enough for the hall's own tune to count
    assert(tuneHeard(&g.p, M_TREASURE) && listenTo(&g).theme == M_TREASURE);
    use(MUSIC_BOX);
    assert(g.p.boxTune && listenTo(&g).theme == g.p.boxTune - 1 && valid(&g.p));
    int first = g.p.boxTune;
    use(MUSIC_BOX);
    assert(g.p.boxTune != first || tunesHeard(&g.p) == 1);
    pauseSteps(30);
    look(sites[MUSIC_BOX].x, sites[MUSIC_BOX].z, .2f);
    mark("musicalBox");
    while (g.p.boxTune) // All the way round, and off again
        use(MUSIC_BOX);
    use(MUSIC_BOX);
    int box = g.p.boxTune;
    strollTo(CELLAR_OUT);
    use(CELLAR_OUT);
    assert(g.p.area == HOME);
    pauseSteps(60);
    assert(listenTo(&g).theme == box - 1); // It follows you upstairs, and stops at the door
    go(0, -2.4f);
    use(LEAVE);
    assert(g.p.area == FIELD && listenTo(&g).theme != M_TREASURE);
    strollTo(IZZY_BARR);
    hears(IZZY_BARR, "Izzy Barr", "izzyBarr");
    hears(IZZY_BARR, "Barometer thinks", NULL);
    strollTo(WEATHER_HEN);
    hears(WEATHER_HEN, "tomorrow", "barometer");
    bool snowman = false, wet = false;
    for (int sat = 0; sat < 60 && (skiesSeen(&g.p) < SKIES || !snowman); sat++) {
        strollTo(WEATHER_SEAT);
        int day = g.p.sunrises, clock = g.p.clock;
        use(WEATHER_SEAT);
        assert(g.page == PLAY && (g.p.sunrises == day ? g.p.clock > clock : g.p.sunrises == day + 1 && g.p.clock < 60) && valid(&g.p));
        for (int i = 0; i < 260 && g.notice; i++) // Notices wait their turn
            pauseSteps(1);
        pauseSteps(40);
        Weather w = weatherAt(&g.p);
        if (w.rumble > .5f && !booked(SKY_RUMBLE)) {
            pauseSteps(700);
            assert(booked(SKY_RUMBLE) && g.p.hp == 100);
        }
        if (w.rain > .5f && !wet) {
            wet = true;
            look(sites[IZZY_BARR].x, sites[IZZY_BARR].z, .1f);
            mark("inTheRain");
        }
        if (w.bow > .5f)
            assert(booked(SKY_BOW));
        if (w.snow > .4f && !snowman) {
            assert(booked(SKY_VILLAGE_SNOW) && listenTo(&g).theme == M_SNOWDAY);
            strollTo(SNOW_HEAP);
            for (int k = 0; k < FULL_SNOWMAN; k++) {
                assert(snowRolled(&g.p) == k && nearest(&g) == SNOW_HEAP);
                use(SNOW_HEAP);
                pauseSteps(30);
            }
            assert(snowRolled(&g.p) == FULL_SNOWMAN && snowmen(&g.p) == 1);
            press(A); // He's a good listener
            assert(g.page == TALK);
            press(A);
            strollTo(WEATHER_HEN); // Somewhere to have come from
            strollTo(SNOW_HEAP);
            look(sites[SNOW_HEAP].x, sites[SNOW_HEAP].z, .1f);
            mark("snowman");
            assert(g.skies.steps > 4);
            snowman = true;
            // It's coming down all day, up there as well. Mitten's hat has snow on it.
            travelTo(bellSite(MAP_SPINE));
            for (int i = 0; i < 400 && !booked(SKY_PASS_SNOW); i++)
                pauseSteps(1);
            assert(g.p.area == SPINE && booked(SKY_PASS_SNOW) && listenTo(&g).theme == M_PASS);
            mark("passInSnow");
            use(bellSite(MAP_SPINE));
            while (g.far.at != MAP_VALE)
                press(R);
            press(A);
            assert(g.page == PLAY && g.p.area == FIELD);
        }
    }
    fprintf(stderr, "Sunrise %d, %d skies, %x\n", g.p.sunrises, skiesSeen(&g.p), g.p.skies);
    assert(skiesSeen(&g.p) == SKIES && snowman && !sideDone(&g.p, SIDE_SKIES));
    int xp = g.p.xp;
    strollTo(IZZY_BARR);
    hears(IZZY_BARR, "umbrella", NULL);
    assert(g.p.skies & OWNS_UMBRELLA && g.p.xp > xp && sideDone(&g.p, SIDE_SKIES) && !sideOpen(&g.p, SIDE_SKIES));
    while (weatherAt(&g.p).rain < .5f) {
        strollTo(WEATHER_SEAT);
        use(WEATHER_SEAT);
        pauseSteps(30);
    }
    assert(umbrellaUp(&g));
    look(sites[IZZY_BARR].x, sites[IZZY_BARR].z, .1f);
    pauseSteps(200);
    mark("umbrella");
    strollTo(IZZY_BARR);
    hears(IZZY_BARR, "get wet", NULL);
    assert(!umbrellaUp(&g));
    hears(IZZY_BARR, "Button undone", NULL);
    assert(umbrellaUp(&g) && valid(&g.p));
    puts("PASS seven skies, one hen who was right about all of them, a snowman and a tune to go home to");
}

static Game t;
static const Save owner = {.hp = 100, .area = FIELD, .x = -38, .z = -32.8f, .gold = 100, .xp = 900, .flags = ARMED | FORGED | WOOD | BOSS | HATCH | PAID | DEED, .puzzle = 3, .weapon = SWORD, .homes = 63, .club = IN_CLUB};

static void calendar(void) {
    // Fifteen days, every place with a sky, five minutes at a time. Nothing
    // leaps, nothing leaves its range, and each kind of sky really turns up.
    int seen[AREAS][5] = {{0}};
    for (int area = 0; area < AREAS; area++) {
        if (!outside(area) && !openAir(area))
            continue;
        Save p = {.area = area, .table = DAWN_CAME};
        Weather last = weatherAt(&p);
        for (int k = 0; k < 60 * 24 * 12; k++) {
            passTime(&p, 5 * MINUTE_TICKS);
            Weather w = weatherAt(&p);
            const float now[] = {w.rain, w.snow, w.fog, w.wind, w.lying, w.mist, w.cloud, w.rumble}, was[] = {last.rain, last.snow, last.fog, last.wind, last.lying, last.mist, last.cloud, last.rumble};
            for (int i = 0; i < COUNT(now); i++) {
                if (!(now[i] >= 0 && now[i] <= 1) || fabsf(now[i] - was[i]) > .35f)
                    fprintf(stderr, "%s, sunrise %d, clock %d: %d is %.2f after %.2f\n", places[area].name, p.sunrises, p.clock, i, now[i], was[i]);
                assert(now[i] >= 0 && now[i] <= 1 && fabsf(now[i] - was[i]) <= .35f);
            }
            assert(!(w.rain > .1f && w.snow > .1f));
            seen[area][0] += w.rain > .4f, seen[area][1] += w.snow > .4f, seen[area][2] += w.fog > .4f, seen[area][3] += w.wind > .55f, seen[area][4] += w.rumble > .5f;
            last = w;
        }
    }
    assert(seen[FIELD][0] && seen[FIELD][1] && seen[FIELD][2] && seen[FIELD][3] && seen[FIELD][4]);
    assert(!seen[SPINE][0] && seen[SPINE][1] && seen[MARCH][2] && seen[MARCH][0] && seen[BELLBOUGH][0] && seen[BLACKROOT][2] && seen[GULLY][3] && seen[GLASS_COAST][2] && seen[KINGS_REST][0]);
    assert(!seen[KINGS_REST][1] && !seen[MARCH][1]); // Snow keeps to the valley and the hills
    Save lid = {.area = KINGS_REST};
    for (int k = 0; k < 3 * 24 * 12; k++, passTime(&lid, 5 * MINUTE_TICKS))
        assert(!weatherAt(&lid).rain); // Not with the lid on
    // Snow lies until the small hours and has gone by sunrise.
    Save p = {.area = FIELD, .sunrises = 8, .clock = 15 * 60 * MINUTE_TICKS};
    assert(dayInMind(8) == DAY_SNOWY && weatherAt(&p).lying == 1);
    p.clock = DAY_TICKS - 1;
    assert(weatherAt(&p).lying < .01f && weatherAt(&p).fog == 0);
    printf("PASS fifteen days of weather over %d skies\n", 12);
}
static void harmless(void) {
    // The same steps in every weather end in the same place with the same heart.
    float x[4], z[4];
    static const int days[] = {0, 3, 8, 13};
    for (int k = 0; k < 4; k++) {
        t = (Game){0};
        Save p = owner;
        p.skies = MET_IZZY - 1; // No notices
        p.sunrises = days[k];
        p.clock = 7 * 60 * MINUTE_TICKS;
        p.x = 0, p.z = -20;
        resume(&t, p);
        for (int i = 0; i < 300; i++)
            step(&t, (Cmd){.z = 1});
        x[k] = t.p.x, z[k] = t.p.z;
        assert(t.p.hp == 100 && t.p.gold == 100 && dist(t.p.x, t.p.z + 20) > 8);
        if (k)
            assert(fabsf(x[k] - x[0]) < .001f && fabsf(z[k] - z[0]) < .001f);
    }
    puts("PASS nobody is hurt, slowed or blown about by any of it");
}
static void records(void) {
    Save p = owner;
    p.skies = OWNS_UMBRELLA;
    assert(!valid(&p)); // Only for a full book
    p.skies = (MET_IZZY - 1) | MET_IZZY | OWNS_UMBRELLA;
    assert(valid(&p));
    p.skies = MET_IZZY | SHUT_UMBRELLA;
    assert(!valid(&p));
    p.skies = 1u << 16;
    assert(!valid(&p));
    p.skies = 0;
    p.boxTune = 3;
    assert(!valid(&p)); // It only plays what you've heard
    p.heardTunes[0] = 4;
    assert(valid(&p) && tuneHeard(&p, 2) && tunesHeard(&p) == 1);
    p.boxTune = THEMES + 1;
    assert(!valid(&p));
    p.boxTune = 0;
    for (int k = THEMES; k < 32*TUNE_WORDS; k++) {
        p.heardTunes[k/32] |= 1u << (k%32);
        assert(!valid(&p));
        p.heardTunes[k/32] &= ~(1u << (k%32));
    }
    for (int i = 0; i < TUNE_WORDS; i++) // There's a bit for each one there is, and none for any that there aren't
        for (int k = 0; k < 32; k++)
            assert(tunesWritten(i, 1u << k) == (32 * i + k < THEMES));
    assert(!tunesWritten(TUNE_WORDS, 1));
    // Something new on the board counts, wherever on the board it is
    for (int k = 0; k < 32 * SIDE_WORDS; k++) {
        BoardNews was = {0}, now = {0};
        assert(!newsSince(now, was));
        now.sides[k / 32] = 1u << k % 32;
        assert(newsSince(now, was) && !newsSince(was, now) && !newsSince(now, now));
    }
    for (int id = 0; id < QUEST_COUNT; id++) {
        BoardNews was = {0}, now = {.chapters = onePage(id)};
        assert(newsSince(now, was) && !newsSince(was, now) && !newsSince(now, now));
    }
    // Out and back again
    p.heardTunes[(THEMES-1)/32] |= 1u << ((THEMES-1)%32);
    p.heardTunes[1] |= 1u << 31;
    p.boxTune = THEMES;
    p.skies = MET_IZZY | 5 | 2u << SNOW_ROLLED | 3u << SNOWMEN;
    assert(valid(&p) && writeSave(2, &p));
    Save q;
    assert(load(2, &q) == SLOT_READY && q.skies == p.skies && q.boxTune == p.boxTune && !memcmp(q.heardTunes, p.heardTunes, sizeof p.heardTunes));
    // The last bit of word four and the first of word five both play.
    // Skip every missing tune and wind down after the last known one.
    Game box = {.p = owner};
    const int road[] = {M_GREYMILE, M_HALFTEETH, M_SILENTREED, M_TONGUETIED, M_SUNONLEAD, M_READOUT,
                        M_MATCHSTICK, M_SECONDARM, M_LINETENDER, M_WAITABELL, M_ONEGLOVE,
                        M_THROUGHLEAD, M_LINENPART, M_KNUCKLES, M_HOTCUP};
    for (int i = 0; i < COUNT(road); i++)
        box.p.heardTunes[road[i]/32] |= 1u << (road[i]%32);
    assert(tunesHeard(&box.p) == COUNT(road));
    for (int i = 0; i <= COUNT(road); i++) {
        assert(!skyVisit(&box, MUSIC_BOX));
        int expect = i < COUNT(road) ? road[i] + 1 : 0;
        assert(box.p.boxTune == expect && valid(&box.p) && writeSave(2, &box.p));
        Save back;
        assert(load(2, &back) == SLOT_READY && back.boxTune == expect);
        assert(tunesHeard(&back) == COUNT(road) && !memcmp(back.heardTunes, box.p.heardTunes, sizeof back.heardTunes));
        box.p = back;
    }
    // He goes in the night. The count of him doesn't.
    skyMorning(&q);
    assert(!snowRolled(&q) && snowmen(&q) == 3 && valid(&q));
    // Every tune has a name of its own that fits on the notice, and so does every page.
    for (int k = 0; k < THEMES; k++) {
        assert(tuneNames[k] && strlen(tuneNames[k]) > 2 && strlen(tuneNames[k]) <= 34);
        for (int j = 0; j < k; j++)
            assert(strcmp(tuneNames[k], tuneNames[j]));
    }
    // Whatever she still wants, and on whatever day, Izzy's sentence fits.
    for (int day = 0; day < 15; day++)
        for (int mask = 0; mask < 1 << SKIES; mask++) {
            t = (Game){0};
            p = owner;
            p.sunrises = day;
            p.skies = MET_IZZY | mask;
            resume(&t, p);
            const char *line = skyVisit(&t, IZZY_BARR);
            assert(strlen(line) <= 157);
            line = skyVisit(&t, WEATHER_HEN);
            assert(strlen(line) <= 157 && line[0] == 'S');
        }
    // The hen's right, for a whole fifteen days.
    for (int sky = 0; sky < SKIES; sky++)
        for (int day = 0; day < 15; day++) {
            p = owner;
            p.sunrises = day;
            p.area = sky == SKY_PASS_SNOW ? SPINE : FIELD;
            p.sunrises += daysUntil(&p, sky);
            bool came = false;
            for (int m = 0; m < 24 * 12 && !came; m++) {
                p.clock = m * 5 * MINUTE_TICKS;
                Weather w = weatherAt(&p);
                came = sky == SKY_SHOWER ? w.rain > .5f : sky == SKY_BOW ? w.bow > .4f : sky == SKY_RUMBLE ? w.rumble > .5f : sky == SKY_FOG ? w.fog > .5f : sky == SKY_BLOW ? w.wind > .7f && w.rain < .1f && !w.snow : w.snow > .4f;
            }
            if (!came)
                fprintf(stderr, "Sky %d promised for sunrise %d\n", sky, p.sunrises);
            assert(came);
        }
    puts("PASS a week of saved weather, 56 names, and a hen who keeps her promises");
}
static void tunes(void) {
    // Each place that used to borrow a tune has its own.
    static const struct {
        int area, theme;
    } own[] = {{SPINE, M_PASS}, {TREASURE_HALL, M_TREASURE}, {COTTAGE_LOFT, M_COTTAGE}, {SUNROOM, M_COTTAGE}, {BIG_ROOM, M_COTTAGE}, {BACK_YARD, M_COTTAGE}, {SNUG, M_COTTAGE}, {SWEET_SHOP, M_NEIGHBOR}, {CAT_HOTEL, M_NEIGHBOR},
               {NET_LOFT, M_VISITS}, {TOP_BAKERY, M_VISITS}, {COCOA_ROOM, M_VISITS}, {SCHOOLROOM, M_SCHOOL}, {PILLOW, M_PILLOW}, {OBSERVATORY, M_STARS}, {TIDE_CAVES, M_CAVES}, {GULLY, M_TIPTOE}, {CROOKED_FIELD, M_TIPTOE}, {DRIPPING_POOL, M_CAVES}, {DRAUGHTY_CORRIE, M_TIPTOE}, {HUMMING_HOLLOW, M_BRIAR}};
    for (int i = 0; i < COUNT(own); i++) {
        Game a = {.page = PLAY, .p = {.hp = 100, .area = own[i].area}};
        assert(listenTo(&a).theme == own[i].theme);
        a.p.boxTune = 1; // The box is only for home
        bool house = own[i].area == TREASURE_HALL || own[i].area == COTTAGE_LOFT || own[i].area == SUNROOM || own[i].area == BIG_ROOM || own[i].area == BACK_YARD || own[i].area == SNUG;
        assert(listenTo(&a).theme == (house ? 0 : own[i].theme));
    }
    for (int k = 0; k < HOLLOWS; k++) { // And once they're settled, it's quiet
        Game quiet = {.page = PLAY, .p = {.hp = 100, .area = CROOKED_FIELD + k, .second = SECOND_BITS}};
        assert(listenTo(&quiet).theme == (k == TANGLE_HARP ? M_PILLOW : M_HUSH));
    }
    Game a = {.page = PLAY, .p = {.hp = 100, .area = GULLY, .gully = HAD_SUPPER}};
    assert(listenTo(&a).theme == M_GULLY);
    a.p = (Save){.hp = 100, .area = FIELD, .clock = 4 * 60 * MINUTE_TICKS};
    assert(listenTo(&a).theme == M_FIELDS);
    a.p.x = 140;
    assert(listenTo(&a).theme == M_WILD);
    a.p.x = 0, a.p.z = SOUTH_EDGE - 20;
    assert(listenTo(&a).theme == M_SALT);
    a.p.z = 0, a.p.clock = 435 * MINUTE_TICKS;
    assert(listenTo(&a).theme == M_RAIN);
    a.p.sunrises = 8;
    assert(listenTo(&a).theme == M_SNOWDAY);
    puts("PASS fifteen new tunes, each where it belongs");
}
static void company(void) {
    // Fog hides boots. Thunder is a sound, a page and nothing else.
    t = (Game){0};
    Save p = owner;
    p.sunrises = 1;
    p.skies = MET_IZZY;
    p.clock = (int)(10.8f * 60) * MINUTE_TICKS;
    resume(&t, p);
    assert(weatherAt(&t.p).rumble > .5f);
    bool rolled = false;
    for (int i = 0; i < 1500; i++) {
        step(&t, (Cmd){0});
        rolled |= t.sound == FAR_THUNDER;
    }
    assert(rolled && t.p.skies & 1u << SKY_RUMBLE && t.p.hp == 100 && t.page == PLAY);
    // The snowman is solid, but never on top of anybody.
    p = owner;
    p.sunrises = 8;
    p.clock = 6 * 60 * MINUTE_TICKS;
    p.x = sites[SNOW_HEAP].x, p.z = sites[SNOW_HEAP].z;
    assert(skyOpen(&p, SNOW_HEAP));
    p.skies = MET_IZZY | 3u << SNOW_ROLLED | 1u << SNOWMEN;
    assert(!snowmanBlocks(&p, FIELD, p.x, p.z, .3f));
    p.x += 2;
    assert(snowmanBlocks(&p, FIELD, sites[SNOW_HEAP].x, sites[SNOW_HEAP].z, .3f));
    p.sunrises = 0;
    assert(!skyOpen(&p, SNOW_HEAP));
    puts("PASS far-off thunder, and a snowman with manners");
}
void skiesChecks(void) {
    calendar();
    harmless();
    records();
    tunes();
    company();
}
