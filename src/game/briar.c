#include "game.h"

bool briarFoe(int n) {
    return n >= BRIAR_FOES && n < BRIAR_END;
}
static unsigned sight(int kind) {
    return kind == HEDGEBACK  ? SAW_HEDGEBACK
           : kind == GLOAMCAP ? SAW_GLOAMCAP
           : kind == STRAW    ? SAW_STRAW
                              : SAW_OLD_HEDGE;
}
static int page(int kind) {
    return LEAF_HEDGEBACK + kind - HEDGEBACK;
}
bool validBriar(const Save *p) {
    unsigned k = p->briar;
    if (k & ~(unsigned)BRIAR_BITS)
        return false;
    if (p->area == BRIAR && !(k & ENTERED_BRIAR))
        return false;
    if (k && !(k & READ_RED_SIGN))
        return false;
    if ((k & ~(READ_RED_SIGN | ENTERED_BRIAR)) && !(k & ENTERED_BRIAR))
        return false;
    return (!(k & BEAT_HEDGEBACK) || (k & SAW_HEDGEBACK)) &&
           (!(k & BEAT_GLOAMCAP) || (k & SAW_GLOAMCAP)) && (!(k & BEAT_STRAW) || (k & SAW_STRAW)) &&
           (!(k & BEAT_OLD_HEDGE) || (k & SAW_OLD_HEDGE)) &&
           (!(k & BRAMBLE_STEP) || (k & BEAT_OLD_HEDGE));
}
bool briarOpen(const Save *p, int site) {
    return site != HEDGE_BED || (p->briar & BEAT_OLD_HEDGE);
}
void wakeBriar(Game *g) {
    for (int n = BRIAR_FOES; n < BRIAR_END; n++) {
        const Encounter *e = encounters + n;
        bool gone = g->p.area != BRIAR || n >= HEDGE_CAPS ||
                    (n == OLD_HEDGE_FOE && (g->p.briar & BEAT_OLD_HEDGE));
        g->enemy[n] = (Enemy){.x = e->x, .z = e->z, .hp = gone ? 0 : e->hp, .yaw = PI, .state = PATROL};
    }
}
bool heavyBlow(const Game *g, int n) {
    int kind = encounters[n].kind;
    return kind == HEDGEBACK || ((kind == OLD_HEDGE || kind == COLOSSUS) && !g->enemy[n].pulse);
}

// Nothing comes over the gold line to you, so nothing of yours goes over to them.
bool behindLine(const Game *g, int n) {
    float z;
    return (briarFoe(n) || wildFoe(n) || courtFoe(n) || cellarFoe(n) || workFoe(n) || deepFoe(n) || lookFoe(n) || armorFoe(n) || winterFoe(n) || gullyFoe(n) || hollowFoe(n) || seaFoe(n) || hallFoe(n) || ballFoe(n) || dustFoe(n) || hushFoe(n)) && lineAt(g->p.area, &z) && g->p.z < z;
}
// Thorns in front of a hedgeback, bark all the way round Old Hedge.
int briarBlow(Game *g, int n, int amount) {
    Enemy *e = g->enemy + n;
    int kind = encounters[n].kind;
    if (behindLine(g, n)) {
        if (!g->notice)
            note(g, "The gold line works both ways");
        return 0;
    }
    if (e->stun)
        return amount;
    if (kind == HEDGEBACK) {
        float x = g->p.x - e->x, z = g->p.z - e->z;
        if (x * sinf(e->yaw) + z * cosf(e->yaw) < .35f * dist(x, z))
            return amount;
        if (!g->notice)
            note(g, "All thorns in front   /   Sidestep the charge");
        return amount > 5 ? amount / 3 : 1;
    }
    if (kind == OLD_HEDGE) {
        if (e->wait)
            return (amount + 1) / 2;
        if (!g->notice)
            note(g, "Thick bark   /   Let him run into a stone");
        return amount > 7 ? amount / 4 : 1;
    }
    return amount;
}
static void reward(Game *g, const char *name, int xp, int coins) {
    Save *p = &g->p;
    int before = p->xp, gold = p->gold;
    gainExperience(p, xp);
    p->gold = p->gold + coins > 9999 ? 9999 : p->gold + coins;
    char line[72];
    snprintf(line, sizeof line, "%s    +%d XP    +%d coin%s", name, p->xp - before, p->gold - gold,
             p->gold - gold == 1 ? "" : "s");
    note(g, line);
}
void briarWon(Game *g, int n) {
    Save *p = &g->p;
    int kind = encounters[n].kind;
    g->enemy[n].drive = 0;
    g->sound = CHIME;
    g->save = 1;
    if (kind == OLD_HEDGE) {
        p->briar |= SAW_OLD_HEDGE | BEAT_OLD_HEDGE;
        for (int k = HEDGE_CAPS; k < BRIAR_END; k++) {
            g->enemy[k].fading = g->enemy[k].hp > 0 ? STILL_TICKS : 0;
            g->enemy[k].hp = g->enemy[k].under = 0;
        }
        bookmark(g, LEAF_OLD_HEDGE);
        reward(g, "Old Hedge sits down", 60, 45);
        g->sound = DEEP_BELL;
        return;
    }
    p->briar |= sight(kind) | (kind == HEDGEBACK  ? BEAT_HEDGEBACK
                               : kind == GLOAMCAP ? BEAT_GLOAMCAP
                                                  : BEAT_STRAW);
    bookmark(g, page(kind));
    reward(g,
           kind == HEDGEBACK  ? "Hedgeback comes undone"
           : kind == GLOAMCAP ? "Gloamcap pops"
                              : "Only straw again",
           kind == HEDGEBACK ? 5 : 3, kind == HEDGEBACK ? 2 : 1);
}

static float lineOf(const Game *g) {
    float z = -99;
    lineAt(g->p.area, &z);
    return z;
}
// In a straight line, whatever is in the way. A sidestep is all it takes.
void briarCharge(Game *g, int n) {
    Enemy *e = g->enemy + n;
    float r = species[encounters[n].kind].radius;
    Point next = {e->x + CHARGE_STEP * sinf(e->aim), e->z + CHARGE_STEP * cosf(e->aim)};
    e->speed = CHARGE_STEP / DT;
    e->walk = fmodf(e->walk + CHARGE_STEP * 3.4f, 2 * PI);
    e->yaw = e->aim;
    if (solid(g->p.area, next.x, next.z, r * .9f) || next.z < lineOf(g) + 1.2f) {
        e->drive = 0;
        e->stun = STUCK;
        e->state = RECOVER;
        e->wait = 20;
        g->sound = WOOD_LOW;
        impact(g, next.x + r * sinf(e->aim), next.z + r * cosf(e->aim), .9f, 0x9bbf5a, 3);
        note(g, "Stuck fast!   /   Now's your chance");
        return;
    }
    e->x = next.x;
    e->z = next.z;
    if (!e->hitWave && g->y < 1.1f && dist(g->p.x - e->x, g->p.z - e->z) < r + .55f) {
        e->hitWave = 1;
        hurt(g, n, false);
        if (e->stun) {
            e->drive = 0;
            return;
        }
    }
    if (--e->drive)
        return;
    // Rattlebriar turns round and does it again, twice.
    if (encounters[n].kind == RATTLER && ++e->toy < 3 && g->p.z > lineOf(g)) {
        e->state = WARNING;
        e->aim = e->yaw = atan2f(g->p.x - e->x, g->p.z - e->z);
        e->wind = e->windLength = g->opt.mode ? 34 : 46;
        g->sound = RUSTLE;
        return;
    }
    e->wait = species[encounters[n].kind].rest;
}
// Down it goes. It can't, when the ground around it has been frozen.
bool gloamDuck(Game *g, int n) {
    Enemy *e = g->enemy + n;
    if (e->chill)
        return false;
    e->under = UNDERGROUND;
    e->state = CHASE;
    impact(g, e->x, e->z, .3f, 0xb79ae0, 2);
    g->sound = RUSTLE;
    return true;
}
void popUp(Game *g, int n) {
    Enemy *e = g->enemy + n;
    const Save *p = &g->p;
    const Species *s = species + encounters[n].kind;
    float start = p->yaw + 1.9f * e->attacks + n;
    for (int i = 0; i < 12; i++) {
        float a = start + i * 1.05f, d = 2.5f + .22f * (i % 4);
        Point to = {p->x + d * sinf(a), p->z + d * cosf(a)};
        bool free = to.z > lineOf(g) + 1.4f && !solid(g->p.area, to.x, to.z, s->radius) &&
                    clear(g->p.area, p->x, p->z, to.x, to.z) &&
                    dist(to.x - encounters[n].x, to.z - encounters[n].z) < s->leash;
        for (int k = BRIAR_FOES; free && k < COURT_END; k++)
            free = k == n || !hostile(g, k) || dist(to.x - g->enemy[k].x, to.z - g->enemy[k].z) > 1.6f;
        if (!free)
            continue;
        e->x = to.x;
        e->z = to.z;
        break;
    }
    e->yaw = e->aim = atan2f(p->x - e->x, p->z - e->z);
    e->memory = 168;
    e->last = (Point){p->x, p->z};
    impact(g, e->x, e->z, .3f, 0xb79ae0, 2);
    g->sound = RUSTLE;
}
// One straw warden is slow and polite. Two or more spread out all round.
int strawFriends(const Game *g, int n) {
    int count = 0;
    for (int k = BRIAR_FOES; k < COURT_END; k++)
        count += k != n && encounters[k].kind == STRAW && hostile(g, k) && g->enemy[k].state != PATROL &&
                 dist(g->enemy[k].x - g->enemy[n].x, g->enemy[k].z - g->enemy[n].z) < 10;
    return count;
}
void strawStep(Game *g, int n) {
    const Species *s = species + STRAW;
    const Save *p = &g->p;
    Enemy *e = g->enemy + n;
    int all = strawFriends(g, n) + 1, place = 0;
    if (all == 1) {
        enemyStep(g, n, e->last, s->speed * .72f, .7f);
        return;
    }
    for (int k = BRIAR_FOES; k < n; k++)
        place += encounters[k].kind == STRAW && hostile(g, k) && g->enemy[k].state != PATROL;
    // The first comes from the front. The others walk round the outside.
    float a = p->yaw + 2 * PI * place / all, ring = s->reach - .7f;
    float at = atan2f(e->x - p->x, e->z - p->z), off = remainderf(a - at, 2 * PI);
    if (fabsf(off) > .6f)
        ring += 1.3f, a = at + (off > 0 ? .7f : -.7f);
    Point to = {p->x + ring * sinf(a), p->z + ring * cosf(a)};
    enemyStep(g, n, solid(g->p.area, to.x, to.z, s->radius) ? e->last : to, s->speed * 1.12f, .3f);
    e->yaw = atan2f(p->x - e->x, p->z - e->z);
}
// Sweep, run, then stamp. Always in that order, so it can be learned.
void hedgeMood(Game *g, int n, float d) {
    Enemy *e = g->enemy + n;
    int turn = e->attacks % 3;
    e->pulse = turn == 2;
    e->move = turn == 1 && d > 2.4f ? CLOCK_RUSH : 0;
}
static void hedgePhase(Game *g) {
    Enemy *e = g->enemy + OLD_HEDGE_FOE;
    if (e->toy || e->hp <= 0 || e->hp > encounters[OLD_HEDGE_FOE].hp / 2)
        return;
    e->toy = 1;
    for (int k = HEDGE_CAPS; k < BRIAR_END; k++) {
        const Encounter *d = encounters + k;
        g->enemy[k] = (Enemy){.x = d->x, .z = d->z, .hp = d->hp, .yaw = PI, .state = CHASE, .memory = 174,
                              .last = {g->p.x, g->p.z}, .wait = 50 + 60 * (k - HEDGE_CAPS)};
        impact(g, d->x, d->z, .8f, 0xb79ae0, 3);
    }
    note(g, "Old Hedge shakes out two gloamcaps!");
    g->sound = DEEP_BELL;
}
void briarTick(Game *g) {
    Save *p = &g->p;
    if (p->area != BRIAR || g->page != PLAY)
        return;
    hedgePhase(g);
    for (int n = BRIAR_FOES; n < BRIAR_END; n++) {
        Enemy *e = g->enemy + n;
        if (e->under && !--e->under)
            popUp(g, n);
        unsigned saw = sight(encounters[n].kind);
        float x = e->x - p->x, z = e->z - p->z, d = dist(x, z);
        if ((p->briar & saw) || !hostile(g, n) || d > 12 ||
            x * sinf(p->yaw) + z * cosf(p->yaw) < .8f * d || !clear(g->p.area, p->x, p->z, e->x, e->z))
            continue;
        p->briar |= saw;
        bookmark(g, page(encounters[n].kind));
        g->save = 1;
    }
}

static const char *hoard(Game *g, unsigned fact, int coins, int item, int count, const char *line,
                         const char *empty) {
    Save *p = &g->p, next = *p;
    if (p->briar & fact)
        return empty;
    if (!changeStock(&next, item, count))
        return "There's something good in here, but your bag is full. It'll keep.";
    next.briar |= fact;
    next.gold = next.gold + coins > 9999 ? 9999 : next.gold + coins;
    *p = next;
    g->save = 1;
    g->sound = CHIME;
    return line;
}
const char *briarVisit(Game *g, int site) {
    Save *p = &g->p;
    switch (site) {
    case BRIAR_GATE:
        if (!(p->briar & READ_RED_SIGN)) {
            p->briar |= READ_RED_SIGN;
            g->save = 1;
            g->sound = TONE_LOW;
            return "DANGER. The hedges in here have woken up cross. You never need to go in. If "
                   "you do, everything by the lamp post is safe. Signed, Brock.";
        }
        p->briar |= ENTERED_BRIAR;
        vaultArrival(g, BRIAR_OUT, 0, 1);
        wakeBriar(g);
        g->pitch = .06f;
        note(g, "Briar Edge   /   Danger past the gold line");
        return NULL;
    case BRIAR_OUT:
        vaultArrival(g, BRIAR_GATE, 1, 0);
        wakeBriar(g);
        note(g, places[p->area].name);
        return NULL;
    case POST_BOOK:
        if (!(p->briar & READ_POST_BOOK)) {
            p->briar |= READ_POST_BOOK;
            g->save = 1;
        }
        g->sound = RUSTLE;
        if (p->court & SENT_WORD)
            return "'Lamp lit, 7 o'clock. All quiet. Something further in is SNORING, and it smells of "
                   "roses. Whoever did it, have two biscuits. Brock.'";
        if (p->briar & BEAT_OLD_HEDGE)
            return "'Lamp lit, 7 o'clock. Old Hedge has SAT DOWN. Never seen that. Whoever did it, "
                   "have a biscuit. There's still something further in, though. Brock.'";
        return "'Lamp lit, 7 o'clock. Four straw wardens tonight. One on its own just bumbles. "
               "Three TOGETHER are clever. Do not let them get round you. Brock.'";
    case POST_KETTLE:
        p->hp = 100;
        g->mana = g->energy = 100;
        g->sound = RUSTLE;
        return "Brock's kettle, still hot. The mug says WORLD'S OKAYEST WARDEN. Health, stamina and "
               "mana restored.";
    case HOLLOW_STUMP:
        return hoard(g, STUMP_HOARD, 20, SKY_GLASS, 2,
                     "Deep inside the stump. 20 coins and two pieces of sky glass. A very "
                     "small sign says 'Squirrel's. Please ask.' You ask. Nobody minds.",
                     "Only the small sign is left. It has been changed to 'Squirrel's. Thank you.'");
    case LOST_CART:
        return hoard(g, CART_HOARD, 30, NECTAR, 1,
                     "A peddler's cart, grown over years ago. 30 coins, a bottle of cordial and a "
                     "list. 'Things to do today. 1. Go round the wood, NOT through it.'",
                     "The cart is empty. Number one on the list has been underlined.");
    case HEDGE_BED:
        if (p->briar & BRAMBLE_STEP && p->court & SENT_WORD)
            return "Old Hedge has put his roots down, and there are roses on him. The thorn with the "
                   "little crown has dropped off. There's a bud there now.";
        if (p->briar & BRAMBLE_STEP)
            return "Old Hedge has put his roots down, and there are roses on him. The thorn with "
                   "the little crown points further in, where the wood is darkest.";
        p->briar |= BRAMBLE_STEP;
        g->save = 1;
        g->sound = TRUE_NOTE;
        return "He leaves you a bramble. It curls round your boot. Bramble step! Dodge a blow "
               "close up and it snags whoever swung. One thorn has a crown cut in it.";
    default:
        return NULL;
    }
}
