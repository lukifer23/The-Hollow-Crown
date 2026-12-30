#include "duels.h"
#include "pilot.h"
#include "fieldcraft.h"
#include "roster.h"
#include "level.h"
#include "compass.h"
#include "conversations.h"
#include "memories.h"
#include <ctype.h>
#include <string.h>
#include <stdlib.h>
Game g;

// In a pair of fresh copies, spend the same time at the volume control.
// No direct edits to the settings or the resumed traveler.
void setPilotVolume(const char *volume) {
    assert(!strcmp(volume, "0") || !strcmp(volume, "7"));
    int target = volume[0] - '0';
    press(START);
    for (int i = 0; i < 4; ++i)
        press(DOWN);
    press(A);
    assert(g.page == OPTIONS && !g.row && g.opt.volume == 7);
    for (int i = 0; i < 5; ++i)
        press(DOWN);
    for (int i = 0; i < 7; ++i)
        press(target ? 0 : LEFT);
    assert(g.page == OPTIONS && g.row == 5 && g.opt.volume == target);
    pauseSteps(30);
    mark("byEar");
    press(B);
    press(B);
    Settings back = {0};
    assert(g.page == PLAY && options(&back, false));
    assert(back.volume == target && back.mode == g.opt.mode);
}

// Turn away from the first west wisp after passing the sentinel.
// The launch warning ends while the pair of sparks is still coming.
int *pickedByPlayer;
static FILE *trace, *points;
static int tick, lap;
int routeTicks(void) {
    return tick;
}
static int receipts, expenses, peakCoins, sales, purchases, forged;
static bool rewarded;

// Ledger observations for synthetic controller recordings only. Count a
// prompt as an attempt, not proof of a conversation or a quest completion.
static FILE *visits;

// An imminent blow can come from someone other than the selected foe.
// Count ticks of warning, independently of whether a hit ever lands.
// Only the local roster of a synthetic recording is observed.
typedef struct {
    int first, ticks, lastBeat, unframed, guarding, dodging;
} Threat;
static Threat threats[ENCOUNTERS];
static int sources[ENCOUNTERS], sourceCount;
static void observeThreats(void) {
    if (g.page != PLAY)
        return;
    for (FoeList local = foesIn(g.p.area); local.at != local.end; ++local.at) {
        int n = *local.at;
        const Enemy *e = &g.enemy[n];
        if (!e->wind || !hostile(&g, n) || behindLine(&g, n))
            continue;
        Threat *t = threats + n;
        if (!t->ticks) {
            sources[sourceCount++] = n;
            t->first = tick;
        }
        ++t->ticks;
        t->lastBeat += e->wind == 1;
        t->unframed += n != frameOpponent(&g);
        t->guarding += !!g.shield;
        t->dodging += !!g.dodge;
    }
}
static void writeThreats(void) {
    for (int i = 0; i < sourceCount; ++i) {
        int n = sources[i];
        Threat *t = threats + n;
        fprintf(visits, "%s%d/%d/%d/%d/%d/%d/%d", i ? " " : "", n, t->first, t->ticks,
                t->lastBeat, t->unframed, t->guarding, t->dodging);
        *t = (Threat){0};
    }
    sourceCount = 0;
}

// Index the dialogue seen on this same walk, including a question
// answered in place. Repeated ticks of an open page are one reading.
// No code or data from this file goes into the playable game.
static FILE *spoken;
static int previousMode, previousSpeaker;
static char previousLine[sizeof g.msg];
static void readAloud(void) {
    int mode = g.stories.mode;
    if (g.page != TALK || mode == QUESTIONS || mode == ASK) {
        previousMode = -1;
        return;
    }
    if (mode == previousMode && g.dialog == previousSpeaker && !strcmp(g.msg, previousLine))
        return;
    previousMode = mode;
    previousSpeaker = g.dialog;
    // Dynamic lines can run out of room even with short source
    // fragments. At the limit an unfinished word needs inspection.
    if (strlen(g.msg) == sizeof g.msg - 1 && isalnum((unsigned char)g.msg[sizeof g.msg - 2])) {
        fprintf(stderr, "Speech fills the buffer at tick %d, site %d: %s\n", tick, g.dialog, g.msg);
        assert(0);
    }
    strcpy(previousLine, g.msg);
    const char *name = !mode ? talkHeading(&g)
                       : mode < QUESTIONS ? memories[g.stories.reader].name
                       : mode == TABLE_INVITE ? "Copper Kettle" : speakerName(g.dialog);
    assert(*name && *g.msg && !strpbrk(name, "\t\r\n") && !strpbrk(g.msg, "\t\r\n"));
    fprintf(spoken, "%d\t%d\t%d\t%d\t%s\t%s\n", tick, g.p.area, g.dialog, mode, name, g.msg);
}

// Changes between observed controls/checkpoints, and an independent exact
// comparison when the driver chooses Continue. Never compare different slots.
static Save observed;
static bool continuing;
static bool ledgerRecorded;
static void difference(FILE *stream, const char *group, int id, int a, int b) {
    if (a == b)
        return;
    if (stream) {
        fprintf(stream, " %s/%d/%d/%d", group, id, a, b);
        return;
    }
    fprintf(stderr, "Changed on Continue: %s %d, %d to %d\n", group, id, a, b);
    assert(a == b);
}
static int lesson(const Save *p, int hand) {
    _Static_assert(HANDS == 3, "Account for every field lesson");
    return hand == ICE_HAND ? knowsFrost(p)
         : hand == BRIGHT_HAND ? !!(p->deep & KNOWS_GLOW)
                               : !!(p->school & BED_LESSON);
}
// Synthetic routes only. Keep the actual loadout at the same checkpoints
// as the ledger, plus XP events between saves. No extra replay or save.
static void strength(FILE *stream, const Save *p) {
    int id = p->weapon, ready = 0;
    for (int k = 0; k < FIELD_STYLES; k++)
        if (styleReady(p, k))
            ready |= 1 << k;
    fprintf(stream, "%d/%d/%d/%d/%d/%d/%d/%d", p->xp, travelerLevel(p), experienceBonus(p), id,
            id ? mastery(p, id) : 0, id ? kitBonus(p, id) : 0, id ? armDamage(p, id) : 0, ready);
    for (int k = 0; k < SKILL_COUNT; ++k)
        fprintf(stream, "/%d", training(p, k));
}
static void belongings(FILE *stream, const Save *a, const Save *b) {
    if (!stream) {
        assert(a->xp == b->xp && a->gold == b->gold);
        assert(a->upgrades == b->upgrades && a->dressed == b->dressed);
        assert(a->sunMark == b->sunMark && a->moonMark == b->moonMark);
        assert(!memcmp(a->jobs, b->jobs, sizeof a->jobs));
        assert(a->hammer == b->hammer && a->spare == b->spare);
    }
    for (int i = 0; i < FOLK_PAGES; i++) {
        difference(stream, "people", i, folkMet(a, i), folkMet(b, i));
        difference(stream, "addresses", i, folkSite(a, i), folkSite(b, i));
    }
    for (int i = 0; i < ngoods; i++) {
        int id = goods[i].id;
        difference(stream, "pack", id, stock(a, id), stock(b, id));
    }
    for (int i = 0; i < SKILL_COUNT; i++)
        difference(stream, "skills", i, training(a, i), training(b, i));
    for (int i = 1; i <= CROPS; i++)
        difference(stream, "crops", i, cropsHeld(a, i), cropsHeld(b, i));
    for (int i = 1; i <= DISHES; i++) {
        difference(stream, "dishes", i, knowsDish(a, i), knowsDish(b, i));
        // Rainbow stew grants every benefit, but it is still only one meal.
        difference(stream, "tasted", i, mealToday(a) == i, mealToday(b) == i);
    }
    for (int i = 0; i < HANDS; i++)
        difference(stream, "hands", i, lesson(a, i), lesson(b, i));
    for (int i = 0; i < PETS; i++) {
        difference(stream, "companions", i, adopted(a, i), adopted(b, i));
        difference(stream, "trust", i, bond(a, i), bond(b, i));
        if (!stream)
            assert(petName(a, i) == petName(b, i) && following(a, i) == following(b, i));
    }
    for (int i = 0; i < WIND_FLYERS; i++)
        difference(stream, "flyers", i, flyerAsks(a, i), flyerAsks(b, i));
    for (int i = 0; i < ALL_PETS; i++) {
        difference(stream, "pets", i, metPet(a, i), metPet(b, i));
        difference(stream, "bond", i, petBond(a, i), petBond(b, i));
    }
    for (int i = 0; i < ALL_TRICKS; i++)
        difference(stream, "tricks", i, knowsTrick(a, i), knowsTrick(b, i));
    for (int i = 0; i < CURIOS; i++)
        difference(stream, "curios", i, (a->finds >> i) & 1, (b->finds >> i) & 1);
    for (int i = 0; i < SPOORS; i++)
        difference(stream, "spoor", i, (a->finds >> (KNOWS_FEET + i)) & 1,
                   (b->finds >> (KNOWS_FEET + i)) & 1);
    for (int i = 0; i < MAKES; i++)
        difference(stream, "club_work", i, madeIt(a, i), madeIt(b, i));
    for (int i = 0; i < BUSINESSES; i++)
        difference(stream, "businesses", i, business(a, i).steps, business(b, i).steps);
    for (int i = 0; i < JOB_SLOTS; i++) {
        int old = heldJob(a, i), now = heldJob(b, i);
        if (old == now)
            continue;
        assert((!old || !now) && stream);
        difference(stream, "jobs", old ? old : now, !!old, !!now);
    }
    for (int i = 0; i < TRADES_OPEN; i++)
        difference(stream, "investments", i, tradeShare(a, i), tradeShare(b, i));
    for (int i = 0; i < FINERY_COUNT; i++)
        difference(stream, "finery", i, ownsFinery(a, i), ownsFinery(b, i));
    for (int i = 0; i < ARMS; i++)
        difference(stream, "trails", i, armStep(a, i), armStep(b, i));
    for (int i = 0; i < ODDITIES; i++)
        difference(stream, "oddities", i, (a->oddities >> i) & 1, (b->oddities >> i) & 1);
    for (int i = 1; i < FURNITURE_IDS; i++)
        difference(stream, "furniture", i, a->room.item[i], b->room.item[i]);
}
void continueTrip(const Save *expected) {
    // A recording can begin at Continue with an earned save. There
    // is no prior ledger to diff against until its first full snapshot.
    continuing = !visits || ledgerRecorded;
    press(A);
    continuing = false;
    assert(g.page == PLAY && g.p.area == expected->area && valid(&g.p));
    belongings(NULL, expected, &g.p);
}
static int last;
static double footTravel, rideTravel;
typedef struct {
    int area, page, target, xp, gold;
    float x, z;
    bool mounted;
} Position;
static Position position(void) {
    return (Position){g.page >= PLAY ? g.p.area : -1, g.page, g.target, g.p.xp, g.p.gold,
                      g.p.x, g.p.z, g.p.riding || g.gait.gliding};
}
// Distinguish a durable story stage from having it pinned, walking
// through its nearest door, or earning coins on the same step. Each new
// recording starts with a full snapshot, then just the changed entries.
// Keep this in the host's synthetic stream, outside every player's save.
static void storyPages(FILE *out, bool beginning) {
    _Static_assert(SPY_TARGET == -28, "See FIRST_DIRECTION in storygraph.py");
    static char prior[QUEST_COUNT][256];
    const Save *p = &g.p;
    StoryPages visible = bookPages(p);
    StoryPages pending = pendingStories(p), leads = activeLeads(p);
    // A verified pause and Continue resumes that exact ledger. A new
    // slot, boot or unverified load gets a fresh page for every story.
    fprintf(out, "%c%d", beginning && !continuing ? '+' : '=', p->tracked);
    for (int q = 0; q < QUEST_COUNT; q++) {
        const Chapter *part = chapter(p, q);
        assert(part || q == Q_BELL || q == Q_LAMP);
        const Task *task = part ? &part->task : valleyStep(p, q);
        int condition = part ? part->condition : task->flag;
        assert((!condition) == completed(p, q));
        assert(task->site >= SPY_TARGET && task->site < SITES);
        const char *line = task->goal ? task->goal : "";
        assert(!strpbrk(line, "\t\n\r\x1f"));
        char key[sizeof prior[0]];
        // Probe the board without pinning or revealing a story. A page
        // copied from a notice can be both in the book and pending.
        int boards = hasPage(visible, q) | (hasPage(pending, q) << 1) | (hasPage(leads, q) << 2);
        int first = leadFirst(p, q);
        assert((unsigned)first < QUEST_COUNT);
        int n = snprintf(key, sizeof key, "%d/%d/%d/%d/%s", boards,
                         condition, task->site, first, line);
        assert(n > 0 && n < (int)sizeof key);
        if (beginning && continuing)
            assert(!strcmp(key, prior[q]));
        if ((beginning && !continuing) || strcmp(key, prior[q])) {
            fprintf(out, "\x1f%d/%s", q, key);
            memcpy(prior[q], key, n + 1);
        }
    }
    ledgerRecorded = true;
}
static void observe(Position start, Cmd c, bool close) {
    Position end = position();
    if (start.page == PLAY && end.page == PLAY && start.area == end.area) {
        double d = hypot(end.x - start.x, end.z - start.z);
        // Don't turn a local warp into a walk across the whole region.
        if (d <= .5) {
            if (start.mounted)
                rideTravel += d;
            else
                footTravel += d;
        }
    }
    bool attempt = start.page == PLAY && (c.hit & A);
    bool active = start.area >= 0 && end.area >= 0;
    int xp = active ? end.xp - start.xp : 0;
    int coins = active ? end.gold - start.gold : 0;
    if (attempt || start.area != end.area || start.page != end.page || g.save || xp || coins ||
        close) {
        int who = end.page == TALK && start.page != TALK ? g.dialog : -1;
        int mark = end.page == WAYSIDE && start.page != WAYSIDE ? g.inspected : -1;
        fprintf(visits, "%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%d\t%.4f\t%.4f\t%d\t",
                tick, tick - last, start.area, end.area, start.page, end.page, attempt,
                attempt ? start.target : -1, who, mark, xp, coins, !!g.save, footTravel, rideTravel,
                attempt && pickedByPlayer ? *pickedByPlayer : -1);
        if (active)
            belongings(visits, &observed, &g.p);
        else if (continuing && start.page == TITLE && end.page == PLAY)
            fputs("R", visits);
        fputc('\t', visits);
        if (end.area >= 0 && (g.save || close || start.area < 0))
            storyPages(visits, start.area < 0);
        fputc('\t', visits);
        if (end.area >= 0 && (g.save || close || start.area < 0 || xp))
            strength(visits, &g.p);
        fputc('\t', visits);
        writeThreats();
        fputc('\n', visits);
        observed = g.p;
        footTravel = rideTravel = 0;
        last = tick;
    }
}

void recordLap(int index) {
    lap = index;
}
void markHeld(const char *name, Cmd c) {
    // Each rendered replay frame consumes two real simulation ticks.
    if (tick & 1)
        cmd(c);
    if (points) {
        assert(tick > 0);
        if (lap)
            fprintf(points, "lap%02d_", lap);
        fprintf(points, "%s %d %.3f %.3f %d %d\n", name, (tick - 1) / 2, g.p.x, g.p.z, g.p.area,
                g.page);
    }
}
void mark(const char *name) {
    markHeld(name, (Cmd){0});
}
// Sample the same moment in a blow and in doorway protection, without
// inserting commands or assuming how long the walk to a door takes.
static const char *protection;
static int expectedArea;
static bool expectWound;
void markProtection(const char *name, int area, bool wounded) {
    assert(!protection);
    protection = name;
    expectedArea = area;
    expectWound = wounded;
}
void cmd(Cmd c) {
    // A recorded save must come from a recorded action. In particular
    // planning a walk must not change the player's pin between commands.
    assert(!trace || !g.save);
    tick++;
    if (trace)
        fprintf(trace, "%.9g %.9g %u %u %.9g %.9g\n", c.x, c.z, c.held, c.hit, c.turn, c.tilt);
    int before = g.p.gold, page = g.page, station = g.shop;
    Position start = {0};
    int site = -1;
    if (visits) {
        start = position();
        observeThreats();
        pickedByPlayer = &site;
    }
    step(&g, c);
    if (watchingDuel)
        watchDuel(&g);
    if (visits) {
        observe(start, c, false);
        readAloud();
        pickedByPlayer = NULL;
    }
    if (protection && !(tick & 1) && g.page == PLAY && g.p.area == expectedArea &&
        g.invul >= 43 && g.invul <= 44 && g.p.hp < 100) {
        assert(!!g.fight.hitTicks == expectWound);
        if (expectWound)
            assert(g.fight.beforeHit > g.p.hp);
        mark(protection);
        protection = NULL;
    }
    if (g.page == PLAY && g.neighbors.glass)
        assert(neighborInView(&g));
    // Gross flows matter for pricing. A reload at the title screen
    // does not count as receiving all of the traveler's current coins.
    if (trace && page >= PLAY) {
        int difference = g.p.gold - before;
        if (difference > 0)
            receipts += difference;
        if (difference < 0)
            expenses -= difference;
        if (page == SHOP && station == SELL)
            sales += difference;
        if (page == SHOP && station == BUY)
            purchases -= difference;
        if ((page == SHOP && station == ANVIL) || (page == WORKSHOP && difference < 0))
            forged -= difference;
        if (g.p.gold > peakCoins)
            peakCoins = g.p.gold;
    }
    if (g.save || (c.hit & SELECT))
        checkDirections(&g);
    finishSave(&g);
    assert(g.save == 0);
}
// Quick use is Down even when the traveler has more than one weapon.
// Without the cup check a full-health test can silently skip this branch.
void drinkTea(void) {
    int cups = g.p.tea;
    assert(g.page == PLAY && cups && quickItem(&g.p) == SUN_TEA);
    press(DOWN);
    assert(g.p.tea == cups - 1);
}

void press(int b) {
    cmd((Cmd){.held = b, .hit = b});
    cmd((Cmd){0});
}
void go(float x, float z) {
    assert(g.page == PLAY);
    for (int n = 0; n < 1200; n++) {
        float dx = x - g.p.x, dz = z - g.p.z, d = dist(dx, dz);
        if (d < .18f)
            return;
        float s = sinf(g.p.yaw), c = cosf(g.p.yaw);
        cmd((Cmd){.x = (dx * c - dz * s) / d, .z = (dx * s + dz * c) / d, .held = SPRINT});
    }
    fprintf(stderr, "Blocked %.2f %.2f -> %.2f %.2f area %d page %d\n", g.p.x, g.p.z, x, z,
            g.p.area, g.page);
    abort();
}
void use(int i) {
    if (nearest(&g) != i) {
        fprintf(stderr, "Expected %d got %d at %.2f %.2f\n", i, nearest(&g), g.p.x, g.p.z);
        abort();
    }
    press(A);
    if (g.page == TALK) {
        if (i == IVI_FRAMES && (wildFriend(&g.p) || (wildCount(&g.p) == 6 && wildPin(&g) < 0)))
            mark(wildFriend(&g.p) ? "iviThanks" : "iviNote");
        if (i == KEEPER) {
            mark(g.p.flags & PAID ? rewarded ? "afterword" : "reward" : "orrin");
            rewarded |= (g.p.flags & PAID) != 0;
        }
        if (i == SMITH)
            mark("talla");
        if (i == TRACK)
            mark("tracks");
        for (int n = 0; n < 20; n++)
            cmd((Cmd){0});
        press(A);
    }
}

void look(float x, float z, float pitch) {
    lookFramed(x, z, pitch, NULL);
}
void lookFramed(float x, float z, float pitch, const char *frame) {
    float angle = atan2f(x - g.p.x, z - g.p.z);
    float speed = .016f + .006f * g.opt.speed;
    for (int j = 0; j < 200; j++) { // Right round, if it has to be
        float turn = remainderf(angle - g.p.yaw, 2 * PI) / speed;
        float tilt = (pitch - g.pitch) / speed;
        if (fabsf(turn) < .001 && fabsf(tilt) < .001)
            break;
        cmd((Cmd){.turn = clamp(turn, -1, 1), .tilt = clamp(tilt, -1, 1)});
    }
    for (int n = 0; n < 18; n++) {
        cmd((Cmd){0});
        // Select the last complete replay frame without inserting a
        // tick between the camera move and the next button press.
        if (frame && n >= 16 && !(tick & 1))
            mark(frame);
    }
    if (g.page != PLAY || fabsf(g.pitch - pitch) >= .01f)
        fprintf(stderr, "Looking from page %d at %.2f, not %.2f\n", g.page, g.pitch, pitch);
    assert(fabsf(remainderf(g.p.yaw - angle, 2 * PI)) < .01f && fabsf(g.pitch - pitch) < .01f);
}

bool startRecording(const char *filename) {

    trace = fopen(filename, "a+");
    points = fopen("points.txt", "a");
    if (!trace || !points)
        return false;
    rewind(trace);
    int c;
    while ((c = fgetc(trace)) != EOF)
        tick += c == '\n';
    assert(!ferror(trace));
    if (getenv("CROWN_VISITS")) {
        visits = fopen("visits.tsv", "a");
        spoken = fopen("spoken.tsv", "a");
        if (!visits || !spoken)
            return false;
        ledgerRecorded = false;
        previousMode = -1;
        observed = g.p;
        last = tick; // The second half of Adventure appends after a reboot.
    }

    return true;
}
void stopRecording(void) {
    if (trace) {
        if (tick & 1)
            cmd((Cmd){0});
        if (visits) {
            if (last != tick)
                observe(position(), (Cmd){0}, true);
            assert(!ferror(visits) && !fclose(visits));
            assert(!sourceCount);
            visits = NULL;
            assert(!ferror(spoken) && !fclose(spoken));
            spoken = NULL;
        }
        assert(!fclose(trace) && !fclose(points));
        printf("Trade  in %d  out %d  peak %d  sold %d  bought %d  forge %d\n", receipts, expenses,
               peakCoins, sales, purchases, forged);
    }
}

void landFish(void) {
    if(g.page==PLAY) use(g.p.area == WINDMERE ? WISH_POOL : FISH);
    assert(g.page == ANGLING);
    for (int i = 0; i < 250 && g.rod.mode != BITE; i++) {
        if (i == 62)
            mark("float");
        cmd((Cmd){0});
    }
    assert(g.rod.mode == BITE);
    mark("bite");
    press(A);
    assert(g.rod.mode == REEL);
    // The test follows the same float and band shown to a player.
    for (int i = 0; i < 400 && g.rod.mode == REEL; i++) {
        float e = g.rod.trout - g.rod.cursor;
        unsigned dir = e > .049f ? RIGHT : e < -.049f ? LEFT : 0;
        cmd((Cmd){.held = A | dir});
        if (i == 60)
            mark("reel");
    }
    assert(g.rod.mode == LANDED && g.p.fish > 0);
    mark("trout");
    int n = g.p.fish;
    for (int i = 0; i < 128; i++)
        cmd((Cmd){.held = A});
    assert(g.rod.mode == LANDED && g.p.fish == n);
    press(A);
    assert(g.page == PLAY);
}

void wearReward(int id, const char *front, const char *back) {
    assert(g.page == PLAY && g.outfitTimer && g.p.outfit != id && canWear(&g.p, id));
    int old = g.p.outfit;
    press(SELECT);
    press(LEFT);
    press(LEFT);
    assert(g.page == BOOK && g.bookTab == OUTFITS && g.row == outfitRow(id));
    for (int i = 0; i < 21; i++)
        cmd((Cmd){0});
    mark(front);
    press(Y);
    for (int i = 0; i < 19; i++)
        cmd((Cmd){0});
    mark(back);
    assert(g.p.outfit == old);
    press(A);
    assert(g.page == BOOK && g.bookTab == OUTFITS && g.p.outfit == id && valid(&g.p));
    Save loaded;
    assert(load(g.slot, &loaded) == SLOT_READY && loaded.outfit == id && loaded.xp == g.p.xp);
    press(B);
    assert(g.page == PLAY && !g.dodge);
}

// No world coordinates. Read the same needle shown during play and steer
// the two sticks. Stop at the first action prompt, including a lily's rim.
void seek(int expected, const char *frame) {
    approach(expected, 0, frame);
}

static void twoSteps(Point t) {
    for (int k = 0; k < 2; k++) {
        float x = t.x - g.p.x, z = t.z - g.p.z;
        float angle = atan2f(x, z);
        float turn = clamp(remainderf(angle - g.p.yaw, 2 * PI) * 3, -.67f, .67f);
        float dir = angle - g.p.yaw - turn * (.016f + .006f * g.opt.speed);
        cmd((Cmd){.turn = turn, .x = sinf(dir), .z = cosf(dir)});
        assert(g.page == PLAY && g.p.hp > 0);
    }
}

// Some controllers know the next landmark without having tracked it.
// Plan on a copy. Only the stick commands reach the playing traveler.
// Retain the bends between turns, exactly as the on-screen guide does.
void approachSite(int site, float remaining) {
    assert(g.page == PLAY && g.opt.guide && site >= 0 && remaining > 0);
    GuidePath path = g.guide;
    for (int ticks = 0; ticks < (g.p.area == FIELD ? 9300 : 4400); ticks += 2) {
        if (g.target == site)
            return;
        Game scout = g;
        scout.guide = path;
        followSpot(&scout, site);
        Point aim;
        float gap;
        assert(goal(&scout)->site == site && guideTurn(&scout, &aim, &gap));
        assert(scout.guide.found && isfinite(gap));
        if (gap <= remaining)
            return;
        path = scout.guide;
        twoSteps(aim);
    }
    assert(0 && "No path to the planned stop");
}

void approach(int expected, float remaining, const char *frame) {
    assert(g.page == PLAY && g.opt.guide);
    // A full walk across Hearthvale can exceed 500 m, plus bridge turns.
    int budget = g.p.area == FIELD ? 9300 : expected == WILD_TARGET ? 7800 : 4400;
    for (int n = 0; n < budget; n += 2) {
        if (expected == -4 && remaining == 0 && !g.pin) {
            if (frame)
                mark(frame);
            return;
        }
        if(goal(&g)->site!=expected) {
            fprintf(stderr,"Quest %s needs '%s' (%d) instead of %d in %s at %.2f %.2f\n",
                questTitle(g.p.tracked),goal(&g)->goal,goal(&g)->site,expected,
                places[g.p.area].name,g.p.x,g.p.z);
            assert(0);
        }
        int species=fieldPin(&g);
        if(species<0) species=unseenKind(&g.p);
        if (expected == GOOSE_TARGET)
            species = BARLEY_GOOSE;
        if (expected == CRAB_TARGET)
            species = KETTLE_CRAB;
        if(expected==-8 || expected==-9) {
            const Enemy *e=g.enemy+(expected==-8?CACHE_STONE:WOOD_MOTH);
            if(dist(g.p.x-e->x,g.p.z-e->z)<6.25f && clear(g.p.area,g.p.x,g.p.z,e->x,e->z)) return;
        }
        if ((expected >= 0 && g.target == expected) ||
            (expected == -3 && g.target >= HERB1 && g.target <= HERB4 &&
             !(g.p.picked & (1 << (g.target - HERB1)))) ||
            (expected == -10 && g.target == nextApple(&g.p)) ||
            (expected == HART_TARGET && !followsLane(&g.p) &&
             nearbyPlace(&g) == garlandMark(&g.p)) ||
            (expected == POT_TARGET && nearbyPlace(&g) == potteryLead(&g.p)) ||
            (expected == LINE_TARGET && nearbyPlace(&g) == lineLead(&g.p)) ||
            (expected == CLASS_TARGET && nearbyPlace(&g) == classLead(&g.p)) ||
            (expected == ROAD_TARGET && nearbyPlace(&g) == roadLead(&g.p)) ||
            (expected == SIGNAL_TARGET && onDisk(&g.p)) ||
            (expected == PETAL_TARGET && onLily(&g.p) == nextLily(&g.p)) ||
            ((expected == WILD_TARGET || expected == CRAB_TARGET || expected == GOOSE_TARGET) &&
             g.wild.subject >= 0 && homeOf(&g.wild, g.wild.subject)->kind == species)) {
            if (frame)
                mark(frame);
            return;
        }
        Point t;
        float d;
        assert(guideTurn(&g, &t, &d) && g.guide.found && isfinite(d));
        if (remaining > 0 && d <= remaining) {
            if (frame)
                mark(frame);
            return;
        }
        twoSteps(t);
    }
    Point next;
    if (guideTurn(&g,&next,&remaining)) {
        fprintf(stderr,"Guide stalled to %d at %.4f %.4f via %.4f %.4f of %.4f %.4f (%d / %d) riding=%d target=%d\n",
                expected,g.p.x,g.p.z,next.x,next.z,g.guide.goal.x,g.guide.goal.z,g.guide.next,g.guide.count,g.p.riding,g.target);
        for(int n=0;n<RESIDENTS;n++){
            Site s=liveSite(&g,actorSite(n));
            if(s.area==g.p.area && dist(s.x-g.p.x,s.z-g.p.z)<3)
                fprintf(stderr,"%s at %.3f %.3f\n",s.name,s.x,s.z);
        }
    }
    assert(0);
}

void findCottage(const char *view) {
    press(SELECT);
    press(A);
    if (g.regionChart)
        press(X);
    int n = 0;
    do {
        press(DOWN);
        assert(++n <= nlandmarks && mapLandmark(&g.p, g.row) >= 0);
    } while (landmarks[mapLandmark(&g.p, g.row)].site != COTTAGE);
    press(A);
    assert(g.pin && goal(&g)->site == -4);
    approach(-4, 3.55f, view);
    go(10, -16.64f);
    assert(g.target == COTTAGE);
    use(COTTAGE);
    assert(g.p.area == HOME);
}

void browseTo(unsigned key, int site) {
    int rows = mapRows(&g), id;
    do {
        press(key);
        assert(--rows >= 0);
        id = mapLandmark(&g.p, g.row);
    } while (id < 0 || landmarks[id].site != site);
}
