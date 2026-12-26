#include "game.h"

// Wobble's friend flies a kite every evening so the last riders can find
// the door in the cloud. On a windy evening you have to know when to let go.
bool crossOpen(const Save *p) {
    return completed(p, Q_WINDS);
}
bool carryingFurl(const Save *p) {
    return (p->loft & (FURL_FOUND | FURL_HOME)) == FURL_FOUND;
}
int reedLevel(const Save *p, int reed) {
    return (unsigned)reed < 3 ? (p->loft >> (5 + 2 * reed)) & 3 : 0;
}
bool validCross(const Save *p) {
    const unsigned l = p->loft;
    if (l & ~(unsigned)LOFT_BITS || (l && (!crossOpen(p) || !(l & FURL_ASKED))))
        return false;
    if ((p->area == REED_LOFT && (!(l & FURL_ASKED) || carryingFurl(p))) ||
        (l & FURL_HOME && !(l & FURL_FOUND)) || (l & BY_THE_LEE && !(l & FURL_HOME)) ||
        (l & REEDS_SING && !(l & FURL_HOME)) || (l & FURL_TOLD && !(l & REEDS_SING)) ||
        (l & REED_SECRET && !(l & REEDS_SING)) || (l & GOLD_THREAD && !(l & REED_SECRET)))
        return false;
    for (int i = 0; i < 3; i++)
        if (reedLevel(p, i) == 3 || (reedLevel(p, i) && !(l & FURL_HOME)))
            return false;
    if (p->gooseTime > BEST_LIMIT || p->shuttleTime > BEST_LIMIT ||
        (p->gooseTime && p->gooseTime < 300) || (p->shuttleTime && p->shuttleTime < 300))
        return false;
    return (!p->gooseTime && !p->shuttleTime) || p->winds & LABEL_GOT;
}

// clang-format off
static const Chapter ask = {1, {0, WOBBLE, "Wobble has a kite string"},
    "There's a length of red string tied to Wobble's foot. It goes straight up, and then it stops.",
    "The goose who doesn't like heights is on Hop Hill, just east of the stile."};
static const Chapter findKite = {1, {0, WIND_BOARD, "Follow the tail of the kite"},
    "Furl was putting out the last rider's kite. Both of them went over the edge of a cloud. Wobble's still holding on to this end.",
    "Take a dragon to the red kite, high in the northeast. Slow down. Wait for Furl to throw the line and tap A."};
static const Chapter carry = {1, {0, WIND_BOARD, "Home to the Reed Loft"},
    "Furl's got hold of my collar. She says the red sails belong to her house. She also says mice were never meant to have such a good view.",
    "Choose the Reed Loft. Up takes the sheltered way past two flags. Or follow the east bank by hand. Furl waits on the hill if we land."};
static const Chapter tune = {1, {0, LOFT_SCORE, "Give the house its voice back"},
    "The rider's kite has taken the three reed stops with it. With the pipes silent, nobody can find the door in fog.",
    "Read the score by the entrance. Set the outer pipes first. Each one works the middle too. Then set the middle on its own."};
static const Chapter tell = {1, {0, WOBBLE, "Tell Wobble she got home"},
    "There's a new kite over the east bank and three notes coming through the cloud. Wobble can let go of the string now.",
    "Wobble's on Hop Hill, just east of the stile."};
static const Chapter over = {0, {0, -1, "The rider's kite"},
    "You can hear Furl's house from the hill when the wind is right. The low note rattles the teaspoons in the post office.",
    "There's a way through to Flannel's. Try playing the little score under the arch behind the pipes, too."};
// clang-format on
const Chapter *crossChapter(const Save *p) {
    unsigned l = p->loft;
    return !(l & FURL_ASKED) ? &ask : !(l & FURL_FOUND) ? &findKite : !(l & FURL_HOME) ? &carry
           : !(l & REEDS_SING) ? &tune : !(l & FURL_TOLD) ? &tell : &over;
}
const Task *crossTask(const Save *p, int quest) {
    if (quest != Q_CROSS || completed(p, quest))
        return NULL;
    if (!crossOpen(p))
        return windTask(p, Q_WINDS);
    const Task *t = &crossChapter(p)->task;
    const int to = sites[t->site].area;
    return to == p->area ? t : roadTo(p->area, to);
}
const char *crossHint(const Save *p, int quest) {
    return quest == Q_CROSS && crossOpen(p) ? crossChapter(p)->hint : NULL;
}
static void remember(Game *g, unsigned bits, int xp) {
    g->p.loft |= bits;
    gainExperience(&g->p, xp);
    g->save = 1;
    g->sound = BELL;
    leadQuest(g, Q_CROSS);
}
const char *crossAsk(Game *g, int site) {
    if (!crossOpen(&g->p))
        return NULL;
    const unsigned l = g->p.loft;
    if (site == WOBBLE) {
        if (!l) {
            remember(g, FURL_ASKED, 15);
            note(g, "A new story   /   Crosswinds");
            return "The kite's gone up. The mouse who was tying it down's gone up too. I tried. I got both feet off the ground. Can you go the rest of the way?";
        }
        if (!(l & FURL_FOUND))
            return "The red bows. There, just past the geese. Go up on a dragon. If you get close enough she'll throw you the string.";
        if (!(l & FURL_HOME))
            return "There you are, Furl. I'll hold your kite while you get back on. Take the long way if you like. It's not so windy past the two white flags.";
        if (!(l & REEDS_SING))
            return "I can see her light. She'll need a hand with the reeds. It takes two paws just to hold the page still.";
        if (!(l & FURL_TOLD)) {
            remember(g, FURL_TOLD, 105);
            g->p.gold = clamp(g->p.gold + 60, 0, 9999);
            note(g, "Crosswinds, finished   /   60 coins");
            return "You heard? The last note went on for ages. That's the one she plays for me. Just a minute. I've forgotten how to let go.";
        }
        if (!(g->winds.hello & 128)) {
            g->winds.hello |= 128;
            return l & BY_THE_LEE ? "She told me about the two white flags. I might go that way. One flag, to start with."
                                  : "Straight across! She says she opened one eye on the way down. I don't know which of you is braver.";
        }
    }
    if (site == FLANNEL && l & REEDS_SING && !(g->winds.hello & 256)) {
        g->winds.hello |= 256;
        return "That's my tea whistle! I thought I'd lost it. No, listen. Three notes. It's Furl, sending the washing back. The chute's by the door.";
    }
    return NULL;
}

// Two opposed streams. The flags show the same sign as the force. The
// west edge is quiet and below the stream the wind drops away completely.
float gustAt(float x, float z, float y) {
    const float west = clamp((x - 26) / 9, 0, 1), low = clamp((y - 9) / 7, 0, 1);
    const float out = clamp((16 - fabsf(z - 3)) / 7, 0, 1);
    const float back = clamp((15 - fabsf(z - 34)) / 7, 0, 1);
    return 3.6f * west * low * (out - back);
}
static float gap(const WindTrip *t, WindSpot s) {
    return dist(dist(t->x - s.x, t->z - s.z), t->y - s.y);
}
static void comeIn(Game *g, bool fromChute) {
    WindTrip *t = &g->winds;
    const bool mouse = carryingFurl(&g->p);
    enter(g, REED_LOFT, fromChute ? -6.2f : 0, fromChute ? 5.6f : -5.7f);
    if (fromChute)
        g->face = g->p.yaw = PI;
    t->aboard = t->racing = t->hold = 0;
    g->page = PLAY;
    g->save = 1;
    g->sound = LAND;
    if (mouse) {
        remember(g, FURL_HOME | (t->lee == 2 ? BY_THE_LEE : 0), 45);
        note(g, "Furl's home   /   A music stand by the door");
    } else
        note(g, g->p.loft & FURL_HOME ? "The Reed Loft" : "Three cold pipes   /   Nobody home");
}
bool crossFlight(Game *g, Cmd c) {
    WindTrip *t = &g->winds;
    if (!(g->p.loft & FURL_ASKED))
        return false;
    if (carryingFurl(&g->p) && t->lee < 2 && gap(t, leePosts[t->lee]) < 6) {
        t->lee++;
        g->sound = CHIME;
        note(g, t->lee == 1 ? "It's quiet here. Can we go by the other flag too?" : "I can see my house! The red sails!");
    }
    if (goalOpen(&g->p, GO_KITE) && gap(t, windGoals[GO_KITE]) < 8) {
        t->near = GO_KITE + 1;
        if (gap(t, windGoals[GO_KITE]) < 5.5f && t->speed < 6.5f) {
            if (++t->hold > STEADY_FOR)
                t->hold = STEADY_FOR;
            if (t->hold == STEADY_FOR && c.hit & A) {
                remember(g, FURL_FOUND, 40);
                t->hold = t->near = t->lee = t->done = 0;
                t->goal = GO_LOFT;
                t->steer = false;
                note(g, "Furl has your collar   /   Up for the sheltered way");
            }
        } else
            t->hold = 0;
    }
    if (gap(t, windGoals[GO_LOFT]) < 6) {
        comeIn(g, false);
        return true;
    }
    return false;
}

bool loftSiteOpen(const Save *p, int site) {
    if (site == LOFT_CHUTE || site == CHUTE_BACK)
        return p->loft & REEDS_SING;
    if (site == LOFT_FURL)
        return p->loft & FURL_HOME;
    return site >= LOFT_OUT && site <= LOFT_SCORE && (p->loft & FURL_ASKED);
}
static void liftReed(Save *p, int i) {
    const unsigned one = REED_WEST << (2 * i);
    p->loft += reedLevel(p, i) == 2 ? -2 * one : one;
}
static const char *playReed(Game *g, int i) {
    Save *p = &g->p;
    if (!(p->loft & FURL_HOME))
        return "A slot shaped like a very small paw. There's something missing. The kite's still tugging out there.";
    liftReed(p, i);
    if (i != 1)
        liftReed(p, 1);
    const int l = reedLevel(p, 0), m = reedLevel(p, 1), r = reedLevel(p, 2);
    g->save = 1;
    g->sound = (int[]){TONE_LOW, TONE_HIGH, TONE_TOP}[reedLevel(p, i)];
    if (l == 2 && m == 0 && r == 1 && !(p->loft & REEDS_SING)) {
        remember(g, REEDS_SING, 65);
        return "Three clear notes. The mist rolls back. A light comes on over the chute to Flannel's. You can see Wobble down there, waving both wings.";
    }
    if (l == 0 && m == 2 && r == 0 && p->loft & REEDS_SING && !(p->loft & REED_SECRET)) {
        remember(g, REED_SECRET | GOLD_THREAD, 35);
        return "A fourth note, very soft. The little spindle under the arch spins a thread of sunlight! Fly with it, or put it back on the spindle.";
    }
    static const char *const names[] = {"low", "middle", "high"};
    static char message[154];
    snprintf(message, sizeof message, "Left to right   /   %s, %s, %s.   %s", names[l], names[m], names[r],
             i == 1 ? "Only the middle moves." : "The middle goes up a step with it. After high comes low.");
    return message;
}
const char *loftVisit(Game *g, int site) {
    Save *p = &g->p;
    if (!loftSiteOpen(p, site))
        return NULL;
    if (site == LOFT_OUT) {
        landHome(g);
        return NULL;
    }
    if (site == CHUTE_BACK) {
        comeIn(g, true);
        return NULL;
    }
    if (site == LOFT_CHUTE) {
        enter(g, AIRING, -2.7f, -3.7f);
        g->save = 1;
        g->sound = WHIRL;
        note(g, "A quick way down the laundry chute");
        return NULL;
    }
    if (site == LOFT_FURL) {
        if (!(p->loft & REEDS_SING))
            return "I'm Furl. I was meant to let go. The two outside reeds are tied to the middle one. Set them first. Then the middle. We can keep trying.";
        if (p->loft & REED_SECRET)
            return p->loft & GOLD_THREAD ? "I've seen your thread hanging there in the dark. Last night a moth followed it all the way home."
                                         : "A bit of sunshine on a bobbin. There's a sight I never thought I'd see.";
        return "Here. Under the arch. This was a song for the night riders. Hardly anybody saw them come home. Somebody always heard.";
    }
    if (site == LOFT_SCORE) {
        if (!(p->loft & FURL_HOME))
            return "A pawprint in the dust, a long red thread and a note. 'Gone to put the kite up. Back for tea.' Tea's cold.";
        return "The way home   /   HIGH, LOW, MIDDLE. Three pipes, left to right as you come in. The outside handles also raise the middle.";
    }
    if (site == LOFT_ECHO) {
        if (!(p->loft & REEDS_SING))
            return "The last of the mist has settled under this arch. There's carving on the little spindle, almost too fine to see.";
        if (!(p->loft & REED_SECRET))
            return "The night riders   /   LOW, HIGH, LOW. A little spool on a spindle, with nothing wound round it.";
        p->loft ^= GOLD_THREAD;
        g->save = 1;
        g->sound = CHIME;
        return p->loft & GOLD_THREAD ? "You wind sunlight round your wrist. Your dragon will trail it through the clouds."
                                     : "You wind the thread back on the little spindle. There's a warm spot on the boards.";
    }
    return playReed(g, site - LOFT_WEST);
}
