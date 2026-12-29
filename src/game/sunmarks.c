#include "game.h"

const Inscription marks[SKILL_COUNT] = {
    [BLADES] = {SLIP_EDGE, "Slipcut",
                "Dodge with B. Press X as you land to lunge forward with a rising cut.",
                "Equip Sunsteel. Face your target before landing."},
    [ARCHERY] = {AMBER_EYE, "Amber Eye",
                 "Arrows deal 12 more damage from 5 meters away or farther.",
                 "Try a shot from outside the Captain's gold ring."},
    [SORCERY] = {HEARTHFIRE, "Hearthfire", "Hold L1, then tap R1 to heal 30 health for 32 mana.",
                 "Take cover first. You lower your guard to cast."},
    [DEFENSE] = {BELL_WARD, "Bell Ward",
                 "A perfect guard restores 20 mana and rings out to stop nearby shots.",
                 "Raise your shield just as the gold bar fills."},
    [EXPLORING] = {UPDRAFT, "Updraft",
                   "Outdoors on foot, jump with Y. Tap Y in midair for a second leap.",
                   "Try it at the very top of your first jump."},
    [CRAFT] = {POCKET_STOVE, "Pocket Stove",
               "Open your pack and press Y for Supplies. Press Y again to cook.",
               "Cook outdoors on foot, away from danger."}};

int markSkill(int id) {
    for (int i = 0; i < SKILL_COUNT; i++)
        if (marks[i].id == id)
            return i;
    return -1;
}

bool validMarks(const Save *p) {
    if (p->sunMark && (p->sunMark == p->moonMark || !rank(p, markSkill(p->sunMark))))
        return false;
    return !p->moonMark || rank(p, markSkill(p->moonMark)) > 0;
}

void browseMarks(Game *g, Cmd c) {
    Save *p = &g->p;
    unsigned h = c.hit;
    if ((g->markLesson && (h & B)) || ((h & Y) && !(h & (B | SELECT | START)))) {
        g->markLesson = !g->markLesson;
        g->notice = 0;
        return;
    }
    if (h & (B | SELECT | START)) {
        g->page = h & B ? BOOK : PLAY;
        g->markLesson = false;
        g->notice = 0;
        return;
    }
    if (!g->markLesson && (h & X)) {
        visitBench(g, BENCH_ROLL);
        return;
    }
    int d = !!(h & (R | RIGHT)) - !!(h & (L | LEFT));
    if (d) {
        g->row = (g->row + d + SKILL_COUNT) % SKILL_COUNT;
        if (bears(p, marks[g->row].id))
            g->markSlot = p->moonMark == marks[g->row].id;
        else if (!p->sunMark || !p->moonMark)
            g->markSlot = p->sunMark != 0;
        g->notice = 0;
        return;
    }
    if (g->markLesson)
        return; // Looking through the lessons never replaces a mark.
    if (h & (UP | DOWN)) {
        g->markSlot ^= 1;
        g->notice = 0;
    } else if (h & A) {
        if (!rank(p, g->row)) {
            note(g, "Reach rank 1 to wear this mark");
            return;
        }
        int *chosen = g->markSlot ? &p->moonMark : &p->sunMark;
        int *other = g->markSlot ? &p->sunMark : &p->moonMark;
        int id = marks[g->row].id;
        bool remove = *chosen == id;
        if (*other == id)
            *other = *chosen;
        *chosen = remove ? 0 : id;
        note(g, remove ? "Mark removed" : "Mark equipped");
        g->sound = remove ? UI : CHIME;
        g->save = 1;
    }
}
