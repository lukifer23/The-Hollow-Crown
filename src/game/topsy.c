#include "conversations.h"
#include "earnings.h"
#include "game.h"

#define TURN(words) words[g->topsy.again++ % COUNT(words)]

bool topsyOpen(const Save *p) { // Number seven has been hanging by its knees, to see what it was like
    return p->playtime & SEVENTH_UP;
}
bool chandelierSettled(const Save *p) {
    return p->topsy & (BEAT_CHANDELIER | DANCED);
}
bool validTopsy(const Save *p) {
    static const unsigned after[][2] = {{(unsigned)TOPSY_BITS & ~(unsigned)ASKED_TOPSY, ASKED_TOPSY},
                                        {(unsigned)TOPSY_BITS & ~(unsigned)(ASKED_TOPSY | SAW_TOPSY), SAW_TOPSY},
                                        {SAID_HELLO, MET_OVERHEAD},
                                        {SAW_TOPSIDE, SAID_HELLO},
                                        {FOUND_EIGHTH | SAW_CHANDELIER, SAW_TOPSIDE},
                                        {HAS_WALTZ | BEAT_CHANDELIER | DANCED, SAW_CHANDELIER},
                                        {EIGHTH_UP, FOUND_EIGHTH}};
    unsigned k = p->topsy;
    if (k & ~(unsigned)TOPSY_BITS || (k && !topsyOpen(p)))
        return false;
    for (int i = 0; i < COUNT(after); i++)
        if ((k & after[i][0]) && (k & after[i][1]) != after[i][1])
            return false;
    if ((k & BEAT_CHANDELIER && k & DANCED) || (k & HAS_WALTZ && chandelierSettled(p)) || (k & CLOAKROOM && !chandelierSettled(p)))
        return false; // One or the other, and it keeps the music box
    if (!k && p->tracked == Q_TOPSY && !hasLead(p, Q_TOPSY))
        return false;
    return (p->area != TOPSY || k & SAW_TOPSY) && (p->area != TOPSIDE || k & SAW_TOPSIDE);
}
bool topsySiteOpen(const Save *p, int site) {
    if (site == TURN_OVER)
        return p->topsy & SAID_HELLO;
    if (site == CHANDELIER_FRIEND || site == CLOAK_BOX)
        return chandelierSettled(p);
    return true;
}

// clang-format off
static const Chapter ask = {1, {0, NOUGHT, "Ask Nought about the upside-down arrow"},
                            "Seven stars. Number seven has started hanging by its knees. It says it wants to see what number eight sees.",
                            "Nought is on the first of the Starless Isles, by the teapot. Rime's lamp takes you."};
static const Chapter fly = {1, {0, POT_WHEEL, "Fly to Topsy"},
                            "One arrow was always upside down. Nobody ever nailed it back, because it was right.",
                            "Climb aboard the teapot and take the big spoon. It'll ask you where to."};
static const Chapter mayor = {1, {0, OVERHEAD, "Talk to Mrs. Overhead"},
                              "The whole town's on the ceiling! There's somebody hanging by her knees in the middle of it, waving goodbye.",
                              "Mrs. Overhead is in the middle of the island, on a bar between two posts. Her head's at the bottom."};
static const Chapter supper[SUPPERS] = { // The next one, which is the one before
    {1, {0, COURSE + SAY_HELLO, "Say hello"},
     "You've washed up, and had pudding, and had soup. There's only the start left.",
     "There's a front door standing by itself on the east side of the island. Go and say hello."},
    {1, {0, COURSE + SOUP_POT, "Have some soup"},
     "You've washed up, and you've had pudding. So it's nearly the beginning.",
     "The soup is on the west side, past the teapot. Soup comes before pudding, so it comes after it."},
    {1, {0, COURSE + PUDDING_TROLLEY, "Have some pudding"},
     "That's the washing up done. Now there's something to have washed up after.",
     "The pudding trolley is in the north-east."},
    {1, {0, COURSE + WASHING_UP, "Start supper at the end"},
     "The card says HELLO, SOUP, PUDDING, WASHING UP. In Topsy you begin at the end and go on till you get to the start.",
     "The LAST thing on the card comes FIRST. If you do one too soon, everybody only claps. They're very polite."}};
static const Chapter turn = {1, {0, TURN_OVER, "Turn over"},
                             "'Goodbye!' you said, and everybody cheered. Now that you've had supper, you can come up. Or down. It depends who's asking.",
                             "There's a rope with a knot in it at the north end. Hold on, and don't look at the floor. It won't be there."};
static const Chapter lantern = {1, {0, TOP_LANTERN, "Find the lantern that isn't one"},
                                "You're the right way up, and the ground's on the ceiling. Upsy hung six lanterns up here. There are seven.",
                                "Have a look at all seven. Lanterns don't usually wink."};
static const Chapter tell = {1, {0, NOUGHT, "Bring number eight home"},
                             "Number eight was being a lantern! It had been one for ages. Nobody had noticed, and it was very proud.",
                             "Turn back over, then take the teapot's big spoon back to Nought's."};
static const Chapter done = {0, {0, -1, "Eight stars over Brindlewick"},
                             "Eight! It's hanging the wrong way up, and none of the others like to say. They wave at you from Topsy when you leave, and shout HELLO.",
                             "The teapot will take you back to Topsy any time. Start with goodbye."};
// clang-format on
const Chapter *topsyChapter(const Save *p) {
    unsigned k = p->topsy;
    return !(k & ASKED_TOPSY)    ? &ask
           : !(k & SAW_TOPSY)    ? &fly
           : !(k & MET_OVERHEAD) ? &mayor
           : !(k & SAID_HELLO)   ? &supper[WASHING_UP]
           : !(k & SAW_TOPSIDE)  ? &turn
           : !(k & FOUND_EIGHTH) ? &lantern
           : !(k & EIGHTH_UP)    ? &tell
                                 : &done;
}
// None of this is saved, so the save doesn't know which course you're on, or where you've looked. The needle does.
static const Chapter *stepNow(const Game *g) {
    static const Chapter askHer = {1, {0, OVERHEAD, "Ask what comes before that"},
                                   "That's one end of supper done. In Topsy you go on till you get to the start.",
                                   "The card says HELLO, SOUP, PUDDING, WASHING UP. Go backward along it, or ask Mrs. Overhead what's next."};
    static const Chapter look[TOP_LANTERNS] = {
#define LOOK(i) {1, {0, TOP_LANTERN + i, "Find the lantern that isn't one"}, "Upsy hung six lanterns up here. There are seven.", "Have a look at all seven. Lanterns don't usually wink."}
        LOOK(0), LOOK(1), LOOK(2), LOOK(3), LOOK(4), LOOK(5), LOOK(6)};
#undef LOOK
    const TopsyTrip *s = &g->topsy;
    const Chapter *c = topsyChapter(&g->p);
    if (c == &supper[WASHING_UP] && s->supper)
        return s->tries > 1 ? &supper[WASHING_UP - s->supper] : &askHer; // Twice is quite enough clapping
    if (c == &lantern)
        for (int i = 0; i < TOP_LANTERNS; i++)
            if (!(s->lit >> i & 1))
                return look + i;
    return c;
}
const Task *topsyNow(const Game *g) {
    const Chapter *c = stepNow(g);
    return c != topsyChapter(&g->p) && sites[c->task.site].area == g->p.area ? &c->task : NULL;
}
const Task *topsyTask(const Save *p, int quest) {
    bool here = p->area == TOPSY || p->area == TOPSIDE;
    if (quest != Q_TOPSY || completed(p, Q_TOPSY))
        return here ? roadTo(p->area, STARLESS) : NULL;
    if (!topsyOpen(p))
        return here ? roadTo(p->area, STARLESS) : playTask(p, Q_PLAY);
    const Task *next = &topsyChapter(p)->task;
    int to = sites[next->site].area;
    return to == p->area ? next : roadTo(p->area, to);
}
const char *topsyHint(const Game *g, int quest) {
    const Task *t = topsyTask(&g->p, quest);
    const Chapter *c = topsyChapter(&g->p);
    if ((g->p.area == TOPSY || g->p.area == TOPSIDE) && (!t || t->site != c->task.site))
        return g->p.area == TOPSY ? "The teapot is parked at the south end. It'll take you back to Nought's." : "The rope with a knot in it is at the south end. It turns you back over.";
    return t && t->site == c->task.site ? stepNow(g)->hint : NULL;
}

static const char *learn(Game *g, unsigned fact, int sound, const char *said) {
    g->p.topsy |= fact;
    g->save = 1;
    g->sound = sound;
    leadQuest(g, Q_TOPSY);
    return said;
}
const char *noughtTopsy(Game *g) {
    Save *p = &g->p;
    unsigned k = p->topsy;
    if (!topsyOpen(p) || g->isle.hid || g->teapot.rising || g->sea.rising || g->play.rising)
        return NULL;
    if (!(k & ASKED_TOPSY))
        return learn(g, ASKED_TOPSY, GUEST_CALL, "One arrow's upside down. I've been turning it round for years, and it keeps turning back. So I expect it's RIGHT. Big spoon! Hold on to your hat.");
    if (!(k & SAW_TOPSY))
        return "The big spoon will ask you where to. Say Topsy. If they say goodbye, you've only just got there.";
    if (!(k & FOUND_EIGHTH))
        return "I went to supper in Topsy once. I did the washing up, and then I wasn't hungry.";
    if (!(k & EIGHTH_UP)) {
        gainExperience(p, 140);
        g->topsy.rising = RISING_TICKS;
        return learn(g, EIGHTH_UP, BELL, "It was being a LANTERN? For how long? That's DEDICATION. Up you go! No, the other way. Never mind. EIGHT! It looks quite happy like that.");
    }
    return NULL;
}
static const char *overhead(Game *g) {
    static const char *const after[] = {"Goodbye! Did you have a lovely time? You're going to. Come in, come in. Mind the ceiling. It's where you keep your floor.",
                                        "I went to YOUR town once. I had to hold on to a table the whole time. How do you stop your soup falling up?", "Hello! Oh, are you off? We only say hello when somebody's leaving. It gives them something to come back to."};
    unsigned k = g->p.topsy;
    g->sound = CHIME;
    if (!(k & MET_OVERHEAD))
        return learn(g, MET_OVERHEAD, GUEST_CALL, "GOODBYE! I'm Mrs. Overhead. You're the wrong way up, dear, but we won't say a word. You'll stay to supper? We always start at the end. It's washing up FIRST.");
    if (k & SAID_HELLO)
        return TURN(after);
    static const char *const next[SUPPERS] = {"Nearly at the beginning! There's only HELLO left. The front door is over there. It hasn't got a house. It's shy.",
                                              "Now SOUP. Soup comes before pudding, so naturally you have it after.", "Now PUDDING. You've earned it. You did the washing up.",
                                              "It's on the card, dear. HELLO, SOUP, PUDDING, WASHING UP. So the LAST thing comes FIRST. The tub is by the rope."};
    return next[WASHING_UP - g->topsy.supper];
}
static const char *tumble(Game *g) {
    static const char *const early[] = {"Upsy. I make shoes. They go on your head. Where do YOU put yours? ...On your FEET? But that's where the sky is!", "This is a left boot. It's for the left side of your head.",
                                        "I hung the lanterns up there. Well. I stood them up. They're on strings, so they don't float off."};
    static const char *const seven[] = {"I hung six lanterns up there. I counted this morning, and there are SEVEN. I haven't been hanging extra ones. I'd remember.", "One of my lanterns winked at me. They don't come with a wink. I'd have charged more."};
    unsigned k = g->p.topsy;
    g->sound = UI;
    if (k & SAID_HELLO && !(k & FOUND_EIGHTH))
        return TURN(seven);
    if (k & FOUND_EIGHTH && g->topsy.again % 4 == 0)
        return g->topsy.again++, "It was a STAR? I thought it was some of my best work.";
    return TURN(early);
}
static const char *loft(Game *g) {
    static const char *const words[] = {"Uncle Loft. I'm only resting my eyes. The rest of me's just keeping them company.", "I'm reading the paper. It's upside down. No, don't turn it round. You'll spill the news.",
                                        "I've been to the ground, you know. Horrible. Everybody's hats kept staying on."};
    Save *p = &g->p;
    unsigned k = p->topsy;
    g->sound = UI;
    if (k & HAS_WALTZ)
        return "Stand by the sign, wind it up, and count to three. ONE two three. If it treads on your foot, say it was your fault. It minds.";
    if (k & SAW_CHANDELIER && !chandelierSettled(p))
        return learn(g, HAS_WALTZ, CHIME, "The Chandelier? It's only sulking. It's been to nine hundred dances, and nobody's ever asked IT. Here. That's my music box. It does a waltz.");
    return TURN(words);
}
static const char *course(Game *g, int which) { // Hello, soup, pudding, washing up. Only not in that order
    static const char *const before[SUPPERS] = {"It's a front door. There's no house behind it. It says PLEASE KNOCK, upside down.", "It's soup. It's in a pot on the floor, which means that somebody's dropped it, or else it's yours.",
                                                "It's a pudding trolley. There's a pudding on it, under a lid. The lid's trying to float.", "It's a tub full of bubbles. The bubbles go down."};
    static const char *const early[SUPPERS] = {"You knock, and shout HELLO! Everybody claps. They think it's a joke. You haven't even had your soup!", "Soup? NOW? Everybody claps. You can't have soup till you've had your pudding.",
                                               "You reach for the pudding. Everybody claps. You can't have pudding with clean plates! Do the washing up."};
    static const char *const after[SUPPERS] = {"You knock, and shout HELLO. Somebody shouts GOODBYE. It's nice to be asked.", "It's still warm. It's going to be boiling by the time they've made it.", "There's a slice missing. It's always been missing. That's your slice.",
                                               "They're spotless. It must be nearly supper time."};
    static const char *const good[SUPPERS] = {NULL, "Soup   /   Three of four. You blew on it till it was hot", "Pudding   /   Two of four. You put your slice back at the end", "Washing up   /   One of four. The plates are filthy now. Well done!"};
    TopsyTrip *s = &g->topsy;
    unsigned k = g->p.topsy;
    g->sound = UI;
    if (!(k & MET_OVERHEAD))
        return before[which];
    if (k & SAID_HELLO || which > WASHING_UP - s->supper)
        return after[which];
    if (which != WASHING_UP - s->supper) {
        s->tries++;
        s->clap = 60;
        g->sound = RUSTLE;
        return early[which];
    }
    s->supper++;
    if (which != SAY_HELLO) {
        g->sound = TONE_HIGH;
        note(g, good[which]);
        return NULL;
    }
    gainExperience(&g->p, 45);
    return learn(g, SAID_HELLO, TRUE_NOTE, "'HELLO!' you shout. 'HELLO!' shouts the whole of Topsy. What a good start! Upsy has made you a boot. It goes on your head. Come up and see us!");
}
static const char *lantern_(Game *g, int i) {
    static const char *const words[TOP_LANTERNS - 1] = {"It's a lantern. It smells of oranges.", "It's a lantern. There's a moth in it, reading.", "It's a lantern. It says THIS WAY UP. The arrow points at your feet.",
                                                    "It's a lantern. It's a bit wonky. Upsy did this one last.", "It's a lantern. It's humming. No, that's you.", "It's a lantern. You give it a hard look. It's still a lantern."};
    TopsyTrip *s = &g->topsy;
    bool star = i == NOT_A_LANTERN;
    s->lit |= 1u << i;
    g->sound = UI;
    if (!star)
        return words[i > NOT_A_LANTERN ? i - 1 : i];
    if (g->p.topsy & FOUND_EIGHTH)
        return "There's just a bit of string here now. Upsy's left a note on it. THANK YOU FOR YOUR HELP. WE ARE NOW SIX.";
    gainExperience(&g->p, 60);
    return learn(g, FOUND_EIGHTH, TRUE_NOTE, "It's a lantern. It winks at you. It's NOT a lantern! 'I've been one for AGES,' says number eight. 'Was I good? Did you think I was good?'");
}

// ---- The Chandelier. Nobody's ever asked it to dance
static void settle(Game *g, unsigned how, const char *said) {
    Save *p = &g->p;
    int xp = p->xp, gold = p->gold;
    for (int i = 0; i < PROJECTILES; i++)
        if (g->fight.shots[i].owner >= 0)
            g->fight.shots[i].left = 0;
    for (int n = BALL_FOES; n < BALL_END; n++)
        if (g->enemy[n].hp > 0) {
            g->enemy[n].hp = g->enemy[n].drive = g->enemy[n].wind = g->enemy[n].wave = 0;
            g->enemy[n].fading = STILL_TICKS;
        }
    p->topsy = (p->topsy | SAW_CHANDELIER | how) & ~(unsigned)HAS_WALTZ;
    bookmark(g, LEAF_CHANDELIER);
    gainExperience(p, 95);
    p->gold = p->gold > 9934 ? 9999 : p->gold + 65;
    g->save = 1;
    g->sound = TRUE_NOTE;
    char line[80];
    snprintf(line, sizeof line, "%s", said);
    appendEarnings(line, sizeof line, p->xp - xp, p->gold - gold);
    note(g, line);
}
bool ballFoe(int n) {
    return n >= BALL_FOES && n < BALL_END;
}
static void lightUp(Game *g, int n) {
    const Encounter *e = encounters + n;
    g->enemy[n] = (Enemy){.x = e->x, .z = e->z, .hp = e->hp, .yaw = PI, .state = PATROL};
}
void wakeBall(Game *g) {
    g->topsy.dark = 0, g->topsy.paid = 0;
    for (int n = BALL_FOES; n < BALL_END; n++) {
        lightUp(g, n);
        if (g->p.area != TOPSIDE || chandelierSettled(&g->p))
            g->enemy[n].hp = 0;
    }
}
int candlesLit(const Game *g) {
    int lit = 0;
    for (int n = BALL_FOES; n < CHANDELIER_FOE; n++)
        lit += g->enemy[n].hp > 0;
    return lit;
}
int ballBlow(Game *g, int n, int amount) {
    if (behindLine(g, n)) {
        if (!g->notice)
            note(g, "The gold line works both ways");
        return 0;
    }
    if (encounters[n].kind != CHANDELIER)
        return amount;
    if (g->topsy.dark)
        return amount + amount / 2;
    if (!g->notice)
        note(g, "It's much too bright to look at   /   Put the candles out");
    return amount > 5 ? amount / 4 : 1;
}
void ballWon(Game *g, int n) {
    g->enemy[n].drive = g->enemy[n].wave = 0;
    if (encounters[n].kind == CHANDELIER) {
        settle(g, BEAT_CHANDELIER, "Only one candle now. It's cozy");
        return;
    }
    bookmark(g, LEAF_WICK);
    unsigned bit = 1u << (n - BALL_FOES);
    if (!(g->topsy.paid & bit))
        gainExperience(&g->p, 4), g->save = 1;
    g->topsy.paid |= bit;
    g->sound = CHIME;
    int left = candlesLit(g);
    char said[64];
    snprintf(said, sizeof said, left ? "Pff!   /   %d still lit" : "Pff!   /   That's all of them", left);
    note(g, said);
}
void chandelierMood(Game *g, int n, float d) { // A sweep, and then three drips of wax
    Enemy *e = g->enemy + n;
    e->pulse = 0;
    e->move = e->attacks % 2 ? BLOTS : 0;
    (void)d;
}
static void candlelight(Game *g) {
    TopsyTrip *s = &g->topsy;
    Enemy *e = g->enemy + CHANDELIER_FOE;
    if (e->hp <= 0 || chandelierSettled(&g->p)) {
        s->dark = 0;
        return;
    }
    if (!s->dark) {
        if (candlesLit(g))
            return;
        s->dark = e->stun = GONE_DARK;
        e->wind = e->drive = e->wave = 0;
        g->sound = CHIME;
        note(g, "It's gone dark!   /   Now!");
        return;
    }
    if (--s->dark)
        return;
    e->stun = 0;
    for (int n = BALL_FOES; n < CHANDELIER_FOE; n++)
        lightUp(g, n);
    g->sound = WHIRL;
    note(g, "It's lit them all again   /   Put the candles out");
}
static const char *danceSign(Game *g) {
    Save *p = &g->p;
    if (chandelierSettled(p)) {
        g->sound = UI;
        return "It used to say DANGER. Now it says DANCING TONIGHT. And under that, very small, BRING SOMEBODY. OR DON'T. THERE'S ME.";
    }
    if (p->topsy & HAS_WALTZ) {
        settle(g, DANCED, "It only trod on your foot once");
        return "You wind up the box. ONE two three. The Chandelier puts out one arm, very slowly. 'Me?' it says. You go round and round till the box runs down.";
    }
    p->topsy |= SAW_CHANDELIER;
    bookmark(g, LEAF_CHANDELIER);
    g->save = 1;
    g->sound = TONE_LOW;
    return "DANGER past the gold line. The Chandelier is in the ballroom, and it's in a mood. You never need to go. Uncle Loft knows it quite well.";
}

const char *topsyVisit(Game *g, int site) {
    Save *p = &g->p;
    if (site >= COURSE && site < COURSE + SUPPERS)
        return course(g, site - COURSE);
    if (site >= TOP_LANTERN && site < TOP_LANTERN + TOP_LANTERNS)
        return lantern_(g, site - TOP_LANTERN);
    switch (site) {
    case TOPSY_POT:
        openPotChoice(g);
        return NULL;
    case OVERHEAD:
        return overhead(g);
    case UPSY:
        return tumble(g);
    case UNCLE_LOFT:
        return loft(g);
    case TURN_OVER:
        enter(g, TOPSIDE, 0, -18.6f);
        g->p.yaw = g->face = 0;
        if (!(p->topsy & SAW_TOPSIDE))
            learn(g, SAW_TOPSIDE, TRUE_NOTE, NULL), note(g, "Over you go!   /   That's better. Or is it?");
        wakeBall(g);
        g->sound = WHIRL;
        return NULL;
    case TURN_BACK:
        enter(g, TOPSY, 0, 9.8f);
        g->p.yaw = g->face = PI;
        g->sound = WHIRL;
        return NULL;
    case DANCE_SIGN:
        return danceSign(g);
    case CHANDELIER_FRIEND: {
        static const char *const words[] = {"'Was that THREE?' says the Chandelier. 'I was counting. I got to three again.' It does a very small twirl.", "'I've saved you a dance,' says the Chandelier. 'I've saved you all of them.' It drips on your boot. 'Sorry.'"};
        g->sound = CHIME;
        return TURN(words);
    }
    case CLOAK_BOX: {
        Save next = *p;
        if (p->topsy & CLOAKROOM)
            return g->sound = UI, "One ticket. It says 8. You leave it, in case somebody comes back for their hat.";
        if (!changeStock(&next, SKY_GLASS, 2))
            return g->sound = UI, "There's something shiny in it, but your bag is full. It'll keep.";
        next.topsy |= CLOAKROOM;
        next.gold = next.gold > 9949 ? 9999 : next.gold + 50;
        *p = next;
        g->save = 1;
        g->sound = CHIME;
        return "Everything that fell out of everybody's pockets while they were dancing. 50 coins, two bits of sky glass, and nine hundred buttons.";
    }
    }
    return NULL;
}
void topsyTick(Game *g) {
    TopsyTrip *s = &g->topsy;
    s->rising -= s->rising > 0 && g->page == PLAY;
    s->clap -= s->clap > 0;
    if (g->page == PLAY && g->p.area == TOPSIDE)
        candlelight(g);
}
