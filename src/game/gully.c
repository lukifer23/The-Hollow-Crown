#include "game.h"
#include "earnings.h"

bool gullySettled(const Save *p) {
    return p->gully & (BEAT_MA | HAD_SUPPER);
}
int gaveBack(const Save *p) {
    return p->gully / GAVE_BACK & 7;
}
bool gullyDone(const Save *p) {
    return gaveBack(p) == BORROWED;
}
bool validGully(const Save *p) {
    unsigned k = p->gully;
    if (k & ~(unsigned)GULLY_BITS || (p->area == GULLY && !(k & ENTERED_GULLY)))
        return false;
    if ((k & ~(unsigned)READ_GULLY && !(k & READ_GULLY)) || (k & ~(unsigned)(READ_GULLY | ENTERED_GULLY) && !(k & ENTERED_GULLY)))
        return false;
    for (int i = 0; i < 4; i++)
        if (k & (unsigned)BEAT_SNAFFLER << i && !(k & (unsigned)SAW_SNAFFLER << i))
            return false;
    if (k & HAD_SUPPER && (!(k & MET_POCKET) || k & BEAT_MA)) // One or the other
        return false;
    return gaveBack(p) <= BORROWED && (!gaveBack(p) || gullySettled(p));
}
bool gullyOpen(const Save *p, int site) {
    if (site == HEAP || site == MA_STAND)
        return gullySettled(p);
    if (site >= PEG && site < PEG + PEGS)
        return !gullySettled(p);
    return true;
}

const Task *gullyTask(const Save *p) {
    static const Task hello = {0, POCKET, "Say hello to the lookout"}, home = {0, HEAP, "Send everything home"};
    return !gullySettled(p) ? p->gully & MET_POCKET ? roadTo(GULLY, FIELD) : &hello : gullyDone(p) ? roadTo(GULLY, FIELD) : &home;
}
bool gullyFoe(int n) {
    return n >= GULLY_FOES && n < GULLY_END;
}
void wakeGully(Game *g) {
    memset(g->sheets, 0, sizeof g->sheets);
    for (int n = GULLY_FOES; n < GULLY_END; n++) {
        const Encounter *e = encounters + n;
        // Once they've said sorry, they've said sorry. The stones don't speak English.
        bool gone = g->p.area != GULLY || n >= MA_GANG || (gullySettled(&g->p) && e->kind != GRUMBLE);
        g->enemy[n] = (Enemy){.x = e->x, .z = e->z, .hp = gone ? 0 : e->hp, .yaw = PI, .state = PATROL};
    }
}
// They can't help it. Every good swing is followed by a small dance.
bool showingOff(const Game *g, int n) {
    int kind = encounters[n].kind;
    return (kind == SNAFFLER || kind == SLINGER) && g->enemy[n].state == RECOVER && g->enemy[n].wait > 0;
}
int gullyBlow(Game *g, int n, int amount) {
    const Enemy *e = g->enemy + n;
    int kind = encounters[n].kind;
    if (behindLine(g, n)) {
        if (!g->notice)
            note(g, "The gold line works both ways");
        return 0;
    }
    if (showingOff(g, n))
        return amount + amount / 2;
    if (kind == GRUMBLE && !e->stun) {
        if (!g->notice)
            note(g, "Solid rock   /   Let it run into something");
        return amount > 5 ? amount / 3 : 1;
    }
    if (kind == MA_SNAFFLE && !e->stun) {
        if (!g->notice)
            note(g, "She's got an apron like a door   /   Try a washing line");
        return amount > 3 ? amount * 2 / 3 : amount;
    }
    return amount;
}
static int leafOf(int kind) {
    return LEAF_SNAFFLER + kind - SNAFFLER;
}
static void settle(Game *g, const char *how) {
    Save *p = &g->p;
    int xp = p->xp, gold = p->gold;
    for (int i = 0; i < PROJECTILES; i++)
        if (g->fight.shots[i].owner >= 0)
            g->fight.shots[i].left = 0;
    for (int n = GULLY_FOES; n < GULLY_END; n++)
        if (encounters[n].kind != GRUMBLE && g->enemy[n].hp > 0) {
            g->enemy[n].hp = g->enemy[n].drive = g->enemy[n].wind = g->enemy[n].wave = 0;
            g->enemy[n].fading = STILL_TICKS;
        }
    gainExperience(p, 80);
    p->gold = p->gold > 9939 ? 9999 : p->gold + 60;
    g->save = 1;
    g->sound = TRUE_NOTE;
    char line[80];
    snprintf(line, sizeof line, "%s", how);
    appendEarnings(line, sizeof line, p->xp - xp, p->gold - gold);
    note(g, line);
}
void gullyWon(Game *g, int n) {
    Save *p = &g->p;
    int kind = encounters[n].kind, xp = p->xp, gold = p->gold;
    g->enemy[n].drive = g->enemy[n].wave = 0;
    p->gully |= (unsigned)(SAW_SNAFFLER | BEAT_SNAFFLER) << (kind - SNAFFLER);
    bookmark(g, leafOf(kind));
    g->save = 1;
    if (kind == MA_SNAFFLE) {
        settle(g, "Ma sits down and says sorry");
        return;
    }
    gainExperience(p, 5);
    p->gold = p->gold > 9997 ? 9999 : p->gold + 2;
    g->sound = CHIME;
    char line[80];
    snprintf(line, sizeof line, "%s", kind == SNAFFLER ? "Snaffler runs home to Ma" : kind == SLINGER ? "Slinger's out of mud" : "Grumblestone nods off");
    appendEarnings(line, sizeof line, p->xp - xp, p->gold - gold);
    note(g, line);
}
// The paddle, then three wet socks, then the paddle on the floor.
void washdayMood(Game *g, int n, float d) {
    Enemy *e = g->enemy + n;
    int turn = e->attacks % 3;
    e->pulse = turn == 2 && d < 8;
    e->move = turn == 1 ? BLOTS : 0; // For the rest she has to come over, and there's washing in the way.
}
// One shout, when she's had about enough.
static void callFamily(Game *g) {
    Enemy *e = g->enemy + MA_FOE;
    if (e->toy || e->hp <= 0 || e->hp > encounters[MA_FOE].hp / 2)
        return;
    e->toy = 1;
    for (int k = MA_GANG; k < GULLY_END; k++) {
        const Encounter *d = encounters + k;
        g->enemy[k] = (Enemy){.x = d->x, .z = d->z, .hp = d->hp, .yaw = PI, .state = CHASE, .memory = 174, .last = {g->p.x, g->p.z}, .wait = 60 + 60 * (k - MA_GANG)};
        impact(g, d->x, d->z, .8f, 0xf4ead2, 3);
    }
    note(g, "Ma shouts for the twins!");
    g->sound = TONE_HIGH;
}
// Pull the peg, and whoever's under the sheet has to find their way out.
static const char *pullPeg(Game *g, int i) {
    if (g->sheets[i])
        return NULL;
    g->sheets[i] = SHEET_DOWN;
    g->sound = WHIRL;
    int caught = 0;
    for (int n = GULLY_FOES; n < GULLY_END; n++) {
        Enemy *e = g->enemy + n;
        if (!hostile(g, n) || encounters[n].kind == GRUMBLE || dist(e->x - washLines[i].x, e->z - washLines[i].z) > SHEET_REACH)
            continue;
        e->stun = encounters[n].kind == MA_SNAFFLE ? TUCKED_UP : TUCKED_UP + 60;
        e->wind = e->drive = e->wave = e->pulse = 0;
        e->state = RECOVER;
        caught |= encounters[n].kind == MA_SNAFFLE ? 2 : 1;
    }
    note(g, caught & 2 ? "Ma's under a wet sheet!   /   Now!" : caught ? "Got one!   /   Now!" : "Down it comes   /   Wait till she's underneath");
    return NULL;
}
void gullyTick(Game *g) {
    Save *p = &g->p;
    if (g->page != PLAY || p->area != GULLY)
        return;
    for (int i = 0; i < PEGS; i++)
        g->sheets[i] -= g->sheets[i] > 0;
    callFamily(g);
    for (int n = GULLY_FOES; n < GULLY_END; n++) {
        const Enemy *e = g->enemy + n;
        int kind = encounters[n].kind;
        unsigned saw = (unsigned)SAW_SNAFFLER << (kind - SNAFFLER);
        if (e->hp <= 0 || p->gully & saw || dist(e->x - p->x, e->z - p->z) > 9 || !clear(p->area, p->x, p->z, e->x, e->z))
            continue;
        p->gully |= saw;
        bookmark(g, leafOf(kind));
        g->save = 1;
    }
}

static const char *pocket(Game *g) {
    Save *p = &g->p;
    g->sound = CHIME;
    if (gullyDone(p))
        return "Ma says I can't be lookout any more, because we WANT people to come. So I'm doing it backwards. I shout when it's you.";
    if (gullySettled(p))
        return "Are you staying? Ma's got the big pan out. She says you're to give everybody's things back, and I'm to say please.";
    if (!(p->gully & MET_POCKET)) {
        p->gully |= MET_POCKET;
        g->save = 1;
        return "HALT! I'm Pocket. I'm the lookout. Ma's cross because nobody EVER comes to supper. Have you got a hot supper? She'd stop being cross for that.";
    }
    if (!changeStock(p, SUPPER, -1))
        return "No supper? You can cook one at home. Trout's nice. Then nobody has to hit anybody, and I can have the tail.";
    p->gully |= HAD_SUPPER | SAW_SNAFFLER | SAW_SLINGER | SAW_MA;
    for (int i = LEAF_SNAFFLER; i <= LEAF_MA; i++)
        if (i != LEAF_GRUMBLE)
            bookmark(g, i);
    settle(g, "Supper with the Snaffles");
    return "Pocket runs off with it. There's a lot of noise, and then there isn't any. 'MA SAYS COME IN! MA SAYS SORRY! MA SAYS WIPE YOUR FEET!'";
}
static const char *heap(Game *g) {
    static const char *const home[BORROWED] = {
        "Marn's best rolling pin. It's off home to Brindlewick under a very small arm. Marn sends 12 coins and a bun. The bun's been snaffled.",
        "Tansy's blue cup. She thought she'd counted wrong. A Snaffler carries it to Bellbough in both hands. 12 coins come back.",
        "Nub's left glove. Nub's been wearing two right ones since spring. 12 coins, and a very warm handshake.",
        "Posy's tea cozy, all the way from King's Rest. Nobody will say how they got it. 12 coins, and Posy's pot is warm again.",
        "And one odd sock. Yara's! That's everything. Ma starches your coat for you, so stiff that knocks land softer from now on."};
    static const char *const faraway = "A tea cozy, all the way from a city nobody will name. 12 coins come back, and somewhere a long way off somebody's teapot is warm again.";
    Save *p = &g->p;
    int n = gaveBack(p);
    if (n == BORROWED)
        return "There's nothing left but a sign. It says HEAP in chalk, and underneath, SORRY.";
    p->gully += GAVE_BACK;
    p->gold = p->gold > 9987 ? 9999 : p->gold + 12;
    g->save = 1;
    g->sound = n == BORROWED - 1 ? TRUE_NOTE : CHIME;
    return n == 3 && !beenTo(p, MAP_CITY) ? faraway : home[n];
}
static const char *maSays(Game *g) {
    const Save *p = &g->p;
    g->sound = RUSTLE;
    if (!gullyDone(p))
        return p->gully & HAD_SUPPER ? "That was a lovely bit of supper. Now then. Everything in that heap belongs to somebody. You know where they all live, don't you, pet?"
                                     : "I'm sorry, pet. I was only cross. Everything in that heap belongs to somebody. You know where they all live, don't you?";
    static const char *const talk[] = {"SNAFFLE AND CHILDREN, WASHING. We only take things if you ask us to now. Then we bring them BACK. It's ever so clever.",
                                       "I've done six sheets, nine shirts and a dragon's hat. She said keep it warm, so I've ironed it twice.",
                                       "There's a pan on if you're stopping. There's always a pan on. That's all I ever wanted, really."};
    return talk[g->tick / 60 % COUNT(talk)];
}
const char *gullyVisit(Game *g, int site) {
    Save *p = &g->p;
    unsigned k = p->gully;
    switch (site) {
    case GULLY_GATE:
        if (!(k & READ_GULLY)) {
            p->gully |= READ_GULLY;
            g->save = 1;
            g->sound = TONE_LOW;
            return "DANGER. Snaffles. They take things, and they throw mud. You never need to go in. If you do, take a hot supper. Trust me.   - Yara";
        }
        p->gully |= ENTERED_GULLY;
        g->save |= !(k & ENTERED_GULLY);
        vaultArrival(g, GULLY_OUT, 0, 1);
        wakeGully(g);
        g->pitch = .06f;
        note(g, gullySettled(p) ? "Snaffle Gully   /   Mind the stones" : "Snaffle Gully   /   Danger past the gold line");
        return NULL;
    case GULLY_OUT:
        vaultArrival(g, GULLY_GATE, 0, -1);
        note(g, places[p->area].name);
        return NULL;
    case GULLY_LAMP:
        p->hp = 100;
        g->mana = g->energy = 100;
        g->sound = RUSTLE;
        return "Somebody's left a lamp, a blanket and half a biscuit. The Snaffles never touch it. It's nailed down. Health, stamina and mana restored.";
    case POCKET:
        return pocket(g);
    case HEAP:
        return heap(g);
    case MA_STAND:
        return maSays(g);
    case GULLY_CHEST: {
        Save next = *p;
        if (k & GULLY_HOARD)
            return "Socks. Not one of them matches. You close the lid quietly.";
        if (!changeStock(&next, SKY_GLASS, 2))
            return "There's something good under the socks, but your bag is full. It'll keep.";
        next.gully |= GULLY_HOARD;
        next.gold = next.gold > 9954 ? 9999 : next.gold + 45;
        *p = next;
        g->save = 1;
        g->sound = CHIME;
        return "It's all socks. Under the socks there's a jar marked HOLIDAY MONEY. 45 coins and two bits of sky glass. They never did go.";
    }
    default:
        return site >= PEG && site < PEG + PEGS ? pullPeg(g, site - PEG) : NULL;
    }
}
