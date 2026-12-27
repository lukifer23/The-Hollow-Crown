#include "conversations.h"
#include "folio.h"
#include "pilot.h"
#include <stdlib.h>
#include <string.h>

// "What shall I do next?" is never allowed to shrug. Wherever anybody is and
// however far they've got, there are five ideas, and every one leads somewhere.
Save beenEverywhere(void);

static void leads(const Save *from, int tab, int turn, int at) {
    resume(&g, *from);
    press(WONDER);
    assert(g.page == WHAT_NEXT && g.next.tab == NEXT_IDEAS);
    for (int i = 0; i < tab; i++)
        press(R);
    for (int i = 0; i < turn; i++)
        press(X);
    for (int i = 0; i < at; i++)
        press(DOWN);
    assert(g.next.tab == tab && g.next.at == at);
    Idea it = g.next.list[at];
    const char *title = ideaTitle(&g, it), *words = ideaWords(&g, it);
    assert(title && *title && words && *words);
    bool away = it.kind == IDEA_PERSON && !folkAbout(&g.p, it.id);
    press(A);
    if (away) { // It says so, and stays on the page
        assert(g.page == WHAT_NEXT && g.notice);
        return;
    }
    Point to;
    const Task *t = goal(&g);
    if (g.page != PLAY || !t || !*t->goal || !(destination(&g, &to) || (unsigned)t->site < SITES) || !g.next.lights) {
        fprintf(stderr, "\"%s\" goes nowhere from %s: page %d pin %d site %d %s\n", title, places[from->area].name, g.page, g.pin, t ? t->site : -9, t ? t->goal : "");
        abort();
    }
}
static void ideasFrom(const Save *p) {
    Idea list[IDEAS_SHOWN];
    resume(&g, *p);
    for (int turn = 0; turn < 12; turn++) {
        int n = whatNext(&g, turn, list), gentle = 0;
        assert(n == IDEAS_SHOWN);
        for (int i = 0; i < n; i++) {
            gentle += list[i].kind == IDEA_ERRAND;
            assert(list[i].kind != IDEA_SIDE || sideOpen(&g.p, list[i].id));
            assert(list[i].kind != IDEA_PLACE || !farStops[list[i].id].danger); // Nobody's sent past a red sign to look round
            for (int j = 0; j < i; j++)
                assert(list[i].kind != list[j].kind || list[i].id != list[j].id);
        }
        assert(gentle); // There's always something quiet at the bottom
    }
}
// Door after door, by the needle alone, until it's pointing at the very thing.
// One of these used to stop at the cottage gate.
static void allTheWay(int site) {
    static Game walk;
    resume(&g, beenEverywhere());
    followSpot(&g, site);
    walk = g;
    int want = liveSite(&g, site).area;
    for (int doors = 0;; doors++) {
        const Task *t = goal(&walk);
        if (t && t->site == site && walk.p.area == want)
            return;
        if (t && t->site == BEACH_SHELL && doors < 24) { // The tide first
            walk.p.coast ^= SEA_OUT;
            continue;
        }
        int next = t && (unsigned)t->site < SITES && sites[t->site].area == walk.p.area ? potToward(t->site, want) >= 0 ? potToward(t->site, want) : leadsTo(t->site) : -1;
        if (next < 0 || doors > 24) {
            fprintf(stderr, "Lost on the way to \"%s\", in %s: %s\n", sites[site].name, places[walk.p.area].name, t ? t->goal : "");
            abort();
        }
        walk.p.area = next;
    }
}
static void everybodysReachable(void) {
    int n = 0;
    for (int k = 0; k < FOLK_PAGES; k++) {
        int site = everybody[k].site;
        Save p = beenEverywhere();
        if (!folkAbout(&p, k))
            continue; // Not today. The page says so
        if (actorIndex(site) >= 0 && !routed(sites[site].area) && sites[site].area != HOME && sites[site].area != INN)
            continue; // Down in the old rooms. A story knows the way
        allTheWay(site), n++;
    }
    resume(&g, beenEverywhere());
    for (int k = 0; k < ERRANDS; k++)
        if (errandSite(&g, k) >= 0)
            allTheWay(errandSite(&g, k)), n++, resume(&g, beenEverywhere());
    for (int k = 0; k < SIDE_NOTICES; k++) {
        int site = sideSite(&g.p, k);
        if (site >= 0)
            allTheWay(site), n++, resume(&g, beenEverywhere());
    }
    printf("PASS %d people and places, door by door\n", n);
}
// If it's up on the notice board, asking often enough finds it.
static void everySideComesUp(const Save *p) {
    uint64_t seen = 0, up = 0;
    Idea list[IDEAS_SHOWN];
    resume(&g, *p);
    for (int k = 0; k < SIDE_NOTICES; k++)
        up |= (uint64_t)sideOpen(&g.p, k) << k;
    for (int turn = 0; turn < 2 * SIDE_NOTICES; turn++)
        for (int i = 0, n = whatNext(&g, turn, list); i < n; i++)
            seen |= list[i].kind == IDEA_SIDE ? (uint64_t)1 << list[i].id : 0;
    assert(seen == up);
}
static void everyIdeaLeads(void) {
    Save fresh = {.hp = 100, .z = -27, .tea = 2}, bell = fresh, far = beenEverywhere();
    bell.flags = ARMED | BOSS | HATCH | PAID | DEED;
    bell.puzzle = 3, bell.weapon = SWORD;
    assert(valid(&bell) && valid(&far));
    const Save *from[] = {&fresh, &bell, &far};
    int tried = 0;
    for (int s = 0; s < COUNT(from); s++) {
        ideasFrom(from[s]);
        everySideComesUp(from[s]);
        for (int turn = 0; turn < 6; turn++)
            for (int at = 0; at < IDEAS_SHOWN; at++, tried++)
                leads(from[s], NEXT_IDEAS, turn, at);
        for (int tab = NEXT_WHERE; tab < NEXT_TABS; tab++) {
            resume(&g, *from[s]);
            press(WONDER);
            for (int i = 0; i < tab; i++)
                press(R);
            int n = g.next.count;
            assert(tab == NEXT_WHO || n >= 5); // Fishing, cooking, Vico, Talla and a bell, from the first morning
            for (int at = 0; at < n; at++, tried++)
                leads(from[s], tab, 0, at);
        }
    }
    // And from every place in the world.
    for (int i = 0; i < FAR_STOPS; i++) {
        Save there = far;
        const Site *b = sites + bellSite(i);
        there.area = b->area, there.x = b->x, there.z = b->z;
        if (!valid(&there))
            continue;
        ideasFrom(&there);
        for (int at = 0; at < IDEAS_SHOWN; at++, tried++)
            leads(&there, NEXT_IDEAS, i % 5, at);
    }
    printf("PASS %d ideas, and every one of them leads somewhere\n", tried);
}
static void byNames(void) {
    Save far = beenEverywhere();
    for (int i = 0; i < FOLK_WORDS; i++)
        far.folkMet[i] = i < FOLK_PAGES / 32 ? ~0u : i == FOLK_PAGES / 32 ? (1u << FOLK_PAGES % 32) - 1 : 0;
    assert(valid(&far));
    resume(&g, far);
    press(WONDER), press(L);
    assert(g.next.tab == NEXT_WHO && g.next.count == FOLK_PAGES);
    for (int i = 1; i < g.next.count; i++)
        assert(strcmp(folio[LEAF_FOLK + g.next.list[i - 1].id].name, folio[LEAF_FOLK + g.next.list[i].id].name) <= 0);
    press(LEFT);
    assert(g.next.at / IDEAS_SHOWN == (FOLK_PAGES - 1) / IDEAS_SHOWN);
    press(B);
    assert(g.page == PLAY);
    printf("PASS everybody's on the list, in order\n");
}
// The same three ways in, and the way back out of each.
static void waysIn(void) {
    Save p = beenEverywhere();
    resume(&g, p);
    press(START), press(DOWN), press(A);
    assert(g.page == WHAT_NEXT);
    press(B);
    assert(g.page == PAUSE && g.row == 1);
    press(WONDER);
    assert(g.page == WHAT_NEXT);
    press(WONDER);
    assert(g.page == PLAY);
    // It's only a page. Looking at it changes nothing at all.
    Save before = safeProfile(&g);
    press(WONDER), press(X), press(R), press(DOWN), press(R), press(B);
    Save after = safeProfile(&g);
    before.clock = after.clock;
    memcpy(before.travels, after.travels, sizeof before.travels);
    assert(g.page == PLAY && !memcmp(&before, &after, sizeof before));
}
static float gone(int running, unsigned held, bool tap) {
    Save p = {.hp = 100, .z = -27, .tea = 2};
    resume(&g, p);
    g.opt.running = running;
    Point at = {g.p.x, g.p.z};
    for (int i = 0; i < 60; i++)
        cmd((Cmd){.z = 1, .held = held, .hit = !i && tap ? SPRINT : 0});
    g.opt.running = 0;
    return dist(g.p.x - at.x, g.p.z - at.z);
}
static void smallHands(void) {
    float walk = gone(RUN_HELD, 0, false), run = gone(RUN_HELD, SPRINT, true);
    assert(run > walk * 1.4f);
    assert(gone(RUN_PRESSED, 0, false) == walk && gone(RUN_PRESSED, 0, true) > walk * 1.4f);
    assert(gone(RUN_ALWAYS, 0, false) > walk * 1.4f && gone(RUN_ALWAYS, SPRINT, true) == walk);
    // Push to one side, and the camera comes round behind you. Let go, and it stays.
    for (int follow = 0; follow < 2; follow++) {
        Save p = {.hp = 100, .z = -27, .tea = 2};
        resume(&g, p);
        g.opt.follow = follow;
        float yaw = g.p.yaw;
        for (int i = 0; i < 50; i++)
            cmd((Cmd){.x = 1});
        float turned = fabsf(remainderf(g.p.yaw - yaw, 2 * PI));
        assert(follow ? turned > .5f : turned == 0);
        yaw = g.p.yaw;
        for (int i = 0; i < 50; i++)
            cmd((Cmd){0});
        assert(g.p.yaw == yaw);
        for (int i = 0; i < 30; i++) // A hand on the other stick always wins
            cmd((Cmd){.x = 1, .turn = -1});
        assert(remainderf(g.p.yaw - yaw, 2 * PI) < 0);
        g.opt.follow = 0;
    }
    // All of it's in the settings, and still there tomorrow.
    Save p = {.hp = 100, .z = -27, .tea = 2};
    Settings was = g.opt, back;
    resume(&g, p);
    g.opt.guide = 1, g.opt.trail = 0;
    press(START);
    for (int i = 0; i < 4; i++)
        press(DOWN);
    press(A);
    assert(g.page == OPTIONS);
    press(DOWN), press(RIGHT);
    assert(g.opt.guide && g.opt.trail);
    press(RIGHT);
    assert(!g.opt.guide && !g.opt.trail);
    press(LEFT);
    press(UP), press(UP);
    assert(g.row == 14);
    press(A);
    press(UP), press(LEFT);
    assert(g.opt.follow && g.opt.running == RUN_ALWAYS);
    press(B);
    assert(g.page == PAUSE && options(&back, false) && back.follow && back.running == RUN_ALWAYS && back.trail && back.guide);
    g.opt = was;
    assert(options(&g.opt, true));
    printf("PASS running and turning with one thumb\n");
}
static void lightsShow(void) {
    Save p = {.hp = 100, .z = -27, .tea = 2};
    Point at[9], turn;
    float far;
    resume(&g, p);
    g.opt.guide = 1;
    assert(guideTurn(&g, &turn, &far) && !wayLights(&g, at, 9)); // Not until you ask
    press(WONDER), press(A);
    cmd((Cmd){0});
    assert(guideTurn(&g, &turn, &far) && g.guide.found);
    int n = wayLights(&g, at, 9);
    assert(n > 3);
    for (int i = 0; i < n; i++) // All of them on ground you could stand on
        assert(!solid(g.p.area, at[i].x, at[i].z, .2f));
    for (int i = 0; i < LIGHTS_FOR; i++)
        cmd((Cmd){0});
    assert(!wayLights(&g, at, 9));
    g.opt.trail = 1;
    assert(wayLights(&g, at, 9) > 3);
    g.opt.trail = 0;
    printf("PASS lights on the ground, when you ask and not before\n");
}
void whatNextChecks(void) {
    everyIdeaLeads();
    everybodysReachable();
    byNames();
    waysIn();
    smallHands();
    lightsShow();
}
// Nothing to go on but one button.
static void pick(int kind, int id) {
    for (int i = 0; i < g.next.count && !(g.next.list[g.next.at].kind == kind && g.next.list[g.next.at].id == id); i++)
        press(DOWN);
    assert(g.next.list[g.next.at].kind == kind && g.next.list[g.next.at].id == id);
}
void whatNowWalk(void) {
    assert(completed(&g.p, Q_BELL) && g.p.area == HOME);
    press(WONDER);
    assert(g.page == WHAT_NEXT);
    pauseSteps(4);
    mark("whatNext");
    press(X), pauseSteps(4);
    mark("moreIdeas");
    press(R);
    pick(IDEA_ERRAND, ERRAND_BELL);
    pauseSteps(4);
    mark("whereCanI");
    press(A);
    assert(g.page == PLAY && spotPin(&g) == WAYBELL + MAP_VALE && goal(&g)->site == LEAVE);
    pauseSteps(30);
    mark("lightsIndoors");
    go(0, -2.4f);
    use(LEAVE);
    assert(g.p.area == FIELD && goal(&g)->site == WAYBELL + MAP_VALE);
    pauseSteps(200); // Let the letter have its say
    Point turn, lit[9];
    float far;
    assert(guideTurn(&g, &turn, &far));
    assert(wayLights(&g, lit, 9) > 5);
    strollTo(WAYBELL + MAP_VALE);
    assert(!g.pin);
    press(WONDER), press(L);
    int talla = -1;
    for (int k = 0; k < FOLK_PAGES; k++)
        talla = everybody[k].site == SMITH ? k : talla;
    assert(folkMet(&g.p, talla));
    pick(IDEA_PERSON, talla);
    pauseSteps(4);
    mark("wheresTalla");
    press(A);
    assert(spotPin(&g) == SMITH);
    Cmd stroll = {.z = .8f};
    for (int i = 0; i < 26; i++)
        cmd(stroll);
    mark("followTheLights");
    strollTo(SMITH);
    mark("foundHer");
    assert(g.target == SMITH && goal(&g)->site == SMITH);
    press(A);
    assert(g.page != PLAY && !g.pin && !g.arrived);
    for (int i = 0; i < 4 && g.page != PLAY; i++)
        press(B);
    press(WONDER), press(R);
    pick(IDEA_ERRAND, ERRAND_FISH);
    press(A);
    pauseSteps(170); // Until the words have gone
    mark("lightsToTheRiver");
    press(START);
    for (int i = 0; i < 4; i++)
        press(DOWN);
    press(A), press(DOWN), press(RIGHT);
    assert(g.page == OPTIONS && g.opt.trail);
    pauseSteps(3);
    mark("smallHands");
    press(LEFT), press(B);
    assert(g.page == PAUSE);
    for (int i = 0; i < 3; i++)
        press(UP);
    pauseSteps(3);
    mark("pauseMenu");
    press(DOWN), press(DOWN), press(A); // Save now
    assert(g.saved);
    press(B);
    assert(g.page == PLAY && valid(&g.p));
}
