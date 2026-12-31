#include "charge.h"
#include "conversations.h"
#include <string.h>

enum { ARRIVED = MET_JEMIMA | RIM_UNIT * CRATE_RIM | ON_AXLE | GOODS_IN | CART_UNIT * CART_TICKS,
       READY_LID = EXTRA_LID | PIP_DESIGN, SET_LID = READY_LID | LID_LEVEL };

static Save kettle(int minute, int dawn, unsigned lid) {
    return (Save){.hp = 80, .x = -4.38f, .z = 6.31f, .wheel = ARRIVED, .lid = lid,
                  .tracked = lid ? Q_LID : Q_WHEEL, .clock = minute * MINUTE_TICKS, .sunrises = dawn};
}

// Enumerate reachable words independently of the reader's implication checks.
static void bowlWords(void) {
    bool seen[256] = {true};
    seen[PIP_DESIGN] = seen[EXTRA_LID] = seen[PIP_DESIGN | IVI_FELT] = true;
    for (int option = 0; option < 3; ++option) {
        int k = SET_LID | (option ? IVI_FELT : 0) | (option == 2 ? BILL_EAST : 0);
        seen[k & ~(LID_LEVEL | BILL_EAST)] = seen[k] = seen[k | MARN_FED] = seen[k | MARN_FED | TAP_TWICE] = true;
    }
    Save p = kettle(0, 0, 0);
    assert(valid(&p) && hasPage(pendingStories(&p), Q_LID));
    for (int k = 0; k < COUNT(seen); ++k) {
        p.lid = k;
        assert(validLid(&p) == seen[k] && valid(&p) == seen[k]);
        Save older = p;
        older.tracked = Q_BELL;
        older.wheel = 0;
        assert(validLid(&older) == !k && !lidTask(&older, Q_LID));
        if (!seen[k])
            continue;
        const Task *task = lidTask(&p, Q_LID);
        int expected = !(k & PIP_DESIGN) ? PIP : !(k & EXTRA_LID) ? BUCKET_STALL :
                       !(k & LID_LEVEL) ? DUCK_PRESS : ONION_BENCH;
        assert(!!(k & MARN_FED) == completed(&p, Q_LID));
        if (completed(&p, Q_LID))
            assert(!task && !hasPage(pendingStories(&p), Q_LID));
        else
            assert(task && task->site == expected);
        assert(lidStands(&p, DUCK_PRESS) == (expected == DUCK_PRESS));
        assert(lidStands(&p, ONION_BENCH) == (expected == ONION_BENCH));
    }
    p = kettle(0, 0, 0);
    p.tracked = Q_LID;
    assert(!validLid(&p));
    p.leads = onePage(Q_LID);
    assert(validLid(&p) && valid(&p));
}

static void handles(Game *t) {
    for (int felt = 0; felt < 2; ++felt)
        for (int bill = 0; bill < 2; ++bill)
            for (int hole = 0; hole < 5; ++hole) {
                Save before = kettle(0, 0, READY_LID | (felt ? IVI_FELT : 0));
                resume(t, before);
                followSpot(t, DUCK_PRESS);
                t->save = 0; // Pinning can request its own guide write.
                assert(!lidVisit(t, DUCK_PRESS) && t->haul.mode == TRY_HANDLE);
                if (!bill)
                    lidInput(t, DOWN);
                while (t->haul.row != hole)
                    lidInput(t, t->haul.row < hole ? RIGHT : LEFT);
                lidInput(t, Y);
                assert(t->haul.score == 3 && !t->save);
                lidInput(t, A);
                assert(t->p.xp == before.xp && t->p.clock == before.clock);
                if ((!bill && hole == 2) || (bill && felt && hole == 3)) {
                    assert(t->haul.mode == LEVEL_DUCK && t->save &&
                           t->p.lid == (before.lid | LID_LEVEL | (bill ? BILL_EAST : 0)));
                    assert(spotPin(t) == ONION_BENCH && valid(&t->p));
                } else {
                    assert(!t->save && t->p.lid == before.lid && spotPin(t) == DUCK_PRESS);
                    lidInput(t, B);
                    assert(t->page == PLAY && !t->save);
                }
            }
}

static void faces(Game *t, int id) {
    Site s = liveSite(t, id);
    t->p.yaw = atan2f(s.x - t->p.x, s.z - t->p.z);
    if (nearest(t) != id)
        fprintf(stderr,"at %.3f %.3f yaw %.3f facing %d got %d press %d trader %d buckets %d\n",
                t->p.x, t->p.z, t->p.yaw, id, nearest(t), PRESS_CASE, TRADER, BUCKET_STALL);
    assert(nearest(t) == id);
}

static void underTheAwning(Game *t) {
    // The apron overhangs the counter. Both the path from the inn and
    // the longer approach from beside the press can reach the duck.
    assert(!solid(FIELD, 5.5f, -5.32f, .39f));
    assert(!cameraBlocked(FIELD, 5.5f, -5.32f, 1.3f));
    assert(cameraBlocked(FIELD, 5.5f, -5.32f, 2.46f));
    assert(!cameraBlocked(FIELD, 5.5f, -5.32f, 3.92f));
    Save p = kettle(12, 0, READY_LID);
    const Point from[] = {{5.544f, -3.377f}, {6.276f, -2.656f}};
    for (int i = 0; i < COUNT(from); ++i) {
        p.x = from[i].x;
        p.z = from[i].z;
        resume(t, p);
        faces(t, DUCK_PRESS);
        faces(t, PRESS_CASE);
        faces(t, DUCK_PRESS);
        t->pitch = .21f;
        updateCamera(t, true);
        assert(t->view.lift > 0 && t->view.arm > 1.8f);
        // A hard stop at the awning used to take more than three
        // metres off the boom in one frame on the way to the other sign.
        for (int turn = 0; turn < 22; ++turn) {
            float arm = t->view.arm;
            t->p.yaw -= .08f;
            updateCamera(t, false);
            assert(arm - t->view.arm < .62f);
            assert(!cameraBlocked(FIELD, t->view.x, t->view.z, t->view.y));
        }
    }
}

// On the way back from the root or the clerk the goal is behind
// the traveler. Turning around used to collapse the boom to a handspan.
static void roundTheDesk(Game *t) {
    const CryptWall *desk = hallWalls + CLERK_COUNTER;
    assert(solid(LONG_HALL, desk->x, desk->z, .35f));
    assert(cameraBlocked(LONG_HALL, desk->x, desk->z, 1.34f));
    assert(!cameraBlocked(LONG_HALL, desk->x, desk->z, 1.75f));
    assert(cameraBlocked(LONG_HALL, hallWalls[0].x, hallWalls[0].z, 1.75f));
    assert(solid(CROCUS_RUN, 0, 7.91f, .35f) && cameraBlocked(CROCUS_RUN, 0, 7.91f, 1.59f));
    const int areas[] = {LONG_HALL, CROCUS_RUN, CHOIR_LOFT};
    const Point at[] = {{-5.26f, -6.15f}, {.24f, 5.98f}, {-.81f, 4.56f}};
    for (int i = 0; i < COUNT(areas); ++i) {
        init(t);
        t->page = PLAY;
        t->p.area = areas[i];
        t->p.x = at[i].x;
        t->p.z = at[i].z;
        t->p.city = ENTERED_HALL;
        t->pitch = i == 1 ? .18f : .10f;
        for (int mode = 0; mode < 3; ++mode) {
            t->opt.assist = mode != 1;
            t->opt.steady = mode == 2;
            for (int f = 0; f <= 44; ++f) {
                t->p.yaw = f * PI / 44;
                Save saved = t->p;
                updateCamera(t, f == 0);
                assert(t->p.yaw == saved.yaw && t->p.x == saved.x && t->p.z == saved.z);
                if (mode)
                    assert(!t->view.lift && !t->view.rise && !t->view.orbit);
                else if (i != 2)
                    assert(t->view.arm > 3.4f && t->view.y < 4.9f);
                else if (f == 0)
                    assert(t->view.orbit > .3f && t->view.lift > .4f);
            }
        }
    }
    init(t);
}

static void onTheMillStep(Game *t) {
    const Site *door = sites + PADDLE_HOUSE;
    Save p = {.hp = 100, .area = BELLWATER, .x = door->x, .z = door->z - 1.1f, .yaw = PI};
    assert(!solid(p.area, p.x, p.z, .39f));
    assert(cameraBlocked(p.area, 9, 23.12f, 1.9f));
    assert(cameraBlocked(p.area, 9, 22.24f, 3.4f));
    assert(!cameraBlocked(p.area, 9, 22.24f, 1.6f));
    resume(t, p);
    assert(nearest(t) == PADDLE_HOUSE);
    for (int steady = 0; steady < 2; ++steady) {
        t->opt.steady = steady;
        for (int i = -6; i <= 6; ++i) {
            t->p.yaw = PI + .085f * i;
            updateCamera(t, true);
            assert(t->view.arm > .60f && t->view.z < 22.81f);
        }
    }
    t->opt.steady = false;
}

static void supperChecks(Game *t) {
    // Before dinner, between arrivals, at both edges, just after,
    // and on either side of midnight and the next world day.
    const int times[] = {0, 746, 759, 761, 762, 770, 814, 815, 1079, 1080, 1439};
    for (int dawn = 0; dawn < 5; ++dawn)
        for (int j = 0; j < COUNT(times); ++j) {
            int m = times[j];
            bool live = m >= 762 && m < 815;
            Save before = kettle(m, dawn, SET_LID);
            before.xp = j % 2 ? MAX_XP : MAX_XP - 1;
            before.gold = MAX_COINS;
            resume(t, before);
            assert(supperTime(&t->p) == live && supperShower(&t->p) == (dawn == 4));
            t->band.concert = 1;
            assert(lidVisit(t, ONION_BENCH) && !t->save && t->page == PLAY);
            t->band.concert = 0;
            assert(!lidVisit(t, ONION_BENCH));
            lidInput(t, A);
            lidInput(t, B);
            lidInput(t, B);
            assert(t->page == PLAY && !t->save && t->p.clock == before.clock && before.lid == t->p.lid);
            assert(!lidVisit(t, ONION_BENCH));
            lidInput(t, A);
            if (j & 1)
                lidInput(t, UP);
            lidInput(t, A);
            assert(supperTime(&t->p) && t->p.clock == (live ? m : 770) * MINUTE_TICKS);
            assert(t->p.sunrises == dawn + (m >= 815) && t->save && valid(&t->p));
            assert(t->p.gold == MAX_COINS && t->p.xp == MAX_XP && t->haul.xp == MAX_XP - before.xp);
            assert(t->haul.mode == HOT_TOGETHER && completed(&t->p, Q_LID));
            assert(t->folk[PIP].sheltered == supperShower(&t->p));
            assert(t->folk[INNKEEPER].sheltered == supperShower(&t->p));
            assert(t->folk[PIP].activity == KETTLE_BREAK && t->folk[INNKEEPER].activity == KETTLE_BREAK);
            // One same-day and one overnight reload for each forecast.
            // All time boundaries still go through the resume path.
            Save back = t->p;
            if (m == 762 || m == 815) {
                assert(writeSave(0, &t->p));
                assert(load(0, &back) == SLOT_READY && back.lid == t->p.lid && back.clock == t->p.clock);
            }
            resume(t, back);
            assert(!lidVisit(t, ONION_BENCH) && t->haul.mode == MORE_SOUP);
            lidInput(t, A);
            lidInput(t, A);
            lidInput(t, A);
            assert(t->page == PLAY && t->p.xp == back.xp && !t->save);
            t->p.z = supperShower(&back) ? 5.64f : 6.35f;
            faces(t, PIP);
            faces(t, INNKEEPER);
            faces(t, ONION_BENCH);
            updateCamera(t, true);
            assert(t->view.lift > 0 && t->view.orbit > 0);
            t->opt.steady = 1;
            updateCamera(t, true);
            assert(!t->view.lift && !t->view.orbit);
            t->opt.steady = 0;
        }
}

static void roomForTheWings(Game *t) {
    for (int wet = 0; wet < 2; ++wet) {
        Save p = kettle(770, wet ? 4 : 0, SET_LID | MARN_FED);
        p.flags = COMPANION | REED | HATCH | BOSS;
        p.puzzle = 3;
        p.yaw = PI;
        assert(valid(&p));
        resume(t, p);
        faces(t, ONION_BENCH);
        const Buddy *wing = t->party.pet + BELLWING;
        for (int i = 0; i < 90; ++i) {
            follow(t);
            assert(wing->active && t->party.pet[HARE].active);
        }
        assert(wing->settled == 1 && dist(wing->x - p.x, wing->z - p.z) > 1.92f);
        assert(!occupied(t, FIELD, wing->x, wing->z, .215f));
        assert(nearest(t) == ONION_BENCH);
        t->moving = 1;
        for (int i = 0; i < 16; i++)
            follow(t);
        assert(!wing->settled);
        t->moving = 0;
    }
}

static void olderErrands(Game *t) {
    Save p = kettle(0, 0, EXTRA_LID);
    p.histories = 3;
    p.tales = SCORE;
    resume(t, p);
    interact(t, PIP);
    assert(t->page == TALK && (t->p.tales & PIPES) && t->p.lid == EXTRA_LID);
    t->page = PLAY;
    interact(t, PIP);
    assert(t->p.lid == READY_LID);
    p = kettle(0, 0, PIP_DESIGN);
    p.sketches = 15;
    resume(t, p);
    interact(t, HEALER);
    assert(t->p.softStep && t->p.hp == 100 && !(t->p.lid & IVI_FELT));
    t->page = PLAY;
    t->p.hp = 41;
    interact(t, HEALER);
    assert((t->p.lid & IVI_FELT) && t->p.hp == 100);
    t->page = PLAY;
    interact(t, BUCKET_STALL);
    assert(t->haul.mode == AFTER_HAUL);
    liftLid(t);
    assert(t->p.lid == (READY_LID | IVI_FELT));
    Save withLid = t->p;
    resume(t, withLid);
    liftLid(t);
    assert(!t->save && t->page == PLAY && t->p.lid == withLid.lid);
}

static void missedRest(Game *t) {
    // In the first full-day recording Pip paused by a traveler after
    // the forge, missed the whole stop at the loom and also replayed
    // that break. Take the first step of the correct road instead.
    Save p = kettle(5 * 60 + 26, 0, 0);
    resume(t, p);
    Neighbor *pip = t->folk + PIP;
    assert(onDuty(t, PIP));
    Point here = pip->at;
    t->p.clock = (6 * 60 + 4) * MINUTE_TICKS;
    updateNeighbors(t, false);
    assert(pip->moment == (5 * 60 + 30) * MINUTE_TICKS && !pip->moving);
    assert(dist(here.x - pip->at.x, here.z - pip->at.z) < .033f);
    ++t->p.clock;
    updateNeighbors(t, false);
    float step = dist(here.x - pip->at.x, here.z - pip->at.z);
    assert(step > 0 && step < .033f && pip->moving);
    pinDirection(t, nlandmarks + 1 + PIP);
    assert(visitingSite(t) == PIP && goal(t)->site == PIP);
    Site where = liveSite(t, PIP);
    assert(where.x == pip->at.x && where.z == pip->at.z);
    assert(!strcmp(stationName(t, PIP), "On the move"));
}

static void dawnErrand(Game *t) {
    Save p = kettle(2 * 60, 0, 0);
    p.tracked = Q_LAMP;
    p.picked = 15;
    resume(t, p);
    assert(needsDawn(&t->p) && !onDuty(t, INNKEEPER));
    assert(goal(t)->site == INNKEEPER && strstr(hintFor(t, Q_LAMP), "Press Y"));
    assert(strstr(stationName(t, INNKEEPER), "market"));
    Site cook = liveSite(t, INNKEEPER);
    t->p.x = cook.x;
    t->p.z = cook.z + 1.2f;
    assert(nearest(t) == INNKEEPER);
    step(t, (Cmd){.hit = A});
    assert(t->page == TALK && t->dialog == INNKEEPER && strstr(t->msg, "dawn"));
    step(t, (Cmd){.hit = Y});
    assert(t->page == PLAY && t->p.sunrises == 1 && !t->p.picked);
    assert(onDuty(t, INNKEEPER) && goal(t)->site != INNKEEPER && !needsDawn(&t->p));
}

// Vico pays Ivi for the finished bottle. A traveler can always make
// their own for less at the inn, and cannot make money selling it back.
static void cordialChecks(Game *t) {
    const Deal *buy = stalls[BUY].deals;
    const Deal *brew = stalls[KITCHEN].deals + 1;
    assert(stalls[BUY].count == 5 && buy[4].item == NECTAR && buy[4].coins == -12);
    assert(brew->item == NECTAR && brew->needs[0].item == STARBLOOM &&
           brew->needs[0].count == 1 && brew->needs[1].item == COMB && brew->needs[1].count == 1);
    assert(buy[1].item == STARBLOOM && buy[2].item == COMB && buy[1].coins + buy[2].coins == -8);
    assert(stalls[SELL].deals[4].item == NECTAR && stalls[SELL].deals[4].coins == 5);

    Save p = kettle(0, 0, 0);
    p.gold = 12;
    unsigned waiting[] = {0, MET_JEMIMA, ARRIVED & ~GOODS_IN};
    for (int i = 0; i < COUNT(waiting); i++) {
        p.wheel = waiting[i];
        p.tracked = i ? Q_WHEEL : Q_BELL;
        assert(valid(&p) && stallRows(&p, BUY) == 4 && tradeProblem(&p, BUY, 4));
        resume(t, p);
        openShop(t, BUY);
        t->row = 4;
        t->save = 0;
        step(t, (Cmd){.hit = A});
        assert(t->row == 0 && !t->save && t->p.gold == 12 && !t->p.tea && !t->p.cordial);
    }

    p.wheel = ARRIVED;
    assert(valid(&p) && stallRows(&p, BUY) == 5 && !tradeProblem(&p, BUY, 4));
    for (int i = 0; i < 3; ++i) {
        Save before = p;
        if (i == 0)
            before.gold--;
        if (i == 1)
            before.cordial = 99;
        resume(t, before);
        openShop(t, BUY);
        step(t, (Cmd){.hit = UP});
        assert(t->row == 4);
        if (i == 2) {
            step(t, (Cmd){.hit = B});
            assert(t->page == PLAY);
        } else {
            assert(tradeProblem(&before, BUY, 4));
            t->save = 0;
            step(t, (Cmd){.hit = A});
            assert(t->notice && !t->save);
        }
        assert(t->p.gold == before.gold && t->p.cordial == before.cordial && t->p.wheel == ARRIVED);
    }

    resume(t, p);
    openShop(t, BUY);
    step(t, (Cmd){.hit = UP});
    step(t, (Cmd){.hit = A});
    assert(t->save && t->row == 4 && valid(&t->p));
    Save after;
    assert(writeSave(1, &t->p) && load(1, &after) == SLOT_READY);
    assert(after.cordial == 1 && !after.gold && after.wheel == ARRIVED && after.xp == p.xp);
    assert(stallRows(&after, BUY) == 5 && tradeProblem(&after, BUY, 4));
    assert(!tradeProblem(&after, SELL, 4));
    puts("PASS Jemima's delivery, one cordial, shortage, full pack and a changed stall");
}

static void atTheCounter(Game *t) {
    // In the walk up to the fruit stand the shelves fill the view.
    // The address press is still within reach but behind the player.
    Save p = kettle(45, 0, 0);
    p.x = 3.63f;
    p.z = -4.82f;
    p.yaw = atan2f(6.08f - p.x, -6.29f - p.z);
    resume(t, p);
    int view = t->opt.firstPerson;
    t->opt.firstPerson = 1;
    assert(nearest(t) != PRESS_CASE);
    faces(t, PRESS_CASE);
    t->opt.firstPerson = 0;
    t->p.yaw = p.yaw;
    assert(nearest(t) == PRESS_CASE);
    t->opt.firstPerson = 1;
    t->p.x = 4.4f;
    t->p.z = -3.6f;
    assert(nearest(t) == PRESS_CASE);

    // Between two stalls, the one in front can be a little farther.
    t->p.x = 3.3f;
    t->p.z = -6.96f;
    for (int first = 0; first < 2; ++first) {
        t->opt.firstPerson = first;
        faces(t, TRADER);
        faces(t, BUCKET_STALL);
    }
    // Marn passes the press while going to market. Reconstruct the
    // same visit with her directly behind the traveler, then turn.
    p.clock = 3793;
    p.x = 3.708f;
    p.z = -4.919f;
    p.yaw = atan2f(6.08f - p.x, -6.29f - p.z);
    resume(t, p);
    t->opt.firstPerson = 1;
    assert(!onDuty(t, INNKEEPER) && nearest(t) < 0);
    faces(t, INNKEEPER);
    t->opt.firstPerson = view;
    puts("PASS turning from the press to the market and between the two stalls");
}

static void marketBreak(Game *t) {
    // Start one tick before Vico sets off for Ivi. Hold a conversation
    // and then a transaction on the same approach. Only walking away
    // releases him. He still takes payment on the other side of town.
    Save p = kettle(8 * 60 + 43, 0, 0);
    p.x = 4.91f;
    p.z = -6.43f;
    p.gold = 18;
    p.clock--;
    resume(t, p);
    step(t, (Cmd){.hit = A});
    assert(t->page == TALK && t->dialog == TRADER);
    int now = t->p.clock;
    for (int menu = 0; menu < 2; ++menu) {
        for (int j = 0; j < 94; ++j)
            step(t, (Cmd){0});
        assert(t->p.clock == now && onDuty(t, TRADER));
        assert(liveSite(t, TRADER).x == sites[TRADER].x);
        step(t, (Cmd){.hit = A});
        assert(t->page == SHOP);
    }
    assert(t->p.tea == 1 && t->p.gold == 9);
    step(t, (Cmd){.hit = B});
    assert(t->page == PLAY);
    t->p.x = 0;
    t->p.z = 12;
    while (t->p.clock < (9 * 60 + 16) * MINUTE_TICKS) {
        passTime(&t->p, 1);
        updateNeighbors(t, false);
    }
    assert(t->folk[TRADER].activity == BRING_ONIONS && !t->folk[TRADER].moving);
    assert(strstr(stationName(t, TRADER), "Ivi"));
    Site where = liveSite(t, TRADER);
    assert(dist(where.x - sites[TRADER].x, where.z - sites[TRADER].z) > 12);
    assert(writeSave(1, &t->p) && load(1, &p) == SLOT_READY);
    p.x = where.x + 1.3f;
    p.z = where.z;
    resume(t, p);
    assert(!onDuty(t, TRADER) && nearest(t) == TRADER);
    step(t, (Cmd){.hit = A});
    assert(t->page == TALK && t->dialog == TRADER && strstr(t->msg, "onions") &&
           strstr(t->msg, "cordial"));
    step(t, (Cmd){.hit = A});
    assert(t->page == SHOP);
    step(t, (Cmd){.hit = A});
    assert(!t->p.gold && t->p.tea == 2 && t->p.wheel == p.wheel);
    step(t, (Cmd){.hit = A});
    assert(!t->p.gold && t->p.tea == 2 && valid(&t->p));
}

// Catch the first PLAY frame too. A long follow after arrival can hide
// a stale camera inherited from the previous room or a skipped flight.
static void landingViews(Game *t) {
    static const int land[] = {HALFWAY, DRIP_END, DAWDLE, TOPSY, UM, SNOW_FAIR, OSIER_TOWN};
    for (int i = 0; i < COUNT(land); i++) {
        bool spoon = land[i] != SNOW_FAIR && land[i] != OSIER_TOWN;
        for (int mode = 0; mode < (spoon ? 5 : 4); mode++) {
            init(t);
            t->page = PLAY;
            t->opt.assist = mode != 1;
            t->opt.steady = mode == 2;
            t->opt.firstPerson = mode == 3;
            Save *p = &t->p;
            if (spoon) {
                takeSpoon(t, land[i]);
                assert(potFlying(t));
                if (mode == 4) {
                    for (int k = 0; k < FLIGHT_LONG && potFlying(t); k++)
                        step(t, (Cmd){0});
                } else {
                    step(t, (Cmd){.hit = B});
                }
                assert(!potFlying(t) && t->page == PLAY && p->area == land[i] && !p->yaw);
            } else {
                bool fair = land[i] == SNOW_FAIR;
                enter(t, land[i], fair ? 11.5f : 0, fair ? 8.9f : 11.2f);
                p->yaw = PI;
                t->pitch = fair ? .05f : .20f;
                updateCamera(t, true);
            }
            const Camera *v = &t->view;
            if (mode && mode < 4) {
                assert(!v->lift && !v->rise && !v->orbit);
                if (mode == 3)
                    assert(v->z == p->z && v->x == p->x && !v->arm);
                continue;
            }
            if (land[i] == SNOW_FAIR) {
                assert(!v->rise && v->lift > .21f && v->lift < .26f);
                assert(v->orbit > .36f && v->orbit < .42f);
            } else {
                assert(v->rise > (spoon ? .16f : .53f));
                assert(!spoon || v->orbit > .55f);
            }
            float yaw = p->yaw;
            p->yaw += PI;
            updateCamera(t, true);
            assert(!v->rise && !v->orbit);
            p->yaw = yaw;
            updateCamera(t, true);
            for (int k = 0; k < 80; k++) {
                assert(v->arm > (spoon ? 3.45f : 1.55f));
                float angle = v->orbit;
                p->z += cosf(yaw) * .078f;
                updateCamera(t, false);
                assert(fabsf(v->orbit - angle) < .024f);
            }
            assert(v->arm > 4.4f && v->orbit < .01f && !v->rise);
        }
    }
    init(t);
}

// Settings from before 1.107 at 480 were nearly always just the ones the game came
// with. They move to full width, once. Anybody who asks for 480 now keeps it.
static void widths(void) {
    Settings kept = {0}, s = {.mode = 1, .guide = 1, .volume = 6, .res = 3, .running = 2}, back;
    const bool before = options(&kept, false);
    for (int k = 0; k < 4; k++) {
        s.res = k;
        assert(options(&s, true) && options(&s, true) && options(&back, false));
        assert(back.res == k && back.narrow == (k == 2) && back.volume == 6 && back.running == 2);
    }
    // Take the mark back off both generations, as an older game would have left it
    s.res = 3;
    assert(options(&s, true) && options(&s, true));
    for (int bank = 0; bank < 2; bank++) {
        char name[] = "dawn-3-0.save";
        name[7] += bank;
        uint32_t word[32];
        FILE *f = fopen(name, "rb");
        assert(f);
        int n = fread(word, 4, COUNT(word), f);
        fclose(f);
        assert(n == 17 && word[12] == 3 && word[14] == 4 && word[15] == 2); // One tag: running
        word[12] = 2;
        uint32_t sum = ~0u;
        const unsigned char *b = (const unsigned char *)word;
        for (int i = 0; i < 4 * (n - 1); i++) {
            sum ^= b[i];
            for (int j = 0; j < 8; j++)
                sum = sum >> 1 ^ ((0u - (sum & 1)) & 0xedb88320u);
        }
        word[n - 1] = ~sum;
        f = fopen(name, "wb");
        assert(f && fwrite(word, 4, n, f) == (size_t)n && !fclose(f));
    }
    assert(options(&back, false) && back.res == 3 && !back.narrow && back.volume == 6 && back.running == 2);
    back.res = 2; // On purpose this time
    assert(options(&back, true) && options(&back, false) && back.res == 2);
    if (before)
        assert(options(&kept, true));
    else // The checks after this want the game's own
        assert(!remove("dawn-3-0.save") && !remove("dawn-3-1.save"));
    puts("PASS all four widths, settings from an older game and 480 on purpose");
}

void settingChecks(void) {
    Game t;
    init(&t);
    widths();
    roundTheDesk(&t);
    landingViews(&t);
    bowlWords();
    handles(&t);
    underTheAwning(&t);
    onTheMillStep(&t);
    supperChecks(&t);
    roomForTheWings(&t);
    olderErrands(&t);
    missedRest(&t);
    dawnErrand(&t);
    cordialChecks(&t);
    atTheCounter(&t);
    marketBreak(&t);
    puts("PASS late apprentice, merchant on shift, a shop held open, crossing and exact payment");
    puts("PASS every lid word, all twenty lifts, old errands, the band, rain, full purse and both knocks");
}
