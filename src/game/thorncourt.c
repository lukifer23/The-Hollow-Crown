#include "game.h"

bool courtFoe(int n) {
    return n >= KING_FOE && n < COURT_END;
}
bool validCourt(const Save *p) {
    unsigned k = p->court;
    if (k & ~(unsigned)COURT_BITS)
        return false;
    if (p->area == THORN_COURT && !(k & ENTERED_COURT))
        return false;
    if (k && !(k & ENTERED_COURT))
        return false;
    if (k && huntsPaid(p) < QUARRIES)
        return false;
    return (!(k & BEAT_KING) || (k & SAW_KING)) && (!(k & SENT_WORD) || (k & BEAT_KING)) &&
           (!(k & PAID_KING) || (k & SENT_WORD));
}
bool courtOpen(const Save *p, int site) {
    if (site == THORN_DOOR)
        return huntsPaid(p) == QUARRIES;
    if (site == THORN_THRONE)
        return p->court & BEAT_KING;
    return true;
}
const Task *courtTask(const Save *p) {
    static const Task word = {0, THORN_THRONE, "Go and talk to him"};
    static const Task cords = {0, THORN_THRONE, "Cut his three cords"};
    return p->court & SENT_WORD   ? roadTo(THORN_COURT, FIELD)
           : p->court & BEAT_KING ? &word
           : p->court & SAW_KING  ? &cords
                                  : roadTo(THORN_COURT, FIELD);
}
int cordsLeft(const Game *g) {
    int n = 0;
    for (int k = CORD_FOES; k < COURT_GANG; k++)
        n += g->enemy[k].hp > 0;
    return n;
}
void wakeCourt(Game *g) {
    for (int n = KING_FOE; n < COURT_END; n++) {
        const Encounter *e = encounters + n;
        bool gone = g->p.area != THORN_COURT || n >= COURT_GANG || (g->p.court & BEAT_KING);
        g->enemy[n] = (Enemy){.x = e->x, .z = e->z, .hp = gone ? 0 : e->hp, .yaw = PI, .state = PATROL};
    }
}
// The order holds him up. Every cord cut lets go of him for a moment.
int courtBlow(Game *g, int n, int amount) {
    const Enemy *e = g->enemy + n;
    if (behindLine(g, n)) {
        if (!g->notice)
            note(g, "The gold line works both ways");
        return 0;
    }
    if (encounters[n].kind != BRIAR_KING || !cordsLeft(g))
        return amount;
    if (!e->stun) {
        if (!g->notice)
            note(g, "The cords hold him up   /   Cut one");
        amount = amount > 9 ? amount / 5 : 1;
    }
    return amount < e->hp ? amount : e->hp - 1;
}
static void gang(Game *g) {
    for (int k = COURT_GANG; k < COURT_END; k++) {
        const Encounter *d = encounters + k;
        g->enemy[k] = (Enemy){.x = d->x, .z = d->z, .hp = d->hp, .yaw = PI, .state = CHASE, .memory = 174,
                              .last = {g->p.x, g->p.z}, .wait = 130 + 50 * (k - COURT_GANG)};
        impact(g, d->x, d->z, .8f, 0xe8c66a, 3);
    }
}
void courtWon(Game *g, int n) {
    Save *p = &g->p;
    Enemy *king = g->enemy + KING_FOE;
    int kind = encounters[n].kind;
    g->save = 1;
    if (kind == OLD_CORD) {
        int left = cordsLeft(g);
        king->stun = TIRED;
        king->wind = king->wave = king->drive = 0;
        king->state = RECOVER;
        g->sound = DEEP_BELL;
        impact(g, king->x, king->z, 1.8f, 0xff9fc0, 3);
        if (left == 1)
            gang(g);
        note(g, left == 2   ? "One cord gone   /   He's wobbling. Go!"
                : left == 1 ? "Two cords gone   /   Two straw guards!"
                            : "The last cord   /   Nothing's holding him up now");
        return;
    }
    if (kind == STRAW) {
        gainExperience(p, 4);
        g->sound = CHIME;
        note(g, "Only straw again");
        return;
    }
    p->court |= SAW_KING | BEAT_KING;
    for (int k = COURT_GANG; k < COURT_END; k++) {
        g->enemy[k].fading = g->enemy[k].hp > 0 ? STILL_TICKS : 0;
        g->enemy[k].hp = 0;
    }
    for (int i = 0; i < PROJECTILES; i++)
        if (g->fight.shots[i].owner >= 0)
            g->fight.shots[i].left = 0;
    int xp = p->xp;
    gainExperience(p, 90);
    g->sound = DEEP_BELL;
    char line[72];
    if (p->xp == xp)
        snprintf(line, sizeof line, "He puts the crown down    /   Talk to him");
    else
        snprintf(line, sizeof line, "He puts the crown down    +%d XP   /   Talk to him", p->xp - xp);
    note(g, line);
}
// Sweep, stamp, thorns, run. While he's tied he can't leave the middle.
void kingMood(Game *g, int n, float d) {
    Enemy *e = g->enemy + n;
    int turn = e->attacks % 4;
    e->pulse = turn == 1 && d < 6;
    e->move = e->pulse ? 0 : d > 3.6f || turn == 2 ? KING_TOSS : 0;
    if (turn == 3 && !cordsLeft(g) && d > 2.6f)
        e->move = CLOCK_RUSH;
}
bool kingTied(const Game *g, int n) {
    const Enemy *e = g->enemy + n;
    return cordsLeft(g) && dist(e->last.x - encounters[n].x, e->last.z - encounters[n].z) > 5.2f &&
           dist(e->x - encounters[n].x, e->z - encounters[n].z) > 3.4f;
}
void courtTick(Game *g) {
    Save *p = &g->p;
    if (p->area != THORN_COURT || g->page != PLAY || (p->court & SAW_KING) || !hostile(g, KING_FOE) || !inDanger(p))
        return;
    p->court |= SAW_KING;
    bookmark(g, LEAF_BRIAR_KING);
    g->save = 1;
    note(g, "The Briar King   /   Three cords hold him up");
}
const char *courtVisit(Game *g, int site) {
    Save *p = &g->p;
    switch (site) {
    case THORN_DOOR:
        p->court |= ENTERED_COURT;
        vaultArrival(g, COURT_OUT, 0, 1);
        wakeCourt(g);
        g->pitch = .06f;
        g->save = 1;
        note(g, "The Thorn Court   /   Danger past the gold line");
        return NULL;
    case COURT_OUT:
        vaultArrival(g, THORN_DOOR, 0, -1);
        wakeWild(g);
        note(g, places[p->area].name);
        return NULL;
    case KEEP_ORDER:
        if (!(p->court & READ_KEEP_ORDER)) {
            p->court |= READ_KEEP_ORDER;
            g->save = 1;
        }
        g->sound = TONE_LOW;
        return "GUARD, UNTIL I SEND WORD. It's cut into the root, in the emperor's own letters. Under it are "
               "scratches, one for each night. They go all the way round the room.";
    case COURT_LAMP:
        p->hp = 100;
        g->mana = g->energy = 100;
        g->sound = RUSTLE;
        return "A warden's lamp, still lit. Somebody has left a flask and a note. 'Got this far. Went home. That's "
               "allowed.' Health, stamina and mana restored.";
    case THORN_THRONE:
        if (p->court & SENT_WORD)
            return "He's an arch of roses now. Something in the leaves is snoring.";
        p->court |= SENT_WORD;
        bookmark(g, LEAF_BRIAR_KING);
        g->save = 1;
        g->sound = TRUE_NOTE;
        return "'Guard until I send word, he said. Did he?' You think. Then you say it. 'Word.' He laughs until he "
               "flowers. Rose crown! A perfect guard now heals you a little.";
    default:
        return NULL;
    }
}
