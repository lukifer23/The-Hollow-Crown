#include "charge.h"
#include "conversations.h"
#include <string.h>

enum { PIPE_HEARD = DROVE_HEARD | DROVE_REED, PIPE_MENDED = PIPE_HEARD | DROVE_PIN,
       WON_WATCH = DROVE_HEARD | DROVE_SILENT };

// Independently list all choices, including a change of mind after
// listening. No partial defeat, payment or transient movement is saved.
static const Save besideGold = {.hp = 100, .area = TOOTH_GAP, .z = DROVE_REFUGE,
                                .flags = HEARD | ARMED, .weapon = SWORD, .tracked = Q_TEETH,
                                .drove = DROVE_HEARD, .gold = 47};
static void gateRecords(void) {
    const int paths[] = {PIPE_MENDED, WON_WATCH, WON_WATCH | DROVE_REED};
    bool seen[128] = {true};
    seen[DROVE_HEARD] = seen[PIPE_HEARD] = true;
    for (int i = 0; i < COUNT(paths); i++) {
        int word = paths[i];
        seen[word] = seen[word | DROVE_OPEN] = seen[word | DROVE_OPEN | DROVE_LOWER] = true;
    }
    Save p = besideGold;
    for (int i = 0; i < COUNT(seen); i++) {
        p.drove = i;
        assert(validDrove(&p) == (seen[i] && i) && valid(&p) == (seen[i] && i));
        Save before = p;
        before.area = FIELD;
        before.tracked = Q_BELL;
        before.z = -6;
        assert(validDrove(&before) == seen[i] && valid(&before) == seen[i]);
        if (!seen[i])
            continue;
        int area = -1;
        resume(&g, before);
        const Task *star = journeysEnd(&g, Q_TEETH, &area);
        assert(g.p.area == FIELD && g.p.tracked == Q_BELL);
        if (i & DROVE_OPEN)
            assert(!star);
        else if (i) {
            assert(star && area == TOOTH_GAP);
            assert(star->site == (i & (DROVE_SILENT | DROVE_PIN) ? HERD_GATE : WIND_REED));
            assert(questStep(&g, Q_TEETH)->site == DROVE_SIGN);
            resume(&g, p);
            assert(journeysEnd(&g, Q_TEETH, &area) == star && area == TOOTH_GAP &&
                   questStep(&g, Q_TEETH)->site == star->site && g.p.area == TOOTH_GAP);
        } else
            assert(star && area == FIELD && star->site == DROVE_SIGN);
        if (!i) {
            assert(hasPage(pendingStories(&before), Q_TEETH));
            before.tracked = Q_TEETH;
            assert(!valid(&before));
            before.leads = onePage(Q_TEETH);
            assert(valid(&before) && droveTask(&before, Q_TEETH)->site == DROVE_SIGN);
            continue;
        }
        const Task *task = droveTask(&p, Q_TEETH);
        assert(completed(&p, Q_TEETH) == !!(i & DROVE_OPEN));
        if (i & DROVE_OPEN)
            assert(!task && !droveTask(&before, Q_TEETH) && !hasPage(pendingStories(&before), Q_TEETH));
        else {
            assert(task && task->site == (i & (DROVE_SILENT | DROVE_PIN) ? HERD_GATE : WIND_REED));
            assert(droveTask(&before, Q_TEETH)->site == DROVE_SIGN);
        }
    }
    p.drove = 0x80000001u;
    assert(!validDrove(&p));
}

static void pipeChecks(Game *t) {
    int solutions = 0;
    for (int k = 0; k < 256; ++k) {
        Haul h = {.mode = BEND_PIPE};
        for (int j = 0; j < 4; j++)
            h.turn[j] = (k >> (j * 2)) & 3;
        int track = breathPath(&h);
        assert(!(track & ~31));
        if (track & 16) {
            assert(track == 31 && h.turn[0] == 1 && h.turn[1] == 2 && h.turn[2] == 3 && !h.turn[3]);
            solutions++;
        }
    }
    assert(solutions == 1);
    for (int mode = 0; mode < GUIDE_CHOICES; ++mode) {
        Save p = besideGold;
        p.guideChoice = mode;
        resume(t, p);
        assert(goal(t)->site == WIND_REED);
        t->p.x = sites[WIND_REED].x;
        t->p.z = sites[WIND_REED].z;
        assert(nearest(t) == WIND_REED);
        assert(droveVisit(t, WIND_REED) && t->p.drove == PIPE_HEARD && t->save);
        t->save = 0;
        assert(!droveVisit(t, WIND_REED) && t->page == HAUL_PAGE);
        gateInput(t, A);
        gateInput(t, B | A);
        assert(t->p.drove == PIPE_HEARD && !t->save && t->page == PLAY);
        resume(t, t->p);
        assert(!droveVisit(t, WIND_REED) && !breathPath(&t->haul));
        gateInput(t, DOWN);
        for (int i = 0; i < 3; ++i)
            gateInput(t, A);
        gateInput(t, UP);
        gateInput(t, A);
        assert(breathPath(&t->haul) == 5);
        gateInput(t, RIGHT);
        gateInput(t, A);
        gateInput(t, A);
        assert(t->page == PLAY && t->save && t->p.drove == PIPE_MENDED && !t->p.xp && !t->reedWatch.sheep);
        assert(goal(t)->site == HERD_GATE && !hostile(t, WATTLE_FOE));
        resume(t, t->p);
        assert(!hostile(t, HOOK_FOE) && !hostile(t, SOWER_FOE));
        assert(droveVisit(t, WIND_REED) && t->p.drove == PIPE_MENDED);
    }
}

static void settling(Game *t) {
    const int beginnings[] = {0, FIRST_XP - 39, MAX_XP - 1, MAX_XP};
    for (int side = 0; side < 2; ++side)
        for (int n = 0; n < COUNT(beginnings); n++) {
            Save p = besideGold;
            p.drove = n & 1 ? WON_WATCH : PIPE_MENDED;
            p.z = -11.55f;
            p.xp = beginnings[n];
            p.gold = 9999;
            assert(valid(&p));
            resume(t, p);
            assert(nearest(t) == HERD_GATE && !droveVisit(t, HERD_GATE));
            gateInput(t, A);
            assert(t->haul.mode == CHECK_FLOCK);
            gateInput(t, B | A);
            assert(!t->save && t->page == PLAY && t->p.drove == p.drove && t->p.xp == p.xp);
            assert(!droveVisit(t, HERD_GATE));
            gateInput(t, side ? UP : DOWN);
            gateInput(t, A);
            gateInput(t, side ? DOWN : UP); // Changing the selection requires a fresh confirmation.
            assert(t->haul.mode == TAKE_FLOCK && (int)t->haul.row == side);
            gateInput(t, A);
            assert(!t->save && t->p.drove == p.drove);
            gateInput(t, A);
            int xp = p.xp > MAX_XP - 70 ? MAX_XP : p.xp + 70;
            assert(t->save && t->p.xp == xp && t->p.gold == p.gold && completed(&t->p, Q_TEETH));
            assert(t->p.drove == (p.drove | DROVE_OPEN | (side ? DROVE_LOWER : 0)) && valid(&t->p));
            assert(occupied(t, TOOTH_GAP, side ? -3 : 3, -10.35f, .32f));
            assert(!occupied(t, TOOTH_GAP, side ? 3 : -3, -10.35f, .32f));
            assert(t->reedWatch.sheep == FLOCK_TICKS && droveVisit(t, HERD_GATE));
            p = t->p;
            p.x = 1.2f;
            p.z = 4;
            resume(t, p);
            assert(t->p.z == p.z && t->p.x == p.x && !t->reedWatch.sheep && !hostile(t, SOWER_FOE));
            t->p.x = 0;
            t->p.z = -11.6f;
            assert(!droveVisit(t, HERD_GATE) && t->reedWatch.sheep == -2 * FLOCK_TICKS);
            for (int tick = 0; tick < 2 * FLOCK_TICKS + 5; ++tick)
                watchTick(t);
            assert(!t->save && !t->reedWatch.sheep && t->p.xp == xp && t->p.drove == p.drove);
        }
}

static void onLine(Game *t) {
    resume(t, besideGold);
    assert(frameOpponent(t) < 0 && !t->reedWatch.alerted);
    t->p.z = -7;
    t->invul = 0;
    watchTick(t);
    assert(inDanger(&t->p) && t->reedWatch.alerted && t->reedWatch.next == SOWER_FOE);
}

// Reed may notice the pipe without taking the lead or joining the
// fight. An explicit pin, independent play and a solved clue take priority.
static void nearBank(Game *t) {
    Save p = besideGold;
    p.flags |= REED;
    p.tracked = Q_LAMP;
    p.x = -2.3f;
    p.z = -12.75f;
    for (int mode = 0; mode < 5; ++mode) {
        p.guideChoice = mode == 1 ? GUIDE_EXPLORER : GUIDE_TRAVELER;
        p.drove = mode == 3 ? PIPE_HEARD : DROVE_HEARD;
        p.resting = mode == 4 ? 1 << HARE : 0;
        assert(valid(&p));
        resume(t, p);
        if (mode == 2)
            pinDirection(t, DROVE_OUT + 1);
        for (int i = 0; i < 149; i++)
            follow(t);
        const Buddy *b = t->party.pet + HARE;
        assert(b->active == (mode != 4));
        if (b->active) {
            float turn = atan2f(sites[WIND_REED].x - b->x, sites[WIND_REED].z - b->z);
            assert((fabsf(remainderf(b->yaw - turn, 2 * PI)) < .06f) == (mode == 0));
            Point here = {b->x, b->z};
            assert(here.z < -11.5f);
            t->p.z = -5;
            for (int j = 0; j < 120; ++j)
                follow(t);
            assert(b->active && b->x == here.x && b->z == here.z && !b->speed);
        }
        assert(t->p.drove == p.drove && t->p.tracked == Q_LAMP && t->p.gold == p.gold);
    }
    for (int side = 0; side < 2; ++side) {
        Save p = besideGold;
        p.area = FIELD;
        p.x = p.z = 0;
        p.flags |= REED;
        p.drove = side ? PIPE_MENDED : WON_WATCH;
        resume(t, p);
        assert(strstr(liveSite(t, DROVE_SIGN).name, "Swing"));
        p.drove |= DROVE_OPEN | (side ? DROVE_LOWER : 0);
        assert(valid(&p));
        resume(t, p);
        assert(strstr(liveSite(t, DROVE_SIGN).name, side ? "spring" : "ridge"));
        const char *speech = droveAsk(t, SHEPHERD);
        assert(speech && strstr(speech, side ? "reflection" : "tail"));
        t->p.tracked = Q_LAMP;
        assert(!droveAsk(t, SHEPHERD));
    }
    puts("PASS Reed at the pipes, independent play, pin, return, waiting and a closed gate");
}

// Re-entering from the opposite row put the two guards on crossing
// lines. Both used to step into each other and stop for the whole pass.
static void shoulderToShoulder(Game *t) {
    for (int side = -1; side <= 1; side += 2) {
        onLine(t);
        Enemy *w = t->enemy + WATTLE_FOE, *h = t->enemy + HOOK_FOE;
        w->x = side * .59f;
        w->z = -.53f;
        h->x = side * 1.69f;
        h->z = -.18f;
        t->reedWatch.turn = side > 0;
        t->reedWatch.rustle = side * 120;
        t->enemy[SOWER_FOE].wind = PASS_REST;
        float gap = species[WATTLE].radius + species[BILLHOOK].radius;
        for (int i = 0; i < PASS_REST; i++) {
            advanceWatch(t, WATTLE_FOE);
            advanceWatch(t, HOOK_FOE);
            assert(dist(w->x - h->x, w->z - h->z) >= gap);
        }
        assert(w->x * side > 1.4f && h->x * side < -1.2f && !screened(t, SOWER_FOE));
    }
}

static void shieldTests(Game *t) {
    onLine(t);
    assert(watchShield(t) && screened(t, SOWER_FOE) && screened(t, WATTLE_FOE));
    int hp = t->enemy[SOWER_FOE].hp;
    strike(t, SOWER_FOE, BOW, 31);
    assert(t->enemy[SOWER_FOE].hp == hp);
    t->p.x = 6;
    assert(!screened(t, SOWER_FOE));
    strike(t, SOWER_FOE, BOW, 31);
    assert(t->enemy[SOWER_FOE].hp < hp);
    onLine(t);
    assert(watchBlow(t, WATTLE_FOE, SWORD, 30) == 5);
    assert(watchBlow(t, WATTLE_FOE, MAUL, 30) == 30 && !watchShield(t) && t->enemy[WATTLE_FOE].stun);
    assert(!screened(t, SOWER_FOE));
    t->reedWatch.breath = 18;
    assert(watchBlow(t, SOWER_FOE, STAFF, 23) == 23 && t->enemy[SOWER_FOE].stun &&
           t->reedWatch.next == HOOK_FOE && t->reedWatch.breath > 34);
    // A blow outside the handoff does damage but doesn't steal a turn.
    assert(watchBlow(t, HOOK_FOE, SWORD, 11) == 11 && !t->enemy[HOOK_FOE].stun);
    t->p.z = DROVE_LINE;
    hp = t->enemy[HOOK_FOE].hp;
    strike(t, HOOK_FOE, BOW, 100);
    assert(t->enemy[HOOK_FOE].hp == hp && !canChill(t, HOOK_FOE));
}

static void feint(Game *t) {
    for (int side = -1; side <= 1; side += 2) {
        onLine(t);
        Watch *w = &t->reedWatch;
        w->turn = side < 0;
        assert(hookBend(t) == 0 && !w->rustle);
        t->enemy[SOWER_FOE].wind = 15;
        assert(hookBend(t) == side);
        t->enemy[HOOK_FOE].stun = 7;
        assert(!hookBend(t));
        t->enemy[HOOK_FOE].stun = t->enemy[SOWER_FOE].wind = 0;
        t->p.z = BARLEY_Z;
        t->moving = true;
        t->p.x = side * (BARLEY_X + BARLEY_RADIUS + .02f);
        watchTick(t);
        assert(!w->rustle);
        t->p.x = side * BARLEY_X;
        watchTick(t);
        assert(w->rustle == side * RUSTLE_TICKS && t->sound == RUSTLE);
        // Slip back into the lane. The shield has to move before a
        // straight shot works, and Wattle can't be in two places.
        t->p.x = 0, t->p.z = -7;
        assert(screened(t, SOWER_FOE));
        for (int i = 0; i < 57; i++) {
            watchTick(t);
            advanceWatch(t, WATTLE_FOE);
        }
        assert(watchShield(t) && side * t->enemy[WATTLE_FOE].x > 1.5f && !screened(t, SOWER_FOE));
        int hp = t->enemy[SOWER_FOE].hp;
        strike(t, SOWER_FOE, BOW, 31);
        assert(t->enemy[SOWER_FOE].hp < hp && t->enemy[SOWER_FOE].stun && w->next == HOOK_FOE);
        t->p.x = side * BARLEY_X, t->p.z = BARLEY_Z;
        for (int k = 0; k < RUSTLE_TICKS * 2; k++)
            watchTick(t);
        assert(!w->rustle && w->trodden);
        t->p.z = DROVE_LINE;
        watchTick(t);
        assert(!w->alerted && !w->trodden);
        onLine(t);
        t->p.x = side * BARLEY_X, t->p.z = BARLEY_Z, t->moving = true;
        watchTick(t);
        assert(w->rustle);
        t->p.z = DROVE_REFUGE;
        watchTick(t);
        assert(!w->rustle && !hookBend(t) && !w->trodden);
    }
    puts("PASS barley both ways, a moving shield, a clear shot, one rustle and a quiet retreat");
}

static void spells(Game *t) {
    onLine(t);
    t->p.z = -3.04f;
    t->p.frost = FROST_KNOWN;
    assert(askFrost(t, (Cmd){.held = L, .hit = A}));
    frostSpell(t);
    assert(t->enemy[WATTLE_FOE].chill && !watchShield(t) && !screened(t, SOWER_FOE));
    assert(t->mana == 100 - frostCost(&t->p));
    onLine(t);
    t->p.z = -2.5f;
    t->p.deep = KNOWS_GLOW;
    t->reedWatch.calling = true;
    t->enemy[SOWER_FOE].wind = 16;
    Cmd c = {.held = L, .hit = Y};
    assert(askGlow(t, &c) && t->fight.askGlow);
    glowSpell(t);
    watchTick(t);
    assert(!t->enemy[SOWER_FOE].wind && t->enemy[SOWER_FOE].stun &&
           !t->reedWatch.calling && t->reedWatch.next == HOOK_FOE);
    onLine(t);
    t->p.school = BED_LESSON | ROOT_REACH;
    t->p.x = 4.1f;
    t->p.z = 1;
    t->reedWatch.next = HOOK_FOE;
    t->reedWatch.calling = true;
    t->enemy[HOOK_FOE].wind = 7;
    castGrowing(t);
    watchTick(t);
    assert(t->mana == 100 - ROOT_COST && t->enemy[HOOK_FOE].stun && !t->enemy[HOOK_FOE].wind);
    assert(t->reedWatch.next == WATTLE_FOE);
    castGrowing(t);
    assert(t->mana == 100 - ROOT_COST);
}

// Run each survivor set with the ordinary controller at both timings.
// Count commitments, not just damage. The gold line cancels every tell.
static void turns(Game *t) {
    for (int mode = 0; mode < 2; ++mode) {
        t->opt.mode = mode;
        for (int subset = 1; subset < 8; ++subset) {
            onLine(t);
            t->invul = 4000;
            for (int j = 0; j < 3; ++j)
                if (!(subset & (1 << j)))
                    t->enemy[WATTLE_FOE + j].hp = 0;
            int seen = 0, commitments = 0;
            for (int tick = 0; tick < 1050; ++tick) {
                step(t, (Cmd){0});
                int active = 0;
                for (int j = 0; j < 3; ++j) {
                    int n = WATTLE_FOE + j;
                    const Enemy *e = t->enemy + n;
                    assert(e->z >= DROVE_LINE + species[encounters[n].kind].radius - .001f);
                    assert(!solid(TOOTH_GAP, e->x, e->z, species[encounters[n].kind].radius));
                    if (e->wind) {
                        ++active;
                        assert(t->reedWatch.calling && t->reedWatch.next == n && hostile(t, n));
                        if (e->wind == e->windLength) {
                            ++commitments;
                            seen |= 1 << j;
                            assert(e->wind == species[encounters[n].kind].windup + (mode ? 0 : 22));
                        }
                    }
                }
                assert(active <= 1 && t->fight.searches <= 1);
                assert(t->page == PLAY && t->p.hp == 100);
            }
            if (seen != subset || commitments < 2)
                fprintf(stderr, "Watch %d mode %d, warned by %d, %d turns\n", subset, mode, seen, commitments);
            assert(seen == subset && commitments >= 2);
            t->p.z = DROVE_LINE;
            step(t, (Cmd){0});
            assert(!t->reedWatch.alerted && !t->reedWatch.calling && frameOpponent(t) < 0);
            for (int n = WATTLE_FOE; n < WATCH_END; n++)
                assert(!t->enemy[n].wind && !t->enemy[n].memory);
        }
    }
}

static void aimedLane(Game *t) {
    onLine(t);
    t->enemy[WATTLE_FOE].hp = t->enemy[HOOK_FOE].hp = 0;
    t->reedWatch.breath = 0;
    advanceEnemy(t, SOWER_FOE);
    assert(t->enemy[SOWER_FOE].wind);
}

static void arrows(Game *t) {
    for (int n = 0; n < 5; n++) {
        aimedLane(t);
        Enemy *e = t->enemy + SOWER_FOE;
        e->wind = 1;
        if (n == 1)
            t->p.x = LANE_HALF_WIDTH + .04f;
        if (n == 2)
            t->dodge = 4;
        if (n == 3) {
            // The shot starts in an open lane. Moving behind the gate
            // stone before release must block a hit on that same line.
            t->p.x = e->x = DROVE_STONE_X;
            assert(!clear(TOOTH_GAP, e->x, e->z, t->p.x, t->p.z));
        }
        if (n == 4)
            t->p.z = DROVE_LINE;
        advanceEnemy(t, SOWER_FOE);
        assert(!e->wind && ((t->p.hp < 100) == !n));
    }
    // No new warning while the only shooter is behind the lens.
    onLine(t);
    t->reedWatch.breath = 0;
    t->p.yaw = PI;
    advanceEnemy(t, SOWER_FOE);
    assert(!t->enemy[SOWER_FOE].wind);
    // A knock from the far side must not push an active foe into safety.
    Enemy *hook = t->enemy + HOOK_FOE;
    hook->x = 2.7f;
    hook->z = DROVE_LINE + .51f;
    hook->stagger = 10;
    hook->shove = (Point){0, -1.3f};
    advanceEnemy(t, HOOK_FOE);
    assert(!hook->stagger && hook->z >= DROVE_LINE + .46f);
}

static void interrupted(Game *t) {
    aimedLane(t);
    int wind = t->enemy[SOWER_FOE].wind;
    controllerAway(t);
    controllerAway(t);
    assert(t->page == PAUSE);
    for (int n = 0; n < 90; ++n)
        step(t, (Cmd){0});
    assert(t->enemy[SOWER_FOE].wind == wind && t->p.hp == 100);
    step(t, (Cmd){.hit = B});
    assert(t->page == PLAY);
    t->p.x = encounters[WATTLE_FOE].x;
    t->p.z = encounters[WATTLE_FOE].z;
    assert(valid(&t->p));
    resume(t, t->p);
    assert(t->p.z == DROVE_REFUGE && t->p.x == 0 && t->invul && t->p.hp == 100);
    assert(hostile(t, WATTLE_FOE) && !t->enemy[SOWER_FOE].wind && !t->reedWatch.alerted);
    assert(t->p.drove == DROVE_HEARD && t->p.gold == besideGold.gold);
    aimedLane(t);
    t->p.hp = 1;
    t->enemy[SOWER_FOE].wind = 1;
    step(t, (Cmd){0});
    assert(t->p.hp == 100 && t->p.z == DROVE_REFUGE && t->p.gold == besideGold.gold);
    assert(t->p.weapon == SWORD && !t->p.xp && t->p.drove == DROVE_HEARD && !inDanger(&t->p));
    assert(!t->reedWatch.calling && !t->reedWatch.alerted && hostile(t, HOOK_FOE));
}

static void quietWatch(Game *t) {
    for (int witness = 0; witness < 2; ++witness)
        for (int first = 0; first < 3; ++first) {
            onLine(t);
            if (witness)
                t->p.drove |= DROVE_REED;
            t->p.z = 6; // Approach the backs of the machines.
            t->save = 0;
            for (int k = 0; k < 3; k++) {
                int id = WATTLE_FOE + (first + k) % 3;
                strike(t, id, MAUL, 400);
                assert(!hostile(t, id) && !t->p.xp && !completed(&t->p, Q_TEETH));
                assert(!!(t->p.drove & DROVE_SILENT) == (k == 2));
            }
            assert(t->save && valid(&t->p) && t->p.gold == besideGold.gold);
            resume(t, t->p);
            assert(!hostile(t, SOWER_FOE) && t->p.z == 6 && goal(t)->site == HERD_GATE);
            assert(!visibleSite(t, 0, DROVE_LINE + .02f, HERD_GATE) &&
                   visibleSite(t, 0, DROVE_LINE, HERD_GATE));
            enter(t, FIELD, -24.27f, 15.07f);
            assert(goal(t)->site == DROVE_SIGN);
            assert(!droveVisit(t, DROVE_SIGN) && t->p.area == TOOTH_GAP);
            assert(!hostile(t, WATTLE_FOE) && !hostile(t, HOOK_FOE) && t->p.z < DROVE_LINE);
        }
}

void watchChecks(void) {
    static Game t;
    gateRecords();
    pipeChecks(&t);
    settling(&t);
    shieldTests(&t);
    feint(&t);
    shoulderToShoulder(&t);
    nearBank(&t);
    spells(&t);
    turns(&t);
    arrows(&t);
    interrupted(&t);
    quietWatch(&t);
    puts("PASS two paths, one gate, four elbows, three spells, the brass handoff and eleven sheep");
}
