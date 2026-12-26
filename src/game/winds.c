#include "game.h"
#include <stdio.h>
#include <string.h>

// Wings and Weather. The needle, the board on the hill, everybody who's stuck
// up there, and a cupboard.
bool windsOpen(const Save *p) {
    return completed(p, Q_KINDS);
}
int windLabels(const Save *p) { // How many you've got back
    return __builtin_popcount(p->winds & EVERY_LABEL);
}
bool flyerAsks(const Save *p, int i) { // Would they like to come?
    return i == KIND_BLUEBELL ? p->winds & WINDS_TOLD : i == ON_CINDER ? cinderGrown(p) : i >= 0 && i < WIND_FLYERS;
}
int lastFlyer(const Save *p) {
    const int i = p->winds / LAST_FLYER & 7;
    return flyerAsks(p, i) ? i : KIND_PARCEL;
}
int skyPicked(const Save *p) { // What you've let out of the drawer today
    return p->winds / SKY_TODAY & 7;
}
void shutDrawers(Save *p) { // Every morning
    p->winds &= ~(7u * SKY_TODAY);
}
bool validWinds(const Save *p) {
    const unsigned w = p->winds;
    if (w & ~(unsigned)WIND_BITS || (w && (!windsOpen(p) || !(w & WINDS_ASKED))))
        return false;
    if (w & GEESE_BEATEN && !(w & LABEL_GOT << RACE_LABEL))
        return false;
    if (w & EVERY_HOOK && !(w & LABEL_GOT << HANKY_LABEL))
        return false;
    for (int i = 0; i < WIND_LABELS; i++) // You can't hang what you haven't got
        if (w & (unsigned)LABEL_HUNG << i && !(w & (unsigned)LABEL_GOT << labelFor(i)))
            return false;
    if ((w & SKY_PICKED && (w & EVERY_HOOK) != EVERY_HOOK) || (w & WINDS_TOLD && !(w & SKY_PICKED)))
        return false;
    if (skyPicked(p) >= SKIES_TO_PICK || (skyPicked(p) == SKY_STORMY && !(p->peak & PEAK_TOLD)) || (skyPicked(p) && !(w & SKY_PICKED)))
        return false;
    const int who = w / LAST_FLYER & 7;
    return who < WIND_FLYERS && (who != KIND_BLUEBELL || w & WINDS_TOLD) && (p->area != AIRING || w & LABEL_GOT << HANKY_LABEL);
}
// Fog, sun, snow and rain. Hanky had the fog. Of course Hanky had the fog.
int labelFor(int drawer) {
    static const int whose[WIND_LABELS] = {HANKY_LABEL, RACE_LABEL, GOOSE_LABEL, BLANKET_LABEL};
    return whose[drawer];
}
bool windSiteOpen(const Save *p, int site) {
    if (site == PICNICKERS)
        return p->winds & LABEL_GOT << BLANKET_LABEL;
    if (site == WOBBLE)
        return p->winds & LABEL_GOT << GOOSE_LABEL;
    if (site == HANKY)
        return p->winds & LABEL_GOT << HANKY_LABEL;
    if (site == MUTTER_FOLK)
        return p->peak & PEAK_ASKED;
    if (site == BOOM_BOX)
        return p->peak & PEAK_TOLD;
    if (site == ODDS_DRAWER)
        return (p->winds & EVERY_HOOK) == EVERY_HOOK;
    return p->winds & WINDS_ASKED;
}

// clang-format off
static const Chapter blank = {1, {0, IZZY_BARR, "Izzy Barr's dial says STUCK"},
    "The dial on the weather station has gone all the way round and stopped at STUCK. Izzy says they'd need somebody with wings.",
    "Izzy's by the weather station, in the northwest of Hearthvale."};
static const Chapter board = {1, {0, WIND_BOARD, "Ring for a ride, on Hop Hill"},
    "Four labels have blown off four drawers: sun, rain, snow and fog. They're all up on the Weather Round, where the post dragons used to fly.",
    "There's a board with a bell on it, on Hop Hill. It's over the stile, behind your back yard."};
static const Chapter hang = {1, {0, AIR_DRAWER, "Whose label is whose?"},
    "I've got all four labels. Now they've got to go back on the right drawers, and there's only one way to find out what's in a drawer.",
    "Have a listen at each drawer, and then pick a label. A wrong one only falls off."};
static const Chapter pick = {1, {0, AIR_DRAWER + 1, "Open a drawer. Any drawer"},
    "Every label's back. Flannel says that it's my turn to choose what today's going to be like. ME.",
    "Whatever you pick lasts in Hearthvale until the sun comes up."};
static const Chapter tell = {1, {0, IZZY_BARR, "Tell Izzy it was a cupboard"},
    "It isn't stuck any more. I've opened a drawer, and it's all going by outside. Izzy won't believe this. Izzy will write it down.",
    "Izzy's by the weather station, in the northwest of Hearthvale."};
static const Chapter over = {0, {0, -1, "It was a cupboard"},
    "Weather, daily, except Sundays. If you'd like a different sort of day, it's the second cloud past the geese.",
    "Ring the bell on Hop Hill whenever you'd like to go up. Pick a drawer whenever you'd like some weather."};
// clang-format on
const Chapter *windChapter(const Save *p) {
    const unsigned w = p->winds;
    return !(w & WINDS_ASKED) ? &blank : w & WINDS_TOLD ? &over : w & SKY_PICKED ? &tell : (w & EVERY_HOOK) == EVERY_HOOK ? &pick : (w & EVERY_LABEL) == EVERY_LABEL ? &hang : &board;
}
const Task *windTask(const Save *p, int quest) {
    if (quest != Q_WINDS || completed(p, Q_WINDS))
        return NULL;
    if (!windsOpen(p))
        return kindTask(p, Q_KINDS);
    static Task next;
    next = windChapter(p)->task;
    if (next.site == AIR_DRAWER && p->area == AIRING) // The first one with nothing on it
        for (int i = WIND_LABELS - 1; i >= 0; i--)
            if (!(p->winds & (unsigned)LABEL_HUNG << i))
                next.site = AIR_DRAWER + i;
    const int to = sites[next.site].area;
    if (to == p->area)
        return &next;
    if (to == AIRING && p->area == HOP_HILL) {
        next.site = WIND_BOARD;
        next.goal = "Up to the Airing Cupboard";
        return &next;
    }
    return roadTo(p->area, to);
}
const char *windHint(const Save *p, int quest) {
    return quest == Q_WINDS && windsOpen(p) ? windChapter(p)->hint : NULL;
}

static const char *learn(Game *g, unsigned fact, int xp, int sound, const char *said) {
    g->p.winds |= fact;
    gainExperience(&g->p, xp);
    g->save = 1;
    g->sound = sound;
    leadQuest(g, Q_WINDS);
    return said;
}
const char *windAsk(Game *g, int site) {
    Save *p = &g->p;
    if (site != IZZY_BARR || !windsOpen(p))
        return NULL;
    if (!p->winds) {
        note(g, "A new story   /   Wings and Weather");
        return learn(g, WINDS_ASKED, 25, GUEST_CALL, "It says STUCK! It's never said stuck. The old round went over the top of Hop Hill: 'Weather, daily, except Sundays.' Have you got anybody with wings?");
    }
    if (p->winds & SKY_PICKED && !(p->winds & WINDS_TOLD)) {
        p->gold = clamp(p->gold + 90, 0, 9999);
        note(g, "+90 coins   /   Wings and Weather, finished");
        return learn(g, WINDS_TOLD, 160, BELL, "A CUPBOARD? Eleven years I've done the weather, and it's a CUPBOARD? No, don't tell the hen. She's always said it was drawers.");
    }
    return NULL;
}

// ---- The board on the hill, and everybody who came down
static const char *turns(WindTrip *t, const char *const *said, int n) {
    return said[t->again++ % n];
}
const char *windVisit(Game *g, int site) {
    WindTrip *t = &g->winds;
    Save *p = &g->p;
    if (site == WIND_BOARD) {
        t->pick = lastFlyer(p);
        g->page = WING_PAGE;
        g->notice = 0;
        g->sound = CHIME;
        return NULL;
    }
    if (site == MUTTER_FOLK) {
        static const char *const said[] = {"DUDGEON, it says, across the top. 'Once in a lifetime. Fly in pairs. Count the thunder. If you can't see the hill, come home.'",
                                           "'It feeds on five. HOWL. RAKE. HARROW. FLINT. TATTER.' Under each there's a row of notches, one for every time that somebody stopped it.",
                                           "'The air glows first. Don't be under it.' That one's been cut twice as deep as all the others."};
        static const char *const cut[] = {"There are riders down the side, each with a dragon. The last is three hundred years old. Then there's yours, and the wood's still pale.",
                                          "HOWL. RAKE. HARROW. FLINT. TATTER. There's a new notch under all five, and a long one under DUDGEON."};
        if (!(p->peak & PEAK_TOLD))
            return turns(t, said, COUNT(said));
        if (!(t->hello & 64)) // Yours first
            t->hello |= 64, t->again = 0;
        const int n = t->again++ % 5;
        return n < 2 ? cut[n] : said[n - 2];
    }
    if (site == PICNICKERS) {
        static const char *const said[] = {"I'm Prickle. This is Nettle. We're not allowed to pin the blanket down ourselves any more. Would you like a sandwich? It's been very high up.",
                                           "We waved at some geese. They waved back, and that's why they were second.", "Nettle says it was the best picnic ever. Nettle had their eyes shut."};
        return turns(t, said, COUNT(said));
    }
    if (site == WOBBLE) {
        static const char *const said[] = {"I'm Wobble. I'm a goose. I like it here. It's all the same height.", "Everybody says, 'But you've got WINGS.' You've got knees. I don't see you going on about it.",
                                           "I went up one step this morning. I didn't care for it. I might do it again tomorrow."};
        return turns(t, said, COUNT(said));
    }
    if (site == HANKY) {
        static const char *const said[] = {"I'm Hanky! I only rain a bit. I did a puddle. Do you want to see it? It's gone. It was THERE.", "When I'm big I'm going to be a Tuesday."};
        return turns(t, said, COUNT(said));
    }
    if (site == BOOM_BOX)
        return boomBox(g);
    if (site == AIRING_OUT) {
        landHome(g);
        return NULL;
    }
    if (site == FLANNEL) {
        if (!(t->hello & 1)) {
            t->hello |= 1;
            g->sound = GUEST_CALL;
            if (!(p->winds & EVERY_HOOK))
                return "Wipe your feet, dear, if you've got any. I'm Flannel. It's the Airing Cupboard. All the weather goes through here, and there's not a LABEL on it.";
        }
        if ((p->winds & EVERY_HOOK) != EVERY_HOOK)
            return windLabels(p) < WIND_LABELS ? "Some of the labels are still out there, dear. Hang what you've got. It's warm in here, and nothing's going anywhere."
                                               : "Put your ear to a drawer and have a listen. If it's the wrong label, it only falls off. They're very well brought up.";
        if (!(p->winds & SKY_PICKED))
            return "Look at that. All four, and straight, too. Well, go on, then. Somebody's got to choose what today's like. I always just do what's on top.";
        static const char *const said[] = {"Snow's folded in thirds. Fog, you just have to stuff in.", "The bottom drawer's odds and ends. There's half a rainbow in there. There's always half a rainbow.",
                                           "Hanky helps. Hanky's put a puddle in with the sunshine. That's how you get rainbows, so I let it go."};
        return turns(t, said, COUNT(said));
    }
    if (site >= AIR_DRAWER && site < AIR_DRAWER + AIR_DRAWERS) {
        const int i = site - AIR_DRAWER;
        if (i < WIND_LABELS && !(p->winds & (unsigned)LABEL_HUNG << i)) {
            t->drawer = i;
            t->card = t->fell = t->hung = 0;
            while (!labelInHand(p, t->card) && ++t->card < WIND_LABELS)
                ;
            if (t->card == WIND_LABELS) {
                t->card = 0;
                g->sound = RUSTLE;
                static const char *const heard[WIND_LABELS] = {"You have a listen. It's very quiet in there, and rather close. You haven't got a label for it yet.", "You have a listen. Something's ticking over, nice and warm. You haven't got a label for it yet.",
                                                               "You have a listen. It's holding its breath. You haven't got a label for it yet.", "You have a listen. Plink. Plink, plink. You haven't got a label for it yet."};
                return heard[i];
            }
            g->page = LABEL_PAGE;
            g->notice = 0;
            g->sound = RUSTLE;
            return NULL;
        }
        if ((p->winds & EVERY_HOOK) != EVERY_HOOK)
            return "That one's labeled. Flannel gives it a pat. 'All of them first, dear, or it'll come out sideways.'";
        const int sky = i + SKY_FOGGY;
        if (skyPicked(p) == sky) {
            shutDrawers(p);
            g->save = 1;
            g->sound = LAND;
            return "You shut it again. Hearthvale can have whatever's on top. That's how Flannel does it.";
        }
        static const char *const out[AIR_DRAWERS] = {"You open it, and the fog goes out in one long roll, like a carpet. Hearthvale's going to be all edges till morning.", "It comes out gold, and it's a bit like opening an oven. It's going to be sunny in Hearthvale till morning.",
                                                     "It goes past you without a sound. It'll be snowing in Hearthvale till morning, whatever month it is.", "Plink. Plinkplinkplink. It all goes at once! It'll rain in Hearthvale till morning. Good puddles.",
                                                     "It's half a rainbow, a warm shower and somebody's sock. You let out everything except the sock. Hearthvale's got a rainbow till sunset."};
        shutDrawers(p);
        return learn(g, SKY_PICKED | (unsigned)sky * SKY_TODAY, p->winds & SKY_PICKED ? 0 : 30, sky == SKY_RAINY ? SPLASH : CHIME, out[i]);
    }
    return NULL;
}
void wingInput(Game *g, unsigned hit) {
    WindTrip *t = &g->winds;
    if (hit & (B | START | SELECT)) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    const int d = !!(hit & (RIGHT | DOWN)) - !!(hit & (LEFT | UP));
    if (d) {
        t->pick = (t->pick + d + WIND_FLYERS) % WIND_FLYERS;
        g->sound = UI;
    }
    if (!(hit & A))
        return;
    if (!flyerAsks(&g->p, t->pick)) {
        g->sound = TONE_LOW;
        return;
    }
    g->p.winds = (g->p.winds & ~(7u * LAST_FLYER)) | (unsigned)t->pick * LAST_FLYER;
    g->save = 1;
    leaveHill(g);
}

// ---- Whose label is whose
bool labelInHand(const Save *p, int who) { // You've got it, and it isn't on anything
    if (who < 0 || who >= WIND_LABELS || !(p->winds & (unsigned)LABEL_GOT << who))
        return false;
    for (int i = 0; i < WIND_LABELS; i++)
        if (labelFor(i) == who && p->winds & (unsigned)LABEL_HUNG << i)
            return false;
    return true;
}
void labelInput(Game *g, unsigned hit) {
    WindTrip *t = &g->winds;
    Save *p = &g->p;
    t->fell -= t->fell > 0;
    if (t->hung && --t->hung == 0) {
        g->page = PLAY;
        if ((p->winds & EVERY_HOOK) == EVERY_HOOK) {
            g->page = TALK;
            g->dialog = FLANNEL;
            g->speaking = 0;
            t->hello |= 1;
            snprintf(g->msg, sizeof g->msg, "%s", windVisit(g, FLANNEL));
        }
        return;
    }
    if (t->hung)
        return;
    if (hit & (B | START | SELECT)) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    const int d = !!(hit & (RIGHT | DOWN)) - !!(hit & (LEFT | UP));
    if (d) {
        t->fell = 0;
        do
            t->card = (t->card + d + WIND_LABELS) % WIND_LABELS;
        while (!labelInHand(p, t->card));
        g->sound = UI;
    }
    if (!(hit & A))
        return;
    if (labelFor(t->drawer) != t->card) {
        t->fell = 110;
        g->sound = RUSTLE;
        return;
    }
    t->hung = 60;
    learn(g, (unsigned)LABEL_HUNG << t->drawer, 10, CHIME, NULL);
}
void windTick(Game *g) {
    if (g->page != ROUND_PAGE)
        g->winds.hold = 0;
}
