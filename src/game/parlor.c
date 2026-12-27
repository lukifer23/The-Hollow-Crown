#include "conversations.h"
#include <stdio.h>
#include <string.h>

// Two mills, four shops and two houses, each with somebody at home and one
// thing to play. Nothing's lost by getting any of it wrong.
static const unsigned finish[PARLORS] = {MOUSE_WOKEN, SOCKS_PAIRED, BITER_FOUND, PEG_FOUND, COATS_DYED, STORY_BOUND, CRAB_FOUND, JOKES_TOLD};
#define TURN(words) words[g->call.again++ % COUNT(words)]

bool parlorDone(const Save *p, int k) {
    return sawParlor(p, k) && p->parlors & finish[k];
}
bool parlorsAllDone(const Save *p) {
    for (int k = 0; k < PARLORS; k++)
        if (!parlorDone(p, k))
            return false;
    return true;
}
static bool parlorNear(const Save *p, int k) {
    return parlorOpen(p, k) && (sites[parlorDoor(k)].area == FIELD || beenTo(p, farStopOf(sites[parlorDoor(k)].area)));
}
// The first one anybody can get to that has something left to do. -1 is a wait.
int nextParlor(const Save *p) {
    int here = callOf(p->area) - FIRST_PARLOR;
    if ((unsigned)here < PARLORS && !parlorDone(p, here) && parlorNear(p, here))
        return here;
    for (int k = 0; k < PARLORS; k++)
        if (!parlorDone(p, k) && parlorNear(p, k))
            return k;
    return -1;
}
bool validParlors(const Save *p) {
    unsigned k = p->parlors;
    int book = k / STORY_SHELF, here = callOf(p->area) < EVERY_CALL ? callOf(p->area) - FIRST_PARLOR : -1;
    if (k & ~(unsigned)PARLORS_BITS || book > PICKS * PICKS * PICKS || !book == !!(k & STORY_BOUND))
        return false;
    if (here >= 0 && !sawParlor(p, here))
        return false;
    for (int i = 0; i < PARLORS; i++)
        if ((k & finish[i]) && !sawParlor(p, i))
            return false;
    return true;
}
static void done(Game *g, unsigned bit) {
    callReward(g, &g->p.parlors, bit, 20, 25);
}
static bool has(const Game *g, unsigned bit) {
    return g->p.parlors & bit;
}
static void speakUp(Game *g, int site, const char *line) {
    g->dialog = site;
    g->page = TALK;
    g->speaking = 0;
    snprintf(g->msg, sizeof g->msg, "%s", line);
}
// Different every time you come in, and the same every time for a test.
static int roll(Call *c, int n) {
    c->seed = c->seed * 1103515245u + 12345u;
    return (int)(c->seed >> 16 & 0x7fff) % n;
}
static void shuffle(Call *c, int *what, int n) {
    for (int i = n - 1; i > 0; i--) {
        int j = roll(c, i + 1), was = what[i];
        what[i] = what[j];
        what[j] = was;
    }
}

// The White Windmill. One sack has somebody asleep in it, and it weighs a bit more.
static const char *barley(Game *g) {
    g->sound = CHIME;
    if (has(g, MOUSE_WOKEN))
        return "She's called Crumpet. She's in charge of quality now. She has a very small hat, and she's asleep in it.";
    return "I'm Barley. One of my four sacks SNORES. There's a mouse in it! Put two on the scale. If they're level, it's neither. If it tips, we've got her!";
}
static const char *sack(Game *g, int k) {
    static char line[158];
    static const char *const color[SACKS] = {"red", "yellow", "green", "blue"};
    static const char *const level[] = {"Perfectly level! So it's not the %s one, and it's not the %s one. Both sacks hop off again, looking innocent.",
                                        "Not a wobble. Nobody's in the %s one, and nobody's in the %s one. Just flour, minding its own business."};
    Call *c = &g->call;
    if (has(g, MOUSE_WOKEN))
        return k == c->jar ? "The mouse's sack. There's a doormat now. It says PLEASE KNOCK, in crumbs." : "Flour, and nothing but flour. It's very soft. You leave a handprint on it, and wave.";
    if (c->clock) // Still tipping
        return NULL;
    g->sound = RUSTLE;
    if (c->filed >> k & 1) {
        c->filed &= ~(1u << k);
        snprintf(line, sizeof line, "You take the %s sack off again", color[k]);
        note(g, line);
        return NULL;
    }
    if (!c->filed) {
        c->filed = 1u << k;
        snprintf(line, sizeof line, "The %s sack's on the scale. One more!", color[k]);
        note(g, line);
        return NULL;
    }
    int other = __builtin_ctz(c->filed);
    c->filed |= 1u << k;
    if (k == c->jar || other == c->jar) {
        c->clock = 1; // Down it goes, and then somebody says so
        g->sound = TONE_LOW;
        note(g, "It's tipping!");
        return NULL;
    }
    c->filed = 0;
    g->sound = TONE_MIDDLE;
    snprintf(line, sizeof line, level[c->step++ % 2], color[other], color[k]);
    return line;
}
static const char *millstone(Game *g) {
    static const char *const words[] = {"You push the big stone round. It weighs more than a horse, and it goes as softly as a cat. Out comes a very small bun's worth of flour.",
                                        "Round it goes. The sails outside go whump, whump. Barley says the wind does the work, and Barley does the sneezing.",
                                        "You look at the hundred jars. One from every harvest. The oldest says THE FIRST ONE. GOOD YEAR. SOME RAIN."};
    g->sound = TONE_LOW;
    return TURN(words);
}

// Bellwater mill. The wheel does the washing, and it can't count to two.
int drumSock(const Call *c, int k) {
    return c->peg[k];
}
static const char *tumble(Game *g) {
    g->sound = CHIME;
    if (has(g, SOCKS_PAIRED))
        return "Three whole pairs! I've written to tell my sister. Want another go? Spin the wheel. It'll muddle them up for you. It loves that.";
    return "I'm Tumble. The river turns the wheel, and the wheel washes the socks. All the village's! Look in TWO drums at a time, and find me the pairs.";
}
static const char *drum(Game *g, int k) {
    static const char *const sock[DRUMS / 2] = {"A stripy one", "A spotty one", "A starry one"};
    Call *c = &g->call;
    if (c->filed >> k & 1) {
        note(g, "That pair's done. They're holding hands");
        return NULL;
    }
    if (c->clock || c->open == k + 1) // One look at a time
        return NULL;
    g->sound = RUSTLE;
    if (!c->open) {
        c->open = k + 1;
        note(g, sock[c->peg[k]]);
        return NULL;
    }
    int other = c->open - 1;
    c->pair = k + 1;
    if (c->peg[k] != c->peg[other]) {
        c->clock = 1;
        note(g, sock[c->peg[k]]);
        return NULL;
    }
    c->filed |= 1u << k | 1u << other;
    c->open = c->pair = 0;
    g->sound = CHIME;
    if (c->filed != (1u << DRUMS) - 1) {
        note(g, "A pair!");
        return NULL;
    }
    if (has(g, SOCKS_PAIRED)) {
        g->sound = TRUE_NOTE;
        return "Three pairs again! Tumble does the sock dance. It's mostly hopping. You're allowed to join in, and you do.";
    }
    done(g, SOCKS_PAIRED);
    return "Three pairs! Nobody's ever had three pairs. The whole mill goes quiet. Then Tumble throws every sock in the air. You get 20 coins, and one in the face.";
}
static const char *spinWheel(Game *g) {
    static const char *const words[] = {"You pull the handle. Slosh! Round go the drums, and all the socks change places. The wheel's very pleased with itself.",
                                        "Slosh, slosh, clonk. The clonk was a boot. Nobody knows whose. Everything's in a new drum now.",
                                        "Round it goes! It used to turn the other way, once, and people's clothes came out DIRTIER. Now it's just socks."};
    Call *c = &g->call;
    shuffle(c, c->peg, DRUMS);
    c->filed = 0;
    c->open = c->pair = c->clock = 0;
    g->sound = RUSTLE;
    return TURN(words);
}

// Crumb Bakery. Every mooncake has a bite out of it, and one of the bites isn't Wick's.
static const char *crumb(Game *g) {
    g->sound = CHIME;
    if (has(g, BITER_FOUND))
        return "It was the moth! She only wanted the light bit in the middle. I bake her one with no edges now. Wick still tests all the others.";
    return "I'm Crumb. Wick tests my mooncakes. One bite each. He has a big round bite. But today, ONE of the bites isn't his! Go along and look. Which is it?";
}
static const char *mooncake(Game *g, int k) {
    static const char *const his[CAKES] = {"A big round bite, with a gap in it. That's where Wick's wobbly tooth is. This one's been tested.",
                                           "A big round bite. There's a note as well: 'Very good. Might need testing again. - Wick'",
                                           "A big round bite, and a bit of soot. That's Wick, all right.",
                                           "A big round bite. He's drawn a tick next to it, in jam.",
                                           "A big round bite, right in the middle of the pattern. Definitely Wick. He never could wait."};
    if (k != g->call.jar) {
        g->sound = RUSTLE;
        return his[k];
    }
    if (has(g, BITER_FOUND)) {
        g->sound = CHIME;
        return "Lots of tiny bites, in a neat little row. There's some moth dust on it, and a thank-you note the size of a sesame seed.";
    }
    done(g, BITER_FOUND);
    return "Tiny bites, all in a row, and some silver dust! Up on the lamp a very round moth says 'hic.' Mystery solved. You get 20 coins, and she gets the crumbs.";
}
static const char *moonOven(Game *g) {
    static const char *const words[] = {"You have a mooncake that nobody's tested. You test it. It's warm, and there's a whole moon in the middle. You feel ready for anything.",
                                        "This one has a sunflower seed on top. Crumb says it's a sun-cake. It's the first one ever. You feel ready for anything.",
                                        "You burn your tongue, and it's worth it. Crumb says the best ones always bite back. You feel ready for anything."};
    feedCaller(g);
    return TURN(words);
}

// The Lute Maker. Somewhere on the floor there's a peg, and every lute in the room knows where.
static const Point under[] = {{-3.2f, -2.8f}, {3.4f, -2.7f}, {-2.1f, 1.4f}, {2.2f, .5f}, {-3, 3.3f}, {1.4f, 3.4f}, {4.6f, -.9f}, {-1.6f, -.4f}};
int pegPlaces(void) {
    return COUNT(under);
}
Point pegPlace(int k) {
    return under[k];
}
// 0 is cold and 4 is right on top of it.
int lutesHum(const Game *g) {
    if (!g->call.jar)
        return 0;
    Point at = under[g->call.jar - 1];
    float d = dist(at.x - g->p.x, at.z - g->p.z);
    return d < .75f ? 4 : d < 1.8f ? 3 : d < 3.2f ? 2 : d < 5 ? 1 : 0;
}
static const char *fret(Game *g) {
    g->sound = CHIME;
    if (has(g, PEG_FOUND))
        return "She's in tune at last! These lutes haven't got any strings. The wood just remembers. It remembers you now. Listen. That's your walk.";
    return "I'm Fret. I've dropped a peg, and I can't find it. The lutes can! Walk about. When you're cold they hum LOW, and when you're warm they hum HIGH.";
}
static const char *bigLute(Game *g) {
    static const char *const words[] = {"You stroke the big lute. It plays the last thing anybody hummed in here. It was Fret, looking for a peg. Fret has hidden it again, for you.",
                                        "You sing to it. It thinks. It sings it back, with a better ending. While you listen, somebody hides the peg.",
                                        "You knock on it. It knocks back. Behind you there's a small tink, and Fret looks at the ceiling. The peg's hidden again."};
    Call *c = &g->call;
    int was = c->jar;
    do
        c->jar = 1 + roll(c, COUNT(under));
    while (c->jar == was || dist(under[c->jar - 1].x - g->p.x, under[c->jar - 1].z - g->p.z) < 2.5f);
    g->sound = TRUE_NOTE;
    return TURN(words);
}
static void lutesTick(Game *g) {
    static const int hum[] = {TONE_LOW, TONE_LOW, TONE_MIDDLE, TONE_HIGH, TONE_TOP};
    static const char *const says[] = {"Cold", "Cool", "Warm", "Hot!", ""};
    Call *c = &g->call;
    if (!c->jar)
        return;
    int near = lutesHum(g);
    if (near == 4) {
        c->jar = 0;
        c->clock = c->played = 0;
        if (has(g, PEG_FOUND)) {
            g->sound = TRUE_NOTE;
            speakUp(g, FRET, "Tink! There it is, under your foot. Every lute in the room plays a chord. Fret claps, and pretends to be surprised.");
            return;
        }
        done(g, PEG_FOUND);
        speakUp(g, FRET, "Tink! There it is, under your foot! In it goes, and every lute in the room plays the same warm chord. You get 20 coins, and goose bumps.");
        return;
    }
    if (near != c->played || !c->clock) {
        c->played = near;
        c->clock = 1;
        g->sound = hum[near];
        note(g, says[near]);
    } else if (++c->clock > 100 - 20 * near)
        c->clock = 0;
}

// Raincoat Row. Two dips make a color, and three customers know what they want.
static const char *const wantsColor[] = {"GREEN", "ORANGE", "PURPLE"};
// Which vats: red is 1, yellow is 2 and blue is 4
static const unsigned recipe[] = {2 | 4, 1 | 2, 1 | 4};
static const char *galosh(Game *g) {
    static char line[158];
    static const char *const who[] = {"The frog wants a GREEN one.", "The fox wants an ORANGE one.", "The hedgehog wants a PURPLE one."};
    g->sound = CHIME;
    if (has(g, COATS_DYED) && g->call.step == 0 && !g->call.filed)
        return "Look at them go! They've been standing in puddles all day, on purpose. You can make three more, if you like. I've endless frogs.";
    snprintf(line, sizeof line, "I'm Galosh. I've red, yellow and blue, and nobody ever wants red, yellow or blue. %s Dip the coat in TWO.", who[g->call.step % 3]);
    return line;
}
static const char *vat(Game *g, int k) {
    static char line[158];
    static const char *const paint[VATS] = {"red", "yellow", "blue"};
    static const char *const happy[] = {"Yellow and blue make GREEN! The frog puts it on. Now you can't see the frog at all. A coat says thank you. Next, the fox wants ORANGE.",
                                        "Red and yellow make ORANGE! The fox puts it on, and looks exactly the same. He's delighted. Next, the hedgehog wants PURPLE."};
    Call *c = &g->call;
    if (c->filed >> k & 1) {
        snprintf(line, sizeof line, "It's as %s as it's going to get. Try another color", paint[k]);
        note(g, line);
        return NULL;
    }
    g->sound = RUSTLE;
    if (!c->filed) {
        c->filed = 1u << k;
        snprintf(line, sizeof line, "In goes the coat. It's %s. One more dip!", paint[k]);
        note(g, line);
        return NULL;
    }
    unsigned made = c->filed | 1u << k;
    c->filed = 0;
    int got = made == recipe[0] ? 0 : made == recipe[1] ? 1 : 2;
    if (got != c->step % 3) {
        g->sound = TONE_LOW;
        snprintf(line, sizeof line, "That makes %s. Lovely, but it was %s they wanted. Galosh rinses it out for you, and hums. Have another go!", wantsColor[got], wantsColor[c->step % 3]);
        return line;
    }
    if (++c->step % 3) {
        g->sound = CHIME;
        return happy[got];
    }
    c->step = 0;
    if (has(g, COATS_DYED)) {
        g->sound = TRUE_NOTE;
        return "Red and blue make PURPLE! Three more dry customers. They all go and stand in the same puddle. Galosh waves until they're out of sight.";
    }
    done(g, COATS_DYED);
    return "Red and blue make PURPLE! It's got a hole for every prickle. All three go straight out to find some rain. You get 20 coins, and one blue thumb.";
}
static const char *coatRack(Game *g) {
    static const char *const words[] = {"You brush past the coats, and all their buttons ring. They're little silver bells. It sounds like rain that's in a good mood.",
                                        "You try on the smallest one. It fits your thumb. You button it up. Your thumb looks very smart.",
                                        "You try on the longest one. It goes on for some time. There's a note in the pocket. It says 'you are nearly at the end.'"};
    g->sound = CHIME;
    return TURN(words);
}

// The Bookbinder. Three shelves, and whatever you take off them turns into a book.
static const char *const storyWho[PICKS] = {"a very small dragon", "a brave potato", "two geese"};
static const char *const storyWhere[PICKS] = {"to the moon", "under the sea", "into a sock"};
static const char *const storyEnd[PICKS] = {"was home in time for supper", "fell asleep in the soup", "found a door, and it's still open"};
static const char *bookLine(char *line, size_t n, int book, const char *lead, const char *tail) {
    book--;
    int who = book % PICKS, where = book / PICKS % PICKS, end = book / (PICKS * PICKS);
    const char *last = who == 2 && end == 0 ? "were home in time for supper" : storyEnd[end];
    snprintf(line, n, "%sOnce there %s %s who went %s, and %s.%s", lead, who == 2 ? "were" : "was", storyWho[who], storyWhere[where], last, tail);
    return line;
}
int ownBook(const Save *p) {
    return p->parlors / STORY_SHELF;
}
static const char *vellum(Game *g) {
    static char line[158];
    g->sound = CHIME;
    if (has(g, STORY_BOUND))
        return bookLine(line, sizeof line, ownBook(&g->p), "Yours is my favorite. ", " I cried.");
    return "I'm Vellum. I've bound a thousand books, and I've never had one by YOU. Choose WHO, choose WHERE, choose THE END, and bring them to the press.";
}
static const char *shelf(Game *g, int k) {
    static const char *const *const parts[BOOK_PARTS] = {storyWho, storyWhere, storyEnd};
    static const char *const lead[BOOK_PARTS] = {"WHO", "WHERE", "THE END"};
    char line[96];
    int *at = &g->call.book[k];
    *at = *at % PICKS + 1;
    g->sound = RUSTLE;
    snprintf(line, sizeof line, "%s   /   %s", lead[k], parts[k][*at - 1]);
    note(g, line);
    return NULL;
}
static const char *bookPress(Game *g) {
    static char line[158];
    const int *b = g->call.book;
    if (!b[0] || !b[1] || !b[2]) {
        g->sound = TONE_LOW;
        return !b[0] ? "The press is empty. A story needs somebody in it. Have a look at the WHO shelf, on the left."
               : !b[1] ? "There's somebody in it, and they haven't gone anywhere. Have a look at the WHERE shelf, at the back."
                       : "It doesn't stop! It just goes on and on. Have a look at the END shelf, on the right.";
    }
    int book = b[0] + PICKS * (b[1] - 1) + PICKS * PICKS * (b[2] - 1);
    bool first = !has(g, STORY_BOUND);
    g->p.parlors = g->p.parlors % STORY_SHELF | (unsigned)book * STORY_SHELF;
    if (first)
        done(g, STORY_BOUND);
    g->save = 1;
    g->sound = TRUE_NOTE;
    g->call.clock = 1;
    memset(g->call.book, 0, sizeof g->call.book);
    return bookLine(line, sizeof line, book, first ? "Thump! 20 coins. " : "Thump! ", "");
}

// The Three Buckets. Watch the crab, and then watch the buckets.
static const char *plum(Game *g) {
    Call *c = &g->call;
    g->sound = CHIME;
    if (c->stage != NO_ROUND)
        return "No clues from me! Look at the buckets. Nip's under one of them, and he's trying not to giggle.";
    c->stage = SHOWING;
    c->step = c->clock = 0;
    c->jar = roll(c, PAILS);
    for (int k = 0; k < PAILS; k++)
        c->peg[k] = k;
    if (has(g, CRAB_FOUND))
        return "Again? Nip's been practicing. He says you'll never find him this time. He said that last time as well. Eyes on the buckets!";
    return "Bosun Plum. This is Nip. He's a crab, and he hides. Watch which bucket he's under, and then keep watching! Find him three times and I'll pay up.";
}
// How long each swap takes, and how many there are. It never gets very fast.
int bucketSwap(int round) {
    return 54 - 8 * round;
}
int bucketSwaps(int round) {
    return 2 + round;
}
static void bucketsTick(Game *g) {
    Call *c = &g->call;
    if (c->stage == SHOWING && ++c->clock > BUCKET_PEEK) {
        c->stage = SWAPPING;
        c->clock = c->woke = 0;
        c->open = 1 + roll(c, PAILS); // This one stays where it is
        g->sound = RUSTLE;
    } else if (c->stage == SWAPPING && ++c->clock >= bucketSwap(c->step)) {
        int a = c->open % PAILS, b = (c->open + 1) % PAILS, was = c->peg[a];
        c->peg[a] = c->peg[b];
        c->peg[b] = was;
        c->clock = 0;
        if (++c->woke < bucketSwaps(c->step)) {
            c->open = 1 + (c->open + roll(c, PAILS - 1)) % PAILS; // Never the same two twice running
            g->sound = RUSTLE;
            return;
        }
        c->open = 0;
        c->stage = CHOOSING;
        note(g, "Where's Nip?");
    }
}
// Which of the two moving places goes where, and how far it has got. For drawing.
float bucketPlace(const Call *c, int slot, float *toward) {
    *toward = 0;
    if (c->stage != SWAPPING || !c->open || slot == c->open - 1)
        return slot - 1;
    int a = c->open % PAILS, b = (c->open + 1) % PAILS, to = slot == a ? b : a;
    float t = c->clock / (float)bucketSwap(c->step);
    t = t * t * (3 - 2 * t);
    *toward = (slot == a ? 1 : -1) * sinf(PI * t);
    return slot - 1 + (to - slot) * t;
}
static const char *bucket(Game *g, int k) {
    static const char *const empty[] = {"Nothing under there but a wet ring, and a very small sign that says NOT HERE.", "A sock. It isn't even his. Try another one!"};
    static const char *const found[] = {"There he is! Nip waves both claws. That's one. He gets back under, giggling. Watch closely!",
                                        "Found again! Nip says you must be able to smell crab. That's two. One more, and a bit quicker."};
    Call *c = &g->call;
    if (c->stage == NO_ROUND)
        return "An upside-down bucket. It's empty. Talk to Bosun Plum if you'd like there to be a crab in it.";
    if (c->stage != CHOOSING) {
        note(g, "Not yet! Keep watching");
        return NULL;
    }
    if (c->peg[k] != c->jar) {
        g->sound = TONE_LOW;
        return empty[c->again++ % 2];
    }
    if (++c->step < BUCKET_ROUNDS) {
        c->stage = SHOWING;
        c->clock = 0;
        c->jar = c->peg[k];
        g->sound = CHIME;
        return found[c->step - 1];
    }
    c->stage = NO_ROUND;
    c->step = 0;
    if (has(g, CRAB_FOUND)) {
        g->sound = TRUE_NOTE;
        return "Three out of three! Nip bows. He says next time he'll use FOUR buckets, and then he remembers that you've only got three.";
    }
    done(g, CRAB_FOUND);
    return "Three times! Nip comes out and shakes your finger. Bosun Plum counts out 20 coins, very slowly, and hides one of them under a bucket. You find it.";
}
static const char *shipBell(Game *g) {
    static const char *const words[] = {"Ding ding! Bosun Plum shouts 'LAND HO!' and looks out of the window. It is. It's been there the whole time.",
                                        "Ding ding! Nip runs up a rope, salutes, and can't get down. You lift him down. He says he was just checking the ceiling.",
                                        "Ding ding! That's eight bells, says Bosun Plum. It was two. Nobody on this ship can count, and it's a house."};
    g->sound = TRUE_NOTE;
    return TURN(words);
}

// The Knock-Knock House. There's a door in the middle of the room, and there's somebody behind it.
static const char *const jokes[JOKES] = {
    "Knock, knock! Who's there? 'Boo.' Boo who? 'Oh, don't cry! It's only a joke.'",
    "Knock, knock! Who's there? 'Lettuce.' Lettuce who? 'Lettuce in! It's raining, and I'm a salad.'",
    "Knock, knock! Who's there? 'Interrupting cow.' Interrupt... 'MOO!'",
    "Knock, knock! Who's there? 'Owls say.' Owls say who? 'Yes. Yes, they do.'",
    "Knock, knock! Who's there? 'Dragon.' Dragon who? 'Dragon my feet. It's been a long day.'",
    "Knock, knock! Who's there? 'Atch.' Atch who? 'Bless you!'",
    "Knock, knock! Who's there? 'Goose.' Goose who? 'Goose who it is! Go on. Goose.'",
    "Knock, knock! Who's there? 'Nobody.' Nobody who? There isn't an answer. You open it. There's nobody there."};
const char *knockJoke(int k) {
    return jokes[k];
}
static const char *innerDoor(Game *g) {
    Call *c = &g->call;
    int k = c->step++ % JOKES;
    c->clock = 1;
    g->sound = TONE_LOW;
    if (k < JOKES - 1 || has(g, JOKES_TOLD))
        return jokes[k];
    done(g, JOKES_TOLD);
    return "Knock, knock! Who's there? 'Nobody.' Nobody who? You open it. There's nobody there! Just 20 coins, and a note. It says 'you've heard them all. Knock again!'";
}
static const char *titter(Game *g) {
    g->sound = CHIME;
    if (has(g, JOKES_TOLD))
        return "You've heard all eight! I've lived here for years, and I STILL don't know who's behind it. I put a biscuit under it at bedtime. It's always gone.";
    if (g->call.step)
        return "Hee hee! There are eight. I've counted. Knock again! I'm not telling you which one's best, because it's the cow.";
    return "I'm Titter. That door was here when I moved in. It doesn't go anywhere. But if you knock on it, it knocks BACK. Go on. Ask it who's there!";
}
static const char *jokeChair(Game *g) {
    static const char *const words[] = {"You sit down on the big soft chair. PFFFFT. It wasn't you. It was the cushion. Titter falls off the stool.",
                                        "You check for the cushion. No cushion! You sit down. PFFFFT. It was in the OTHER chair, and Titter sat on it.",
                                        "You sit down very, very slowly. Nothing. You smile. You stand up. PFFFFT."};
    g->sound = RUSTLE;
    return TURN(words);
}

// Everything in a room is put out fresh when somebody comes in, or comes back from a save.
static void setOut(Game *g, int k) {
    Call *c = &g->call;
    c->ready = true;
    c->seed = 7919u * (unsigned)(g->tick + 1) + 104729u * (unsigned)(k + 1) + (unsigned)g->p.gold;
    if (k == WIND_MILL - FIRST_PARLOR)
        c->jar = roll(c, SACKS);
    else if (k == CRUMB_BAKERY - FIRST_PARLOR)
        c->jar = roll(c, CAKES);
    else if (k == LUTE_SHOP - FIRST_PARLOR && !has(g, PEG_FOUND))
        c->jar = 1 + roll(c, COUNT(under));
    else if (k == SOCK_MILL - FIRST_PARLOR) {
        for (int i = 0; i < DRUMS; i++)
            c->peg[i] = i / 2;
        shuffle(c, c->peg, DRUMS);
    } else if (k == THREE_BUCKETS - FIRST_PARLOR)
        for (int i = 0; i < PAILS; i++)
            c->peg[i] = i;
}
// A sixtieth of a second in whichever one it is.
void parlorTick(Game *g) {
    Call *c = &g->call;
    int k = callOf(g->p.area) - FIRST_PARLOR;
    if (!c->ready)
        setOut(g, k);
    switch (k + FIRST_PARLOR) {
    case WIND_MILL:
        if (!c->clock || ++c->clock < SCALE_TIPS)
            return;
        c->clock = 0;
        c->filed = 0;
        done(g, MOUSE_WOKEN);
        speakUp(g, BARLEY_KEEPER, "Down it goes, and out she comes! A mouse, all white, and not a bit sorry. She yawns. Barley gives you 20 coins, and gives her a bun.");
        return;
    case SOCK_MILL:
        if (c->clock && ++c->clock > DRUM_SHUTS)
            c->clock = c->open = c->pair = 0;
        return;
    case LUTE_SHOP:
        lutesTick(g);
        return;
    case BOOK_BINDER:
        if (c->clock && ++c->clock > 60)
            c->clock = 0;
        return;
    case THREE_BUCKETS:
        bucketsTick(g);
        return;
    case KNOCK_HOUSE:
        if (c->clock && ++c->clock > DOOR_KNOCKS)
            c->clock = 0;
        return;
    default:
        return;
    }
}
const char *parlorVisit(Game *g, int site) {
#define AMONG(FIRST, N) (site >= (FIRST) && site < (FIRST) + (N))
    if (AMONG(PARLOR_DOOR, 2)) {
        goInside(g, FIRST_PARLOR + parlorAt(site));
        return NULL;
    }
    if (AMONG(PARLOR_OUT, PARLORS)) {
        goOutside(g, FIRST_PARLOR + site - PARLOR_OUT);
        return NULL;
    }
    if (!g->call.ready)
        setOut(g, callOf(g->p.area) - FIRST_PARLOR);
    if (AMONG(PARLOR_AGAIN, PARLORS)) {
        static const char *(*const doIt[PARLORS])(Game *) = {millstone, spinWheel, moonOven, bigLute, coatRack, bookPress, shipBell, innerDoor};
        return doIt[site - PARLOR_AGAIN](g);
    }
    if (AMONG(SACK, SACKS))
        return sack(g, site - SACK);
    if (AMONG(SOCK_DRUM, DRUMS))
        return drum(g, site - SOCK_DRUM);
    if (AMONG(MOONCAKE, CAKES))
        return mooncake(g, site - MOONCAKE);
    if (AMONG(DYE_VAT, VATS))
        return vat(g, site - DYE_VAT);
    if (AMONG(STORY_PART, BOOK_PARTS))
        return shelf(g, site - STORY_PART);
    if (AMONG(BUCKET, PAILS))
        return bucket(g, site - BUCKET);
#undef AMONG
    switch (site) {
    case BARLEY_KEEPER:
        return barley(g);
    case TUMBLE:
        return tumble(g);
    case CRUMB_BAKER:
        return crumb(g);
    case FRET:
        return fret(g);
    case GALOSH:
        return galosh(g);
    case VELLUM:
        return vellum(g);
    case BOSUN_PLUM:
        return plum(g);
    case TITTER:
        return titter(g);
    default:
        return jokeChair(g);
    }
}
