#include "game.h"

// The case only holds things the traveler actually carries. Even the
// little boat is legible by turning the band again, never a new save flag.
bool kept(const Save *p, int kind) {
    switch (kind) {
    case GOLD_BAND:
        return p->ledger & KEYSTONE;
    case SNOW_SEAL:
        return p->firstFire;
    case LEAF_SEAL:
        return p->secondFire;
    case FOX_SEAL:
        return p->skyInk;
    }
    return false;
}

int keepsakes(const Save *p) {
    int n = 0;
    for (int i = 0; i < KEEPS; i++)
        n += kept(p, i);
    return n;
}

static bool turnPage(Game *g, int d) {
    int start = g->row;
    for (int i = 0; i < KEEPS; i++) {
        int k = (start + (i + 1) * d + KEEPS) % KEEPS;
        if (kept(&g->p, k)) {
            if (k == start)
                return false;
            g->row = k;
            g->spin = 0;
            g->hint = 0;
            return true;
        }
    }
    return false;
}

void openKeepsakes(Game *g) {
    g->row = -1;
    if (turnPage(g, 1)) {
        g->page = KEEPSAKES;
        g->sound = RUSTLE;
    } else
        g->row = 0;
}

int keepsakeLead(const Game *g) {
    const Save *p = &g->p;
    if (g->row == FOX_SEAL)
        return Q_PETALS;
    if (g->row == GOLD_BAND && g->hint) {
        if (p->works & UNDER_MILL)
            return Q_WORKS;
        if (roadKnown(p))
            return Q_VANISHED;
    }
    if (!(p->ledger & KEYSTONE))
        return Q_LEDGER;
    if (!p->firstFire)
        return Q_SKY;
    if (!p->secondFire)
        return Q_ROOTS;
    if (g->row == LEAF_SEAL && !p->skyInk)
        return Q_PETALS;
    if (g->row == GOLD_BAND)
        return Q_LEDGER;
    return g->row == SNOW_SEAL ? Q_SKY : Q_ROOTS;
}

const char *keepsakeStory(const Game *g) {
    const Save *p = &g->p;
    if (g->row == FOX_SEAL)
        return foxAnswer(p->skyInk);
    if (g->row == LEAF_SEAL) {
        if (p->works & ROLL_READ)
            return "Hold the leaf to the light. The veins are streets in Wick's model. One runs "
                   "from Osier to the bell. It used to be a river.";
        return "Four lamps showed Wick the way home. In their light a whole city rose out of a "
               "piece of wood. Its bell is still ringing underwater.";
    }
    if (g->row == SNOW_SEAL)
        return firstLightStory(p);
    if (g->hint) {
        if (p->works & ROLL_READ)
            return "Under the little boat, seven names. The same seven as on the school roll. "
                   "Who would carve children's names into an emperor's crown?";
        if (roadOpen(p))
            return "'East of the three lamps, beneath the broken mill wheel.' A line of water "
                   "runs back from the mill to a tiny bell.";
        if (roadKnown(p))
            return "'The old bridge has no river. Ask the surveyor why.' Someone has drawn "
                   "a spyglass.";
        return "'Landing V. South road out of Brindlewick.' Someone scratched out the name of "
               "the village. A boat on a road?";
    }
    return "The first crown was a circle of people. Each kept a piece of the dawn. An emperor "
           "shut it in gold. There's a boat carved on the back.";
}

void keepsakeInput(Game *g, Cmd c) {
    if (c.hit & (B | START)) {
        g->hint = g->row = 0;
        g->spin = 0;
        g->page = BOOK;
        g->sound = UI;
        return;
    }
    if (c.hit & A) {
        // A opens the associated page. Only an explicit journal action
        // can change the saved quest or the player's current map pin.
        g->row = keepsakeLead(g);
        g->bookTab = QUESTS;
        g->page = BOOK;
        g->spin = 0;
        g->hint = !completed(&g->p, g->row);
        g->sound = RUSTLE;
        return;
    }
    if ((c.hit & Y) && g->row == FOX_SEAL) {
        turnWing(g);
        return;
    }
    int d = !!(c.hit & (RIGHT | DOWN)) - !!(c.hit & (LEFT | UP));
    if (d && turnPage(g, d)) {
        g->sound = RUSTLE;
        return;
    }
    float turn = clamp(c.turn, -1, 1) * .046f + (!!(c.held & R) - !!(c.held & L)) * .037f +
                 (!!(c.hit & R) - !!(c.hit & L)) * .136f;
    g->spin = remainderf(g->spin + turn, 2 * PI);
    if (g->row == GOLD_BAND && !g->hint && fabsf(g->spin) > PI - .36f) {
        g->hint = 1;
        g->sound = BELL;
    }
}
