#ifdef NDEBUG
#undef NDEBUG
#endif
#include "mixer.h"
#include "sails.h"
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>

static Mixer a, b;
static const Soundscape levels = {.volume = 1, .music = 1, .effects = 1, .room = .19f};

static double energy(const int16_t *line, unsigned n) {
    double sum = 0;
    for (unsigned j = 0; j < n; ++j)
        sum += (double)line[j] * line[j];
    return sum;
}
static double powerAt(const int16_t *line, unsigned n, double hz) {
    double re = 0, im = 0, phase = 2. * PI * hz / MIX_HZ;
    for (unsigned j = 0; j < n; j++) {
        re += line[j] * cos(phase * j);
        im += line[j] * sin(phase * j);
    }
    return sqrt(re * re + im * im) / n;
}
// A one-sample callback always takes one fade step. Compare with real
// buffers through each independent change, including a long settled tail.
static void fadeChecks(void) {
    Soundscape *s = &a.scene;
    float *changes[] = {&s->volume, &s->music, &s->effects, &s->water,
                        &s->rain, &s->wind, &s->crossing, &s->room};
    for (int k = 0; k <= COUNT(changes); k++) {
        mixInit(&a);
        a.scene = a.level = levels;
        if (k < COUNT(changes))
            *changes[k] = .6f;
        b = a;
        int16_t chunk[257], one[257];
        for (int step = 0; step < 130; step++) {
            mixFrames(&a, chunk, COUNT(chunk));
            for (int j = 0; j < COUNT(one); j++)
                mixFrames(&b, one + j, 1);
            assert(!memcmp(chunk, one, sizeof chunk));
            assert(!memcmp(&a.level, &b.level, sizeof a.level));
        }
    }
}

static void ferrySounds(void) {
    Game g = {.page = BUTTON_PAGE, .p = {.hp = 100}};
    int16_t samples[8192];
    unsigned rate[3];
    for (int i = 0; i < 3; ++i) {
        mixInit(&a);
        g.opt.volume = g.opt.effects = 10;
        g.sound = TONE_LOW + i;
        mixGame(&a, &g);
        const Voice *v = a.voices + MUSIC_VOICES;
        assert(v[0].left && !!v[1].left == (i == 1) && !v[2].left);
        rate[i] = v[0].rate;
        mixFrames(&a, samples, COUNT(samples));
        assert(energy(samples, COUNT(samples)) > 100000 && !a.limited);
        mixInit(&a);
        g.opt.volume = 0;
        mixGame(&a, &g);
        mixFrames(&a, samples, COUNT(samples));
        assert(energy(samples, COUNT(samples)) == 0);
    }
    assert(rate[0] < rate[1] && rate[1] < rate[2]);
    puts("PASS two low sides, a level chord and a quiet crossing");
}
static void twoMills(void) {
    Game g = {.opt = {.volume = 10, .effects = 10}, .page = PLAY,
              .p = {.hp = 100, .area = WINDMERE, .x = -16, .z = 16}};
    int16_t samples[4096];
    assert(!listenTo(&g).mill && !listenTo(&g).water);
    int last = 0;
    for (int tooth = 2; tooth <= 9; ++tooth) {
        int t = last;
        while (t < last + 480 && windTooth(t) < tooth)
            ++t;
        assert(windTooth(t) == tooth && t > last + 60);
        assert(fabsf(sackLift(t) - (float[]){.5f, 1, .5f, 0}[(tooth - 2) % 4]) < .02f);
        last = t;
        for (int mode = 0; mode < 6; mode++) {
            mixInit(&a);
            g.p.parlors = mode == 0 ? 0 : MOUSE_WOKEN;
            g.p.x = mode == 2 ? 20 : -16;
            g.page = mode == 3 ? TALK : PLAY;
            g.p.area = mode == 4 ? MILL_ROOM : WINDMERE;
            g.opt.effects = mode == 5 ? 0 : 10;
            g.poseTime = t - 1;
            mixGame(&a, &g);
            Voice *v = a.voices + MUSIC_VOICES;
            assert(!v[0].left);
            g.page = PLAY;
            g.poseTime++;
            mixGame(&a, &g);
            mixGame(&a, &g);
            bool click = mode != 2 && mode != 3;
            assert(!!v[0].left == click && !v[2].left);
            assert(!!v[1].left == (click && mode && !(tooth & 3)));
            // Isolate the strike from wind and rain in the same mix.
            a.scene.wind = a.scene.rain = a.scene.water = 0;
            mixFrames(&a, samples, COUNT(samples));
            double e = energy(samples, COUNT(samples));
            assert((click && mode != 5 ? e > 10000 : e == 0) && !a.limited);
        }
    }
    g.p.area = DRUM_ROOM;
    assert(listenTo(&g).mill > .25f && listenTo(&g).water > .2f);
    puts("PASS the dry windmill, eight strokes, lift phase, distance, pause, mute and the water mill");
}
// Test the time heard at a border. The live game can call mixGame several
// times between audio callbacks, or update the scene only once for a block.
static void borderSongs(void) {
    enum { WAIT = MIX_HZ * 5 / 2 };
    static Game field;
    field = (Game){.opt = {.music = 10, .volume = 10, .effects = 10},
                   .page = PLAY, .p = {.hp = 100}};
    static Game far, third;
    far = field;
    far.p.x = 96;
    assert(listenTo(&far).theme == M_WILD);
    int16_t a[2048], b[2048];
    Mixer once, repeated;
    const int tunes[] = {M_FIELDS, M_FALLING, M_BLOSSOM};
    const int seasons[] = {SUMMER, AUTUMN, SPRING};
    for (int season = 0; season < 3; ++season) {
        field.p.year = YEAR_TURNS | (seasons[season] << YEAR_NOW);
        mixInit(&once);
        mixGame(&once, &field);
        mixFrames(&once, a, 512);
        assert(once.playing == tunes[season]);
        repeated = once;
        mixGame(&once, &far);
        // One scene change versus a burst of commands and irregular refresh.
        for (int n = 0; n < 211; n++)
            mixGame(&repeated, &far);
        for (int n = 0; n < WAIT - 1;) {
            int chunk = n % 2 ? 512 : 367;
            if (n + chunk >= WAIT)
                chunk = WAIT - n - 1;
            mixGame(&repeated, &far);
            mixFrames(&once, a, chunk);
            mixFrames(&repeated, b, chunk);
            assert(once.playing == tunes[season] && repeated.playing == once.playing);
            assert(!memcmp(a, b, chunk * sizeof *a));
            n += chunk;
        }
        // Pull the last old sample and 511 new ones in one callback.
        mixFrames(&once, a, 512);
        mixFrames(&repeated, b, 1);
        mixFrames(&repeated, b + 1, 511);
        assert(once.playing == M_WILD && repeated.playing == M_WILD);
        assert(once.position == 511 && repeated.position == 511);
        assert(!memcmp(a, b, 512 * sizeof *a));
        for (int i = 0; i < 40; ++i) {
            mixGame(&once, i & 1 ? &field : &far);
            mixFrames(&once, a, 2048);
            assert(once.playing == M_WILD);
        }
        third = field;
        third.p.z = SOUTH_EDGE - 1;
        assert(listenTo(&third).theme == M_SALT);
        mixGame(&once, &third);
        for (int i = 0; i < 27; i++)
            mixFrames(&once, a, 2048);
        assert(once.playing == M_SALT && once.position == 27 * 2048 - WAIT);

        mixGame(&once, &field);
        mixFrames(&once, a, 512);
        assert(once.playing == M_SALT);
        field.fight.conflict = 1;
        mixGame(&once, &field);
        mixFrames(&once, a, 1);
        assert(once.playing == M_CHASE && once.position == 1);
        field.fight.conflict = 0;
        mixGame(&once, &field);
        mixFrames(&once, a, 1);
        assert(once.playing == tunes[season] && once.position == 1);
    }
    puts("PASS 2.5 s country crossing in three seasons, interrupted, chained, adjacent callbacks and immediate danger");
}

// Trigger each effect with a fresh, audible mix. Compare with exactly
// the same atmosphere so background sound cannot satisfy the test.
static void hearEachEffect(void) {
    Game g = {.page = PLAY, .opt = {.volume = 10, .effects = 10},
              .p = {.area = FIELD, .x = sites[SMITH].x, .z = sites[SMITH].z}};
    int16_t line[4096], background[4096];
    for (int id = UI; id <= BAND_NOTE; ++id) {
        mixInit(&a);
        mixInit(&b);
        g.sound = 0;
        mixGame(&a, &g);
        g.sound = id;
        mixGame(&b, &g);
        bool voice = false;
        for (int j = MUSIC_VOICES; j < VOICES; j++)
            voice |= b.voices[j].left && b.voices[j].gain > 0;
        mixFrames(&a, background, COUNT(line));
        mixFrames(&b, line, COUNT(line));
        int peak = 0;
        for (int i = 0; i < COUNT(line); ++i) {
            int v = abs(line[i] - background[i]);
            if (v > peak)
                peak = v;
        }
        if (!voice || peak < 64)
            fprintf(stderr, "No distinct effect for %d (peak %d)\n", id, peak);
        assert(voice && peak >= 64 && !b.limited);
    }
    printf("PASS %d individual effects against their quiet controls\n", BAND_NOTE);

    g.sound = FOOT;
    g.moving = 1;
    g.stride = 1;
    mixInit(&a);
    mixGame(&a, &g);
    const Voice *shoe = &a.voices[MUSIC_VOICES], *turf = shoe + 1;
    assert(a.steps == 1 && shoe->gain > .05f && shoe->gain < .07f);
    assert(turf->left == MIX_HZ / 7 && turf->gain > .04f && turf->gain < .05f);
    g.moving = 0;
    mixInit(&b);
    mixGame(&b, &g);
    const Voice *tap = &b.voices[MUSIC_VOICES + 1];
    assert(tap->samples == turf->samples && tap->gain > .09f && tap->left > turf->left);
    g.p.area = INN;
    g.moving = 1;
    mixInit(&b);
    mixGame(&b, &g);
    assert(tap->samples != turf->samples && tap->gain > .08f);
}

// The arena music belongs to the encounter. Its retreat line and the
// peaceful outcome have to work even when combat has a lingering tail.
static void songsAcrossTheLine(void) {
    const struct {
        int area, line, ordinary, danger;
    } rooms[] = {
        {HIGH_TIDE, TIDE_LINE, M_UPSIDE, M_HICCUPS},
        {LONG_HALLWAY, HALL_LINE, M_INDOORS, M_COMEIN},
        {TOPSIDE, DANCE_LINE, M_LANTERNS, M_ONETWOTHREE},
        {BACK_CUPBOARD, DUST_LINE, M_FORGOTTEN, M_BUNNYHOP},
        {DARK_BIT, DARK_LINE, M_HIDEANDSEEK, M_SHHH},
    };
    static Game test;
    for (int k = 0; k < COUNT(rooms); ++k) {
        test = (Game){.page = PLAY, .p = {.hp = 100, .area = rooms[k].area, .z = rooms[k].line}};
        assert(listenTo(&test).theme == rooms[k].ordinary);
        test.p.z += .1f;
        assert(listenTo(&test).theme == rooms[k].danger);
        test.fight.conflict = 1;
        assert(listenTo(&test).theme == rooms[k].danger);
        test.p.z -= .2f;
        assert(listenTo(&test).theme == M_CHASE);
        test.fight.conflict = 0;
        test.p.z += .2f;
        test.p.wave = FED_PLUG;
        test.p.playtime = SAID_SORRY;
        test.p.topsy = DANCED;
        test.p.um = NAMED_BUNNY;
        test.p.skyful = TOLD_SHUSH;
        assert(listenTo(&test).theme == rooms[k].ordinary);
    }
    test.p.z = DARK_LINE - 4;
    test.skyful.hiding = HIDE_TICKS;
    assert(listenTo(&test).theme == M_HEREICOME);
    test.skyful.hiding = 0;
    assert(listenTo(&test).theme == M_HIDEANDSEEK);
    puts("PASS five arena scores through combat, retreat, peaceful exits and another round of hide and seek");
}

static void soundChecks(void) {
    songsAcrossTheLine();
    Game g = {.opt = {.music = 10, .volume = 10, .effects = 10}, .page = PLAY, .p = {.hp = 100}};
    assert(listenTo(&g).theme == M_FIELDS);
    float dry = listenTo(&g).water;
    g.p.z = 28;
    assert(dry == 0 && listenTo(&g).water > .6f);
    g.p.x = waymarks[FOUNTAIN_HEAD].x;
    g.p.z = waymarks[FOUNTAIN_HEAD].z;
    assert(listenTo(&g).water > .7f);
    Game southern = g;
    southern.p.x = waymarks[SALT_GATE].x;
    southern.p.z = waymarks[SALT_GATE].z + 5;
    southern.p.clock = 120;
    Soundscape flood = listenTo(&southern);
    southern.p.clock = 360;
    assert(flood.water > .7f && listenTo(&southern).water < .25f);
    assert(!flood.pipes && flood.crossing > .42f);
    southern.p.x = -4;
    southern.p.z = -581;
    southern.p.clock = 120;
    assert(listenTo(&southern).water > .5f && listenTo(&southern).drips > .31f);
    southern.p.x = 48;
    southern.p.z = -605;
    assert(listenTo(&southern).pipes > .48f);
    southern.p.x = waymarks[HUSH_CAVE].x;
    southern.p.z = waymarks[HUSH_CAVE].z + 4;
    Mixer hollow;
    mixInit(&hollow);
    mixGame(&hollow, &southern);
    assert(hollow.scene.pipes > .9f && !hollow.scene.crossing);
    int16_t block[128];
    hollow.drip = 0;
    mixFrames(&hollow, block, COUNT(block));
    assert(hollow.breath == 1 && hollow.voices[MUSIC_VOICES+1].left);
    mixGame(&hollow, &g);
    hollow.drip = 0;
    mixFrames(&hollow, block, COUNT(block));
    assert(!hollow.breath && !hollow.scene.pipes);
    southern.page = CABLE;
    southern.inspected = HUSH_CAVE;
    southern.line.reed = 5;
    southern.sound = TONE_HIGH;
    Mixer address;
    mixInit(&address);
    mixGame(&address, &southern);
    assert(!address.scene.pipes && address.scene.room > .35f);
    assert(address.voices[MUSIC_VOICES + 2].left);
    southern.line.active = true;
    southern.page = PLAY;
    southern.p.z = -335;
    southern.y = 42;
    Soundscape wire = listenTo(&southern);
    assert(wire.wind > 1 && wire.crossing > .29f);
    southern.line.braking = true;
    assert(!listenTo(&southern).crossing);
    Game bride=g;
    bride.p.x=waymarks[BEELINE].x;
    bride.p.z=waymarks[BEELINE].z;
    walkHart(&bride,true);
    assert(listenTo(&bride).bridle>.89f);
    Mixer reins;
    mixInit(&reins);
    bride.hart.pace=.9f;
    bride.hart.step=PI+.05f;
    mixGame(&reins,&bride);
    assert(reins.tack==1 && reins.voices[MUSIC_VOICES].left);
    mixGame(&reins,&bride);
    assert(reins.tack==1);
    bride.page=CONTENTS;
    assert(!listenTo(&bride).bridle);
    bride.page=PLAY;
    bride.p.x+=40;
    assert(!listenTo(&bride).bridle);
    g.p.x = waymarks[GOLDEN_MILL].x;
    g.p.z = waymarks[GOLDEN_MILL].z;
    assert(listenTo(&g).mill > .5f);
    g.p.clock = 7 * 60 * MINUTE_TICKS;
    assert(listenTo(&g).rain > .8f && listenTo(&g).birds < .35f);
    g.p.clock = 18 * 60 * MINUTE_TICKS;
    assert(listenTo(&g).theme == M_NIGHT && !listenTo(&g).rain && listenTo(&g).owls > .5f);
    g.p.clock = 0;
    g.p.area = BLACKROOT;
    g.p.x = -24;
    g.p.z = 15;
    Soundscape wood = listenTo(&g);
    assert(wood.theme == M_WICK && wood.fire > .44f);
    g.page = ROOT_RUN;
    g.leaf.state = CARVING;
    Soundscape chase = listenTo(&g);
    assert(chase.theme == M_BRANCHES && !chase.fire && chase.wind > wood.wind);
    g.leaf.state = FOLDED;
    assert(listenTo(&g).music < chase.music);
    g.leaf.state = MAP_OF_MARCH;
    assert(listenTo(&g).theme == M_WICK);
    g.page = PLAY;
    g.p.x = 0;
    Game hall = g;
    hall.p.area = GREAT_HALL;
    hall.p.x = 6;
    hall.p.z = 0;
    Soundscape seal = listenTo(&hall);
    assert(seal.theme == M_WATCH && seal.mill > .15f);
    hall.p.watch = WATCH_RECORDS;
    assert(!listenTo(&hall).mill);
    hall.p.area = SHIELD_FORGE;
    hall.p.x = 0;
    hall.p.z = -3;
    assert(listenTo(&hall).fire > .6f && listenTo(&hall).theme == M_WATCH);
    hall.p.area = ORRERY;
    assert(listenTo(&hall).theme == M_SKYWORKS && listenTo(&hall).mill > .37f);
    hall.p.area = TIDE_GLASS;
    assert(listenTo(&hall).water > .45f);
    hall.p.area = EMBER_RISE;
    hall.p.z = -1;
    assert(listenTo(&hall).wind > 1);
    hall.p.skyworks = STORED_WIND | FIRED_SMITH;
    hall.p.x = 6;
    hall.p.z = -7;
    assert(!listenTo(&hall).wind && listenTo(&hall).fire > .9f);
    hall.p.area = BELLBOUGH;
    hall.p.x = 0;
    hall.p.z = 46;
    assert(listenTo(&hall).theme == M_EXCHANGE && listenTo(&hall).water > .6f);
    hall.p.z = TREE_COURT_Z;
    assert(listenTo(&hall).room > .47f && !listenTo(&hall).pipes);
    hall.p.knock |= HEARD_SEDGE;
    assert(listenTo(&hall).pipes > .28f);
    hall.page = SWITCHBOARD;
    assert(!listenTo(&hall).pipes);
    hall.page = PLAY;
    hall.p.area = REED_LOFT;
    assert(listenTo(&hall).theme == M_ROUNDWEGO);
    hall.p.loft = FURL_ASKED | FURL_FOUND | FURL_HOME | REEDS_SING;
    assert(listenTo(&hall).theme == M_REEDLOFT && listenTo(&hall).wind < .2f);
    hall.p.loft = 0;
    hall.p.area = DRAGON_HOUSE;
    hall.p.x = 0;
    hall.p.z = 6;
    Soundscape coals = listenTo(&hall);
    hall.p.z = -6;
    assert(coals.theme == M_OFFDUTY && coals.fire > .3f && coals.fire > listenTo(&hall).fire);
    hall.p.area = WEST_ROOM;
    Game drill = hall;
    drill.p.area = DRILL_YARD;
    drill.p.x = -7;
    drill.p.z = -1;
    drill.page = YARD_PAGE;
    drill.yard.mode = YARD_FLOOR;
    assert(listenTo(&drill).theme == M_MOONBOARD && listenTo(&drill).fire > .25f);
    drill.yard.bout = true;
    assert(listenTo(&drill).theme == M_PADDED);
    drill.yard.mode = YARD_PAUSE;
    assert(listenTo(&drill).theme == M_PADDED);
    Game scales = hall;
    Game willow = {.p = {.area = NURSERY}, .page = PLAY};
    assert(listenTo(&willow).theme == M_SEEDGLASS);
    willow.page = MILL_PAGE;
    willow.mill.mode = MILL_DUEL;
    assert(listenTo(&willow).theme == M_NAUTILUS);
    willow.mill.mode = MILL_HOLD;
    assert(listenTo(&willow).theme == M_NAUTILUS);
    willow.mill.mode = MILL_ANSWER;
    willow.p.school = WILLOW_ROOTS;
    assert(listenTo(&willow).theme == M_WILLOWS);
    Game migration = {.page = PLAY, .p = {.area=FARSTEP,.farstep=FOUND_FARSTEP}};
    assert(listenTo(&migration).theme == M_LONGSTRIDE);
    migration.page=FARSTEP_PAGE;
    migration.foot.mode=STEP_SONG;
    assert(listenTo(&migration).theme==M_LONGSTRIDE);
    migration.p.farstep|=CALLED_ACROSS;
    assert(listenTo(&migration).theme==M_ONEBEHIND);
    migration.foot.mode=STEP_BOUT;
    assert(listenTo(&migration).theme==M_TWOKEEPERS);
    migration.foot.mode=STEP_WON;
    migration.p.farstep^=CALLED_ACROSS|STRAPS_CUT;
    assert(listenTo(&migration).theme==M_ONEBEHIND);
    Game street = {.page = PLAY, .p = {.area = ASHBANK}};
    assert(listenTo(&street).theme == M_LARKLOAF);
    passTime(&street.p, (ASH_BELL - DAWN_STOVE) * MINUTE_TICKS);
    assert(listenTo(&street).theme == M_INWARD && !listenTo(&street).birds);
    street.p.ashbank |= BREAD_RISEN;
    assert(listenTo(&street).theme == M_LARKLOAF);
    street.p.area = CINDER_CUT;
    assert(listenTo(&street).theme == M_INWARD);
    street.page = ASH_PAGE;
    street.bake.mode = ASH_RUN;
    assert(listenTo(&street).theme == M_REDWAX);
    street.bake.mode = ASH_HOLD;
    assert(listenTo(&street).theme == M_REDWAX);
    Game loft = {.page = PLAY, .opt.music = 8, .p = {.area = RELAY_ROOM}};
    assert(listenTo(&loft).theme == M_WAITABELL && listenTo(&loft).pipes > 0);
    loft.p.area = HIGH_WALK;
    assert(listenTo(&loft).theme == M_ONEGLOVE);
    loft.page = AUDIENCE_PAGE;
    loft.audience.mode = VESKA_LIGHTS;
    assert(listenTo(&loft).music == 0 && listenTo(&loft).pipes > .4f);
    loft.audience.age = 33;
    assert(listenTo(&loft).pipes == 0);
    for (int i = VESKA_ASKS; i <= ANSWER_READ; i++) {
        loft.audience.mode = i;
        assert(listenTo(&loft).music == 0 && listenTo(&loft).pipes == 0);
    }
    assert(tunesWritten(4, 511u));
    Game house = {.page = PLAY, .opt.music = 8, .p = {.area = WINTER_COURT}};
    assert(listenTo(&house).theme == M_THROUGHLEAD);
    house.page = PALACE_PAGE;
    house.p.area = WINTER_TABLE;
    house.palace.mode = QUEENS_ACCOUNT;
    assert(!listenTo(&house).music && !listenTo(&house).pipes);
    house.p.area = UPPER_GEAR;
    house.palace.mode = CREW_TABLE;
    assert(listenTo(&house).theme == M_LINENPART && listenTo(&house).music > 0);
    house.palace.mode = CREW_RESULT;
    assert(!listenTo(&house).music && !listenTo(&house).pipes);
    house.palace.mode = GLOVE_FIGHT;
    assert(listenTo(&house).theme == M_KNUCKLES);
    house.palace.mode = GLOVE_BREAK;
    assert(listenTo(&house).theme == M_KNUCKLES);
    house.p.area = ASHBANK;
    house.palace.mode = FIRST_SEAT;
    for (int i = 0; i < 2; i++) {
        house.p.palace = i ? STREET_FIRES : WATCHED_FIRE;
        assert(listenTo(&house).theme == M_HOTCUP);
    }
    assert(tunesWritten(4,8191u));
    Game heat = {.page = PLAY, .p = {.area = FIRST_FURNACE}};
    assert(listenTo(&heat).theme == M_MATCHSTICK);
    heat.page = FURNACE_PAGE;
    heat.furnace.mode = RAM_RUN;
    assert(listenTo(&heat).theme == M_SECONDARM);
    heat.furnace.mode = RAM_PAUSE;
    assert(listenTo(&heat).theme == M_SECONDARM);
    heat.page = PLAY;
    heat.p.area = CROCUS_RUN;
    float seamFlow = listenTo(&heat).water;
    heat.p.furnace = FOUND_SEAM | 2 * WEST_CUT | EAST_CUT | CHANNEL_CUT | OPEN_SEAM * WHEEL_STEP;
    assert(listenTo(&heat).theme == M_LINETENDER && listenTo(&heat).water > seamFlow);
    assert(tunesWritten(4, 127u));
    Game glass = {.page=PLAY, .p={.area=KILN_YARD}};
    assert(listenTo(&glass).theme == M_TONGUETIED);
    glass.p.debt |= BILL_STRUCK;
    assert(listenTo(&glass).theme == M_READOUT);
    glass.p.area = SOUNDING_WELL;
    assert(listenTo(&glass).theme == M_SUNONLEAD);
    float glassDrip = listenTo(&glass).water;
    glass.p.debt |= 2*GUTTER_STEP;
    assert(listenTo(&glass).water > glassDrip);
    Game runner = {.page = PLAY, .p = {.area = GREY_MILE}};
    assert(listenTo(&runner).theme == M_GREYMILE && !listenTo(&runner).birds);
    float clear = listenTo(&runner).wind;
    runner.grey.wind = 251;
    assert(listenTo(&runner).wind > clear);
    runner.page = GREY_PAGE;
    runner.grey.mode = GREY_RUN;
    assert(listenTo(&runner).theme == M_HALFTEETH);
    runner.grey.mode = GREY_PAUSE;
    assert(listenTo(&runner).theme == M_HALFTEETH);
    runner.page = PLAY;
    for (int room = BELLOWS_HALL; room <= REED_VAULT; ++room) {
        runner.p.area = room;
        assert(listenTo(&runner).theme == M_SILENTREED);
    }
    assert(tunesWritten(3, 0xffffffffu) && tunesWritten(4, 1u) && tunesWritten(4, 15u));
    // Follow the first unwritten tune across later word boundaries too.
    assert(!tunesWritten(THEMES / 32, 1u << (THEMES % 32)));
    Game pear = {.page = PLAY, .p = {.area = PEAR_YARD}};
    assert(listenTo(&pear).theme == M_PEARLEAF);
    float conversation = listenTo(&pear).birds;
    pear.page = SUPPER_PAGE;
    assert(listenTo(&pear).theme == M_PEARLEAF && listenTo(&pear).birds < conversation);
    Game guest = {.page = SLEEVE_PAGE, .p = {.area = GALLEY}};
    guest.hem.mode = HEM_SAIL;
    assert(listenTo(&guest).theme == M_TWOENDS);
    guest.page = PLAY;
    assert(listenTo(&guest).theme == M_OFFING);
    guest.p.area = NET_LOFT;
    guest.page = SLEEVE_PAGE;
    assert(listenTo(&guest).theme == M_TWOENDS);
    Game slip = {.page = PLAY, .p = {.area=TRESTLE,.quay=CASE_BEGUN}};
    assert(listenTo(&slip).theme == M_TIDEHOUSE);
    float ebb = listenTo(&slip).water, quiet = listenTo(&slip).wind;
    slip.p.quay |= FLOOD_UP;
    assert(listenTo(&slip).water > ebb);
    slip.p.quay |= NAME_OARS;
    slip.page = QUAY_PAGE;
    slip.quay.mode = QUAY_CAST;
    assert(listenTo(&slip).theme == M_ALLHANDS && listenTo(&slip).wind > quiet);
    slip.p.quay ^= NAME_OARS | NAME_PROW;
    assert(listenTo(&slip).theme == M_ALLHANDS);
    Game sun = {.p = {.area=SUNDRIFT,.z=-33}, .page=PLAY};
    assert(listenTo(&sun).theme == M_TWOGLOVES && listenTo(&sun).water > .3f);
    sun.p.z = -18;
    sun.p.sundrift = SUN_GARDEN;
    assert(listenTo(&sun).birds > .2f && listenTo(&sun).water < .1f);
    sun.p.area = UNDERGLASS;
    sun.p.sundrift = UNDER_SAND;
    float trickle = listenTo(&sun).water;
    sun.p.sundrift |= LATCH_FOUR;
    sun.page = SAND_PAGE;
    assert(listenTo(&sun).theme == M_FREETICK && listenTo(&sun).water > trickle);
    Game landing = {.p = {.area=TALLRAIN,.z=-9}, .page=PLAY};
    assert(listenTo(&landing).theme==M_MOTHBEND && listenTo(&landing).water>.31f);
    landing.page=RAIN_PAGE;
    landing.rain.mode=RAIN_MARCH;
    assert(listenTo(&landing).theme==M_TAMBOUR);
    landing.rain.mode=RAIN_STOP;
    assert(listenTo(&landing).theme==M_TAMBOUR);
    landing.rain.mode=RAIN_ROPES;
    assert(listenTo(&landing).theme==M_MOTHBEND);
    Game atSea = {.page = PLAY, .p = {.area = SHIP_DECK}};
    assert(listenTo(&atSea).theme == M_OFFING);
    atSea.p.area = GALLEY;
    assert(listenTo(&atSea).theme == M_OFFING);
    atSea.page = CASE_PAGE;
    atSea.file.kind = BEARING_FILE;
    assert(listenTo(&atSea).theme == M_WEIGHER);
    atSea.p.passage |= TRUE_NORTH;
    assert(listenTo(&atSea).theme == M_OFFING);
    Game march = {.page = THURSDAY};
    march.midway.mode = TIN_CORD;
    assert(listenTo(&march).theme != M_BUTTONROW);
    march.midway.mode = TIN_MARCH;
    assert(listenTo(&march).theme == M_BUTTONROW);
    Game stage = {.p = {.area=DROWNED_STAGE}, .page=PLAY};
    assert(listenTo(&stage).theme==M_BELOWGLASS);
    stage.page=GREEN_PAGE;
    stage.green.mode=STAGE_FIGHT;
    assert(listenTo(&stage).theme==M_RATTLEFIN);
    stage.green.mode=STAGE_STOP;
    assert(listenTo(&stage).theme==M_RATTLEFIN);
    stage.p.curtain=LAMPS_UP;
    stage.green.mode=STAGE_CHAIR;
    assert(listenTo(&stage).theme==M_BACKTOSHOW);
    stage.p.area=OSIER_TOWN;
    stage.green.mode=BELOW_WATER;
    stage.green.depth=7;
    stage.green.z=7;
    assert(listenTo(&stage).theme==M_BELOWGLASS && listenTo(&stage).water>.6f && !listenTo(&stage).birds);
    scales.p.area = WEIGH_HOUSE;
    scales.p.x = 0;
    scales.p.z = 7;
    assert(listenTo(&scales).theme == M_WEIGHER && listenTo(&scales).water > .3f);
    scales.page = CASE_PAGE;
    scales.file = (FileView){.kind = SALT_FILE, .mode = FILE_PANS};
    assert(listenTo(&scales).theme == M_WEIGHER);
    scales.p.thirdCup = MAUD_SAFE;
    scales.file.mode = FILE_RETURN;
    assert(listenTo(&scales).theme == M_FOURTHSEAT);
    scales.p.area = FIELD;
    scales.file.mode = FILE_MEET;
    assert(listenTo(&scales).theme == M_FOURTHSEAT);
    Game loom = hall;
    loom.p.area = SHED_ROOM;
    loom.p.braid = FOX_MISSING;
    loom.page = BRAID_PAGE;
    loom.braid.mode = RACK_WEAVE;
    assert(listenTo(&loom).theme == M_PULL);
    loom.braid.mode = RACK_RETURN;
    assert(listenTo(&loom).theme == M_ONEBOOT);
    loom.braid.mode = RACK_PACK;
    assert(listenTo(&loom).theme == M_SNOWFAIR);
    hall.p.x = 5;
    hall.p.z = -3;
    assert(listenTo(&hall).theme == M_WESTLIGHT && listenTo(&hall).fire > .31f);
    hall.page = CASE_PAGE;
    hall.file = (FileView){.kind=PALACE_FILE, .mode=FILE_DIAL};
    assert(listenTo(&hall).theme == M_ISEL);
    hall.file.mode = FILE_VISIT;
    assert(listenTo(&hall).theme == M_WESTLIGHT);
    hall.file = (FileView){.mode=FILE_NOTES};
    assert(listenTo(&hall).theme == M_BARLEYKEY);
    hall.file.mode = FILE_DUEL;
    assert(listenTo(&hall).theme == M_CROSSSTEP);
    hall.file = (FileView){0};
    hall.page = PLAY;
    hall.p.area = UNDERFAIR;
    hall.p.x = 0;
    hall.p.z = -1;
    Soundscape fair = listenTo(&hall);
    assert(fair.theme == M_FAIR && fair.water > .62f && fair.pipes > .26f);
    hall.caravan.lowering = 57;
    assert(listenTo(&hall).mill > .83f);
    hall.caravan.lowering = 0;
    hall.p.z = 14;
    assert(listenTo(&hall).water < .18f && !listenTo(&hall).pipes);
    hall.p.x = 6;
    hall.p.z = -7;
    hall.p.area = MERIDIAN;
    hall.fight.conflict = 90;
    assert(listenTo(&hall).theme == M_ECLIPSE);
    hall.p.z = -14;
    assert(listenTo(&hall).theme == M_SKYWORKS);
    hall.p.area = HOURWELL;
    hall.p.z = .5f;
    assert(listenTo(&hall).water > .25f && listenTo(&hall).drips > .7f);
    hall.p.area = FIELD;
    hall.p.x = 408;
    hall.p.z = -34;
    assert(!listenTo(&hall).horn);
    hall.p.keeper = SOUND_HORN;
    assert(listenTo(&hall).horn > .99f);
    g.p.z = 28;
    g.p.area = KITE_SEA;
    Soundscape hover = listenTo(&g);
    assert(hover.theme == M_FLIGHT && hover.wind > .3f && !hover.fire);
    g.flight.speed = 23;
    assert(listenTo(&g).wind > hover.wind * 2);
    g.page = AIRMAIL;
    assert(listenTo(&g).music < hover.music && listenTo(&g).wind < hover.wind);
    g.page = PLAY;
    g.sound = DOWNSTROKE;
    mixInit(&a);
    mixGame(&a, &g);
    assert(a.voices[MUSIC_VOICES].left && a.voices[MUSIC_VOICES + 1].left);
    g.p.area = LEDGER;
    assert(listenTo(&g).theme == M_CLOCK);
    Game mill = g;
    mill.page = PLAY;
    mill.p = (Save){.area = TOOTH_GAP, .drove = DROVE_HEARD, .x = -3.04f, .z = -11.76f};
    Soundscape lee = listenTo(&mill);
    mill.p.x *= -1;
    // Hold the weather fixed. The same gust passes both leaves.
    Soundscape exposed = listenTo(&mill);
    assert(fabsf(exposed.wind - lee.wind - .29f) < .001f && !exposed.pipes);
    mill.p.x = sites[WIND_REED].x;
    assert(listenTo(&mill).pipes > lee.pipes && !listenTo(&mill).drips);
    mill.p.drove |= DROVE_REED | DROVE_PIN;
    assert(!listenTo(&mill).pipes && listenTo(&mill).drips > .6f);
    mill.p.drove |= DROVE_OPEN;
    mill.p.x = -3.04f;
    assert(listenTo(&mill).wind == exposed.wind);
    mill.p.drove |= DROVE_LOWER;
    assert(listenTo(&mill).wind == lee.wind);
    puts("PASS woven shelter, pipe, bell and both open lanes");
    mill = g;
    mill.p=(Save){.area=PUMP_HALL,.z=-4};
    float idle=listenTo(&mill).mill;
    mill.p.works=UNDER_MILL|DRIFT_LIFTED|RAIN_RUNNING;
    assert(listenTo(&mill).mill>idle*2);
    mill.p.area=RAIN_STAIR;
    assert(listenTo(&mill).water>.9f);
    mill.p.area=PAPER_LOCK;
    mill.page=LOCK_PILOT;
    Soundscape pilot=listenTo(&mill);
    mill.page=PLAY;
    assert(pilot.theme==M_CLOCK && pilot.music<listenTo(&mill).music);
    g.p.area = VAULT;
    g.fight.conflict = 1;
    assert(listenTo(&g).theme == M_BOSS);
    g.p.area = TRAINING;
    g.parade.active = true;
    assert(listenTo(&g).theme == M_PARADE);
    g.parade.active = false;
    g.page = PLAYBILL;
    assert(listenTo(&g).theme == M_PARADE);
    g.fight.conflict = 0;
    g.p.area = FIELD;
    // Tap on the near side of the anvil, across the square and out of earshot.
    g.sound = TONGS;
    g.p.x = sites[SMITH].x;
    g.p.z = sites[SMITH].z;
    mixInit(&a);
    mixGame(&a, &g);
    assert(a.voices[MUSIC_VOICES].gain > .15f && a.voices[MUSIC_VOICES + 1].left);
    g.p.x += 8;
    mixInit(&b);
    mixGame(&b, &g);
    assert(b.voices[MUSIC_VOICES].gain > .04f && b.voices[MUSIC_VOICES].gain < .08f);
    g.p.z += 11;
    mixInit(&b);
    mixGame(&b, &g);
    assert(!b.voices[MUSIC_VOICES].left);
    g.p.x = 0;
    g.p.z = 28;
    g.page = PAPER_FLEET;
    assert(listenTo(&g).music == 0 && listenTo(&g).effects == .1f*g.opt.effects);
    g.page = CARILLON;
    assert(listenTo(&g).music == 0);
    int16_t samples[8192], other[8192];
    const double pitch[] = {293.66, 369.99, 440, 587.33};
    for (int i = 0; i < 4; i++) {
        mixInit(&a);
        g.sound = TONE_LOW + i;
        mixGame(&a, &g);
        mixFrames(&a, samples, 8192);
        double tone = powerAt(samples, 8192, pitch[i]);
        assert(tone > 500);
        for (int j = 0; j < 4; j++)
            if (i != j)
                assert(tone > 4 * powerAt(samples, 8192, pitch[j]));
    }
    // Two waybells next to each other never ring the same note, and you can hear both.
    double ring[2];
    g.page = PLAY;
    for (int k = 0; k < 2; k++) {
        mixInit(&a);
        g.sound = WAY_RING;
        g.far.bell = k;
        mixGame(&a, &g);
        mixFrames(&a, samples, 8192);
        ring[k] = powerAt(samples, 8192, k ? 880 : 1174.66);
        assert(ring[k] > 200 && ring[k] > 3 * powerAt(samples, 8192, k ? 1174.66 : 880));
    }
    g.far.bell = 0;
    g.p.area = BELLWATER;
    g.p.z = 60;
    g.page = PLAY;
    g.sound = BELL;
    mixInit(&a);
    mixGame(&a, &g);
    b = a;
    mixFrames(&a, samples, 8192);
    for (int k = 0; k < 128; k++) {
        mixFrames(&b, other + k * 64, 1);
        mixFrames(&b, other + k * 64 + 1, 63);
    }
    assert(!memcmp(samples, other, sizeof samples));
    g.opt.volume = 0;
    mixGame(&a, &g);
    mixFrames(&a, samples, 8192);
    assert(energy(samples + 4096, 4096) == 0);
    g.opt.volume = 10;
    g.opt.music = g.opt.effects = 0;
    mixGame(&a, &g);
    mixFrames(&a, samples, 8192);
    assert(energy(samples + 6144, 2048) == 0);
    // Three voices, a biscuit and a cooking pot. Each can be heard, none is anybody else's, and
    // none is anywhere near loud enough to make a small person jump.
    g.opt.effects = 10;
    static const int noises[] = {SQUAWK, PURR, WOOF, CRUNCH, PLOP, BLORP};
    double heardAt[6] = {0};
    for (int k = 0; k < 6; k++) {
        g.p.area = BIG_ROOM;
        g.p.x = g.p.z = 0;
        g.sound = 0;
        mixInit(&a);
        mixGame(&a, &g);
        b = a;
        g.sound = noises[k];
        mixGame(&a, &g);
        mixFrames(&a, samples, 8192);
        mixFrames(&b, other, 8192);
        int loudest = 0;
        for (int i = 0; i < 8192; i++) {
            int d = abs(samples[i] - other[i]);
            heardAt[k] += (double)d * d;
            loudest = d > loudest ? d : loudest;
        }
        printf("noise %d peak %d energy %.0f\n", k, loudest, heardAt[k]);
        assert(loudest > 300 && loudest < 16000);
        for (int j = 0; j < k; j++)
            assert(heardAt[j] != heardAt[k]);
    }
    // Keep the waves on the same sample in both streams. Dispatching an
    // effect advances the random stream, even at a fixed pitch. Check the
    // dry breaths independently and their separation on the open deck.
    g.p.area = SHIP_DECK;
    for (int deck = 0; deck < 2; deck++)
        for (int side = 0; side < 2; side++) {
            g.sound = 0;
            mixInit(&a);
            mixGame(&a, &g);
            b = a;
            g.sound = side ? NIP_STARBOARD : NIP_PORT;
            mixGame(&a, &g);
            b.random = a.random;
            if (!deck)
                b.level.room = a.level.room = b.scene.room = a.scene.room = 0;
            mixFrames(&a, samples, 8192);
            mixFrames(&b, other, 8192);
            int peaks[3] = {0};
            for (int i = 0; i < 8192; i++) {
                int part = i < 3260 ? 0 : i < 4010 ? 1 : 2;
                int signal = abs(samples[i] - other[i]);
                if (signal > peaks[part])
                    peaks[part] = signal;
            }
            printf("Nip %s %s peaks %d / %d / %d\n", deck ? "deck" : "dry", side ? "right" : "left",
                   peaks[0], peaks[1], peaks[2]);
            assert(peaks[0] > 300 && peaks[0] < 16000);
            assert(peaks[1] < (deck ? peaks[0] / 5 : 10));
            assert(side ? peaks[2] > peaks[0] / 2 && peaks[2] < 16000
                        : peaks[2] < (deck ? peaks[0] / 5 : 10));
        }
    g.opt.music = g.opt.effects = 10;
    mixInit(&b);
    for (int i = 0; i < 320; i++) {
        g.sound = 1 + i % SHEPHERD_CALL;
        g.p.area = i % AREAS;
        mixGame(&b, &g);
        mixFrames(&b, samples, 17 + i % 11);
    }
    assert(b.peakVoices == VOICES && b.stolen[0] && b.stolen[1]);
    printf("PASS distance, scene transitions, mute, four tuned bells, callback splits and voice "
           "limits\n");
}
static unsigned score(int theme, FILE *track) {
    int16_t line[512];
    mixInit(&a);
    a.scene = levels;
    a.scene.theme = theme;
    unsigned end = songLength(theme);
    assert(end >= MIX_HZ * 30);
    int peak = 0, jump = 0, prev = 0;
    double sum = 0;
    for (unsigned k = 0; k < end; k += COUNT(line)) {
        unsigned n = end - k < COUNT(line) ? end - k : COUNT(line);
        mixFrames(&a, line, n);
        sum += energy(line, n);
        for (unsigned j = 0; j < n; j++) {
            int v = abs((int)line[j]);
            if (v > peak)
                peak = v;
            int delta = abs((int)line[j] - prev);
            if (delta > jump)
                jump = delta;
            prev = line[j];
        }
        if (track)
            assert(fwrite(line, sizeof *line, n, track) == n);
    }
    double db = 10 * log10(sum / end / (32768. * 32768.));
    printf("music %2d %5.1fs RMS %5.1f dB peak %5d slope %5d voices %2u stolen %u limited %u\n",
           theme, end / (float)MIX_HZ, db, peak, jump, a.peakVoices, a.stolen[0], a.limited);
    fflush(stdout);
    assert(db > -42 && db < -10 && peak < 32700 && a.limited < end / 1000);
    assert(a.stolen[0] == 0 && a.peakVoices <= MUSIC_VOICES);
    assert(a.position == end);
    mixFrames(&a, line, 512);
    assert(a.position == 512);
    return end;
}
// Twice through and then a rest, whatever the size of the callback. The birds
// carry on, a fight never waits, and nothing indoors stops at all.
static void restChecks(void) {
    static int16_t a[4096], b[4096];
    static Mixer once, bits;
    Game field = {.page = PLAY, .p = {.area = FIELD, .hp = 100}, .opt = {.volume = 10, .music = 10, .effects = 10}};
    field.p.clock = 9000;
    int song = listenTo(&field).theme, rests = 0;
    assert(restful(song) && !restful(M_CHASE) && !restful(M_BOSS) && !restful(M_HEARTH) && !restful(M_TITLE));
    for (int i = 0; i < THEMES; i++)
        rests += restful(i);
    assert(rests == 18);
    mixInit(&once);
    mixGame(&once, &field);
    unsigned length = songLength(song), quiet = REST_SECONDS * MIX_HZ, at = 0;
    bits = once;
    while (at < 2 * length + quiet + MIX_HZ) {
        mixFrames(&once, a, 4096);
        for (int i = 0, n = 0; i < 4096; i += n) {
            n = i + 367 > 4096 ? 4096 - i : 367;
            mixFrames(&bits, b + i, n);
        }
        assert(!memcmp(a, b, sizeof a) && once.rest == bits.rest && once.position == bits.position);
        at += 4096;
        if (at <= 2 * length)
            assert(!once.rest && once.position == at % length);
        else if (at < 2 * length + quiet) {
            assert(once.rest == 2 * length + quiet - at && !once.position);
            assert(energy(a, 4096) > 0); // It's quiet, not switched off
            if (at > 2 * length + 5 * MIX_HZ) {
                for (int i = 0; i < MUSIC_VOICES; i++)
                    assert(!once.voices[i].samples || !once.voices[i].left);
                Mixer fight = once;
                Game trouble = field;
                trouble.fight.conflict = 1;
                mixGame(&fight, &trouble);
                mixFrames(&fight, a, 1);
                assert(fight.playing == M_CHASE && fight.position == 1 && !fight.rest);
            }
        } else
            assert(!once.rest && once.position == at - 2 * length - quiet);
    }
    puts("PASS 18 outdoor tunes rest for 25 s after two rounds, in any callback size, and never in a fight");
}
int main(int argc, char **argv) {
    fadeChecks();
    restChecks();
    ferrySounds();
    twoMills();
    borderSongs();
    soundChecks();
    hearEachEffect();
    FILE *track = NULL;
    if (argc == 2) {
        track = fopen(argv[1], "wb");
        assert(track);
    } else
        assert(argc == 1);
    double seconds = 0;
    clock_t start = clock();
    for (int i = 0; i < THEMES; i++)
        seconds += score(i, track) / (double)MIX_HZ;
    double elapsed = (double)(clock() - start) / CLOCKS_PER_SEC;
    if (track)
        assert(!fclose(track));
    assert(bankBytes() < 1280u * 1024 && sizeof a < 48u * 1024);
    printf("PASS %.2f seconds mixed in %.3f CPU seconds (%.2f%%), bank %u bytes, state %zu bytes\n",
           seconds, elapsed, elapsed * 100 / seconds, bankBytes(), sizeof a);
}
