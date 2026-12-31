#include "game.h"

// The old log says that one warden lit one lamp, for a cart with seven children
// on it. The order was to see nothing. Somebody came to put the lamp out.
// Veil was there. Nobody else was, and Veil only knows what Veil saw.
int lampTrail(const Save *p) {
    return p->arms / LAMP_STEP & 7;
}
static void lampFound(Game *g, int step) {
    g->p.arms = (g->p.arms & ~(7u * LAMP_STEP)) | (unsigned)step * LAMP_STEP;
    g->save = 1;
}
bool ownsLongwatch(const Save *p) {
    return lampTrail(p) >= BLADE_LIFTED;
}
bool longReady(const Save *p) {
    return p->arms & LONG_READY;
}
bool holdsLongwatch(const Save *p) {
    return p->weapon == SWORD && longReady(p);
}
bool wardensPlate(const Save *p) {
    return p->outfit == WARDEN_PLATE;
}
bool validLamp(const Save *p) {
    int step = lampTrail(p);
    if (step > OWL_CARVED || (longReady(p) && (step < BLADE_LIFTED || wields(p, BODKIN))))
        return false;
    if (step && !(p->hold & TURNED_PAGE))
        return false;
    if (step >= EAST_FACING && !p->choir)
        return false;
    return step < BLADE_LIFTED || (p->crypt & ENTERED_CRYPT);
}
// Where to look next, or nowhere.
int lampSite(const Save *p) {
    static const int next[] = {WATCH_LOG, EAST_BARRICADE, STANDING_BLADE, RIVER_WARDEN, BROCK, -1};
    return next[lampTrail(p)];
}
bool lampOpen(const Save *p) {
    return p->hold & TURNED_PAGE && p->hold & ROAD_OPEN;
}
// The next page, once you've read the first two and the road's lit again.
const char *tornPage(Game *g) {
    if (!lampOpen(&g->p) || lampTrail(&g->p))
        return NULL;
    lampFound(g, TORN_PAGE);
    g->sound = RUSTLE;
    return "A third page, in a hurry. 'They're sending somebody to put it out. I've told the driver not to stop. I'll wait in the choir and ask them not to.'";
}
void lampVisit(Game *g, int site) {
    Save *p = &g->p;
    int step = lampTrail(p);
    const char *line;
    if (site == EAST_BARRICADE) {
        if (step == TORN_PAGE) {
            lampFound(g, EAST_FACING);
            g->sound = WOOD_LOW;
            line = "Benches, a door, half a cart. It's all been piled up from this side. Whoever built it stayed out here. Wet boots went down to the low door, slowly.";
        } else
            line = step ? "A lamp's burned dry on the top bench. It would have shown right down the river." :
                          "Benches, a door and half a cart, piled up in a hurry. It doesn't say who by.";
    } else if (step >= BLADE_LIFTED)
        line = "Two marks in the floor, a long way apart. It stood here for a very long time.";
    else if (step < EAST_FACING)
        line = "A sword as tall as you are, standing in the floor. Somebody put it there on purpose. You leave it alone.";
    else {
        lampFound(g, BLADE_LIFTED);
        p->arms &= ~(unsigned)(ARM_READY << BODKIN);
        p->arms |= LONG_READY; // It would be odd to carry it any other way
        if (p->weapon)
            p->weapon = SWORD;
        g->sound = STEEL;
        line = "There's a lamp hung on the hilt, and it's out. You light it first. Then you lift the sword. It's heavy, and it comes up without a sound.";
    }
    g->page = TALK;
    g->stories.mode = 0;
    g->speaking = 0;
    g->dialog = site;
    g->notice = 0;
    snprintf(g->msg, sizeof g->msg, "%s", line);
}
// Veil first. Then the two people who still count lamps.
const char *tellLamp(Game *g, int site) {
    Save *p = &g->p;
    int step = lampTrail(p);
    if (site == RIVER_WARDEN && step == BLADE_LIFTED) {
        lampFound(g, VEIL_ANSWERED);
        g->sound = DEEP_BELL;
        return "They stood in that door until I couldn't hear the wheels. Then they sat down with me and asked if it was morning. I said, nearly. I stayed. That's all of it.";
    }
    if (site != BROCK && site != DOT)
        return NULL;
    if (step == VEIL_ANSWERED) {
        lampFound(g, OWL_CARVED);
        gainExperience(p, 60);
        g->sound = CHIME;
        earnedOutfit(g, WARDEN_PLATE);
        return site == BROCK ? "No name? Then Dot can carve an owl. There's room, next to ours. And this is their plate. It's been in the chest since before me. You'd better have it."
                             : "I'll carve them an owl. I'm good at owls. Brock's gone to get the plate out of the big chest. Brock isn't crying. Brock's got dust.";
    }
    return NULL;
}

// Every blow that a shield stops goes into the blade. It keeps three.
void keepBlow(Game *g) {
    Fight *f = &g->fight;
    if (!holdsLongwatch(&g->p))
        return;
    f->keptFor = KEPT_TICKS;
    if (f->kept < KEPT_MOST && ++f->kept == KEPT_MOST && !g->notice)
        note(g, "Longwatch is full   /   Strike");
}
void keptTick(Game *g) {
    Fight *f = &g->fight;
    if (f->kept && (!holdsLongwatch(&g->p) || !--f->keptFor))
        f->kept = f->keptFor = 0;
}
// Then it gives them all back at once, to everybody the first cut reaches.
int keptPower(const Game *g) {
    return holdsLongwatch(&g->p) ? g->fight.kept * KEPT_BLOW : 0;
}
