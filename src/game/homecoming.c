#include "compass.h"
#include "conversations.h"
#include "earnings.h"
#include <stdio.h>
#include <string.h>

// Three houses with wet feet, seven wishes and a rowing boat. Nothing in it can
// go wrong for long, and nobody can fall in.
static const char *const roll[WISHES] = {"Nell", "Rue", "Ollo", "Etta", "Neru", "Cal", "Jory"};
static const int price[LAKE_HOUSES] = {40, 60, 80};
#define TURN(words) words[g->osier.again++ % COUNT(words)]

bool granted(const Save *p, int k) {
    return p->lake & (unsigned)GRANTED << k;
}
int wishesGranted(const Save *p) {
    return __builtin_popcount(p->lake / GRANTED & ((1 << WISHES) - 1));
}
int lakeRoof(const Save *p, int k) {
    return p->lake / ROOFED >> 2 * k & 3;
}
int hullColor(const Save *p) {
    return p->lake / HULL_PAINT & 7;
}
bool sawLake(const Save *p, int k) {
    return p->lake & (unsigned)SAW_LAKE << k;
}
bool validOsier(const Save *p) {
    unsigned k = p->lake;
    int here = callOf(p->area) - FIRST_LAKE;
    if (k & ~(unsigned)OSIER_BITS || (k && !(k & SAW_OSIER)) || (p->area == OSIER_TOWN && !k) || (here >= 0 && !sawLake(p, here)))
        return false;
    for (int i = 0; i < LAKE_HOUSES; i++)
        if (!raised(p, i) && (sawLake(p, i) || lakeRoof(p, i)))
            return false;
    if ((k & BASKET_MADE && !sawLake(p, 0)) || (k & MY_BOAT && !sawLake(p, 1)) || (!(k & MY_BOAT) && (hullColor(p) || hullName(p) || granted(p, RUE_WISH) || granted(p, NERU_WISH))))
        return false;
    if ((granted(p, ETTA_WISH) && !raised(p, 0)) || (granted(p, JORY_WISH) && (wishesGranted(p) < WISHES || !sawLake(p, 2))))
        return false;
    return !(k & ALL_HOME) || granted(p, JORY_WISH);
}
// Whatever's next. Anything that needs a house or a boat comes after it.
int nextLake(const Save *p) {
    static const struct {
        int wish, site;
    } easy[] = {{CAL_WISH, MOTH_LAMP}, {OLLO_WISH, OSIER_GOOSE}, {NELL_WISH, SUN_PLATE}};
    if (!(p->lake & SAW_OSIER))
        return OSIER_STEPS;
    for (int i = 0; i < COUNT(easy); i++)
        if (!granted(p, easy[i].wish))
            return easy[i].site;
    if (!raised(p, 0))
        return LAKE_SIGN;
    if (!granted(p, ETTA_WISH))
        return TIN_ROOF;
    if (!raised(p, 1))
        return LAKE_SIGN + 1;
    if (!(p->lake & MY_BOAT))
        return LAKE_AGAIN + 1;
    if (!granted(p, RUE_WISH) || !granted(p, NERU_WISH))
        return ROW_BOAT;
    if (!raised(p, 2))
        return LAKE_SIGN + 2;
    if (!granted(p, JORY_WISH))
        return NELLS_WINDOW;
    return p->lake & ALL_HOME ? -1 : WISH_BOARD;
}
// The board lists the first lamp, plate or mooring. Once there, carry
// on from the last one the traveler actually used on this visit.
int lakeErrand(const Game *g, int site) {
    if (site == MOTH_LAMP) {
        for (int i = 0; i < MOTH_LAMPS; i++)
            if (!mothLit(g, i))
                return MOTH_LAMP + i;
    } else if (site == SUN_PLATE && platesLit(g) < SUN_PLATES)
        return SUN_PLATE + platesLit(g);
    else if (site == ROW_BOAT && rowing(g)) {
        if (!granted(&g->p, RUE_WISH))
            for (int i = 0; i < SWAN_FEATHERS; i++)
                if (!(g->osier.feathers >> i & 1))
                    return SWAN_FEATHER + i;
        if (!granted(&g->p, NERU_WISH))
            for (int i = 0; i < SUNK_ROOFS; i++)
                if (!(g->osier.roofs >> i & 1))
                    return SUNK_ROOF + i;
    }
    return site;
}
bool osierOpen(const Save *p, int site) {
    if (site == OSIER_STEPS)
        return p->choir & BELL_CHOSEN || p->lake;
    if (site >= LAKE_DOOR && site < LAKE_DOOR + LAKE_HOUSES)
        return raised(p, site - LAKE_DOOR);
    if (site >= SWAN_FEATHER && site < SWAN_FEATHER + SWAN_FEATHERS)
        return p->lake & MY_BOAT && !granted(p, RUE_WISH);
    if (site >= SUNK_ROOF && site < SUNK_ROOF + SUNK_ROOFS)
        return p->lake & MY_BOAT;
    return true;
}
// Some things can only be got at by boat, and the rest can't.
bool lakeWithin(const Game *g, int site) {
    bool wet = site >= SWAN_FEATHER && site < SUNK_ROOF + SUNK_ROOFS;
    if (wet && site < SUNK_ROOF && g->osier.feathers >> (site - SWAN_FEATHER) & 1)
        return false;
    return rowing(g) ? wet || site == ROW_BOAT : !wet;
}
static void lakeReward(Game *g, unsigned bit, int coins, int xp) {
    callReward(g, &g->p.lake, bit, coins, xp);
}
static const char *grant(Game *g, int k, const char *line) {
    if (!granted(&g->p, k))
        lakeReward(g, (unsigned)GRANTED << k, 30, 25); // Enough for the next house, if you came with nothing
    return line;
}
static void sayAt(Game *g, int site, const char *line) {
    g->dialog = site;
    g->page = TALK;
    g->speaking = 0;
    snprintf(g->msg, sizeof g->msg, "%s", line);
}

// The board on the square has the whole page on it, and says where to start.
static const char *board(Game *g) {
    static const char *const words[WISHES] = {
        "\"Nell. I want a second shadow. One for each foot.\" Under it, in pencil: try the three tin plates on the bank. They turn.",
        "\"Rue. When I grow up I'll make coats with wings.\" There are swan feathers on the lake. You'd want a boat, and Rill builds boats.",
        "\"Ollo. I'm going to teach my goose to fetch.\" There's a goose on the square. She's called Trumpet. She's holding a stick.",
        "\"Etta. I wonder what the sun sounds like on tin.\" You'd want a tin roof for that. Teasel's got the plans, and no timber.",
        "\"Neru. I want to sail over the roofs of the city.\" There are three old roofs under the lake. You could row right over them.",
        "\"Cal. I'd carry a lamp for every lost moth.\" Five lamps along the boards, and none of them lit. Yet.",
        "\"Jory. I wish Nell could see the river again.\" Somebody's drawn a star by this one. It's the last. Do the others first."};
    static const char *const after[] = {"SEVEN SMALL WISHES. There are seven ticks, and a muddy one. That's the goose.",
                                        "Under the last wish there's a new one, in crayon. \"I wish it was tomorrow so I can swim.\" Little Rue's signed it. Twice."};
    const Save *p = &g->p;
    g->sound = RUSTLE;
    if (p->lake & ALL_HOME)
        return TURN(after);
    if (granted(p, JORY_WISH)) {
        g->osier.page = 1, g->osier.turning = 0;
        g->sound = BELL;
        return homecomingLine(1);
    }
    for (int i = 0; i < WISHES; i++) {
        static const signed char order[WISHES] = {CAL_WISH, OLLO_WISH, NELL_WISH, ETTA_WISH, RUE_WISH, NERU_WISH, JORY_WISH}; // The easy ones first
        int k = order[g->osier.wish++ % WISHES];
        if (!granted(p, k) && (k != JORY_WISH || wishesGranted(p) == WISHES - 1))
            return words[k];
    }
    return words[JORY_WISH];
}
const char *homecomingLine(int page) {
    static const char *const words[HOMECOMING_PAGES] = {
        "A little boat comes round the reeds. Veil's rowing. There's somebody small in the front. It's NELL. She left here in her socks. She's come back in slippers.",
        "Up she comes, holding on to Jory. Neither of them says a word. Then Nell turns round and looks at the river, all the way along it. \"There you are,\" she says.",
        "Eda has the old roll. \"Nell?\" HERE. \"Rue? Ollo? Etta? Neru? Cal?\" Somebody shouts for every one. It's mostly grandchildren, and a goose. \"Jory?\" HERE.",
        "Then Nell sees the tin plates. She hops. Two shadows hop. She's very, very old, and she does it eleven times.",
        "Seven lanterns go out on the water, one for each. Then Jory lights one more. \"You always count the teacher,\" he says.",
        "\"All present,\" says Jory. He's been waiting a very long time to say that. Then there's soup, and it goes on until the stars come out."};
    return words[(int)clamp(page - 1, 0, HOMECOMING_PAGES - 1)];
}
bool homecomingOn(const Game *g) {
    return g->page == TALK && g->dialog == WISH_BOARD && g->osier.page > 0;
}
bool homecomingNext(Game *g) {
    if (!homecomingOn(g))
        return false;
    g->speaking = 0;
    g->osier.turning = 0;
    if (++g->osier.page <= HOMECOMING_PAGES) {
        snprintf(g->msg, sizeof g->msg, "%s", homecomingLine(g->osier.page));
        g->sound = g->osier.page == 5 ? CHIME : UI;
        return true;
    }
    g->osier.page = 0;
    g->page = PLAY;
    if (!(g->p.lake & ALL_HOME)) {
        int beforeXP = g->p.xp, beforeGold = g->p.gold;
        lakeReward(g, ALL_HOME, 70, 100);
        sayHello(g, NELLS_WINDOW);
        earningsNote(g, "Everybody's home", beforeXP, beforeGold);
    }
    return true;
}

static const char *sunPlate(Game *g, int k) {
    Lakeside *n = &g->osier;
    if (granted(&g->p, NELL_WISH)) {
        g->sound = CHIME;
        return "You hop. Both of your shadows hop. One of them's a tiny bit late. You'll never prove it.";
    }
    n->turned[k] = (n->turned[k] + 1) % 4;
    g->sound = TONE_LOW + k;
    int lit = platesLit(g);
    if (lit == SUN_PLATES)
        return grant(g, NELL_WISH, "You've got TWO SHADOWS! One for each foot. You lift one leg, and they both do it. \"Nell,\" says somebody very quietly, \"it WORKS.\"");
    note(g, lit > k                 ? "The light jumps to the next one!"
            : k > lit               ? "Clunk. There's no light on this one yet"
            : n->turned[k] % 2 == 0 ? "Clunk. The light goes off into the reeds"
                                    : "Clunk. A duck is dazzled. Keep turning");
    return NULL;
}
int platesLit(const Game *g) { // How far the sun's got
    static const int right[SUN_PLATES] = {2, 1, 3};
    int lit = 0;
    while (lit < SUN_PLATES && (granted(&g->p, NELL_WISH) || g->osier.turned[lit] == right[lit]))
        lit++;
    return lit;
}
bool mothLit(const Game *g, int k) {
    return granted(&g->p, CAL_WISH) || g->osier.lamps >> k & 1;
}
static const char *mothLamp(Game *g, int k) {
    static const char *const settled[] = {"The moth on this one is called Tuesday. Little Rue names them. There are five Tuesdays.",
                                          "It's warm, and it hums very slightly. That's the moth. She's humming."};
    char line[80];
    if (granted(&g->p, CAL_WISH)) {
        g->sound = CHIME;
        return TURN(settled);
    }
    if (g->osier.lamps >> k & 1) {
        note(g, "This one's lit. There's a moth on it, looking pleased");
        return NULL;
    }
    g->osier.lamps |= 1u << k;
    g->sound = TONE_LOW + k % 3;
    int n = __builtin_popcount(g->osier.lamps);
    if (n == MOTH_LAMPS)
        return grant(g, CAL_WISH, "Five lamps, and a moth for every one! They weren't lost at all. They were early. Cal knew it.");
    snprintf(line, sizeof line, "A lamp, and here comes a moth   %d of %d", n, MOTH_LAMPS);
    note(g, line);
    return NULL;
}
static const char *goose(Game *g) {
    static const char *const after[] = {"Trumpet brings you a stick. She's got eleven more under the boards. She's planning something.",
                                        "\"HONK,\" says Trumpet, and leans on you. She's very warm, and very heavy, and she smells of pond."};
    Lakeside *n = &g->osier;
    if (n->thrown)
        return NULL;
    g->sound = RUSTLE;
    if (granted(&g->p, OLLO_WISH) && n->again % 2) // She'll do it as often as you like
        return TURN(after);
    n->again++;
    n->thrown = 1;
    note(g, n->tries ? "You throw it again. FETCH!" : "You throw the stick. FETCH!");
    return NULL;
}
static void gooseBack(Game *g) {
    static const char *const brought[GOOSE_TRIES] = {
        "Trumpet looks at the stick. She looks at you. Then off she goes, and brings you back a FISH. It's a very good fish. It isn't a stick.",
        "Splash! Trumpet's found something! It's a sock. It's got a name sewn in it. JORY. That explains the other one.",
        "She's got it! She's got THE STICK! She puts it on your foot, and sings one note, very loudly. Good goose! Ollo SAID she could."};
    Lakeside *n = &g->osier;
    int k = granted(&g->p, OLLO_WISH) ? GOOSE_TRIES - 1 : n->tries % GOOSE_TRIES;
    n->thrown = 0;
    g->sound = CHIME;
    n->tries = granted(&g->p, OLLO_WISH) ? 0 : n->tries + 1;
    if (g->page == PLAY && !g->p.riding)
        sayAt(g, OSIER_GOOSE, k == GOOSE_TRIES - 1 ? grant(g, OLLO_WISH, brought[k]) : brought[k]);
}
static const char *tinRoof(Game *g) {
    static const char *const after[] = {"Tick. Tink. Tick-tick. You could listen to it all day. Teasel does.", "It's playing a tune today. It's a very short one. It's just \"tink\"."};
    if (!raised(&g->p, 0))
        return "It's the house that Etta was born in. There's no roof on it at all. You can hear the sun landing on nothing.";
    if (granted(&g->p, ETTA_WISH)) {
        g->sound = CHIME;
        return TURN(after);
    }
    g->osier.listening = 1;
    g->osier.stillX = g->p.x, g->osier.stillZ = g->p.z;
    note(g, "Shh. Stand very, very still");
    return NULL;
}

// Three signs. The first press tells you the price, and the second pays it.
static const char *sign(Game *g, int k) {
    static const char *const offer[LAKE_HOUSES] = {
        "THE TIN HOUSE. New floor, new walls, and tin all over the top. It's 40 coins for the timber. Press A again, and we'll start hammering!",
        "THE BOAT HOUSE. Big doors, and a slope into the water. It's 60 coins for the timber. Press A again, and we'll start sawing!",
        "THE GLASS HOUSE. It has a window in the FLOOR. It's 80 coins for the timber and the glass. Press A again, and mind your thumbs!"};
    static const char *const up[LAKE_HOUSES] = {
        "Bang! Bang! Ow! Bang! By lunch there's a floor. By tea there's a door, and Teasel's hung a basket on it. The Tin House is OPEN!",
        "Saw, saw, saw! Rill whistles the whole time, and it's always the same tune. The Boat House is OPEN! Something's on the slope already.",
        "It takes six people to carry the glass, and nobody breathes. In it goes. Not a crack! The Glass House is OPEN! Do take your boots off."};
    static const char *const shade_[LAKE_ROOFS] = {"Red, like a good apple", "Blue, like the lake on a Sunday", "Yellow! You can see it from the moon", "Green, and the ducks approve"};
    char line[158];
    Save *p = &g->p;
    if (raised(p, k)) {
        int c = (lakeRoof(p, k) + 1) % LAKE_ROOFS;
        p->lake = (p->lake & ~(3u * ROOFED << 2 * k)) | (unsigned)c * ROOFED << 2 * k;
        g->save = 1;
        g->sound = RUSTLE;
        note(g, shade_[c]);
        return NULL;
    }
    if (g->osier.asked != k + 1) {
        g->osier.asked = k + 1;
        g->sound = UI;
        return offer[k];
    }
    if (p->gold < price[k]) {
        g->osier.asked = 0;
        g->sound = UI;
        snprintf(line, sizeof line, "That's %d coins, and you've got %d. Never mind! It's waited this long. There's work on the notice board, and fish in the lake.", price[k], p->gold);
        sayAt(g, LAKE_SIGN + k, line);
        return NULL;
    }
    g->osier.asked = 0;
    p->gold -= price[k];
    lakeReward(g, (unsigned)RAISED << k, 0, 20);
    return up[k];
}

// By boat
static const char *feather(Game *g, int k) {
    char line[80];
    Lakeside *n = &g->osier;
    n->feathers |= 1u << k;
    g->sound = CHIME;
    int have = __builtin_popcount(n->feathers);
    if (have == SWAN_FEATHERS)
        return grant(g, RUE_WISH, "Four feathers! Little Rue sews them on her coat that minute, runs the whole length of the boards, and flaps. \"I went UP!\" She did. A bit.");
    snprintf(line, sizeof line, "A swan's feather, dry as toast   %d of %d", have, SWAN_FEATHERS);
    note(g, line);
    return NULL;
}
static const char *sunkRoof(Game *g, int k) {
    static const char *const down[SUNK_ROOFS] = {"Straight down, there's a red roof with a chimney. A fish looks out of the chimney. \"Good morning,\" says its face.",
                                                 "There's a weathercock down there, all green. It still turns. It's pointing at you.",
                                                 "It's the school! You drift right over the bell tower. You can read the clock. It's ten past nine, and always has been."};
    Lakeside *n = &g->osier;
    n->roofs |= 1u << k;
    g->sound = CHIME;
    if (!granted(&g->p, NERU_WISH) && n->roofs == (1u << SUNK_ROOFS) - 1)
        return grant(g, NERU_WISH, "That's all three roofs, and you've sailed right over the top. It's very quiet. It's exactly like flying. Neru KNEW it would be.");
    return down[k];
}
static const char *mooring(Game *g) {
    Lakeside *n = &g->osier;
    Save *p = &g->p;
    if (!(p->lake & MY_BOAT))
        return "A ring, a rope and no boat. Rill says a mooring with nothing on it is just a very small pier. The Boat House would fix that.";
    g->sound = RUSTLE;
    if (n->aboard) { // Up onto the jetty, wherever along it you were
        Point at = tieUp(g);
        n->aboard = false;
        n->speed = 0;
        p->yaw = g->face = atan2f(at.x - n->x, at.z - n->z);
        p->x = at.x, p->z = at.z;
        note(g, dist(at.x - MOOR_X, at.z + .6f) < 2 ? "Tied up. It's a granny knot, but it's a good granny" : "Out you get. She floats back to the jetty by herself");
        return NULL;
    }
    n->aboard = true;
    n->x = MOOR_X, n->z = MOOR_Z;
    n->yaw = PI, n->speed = n->lean = 0;
    p->x = n->x, p->z = n->z;
    p->yaw = g->face = PI;
    g->pitch = .24f;
    char line[80];
    snprintf(line, sizeof line, "%s   /   Up to row, left and right to turn", boatNames[hullName(p)]);
    note(g, line);
    return NULL;
}
void rowStep(Game *g, Cmd c) {
    Lakeside *n = &g->osier;
    Save *p = &g->p;
    float push = clamp(c.z, -.5f, 1), turn = clamp(c.x + c.turn, -1, 1);
    // A pull every so often, and a glide between them
    float before = n->oar;
    n->oar = fmodf(n->oar + (fabsf(push) > .1f ? .062f : fabsf(turn) > .2f ? .045f : 0), 2 * PI);
    if (before > n->oar)
        g->sound = RUSTLE;
    n->speed += push * .0021f * (1 + .5f * sinf(n->oar));
    n->speed *= .972f;
    n->yaw = remainderf(n->yaw + turn * .024f, 2 * PI);
    n->lean += (turn * .09f - n->lean) * .08f;
    float x = n->x + n->speed * sinf(n->yaw), z = n->z + n->speed * cosf(n->yaw);
    if (boatClear(x, z))
        n->x = x, n->z = z;
    else if (boatClear(x, n->z)) // Along it, and not into it
        n->x = x, n->speed *= .94f;
    else if (boatClear(n->x, z))
        n->z = z, n->speed *= .94f;
    else { // Bump. Off again, gently.
        if (fabsf(n->speed) > .03f)
            g->sound = TONE_LOW;
        n->speed *= -.35f;
    }
    p->x = n->x, p->z = n->z;
    p->yaw = n->yaw;
    g->face = n->yaw;
    g->y = g->vy = 0;
}

// Three people who've moved in already, more or less
static const char *teasel(Game *g) {
    static const char *const words[] = {"I'm Teasel, and I make baskets. My gran was Etta! She always says that if the water wouldn't come down, one day we'd go up. So we have.",
                                        "There's a page on the board, in the square. Seven wishes. We found it in a tin. Nobody ever got round to them. Shall we?",
                                        "An osier's a sort of willow, you know. It's what baskets are made of. So really this whole village is named after me."};
    static const char *const after[] = {"Etta was right. We went up. She says it wants curtains.", "I made the goose a basket. She laid an egg in it and won't let me have either."};
    g->sound = CHIME;
    return g->p.lake & ALL_HOME ? TURN(after) : TURN(words);
}
static const char *rill(Game *g) {
    if (rillWaiting(&g->p) && g->p.tracked == Q_CURTAIN)
        return "A ticket! Meet me at the brass hood on the jetty. I'll line up the boats. "
               "Even the little one with the leak. Rue saved it a place.";
    static const char *const words[] = {"Rill. Boats, mostly. See those windows? That was upstairs. Now it's the front door. Saves ever so much on stairs.",
                                        "Three houses, three signs. Read a sign, and I'll tell you what it costs. I can't do discounts. I can do whistling.",
                                        "Everybody here had a boat, once. Even the cats. I'd like that again. Not so much the cats."};
    static const char *const after[] = {"Three houses up, and every one of them level! Nearly. Don't put a marble down.", "Taken her out today? Go round the back of the Glass House. That's where the big fish thinks nobody goes."};
    g->sound = CHIME;
    return g->p.lake & ALL_HOME ? TURN(after) : TURN(words);
}
static const char *littleRue(Game *g) {
    static const char *const words[] = {"I'm Little Rue. I'm six. My gran's Rue, and she was six HERE. We've got the same nose. I've seen a drawing.",
                                        "That goose is Trumpet. She doesn't bite. She did once, but it was a biscuit, and I was holding it.",
                                        "I can hold my breath for a hundred. I count quite fast."};
    static const char *const wings[] = {"Look! WINGS! I've been up to there. No, higher than that. No, a bit lower. There.", "Swans don't like it when you ask for the feather. You wait till they've finished with it."};
    g->sound = CHIME;
    return granted(&g->p, RUE_WISH) ? TURN(wings) : TURN(words);
}

// Indoors. A basket, a boat and a floor that you can see through.
static void newWeave(Lakeside *n) {
    n->seed = n->seed * 1103515245u + 12345u + 97 * n->round;
    n->long_ = clamp(4 + n->round, 4, LONGEST_WEAVE);
    for (int i = 0; i < n->long_; i++)
        n->weave[i] = n->seed >> (8 + 3 * i) & 7, n->weave[i] = (n->weave[i] + i) % RODS;
    if (n->weave[0] == n->weave[1] && n->weave[1] == n->weave[2])
        n->weave[1] = (n->weave[1] + 1) % RODS;
    n->at = n->slip = 0;
}
static const char *basket(Game *g) {
    Lakeside *n = &g->osier;
    if (!n->long_) {
        newWeave(n);
        g->sound = RUSTLE;
        return "It's a basket, nearly. There are colored bands on the hoop. Fetch the rods in the same order, starting on the left, and weave them in!";
    }
    note(g, "The bands go from left to right. That's the order");
    return NULL;
}
static const char *rod(Game *g, int k) {
    static const char *const slips[] = {"Not that one. It springs out and hits Teasel's hat", "Ping! That one's gone behind the stove", "That's a very pretty color. It isn't the next one"};
    Lakeside *n = &g->osier;
    char line[80];
    if (!n->long_)
        return basket(g);
    if (n->weave[n->at] != k) {
        g->sound = TONE_MIDDLE;
        note(g, slips[n->slip++ % COUNT(slips)]);
        return NULL;
    }
    g->sound = TONE_LOW + k;
    if (++n->at < n->long_) {
        snprintf(line, sizeof line, "In and out, and in and out   %d of %d", n->at, n->long_);
        note(g, line);
        return NULL;
    }
    n->round++;
    newWeave(n);
    g->sound = CHIME;
    if (!(g->p.lake & BASKET_MADE)) {
        lakeReward(g, BASKET_MADE, 20, 25);
        return "You've made a BASKET! It's round. Mostly round. Teasel puts it in the window, right at the front. There's another one started, if you like.";
    }
    return n->round % 2 ? "Another basket! This one's for bread. You can tell, because Teasel's put bread in it." : "Finished! It's a hat. It was going to be a basket, but it's happier like this.";
}
static const char *hull(Game *g) {
    static const char *const words[] = {"She's down at the jetty, bobbing. This one's the spare. It hasn't got a bottom yet, so it's extremely spare.",
                                        "Rill's drawn a boat on the wall. It's got a chimney, a slide and a place for a horse. \"One day,\" says Rill."};
    if (!(g->p.lake & MY_BOAT)) {
        lakeReward(g, MY_BOAT, 0, 25);
        return "\"She's yours,\" says Rill. \"No, really. A village needs somebody who goes out in a boat.\" Pick her a color and a name, and she's at the jetty!";
    }
    g->sound = RUSTLE;
    return TURN(words);
}
static const char *paintPot(Game *g) {
    static const char *const colors[HULL_COLORS] = {"Red", "Sky blue", "Butter yellow", "Leaf green", "Plum", "Rose pink", "White, with a stripe", "Orange. Very orange"};
    Save *p = &g->p;
    if (!(p->lake & MY_BOAT))
        return "Eight pots of paint, and nothing to put it on. Have a look at what's on the slope.";
    int c = (hullColor(p) + 1) % HULL_COLORS;
    p->lake = (p->lake & ~(7u * HULL_PAINT)) | (unsigned)c * HULL_PAINT;
    g->save = 1;
    g->sound = RUSTLE;
    note(g, colors[c]);
    return NULL;
}
static const char *nameBoard(Game *g) {
    Save *p = &g->p;
    char line[60];
    if (!(p->lake & MY_BOAT))
        return "A board, with a lot of names on it and most of them crossed out. A boat gets one, once there's a boat.";
    int c = (hullName(p) + 1) % BOAT_NAMES;
    p->lake = (p->lake & ~(7u * HULL_NAME)) | (unsigned)c * HULL_NAME;
    g->save = 1;
    g->sound = RUSTLE;
    snprintf(line, sizeof line, "She's called %s", boatNames[c]);
    note(g, line);
    return NULL;
}
static const char *glassFloor(Game *g) {
    static const char *const words[] = {"You lie on your tummy and look down. There's a kitchen under the floor! The table's still laid. A crayfish is sitting at the head of it.",
                                        "There's a teapot down there. A very small fish swims in at the top and out of the spout. Then it does it again. You would too.",
                                        "You can see stairs. They go up to where you are, and stop. You wave at them. It seems polite.",
                                        "A big old carp goes by, extremely slowly, like somebody looking for their glasses."};
    g->sound = CHIME;
    return TURN(words);
}
static const char *hooks(Game *g) {
    static char line[158];
    const Save *p = &g->p;
    int n = wishesGranted(p);
    g->sound = RUSTLE;
    if (n == WISHES)
        return "Seven hooks, seven coats. They're only small. There's an eighth hook, a bit higher up, and a very good hat.";
    const char *next = roll[JORY_WISH];
    for (int k = 0; k < WISHES - 1; k++)
        if (!granted(p, k)) {
            next = roll[k];
            break;
        }
    snprintf(line, sizeof line, "Seven coat hooks, each with a name over it, and %d of them with a coat on. The next empty one says %s.", n, next);
    return line;
}
static const char *nellsWindow(Game *g) {
    static const char *const napping[] = {"\"I used to swim under that bit,\" says Nell, and points at the rug. \"Go on. Ask me anything. I'm not going anywhere. I've only just got back.\"",
                                          "Nell's having a nap, with the river going by. She's smiling. There's a goose on her feet.",
                                          "\"I asked for a second shadow,\" says Nell. \"I was six. I thought I'd be quicker with two.\" She has a think. \"I am, you know.\""};
    const Save *p = &g->p;
    if (granted(p, JORY_WISH)) {
        g->sound = CHIME;
        return g->p.lake & ALL_HOME ? TURN(napping) : "The chair's ready, and there's a blanket on it, and the whole river's in the window. Go and tell the board in the square!";
    }
    if (wishesGranted(p) < WISHES - 1)
        return "The best window in the house. You can see the whole river. There ought to be a chair here. This is the last wish. Do the other six first.";
    return grant(g, JORY_WISH, "You put a chair by the window, and tie a note on the blue twine. \"NELL. COME HOME. IT'S WARM.\" Off it goes! Now go and tell the board in the square.");
}
const char *osierVisit(Game *g, int site) {
    if (site < LAKE_SIGN || site >= LAKE_SIGN + LAKE_HOUSES)
        g->osier.asked = 0;
    if (site == OSIER_STEPS) {
        bool first = !(g->p.lake & SAW_OSIER);
        g->p.lake |= SAW_OSIER;
        g->save |= first;
        g->page = PLAY;
        enter(g, OSIER_TOWN, 0, -20.4f);
        note(g, first ? "Osier. It's mostly lake, and it's lovely" : "Osier");
        return NULL;
    }
    if (site == OSIER_OUT) {
        g->page = PLAY;
        enter(g, FIELD, sites[OSIER_STEPS].x + 1.1f, sites[OSIER_STEPS].z + 1.1f);
        g->p.yaw = g->face = .8f;
        note(g, "The old landing");
        return NULL;
    }
    if (site >= LAKE_DOOR && site < LAKE_DOOR + LAKE_HOUSES) {
        goInside(g, FIRST_LAKE + site - LAKE_DOOR);
        return NULL;
    }
    if (site >= LAKE_OUT && site < LAKE_OUT + LAKE_HOUSES) {
        goOutside(g, FIRST_LAKE + site - LAKE_OUT);
        return NULL;
    }
    if (site >= LAKE_SIGN && site < LAKE_SIGN + LAKE_HOUSES)
        return sign(g, site - LAKE_SIGN);
    if (site >= SUN_PLATE && site < SUN_PLATE + SUN_PLATES)
        return sunPlate(g, site - SUN_PLATE);
    if (site >= MOTH_LAMP && site < MOTH_LAMP + MOTH_LAMPS)
        return mothLamp(g, site - MOTH_LAMP);
    if (site >= SWAN_FEATHER && site < SWAN_FEATHER + SWAN_FEATHERS)
        return feather(g, site - SWAN_FEATHER);
    if (site >= SUNK_ROOF && site < SUNK_ROOF + SUNK_ROOFS)
        return sunkRoof(g, site - SUNK_ROOF);
    if (site >= WILLOW_ROD && site < WILLOW_ROD + RODS)
        return rod(g, site - WILLOW_ROD);
    switch (site) {
    case WISH_BOARD:
        return board(g);
    case OSIER_GOOSE:
        return goose(g);
    case TIN_ROOF:
        return tinRoof(g);
    case ROW_BOAT:
        return mooring(g);
    case TEASEL:
        return teasel(g);
    case RILL_BUILDER:
        return rill(g);
    case LITTLE_RUE:
        return littleRue(g);
    case LAKE_AGAIN:
        return basket(g);
    case LAKE_AGAIN + 1:
        return hull(g);
    case LAKE_AGAIN + 2:
        return glassFloor(g);
    case HULL_PAINTS:
        return paintPot(g);
    case NAME_BOARD:
        return nameBoard(g);
    case SEVEN_HOOKS:
        return hooks(g);
    default:
        return nellsWindow(g);
    }
}
void osierTick(Game *g) {
    Lakeside *n = &g->osier;
    if (homecomingOn(g))
        n->turning++;
    if (g->p.area != OSIER_TOWN) {
        n->aboard = false;
        n->thrown = n->listening = 0;
        return;
    }
    if (g->page != PLAY)
        return;
    if (n->thrown && ++n->thrown > GOOSE_BRINGS) {
        if (rowing(g))
            n->thrown = 0; // She'll wait until you're back
        else
            gooseBack(g);
    }
    if (n->listening) {
        if (dist(g->p.x - n->stillX, g->p.z - n->stillZ) > .12f) {
            n->listening = 0;
            note(g, "Shuffle, shuffle. You'll have to stand still to hear it");
        } else if (++n->listening > TIN_WARMS) {
            n->listening = 0;
            sayAt(g, TIN_ROOF, grant(g, ETTA_WISH, "Tick. Tick-tick. TINK. It's the tin, all warm. So THAT'S what the sun sounds like! Teasel writes it down, to send to Etta."));
        } else if (n->listening % 80 == 0)
            g->sound = TONE_MIDDLE;
    }
}
