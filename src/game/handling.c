#include "game.h"

static int nextTool(const Game *g, Cmd c) {
    if (g->attack)
        return g->attackId;
    const Handling *h = &g->fight.hand;
    if (g->shield || g->dodge || (c.hit & (LEFT | RIGHT | X)) || !g->cool)
        return g->p.weapon;
    // Keep a held quick action in hand through its cooldown. The pack
    // selection remains unchanged when the player lets go.
    int quick = c.held & R ? STAFF : c.held & SHOT ? BOW : 0;
    if (quick == h->id && quick && (quick != STAFF || g->mana >= spellCost(&g->p)))
        return quick;
    return g->p.weapon;
}

void equipStep(Game *g, Cmd c) {
    Handling *h = &g->fight.hand;
    int wanted = nextTool(g, c);
    if (!wanted || g->p.riding) {
        *h = (Handling){0};
        return;
    }
    if (h->recovery)
        --h->recovery;
    if (!h->id)
        *h = (Handling){.id = wanted, .length = UNFOLDED};
    int pace = 2;
    if (g->attack) {
        // An input halfway through the exchange can ask for either
        // weapon. Finish the draw before the nock, swing or spell.
        const Technique *move = forms + g->fight.action.form;
        int age = move->duration - g->attack;
        int ready = g->attackId == BOW ? 6 : move->contact - 2;
        int left = ready > age ? ready - age : 1;
        int travel = h->id == wanted ? UNFOLDED - h->length : UNFOLDED + h->length;
        int need = (travel + left - 1) / left;
        if (need > pace)
            pace = need;
        h->recovery = 0;
    }
    if (h->id != wanted) {
        if (h->length > pace) {
            h->length -= pace;
            return;
        }
        pace -= h->length;
        h->length = 0;
        h->id = wanted;
        h->recovery = 0;
    }
    h->length += pace;
    if (h->length > UNFOLDED)
        h->length = UNFOLDED;
}
