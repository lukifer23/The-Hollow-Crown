#include "pilot.h"

// A complete record produced by First Light 0.28's unmodified Kestrel
// controller trace in a disposable directory. The Python harness also
// checks the raw, original file and starts a second process for return.
static void preExpansion(const Save *p) {
    assert(p->flags == 0x80a && p->gold == 27 && p->hp == 100);
    assert(p->weapon == SWORD && improved(p, SWORD) && p->blades == 8);
    assert(p->style == 1 && p->coat == 1 && p->tea == 2 && p->crafting == 5);
    assert((p->discoveries & 32931) == 32931 && p->fallsSites == 129 && p->rootSites == 71);
    assert(p->wick && p->windows == 15 && p->lanterns == 15 && p->secondFire);
}

void returnWalk(bool continued) {
    init(&g);
    assert(g.slotState[0] == SLOT_READY);
    cmd((Cmd){.hit = A, .held = A});
    assert(g.page == PLAY && g.p.area == FIELD);
    preExpansion(&g.p);
    if (continued) {
        assert(g.p.placesRead == (1 << FIRST_STONE) && g.p.exploration >= 70 && g.p.xp == 123);
        assert(nearbyPlace(&g) == FIRST_STONE);
        int exp = g.p.exploration;
        inspectMark(FIRST_STONE, NULL);
        assert(g.p.xp == 123 && g.p.exploration == exp);
        go(8, -42);
        go(0, -36);
        go(0, -27);
        preExpansion(&g.p);
        return;
    }
    assert(!g.p.placesRead && g.p.exploration == 67 && g.p.xp == 120 && g.p.clock == 6312);
    assert(g.p.tracked == 13 && dist(g.p.x - 2.744f, g.p.z - 41.692f) < .001f);
    go(0, 35);
    go(0, 28);
    go(0, 12);
    go(0, -27);
    go(0, -36);
    go(8, -42);
    go(21, -48);
    inspectMark(FIRST_STONE, NULL);
    preExpansion(&g.p);
    assert(g.p.placesRead == (1 << FIRST_STONE) && g.p.xp == 123);
    press(START);
    press(UP);
    press(A);
    assert(g.page == TITLE);
}

// 0.31 after the seven-stop Long Road circuit. Resume the same traveler
// twice across the file upgrade and look up Pip away from the loom.
void fromLongRoad(bool after) {
    init(&g);
    assert(g.slotState[0] == SLOT_READY);
    cmd((Cmd){.hit = A, .held = A});
    const Save *p = &g.p;
    assert(g.page == PLAY && p->area == FIELD && p->clock == 17078 && !p->sunrises);
    assert(p->placesRead == 367 && p->coat == 5 && p->xp == 21 && p->exploration == 21);
    assert(dist(p->x, p->z + 27) < .1f && g.folk[PIP].away);
    if (after) {
        go(0, -36);
        go(8, -42);
        go(15.8f, -45);
        use(PIP);
        assert(p->placesRead == 367 && p->xp == 21);
    } else {
        press(START);
        press(UP);
        press(A);
        assert(g.page == TITLE);
    }
}
