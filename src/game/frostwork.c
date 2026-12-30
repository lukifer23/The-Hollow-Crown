#include "warning.h"
#include "earnings.h"
#include "roster.h"
#include "game.h"

bool knowsFrost(const Save *p) {
    return p->frost & FROST_KNOWN;
}
bool validFrost(const Save *p) {
    unsigned k = p->frost;
    return !(k & ~(unsigned)FROST_BITS) && (!(k & ~FROST_KNOWN) || (k & FROST_KNOWN)) &&
           (!(k & COURT_FIND) || (k & MARCH_ICE)) && (!(k & ISLET_FIND) || (k & POND_ICE)) &&
           (!(k & FROST_KNOWN) || (p->knock & MET_JOSS)) &&
           (!(k & MARCH_ICE) || (p->march & ENTERED_MARCH)) &&
           (!(k & POND_ICE) || (p->briar & ENTERED_BRIAR));
}
bool openWater(const Save *p, float x, float z, float r) {
    for (int i = 0; i < ICE_LANES; i++) {
        const IceLane *w = iceLanes + i;
        if (p->area == w->area && !(p->frost & w->bit) && fabsf(x - w->x) < w->wide + r &&
            fabsf(z - w->z) < w->deep + r && iceLane(w->area, x, z, 0))
            return true;
    }
    return false;
}
bool frostOpen(const Save *p, int site) {
    if (site == COURT_CHEST)
        return p->frost & MARCH_ICE;
    if (site == ISLET_CHEST)
        return p->frost & POND_ICE;
    return true;
}

bool canChill(const Game *g, int n) {
    return hostile(g, n) && !behindLine(g, n) && n != CAPTAIN && n != VESPER && (n < BOLT || n > ROOK) && !winterFoe(n); // They're cold already.
}
bool frostAvailable(const Game *g) {
    const Save *p = &g->p;
    return knowsFrost(p) && p->weapon && !p->riding && !g->parade.active &&
           (outside(p->area) || p->area == VAULT || signedDanger(p->area) ||
            propNear(g, ASKS_FROST, 4) >= 0);
}
// Held shield and A. The label by the foe says so, and nothing has to be learned
// by heart. With nobody about it is only a pretty cold breath.
bool askFrost(Game *g, Cmd c) {
    if (!(c.held & L) || !frostAvailable(g))
        return false;
    g->fight.askFrost = true;
    return true;
}
// A low fan along the ground. Slows whatever it reaches, and hurts nobody.
void frostSpell(Game *g) {
    Save *p = &g->p;
    float s = sinf(g->face), c = cosf(g->face);
    Foes touched = 0;
    int found = 0, cost = frostCost(p);
    if (g->mana < cost)
        return;
    g->sound = FROST_SOUND;
    bool pool = propNear(g, ASKS_FROST, 4) >= 0;
    bool tub = g->target == FROST_TUB && nearRune(g, FROST_TUB, 2.7f);
    if (pool)
        askProps(g, ASKS_FROST, 4);
    // A cast at Joss's tub sets the little boat skating. The valve
    // uses its own immediate cast in loop.c.
    if (tub || (p->school & TUB_LESSON))
        g->magic.ice = 38;
    for (FoeList local = foesIn(g->p.area); local.at != local.end; ++local.at) {
        int n = *local.at;
        if (!canChill(g, n))
            continue;
        Enemy *e = g->enemy + n;
        float x = e->x - p->x, z = e->z - p->z, d = dist(x, z);
        float r = species[encounters[n].kind].radius;
        if (d > fanReach(n) || x * s + z * c < d * ((p->school & TUB_LESSON) && !(p->school & LONG_FROST) ? .61f : .86f) - r ||
            !clear(p->area, p->x, p->z, e->x, e->z))
            continue;
        touched |= foe(n);
        e->chill = CHILL + (p->school & LONG_FROST ? 90 : 0) + 15 * rank(p, SORCERY) + (g->opt.mode ? 0 : 90) + (p->table & LAST_ICICLE ? 60 : 0) + (treasured(p, STAYED_WAVE) ? 60 : 0);
        e->flash = 6;
        e->last = (Point){p->x, p->z};
        e->memory = 174;
        impact(g, e->x, e->z, .5f, 0xd6f6ff, 3);
        found++;
    }
    if (found)
        g->fight.iceReady = styleReady(p, GLASS_WALKER) ? touched : 0;
    if (pool || tub || found)
        g->mana -= cost;
    if (!found) {
        if (tub)
            note(g, "Once round on the ice!");
        else if (!pool && !g->notice)
            note(g, "Just air   /   No mana spent");
        return;
    }
    g->fight.conflict = 180;
    train(g, SORCERY, 2);
    if (!g->notice)
        note(g, g->fight.iceReady ? "Slowed!   Roll with B late in the swing" :
                                       "Slowed!   /   Now something heavy");
}
bool heavyHit(const Game *g, int weaponId) {
    int form = g->fight.action.form;
    return weaponId == MAUL || (weaponId == BOW && form == SUNSTRING) ||
           (weaponId == SWORD && (form == SUNFALL || form == RIPOSTE || form == SUNWHEEL || form == KESTREL));
}
// A slowed shield or a coat of thorns cracks under one heavy hit.
int shatter(Game *g, int n, int weaponId, int amount) {
    Enemy *e = g->enemy + n;
    if (!e->chill || behindLine(g, n) || !heavyHit(g, weaponId))
        return amount;
    e->chill = 0;
    g->fight.iceReady &= ~foe(n);
    if (staggered(g, n, SHATTER))
        e->drive = 0;
    impact(g, e->x, e->z, targetHeight(encounters[n].kind), 0xd6f6ff, 3);
    note(g, "Crack!   /   Its guard is down");
    g->sound = SHATTER_SOUND;
    if (!(g->p.frost & FROST_CRACK)) {
        g->p.frost |= FROST_CRACK;
        g->save = 1;
    }
    return amount + amount / 2;
}

static const char *stones(Game *g, unsigned bit, const char *closed, const char *done,
                          const char *open) {
    Save *p = &g->p;
    if (p->frost & bit)
        return done;
    if (!knowsFrost(p))
        return closed;
    p->frost |= bit;
    g->save = 1;
    g->sound = FROST_SOUND;
    return open;
}
const char *frostVisit(Game *g, int site) {
    Save *p = &g->p;
    switch (site) {
    case FROST_TUB:
        if (!(p->knock & MET_JOSS))
            return "A tub of rainwater with a paper boat in it. JOSS is painted on the side. The "
                   "boat is going round and round, very slowly.";
        if (knowsFrost(p))
            return "The tub has a skin of ice on it. The paper boat is stuck fast, and looks "
                   "pleased. Hold L1 and tap A to send it skating.";
        p->frost |= FROST_KNOWN;
        g->save = 1;
        g->sound = FROST_SOUND;
        return "'No boat? Ask the water to hold still,' Joss calls. 'Flat hand. Breathe out. Say "
               "please.' Crack! The tub freezes. You know Frost!";
    case ICE_STONES:
        return stones(g, MARCH_ICE,
                      "Seven rings on the water, all in a row, going between the houses. They look "
                      "like places to stand. Joss might know.",
                      "Seven cold stones, right across. They haven't melted. They don't seem to "
                      "mind the sun at all.",
                      "You breathe out and say please. Tock, tock, tock! Seven white stones come "
                      "up, one behind the other. There's a little court back there.");
    case COURT_CHEST:
        return takeHoard(g, &g->p.frost, COURT_FIND, 22, SKY_GLASS, 1,
                     "A tin box under a bench. 22 coins, some sky glass and a note. 'If you can "
                     "read this, the ferrymen taught you. Sit down. It's quiet here.'",
                     "A bench, an empty tin and the sound of water. It's still quiet here.");
    case POND_STONES:
        return stones(g, POND_ICE,
                      "A round black pond with an island in it. Five rings on the water lead "
                      "across. Joss, in Bellbough, used to talk about rings like that.",
                      "Five cold stones, out to the island. A frog is sitting on the third.",
                      "Out goes your breath. Tock, tock, tock, tock, tock. Five stones. A frog "
                      "climbs onto the third at once, as if it had been waiting.");
    case ISLET_CHEST:
        return takeHoard(g, &g->p.frost, ISLET_FIND, 28, NECTAR, 1,
                     "A wax jar, tied with ribbon. 28 coins and a bottle of cordial. 'For the "
                     "warden on the late shift. You're doing very well.'",
                     "The jar is empty. The frog has moved in, and has hung up the ribbon.");
    default:
        return NULL;
    }
}
