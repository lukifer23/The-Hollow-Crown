#include "challenges.h"

// Where the notice leads *after* the red sign. Entering by chance, or
// selecting another story or pin, leaves the ordinary way out available.
static const struct Challenge {
    int area, side, foe;
    const char *action;
} challenges[] = {
    {INN_CELLAR, SIDE_CELLAR, COPPER_FOE, "Face the Big Copper"},
    {BRIAR, SIDE_BRIAR, OLD_HEDGE_FOE, "Face Old Hedge"},
    {THORNWILD, SIDE_HUNTS, -1, NULL},
    {THORN_COURT, SIDE_KING, -1, NULL},
    {CRYPT, SIDE_CRYPT, UNDERTOW, "Find Undertow"},
    {OLD_WORKINGS, SIDE_WORKINGS, COLOSSUS_FOE, "Find the Colossus"},
    {UNLIT_ROOMS, SIDE_UNLIT, BIG_DIM_FOE, "Find the Big Dim"},
    {LOOKING_ROOMS, SIDE_LOOKING, LOOKING_FOE, "Face the Tall Mirror"},
    {ARMORY, SIDE_ARMORY, EMPTY_FOE, "Face the Empty Armor"},
    {BAD_WINTER, SIDE_WINTER, WINTER_FOE, "Face the Bad Winter"},
    {GULLY, SIDE_GULLY, -1, NULL},
};

static const struct Challenge *challenge(int area) {
    for (int k = 0; k < COUNT(challenges); ++k)
        if (area == challenges[k].area)
            return &challenges[k];
    return NULL;
}

const Task *faceFoe(int n, const char *action) {
    static Task face;
    face = (Task){0, FOE_TARGET - n, action};
    return &face;
}

const Task *kingDirection(const Game *g) {
    if (g->p.court & BEAT_KING)
        return courtTask(&g->p); // The throne can be used now.
    if (g->p.court & SAW_KING) {
        for (int n = CORD_FOES; n < COURT_GANG; ++n)
            if (hostile(g, n))
                return faceFoe(n, "Cut the cord");
    }
    return faceFoe(KING_FOE, "Face the Briar King");
}

bool huntBookDue(const Save *p) {
    if (!(p->wild & READ_HUNTS) || ((p->court & SENT_WORD) && !(p->court & PAID_KING)))
        return true;
    for (int k = 0; k < QUARRIES; k++)
        if ((p->wild & (BEAT_QUARRY << k)) && !(p->wild & (PAID_QUARRY << k)))
            return true;
    return false;
}

const Task *challengeDirection(const Game *g) {
    const Save *p = &g->p;
    if (g->pin != AREA_PIN - p->area)
        return NULL;
    const struct Challenge *c = challenge(p->area);
    if (!c || !sideOpen(p, c->side))
        return NULL;
    switch (p->area) {
    case GULLY: {
        static const Task supper = {0, POCKET, "Give Pocket supper"};
        if (gullySettled(p) || !(p->gully & MET_POCKET))
            return gullyTask(p);
        return p->supper ? &supper : faceFoe(MA_FOE, "Supper or face Ma");
    }
    case THORN_COURT:
        return kingDirection(g);
    case THORNWILD:
        return huntBookDue(p) ? areaWay(THORNWILD, OWLHOLD) : huntTask(p);
    default:
        return faceFoe(c->foe, c->action);
    }
}

// An area pin survives an interrupted hunt. A paid notice can retire
// without overwriting the reward line with another arrival message.
bool keepChallenge(Game *g, int area) {
    const struct Challenge *c = challenge(area);
    if (!c)
        return false;
    if (!sideOpen(&g->p, c->side))
        return false;
    // Move to the hand-in without dismissing the victory message. Keep
    // its invitation too, in case the player stops before collecting.
    if ((area == THORNWILD && huntBookDue(&g->p)) ||
        (area == GULLY && gullySettled(&g->p))) {
        followSpot(g, sideSite(&g->p, c->side));
        g->noticeRoute = c->side + 1;
    }
    return true;
}
