#include "game.h"

bool validKeeper(const Save *p) {
    unsigned w = p->keeper;
    if (!(p->skyworks & FIRED_POST))
        return !w && !inMeridian(p->area) && p->tracked != Q_VESPER;
    if (!w)
        return !inMeridian(p->area);
    if ((w & ~KEEPER_BITS) || !(w & SAW_HERON))
        return false;
    if (unbound(p) < FREE_WINGS &&
        (p->area == HOURWELL || (w & ~(SAW_HERON | READ_TRACT | FREE_WINGS))))
        return false;
    if ((w & HEARD_BOTH) && (w & (HEARD_BARLEY | HEARD_THRONE)) != (HEARD_BARLEY | HEARD_THRONE))
        return false;
    if ((w & COURT_SIGNAL) == COURT_SIGNAL)
        return false;
    return !(w & COURT_SIGNAL) || (w & HEARD_BOTH);
}

static void rememberBell(Game *g, unsigned fact) {
    if ((g->p.keeper & fact) != fact) {
        g->p.keeper |= fact;
        g->save = 1;
    }
}
static const char both[] =
    "The driver calls, 'Last cart in. All forty-three safe.' The palace answers "
    "'My people are cold.' Every word repeats. Even the cough.";
static void testimony(Game *g) {
    g->page = TALK;
    g->speaking = g->stories.mode = 0;
    g->dialog = g->p.x > 0 ? SUMMON_BELL : RELIEF_BELL;
    snprintf(g->msg, sizeof g->msg, "%s", both);
}
void receiveOrder(Game *g) {
    Save *p = &g->p;
    Sunbird *v = &g->heron;
    if (p->keeper & HEARD_BOTH)
        return;
    // Reproduce the exchange, even if the traveler never lifted either
    // ear trumpet. The recordings themselves carry both bits of evidence.
    int here = p->x < 0 ? RELIEF_BELL : SUMMON_BELL;
    int other = here == RELIEF_BELL ? SUMMON_BELL : RELIEF_BELL;
    if (!g->y && atMirror(here, p->x, p->z) && g->shade.set &&
        atMirror(other, g->shade.foot.x, g->shade.foot.z)) {
        if (++v->listen == 35) {
            rememberBell(g, HEARD_BARLEY | HEARD_THRONE | HEARD_BOTH);
            v->pulse = 110;
            g->sound = TRUE_NOTE;
            testimony(g);
        }
    } else
        v->listen = 0;
}

const char *heronInteract(Game *g, int site) {
    const Save *p = &g->p;
    switch (site) {
    case DIAL_RETURN:
        vaultArrival(g, SKY_DIAL, 0, -1);
        break;
    case WING_TRACT:
        rememberBell(g, READ_TRACT);
        if (unbound(p) == FREE_WINGS)
            return "The last page is signed in muddy claw prints. The astronomer has added, "
                   "'Against my better judgment I have given her the keys.'";
        return "Vesper guards our hour. Three royal clasps force her to give it up. Send her "
               "one beam back from each mirror. Or hit a clasp when she opens her wings.";
    case WELL_GATE:
        if (unbound(p) == FREE_WINGS)
            vaultArrival(g, WELL_RETURN, 0, 1);
        break;
    case WELL_RETURN:
        vaultArrival(g, WELL_GATE, 0, -1);
        break;
    case WELL_LIFT:
        rememberBell(g, LIFT_OPEN);
        vaultArrival(g, COURT_LIFT, -1, 0);
        note(g, "The well lift works both ways");
        break;
    case COURT_LIFT:
        if (p->keeper & LIFT_OPEN)
            vaultArrival(g, WELL_LIFT, -1, 0);
        break;
    case RELIEF_BELL:
    case SUMMON_BELL:
        g->sound = GLASS_CALL;
        if (p->keeper & HEARD_BOTH)
            return both;
        if (site == RELIEF_BELL) {
            rememberBell(g, HEARD_BARLEY);
            return "A driver panting. 'At the barley! Someone ring the palace. Tell them they "
                   "can stop now.' A line runs to the other bell.";
        }
        rememberBell(g, HEARD_THRONE);
        return "The king is halfway through a cough. A click, then the very same cough. A label "
               "on the bell. 'Stand at both ends to hear the whole call.'";
    case HORN_SIGNAL:
    case WING_SIGNAL:
        if (!(p->keeper & HEARD_BOTH))
            return "These won't move till you've heard both bells at once. Leave "
                   "your shadow under one with R1. Then stand under the other.";
        if (p->keeper & RAISED_WING)
            return "The gold wing is up. Now you can see there's a road home from as far away as "
                   "the "
                   "last turn in the pass.";
        if (p->keeper & SOUND_HORN)
            return "A brass reed shakes. If the roads disappear under snow, there'll still be a "
                   "sound to steer by.";
        if (site == WING_SIGNAL)
            return "One spring left. Raise the gold wings high on the gate? They'll shine for "
                   "travelers in the dark. The horn will stay silent.";
        return "One spring left. Let the gate horn call to travelers in the fog? The gold wings "
               "will stay folded.";
    }
    return NULL;
}

void visitWell(Game *g) {
    if (g->p.area != HOURWELL || !(g->p.keeper & HEARD_BOTH) || (g->p.keeper & COURT_SIGNAL) ||
        (g->dialog != WING_SIGNAL && g->dialog != HORN_SIGNAL))
        return;
    bool wing = g->dialog == WING_SIGNAL;
    rememberBell(g, wing ? RAISED_WING : SOUND_HORN);
    gainExperience(&g->p, 75);
    earnedOutfit(g, SUN_HERON);
    g->heron.pulse = 148;
    g->sound = wing ? GUEST_CALL : BELL;
    snprintf(g->msg, sizeof g->msg,
             "%s A parcel falls down the chute. A mantle sewn with brass "
             "feathers. 'For whoever relieves me.' Signed with one long claw.",
             wing ? "The whole ceiling turns gold." : "A long note rattles the cups.");
}
