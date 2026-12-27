#include "conversations.h"
#include <stdio.h>
#include <string.h>

// Nine more. Several of these don't keep still, so they get a moment of every
// sixtieth of a second. None of them can be lost, and none of them is a race.
static const unsigned finish[FAR_CALLS] = {TOAST_GOLDEN, WOOL_WOUND, BUBBLES_DONE, 0, NEWTS_TUCKED, BOOKS_SORTED, PORTRAIT_DONE, TOYS_MET, 0};

// The first one with anything left to do.
int nextVisit(const Save *p) {
    int here = callOf(p->area) - FIRST_VISIT;
    if ((unsigned)here < FAR_CALLS && (finish[here] & ~p->visits))
        return FIRST_VISIT + here;
    for (int i = 0; i < FAR_CALLS; i++)
        if (!sawCall(p, FIRST_VISIT + i) || (finish[i] & ~p->visits))
            return FIRST_VISIT + i;
    return FIRST_VISIT;
}
bool visitsAllDone(const Save *p) {
    enum { SHARES = TOAST_SHARE * 3 | QUIET_SHARE * 3 | COCOA_SHARE * 3 };
    return (p->visits | SHARES) == VISITS_BITS;
}
bool validFarCalls(const Save *p) {
    static const struct { unsigned done; int call; } shops[] = {{TOAST_SHARE * 3u, TOAST_WORKS}, {QUIET_SHARE * 3u, QUIET_KITCHEN}, {COCOA_SHARE * 3u, COCOA_HOUSE}};
    if (p->visits & ~(unsigned)VISITS_BITS)
        return false;
    int here = callOf(p->area);
    if (here >= FIRST_VISIT && !sawCall(p, here))
        return false;
    for (int i = 0; i < FAR_CALLS; i++)
        if ((p->visits & finish[i]) && !sawCall(p, FIRST_VISIT + i))
            return false;
    const int tills[] = {p->toastTill, p->quietTill, p->cocoaTill};
    for (int i = 0; i < 3; i++)
        if (((p->visits & shops[i].done) && !sawCall(p, shops[i].call)) || tills[i] < 0 || tills[i] > tradeLimit(TOAST_TRADE + i) ||
            (tills[i] && !tradeShare(p, TOAST_TRADE + i)))
            return false;
    return true;
}
static void done(Game *g, unsigned bit) {
    callReward(g, &g->p.visits, bit, 20, 25);
}
// Something happened all by itself, so whoever's in the room says so.
static void speakUp(Game *g, int site, const char *line) {
    g->dialog = site;
    g->page = TALK;
    g->speaking = 0;
    snprintf(g->msg, sizeof g->msg, "%s", line);
}
#define TURN(words) words[g->call.again++ % COUNT(words)]

// The Toast Works. Down it goes, and up it comes when it's gold.
int toastStage(int clock) {
    return !clock ? NO_TOAST : clock < BREAD_WARM ? WARM_BREAD : clock < TOAST_GOLD ? TOAST_READY : clock < TOAST_DARK ? TOO_BROWN : CHARCOAL;
}
static const char *lever(Game *g) {
    static const char *const gold[] = {"TING! Gold again! Pop bows to the toaster. The toaster doesn't bow back. It's working. You feel ready for anything.",
                                       "TING! You could read a book by that. Pop does. It's a short book, and it's about toast. You feel ready for anything."};
    int is = toastStage(g->call.clock);
    if (is == NO_TOAST) {
        g->call.clock = 1;
        g->sound = RUSTLE;
        note(g, "Down it goes! Pull it up when it's GOLD");
        return NULL;
    }
    g->call.clock = 0;
    g->sound = is == TOAST_READY ? CHIME : TONE_LOW;
    if (is == WARM_BREAD)
        return "Clunk. That's warm bread. It looks at you hopefully. Give it a bit longer next time, until it's gold all over.";
    if (is == TOO_BROWN)
        return "That one's rather brown. It snaps like a roof tile. Pop has a customer who likes them like that. He's a roofer. Try again!";
    if (is == CHARCOAL)
        return "That isn't toast any more. That's a hat. Pop puts it on the shelf with the others. There are a lot of others. Try again!";
    feedCaller(g);
    if (g->p.visits & TOAST_GOLDEN)
        return TURN(gold);
    done(g, TOAST_GOLDEN);
    return "TING! Gold all over! People come in from the street to look. Pop wipes away a tear, with a crust. You get 20 coins, and you eat the evidence.";
}

// Hats for Chimneys. The end of the wool has gone for a walk.
static const char *purl(Game *g) {
    g->sound = CHIME;
    if (g->p.visits & WOOL_WOUND)
        return "The big chimney by the forge has a bobble hat now. It's stopped coughing! The little ones all want one. I shall need more wool, and no more visitors' feet.";
    return "I'm Purl. I knit hats for chimneys, so they don't catch cold. But I've lost the END of my wool! It starts at the armchair. Follow it for me, would you?";
}
static const char *woolStop(Game *g, int k) {
    static const char *const found[WOOL_STOPS] = {"Under the armchair, twice round the leg, and off towards the tall clock. There's a cushion with teeth marks in it.",
                                                  "In at the clock's front door and out at the back. The clock says ten past wool. It goes on to the teapot.",
                                                  "Into the teapot, and out of the spout! The tea's a bit fluffy. Now it's heading for the window.",
                                                  "Round the window catch, in a bow. Who did that? It goes across to the stove, and up.", ""};
    static const char *const nothing[WOOL_STOPS] = {"An armchair, knitted. It's still warm. The wool's been here already.",
                                                    "A tall clock in a long scarf. There's no wool in it yet. You could follow it from the armchair.",
                                                    "A big blue teapot, in a hat. There's only tea in it. You could follow the wool from the armchair.",
                                                    "A window with a knitted curtain. There's no loose end here. You could follow the wool from the armchair.",
                                                    "The stove has a hat on its pipe. No loose end here. You could follow the wool from the armchair."};
    if (g->p.visits & WOOL_WOUND)
        return k == 4 ? "The stove has a new hat. It's purring." : k == 0 ? "The armchair has a jumper on. It's a better fit than yours." : "All wound up, and not a loose end anywhere. You check your foot, to be sure.";
    int at = g->call.step;
    if (k != at) {
        g->sound = RUSTLE;
        return k < at ? "It's been this way. You can see it going on across the floor." : nothing[k];
    }
    if (++g->call.step < WOOL_STOPS) {
        g->sound = CHIME;
        return found[k];
    }
    done(g, WOOL_WOUND);
    return "Up the pipe, over the roof, in at the door, and... it's tied to YOUR foot. It has been the whole time! Purl laughs so much she drops nine stitches. 20 coins.";
}
static const char *tryHat(Game *g) {
    static const char *const hats[] = {"You try one on. It comes down to your knees, and it smells of soot. A chimney would look lovely in it.",
                                       "This one has ear flaps. Chimneys don't have ears. Purl says you can't be too careful.",
                                       "This one has a hole in the top, for the smoke. Your hair sticks out of it. Purl says it suits you."};
    g->sound = RUSTLE;
    return TURN(hats);
}

// The Bubble House. Seven of them, and they don't mind a bit.
Point bubbleAt(int k, int clock, float *high) {
    float t = clock * DT, a = t * (.32f + .05f * (k % 3)) * (k % 2 ? 1 : -1) + k * 2 * PI / BUBBLES;
    float r = k % 2 ? 2.5f : 1.25f;
    *high = fminf(1.15f + .1f * (k % 3), .5f + t * .5f) + .16f * sinf(t * 1.3f + k);
    // They start at the tub, and wander off round the room
    float s = fminf(1, t / 2.5f);
    s = s * s * (3 - 2 * s);
    return (Point){3.6f + (-.35f + r * 1.25f * sinf(a) - 3.6f) * s, 2.4f + (-.7f + r * cosf(a) - 2.4f) * s};
}
static const char *blowPipe(Game *g) {
    g->call.clock = 1;
    g->call.filed = 0;
    g->sound = CHIME;
    note(g, "Seven bubbles! Walk into them");
    return NULL;
}
static const char *suds(Game *g) {
    g->sound = CHIME;
    if (g->p.visits & BUBBLES_DONE)
        return "They're not really gone, you know. When you pop one, a very small bit of somebody's bath goes 'wheee.' Have another go! Blow the big pipe.";
    return "I'm Suds! This is the bubble house. Blow the big pipe and seven come out. Pop all seven, just by walking into them, and I'll give you the prize!";
}
static void bubbleTick(Game *g) {
    static const int tone[BUBBLES] = {TONE_LOW, TONE_MIDDLE, TONE_LOW, TONE_MIDDLE, TONE_HIGH, TONE_HIGH, TONE_TOP};
    Call *c = &g->call;
    if (!c->clock)
        return;
    c->clock++;
    if (c->clock < 60)
        return;
    for (int k = 0; k < BUBBLES; k++) {
        float high;
        Point at = bubbleAt(k, c->clock, &high);
        if (c->filed >> k & 1 || dist(at.x - g->p.x, at.z - g->p.z) > .62f)
            continue;
        c->filed |= 1u << k;
        int n = __builtin_popcount(c->filed);
        g->sound = tone[n - 1];
        if (n < BUBBLES) {
            char line[40];
            snprintf(line, sizeof line, "Pop!   /   %d of %d", n, BUBBLES);
            note(g, line);
            return;
        }
        c->clock = 0;
        if (g->p.visits & BUBBLES_DONE) {
            note(g, "Pop!   /   All seven");
            return;
        }
        done(g, BUBBLES_DONE);
        speakUp(g, SUDS, "All seven! And there was something inside the last one. It's a duck! A very small one, made of soap. She's cross. You get 20 coins, and a soapy salute.");
        return;
    }
}

// The Newt Nursery. Old Moss sleeps with one eye.
int mossWatch(const Call *c) {
    int nap = 200 + 45 * (c->woke > 4 ? 4 : c->woke); // Every time it goes wrong there's a bit longer to try
    return c->clock < nap ? MOSS_ASLEEP : c->clock < nap + 45 ? MOSS_STIRS : MOSS_LOOKS;
}
static void mossTick(Game *g, bool moved) {
    Call *c = &g->call;
    if (g->p.visits & NEWTS_TUCKED)
        return;
    int was = mossWatch(c), looked = 200 + 45 * (c->woke > 4 ? 4 : c->woke) + 45;
    if (++c->clock > looked + 110)
        c->clock = 0;
    int is = mossWatch(c);
    if (is != was)
        note(g, is == MOSS_ASLEEP ? "Zzz. Off you go, on tiptoe" : is == MOSS_STIRS ? "Mmf? Old Moss is waking. Stop!" : "One eye's open. Stand very still");
    if (is == MOSS_LOOKS && c->clock > looked + 18 && c->clock < looked + 80 && moved && c->jar) {
        c->jar = 0;
        c->clock = looked + (c->woke++ < 4 ? 125 : 80); // He's seen what he wanted to see, and his next nap is longer
        g->sound = TONE_LOW;
        note(g, "Shh! The blanket hops back in its basket");
    }
}
static const char *lull(Game *g) {
    g->sound = CHIME;
    if (g->p.visits & NEWTS_TUCKED)
        return "All three, fast asleep. Listen. That small one's snoring in tune. Old Moss says you walk like a leaf. He doesn't say that about everybody.";
    return "Shh! I'm Lull. Three newts to tuck in, one blanket each. Old Moss opens ONE EYE now and then. When he looks, stand still! When he snores, tiptoe.";
}
static const char *blankets(Game *g) {
    g->sound = RUSTLE;
    if (g->p.visits & NEWTS_TUCKED)
        return "An empty basket. No, wait. There's one spare blanket in it, fast asleep.";
    if (g->call.jar)
        return "You've got a blanket already. It's holding on to you. Off to one of the cots with it, on tiptoe.";
    g->call.jar = 1;
    note(g, "One small blanket. On tiptoe, now");
    return NULL;
}
static const char *cot(Game *g, int k) {
    static const char *const names[COTS] = {"Pip-Pip's tucked in. Two to go!", "Dollop's tucked in. One to go!", ""};
    if (g->p.visits & NEWTS_TUCKED) {
        static const char *const asleep[COTS] = {"Fast asleep, with his feet out. Newts have a great many toes, when you see them all at once.", "Fast asleep, upside down. She's smiling. It takes a moment to work out which end.",
                                                 "Fast asleep, and snoring in tune. It's 'Goodnight, River.' He's got the low bit."};
        return asleep[k];
    }
    if (g->call.filed >> k & 1)
        return "That one's tucked in already. Don't breathe on those toes. They're ticklish.";
    if (!g->call.jar)
        return "A newt in a cot, wide awake, with cold toes. The blankets are in the basket by the door.";
    g->call.jar = 0;
    g->call.filed |= 1u << k;
    int n = __builtin_popcount(g->call.filed);
    if (n < COTS) {
        g->sound = TONE_MIDDLE;
        note(g, names[n - 1]);
        return NULL;
    }
    done(g, NEWTS_TUCKED);
    return "Three newts, three blankets, and not a sound. Then Old Moss opens his eye, looks straight at you, and winks. Lull gives you 20 coins, wrapped in felt.";
}
static const char *hum(Game *g) {
    static const char *const words[] = {"You hum to Old Moss. He's the size of a sofa. He hums back, and all the spoons in the room lie down.",
                                        "You hum the one about the river. Old Moss's tail goes from side to side, very slowly, and knocks over a chair. Nobody minds.",
                                        "You hum a bit you've made up. He opens an eye. He'd like that bit again, please."};
    g->sound = TONE_LOW;
    return TURN(words);
}

// The Whispering Library. Thin moon on the left, full moon on the right.
static bool sorted(const Call *c) {
    for (int i = 0; i < MOON_BOOKS; i++)
        if (c->book[i] != i)
            return false;
    return true;
}
static const char *mumble(Game *g) {
    g->sound = CHIME;
    if (g->p.visits & BOOKS_SORTED)
        return "They tell it properly now. In the right order it's a story about a moon who goes out for a walk. The last page is just a big yawn. Oh. Excuse me.";
    return "I'm Mumble. Five books that talk in their sleep! They only make sense in order. Thin moon on the left, and fatter and fatter, to the full moon on the right.";
}
static const char *swapBooks(Game *g, int k) {
    Call *c = &g->call;
    if (g->p.visits & BOOKS_SORTED)
        return "'...and then the moon went home,' says the shelf, 'and it was still Tuesday.' Every book sighs at once.";
    int keep = c->book[k];
    c->book[k] = c->book[k + 1];
    c->book[k + 1] = keep;
    if (!sorted(c)) {
        int right = 0;
        for (int i = 0; i < MOON_BOOKS; i++)
            right += c->book[i] == i;
        char line[48];
        snprintf(line, sizeof line, "Shuffle, shuffle   /   %d in the right place", right);
        g->sound = RUSTLE;
        note(g, line);
        return NULL;
    }
    done(g, BOOKS_SORTED);
    return "All in order! The shelf takes a deep breath. 'Once,' it says, 'there was a moon who fancied a walk.' Mumble sits down on the floor to listen. 20 coins.";
}
static const char *readBook(Game *g) {
    static const char *const page[] = {"'The Book of Quiet.' It's very good. All the pages are blank, and somebody has drawn a small duck on the last one.",
                                       "'How to Whisper, Volume Nine.' You hold it up to your ear. It says 'psst.' You say 'what?' It says 'shh.'",
                                       "'The Loudest Dragon in the World.' It's kept inside three other books, so nobody gets a fright."};
    g->sound = RUSTLE;
    return TURN(page);
}

// The painter's house. The hard part is keeping still.
static const char *dab(Game *g) {
    g->sound = CHIME;
    if (g->p.visits & PORTRAIT_DONE)
        return "It's the best thing on the wall! People stop and look up at the window. One of them waved. Stand on the cross if you'd like another. I've plenty of blue.";
    return "A person! With a FACE! I'm Dab. I've only had a bowl of pears to paint for years. Stand on the cross for me, and don't move. Not even your nose.";
}
static const char *pose(Game *g) {
    g->call.clock = 1;
    g->sound = RUSTLE;
    note(g, "Don't move! Dab's painting");
    return NULL;
}
static void poseTick(Game *g, bool moved) {
    Call *c = &g->call;
    if (!c->clock)
        return;
    c->clock++;
    if (moved && c->clock > 20) {
        static const char *const oops[] = {"You moved! Now you've got three elbows", "You moved! Now you've got two noses", "You moved! Now you're a pear"};
        note(g, oops[c->woke++ % COUNT(oops)]);
        g->sound = TONE_LOW;
        c->clock = 0;
        return;
    }
    if (c->clock % 70 == 0)
        g->sound = RUSTLE;
    if (c->clock < STANDING_STILL)
        return;
    c->clock = 0;
    c->played++;
    if (g->p.visits & PORTRAIT_DONE) {
        g->sound = CHIME;
        speakUp(g, DAB, "Done! It's you again, but with more sky. The old one goes to Posy, for the lamp room. She says it keeps the place cheerful.");
        return;
    }
    done(g, PORTRAIT_DONE);
    speakUp(g, DAB, "Done! Look, it's you! Hair, chin, everything! Dab hangs it in the middle of the wall and moves the pears. You get 20 coins. That's what sitters get.");
}
static const char *gallery(Game *g) {
    static const char *const picture[] = {"'Pears.' 'Pears, Evening.' 'Pears, Slightly Later.' 'One Pear, Leaving.' It's rather sad, when you see them in a row.",
                                          "A very small painting of a very big ship. Dab painted it from a description. The description was 'big'.",
                                          "A picture of the sun. It's blue. 'I'd never seen one,' says Dab. 'I went by what people told me. People weren't sure.'"};
    g->sound = CHIME;
    return TURN(picture);
}

// The Toy Mender. Three toys, one bell, and only the slow one is in no hurry.
int toyRun(int toy) {
    static const int ticks[TOYS] = {480, 330, 180};
    return ticks[toy];
}
float toyAt(int toy, int since) {
    int run = toyRun(toy);
    if (since <= 0)
        return 0;
    if (since < run)
        return since / (float)run;
    return since < run + TOY_WAITS ? 1 : fmaxf(0, 1 - (since - run - TOY_WAITS) / (float)TOY_GOES_HOME);
}
static const char *ratchet(Game *g) {
    g->sound = CHIME;
    if (g->p.visits & TOYS_MET)
        return "They've not stopped talking since! The snail does most of it, and it takes him ages. The mouse finishes his sentences.";
    return "I'm Ratchet. These three are friends, and they want to meet at the BELL, all together! But the snail's slow, and the mouse is quick. Who should go first?";
}
static const char *windUp(Game *g, int k) {
    static const char *const names[TOYS] = {"The snail sets off. He's thinking about it", "The duck sets off. Clack, clack, clack", "The mouse sets off. Zip!"};
    if (g->call.toy[k]) {
        note(g, "That one's wound up already. Off it goes!");
        return NULL;
    }
    g->call.toy[k] = 1;
    g->sound = RUSTLE;
    note(g, names[k]);
    return NULL;
}
static void toyTick(Game *g) {
    static const int ding[TOYS] = {TONE_LOW, TONE_MIDDLE, TONE_HIGH};
    Call *c = &g->call;
    int met = 0;
    for (int k = 0; k < TOYS; k++) {
        if (!c->toy[k])
            continue;
        int since = ++c->toy[k], run = toyRun(k);
        if (since == run)
            g->sound = ding[k];
        if (since == run + TOY_WAITS && !(g->p.visits & TOYS_MET))
            note(g, k == 2 ? "The mouse got bored. Let the slow ones go first" : "Nobody came. Home it goes");
        if (since >= run + TOY_WAITS + TOY_GOES_HOME)
            c->toy[k] = 0;
        met += since >= run && since < run + TOY_WAITS;
    }
    if (!met)
        c->played = 0;
    if (met < TOYS || c->played)
        return;
    c->played = 1;
    for (int k = 0; k < TOYS; k++) // Everybody stays a bit longer
        c->toy[k] = toyRun(k) + 1;
    if (g->p.visits & TOYS_MET) {
        g->sound = TRUE_NOTE;
        note(g, "DING! All together again");
        return;
    }
    done(g, TOYS_MET);
    speakUp(g, RATCHET, "DING! All three at once! The snail bows, the duck claps, and the mouse goes round and round in a circle. Ratchet has to sit down. You get 20 coins.");
}
static const char *jackBox(Game *g) {
    const char *const words[] = {"You turn the handle. Tinkle, tinkle, tinkle... nothing. You lean in. 'BOO,' says the box, and then, 'sorry. Was that too much?'",
                                 g->p.table & DAWN_CAME
                                     ? "Tinkle, tinkle... up comes Jack, in his pajamas. 'Do you KNOW what time it is?' he says. You look out of the window. Now you can tell!"
                                     : "Tinkle, tinkle... up comes Jack, in his pajamas. 'Do you KNOW what time it is?' he says. It's evening. It's always evening.",
                                        "Tinkle, tinkle... up comes a small flag. It says BACK SOON."};
    g->sound = CHIME;
    return TURN(words);
}
static const char *cocoaTap(Game *g) {
    static const char *const words[] = {"You turn the tap. Gurgle. Glug. A long way off somebody shouts 'who's got the chocolate?' You have! You feel ready for anything.",
                                        "You turn the tap, and out comes a marshmallow, all by itself, with its hat off. Then the chocolate. You feel ready for anything.",
                                        "You turn it the wrong way, and the whole street goes glug. You turn it the right way. Lovely. You feel ready for anything."};
    feedCaller(g);
    return TURN(words);
}
static const char *quietCrunch(Game *g) {
    static const char *const words[] = {"You try to eat a carrot without a sound. It can't be done. Nine people say 'shh.' You feel ready for anything.",
                                        "You eat a carrot inside a cushion. Better! Now you've got a mouthful of cushion. You feel ready for anything.",
                                        "You suck the carrot until it gives in. It takes a while. Nibble says you've got a gift. You feel ready for anything."};
    feedCaller(g);
    return TURN(words);
}

// A sixtieth of a second in whichever one it is.
void visitTick(Game *g) {
    Call *c = &g->call;
    if (c->book[0] == c->book[1]) { // Just come in, or just been loaded
        static const int shelf[MOON_BOOKS] = {3, 0, 4, 1, 2}; // Somebody dusted them
        memcpy(c->book, shelf, sizeof shelf);
        c->wasX = g->p.x;
        c->wasZ = g->p.z;
    }
    bool moved = dist(g->p.x - c->wasX, g->p.z - c->wasZ) > .006f;
    c->wasX = g->p.x;
    c->wasZ = g->p.z;
    switch (callOf(g->p.area)) {
    case TOAST_WORKS:
        if (c->clock && c->clock < 100000) {
            int was = toastStage(c->clock++), is = toastStage(c->clock);
            if (is != was) {
                g->sound = is == TOAST_READY ? TONE_HIGH : TONE_LOW;
                note(g, is == TOAST_READY ? "It's gone GOLD. Now!" : is == TOO_BROWN ? "It's going brown..." : "There's a bit of smoke");
            }
        }
        break;
    case BUBBLE_HOUSE:
        bubbleTick(g);
        break;
    case NEWT_NURSERY:
        mossTick(g, moved);
        break;
    case PAINT_HOUSE:
        poseTick(g, moved);
        break;
    case TOY_HOUSE:
        toyTick(g);
        break;
    default:
        break;
    }
}
const char *visitsVisit(Game *g, int site) {
#define AMONG(FIRST, N) (site >= (FIRST) && site < (FIRST) + (N))
    if (AMONG(VISIT_AGAIN, FAR_CALLS)) {
        static const char *(*const doIt[FAR_CALLS])(Game *) = {lever, tryHat, blowPipe, quietCrunch, hum, readBook, gallery, jackBox, cocoaTap};
        return doIt[site - VISIT_AGAIN](g);
    }
    if (AMONG(WOOL_STOP, WOOL_STOPS))
        return woolStop(g, site - WOOL_STOP);
    if (AMONG(COT, COTS))
        return cot(g, site - COT);
    if (AMONG(MOON_SWAP, MOON_BOOKS - 1))
        return swapBooks(g, site - MOON_SWAP);
    if (AMONG(WIND_UP, TOYS))
        return windUp(g, site - WIND_UP);
#undef AMONG
    switch (site) {
    case POP:
    case NIBBLE:
    case FUDGE:
        openCounter(g, site == POP ? TOAST_TRADE : site == NIBBLE ? QUIET_TRADE : COCOA_TRADE);
        return NULL;
    case PURL:
        return purl(g);
    case SUDS:
        return suds(g);
    case LULL:
        return lull(g);
    case BLANKETS:
        return blankets(g);
    case MUMBLE:
        return mumble(g);
    case DAB:
        return dab(g);
    case PAINT_SPOT:
        return pose(g);
    default:
        return ratchet(g);
    }
}
