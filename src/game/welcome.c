#include "game.h"

// A strip along the bottom of the screen for somebody who's new, somebody who's
// been away and somebody who's stuck. It's never in the way of a prompt, it
// never makes a sound and it leaves as soon as it's been taken up.
enum {
    TICKS = 60,
    BACK_FOR = 9 * TICKS,      // Coming back to an old traveler
    QUIET_FOR = 180 * TICKS,        // Nothing found, bought, learned or reached
    ENDED_FOR = 40 * TICKS,         // The same, when a story's just ended and there's no arrow
    OFFER_FOR = 10 * TICKS,
    OFFER_AGAIN = 600 * TICKS  // After that they've heard us
};

bool brandNew(const Save *p) {
    return p->area == FIELD && !p->flags && !p->tracked && !p->tales;
}
void comeBack(Game *g) {
    if (!brandNew(&g->p))
        g->welcome.back = BACK_FOR;
}
static bool justEnded(const Game *g) {
    return !g->pin && completed(&g->p, g->p.tracked) && g->welcome.ended != g->p.tracked + 1;
}
void welcomeTick(Game *g, int page) {
    if (page == PLAY && (g->page == PAUSE || g->page == BOOK || g->page == WHAT_NEXT)) {
        g->welcome.menus |= g->page != WHAT_NEXT;
        g->welcome.back = g->welcome.offer = g->welcome.lull = 0;
        return;
    }
    if (g->page != PLAY) {
        g->welcome.lull = 0; // Talking, reading, fishing or playing something
        return;
    }
    bool showing = !g->notice && g->target < 0; // A prompt has the same spot
    if (g->welcome.back && showing)
        g->welcome.back--;
    // An autosave comes round every half minute, so it isn't a sign of anything
    const Save *p = &g->p;
    bool news = p->xp != g->welcome.xp || p->gold != g->welcome.gold || p->area != g->welcome.area;
    g->welcome.xp = p->xp;
    g->welcome.gold = p->gold;
    g->welcome.area = p->area;
    if (news || g->fight.conflict || !storyGuide(g) || brandNew(&g->p)) {
        g->welcome.lull = g->welcome.offer = 0;
        return;
    }
    if (g->welcome.offer)
        g->welcome.offer -= showing;
    else if (++g->welcome.lull >= (justEnded(g) ? ENDED_FOR : QUIET_FOR)) {
        if (justEnded(g))
            g->welcome.ended = p->tracked + 1; // Once a story is plenty
        g->welcome.offer = OFFER_FOR;
        g->welcome.lull = QUIET_FOR - OFFER_AGAIN;
    }
}
const char *welcomeWords(const Game *g) {
    if (brandNew(&g->p)) // Until they've done it. Some people like to look around first
        return g->p.travels[LEDGER_WALKED] < 8 ? "Left stick   Walk       Right stick   Look"
               : g->welcome.menus              ? NULL
                                               : "Start   Ideas and help       Select   Journal";
    if (g->notice)
        return NULL;
    return g->welcome.back    ? "Start, then R2   What was I doing?"
           : g->welcome.offer ? "Not sure what next?   Press Start for ideas"
                              : NULL;
}
