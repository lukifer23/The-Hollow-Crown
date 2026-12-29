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
    case SILVER_THREAD:
        return p->watchfire & NEEDLE_KEPT;
    case RETURN_COIL:
        return p->watchfire & FORGE_CLEAR;
    case VAULT_NOTE:
        return p->watchfire & BELL_KEPT;
    case ORCHARD_GATE:
        return p->watchfire & WINTER_FRAME;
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
    if (g->row >= SILVER_THREAD)
        return Q_WATCHFIRE;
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

// A memory on one side and a practical note on the other. These can
// only be read after earning the tool. Keep display and use independent.
static const char *watchGift(const Game *g) {
    const Save *p = &g->p;
    switch (g->row) {
    case SILVER_THREAD:
        if (!g->hint)
            return p->watchfire & SOCKS_SENT
                ? "Pellen's gran sewed it into a wooden coat. This little Needle has sent "
                  "a letter through the ash and six pairs of socks up the road."
                : p->watchfire & LETTER_LANDED
                    ? "A little postmark followed the thread. Take the news to Pellen on "
                      "the Grey Mile."
                    : "A silver stitch in a wooden coat. Show the Needle to Pellen on the "
                      "Grey Mile or try it at the night fire.";
        return "Press R1 before a new sled trip. With a rider aboard, your first double "
               "line costs as little as a plain road.";
    case RETURN_COIL:
        if (!g->hint)
            return "It fell out of the empty cuff at the lower rail. Hold the ends together. "
                   "Let one go. Mind your nose.";
        if (!(p->ashbank & BAKER_RING))
            return "Fit the copper ring on the bender by Lint in Ashbank. You can take it "
                   "off there for free.";
        if (!ovenRing(p, p->weapon))
            return "Your ring is on. Take the sword or maul to use the spring. Try a "
                   "well-timed guard.";
        return "Catch a blow with L1 just as it lands. The spring lets you answer with X "
               "sooner and keeps the opening longer.";
    case VAULT_NOTE:
        if (!g->hint)
            return "They say the founder left that crack so the sound could get out. "
                   "At the palace foundry, press A to wake the lift.";
        if (p->deep & KNOWS_GLOW) {
            if (!(p->deep & READ_UNLIT))
                return "Look for the red sign in northeast Hushwater. Beyond it lies danger. "
                       "Try Glow on a distant crystal.";
            return "Past the gold line, aim at a dim crystal. Cast Glow with L1 + Y. "
                   "The bell wakes it. Bright dots count down.";
        }
        return "At a practice rail, catch a blow just in time with L1. Without a bow you "
               "can hit one distant catch.";
    case ORCHARD_GATE:
        if (!g->hint)
            return "Malka's mother cut these branches from the orchard gates. In the First "
                   "Furnace you put the pieces back together.";
        if (p->watchfire & APPLE_SHELTER)
            return "Your tree in Windmere is a place to rest. Up at the high rail, the "
                   "frame helps roots hold between rings.";
        if (p->school & APPLE_TREE)
            return "Stand by your apple tree in Windmere. Press A to weave a shelter. "
                   "The frame still works on the upper rail.";
        if (!(p->school & BED_LESSON))
            return "Find Cress in Osier. Learn Growing at her garden bed. Then look for "
                   "an apple pip in Windmere.";
        if (!(p->school & FOUND_PIP))
            return "Look for the apple pip in Windmere. Press A to tuck it under a stone. "
                   "It needs a little light.";
        if (!(p->school & PAN_LESSON))
            return "Visit Tuck at the mirrors in Hushwater. His trick with Glow can help "
                   "your apple pip sprout.";
        return "Beside the pip in Windmere, hold L1. Press Y for Glow, then click a stick "
               "for Growing.";
    default:
        return "";
    }
}

const char *keepsakeStory(const Game *g) {
    const Save *p = &g->p;
    if (g->row >= SILVER_THREAD)
        return watchGift(g);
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
    if ((c.hit & Y) && g->row >= SILVER_THREAD) {
        g->hint = !g->hint;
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
