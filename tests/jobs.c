#include "everywhere.h"
#include "pilot.h"
#include "duels.h"
#include "memories.h"
#include <stdlib.h>

static const Save fresh = {.hp = 100, .z = -27, .tea = 2};

static void toBoardPage(Game *v) {
    if (v->page != CONTENTS) {
        v->p.area = FIELD;
        v->p.x = -.07f;
        v->p.z = 1;
        v->page = PLAY;
        v->pin = v->pin; // Opening a board never clears a needle.
        openContents(v);
        showLeads(v);
    }
    if (!v->index.work)
        browseContents(v, (Cmd){.hit = Y});
    assert(v->page == CONTENTS && v->index.work);
}
static void pick(Game *v, int slot) {
    toBoardPage(v);
    while (v->index.slip != slot)
        browseContents(v, (Cmd){.hit = DOWN});
}
// Everything outside the board that must not move when a job does.
static void sameWorld(const Save *a, const Save *b) {
    Save x = *a, y = *b;
    memset(x.jobs, 0, sizeof x.jobs);
    memset(y.jobs, 0, sizeof y.jobs);
    x.gold = y.gold = 0;
    x.herbs = y.herbs = x.honey = y.honey = x.fish = y.fish = 0;
    x.x = y.x = x.z = y.z = x.yaw = y.yaw = 0;
    x.followWork = y.followWork = 0;
    x.clock = y.clock = 0;
    assert(!memcmp(&x, &y, sizeof x));
}
// Put a held job at its last step. Earlier steps are walked in the routes.
static void setProgress(Game *v, int slot) {
    int id = heldJob(&v->p, slot);
    const Job *j = jobAt(id);
    if (j->kind == GATHER) {
        int now = jobGoods(&v->p, j->item);
        if (now < j->count)
            assert(giveGoods(&v->p, j->item, j->count - now));
    } else
        v->p.jobs[slot] |= (uint32_t)(jobGoal(id) | (jobMethod(id) == SORTING ? 1 << 2 : 0)) << 8;
    assert(jobReady(&v->p, slot) && validSlips(&v->p));
}

static void ready(Game *v, int slot) {
    setProgress(v, slot);
    assert(jobReady(&v->p, slot) && valid(&v->p));
}

static void tables(void) {
    for (int id = 1; id < JOB_END; id++) {
        const Job *j = jobAt(id);
        const Commission *c = commissionAt(id);
        int kind = c ? j->kind : id >= SOFT_PRINTS ? HUNT
                   : id < LONG_NIGHT_TEA ? (id - 1) / JOB_POOL
                   : id < SNAIL_SUPPER ? (id - LONG_NIGHT_TEA) / ROAD_POOL
                   : id < HEDGE_FLOWERS ? id - SNAIL_SUPPER
                                         : (id - HEDGE_FLOWERS) % ESCORT;
        for (int q = 0; q < QUEST_COUNT; q++)
            assert(strcmp(questTitle(q), j->title));
        assert(j && j->kind == kind && j->title && j->client && j->ask &&
               j->thanks && j->pay >= 6 && j->pay <= (c ? 18 + 5 * c->rank : 14) && (!c || j->pay > 14));
        int site = id == ROOK_CALL ? WATCH_DOOR : id == YARD_CALL ? YARD_POST : JOB_TARGET;
        assert(j->step[0].goal && j->step[0].site == site);
        if (j->kind == GATHER) {
            assert((clubJob(id) ? !!crops[j->item - CROP_GOODS].name : !!item(j->item)) && j->count > 0);
            if (clubJob(id)) // Worth more than Burdock would give you, or why bother?
                assert(j->pay > crops[j->item - CROP_GOODS].price * j->count);
            // Never worth buying at one stall to sell to the board.
            for (int k = 0; k < stalls[BUY].count; k++)
                if (stalls[BUY].deals[k].item == j->item)
                    assert(j->pay < -stalls[BUY].deals[k].coins * j->count);
            for (int k = 0; k < stalls[SELL].count; k++)
                if (stalls[SELL].deals[k].item == j->item)
                    assert(j->pay > stalls[SELL].deals[k].coins * j->count);
        }
        if (j->kind == DELIVER || j->kind == LOOKOUT) {
            assert(j->count >= 2 && j->count <= JOB_STOPS);
            for (int k = 0; k < j->count; k++) {
                Point at = j->stop[k];
                int area = j->where[k];
                if (solid(area, at.x, at.z, .5f))
                    fprintf(stderr, "Slip %d stands in something at %.1f %.1f, area %d\n", id, at.x, at.z, area);
                assert(j->step[k].goal && j->done[k] && !solid(area, at.x, at.z, .5f));
                assert(c ? c->rank ? area == BELLBOUGH || (area == OWLHOLD && !k) : area == FIELD : riverJob(id) ? area == FIELD || area == BELLWATER : clubJob(id) ? area == FIELD : innJob(id) ? area == ROADHOUSE || area == BELLWATER || !k : tableJob(id) ? area == KINGS_REST || area == EMBERFALL || area == FIELD : cityJob(id) ? area == KINGS_REST || area == LONG_HALL || area == UNDERDEEP || area == FIELD : coastJob(id) ? area == GLASS_COAST || area == UNDERDEEP || area == FIELD : deepJob(id) ? area == UNDERDEEP || area == PILLOW || k || area == FIELD : emberJob(id) ? area == EMBERFALL || area == LISTENING_MINE || k : roadJob(id) ? area != FIELD : area == FIELD);
                // A stop never sits on a story's evidence.
                for (int s = 0; s < SITES; s++)
                    if (area == FIELD && sites[s].area == FIELD && memoryIndex(s) < 0 && s != CART_LOW)
{
                        if (dist(sites[s].x - at.x, sites[s].z - at.z) <= TALK_RANGE)
                            fprintf(stderr, "Slip %d stop %d at %.1f %.1f is too near %s\n", id, k, at.x, at.z, sites[s].name);
                        assert(dist(sites[s].x - at.x, sites[s].z - at.z) > TALK_RANGE);
                    }
            }
        }
        if (j->kind == ESCORT) {
            assert(j->step[1].goal && j->step[2].goal && laneLength(id) > 30);
            Point last = lanePoint(id, 0);
            for (float t = 0; t <= LANE_END; t += .5f) {
                Point at = lanePoint(id, t);
                assert(!solid(laneArea(id), at.x, at.z, .45f) && dist(at.x - last.x, at.z - last.z) < .1f);
                last = at;
            }
        }
        if (j->kind == HUNT && id != YARD_CALL)
            assert(j->step[1].goal);
        assert(!c == (jobMethod(id) == ERRAND));
        if (!c)
            continue;
        // A question has three different answers, and each of them is right once.
        if (c->method == SORTING || c->method == WITNESSING) {
            unsigned right = 0;
            for (int v = 0; v < VARIANTS; v++) {
                right |= 1u << c->right[v];
                assert(c->answer[v] && (c->method == SORTING ? !!c->ask[v] : c->clue[v][0] && c->clue[v][1] && c->clue[v][2]));
            }
            assert(right == 7 && c->wrong);
        }
        // Somebody lost can be walked up to, and isn't stood on anything you'd talk to.
        for (int v = 0; v < VARIANTS && c->method == FINDING; v++) {
            Point at = c->hide[v];
            int area = j->where[0];
            if (solid(area, at.x, at.z, .6f) || dist(at.x - j->stop[0].x, at.z - j->stop[0].z) > 40)
                fprintf(stderr, "%s hides in something at %.1f %.1f\n", j->title, at.x, at.z);
            assert(!solid(area, at.x, at.z, .6f) && !(area == FIELD && openWater(&fresh, at.x, at.z, .5f)));
            for (int s = 0; s < SITES; s++)
                assert(sites[s].area != area || dist(sites[s].x - at.x, sites[s].z - at.z) > 2);
        }
        if (c->method == TROUBLE)
            assert(!solid(j->where[0], j->stop[0].x, j->stop[0].z, .5f));
    }
    assert(!jobAt(0) && !jobAt(JOB_END) && !jobAt(-1));
}

static void rotation(void) {
    for (int turns = 0; turns < 7; turns++) {
        Save p = fresh;
        for (int s = 0; s < JOB_SLOTS; s++)
            p.jobs[s] = (uint32_t)turns << 19;
        unsigned seen = 0;
        int before[JOB_SLOTS] = {0};
        for (int day = 0; day < 40; day++) {
            p.sunrises = day;
            for (int s = 0; s < JOB_SLOTS; s++) {
                int id = offeredJob(&p, s);
                assert(jobAt(id)->kind == s && id != before[s]);
                assert(shownJob(&p, s) == id && !heldJob(&p, s));
                before[s] = id;
                seen |= 1u << id;
            }
        }
        assert(seen == (1u << LONG_NIGHT_TEA) - 2); // The village keeps its own fifteen.
        p.sunrises = 99999;
        for (int s = 0; s < JOB_SLOTS; s++)
            assert(jobAt(offeredJob(&p, s))->kind == s);
        assert(valid(&p));
    }
}

static void holding(void) {
    // Every job of every slot, held across a week, reloaded and paid once.
    for (int day = 0; day < 9; day++)
        for (int slot = 0; slot < JOB_SLOTS; slot++) {
            Game v = {0};
            Save start = fresh;
            start.sunrises = day;
            if (slot == HUNT) {
                start.flags = ARMED;
                start.weapon = SWORD;
            }
            resume(&v, start);
            pick(&v, slot);
            int id = offeredJob(&v.p, slot);
            assert(!v.save && !memcmp(v.p.jobs, start.jobs, sizeof v.p.jobs));
            browseContents(&v, (Cmd){.hit = A});
            assert(heldJob(&v.p, slot) == id && v.save && workSlot(&v) == slot && valid(&v.p));
            assert(v.page == CONTENTS && goal(&v)->site == JOB_TARGET);
            sameWorld(&start, &v.p);
            for (int n = 0; n < 7; n++) {
                passTime(&v.p, DAY_TICKS);
                assert(shownJob(&v.p, slot) == id);
            }
            Save disk;
            Save shot = safeProfile(&v);
            assert(shot.followWork == slot + 1 && valid(&shot));
            assert(writeSave(2, &shot) && load(2, &disk) == 1 &&
                   !memcmp(disk.jobs, shot.jobs, sizeof disk.jobs) &&
                   disk.followWork == slot + 1);
            resume(&v, disk);
            assert(workSlot(&v) == slot && !v.p.followWork && heldJob(&v.p, slot) == id);

            // Not finished: no pay, and the needle leads on.
            pick(&v, slot);
            if (!jobReady(&v.p, slot)) {
                assert(jobProblem(&v, slot) && !finishJob(&v, slot));
                browseContents(&v, (Cmd){.hit = A});
                assert(v.page == MAP && workSlot(&v) == slot && !v.p.gold);
                v.page = PLAY;
            }
            ready(&v, slot);
            Point to;
            assert(jobPoint(&v, slot, &to) && to.x == sites[NOTICEBOARD].x);
            // Finished, but standing somewhere else.
            v.p.x = 0;
            v.p.z = -27;
            assert(!finishJob(&v, slot) && !v.p.gold);

            pick(&v, slot);
            Save before = v.p;
            v.p.gold = before.gold = 9999 - jobAt(id)->pay + 1;
            assert(strstr(jobProblem(&v, slot), "purse") && !finishJob(&v, slot));
            browseContents(&v, (Cmd){.hit = A});
            assert(!memcmp(&v.p, &before, sizeof before) && v.notice && !v.index.reply);
            v.p.gold = 9999 - jobAt(id)->pay;
            v.save = 0;
            browseContents(&v, (Cmd){.hit = A});
            assert(v.p.gold == 9999 && v.save && v.index.reply == id && valid(&v.p));
            assert(!heldJob(&v.p, slot) && offeredJob(&v.p, slot) != id && workSlot(&v) < 0);
            if (jobAt(id)->kind == GATHER)
                assert(!stock(&v.p, jobAt(id)->item));
            sameWorld(&before, &v.p);
            // The first A on a receipt just turns it over, even with a full purse.
            Save paid = v.p;
            v.save = 0;
            browseContents(&v, (Cmd){.hit = A});
            assert(!v.index.reply && !heldJob(&v.p, slot) && !v.save && !v.notice);
            assert(!memcmp(&v.p, &paid, sizeof paid));
            assert(!finishJob(&v, slot) && v.p.gold == 9999);
        }
}

static void givingBack(void) {
    for (int slot = 0; slot < JOB_SLOTS; slot++) {
        Game v = {0};
        Save start = fresh;
        start.flags = ARMED;
        start.weapon = SWORD;
        resume(&v, start);
        pick(&v, slot);
        int id = offeredJob(&v.p, slot);
        browseContents(&v, (Cmd){.hit = X});
        assert(!v.index.letGo && !v.p.jobs[slot]);
        browseContents(&v, (Cmd){.hit = A});
        if (slot != GATHER)
            v.p.jobs[slot] |= 1u << 8;
        browseContents(&v, (Cmd){.hit = X});
        assert(v.index.letGo && heldJob(&v.p, slot) == id);
        browseContents(&v, (Cmd){.hit = DOWN});
        browseContents(&v, (Cmd){.hit = UP});
        assert(!v.index.letGo && heldJob(&v.p, slot) == id);
        browseContents(&v, (Cmd){.hit = X});
        v.save = 0;
        browseContents(&v, (Cmd){.hit = X});
        // The same slip goes back up. It costs nothing and rerolls nothing.
        assert(!v.p.jobs[slot] && offeredJob(&v.p, slot) == id && v.save && !v.pin);
        sameWorld(&start, &v.p);
        browseContents(&v, (Cmd){.hit = A});
        assert(heldJob(&v.p, slot) == id && !jobProgress(&v.p, slot));
        // A needle that belongs to something else survives.
        pinDirection(&v, -1);
        dropJob(&v, slot);
        assert(v.pin == -1);
    }
    // The five slots are independent, and only one owns the needle.
    Game v = {0};
    Save start = fresh;
    start.flags = ARMED;
    start.weapon = SWORD;
    resume(&v, start);
    for (int s = 0; s < JOB_SLOTS; s++) {
        pick(&v, s);
        browseContents(&v, (Cmd){.hit = A});
    }
    assert(workSlot(&v) == HUNT);
    for (int s = 0; s < JOB_SLOTS; s++)
        assert(heldJob(&v.p, s));
    dropJob(&v, LOOKOUT);
    assert(workSlot(&v) == HUNT && !heldJob(&v.p, LOOKOUT) && heldJob(&v.p, ESCORT));
    browseContents(&v, (Cmd){.hit = Y});
    assert(v.index.leads && !v.index.work);
    browseContents(&v, (Cmd){.hit = Y});
    browseContents(&v, (Cmd){.hit = B});
    assert(v.page == PLAY);

    // Without a weapon the hunt waits and says why.
    resume(&v, fresh);
    pick(&v, HUNT);
    browseContents(&v, (Cmd){.hit = A});
    assert(!v.p.jobs[HUNT] && !v.save && v.notice && strstr(v.msg, "Talla"));
}

static void badRecords(void) {
    Save p = fresh;
    assert(valid(&p));
    const uint32_t bad[] = {JOB_END, 1u << 8, 1u << 18, 1u << 27, (uint32_t)JOB_TURNS << 19,
                            MILL_HINGES, COUGH_POT | 1u << 8};
    for (int i = 0; i < COUNT(bad); i++) {
        p = fresh;
        p.jobs[GATHER] = bad[i];
        assert(!valid(&p));
    }
    p = fresh;
    p.jobs[DELIVER] = MILL_HINGES | 3u << 8;
    assert(!valid(&p));
    p.jobs[DELIVER] = MILL_HINGES | 2u << 8;
    assert(valid(&p));
    p.followWork = GATHER + 1;
    assert(!valid(&p));
    p.followWork = DELIVER + 1;
    assert(valid(&p));
    p.followPlace = 1;
    p.placesRead = 1;
    assert(!valid(&p));
    p.followPlace = 0;
    p.followWork = JOB_SLOTS + 1;
    assert(!valid(&p));
    p = fresh;
    p.jobs[ESCORT] = GOOSE_BISCUIT | (LANE_END + 1u) << 8;
    assert(!valid(&p));
    p.jobs[ESCORT] = 0;
    p.jobs[HUNT] = OAT_WOLVES | 4u << 8;
    assert(!valid(&p));
}

static void gooseKeepsPace(void) {
    for (int id = GOOSE_BISCUIT; id <= GOOSE_PUDDLE; id++) {
        Game v = {0};
        Save p = fresh;
        p.jobs[ESCORT] = id;
        Point at = lanePoint(id, 0);
        p.x = at.x + 1.6f;
        p.z = at.z + 1.6f;
        resume(&v, p);
        int moving = 0, saves = 0;
        for (int i = 0; i < 4000 && !jobReady(&v.p, ESCORT); i++) {
            Point goose = v.labor.goosing ? v.labor.goose : at;
            if (i > 200 && i < 500) {
                // Wander off. She waits, and nothing is lost.
                v.p.x = goose.x;
                v.p.z = goose.z + 14;
                int hold = jobProgress(&v.p, ESCORT);
                workStep(&v, (Cmd){0});
                assert(jobProgress(&v.p, ESCORT) == hold && jobTask(&v, ESCORT)->goal ==
                       jobAt(id)->step[2].goal);
                Point to;
                assert(jobPoint(&v, ESCORT, &to) && dist(to.x - goose.x, to.z - goose.z) < .1f);
                continue;
            }
            if (i == 900) {
                int was = jobProgress(&v.p, ESCORT);
                Save shot = safeProfile(&v);
                shot.x = at.x + 1.6f; // A tested open spot, some way behind.
                shot.z = at.z + 1.6f;
                resume(&v, shot);
                assert(!v.labor.goosing && jobProgress(&v.p, ESCORT) == was);
                workStep(&v, (Cmd){0});
                assert(dist(v.labor.goose.x - goose.x, v.labor.goose.z - goose.z) < .12f);
                continue;
            }
            v.p.x = goose.x + 1.2f;
            v.p.z = goose.z + 1.2f;
            v.save = 0;
            workStep(&v, (Cmd){0});
            saves += v.save;
            Point now = v.labor.goose;
            float step = dist(now.x - goose.x, now.z - goose.z);
            assert(step <= 7.01f * DT);
            moving += step > 0;
        }
        assert(jobReady(&v.p, ESCORT) && moving > 500 && saves >= 3 && saves <= 5);
        Point end = lanePoint(id, LANE_END);
        assert(dist(v.labor.goose.x - end.x, v.labor.goose.z - end.z) < 1.6f);
    }
}

// Stand at every stop of every slip and let the game itself notice. Calling
// workStep straight from here once hid twelve slips nobody could finish.
// As the board would sign it. Some of them have something packed.
static uint32_t signedSlip(int id) {
    return (uint32_t)(id | (jobMethod(id) == SORTING ? 1 << 10 : 0));
}
static void checkSlip(const Game *v, int id);
static void everyStop(void) {
    int slips = 0, stops = 0;
    uint64_t seen = 0;
    for (int id = 1; id < JOB_END; id++) {
        const Job *j = jobAt(id);
        int slot = j->kind;
        if (slot != DELIVER && slot != LOOKOUT)
            continue;
        Save p = fresh;
        p.jobs[slot] = signedSlip(id);
        for (int stop = 0; stop < j->count; stop++, stops++) {
            Game v = {0};
            p.area = j->where[stop];
            p.x = j->stop[stop].x;
            p.z = j->stop[stop].z;
            bool lost = jobMethod(id) == FINDING && !stop, mend = jobMethod(id) == MENDING;
            if (lost) { // She isn't where the needle points
                p.x = commissionAt(id)->hide[0].x + 1;
                p.z = commissionAt(id)->hide[0].z;
            }
            resume(&v, p);
            v.page = PLAY;
            pinDirection(&v, WORK_PIN - slot);
            checkSlip(&v, id);
            for (int i = 0; i < (mend ? 400 : LOOK_TICKS + 2) && jobStage(&v.p, slot) == stop; i++) {
                step(&v, (Cmd){.held = mend && v.labor.lift < mendMark(&v) ? L : 0});
                v.save = 0;
            }
            if (jobStage(&v.p, slot) != stop + 1)
                printf("Slip %d, stop %d in area %d\n", id, stop, p.area);
            assert(jobStage(&v.p, slot) == stop + 1);
            checkSlip(&v, id);
            p.jobs[slot] = v.p.jobs[slot];
            seen |= 1ull << j->where[stop];
        }
        assert(jobReady(&p, slot));
        slips++;
    }
    int places = __builtin_popcountll(seen);
    printf("PASS %d slips and %d stops in %d places, noticed by the game itself\n", slips, stops, places);
    assert(slips >= 24 && places >= 12);
}

static void wolves(void) {
    for (int id = OAT_WOLVES; id <= FOLD_WOLVES; id++) {
        int first = ASH_WOLVES + (id - OAT_WOLVES) * WOLVES;
        Game v = {0};
        Save p = fresh;
        p.flags = ARMED;
        p.weapon = SWORD;
        resume(&v, p);
        for (int n = ASH_WOLVES; n < CRYPT_FOES; n++)
            assert(!hostile(&v, n));
        // Two wolves a slip, and nobody else's den wakes up.
        p.jobs[HUNT] = id;
        resume(&v, p);
        for (int n = ASH_WOLVES; n < CRYPT_FOES; n++)
            assert(hostile(&v, n) == (n >= first && n < first + WOLVES));
        Save before = v.p;
        strike(&v, first + 1, SWORD, 500);
        assert(!hostile(&v, first + 1) && hostile(&v, first) && v.save &&
               jobProgress(&v.p, HUNT) == 2 && v.enemy[first + 1].fading);
        strike(&v, first + 1, SWORD, 500);
        assert(jobProgress(&v.p, HUNT) == 2);
        Save shot = safeProfile(&v);
        resume(&v, shot);
        assert(hostile(&v, first) && !hostile(&v, first + 1));
        strike(&v, first, SWORD, 500);
        assert(jobReady(&v.p, HUNT) && v.p.cleared == before.cleared && v.p.flags == before.flags &&
               v.p.gold == before.gold && v.p.xp == before.xp && v.p.watched == before.watched);
        resume(&v, safeProfile(&v));
        for (int n = ASH_WOLVES; n < CRYPT_FOES; n++)
            assert(!hostile(&v, n));

        // Accepted right in the den: they stay away until there is room.
        p = fresh;
        p.flags = ARMED;
        p.weapon = SWORD;
        while (offeredJob(&p, HUNT) != id)
            ++p.sunrises;
        resume(&v, p);
        v.p.x = encounters[first].x;
        v.p.z = encounters[first].z;
        assert(acceptJob(&v, HUNT));
        workStep(&v, (Cmd){0});
        assert(!hostile(&v, first) && jobTask(&v, HUNT)->goal == jobAt(id)->step[1].goal);
        v.p.x = 0;
        v.p.z = -5;
        workStep(&v, (Cmd){0});
        assert(hostile(&v, first) && jobTask(&v, HUNT)->goal == jobAt(id)->step[0].goal);
        dropJob(&v, HUNT);
        assert(!hostile(&v, first) && !hostile(&v, first + 1));
    }
}

// The board reads every slip aloud, whatever it asks for. A gourd isn't in the shops.
static void checkSlip(const Game *v, int id) {
    const Job *j = jobAt(id);
    assert(heldJob(&v->p, j->kind) == id && workSlot(v) == j->kind);
    for (int clue = 0; clue < 2; clue++) {
        TripNote slip;
        tripNote(v, clue, &slip);
        assert(!strcmp(slip.source, "Work") && !strcmp(slip.title, j->title));
        assert(*slip.step && !strcmp(slip.step, mapGoal(v)));
        if (clue && !jobReady(&v->p, j->kind))
            assert(!strcmp(slip.body, j->ask));
        if (jobReady(&v->p, j->kind))
            assert(strstr(slip.body, "pay") || strstr(slip.body, "Pay"));
    }
}

static void everySlip(void) {
    for (int id = 1; id < JOB_END; id++) {
        const Job *j = jobAt(id);
        Game v = {.p = fresh};
        char line[80];
        v.p.jobs[j->kind] = signedSlip(id);
        pinDirection(&v, WORK_PIN - j->kind);
        checkSlip(&v, id);
        int to = workArea(&v, j->kind);
        // A synthetic routing probe in each connected interior and outdoors.
        // Air navigation is by perch. The older chambers use their own exits.
        for (int a = 0; a < AREAS; ++a) {
            if (a == KITE_SEA || a == to || (!routed(a) && a != INN && a != HOME))
                continue;
            v.p.area = a;
            if (a == HARES_TURN) {
                // No shortcut across an unsigned road, from either side.
                Save beforePost = v.p;
                for (int east = 0; east < 2; ++east) {
                    postVisitFixture(&v.p, east, false);
                    int gate = east ? TURN_FALLS : TURN_HOME;
                    assert(goal(&v)->site == gate && workTask(&v, j->kind)->site == gate);
                }
                postVisitFixture(&v.p, true, true);
                int gate = roadTo(HARES_TURN, to)->site;
                if (goal(&v)->site != gate || workTask(&v, j->kind)->site != gate) {
                    fprintf(stderr, "Open road to %s (%s) should use %s. Needle %s. Slip %s.\n",
                            j->title, places[to].name, sites[gate].name, goal(&v)->goal, workTask(&v, j->kind)->goal);
                    abort();
                }
                assert(liveSite(&v, gate).area == a);
                v.p = beforePost;
                continue;
            }
            const Task *first = goal(&v);
            if (!first || first->site < 0 || liveSite(&v, first->site).area != a ||
                first->site != workTask(&v, j->kind)->site) {
                fprintf(stderr, "Can't get to %s from %s via %s\n", j->title,
                        places[a].name, first ? first->goal : "nothing");
                abort();
            }
        }
        v.p.area = FIELD;
        // Only the slip is under test here. A new character hasn't
        // unlocked the remote boards. The journeys earn those first.
        setProgress(&v, j->kind);
        checkSlip(&v, id);
        for (int empty = 0; empty < 2; empty++) {
            v.p.jobs[j->kind] = empty ? 0 : signedSlip(id);
            *line = 0;
            jobStatus(&v, j->kind, line, sizeof line);
            assert(*line && strlen(line) < 60 && !strstr(line, "null"));
        }
    }
}
// Exercise the signed slip and both banks without sharing any state
// with a recording. Walks below earn the same marks through real controls.
static void fourthSlip(Save p, int id) {
    bool east = eastward(&p);
    int board = east ? WARDEN_BOARD : NOTICEBOARD;
    p.area = sites[board].area;
    p.x = east ? sites[board].x : -.07f;
    p.z = east ? sites[board].z : 1;
    for (int i = 0; i < 4 && offeredJob(&p, HUNT) != id; i++)
        p.sunrises++;
    assert(offeredJob(&p, HUNT) == id);
    assert(valid(&p));
    Game v = {.p = p, .page = PLAY};
    pick(&v, HUNT);
    v.p = p;
    assert(acceptJob(&v, HUNT) && !v.labor.pack);
    browseContents(&v, (Cmd){.hit = X});
    assert(v.index.letGo && heldJob(&v.p, HUNT) == id);
    browseContents(&v, (Cmd){.hit = X});
    assert(!heldJob(&v.p, HUNT) && !v.pin && offeredJob(&v.p, HUNT) == id);
    assert(acceptJob(&v, HUNT) && !jobReady(&v.p, HUNT));
    for (int n = 0; n < 10; n++) {
        v.p.sunrises++;
        assert(shownJob(&v.p, HUNT) == id);
    }
    Save invalid = v.p;
    invalid.jobs[HUNT] |= (uint32_t)(jobGoal(id) + 1) << 8;
    assert(!valid(&invalid));
    Save begin = safeProfile(&v);
    assert(writeSave(2, &begin) && begin.followWork == HUNT + 1);
    if (id == SOFT_PRINTS) {
        assert(!deliverPortrait(&v, WIND_FAWN) && deliverPortrait(&v, FOLD_LAMB));
        assert(!deliverPortrait(&v, FOLD_LAMB) && jobProgress(&v.p, HUNT) == 2);
        assert(strstr(jobTask(&v, HUNT)->goal, "hare") && deliverPortrait(&v, MEADOW_HARE));
    } else if (id == TWO_SOUNDS) {
        int wisp = CRYPT_FOES;
        while (wisp < UNDERTOW && encounters[wisp].kind != WISP)
            wisp++;
        assert(wisp < UNDERTOW && !markPatrol(&v, wisp));
        v.p.area = CRYPT;
        assert(!markPatrol(&v, ASH_WOLVES) && !markPatrol(&v, UNDERTOW) && !markPatrol(&v, UNDERTOW + 1));
        assert(markPatrol(&v, wisp) && !markPatrol(&v, wisp) && jobProgress(&v.p, HUNT) == 2);
        assert(!v.labor.pack && markPatrol(&v, CRYPT_FOES));
        v.p.area = OWLHOLD;
    } else if (id == YARD_CALL) {
        v.p.area = DRILL_YARD;
        assert(boardSite(&v.p) == WARDEN_BOARD);
        for (int n = 0; n <= 4; n++) {
            v.yard = (Yard){.mode = YARD_FLOOR, .round = n ? 2 : 1, .sample = n == 1, .bout = n == 4};
            v.save = 0;
            yardResult(&v, n != 2);
            assert(jobReady(&v.p, HUNT) == (n >= 3));
            if (n == 3)
                assert(v.save); // An old stamp still signs the slip.
        }
        assert(workArea(&v, HUNT) == OWLHOLD);
        v.p.area = OWLHOLD;
    } else {
        assert(id == ROOK_CALL);
        stampRematch(&v, YARD_CALL);
        assert(!jobProgress(&v.p, HUNT));
        stampRematch(&v, ROOK_CALL);
        stampRematch(&v, ROOK_CALL);
    }
    assert(jobReady(&v.p, HUNT) && valid(&v.p) && v.p.gold == p.gold && v.p.xp == p.xp);
    int room = jobAt(id)->pay;
    v.p.gold = MAX_COINS;
    Save full = safeProfile(&v), disk;
    assert(writeSave(2, &full) && load(2, &disk) == 1 && disk.followWork == HUNT + 1);
    resume(&v, disk);
    assert(workSlot(&v) == HUNT && jobReady(&v.p, HUNT));
    assert(!finishJob(&v, HUNT) && jobReady(&v.p, HUNT));
    v.p.gold -= room - 1;
    assert(!finishJob(&v, HUNT) && jobReady(&v.p, HUNT));
    v.p.gold--;
    assert(finishJob(&v, HUNT) && v.p.gold == MAX_COINS && !v.pin);
    assert(!finishJob(&v, HUNT) && !heldJob(&v.p, HUNT) && jobOpen(&v.p, id));
    Save paid = safeProfile(&v);
    assert(writeSave(2, &paid) && load(2, &disk) == 1 && !heldJob(&disk, HUNT) && disk.gold == MAX_COINS);
}
// One traveler at the village board and one at the wardens', each as far on as
// they need to be for everything on it.
static Save settled(void) {
    Save p = fresh;
    p.flags |= PAID * 2 - 1;
    p.puzzle = 3;
    p.weapon = SWORD;
    return p;
}
static Save ranked(int rank) {
    Save p = settled();
    p.area = OWLHOLD;
    p.hold = HOLD_BITS;
    if (rank >= 2)
        p.wild |= PAID_QUARRY;
    for (int i = 0; i < QUARRIES && rank >= 3; i++)
        p.wild |= PAID_QUARRY << i;
    if (rank >= 4)
        p.court |= PAID_KING;
    assert(wardenRank(&p) == rank);
    return p;
}
static Game holdingJob(int id, int turns) {
    const Job *j = jobAt(id);
    Game v = {.p = commissionAt(id)->rank ? ranked(commissionAt(id)->rank) : settled(), .page = PLAY};
    v.p.jobs[j->kind] = (uint32_t)(id | (jobMethod(id) == SORTING ? 1 << 10 : 0) | turns << 19);
    assert(validJobs(&v.p) && heldJob(&v.p, j->kind) == id && jobVariant(&v.p, j->kind) == turns % VARIANTS);
    return v;
}
static void stand(Game *v, Point at, int area) {
    v->p.area = area;
    v->p.x = at.x;
    v->p.z = at.z;
    v->y = 0;
    v->gait.speed = 0;
}
static void steps(Game *v, int n, unsigned held) {
    while (n--)
        workStep(v, (Cmd){.held = held});
}
static void tryThem(int id, int turns) {
    Game v = holdingJob(id, turns);
    const Job *j = jobAt(id);
    const Commission *c = commissionAt(id);
    int slot = j->kind;
    char line[96];
    switch (c->method) {
    case CAREFUL:
        stand(&v, j->stop[0], j->where[0]);
        steps(&v, 1, 0);
        assert(jobStage(&v.p, slot) == 1);
        stand(&v, (Point){j->stop[0].x + 5, j->stop[0].z}, j->where[0]);
        v.gait.speed = 4.75f; // The quickest anybody walks
        steps(&v, 3000, 0);
        assert(!v.labor.spill && jobStage(&v.p, slot) == 1);
        v.gait.speed = 7.3f;
        steps(&v, 60, 0); // A second of hurry is forgiven
        assert(v.labor.spill > 10 && jobStage(&v.p, slot) == 1);
        v.gait.speed = 4;
        steps(&v, 900, 0);
        assert(!v.labor.spill);
        v.gait.speed = 7.3f;
        steps(&v, 400, 0);
        assert(!jobStage(&v.p, slot) && !jobReady(&v.p, slot)); // On your boots
        stand(&v, j->stop[0], j->where[0]);
        steps(&v, 1, 0);
        stand(&v, j->stop[1], j->where[1]);
        steps(&v, 1, 0);
        break;
    case MENDING:
        for (int k = 0; k < j->count; k++) {
            stand(&v, j->stop[k], j->where[k]);
            steps(&v, 30, 0);
            assert(jobStage(&v.p, slot) == k); // Standing there isn't mending
            steps(&v, 14, L);
            steps(&v, 1, 0);
            assert(jobStage(&v.p, slot) == k && !v.labor.good && strstr(v.msg, "Too soon"));
            for (int end = 0; end < 2; end++) {
                int n = 0;
                while (v.labor.lift < mendMark(&v) && n++ < 400)
                    steps(&v, 1, L);
                steps(&v, 1, 0);
            }
            assert(jobStage(&v.p, slot) == k + 1);
        }
        break;
    case FINDING: {
        Point at = c->hide[turns % VARIANTS];
        stand(&v, j->stop[0], j->where[0]);
        steps(&v, 200, 0);
        assert(!jobStage(&v.p, slot)); // The needle doesn't know
        stand(&v, (Point){at.x + 1, at.z}, j->where[0]);
        steps(&v, 1, 0);
        assert(jobStage(&v.p, slot) == 1);
        stand(&v, (Point){at.x + 12, at.z}, j->where[0]);
        steps(&v, 300, 0);
        assert(dist(v.labor.pal.x - v.p.x, v.labor.pal.z - v.p.z) < 2.5f);
        stand(&v, j->stop[1], j->where[1]);
        v.labor.pal = (Point){j->stop[1].x + 20, j->stop[1].z};
        steps(&v, 1, 0);
        assert(!jobReady(&v.p, slot)); // Both of you
        steps(&v, 400, 0);
        break;
    }
    case TROUBLE:
        for (int den = 0; den < (j->count >= 0 ? 2 : 1); den++) {
            int first = ASH_WOLVES + (den ? j->count : j->item) * WOLVES;
            stand(&v, (Point){0, 60}, j->where[0]);
            steps(&v, 1, 0);
            assert(v.labor.pack && v.enemy[first].hp && v.enemy[first + 1].hp);
            stand(&v, j->stop[0], j->where[0]);
            steps(&v, 1, 0);
            assert(!jobReady(&v.p, slot)); // Not while they're about
            routWolf(&v, first + 1);
            routWolf(&v, first + 1);
            assert(validJobs(&v.p));
            jobStatus(&v, slot, line, sizeof line);
            assert(strstr(line, "wolves gone"));
            routWolf(&v, first);
            assert(validJobs(&v.p) && !jobReady(&v.p, slot));
        }
        assert(!strcmp(jobTask(&v, slot)->goal, j->step[2].goal));
        steps(&v, 1, 0);
        break;
    default:
        for (int k = 0; k < j->count; k++) {
            stand(&v, j->stop[k], j->where[k]);
            steps(&v, LOOK_TICKS, 0);
            assert(jobStage(&v.p, slot) == k + 1);
            if (c->method == WITNESSING)
                assert(!strcmp(v.msg, c->clue[turns % VARIANTS][k]));
        }
    }
    assert(jobReady(&v.p, slot) && validJobs(&v.p));
    // Through both banks, then paid once, and only for what was done.
    Save disk, begin = v.p;
    int answer = c->right[turns % VARIANTS] + 1;
    for (int good = 0; good < 2; good++) {
        v.p = begin;
        int told = good ? answer : answer % REPLIES + 1;
        bool asked = c->method == SORTING || c->method == WITNESSING;
        if (c->method == SORTING)
            v.p.jobs[slot] = (v.p.jobs[slot] & ~(12u << 8)) | (uint32_t)told << 10;
        const Site *board = sites + boardSite(&v.p);
        stand(&v, board->area == FIELD ? (Point){-.07f, 1} : (Point){board->x, board->z}, board->area);
        v.index = (QuestList){.work = true, .slip = slot};
        int before = v.p.gold;
        assert(validJobs(&v.p));
        // Switched off with the job finished and the pay still to come.
        Save whole = v.p;
        if (c->rank) {
            whole = everywhere;
            assert(wardenRank(&whole) >= c->rank);
            whole.jobs[slot] = v.p.jobs[slot];
        }
        assert(valid(&whole) && writeSave(2, &whole) && load(2, &disk) == 1);
        assert(!memcmp(disk.jobs, whole.jobs, sizeof disk.jobs));
        // Nowhere to put a single coin. The job waits.
        v.p.gold = MAX_COINS;
        uint32_t card = v.p.jobs[slot];
        for (int press = 0; press < 2; press++)
            jobInput(&v, A);
        assert(v.p.jobs[slot] == card && v.p.gold == MAX_COINS && !v.index.reply);
        v.p.gold = before;
        v.index = (QuestList){.work = true, .slip = slot};
        jobInput(&v, A);
        if (c->method == WITNESSING) {
            assert(v.index.choosing && heldJob(&v.p, slot) == id && v.p.gold == before);
            jobInput(&v, B);
            assert(!v.index.choosing && heldJob(&v.p, slot) == id);
            jobInput(&v, A);
            for (int k = 1; k < told; k++)
                jobInput(&v, RIGHT);
            jobInput(&v, A);
        }
        assert(!heldJob(&v.p, slot) && v.index.reply == id && v.index.wrong == (asked && !good));
        assert(v.p.gold - before == (asked && !good ? j->pay / 2 : j->pay));
        jobInput(&v, A);
        assert(!v.index.reply && !v.index.choosing);
    }
}
// Half done, then changed your mind. It costs nothing and it starts again.
static void changedYourMind(int id) {
    Game v = holdingJob(id, 1);
    int slot = jobAt(id)->kind, gold = v.p.gold;
    if (slot != HUNT)
        v.p.jobs[slot] |= 1 << 8;
    assert(validJobs(&v.p));
    v.index = (QuestList){.work = true, .slip = slot};
    jobInput(&v, X);
    assert(heldJob(&v.p, slot) == id);
    jobInput(&v, X);
    assert(!heldJob(&v.p, slot) && !jobProgress(&v.p, slot) && v.p.gold == gold && jobVariant(&v.p, slot) == 1);
    assert(validJobs(&v.p));
}
static void newWork(void) {
    for (int id = RIGHT_BASKET; id < JOB_END; id++) {
        for (int turns = 0; turns < VARIANTS; turns++)
            tryThem(id, turns);
        changedYourMind(id);
    }
    // What you take is chosen before the slip is signed.
    Game v = {.p = settled(), .page = PLAY};
    for (int day = 0; offeredJob(&v.p, DELIVER) != RIGHT_BASKET; day++) {
        assert(day < 60);
        v.p.sunrises = day;
    }
    v.index = (QuestList){.work = true, .slip = DELIVER};
    assert(!acceptJob(&v, DELIVER));
    jobInput(&v, A);
    assert(v.index.choosing && !heldJob(&v.p, DELIVER));
    jobInput(&v, LEFT);
    jobInput(&v, A);
    assert(heldJob(&v.p, DELIVER) == RIGHT_BASKET && jobAnswer(&v.p, DELIVER) == REPLIES && !v.index.choosing);
    assert(valid(&v.p));
    // Slips no board ever wrote.
    static const struct { int id, progress; } odd[] = {{RIGHT_BASKET, 0}, {RIGHT_BASKET, 7}, {RIGHT_BASKET, 16}, {WASHING_THIEF, 4},
        {BELL_LAMB, 3}, {OLD_NET, 16}, {OLD_NET, 4}, {CAPTAINS_ROUND, 4}, {CAPTAINS_ROUND, 19}, {CAPTAINS_ROUND, 32}};
    for (int i = 0; i < COUNT(odd); i++) {
        Save p = ranked(4);
        p.jobs[jobAt(odd[i].id)->kind] = (uint32_t)(odd[i].id | odd[i].progress << 8);
        assert(!validSlips(&p));
    }
    // A rank opens the harder slips, and lets you ask for another one.
    for (int rank = 1; rank <= 4; rank++) {
        Game w = {.p = ranked(rank), .page = PLAY};
        for (int id = RIGHT_BASKET; id < JOB_END; id++)
            assert(jobOpen(&w.p, id) == (commissionAt(id)->rank <= rank));
        int was = offeredJob(&w.p, LOOKOUT);
        assert(otherSlip(&w, LOOKOUT) == (rank >= 2) && (offeredJob(&w.p, LOOKOUT) != was) == (rank >= 2));
        if (rank < 2)
            continue;
        unsigned seen = 0;
        for (int i = 0; i < 60; i++) {
            otherSlip(&w, HUNT);
            seen |= offeredJob(&w.p, HUNT) == OLD_NET ? 1 : offeredJob(&w.p, HUNT) == CAPTAINS_ROUND ? 2 : 0;
        }
        assert(seen == (rank == 4 ? 3u : rank == 3 ? 1u : 0u));
        for (int i = 0; offeredJob(&w.p, HUNT) != OLD_NET && rank > 2; i++)
            assert(i < 60 && otherSlip(&w, HUNT));
        assert(acceptJob(&w, HUNT) && !otherSlip(&w, HUNT));
    }
}
// What the hands do, for three travelers over sixty mornings.
static void whatHandsDo(void) {
    // Nobody's old work goes missing behind the new.
    Save full = ranked(4);
    full.march = MARCH_BITS;
    full.tracks = JUNIOR * 2 - 1;
    full.choir = MET_WARDEN * 2 - 1;
    full.briar = BRIAR_BITS;
    full.wild |= ENTERED_WILD;
    full.trials = HALL_SIGNED;
    full.crypt = CRYPT_BITS;
    bool up[JOB_END] = {0};
    for (int day = 0; day < 120; day++)
        for (int slot = 0; slot < JOB_SLOTS; slot++) {
            full.sunrises = day;
            up[offeredJob(&full, slot)] = true;
        }
    for (int id = LONG_NIGHT_TEA; id < PIES_TONIGHT; id++)
        assert(up[id]);
    for (int id = RIGHT_BASKET; id < JOB_END; id++)
        assert(up[id] == !!commissionAt(id)->rank);
    assert(up[TWO_SOUNDS] && up[YARD_CALL]);
    static const char *const names[] = {"beginner", "after the bell", "captain at Owlhold"};
    static const char *const does[] = {"gather", "carry", "look", "goose", "wolves", "own"};
    for (int who = 0; who < 3; who++) {
        Save p = who == 2 ? ranked(4) : who ? settled() : fresh;
        int plain[6] = {0}, asks = 0, met = 0;
        bool seen[JOB_END] = {0};
        for (int day = 0; day < 60; day++)
            for (int slot = 0; slot < JOB_SLOTS; slot++) {
                p.sunrises = day;
                int id = offeredJob(&p, slot);
                met += !seen[id];
                seen[id] = true;
                if (jobMethod(id))
                    asks++;
                else
                    plain[id >= SOFT_PRINTS ? 5 : slot]++;
            }
        fprintf(stderr, "%s, 300 slips, %d different, %d ask for something new", names[who], met, asks);
        for (int k = 0; k < 6; k++)
            fprintf(stderr, ", %d %s", plain[k], does[k]);
        fputc('\n', stderr);
        for (int id = RIGHT_BASKET; id < JOB_END; id++)
            if (who && jobMethod(id) && !!commissionAt(id)->rank == (who == 2))
                assert(seen[id]);
        assert(who ? asks >= 35 : !asks);
    }
}
static void veteranWork(void) {
    // Compare this week's notices with the six original dens, including
    // somebody who's already finished the book or crossed the brass line.
    Save p = fresh;
    p.sketches = 15;
    p.softStep = 1;
    p.flags |= ARMED;
    p.weapon = SWORD;
    p.badges = GRADUATED;
    p.boltTime = p.kiteTime = p.rookTime = 300;
    Save east = {.hp = 100, .area = CRYPT, .z = -18, .knock = ENTERED_BOUGH, .hold = HOLD_BITS,
                 .march = MARCH_BITS, .marchSites = MARCH_SIGHTS, .choir = MET_WARDEN * 2 - 1,
                 .crypt = CRYPT_BITS, .flags = ARMED, .weapon = SWORD};
    east.trials = YARD_ENTERED | HALL_SIGNED | (7 * BRIDGE_MARK);
    assert(valid(&p) && valid(&east));
    int local = 0, remote = 0;
    for (int day = 0; day < 30; day++) {
        p.sunrises = east.sunrises = day;
        int id = offeredJob(&p, HUNT), far = offeredJob(&east, HUNT);
        local += id != OAT_WOLVES && id != LANE_WOLVES && id != FOLD_WOLVES;
        remote += far != PATH_WOLVES && far != FERN_WOLVES && far != DOCK_WOLVES;
    }
    fprintf(stderr, "Work other than the six dens in thirty mornings: village %d, wardens %d\n", local, remote);
    // Room for fresh work between every pair of den visits.
    assert(local >= 15 && remote >= 15);
    fourthSlip(p, SOFT_PRINTS);
    fourthSlip(p, ROOK_CALL);
    fourthSlip(east, TWO_SOUNDS);
    fourthSlip(east, YARD_CALL);
    // The two-den board must still offer Fern while Dot is already
    // teaching. Check all four combinations of each board's new gates.
    for (int k = 0; k < 4; k++) {
        Save a = p, b = east;
        if (!(k & 1))
            a.softStep = 0;
        if (!(k & 2))
            a.rookTime = 0;
        b.crypt = b.choir = 0;
        b.area = OWLHOLD;
        if (!(k & 2))
            b.trials = 0;
        if (k & 1)
            b.choir = MET_WARDEN;
        int choices[JOB_END] = {0};
        for (int day = 0; day < 12; day++) {
            a.sunrises = b.sunrises = day;
            choices[offeredJob(&a, HUNT)]++;
            choices[offeredJob(&b, HUNT)]++;
        }
        assert(choices[FERN_WOLVES] && choices[PATH_WOLVES] && choices[OAT_WOLVES] &&
               choices[LANE_WOLVES] && choices[FOLD_WOLVES]);
        assert(!!choices[DOCK_WOLVES] == !!(k & 1) && !!choices[SOFT_PRINTS] == !!(k & 1));
        assert(!!choices[YARD_CALL] == !!(k & 2) && !!choices[ROOK_CALL] == !!(k & 2));
    }
}
void jobChecks(void) {
    tables();
    newWork();
    whatHandsDo();
    veteranWork();
    everySlip();
    rotation();
    holding();
    givingBack();
    badRecords();
    gooseKeepsPace();
    everyStop();
    wolves();
    // No finished story gives or takes a job, and no job is a story.
    Game v = {0};
    resume(&v, fresh);
    StoryPages none = finishedStories(&v.p);
    for (int round = 0; round < 9; round++)
        for (int s = 0; s < HUNT; s++) {
            pick(&v, s);
            assert(acceptJob(&v, s));
            ready(&v, s);
            assert(finishJob(&v, s));
        }
    assert(samePages(finishedStories(&v.p), none) && !anyPages(v.p.leads) && !v.p.xp &&
           journalCount(&v.p) == Q_VANISHED && valid(&v.p));
    puts("PASS fifteen jobs, daily rotation, held slips, one payment, full purse, giving back, bad "
         "records, three geese and three dens, and twelve that ask for something besides legs");
}

static void toBell(void) {
    go(0, -3.6f);
    go(2.32f, 1);
    go(1.3f, .12f);
    go(-.07f, 1);
    pauseSteps(12);
    use(NOTICEBOARD);
    assert(g.page == CONTENTS && g.index.leads);
    press(Y);
    assert(g.index.work);
}
static void slip(int slot) {
    assert(g.index.work);
    while (g.index.slip != slot)
        press(DOWN);
}
static void sameJobs(void) {
    uint32_t held[JOB_SLOTS];
    memcpy(held, g.p.jobs, sizeof held);
    int pin = g.pin, gold = g.p.gold;
    resumeTrip();
    // A goose beside us may take a few steps around the menu, only forward.
    int walked = jobProgress(&g.p, ESCORT) - (int)(held[ESCORT] >> 8 & 1023);
    assert(walked >= 0 && walked <= 6);
    held[ESCORT] += (uint32_t)walked << 8;
    assert(!memcmp(held, g.p.jobs, sizeof held) && g.pin == pin && g.p.gold == gold);
}
// Pick the needle back up from the journal, far from the bell.
static void showWay(int slot, const char *view) {
    press(SELECT);
    press(SPRINT);
    assert(g.index.leads);
    press(Y);
    slip(slot);
    if (view)
        mark(view);
    press(A);
    assert(workSlot(&g) == slot);
    // Only Hearthvale has the paper map. Elsewhere the needle turns at once.
    if (g.p.area == FIELD) {
        assert(g.page == MAP && g.desk.mode == JOURNEY_MAP);
        press(SELECT);
    }
    assert(g.page == PLAY && (goal(&g)->site == JOB_TARGET || g.p.area != workArea(&g, slot)));
}
// Follow the live needle until a stop is reached or the goods are complete.
static void walkStop(int slot) {
    int before = jobProgress(&g.p, slot), hp = g.p.hp;
    for (int i = 0; i < 9000 && jobProgress(&g.p, slot) == before; i++) {
        Point t;
        float d;
        if (goal(&g)->site != JOB_TARGET)
            fprintf(stderr, "Slip %d (work %d pin %d progress %d) wants %d in area %d at %.2f %.2f\n", slot, workSlot(&g), g.pin, jobProgress(&g.p, slot), goal(&g)->site, g.p.area, g.p.x, g.p.z);
        assert(goal(&g)->site == JOB_TARGET && guideTurn(&g, &t, &d) && g.guide.found);
        float a = atan2f(t.x - g.p.x, t.z - g.p.z);
        float turn = clamp(remainderf(a - g.p.yaw, 2 * PI) * 3, -.67f, .67f);
        float dir = a - g.p.yaw - turn * (.016f + .006f * g.opt.speed);
        float pace = d > .4f ? 1 : 0;
        cmd((Cmd){.turn = turn, .x = pace * sinf(dir), .z = pace * cosf(dir)});
        if (g.page != PLAY || (slot != HUNT && g.p.hp < hp))
            fprintf(stderr, "Page %d, health %d at %.1f %.1f in %d. %s\n", g.page, g.p.hp, g.p.x, g.p.z, g.p.area, g.msg);
        assert(g.page == PLAY && (slot == HUNT || g.p.hp >= hp));
    }
    assert(slot == HUNT ? jobReady(&g.p, HUNT) : jobProgress(&g.p, slot) == before + 1);
}
static void homeToBell(void) {
    approach(JOB_TARGET, 9, NULL);
    // The last steps go around the frame, as anybody would.
    go(g.p.x < -3 ? -3 : 2.32f, g.p.z > 1 ? 4.4f : -3.6f);
    go(2.32f, g.p.z > 1 ? 4.4f : -3.6f);
    go(2.32f, 1);
    go(-.07f, 1);
    pauseSteps(12);
    use(NOTICEBOARD);
    press(Y);
}
static void paid(int slot, int coins, const char *view) {
    int before = g.p.gold, id = heldJob(&g.p, slot);
    slip(slot);
    assert(jobReady(&g.p, slot));
    press(A);
    assert(g.p.gold == before + coins && g.index.reply == id && !heldJob(&g.p, slot));
    if (view)
        mark(view);
}

// Open both contracts from the ordinary board, keep the follow through
// Continue and come back for exactly one payment.
static void onTheBoard(int where) {
    strollTo(where);
    use(where);
    assert(g.page == CONTENTS && g.index.leads);
    if (!g.index.work)
        press(Y);
    slip(HUNT);
}
static void takeOrder(int id, const char *view) {
    assert(shownJob(&g.p, HUNT) == id);
    mark(view);
    press(A);
    assert(heldJob(&g.p, HUNT) == id && !jobReady(&g.p, HUNT));
    press(B);
    assert(g.page == PLAY && workSlot(&g) == HUNT);
    sameJobs();
}
static void collectOrder(int where, int id, const char *view) {
    int before = g.p.gold, pay = jobAt(id)->pay;
    assert(jobReady(&g.p, HUNT));
    sameJobs();
    onTheBoard(where);
    paid(HUNT, pay, view);
    press(B);
    assert(g.page == PLAY && !heldJob(&g.p, HUNT) && !g.pin && g.p.gold == before + pay);
    sameJobs();
    assert(!heldJob(&g.p, HUNT) && g.p.gold == before + pay && valid(&g.p));
}
static void portrait(int type, const char *view) {
    assert(g.p.area == FIELD && goal(&g)->site == JOB_TARGET && wantsPortrait(&g.p, type));
    for (int n = 0; n < 12 && wantsPortrait(&g.p, type); n++) {
        Point at;
        assert(waypoint(&g, &at));
        float dx = at.x - g.p.x, dz = at.z - g.p.z, d = dist(dx, dz);
        if (d > 7.5f) {
            go(at.x - dx * 6.f / d, at.z - dz * 6.f / d);
            continue;
        }
        look(at.x, at.z, .293f);
        for (int i = 0; i < 120 && wantsPortrait(&g.p, type); i++) {
            cmd((Cmd){.hit = i ? 0 : L, .held = L});
            if (view && g.wild.progress == 32) {
                assert(g.wild.subject >= 0 && homeOf(&g.wild, g.wild.subject)->kind == type);
                markHeld(view, (Cmd){.held = L});
                view = NULL;
            }
        }
    }
    assert(!view && !wantsPortrait(&g.p, type) && g.wild.progress == SKETCH_TIME);
    cmd((Cmd){0});
}
void extraShift(int order) {
    bool yard = order == YARD_CALL;
    int xp = g.p.xp, gold = g.p.gold;
    if (!yard) {
        strollTo(WATCH_EXIT);
        use(WATCH_EXIT);
    }
    assert(jobOpen(&g.p, order));
    int board = yard ? WARDEN_BOARD : NOTICEBOARD;
    if (offeredJob(&g.p, HUNT) != order) {
        int day = yard && !jobOpen(&g.p, DOCK_WOLVES) ? 2 : 1;
        if (yard)
            ringFor(farStopOf(FIELD));
        for (int i = 0; i < 4 && g.p.sunrises % 4 != day; i++)
            waitForMorning();
        if (yard)
            ringFor(MAP_OWLHOLD);
    }
    onTheBoard(board);
    takeOrder(order, yard ? "shortStraw" : "looseScrew");
    int door = yard ? YARD_GATE : WATCH_DOOR, post = yard ? YARD_POST : PARADE_DRUM;
    seek(door, NULL);
    use(door);
    assert(workSlot(&g) == HUNT && goal(&g)->site == post && !jobReady(&g.p, HUNT));
    sameJobs();
    assert(goal(&g)->site == post && !jobReady(&g.p, HUNT));
    seek(post, yard ? "yardCall" : "rookCall");
    use(post);
    recordLap(2);
    if (yard)
        drillAgain();
    else
        looseScrewRematch();
    recordLap(0);
    assert(jobReady(&g.p, HUNT) && g.p.xp == xp && g.p.gold == gold);
    sameJobs();
    int out = yard ? DRILL_OUT : WATCH_EXIT;
    assert(goal(&g)->site == out);
    seek(out, NULL);
    use(out);
    assert(workSlot(&g) == HUNT && goal(&g)->site == JOB_TARGET);
    collectOrder(board, order, yard ? "myFeet" : "leftKnee");
    assert(g.p.xp == xp && g.p.gold == gold + jobAt(order)->pay);
    printf("PASS rematch %s, no new XP, one board payment, gold %d, XP %d, mark %u, reload\n",
           jobAt(order)->title, g.p.gold, g.p.xp, g.p.jobs[HUNT]);
}
void ivisOrder(void) {
    assert(g.p.softStep && !g.p.weapon);
    for (int day = 0; day < 4 && offeredJob(&g.p, HUNT) != SOFT_PRINTS; day++)
        waitForMorning();
    onTheBoard(NOTICEBOARD);
    int xp = g.p.xp, gold = g.p.gold;
    takeOrder(SOFT_PRINTS, "ivisOrder");
    portrait(MEADOW_HARE, "hareFeet");
    assert(jobProgress(&g.p, HUNT) == 1);
    sameJobs();
    showWay(HUNT, "findLamb");
    go(0, 12);
    go(-1.11f, 17.9f);
    portrait(FOLD_LAMB, "tinyHooves");
    collectOrder(NOTICEBOARD, SOFT_PRINTS, "washstand");
    assert(g.p.xp == xp && !g.p.weapon && g.p.gold == gold + 10 && g.p.softStep && g.p.sketches == 15);
    puts("PASS a second drawing of each animal, Continue between, no second training reward and one payment");
}
void wardensOrder(void) {
    assert(g.p.crypt == CRYPT_BITS && g.p.area == CHOIR);
    ringFor(MAP_OWLHOLD);
    if (offeredJob(&g.p, HUNT) != TWO_SOUNDS) {
        ringFor(farStopOf(FIELD));
        for (int day = 0; day < 4 && (g.p.sunrises % 4) != 3; day++)
            waitForMorning();
        ringFor(MAP_OWLHOLD);
    }
    onTheBoard(WARDEN_BOARD);
    takeOrder(TWO_SOUNDS, "patrolSlip");
    showWay(HUNT, NULL);
    for (int hop = 0; hop < 3; hop++) {
        static const int next[] = {MARCH_DOOR, CHOIR_STEPS, CRYPT_DOOR};
        assert(goal(&g)->site == next[hop]);
        // Follow the actual work needle. A fresh place pin here would
        // displace the job before the next flight of stairs.
        assert(workSlot(&g) == HUNT);
        seek(next[hop], NULL);
        use(next[hop]);
        assert(workSlot(&g) == HUNT);
    }
    assert(g.p.area == CRYPT && g.p.crypt == CRYPT_BITS && !hostile(&g, UNDERTOW));
    patrolling();
    assert(goal(&g)->site == CRYPT_OUT && g.p.crypt == CRYPT_BITS);
    strollTo(CRYPT_OUT);
    use(CRYPT_OUT);
    assert(g.p.area == CHOIR);
    ringFor(MAP_OWLHOLD);
    collectOrder(WARDEN_BOARD, TWO_SOUNDS, "kettleHiss");
    assert(g.p.crypt == CRYPT_BITS && completed(&g.p, Q_KEEPER));
    puts("PASS a second visit below the choir, both sounds, no second captain and pay at Owlhold");
}

// Four peaceful jobs from one visit. No weapon, no story and no XP.
void bountiesWalk(void) {
    init(&g);
    press(A);
    press(A);
    toBell();
    mark("workPage");
    slip(HUNT);
    press(A);
    assert(!g.p.jobs[HUNT] && g.notice);
    mark("needBlade");
    slip(GATHER);
    press(A);
    assert(heldJob(&g.p, GATHER) == COUGH_POT);
    slip(DELIVER);
    press(A);
    slip(LOOKOUT);
    press(A);
    slip(ESCORT);
    mark("gooseSlip");
    press(A);
    press(X);
    mark("giveBack");
    press(X);
    assert(!heldJob(&g.p, ESCORT));
    press(A);
    assert(heldJob(&g.p, ESCORT) == GOOSE_BISCUIT);
    press(B);
    sameJobs();

    showWay(DELIVER, "pocketSlips");
    approach(JOB_TARGET, 5, "parcel");
    walkStop(DELIVER);
    mark("packed");
    sameJobs();

    showWay(LOOKOUT, NULL);
    for (int stop = 0; stop < 3; stop++) {
        approach(JOB_TARGET, 1.6f, NULL);
        pauseSteps(24);
        if (!stop)
            mark("goodLook");
        walkStop(LOOKOUT);
        if (!stop)
            sameJobs();
    }
    showWay(GATHER, NULL);
    for (int n = 1; n <= 3; n++) {
        approach(JOB_TARGET, 1.8f, NULL);
        assert(g.target >= HERB1 && g.target <= HERB4);
        press(A);
        assert(g.p.herbs == n && g.page == PLAY);
    }
    assert(jobReady(&g.p, GATHER));

    showWay(DELIVER, NULL);
    walkStop(DELIVER);
    mark("millDoor");
    assert(jobReady(&g.p, DELIVER));
    sameJobs();

    showWay(ESCORT, NULL);
    approach(JOB_TARGET, 8, "foundBiscuit");
    bool halfway = false;
    // Trust only the needle. It has to bring both of them home.
    for (int i = 0; i < 9000 && !jobReady(&g.p, ESCORT); i++) {
        Point t;
        float d;
        assert(goal(&g)->site == JOB_TARGET && guideTurn(&g, &t, &d) && g.guide.found);
        assert(dist(g.labor.goose.x - g.p.x, g.labor.goose.z - g.p.z) < 11);
        float x = t.x - g.p.x, z = t.z - g.p.z;
        if (jobProgress(&g.p, ESCORT) > 480 && !halfway) {
            halfway = true;
            mark("walkHome");
            sameJobs();
            continue;
        }
        float a = atan2f(x, z), turn = clamp(remainderf(a - g.p.yaw, 2 * PI) * 3, -.67f, .67f);
        float dir = a - g.p.yaw - turn * (.016f + .006f * g.opt.speed);
        float pace = d > .4f ? 1 : 0;
        cmd((Cmd){.turn = turn, .x = pace * sinf(dir), .z = pace * cosf(dir)});
    }
    assert(halfway && jobReady(&g.p, ESCORT));
    mark("gooseHome");
    homeToBell();
    mark("payDay");
    paid(ESCORT, 10, "thankYou");
    paid(GATHER, 8, NULL);
    paid(DELIVER, 11, NULL);
    paid(LOOKOUT, 8, NULL);
    slip(GATHER);
    mark("newSlips");
    press(B);
    resumeTrip();
    assert(g.p.gold == 37 && !g.p.herbs && !g.p.xp && !g.p.flags && !g.p.weapon &&
           !anyPages(g.p.leads) && g.p.tracked == Q_BELL && journalCount(&g.p) >= Q_VANISHED &&
           !anyPages(finishedStories(&g.p)) && valid(&g.p));
    for (int s = 0; s < HUNT; s++)
        assert(!heldJob(&g.p, s) && g.p.jobs[s]);
    puts("PASS four peaceful jobs, five reloads, goose home, 37 coins and no story touched");
}

static void driveWolf(int n, const char *view, int kit) {
    int cast = 0;
    Enemy *e = g.enemy + n;
    for (int i = 0; i < 2400 && e->hp > 0; i++) {
        float x = e->x - g.p.x, z = e->z - g.p.z, d = dist(x, z);
        const Enemy *other = g.enemy + ASH_WOLVES + ((n - ASH_WOLVES) ^ 1);
        const Enemy *near = other->wind ? other : e;
        float a = atan2f(near->x - g.p.x, near->z - g.p.z);
        float turn = clamp(remainderf(a - g.p.yaw, 2 * PI) * 3, -1, 1);
        float dir = atan2f(x, z) - g.p.yaw;
        Cmd c = {.turn = turn};
        if (near->wind && near->wind < 9) {
            c.held = L;
            c.hit = near->wind == 8 ? L : 0;
        } else {
            c.held = d < 3.4f ? X : 0;
            if (d > 2)
                c.x = sinf(dir), c.z = cosf(dir);
        }
        if (kit >= 0)
            c = prepareDuel(c, kit, n, false, &cast);
        if (view && near->wind == 20) {
            markHeld(view, c);
            view = NULL;
        }
        cmd(c);
        assert(g.p.hp > 0 && g.page == PLAY);
    }
    assert(e->hp <= 0 && !hostile(&g, n));
}

static void scareWolf(int n, const char *view) {
    driveWolf(n, view, -1);
}

void returningHunt(int kit) {
    int gold = g.p.gold, xp = g.p.xp;
    printf("Board approach %d hp %d tea %d hunt %d offers %d\n",
           kit, g.p.hp, g.p.tea, heldJob(&g.p, HUNT), offeredJob(&g.p, HUNT));
    int id = offeredJob(&g.p, HUNT);
    assert(id == FOLD_WOLVES && !heldJob(&g.p, HUNT));
    if (g.p.hp < 55 && g.p.tea) {
        int before = g.p.hp, stock = g.p.tea;
        assert(quickItem(&g.p) == SUN_TEA);
        press(DOWN);
        assert(g.p.hp > before && g.p.tea == stock - 1);
        printf("Healed %d with tea before the hunt\n", g.p.hp - before);
    }
    strollTo(NOTICEBOARD);
    use(NOTICEBOARD);
    press(Y);
    slip(HUNT);
    mark("wolfSlip");
    press(A);
    assert(heldJob(&g.p, HUNT) == id);
    press(B);
    sameJobs();
    approach(JOB_TARGET, 13, "byTheFold");
    int first = ASH_WOLVES + WOLVES * jobAt(id)->item;
    assert(hostile(&g, first) && hostile(&g, first + 1));
    startHunt(&g, first);
    int start = routeTicks(), hp = g.p.hp;
    driveWolf(first, "ashWolf", kit);
    driveWolf(first + 1, NULL, kit);
    finishHunt();
    printf("Flock %d ticks %d health %d to %d stamina %.1f mana %.1f\n", kit,
           routeTicks() - start, hp, g.p.hp, g.energy, g.mana);
    assert(jobReady(&g.p, HUNT) && g.p.hp > 0);
    sameJobs();
    assert(!hostile(&g, first) && !hostile(&g, first + 1));
    homeToBell();
    paid(HUNT, 14, "wolfThanks");
    press(B);
    resumeTrip();
    assert(valid(&g.p) && g.p.xp == xp && g.p.gold == gold + 14 && !heldJob(&g.p, HUNT));
}

void wolfWalk(void) {
    init(&g);
    press(A);
    press(A);
    go(0, -3.6f);
    go(6, 0);
    use(SMITH);
    assert(g.p.weapon == SWORD);
    int flags = g.p.flags, xp = g.p.xp;
    go(2.32f, 1);
    go(-.07f, 1);
    pauseSteps(12);
    use(NOTICEBOARD);
    press(Y);
    slip(HUNT);
    mark("wolfSlip");
    press(A);
    assert(heldJob(&g.p, HUNT) == OAT_WOLVES);
    press(B);
    sameJobs();
    approach(JOB_TARGET, 13, "inTheOats");
    int first = hostile(&g, ASH_WOLVES) ? ASH_WOLVES : ASH_WOLVES + 1;
    scareWolf(first, "ashWolf");
    assert(g.enemy[first].fading);
    pauseSteps(8);
    mark("offItGoes");
    assert(__builtin_popcount(jobProgress(&g.p, HUNT)) == 1);
    int left = first == ASH_WOLVES ? ASH_WOLVES + 1 : ASH_WOLVES;
    scareWolf(left, NULL);
    pauseSteps(70);
    assert(jobReady(&g.p, HUNT));
    mark("hillsClear");
    sameJobs();
    assert(!hostile(&g, first) && !hostile(&g, left));
    homeToBell();
    paid(HUNT, 13, "wolfThanks");
    assert(offeredJob(&g.p, HUNT) == LANE_WOLVES);
    press(B);
    resumeTrip();
    assert(g.p.gold == 13 && g.p.xp == xp && g.p.flags == flags && !g.p.cleared &&
           !g.p.watched && !anyPages(g.p.leads) && valid(&g.p));
    puts("PASS armed hunt, two wolves home, one reload, thirteen coins and no quest victory");
}

// A 0.73 traveler with 36 finished stories, 44 coins and no board records.
void boardOpens(void) {
    init(&g);
    assert(g.slotState[0] == SLOT_READY);
    press(A);
    Save old = g.p;
    assert(old.xp == 1910 && old.gold == 44 && old.partnership == 5 &&
           samePages(finishedStories(&old), firstPages(Q_LIGHT)));
    for (int s = 0; s < JOB_SLOTS; s++)
        assert(!old.jobs[s] && jobAt(offeredJob(&old, s)));
    press(SELECT);
    if (g.page != BOOK)
        press(SELECT);
    press(SPRINT);
    // The call from the March has put one new notice up.
    assert(g.index.leads && g.index.count == 1 + sidesOpen(&g.p) + caseNotice() && g.index.ids[0] == Q_LIGHT);
    press(Y);
    for (int s = 0; s < JOB_SLOTS; s++) {
        slip(s);
        press(A);
        assert(heldJob(&g.p, s));
    }
    uint32_t held[JOB_SLOTS];
    memcpy(held, g.p.jobs, sizeof held);
    press(SELECT);
    resumeTrip();
    assert(!memcmp(held, g.p.jobs, sizeof held) && workSlot(&g) == HUNT && g.p.gold == 44 &&
           g.p.xp == old.xp && samePages(finishedStories(&g.p), firstPages(Q_LIGHT)) &&
           !memcmp(g.p.conversations, old.conversations, sizeof old.conversations) &&
           !memcmp(g.p.valves, old.valves, sizeof old.valves) && g.p.till >= old.till);
    // A second checkpoint, so both banks hold the slips.
    resumeTrip();
    puts("PASS 36 finished stories take five jobs and keep every earlier record");
}

// A finished 0.74 traveler takes a name on the road.
void signsName(void) {
    init(&g);
    assert(g.slotState[0] == SLOT_READY && ledgerGuessed(g.shelf.traveler));
    press(A);
    Save old = g.p;
    press(START);
    press(R);
    assert(g.page == TRAVELS);
    press(Y);
    const char *name = "rowan";
    for (; *name; name++) {
        while (g.pen.letter % 9 != (*name - 'a') % 9)
            press(RIGHT);
        while (g.pen.letter / 9 != (*name - 'a') / 9)
            press(DOWN);
        press(A);
    }
    press(Y);
    char text[NAME_LETTERS + 1];
    travelerName(&g.p, text);
    assert(!strcmp(text, "Rowan") && g.page == TRAVELS);
    press(B);
    press(B);
    assert(g.page == PLAY);
    resumeTrip();
    resumeTrip();
    travelerName(&g.p, text);
    assert(!strcmp(text, "Rowan") && g.p.gold == old.gold && g.p.xp == old.xp &&
           samePages(finishedStories(&g.p), finishedStories(&old)) &&
           !memcmp(g.p.jobs, old.jobs, sizeof old.jobs) &&
           g.p.travels[LEDGER_SINCE] == old.travels[LEDGER_SINCE] &&
           g.p.travels[LEDGER_SECONDS] <= old.travels[LEDGER_SECONDS] + 2);
    puts("PASS a finished traveler signs the ledger and keeps every earlier record");
}

// The same traveler answers the newest notice on the board.
void holdOpens(void) {
    init(&g);
    assert(g.slotState[0] == SLOT_READY);
    press(A);
    Save old = g.p;
    assert(!old.hold && hasPage(availableLeads(&old), Q_LIGHT) && journalRow(&old, Q_LIGHT) < 0);
    press(SELECT);
    if (g.page != BOOK)
        press(SELECT);
    press(SPRINT);
    assert(g.index.leads && g.index.count == 1 + sidesOpen(&g.p) + caseNotice() && g.index.ids[0] == Q_LIGHT);
    press(X);
    if (g.page == BOOK)
        press(B);
    assert(g.p.tracked == Q_LIGHT);
    if (!outside(g.p.area)) {
        go(0, -3);
        use(LEAVE);
    }
    for (int hop = 0; hop < 5 && g.p.area != BELLBOUGH; hop++) {
        int site = goal(&g)->site;
        assert(gateAt(site));
        seek(site, NULL);
        use(site);
    }
    seek(HOLD_DOOR, NULL);
    press(A);
    assert(g.p.area == OWLHOLD && g.p.hold == ENTERED_HOLD);
    seek(BROCK, NULL);
    greetReader(BROCK, NULL);
    press(B);
    seek(ROAD_TABLE, NULL);
    press(A);
    assert(g.page == LAMP_TABLE);
    // A real press for every step. Only the answer comes from the star.
    for (int n = 0; n < 40 && !roadReady(nightRoads, g.road.lamps); n++) {
        bool lift;
        int tip = roadTip(nightRoads, g.road.lamps, &lift);
        while (g.road.post != tip) {
            press(nightRoads[0].at[g.road.post][0] < nightRoads[0].at[tip][0] ? RIGHT : UP);
            pauseSteps(6);
        }
        press(A);
        pauseSteps(6);
    }
    press(X);
    press(A);
    resumeTrip();
    resumeTrip();
    assert(roadsLit(&g.p) == 1 && g.p.gold == old.gold && g.p.xp == old.xp &&
           samePages(finishedStories(&g.p), finishedStories(&old)) &&
           !memcmp(g.p.jobs, old.jobs, sizeof old.jobs));
    puts("PASS a finished 0.74 traveler lights the near road and keeps every earlier record");
}

static void backToOwl(void) {
    if (g.page == TALK)
        press(B);
    for (int hop = 0; hop < 3 && g.p.area != OWLHOLD; hop++) {
        int site = goal(&g)->site;
        assert(gateAt(site) || site == HOLD_DOOR || site == MARCH_OUT);
        seek(site, NULL);
        use(site);
    }
    // Around the long table, as anybody would.
    go(3, -6);
    go(3.2f, 1.6f);
    go(-6.6f, 2);
    go(sites[WARDEN_BOARD].x, sites[WARDEN_BOARD].z);
    look(-9.75f, 3.55f, .1f);
    use(WARDEN_BOARD);
    assert(g.page == CONTENTS && g.index.leads);
    if (!g.index.work)
        press(Y);
    assert(g.index.work && eastward(&g.p));
}
static void outOfOwl(void) {
    press(B);
    assert(g.page == PLAY && g.p.area == OWLHOLD);
}
static void leaveOwl(void) {
    go(-6.6f, 2);
    go(3.2f, 1.6f);
    go(3, -6);
    go(0, -11.8f);
    use(HOLD_OUT);
    assert(g.p.area == BELLBOUGH);
}

// The board at Owlhold. Socks, lamps and Kevin with no blade at all, then
// back from the village with one for two wolves who only need a fright.
void wardensWalk(void) {
    owlholdWalk(false);
    int xp = g.p.xp;
    StoryPages stories = finishedStories(&g.p);
    visitReader(DOT, NULL);
    backToOwl();
    mark("wardenWork");
    slip(HUNT);
    press(A);
    assert(!heldJob(&g.p, HUNT) && g.notice);
    slip(LOOKOUT);
    press(A);
    slip(ESCORT);
    press(A);
    slip(DELIVER);
    press(A);
    assert(heldJob(&g.p, DELIVER) == JOSS_SOCKS && heldJob(&g.p, LOOKOUT) == COUNT_LAMPS &&
           heldJob(&g.p, ESCORT) == KEVIN_HOME && workSlot(&g) == DELIVER);
    outOfOwl();
    go(-6.6f, 2);
    go(3.2f, 1.6f);
    approach(JOB_TARGET, 3, "socks");
    walkStop(DELIVER);
    sameJobs();
    go(3, -6);
    go(0, -11.8f);
    use(HOLD_OUT);
    showWay(LOOKOUT, "threeSlips");
    for (int stop = 0; stop < 3; stop++) {
        approach(JOB_TARGET, 1.6f, NULL);
        pauseSteps(24);
        if (!stop)
            mark("lampThere");
        walkStop(LOOKOUT);
    }
    sameJobs();
    showWay(DELIVER, NULL);
    approach(JOB_TARGET, 5, "dryDock");
    walkStop(DELIVER);
    showWay(ESCORT, NULL);
    approach(JOB_TARGET, 5, "foundKevin");
    bool halfway = false;
    for (int i = 0; i < 9000 && !jobReady(&g.p, ESCORT); i++) {
        Point t;
        float d;
        assert(goal(&g)->site == JOB_TARGET && guideTurn(&g, &t, &d) && g.guide.found);
        float x = t.x - g.p.x, z = t.z - g.p.z;
        if (jobProgress(&g.p, ESCORT) > 480 && !halfway) {
            halfway = true;
            mark("kevinWalks");
            sameJobs();
            continue;
        }
        float a = atan2f(x, z), turn = clamp(remainderf(a - g.p.yaw, 2 * PI) * 3, -.67f, .67f);
        float dir = a - g.p.yaw - turn * (.016f + .006f * g.opt.speed);
        float pace = d > .4f ? 1 : 0;
        cmd((Cmd){.turn = turn, .x = pace * sinf(dir), .z = pace * cosf(dir)});
    }
    assert(halfway && jobReady(&g.p, ESCORT));
    mark("kevinHome");
    backToOwl();
    mark("owlPays");
    int coins = g.p.gold;
    paid(ESCORT, 11, "kevinThanks");
    paid(LOOKOUT, 9, NULL);
    paid(DELIVER, 12, "dotThanks");
    assert(g.p.gold == coins + 32);
    outOfOwl();
    resumeTrip();

    // Talla keeps the blades, so go home for one.
    visitReader(SMITH, NULL);
    use(SMITH);
    if (g.page != PLAY)
        press(B);
    assert(g.p.weapon == SWORD && !eastward(&g.p));
    int flags = g.p.flags, armed = g.p.xp;
    visitReader(DOT, NULL);
    backToOwl();
    slip(HUNT);
    mark("twoGrowls");
    press(A);
    int id = heldJob(&g.p, HUNT);
    assert(id == PATH_WOLVES || id == FERN_WOLVES);
    outOfOwl();
    leaveOwl();
    sameJobs();
    approach(JOB_TARGET, 13, "eastWolves");
    int first = ASH_WOLVES + (JOB_POOL + id - PATH_WOLVES) * WOLVES;
    if (!hostile(&g, first))
        first++;
    scareWolf(first, "eastWolf");
    scareWolf(first ^ 1, NULL);
    pauseSteps(70);
    assert(jobReady(&g.p, HUNT));
    sameJobs();
    backToOwl();
    paid(HUNT, jobAt(id)->pay, "wolvesGone");
    outOfOwl();
    resumeTrip();
    assert(g.p.xp == armed && armed >= xp && g.p.flags == flags && !g.p.cleared && !g.p.watched &&
           samePages(finishedStories(&g.p), stories) && valid(&g.p));
    puts("PASS four jobs from the wardens' board, Kevin home, two wolves scared and no story touched");
}

// Turn slips down until the one from the river comes round.
static void riverSlip(int id) {
    int slot = jobAt(id)->kind;
    slip(slot);
    for (int i = 0; i < 4 && shownJob(&g.p, slot) != id; i++) {
        press(A);
        assert(heldJob(&g.p, slot));
        press(X);
        press(X);
        assert(!heldJob(&g.p, slot));
    }
    if (shownJob(&g.p, slot) != id)
        fprintf(stderr, "slot %d shows %d not %d, day %d turns %d clock %d\n", slot, shownJob(&g.p, slot), id, g.p.sunrises, (int)(g.p.jobs[slot] >> 19), (int)g.p.clock);
    assert(shownJob(&g.p, slot) == id);
    press(A);
    assert(heldJob(&g.p, slot) == id);
}
void riverJobsWalk(void) {
    int xp = g.p.xp, day = g.p.sunrises;
    // Two nights at the inn, and the river's slips go up.
    for (int night = 1; night <= 2; night++) {
        visitReader(INNKEEPER, NULL);
        greetReader(INNKEEPER, NULL);
        press(Y);
        assert(g.page == PLAY && g.p.sunrises == day + night);
        pauseSteps(20);
    }
    visitReader(DOT, NULL);
    backToOwl();
    riverSlip(GOOD_EVENINGS);
    mark("riverWork");
    riverSlip(SPOON_HOME);
    riverSlip(LOST_CUP);
    outOfOwl();
    showWay(LOOKOUT, NULL);
    for (int hop = 0; hop < 5 && g.p.area != CHOIR; hop++) {
        int site = goal(&g)->site;
        seek(site, NULL);
        use(site);
    }
    assert(g.p.area == CHOIR);
    for (int stop = 0; stop < 3; stop++) {
        walkStop(LOOKOUT);
        if (stop == 1)
            mark("goodEvening");
    }
    sameJobs();
    showWay(DELIVER, NULL);
    walkStop(DELIVER);
    showWay(ESCORT, NULL);
    approach(JOB_TARGET, 4, "foundSpoon");
    bool seen = false;
    for (int i = 0; i < 9000 && !jobReady(&g.p, ESCORT); i++) {
        Point t;
        float d;
        assert(goal(&g)->site == JOB_TARGET && guideTurn(&g, &t, &d) && g.guide.found);
        float a = atan2f(t.x - g.p.x, t.z - g.p.z);
        float turn = clamp(remainderf(a - g.p.yaw, 2 * PI) * 3, -.67f, .67f);
        float dir = a - g.p.yaw - turn * (.016f + .006f * g.opt.speed);
        float pace = d > .4f ? 1 : 0;
        cmd((Cmd){.turn = turn, .x = pace * sinf(dir), .z = pace * cosf(dir)});
        if (!seen && jobProgress(&g.p, ESCORT) > 420) { // Look back. She's coming.
            seen = true;
            look(g.labor.goose.x, g.labor.goose.z, .16f);
            mark("spoonFollows");
        }
    }
    assert(seen && jobReady(&g.p, ESCORT));
    mark("spoonHome");
    showWay(DELIVER, NULL);
    for (int hop = 0; hop < 3 && g.p.area != MARCH; hop++) {
        int site = goal(&g)->site;
        seek(site, NULL);
        use(site);
    }
    walkStop(DELIVER);
    sameJobs();
    backToOwl();
    int coins = g.p.gold;
    paid(ESCORT, 13, "spoonThanks");
    paid(LOOKOUT, 12, NULL);
    paid(DELIVER, 14, "riverThanks");
    assert(g.p.gold == coins + 39 && g.p.xp == xp);
    outOfOwl();
    resumeTrip();
    assert(!g.p.flags && !g.p.weapon && completed(&g.p, Q_KEEPER) && valid(&g.p));
    puts("PASS three jobs from the river, a cup and an otter cub both home");
}

// Work that wants a decision or a steady pair of hands, on the buttons a
// player has. The test reads its own notes to answer, as anybody would.
static void untilOffered(int slot, int id) {
    for (int day = 0; offeredJob(&g.p, slot) != id; day++) {
        assert(day < 14 && !heldJob(&g.p, slot));
        waitForMorning();
    }
}
static void openWork(int slot) {
    strollTo(NOTICEBOARD);
    use(NOTICEBOARD);
    assert(g.page == CONTENTS);
    if (!g.index.work)
        press(Y);
    slip(slot);
}
static void choose(int answer, const char *view) {
    assert(g.index.choosing);
    while (g.index.answer != answer)
        press(RIGHT);
    if (view)
        mark(view);
    press(A);
    assert(!g.index.choosing);
}
static void mendHere(const char *view) {
    int stage = jobStage(&g.p, DELIVER);
    approach(JOB_TARGET, 1.2f, NULL);
    Point at = jobAt(LOOSE_RAILS)->stop[stage];
    if (view) {
        wind(at.x + .7f, at.z + 1.5f);
        look(at.x - .4f, at.z, .1f);
    }
    for (int end = 0; end < 2; end++) {
        for (int i = 0; i < 300 && g.labor.lift < mendMark(&g); i++) {
            cmd((Cmd){.held = L});
            if (view && g.labor.lift > .4f) {
                markHeld(view, (Cmd){.held = L});
                view = NULL;
            }
        }
        pauseSteps(20);
    }
    assert(jobStage(&g.p, DELIVER) == stage + 1);
}
void goodHandsWalk(void) {
    if (g.p.area != FIELD)
        travelTo(DOOR); // Out of doors first
    int xp = g.p.xp, right;
    // Something to choose, and something to work out.
    untilOffered(DELIVER, RIGHT_BASKET);
    assert(offeredJob(&g.p, LOOKOUT) == WASHING_THIEF);
    openWork(DELIVER);
    right = commissionAt(RIGHT_BASKET)->right[jobVariant(&g.p, DELIVER)] + 1;
    mark("whichBasket");
    press(A);
    choose(right, "thisBasket");
    assert(heldJob(&g.p, DELIVER) == RIGHT_BASKET && jobAnswer(&g.p, DELIVER) == right);
    slip(LOOKOUT);
    press(A);
    assert(heldJob(&g.p, LOOKOUT) == WASHING_THIEF);
    press(B);
    for (int k = 0; k < 3; k++) {
        walkStop(LOOKOUT);
        if (k == 1)
            mark("sockInATree");
    }
    showWay(DELIVER, NULL);
    walkStop(DELIVER);
    sameJobs();
    walkStop(DELIVER);
    openWork(DELIVER);
    paid(DELIVER, 16, "goodBasket");
    press(A);
    slip(LOOKOUT);
    press(A);
    right = commissionAt(WASHING_THIEF)->right[jobVariant(&g.p, LOOKOUT)] + 1;
    int before = g.p.gold;
    choose(right % REPLIES + 1, "whoWasIt"); // The wrong one, this time
    assert(g.index.wrong && g.p.gold == before + 8);
    mark("wrongThief");
    press(A);
    press(B);

    // Something you can spill, and somebody you can hear.
    untilOffered(DELIVER, FULL_JUG);
    openWork(DELIVER);
    press(A);
    press(B);
    walkStop(DELIVER);
    look(g.p.x + 8, g.p.z - 1, .1f);
    for (int i = 0; i < 90 && g.labor.spill < 40; i++)
        cmd((Cmd){.z = 1, .held = SPRINT});
    look(g.p.x - 6, g.p.z - 5, .1f); // From the front, where the jug is
    mark("nearlySpilled");
    assert(jobStage(&g.p, DELIVER) == 1);
    walkStop(DELIVER);
    openWork(DELIVER);
    paid(DELIVER, 17, NULL);
    press(A);
    press(B);
    untilOffered(LOOKOUT, BELL_LAMB);
    openWork(LOOKOUT);
    press(A);
    press(B);
    approach(JOB_TARGET, 4, NULL);
    Point at = commissionAt(BELL_LAMB)->hide[jobVariant(&g.p, LOOKOUT)];
    Point half = {(at.x + g.p.x) / 2, (at.z + g.p.z) / 2};
    if (!wind(half.x, half.z)) // Something's growing in the middle
        assert(wind(half.x + 2, half.z + 2));
    look(at.x, at.z, .1f);
    mark("aSmallBell");
    assert(wind(at.x + 1.2f, at.z));
    look(at.x, at.z, .1f);
    pauseSteps(4);
    assert(jobStage(&g.p, LOOKOUT) == 1);
    wind(at.x + 5, at.z + 2);
    pauseSteps(30);
    float to = atan2f(g.labor.pal.x - g.p.x, g.labor.pal.z - g.p.z) - .5f;
    look(g.p.x + 6 * sinf(to), g.p.z + 6 * cosf(to), .1f);
    pauseSteps(20);
    mark("thereSheIs");
    walkStop(LOOKOUT);
    mark("walkedHome");
    openWork(LOOKOUT);
    paid(LOOKOUT, 18, NULL);
    press(A);
    press(B);

    untilOffered(DELIVER, LOOSE_RAILS);
    openWork(DELIVER);
    press(A);
    press(B);
    mendHere("levelRail");
    mendHere(NULL);
    mendHere(NULL);
    openWork(DELIVER);
    paid(DELIVER, 17, "leanedOnIt");
    press(A);
    press(B);
    resumeTrip();
    assert(g.p.xp >= xp && valid(&g.p) && !heldJob(&g.p, DELIVER) && !heldJob(&g.p, LOOKOUT));
    puts("PASS a basket chosen, a sock blamed on the wrong animal, a full jug, a lost lamb and three level rails");
}
// Two dens and a lineman, for somebody who's earned it.
void captainsRoundWalk(void) {
    assert(wardenRank(&g.p) == 4);
    int gold = g.p.gold, hops = 0;
    while (g.p.area != OWLHOLD) {
        assert(++hops < 12);
        const Task *way = roadTo(g.p.area, OWLHOLD);
        strollTo(way->site);
        use(way->site);
    }
    strollTo(WARDEN_BOARD);
    use(WARDEN_BOARD);
    if (!g.index.work)
        press(Y);
    slip(HUNT);
    mark("anotherSlip");
    for (int i = 0; i < 40 && offeredJob(&g.p, HUNT) != CAPTAINS_ROUND; i++)
        press(X);
    mark("captainsSlip");
    press(A);
    assert(heldJob(&g.p, HUNT) == CAPTAINS_ROUND);
    press(B);
    strollTo(HOLD_OUT);
    use(HOLD_OUT);
    const Job *j = jobAt(CAPTAINS_ROUND);
    for (int den = 0; den < 2; den++) {
        approach(JOB_TARGET, 12, NULL);
        int first = ASH_WOLVES + WOLVES * (den ? j->count : j->item);
        startHunt(&g, first);
        driveWolf(first, den ? "secondDen" : NULL, -1);
        driveWolf(first + 1, NULL, -1);
        finishHunt();
        sameJobs();
    }
    approach(JOB_TARGET, 4.5f, "upAPost");
    walkStop(HUNT);
    strollTo(HOLD_DOOR);
    use(HOLD_DOOR);
    strollTo(WARDEN_BOARD);
    use(WARDEN_BOARD);
    if (!g.index.work)
        press(Y);
    paid(HUNT, 32, "sitDownCaptain");
    press(A);
    press(B);
    resumeTrip();
    assert(g.p.gold == gold + 32 && valid(&g.p) && !heldJob(&g.p, HUNT));
    puts("PASS another slip asked for, two dens in one night and somebody helped down a post");
}
