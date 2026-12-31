#include "earnings.h"
#include "game.h"

// Low to high: the left hand, and then the right.
const char *const noteKeys[NOTE_KEYS] = {"Left", "Down", "Right", "Up", "Y", "B", "A", "X"};
const char *const instrumentNames[INSTRUMENTS] = {"Tin whistle", "Hand drum", "Small harp", "Fiddle", "Hand bells", "Brass horn"};
static const unsigned keyOf[NOTE_KEYS] = {LEFT, DOWN, RIGHT, UP, Y, B, A, X};
static const uint8_t wants[INSTRUMENTS] = {0, 1, 2, 4, 6, 8}; // Tunes, before somebody lends you one

const BandTune bandTunes[TUNE_KINDS] = {
    {KEEPER, 5, "Good Morning, Bell", "Do you hear what the bell hums, after it's stopped? Five notes. I've never told anybody. Here, you try.",
     "That's it exactly! I'll bring my low voice to the bandstand. It's the only one I've got.", {0, 3, 5, 4, 3}},
    {INNKEEPER, 6, "One More Cup", "It's what I hum when I'm pouring. If I stop humming, I spill. Listen.",
     "Now there's two of us who won't spill! I'll bring the spoons. And some soup. Mostly soup.", {4, 4, 3, 2, 3, 0}},
    {SMITH, 6, "Hammer, Hammer, Tongs", "The hammer has a tune. It only has two notes, so I hum the rest. Loudly. Ready?",
     "HA! Like that, but louder! I'll bring the anvil. No? The small anvil.", {0, 0, 3, 0, 0, 4}},
    {SHEPHERD, 5, "Come By, Come By", "Sheep don't listen to words. They listen to this. Don't be surprised if somebody turns up.",
     "Look behind you. No, I'm joking. They're all in front of you. We'll come to the bandstand. All of us.", {5, 3, 5, 6, 5}},
    {AMA, 7, "Nine Hundred and One", "I count the apples every night, and it's turned into a song. I've done nine hundred of them. Here's the next one.",
     "Nine hundred and ONE! I've never got that far. I always nod off. I'll bring a pie with a rattle in it.", {2, 3, 4, 2, 3, 4, 6}},
    {ORLA, 7, "Round She Goes", "Put your ear to the wheel. It goes round, and so does the tune. That's all there is to it. It took me years.",
     "And round again! You see? It doesn't have an end. I'll have to stop somewhere, at the concert. I'll be brave.", {3, 2, 1, 0, 1, 2, 3}},
    {YARA, 7, "Up You Go", "When it's a long climb, you sing one note for each step. The last one's always the best one. Off we go.",
     "And there's the view! Did you see it? I could, just then. I'll come down for the concert. Down's quicker.", {0, 1, 2, 3, 4, 5, 7}},
    {WICK, 8, "Mind the Dark", "I sing it to the lamps. It isn't for the dark. The dark's all right. It's so the lamps know I'm coming.",
     "They've all come up a bit brighter. That's how lamps clap. I'll walk over for the concert. I'll be the one with the light.", {5, 4, 2, 4, 3, 1, 0, 0}}};

bool tuneKnown(const Save *p, int k) {
    return p->band / TUNE_KNOWN >> k & 1;
}
int tunesKnown(const Save *p) {
    return __builtin_popcount(p->band / TUNE_KNOWN & 255);
}
int instrumentsLent(const Save *p) {
    int n = 0;
    while (n < INSTRUMENTS && tunesKnown(p) >= wants[n])
        n++;
    return p->band & BAND_MET ? n : 0;
}
int instrumentNow(const Save *p) {
    return p->band >> BAND_CHOICE & 7;
}
bool validBand(const Save *p) {
    unsigned b = p->band;
    if (b & ~(unsigned)BAND_BITS || (b && !(b & BAND_MET)))
        return false;
    return (!b || instrumentNow(p) < instrumentsLent(p)) && (!(b & BAND_PLAYED) || tunesKnown(p) == TUNE_KINDS);
}
// Somebody you can get to, in the place you're in if there is one.
int nextTune(const Save *p) {
    int best = -1, cost = 1000;
    for (int k = 0; k < TUNE_KINDS; k++) {
        int s = bandTunes[k].teacher;
        if (tuneKnown(p, k) || !beenTo(p, farStopOf(sites[s].area)) || !isAbout(p, s))
            continue;
        int c = (sites[s].area != p->area) * 100 + k;
        if (c < cost)
            cost = c, best = k;
    }
    return best;
}
int bandSite(const Save *p) {
    int k = p->band & BAND_MET && tunesKnown(p) < TUNE_KINDS ? nextTune(p) : -1;
    return k < 0 ? QUAVER : bandTunes[k].teacher;
}
static void takeUp(Game *g, int lesson) {
    Bandstand *b = &g->band;
    b->lesson = lesson;
    b->at = b->kept = b->ring = 0;
    g->page = BAND_PAGE;
    g->notice = 0;
    g->sound = RUSTLE;
}
const char *tellTune(Game *g, int site) {
    Save *p = &g->p;
    if (!(p->band & BAND_MET))
        return NULL;
    for (int k = 0; k < TUNE_KINDS; k++)
        if (bandTunes[k].teacher == site && !tuneKnown(p, k)) {
            // Turn and turn about with whatever else they've got to say, or
            // nobody could finish a story with them before learning the tune.
            // If a story sent you, that goes first.
            if (g->band.heard == 1 + site) {
                g->band.heard = 0;
                return NULL;
            }
            const Task *t = g->pin ? NULL : questStep(g, p->tracked);
            if (t && t->site == site && g->band.heard != -1 - site) {
                g->band.heard = -1 - site;
                return NULL;
            }
            g->band.heard = 1 + site;
            g->band.lesson = k + 1; // Once you've read it. See bandTick.
            g->sound = CHIME;
            return bandTunes[k].asks;
        }
    return NULL;
}
static const char *quaver(Game *g) {
    Save *p = &g->p;
    static char line[200];
    int n = tunesKnown(p);
    if (!(p->band & BAND_MET)) {
        p->band |= BAND_MET;
        g->save = 1;
        g->sound = CHIME;
        note(g, "A tin whistle");
        followSpot(g, bandSite(p));
        return "A conductor needs a stick, a bandstand and a band. I've got two of those. You have the whistle, and eight people round here hum. Would you ask them?";
    }
    if (n == TUNE_KINDS && !(p->band & BAND_PLAYED))
        return "Eight tunes! That's a CONCERT! I've been practicing. Watch. That was the start. That was the middle. Get up on the bandstand, whenever you're ready!";
    if (n == TUNE_KINDS) {
        g->band.yours = true;
        return "I waved, and somebody PLAYED! For another concert, get up on the bandstand. Or just play me something. Anything you like. I'll wave.";
    }
    int k = nextTune(p);
    followSpot(g, bandSite(p));
    if (k < 0)
        snprintf(line, sizeof line, "%d of 8. Everybody else who hums lives a bit further off. Have a look at the next place along the road. I'll keep waving.", n);
    else
        snprintf(line, sizeof line, "%d of 8! %.*s hums something. I've heard it from here, when the wind's right. Go and ask. I'll keep waving.", n, (int)strcspn(sites[bandTunes[k].teacher].name, " "), sites[bandTunes[k].teacher].name);
    return line;
}
const char *bandVisit(Game *g, int site) {
    Save *p = &g->p;
    if (site == QUAVER)
        return quaver(g);
    if (!(p->band & BAND_MET)) {
        g->sound = WOOD_LOW;
        return "A round wooden bandstand with bunting on. There are eight chairs, and nobody on any of them. Somebody small is waving a stick at it.";
    }
    if (g->band.concert)
        return "Orrin sings so low the floorboards hum. After the last note you can talk to everyone again.";
    if (tunesKnown(p) == TUNE_KINDS) {
        Bandstand *b = &g->band;
        if (!(p->band & BAND_PLAYED)) {
            p->band |= BAND_PLAYED;
            gainExperience(p, 120);
            g->save = 1;
            coinNotice(g, 100, "A song for everyone");
        }
        b->concert = CONCERT_TICKS;
        g->sound = TRUE_NOTE;
        return "Everybody's here. Quaver puts up the stick, and it all goes quiet. Then you all come in at once, and it's the best noise anybody has ever made.";
    }
    takeUp(g, 0);
    return NULL;
}
static void learned(Game *g, int k) {
    Save *p = &g->p;
    int had = instrumentsLent(p);
    p->band |= (unsigned)TUNE_KNOWN << k;
    giveCoins(g, 15);
    gainExperience(p, 15);
    g->save = 1;
    g->band.lesson = g->band.at = 0;
    g->band.dance = DANCE_TICKS;
    g->band.tune = k + 1;
    g->page = TALK;
    g->dialog = bandTunes[k].teacher;
    g->speaking = 0;
    g->stories.mode = 0;
    snprintf(g->msg, sizeof g->msg, "%s", bandTunes[k].thanks);
    char line[100];
    if (instrumentsLent(p) > had)
        snprintf(line, sizeof line, "%s!   New: %s", bandTunes[k].name, instrumentNames[had]);
    else
        snprintf(line, sizeof line, "%s   /   %d of 8", bandTunes[k].name, tunesKnown(p));
    note(g, line);
    followSpot(g, bandSite(p));
}
// Did the last few notes make something you know?
static int heard(const Bandstand *b, const Save *p) {
    for (int k = 0; k < TUNE_KINDS; k++) {
        const BandTune *t = bandTunes + k;
        bool same = tuneKnown(p, k) && b->kept >= t->length;
        for (int i = 0; same && i < t->length; i++)
            same = b->last[RIFF - t->length + i] == t->note[i];
        if (same)
            return k;
    }
    return -1;
}
void bandInput(Game *g, unsigned h) {
    Bandstand *b = &g->band;
    Save *p = &g->p;
    if (!h)
        return;
    if (h & (START | SELECT)) { // Every other button's a note
        g->page = PLAY;
        b->lesson = b->at = 0;
        g->notice = 0;
        g->sound = UI;
        return;
    }
    if (h & (L | R)) {
        int n = instrumentsLent(p), k = (instrumentNow(p) + (h & L ? n - 1 : 1)) % n;
        g->save |= k != instrumentNow(p);
        p->band = (p->band & ~(7u << BAND_CHOICE)) | (unsigned)k << BAND_CHOICE;
        g->sound = UI;
        return;
    }
    for (int k = 0; k < NOTE_KEYS; k++) {
        if (!(h & keyOf[k]))
            continue;
        b->note = k;
        b->ring = 24;
        g->sound = BAND_NOTE;
        memmove(b->last, b->last + 1, sizeof b->last - sizeof *b->last);
        b->last[RIFF - 1] = k;
        b->kept += b->kept < RIFF;
        if (b->lesson) { // Any other note's a nice one too. The tune just waits.
            const BandTune *t = bandTunes + b->lesson - 1;
            if (t->note[b->at] == k && ++b->at == t->length)
                learned(g, b->lesson - 1);
            return;
        }
        int tune = heard(b, p);
        if (tune >= 0) {
            b->kept = 0;
            b->dance = DANCE_TICKS;
            b->tune = tune + 1;
            note(g, bandTunes[tune].name);
        }
        return;
    }
}
void bandTick(Game *g) {
    Bandstand *b = &g->band;
    b->ring -= b->ring > 0;
    b->dance -= b->dance > 0;
    if (g->page == PLAY && b->yours) {
        b->yours = false;
        if (g->dialog == QUAVER)
            takeUp(g, 0);
    }
    if (g->page == PLAY && b->lesson) { // They've said what they had to say
        if (g->dialog == bandTunes[b->lesson - 1].teacher && !tuneKnown(&g->p, b->lesson - 1))
            takeUp(g, b->lesson);
        else
            b->lesson = 0;
    }
    if (!b->concert)
        return;
    if (g->p.area != sites[BANDSTAND].area || dist(g->p.x - sites[BANDSTAND].x, g->p.z - sites[BANDSTAND].z) > 30)
        b->concert = 0;
    else if (g->page == PLAY || g->page == TALK)
        --b->concert;
}
bool bandDancing(const Game *g, float x, float z) {
    return (g->band.dance || g->band.concert) && dist(x - g->p.x, z - g->p.z) < 16;
}
