#include "game.h"
#include "roster.h"
#include "earnings.h"

bool hollowFoe(int n) {
    return n >= HOLLOW_FOES && n < HOLLOW_FOES + HOLLOWS;
}
int cluesRead(const Save *p, int k) {
    unsigned b = p->second / CLUE >> (k * TRAIL_CLUES) & 7;
    return b & 4 ? 3 : b & 2 ? 2 : b & 1;
}
bool settledIt(const Save *p, int k) {
    return p->second & (unsigned)SETTLED_IT << k;
}
bool thanked(const Save *p, int k) {
    return p->thanks & (unsigned)THANKED << k;
}
int nuisancesThanked(const Save *p) {
    int n = 0;
    for (int k = 0; k < HOLLOWS; k++)
        n += thanked(p, k);
    return n;
}
bool secondOpen(const Save *p) { // Dot wants somebody who's done one already
    return huntsPaid(p) > 0;
}
bool knowsLull(const Save *p) {
    return p->second & READ_SECOND;
}
int lullCost(const Save *p) {
    return thanked(p, THE_SPOUT) ? 9 : LULL_COST;
}
bool validSecond(const Save *p) {
    unsigned s = p->second, t = p->thanks;
    int here = hollowOf(p->area);
    if (s & ~(unsigned)SECOND_BITS || t & ~(unsigned)THANKS_BITS || (here >= 0 && !(s & (unsigned)ENTERED_HOLLOW << here)))
        return false;
    if ((s || t) && (!(s & READ_SECOND) || !secondOpen(p)))
        return false;
    for (int k = 0; k < HOLLOWS; k++) {
        unsigned c = s / CLUE >> (k * TRAIL_CLUES) & 7;
        bool in = s & (unsigned)ENTERED_HOLLOW << k, saw = s & (unsigned)SAW_NUISANCE << k, done = settledIt(p, k), sang = s & (unsigned)SANG_IT << k;
        if (c & (c + 1) || (in && c != 7) || (saw && !in) || (done && !saw) || (sang && !done) || (thanked(p, k) && !done) || (t & (unsigned)TUCKED_AWAY << k && !in))
            return false;
    }
    return true;
}
bool hollowOpen(const Save *p, int site) {
    if (site == SECOND_BOOK)
        return secondOpen(p);
    if (site >= FIRST_CLUE && site < FIRST_CLUE + HOLLOWS * TRAIL_CLUES) {
        int k = (site - FIRST_CLUE) / TRAIL_CLUES;
        return knowsLull(p) && cluesRead(p, k) >= (site - FIRST_CLUE) % TRAIL_CLUES;
    }
    if (site >= HOLLOW_GATE && site < HOLLOW_GATE + HOLLOWS)
        return cluesRead(p, site - HOLLOW_GATE) == TRAIL_CLUES;
    if (site >= HOLLOW_DOOR && site < HOLLOW_DOOR + LAIR_PROPS)
        return !settledIt(p, THE_DRAUGHT);
    if (site >= HARP_PEG && site < HARP_PEG + PEGS_ROUND)
        return !settledIt(p, TANGLE_HARP);
    if (site >= HOLLOW_REST && site < HOLLOW_REST + HOLLOWS)
        return settledIt(p, site - HOLLOW_REST);
    return true;
}
// The nearest trail that's been started, or else the nearest one there is. Anywhere new comes last.
int nextNuisance(const Save *p) {
    int best = -1;
    float near = 1e9f;
    for (int k = 0; k < HOLLOWS; k++) {
        if (settledIt(p, k))
            continue;
        float d = (beenTo(p, farStopOf(nuisances[k].land)) ? 0 : 2000) + (nuisances[k].land == p->area || nuisances[k].area == p->area ? 0 : 1000 + k) - 300 * (cluesRead(p, k) > 0);
        if (d < near)
            near = d, best = k;
    }
    return best;
}
int secondSite(const Save *p) {
    if (!knowsLull(p))
        return SECOND_BOOK;
    int k = nextNuisance(p);
    for (int i = 0; i < HOLLOWS; i++) // It'll keep, if you'd sooner do another first
        if (settledIt(p, i) && !thanked(p, i) && p->area == OWLHOLD)
            return SECOND_BOOK;
    if (k < 0)
        return SECOND_BOOK;
    int read = cluesRead(p, k);
    return read < TRAIL_CLUES ? FIRST_CLUE + k * TRAIL_CLUES + read : HOLLOW_GATE + k;
}
const Task *hollowTask(const Save *p) { // Inside one
    return roadTo(p->area, FIELD);
}

void wakeHollow(Game *g) {
    memset(&g->hollow, 0, sizeof g->hollow);
    for (int k = 0; k < HOLLOWS; k++) {
        const Encounter *e = encounters + HOLLOW_FOES + k;
        bool gone = g->p.area != e->area || settledIt(&g->p, k);
        g->enemy[HOLLOW_FOES + k] = (Enemy){.x = e->x, .z = e->z, .hp = gone ? 0 : e->hp, .yaw = PI, .state = PATROL};
    }
}
bool overDrain(float x, float z) {
    for (int i = 0; i < LAIR_PROPS; i++)
        if (dist(x - hollowProps[THE_SPOUT][i].x, z - hollowProps[THE_SPOUT][i].z) < 1.6f)
            return true;
    return false;
}
int hollowBlow(Game *g, int n, int amount) {
    const Enemy *e = g->enemy + n;
    const char *why = NULL;
    if (behindLine(g, n)) {
        if (!g->notice)
            note(g, "The gold line works both ways");
        return 0;
    }
    if (e->stun)
        return amount + amount / 3;
    switch (encounters[n].kind) {
    case HARROW: {
        float x = g->p.x - e->x, z = g->p.z - e->z;
        if (x * sinf(e->yaw) + z * cosf(e->yaw) < .2f * dist(x, z))
            return amount;
        why = "All teeth in front   /   Let it run into the hay";
        break;
    }
    case SPOUT:
        if (e->chill)
            return amount;
        why = "Splash!   /   Get it over a drain";
        break;
    case DRAUGHT:
        if (e->state == RECOVER && e->wait)
            return amount;
        why = "Only a scarf   /   Shut a door when it's close";
        break;
    default:
        why = "Twang!   /   Turn the peg that shines";
    }
    if (!g->notice)
        note(g, why);
    return amount > 6 ? amount / 3 : 1;
}
static void settleIt(Game *g, int n, bool sung) {
    static const char *const how[HOLLOWS] = {"Old Harrow stops", "The Spout runs dry", "The Draught drops", "The last string's quiet"};
    Save *p = &g->p;
    int k = n - HOLLOW_FOES, xp = p->xp, gold = p->gold;
    Enemy *e = g->enemy + n;
    e->hp = e->drive = e->wave = e->wind = e->pulse = 0;
    e->fading = STILL_TICKS;
    for (int i = 0; i < PROJECTILES; i++)
        if (g->fight.shots[i].owner >= 0)
            g->fight.shots[i].left = 0;
    memset(g->hollow.furrow, 0, sizeof g->hollow.furrow);
    p->second |= (unsigned)(SAW_NUISANCE | SETTLED_IT | (sung ? SANG_IT : 0)) << k;
    bookmark(g, nuisances[k].page);
    gainExperience(p, 45);
    giveCoins(g, 40);
    g->save = 1;
    g->sound = sung ? TRUE_NOTE : DEEP_BELL;
    char line[80];
    if (sung)
        snprintf(line, sizeof line, "%s is fast asleep", nuisances[k].name);
    else
        snprintf(line, sizeof line, "%s", how[k]);
    appendEarnings(line, sizeof line, p->xp - xp, p->gold - gold);
    note(g, line);
}
void hollowWon(Game *g, int n) {
    settleIt(g, n, false);
}
// What it does next is always the same three things in the same order.
void nuisanceMood(Game *g, int n, float d) {
    Enemy *e = g->enemy + n;
    int turn = e->attacks % 3;
    e->pulse = e->move = 0;
    switch (encounters[n].kind) {
    case HARROW: // Two runs, and then it stamps
        e->pulse = turn == 2 && d < 6;
        e->move = e->pulse ? 0 : CLOCK_RUSH;
        break;
    case SPOUT: // It has to come over for the first one, which is when it can be led across a drain
        e->pulse = turn == 2;
        e->move = turn == 1 ? BLOTS : 0;
        break;
    case DRAUGHT:
        e->pulse = turn == 2 && d < 6;
        e->move = turn == 1 ? BLOTS : 0;
        break;
    default:
        e->pulse = 1;
    }
}
// How many times a string goes round before it stops
int echoesOf(const Game *g, int n) {
    int kind = encounters[n].kind;
    return kind == BIG_CAP ? 1 : kind == HARP ? g->opt.mode ? (g->enemy[n].attacks - 1) % 3 : (g->enemy[n].attacks - 1) % 2 : 0;
}
static void plowing(Game *g) {
    Hollow *h = &g->hollow;
    Enemy *e = g->enemy + HOLLOW_FOES + OLD_HARROW;
    if (e->hp > 0 && e->drive && ++h->since >= 5) {
        h->since = 0;
        h->furrow[h->next] = (Furrow){{e->x, e->z}, SPROUT_TICKS};
        h->next = (h->next + 1) % FURROWS;
    }
    for (int i = 0; i < FURROWS; i++) { // Turnips. They come up all at once, and rather hard
        Furrow *f = h->furrow + i;
        if (!f->left)
            continue;
        if (--f->left != SPROUT_UP)
            continue;
        g->sound = WOOD_LOW;
        if (dist(f->at.x - g->p.x, f->at.z - g->p.z) < .75f && g->y < .35f && inDanger(&g->p))
            hurt(g, HOLLOW_FOES + OLD_HARROW, true);
    }
}
static void gurgle(Game *g) {
    Enemy *e = g->enemy + HOLLOW_FOES + THE_SPOUT;
    if (e->hp <= 0 || e->stun || e->steady || !overDrain(e->x, e->z))
        return;
    e->steady = GURGLE + 260;
    e->stun = GURGLE;
    e->wind = e->wave = e->drive = 0;
    e->state = RECOVER;
    g->sound = WHIRL;
    impact(g, e->x, e->z, .3f, 0x7fd6f0, 3);
    note(g, "Glug!   Down the drain it goes   /   Now!");
}
void hollowTick(Game *g) {
    Save *p = &g->p;
    Hollow *h = &g->hollow;
    h->song -= h->song > 0;
    int k = hollowOf(p->area);
    if (g->page != PLAY || k < 0)
        return;
    for (int i = 0; i < LAIR_PROPS; i++)
        h->door[i] -= h->door[i] > 0;
    if (k == OLD_HARROW)
        plowing(g);
    if (k == THE_SPOUT)
        gurgle(g);
    const Enemy *e = g->enemy + HOLLOW_FOES + k;
    unsigned saw = (unsigned)SAW_NUISANCE << k;
    if (e->hp <= 0 || p->second & saw || dist(e->x - p->x, e->z - p->z) > 13 || !clear(p->area, p->x, p->z, e->x, e->z))
        return;
    p->second |= saw;
    bookmark(g, nuisances[k].page);
    g->save = 1;
}

// Dot's song. Whatever's tired goes to sleep. Whatever isn't, yawns.
bool tired(const Game *g, int n) {
    if (!hostile(g, n) || behindLine(g, n) || (bigFoe(n) && !hollowFoe(n)) || (is(encounters[n].kind, LEADER) && !hollowFoe(n)) || encounters[n].kind == OLD_CORD || n == CAPTAIN || n == VESPER || (n >= BOLT && n <= ROOK) || n == BRASS_KEEPER)
        return false;
    return g->enemy[n].hp * 5 <= encounters[n].hp * (bigFoe(n) ? 2 : 3);
}
int nearTired(const Game *g) {
    int best = -1;
    float near = LULL_REACH;
    for (FoeList local = foesIn(g->p.area); local.at != local.end; ++local.at) {
        int n = *local.at;
        float d = dist(g->enemy[n].x - g->p.x, g->enemy[n].z - g->p.z);
        if (d < near && tired(g, n) && clear(g->p.area, g->p.x, g->p.z, g->enemy[n].x, g->enemy[n].z))
            near = d, best = n;
    }
    return best;
}
bool askLull(Game *g, Cmd c) {
    const Save *p = &g->p;
    if (!(c.held & L) || !knowsLull(p) || !p->weapon || p->riding || g->parade.active || nearTired(g) < 0)
        return false;
    g->fight.askLull = true;
    return true;
}
void lullSpell(Game *g) {
    Save *p = &g->p;
    int slept = 0;
    g->hollow.song = 90;
    g->sound = CHIME;
    for (FoeList local = foesIn(g->p.area); local.at != local.end; ++local.at) {
        int n = *local.at;
        Enemy *e = g->enemy + n;
        if (!tired(g, n) || dist(e->x - p->x, e->z - p->z) > LULL_REACH + species[encounters[n].kind].radius || !clear(p->area, p->x, p->z, e->x, e->z))
            continue;
        slept++;
        impact(g, e->x, e->z, targetHeight(encounters[n].kind), 0xffd9f0, 2);
        if (hollowFoe(n)) {
            settleIt(g, n, true);
            train(g, SORCERY, 8);
            continue;
        }
        e->hp = 1; // The same as beating it, and nobody's been hit
        e->stun = 30;
        strike(g, n, STAFF, 12);
    }
    if (slept)
        g->fight.conflict = 60;
    else if (!g->notice)
        note(g, "It yawns, but it isn't tired enough");
}

static const char *secondBook(Game *g) {
    static const char *const talk[] = {"DOT'S BOOK. Four in it, and four ticks. The next page says 'I am looking for number five. Do not tell Brock.'",
                                       "DOT'S BOOK. She's drawn all four of them asleep, in a row, under one blanket. The harp has a teddy."};
    Save *p = &g->p;
    g->sound = RUSTLE;
    if (!(p->second & READ_SECOND)) {
        p->second |= READ_SECOND;
        g->save = 1;
        followSpot(g, secondSite(p));
        g->sound = TRUE_NOTE;
        return "THINGS THAT WANT SETTLING, by DOT. 'Four. When one gets tired you can sing it my song and it goes to sleep. It goes hmm, hmm, HMMM. L1 + A.'";
    }
    for (int k = 0; k < HOLLOWS; k++)
        if (settledIt(p, k) && !thanked(p, k)) {
            // Her keepsake never waits for room in a purse. Coins that
            // won't fit go in the big book on the next stand.
            static char page[160];
            unsigned before = p->huntPay;
            p->thanks |= (unsigned)THANKED << k;
            setAside(g, &p->huntPay, DOT_COINS);
            g->sound = TRUE_NOTE;
            unsigned kept = p->huntPay - before;
            if (!kept)
                return nuisances[k].paid;
            snprintf(page, sizeof page, "%s Purse full. Brock has %u for you.", nuisances[k].paid, kept);
            return page;
        }
    for (int i = 0; i < HOLLOWS; i++) {
        int k = (g->tick / 60 + i) % HOLLOWS;
        if (!settledIt(p, k))
            return nuisances[k].notice;
    }
    return talk[g->tick / 60 % COUNT(talk)];
}
static const char *shutDoor(Game *g, int i) {
    Enemy *e = g->enemy + HOLLOW_FOES + THE_DRAUGHT;
    if (g->hollow.door[i])
        return NULL;
    g->hollow.door[i] = DOOR_SHUT;
    g->sound = WOOD_LOW;
    const Point *d = hollowProps[THE_DRAUGHT] + i;
    if (e->hp > 0 && dist(e->x - d->x, e->z - d->z) < 4.6f && !e->steady) {
        e->steady = DOOR_SHUT + 200;
        e->stun = DOOR_SHUT;
        e->wind = e->drive = e->wave = 0;
        e->state = RECOVER;
        note(g, "Slam!   The scarves all drop   /   Now!");
    } else
        note(g, "Slam!   /   Wait till it's closer");
    return NULL;
}
static const char *turnPeg(Game *g, int i) {
    Hollow *h = &g->hollow;
    Enemy *e = g->enemy + HOLLOW_FOES + TANGLE_HARP;
    if (e->hp <= 0 || e->stun)
        return NULL;
    if (i != h->peg) {
        g->sound = TONE_LOW;
        note(g, "Plonk   /   Not that one. Look for the light");
        return NULL;
    }
    g->sound = TONE_HIGH;
    h->peg = (h->peg + 1 + (h->quiet + g->tick / 7) % 2) % PEGS_ROUND;
    if (++h->quiet < 3) {
        note(g, h->quiet == 1 ? "One string's quiet   /   Two to go" : "Two strings   /   One to go");
        return NULL;
    }
    h->quiet = 0;
    e->stun = SLUMP;
    e->wind = e->wave = 0;
    e->state = RECOVER;
    g->sound = BELL;
    note(g, "It's all in a tangle!   /   Now!");
    return NULL;
}
static const char *tucked(Game *g, int k) {
    static const struct {
        int coins, item, count;
        const char *line, *empty;
    } find[HOLLOWS] = {
        {25, COMB, 1, "Under the hedge there's a lunch, still wrapped. The apple's gone, but there's a pot of honey and 25 coins for the bus. There isn't a bus.", "Only the wrapper. It says 'Back soon' on it."},
        {30, SKY_GLASS, 2, "The bottom of the pool is all wishes. Somebody has swept 30 coins and two bits of sky glass into a corner, to be tidy.", "The rest are other people's wishes. You leave them where they are."},
        {30, NECTAR, 1, "A picnic basket, frozen shut. Inside there's 30 coins, a bottle of cordial and a card. 'Shut the door, love, there's a draught.'", "It's empty, but the card's still there."},
        {35, SKY_GLASS, 2, "The harpist's stool. The lid lifts up. 35 coins, two bits of sky glass, and the last page of a tune.", "The stool's empty. You try sitting on it. It creaks in tune."}};
    return takeHoard(g, &g->p.thanks, (unsigned)TUCKED_AWAY << k, find[k].coins,
                     find[k].item, find[k].count, find[k].line, find[k].empty);
}
const char *hollowVisit(Game *g, int site) {
    Save *p = &g->p;
    if (site >= FIRST_CLUE && site < FIRST_CLUE + HOLLOWS * TRAIL_CLUES) {
        int k = (site - FIRST_CLUE) / TRAIL_CLUES, i = (site - FIRST_CLUE) % TRAIL_CLUES;
        g->sound = RUSTLE;
        if (cluesRead(p, k) == i) {
            p->second |= (unsigned)CLUE << (k * TRAIL_CLUES + i);
            g->save = 1;
            // On to the next one, or the gate
            followSpot(g, i == TRAIL_CLUES - 1 ? HOLLOW_GATE + k : site + 1);
            g->sound = i == TRAIL_CLUES - 1 ? TONE_LOW : CHIME;
        }
        return nuisances[k].clue[i];
    }
    if (site >= HOLLOW_GATE && site < HOLLOW_GATE + HOLLOWS) {
        int k = site - HOLLOW_GATE;
        unsigned in = (unsigned)ENTERED_HOLLOW << k;
        g->save |= !(p->second & in);
        p->second |= in;
        vaultArrival(g, HOLLOW_OUT + k, 0, 1);
        wakeHollow(g);
        g->pitch = .06f;
        char line[80];
        snprintf(line, sizeof line, settledIt(p, k) ? "%s   /   All quiet" : "%s   /   Danger past the gold line", places[p->area].name);
        note(g, line);
        return NULL;
    }
    if (site >= HOLLOW_OUT && site < HOLLOW_OUT + HOLLOWS) {
        vaultArrival(g, HOLLOW_GATE + site - HOLLOW_OUT, 0, -1);
        if (settledIt(p, site - HOLLOW_OUT) && !thanked(p, site - HOLLOW_OUT))
            followSpot(g, SECOND_BOOK); // Dot would like to know
        note(g, places[p->area].name);
        return NULL;
    }
    if (site >= HOLLOW_LAMP && site < HOLLOW_LAMP + HOLLOWS) {
        p->hp = 100;
        g->mana = g->energy = 100;
        g->sound = RUSTLE;
        return "A lamp, a flask and a sign in crayon. 'SAFE HERE. I checked. DOT.' Health, stamina and mana restored.";
    }
    if (site >= HOLLOW_FIND && site < HOLLOW_FIND + HOLLOWS)
        return tucked(g, site - HOLLOW_FIND);
    if (site >= HOLLOW_REST && site < HOLLOW_REST + HOLLOWS) {
        g->sound = CHIME;
        return nuisances[site - HOLLOW_REST].asleep;
    }
    if (site >= HOLLOW_DOOR && site < HOLLOW_DOOR + LAIR_PROPS)
        return shutDoor(g, site - HOLLOW_DOOR);
    if (site >= HARP_PEG && site < HARP_PEG + PEGS_ROUND)
        return turnPeg(g, site - HARP_PEG);
    return site == SECOND_BOOK ? secondBook(g) : NULL;
}
