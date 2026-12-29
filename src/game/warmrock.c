#include "warmview.h"
#include <math.h>
#include <stdio.h>

// Warm Rock. Three baths, five eggs, and a school where you're the teacher.
#define TURN(words) words[g->warm.again++ % COUNT(words)]

const signed char poolLikes[WARM_POOLS] = {2, 1, 3}; // Taps at two, none and one. There's only the one way
const WarmEgg warmEggs[WARM_NESTS] = {
    {"This one's humming. Then it stops, as if it's waiting for somebody else to join in.", "A small bell", "Ting. The egg hums back. Ting. It's found the tune."},
    {"This one's shivering, only a bit. It's the kind of shiver you do when you've kicked the covers off.", "A blanket", "You tuck it in all the way round. The shivering stops, and there's a very small sigh."},
    {"This one's rolled right over to the sunny side. It's got its whole back to the shade.", "A warm stone", "You put the stone where the sun won't be, later. The egg rolls up against it. There."},
    {"This one's very quiet. It isn't asleep. It's LISTENING.", "A story", "You tell it the one about the snail and the hat. When you stop, it knocks twice. That means again."},
    {"This one keeps rolling to the edge, to see if the others are still there.", "Somebody to sit with it", "Doze climbs in for a minute, and is asleep before you've let go of the blanket. The egg stops looking. It's got one."}};
const char *const moveNames[WARM_MOVES] = {"Stand tall", "Wings out", "Tail round", "Sit"};
const char *const classNames[WARM_CLASSES] = {"Up", "Fetch", "Mind the Curtains"};
const signed char classMoves[WARM_CLASSES][LONGEST_CLASS] = {{0, 1, 0, -1, -1}, {3, 0, 2, 3, -1}, {1, 2, 0, 1, 3}};

bool warmOpen(const Save *p) {
    return completed(p, Q_POST);
}
int warmNest(const Save *p) { // The next egg to listen to, or -1
    for (int i = 0; i < WARM_NESTS; i++)
        if (!(p->warm & (unsigned)NEST_COZY << i))
            return i;
    return -1;
}
int warmTaught(const Save *p) {
    int n = 0;
    while (n < WARM_CLASSES && p->warm & (unsigned)TAUGHT << n)
        n++;
    return n;
}
static bool settledIn(unsigned k) {
    return k & POOLS_RIGHT && (k & EVERY_NEST) == EVERY_NEST && (k & EVERY_CLASS) == EVERY_CLASS;
}
bool validWarm(const Save *p) {
    // Entering sets the visit mark in the same step, before any save.
    // An edited location alone cannot start the story in the middle.
    if (p->area == WARM_ROCK && !(p->warm & SAW_WARM))
        return false;
    static const unsigned after[][2] = {{(unsigned)WARM_BITS & ~(unsigned)GOT_REPLY, GOT_REPLY}, {(unsigned)WARM_BITS & ~(unsigned)(GOT_REPLY | SAW_WARM), SAW_WARM}, {POOLS_RIGHT | EVERY_NEST | EVERY_CLASS, MET_SCORCH}, {SOAKED, POOLS_RIGHT}, {LAMPS_SEEN, READ_REPLY}};
    const unsigned k = p->warm;
    if (k & ~(unsigned)WARM_BITS || (k && !warmOpen(p)) || (k & READ_REPLY && !settledIn(k)))
        return false;
    for (int i = 0; i < COUNT(after); i++)
        if (k & after[i][0] && (k & after[i][1]) != after[i][1])
            return false;
    return (k & EVERY_CLASS) / TAUGHT == (1u << warmTaught(p)) - 1;
}
bool warmAway(const Save *p) { // Up at the edge, in a row
    return p->warm & READ_REPLY && !(p->warm & LAMPS_SEEN);
}
Point warmLedge(int i) {
    static const float along[POST_DRAGONS] = {6.4f, -1.2f, 1.6f, -3.9f, 4.2f, -6.4f};
    return (Point){along[i], 20.6f - .035f * along[i] * along[i]};
}

// An adult's folded wings are taller than the traveler. The walking
// camera used to cut right through Nan when a lesson ended. Trace the
// shoulder line against the six possible adults, including the bathers.
// Let the boom out gradually as a wing passes the side of the lens.
float warmArm(const Game *g, float dx, float dz, float wanted) {
    const Save *p = &g->p;
    bool away = warmAway(p) || g->warm.look;
    for (int i = 0; i < POST_DRAGONS; ++i) {
        if (i && kindPlace(p, i) != WARM_ROCK)
            continue;
        WarmSpot s = warmDragons[i];
        if (away && (i || g->warm.look) && !(i == KIND_BLUEBELL && p->kinds)) {
            Point ledge = warmLedge(i);
            s.x = ledge.x;
            s.z = ledge.z;
        }
        float x = s.x - p->x, z = s.z - p->z;
        float toward = x * dx + z * dz;
        if (toward <= 0)
            continue;
        // Keep the eye on our side of a plane tangent to the folded
        // wings. Grazing the circle directly snaps the view on a turn.
        float d = dist(x, z);
        float clearance = fminf(s.r + .53f, .8f * d);
        wanted = fminf(wanted, d * (d - clearance) / toward);
    }
    return wanted;
}
bool warmBlocks(const Game *g, int area, float x, float z, float r) { // They're only in the way when they're there
    if (area != WARM_ROCK)
        return false;
    const bool away = warmAway(&g->p) || g->warm.look;
    for (int i = 0; i < 3; i++)
        if ((!away || !i) && (!i || kindPlace(&g->p, i) == WARM_ROCK) && dist(x - warmDragons[i].x, z - warmDragons[i].z) < warmDragons[i].r + r)
            return true;
    for (int i = 0; i < LITTLES && !away; i++)
        if (dist(x - warmLittles[i].x, z - warmLittles[i].z) < warmLittles[i].r + r)
            return true;
    return false;
}
int poolWarmth(const WarmTrip *t, int k) { // Every tap runs into two of them. That's plumbing
    return t->tap[k] + t->tap[(k + 1) % WARM_POOLS];
}
bool warmSiteOpen(const Save *p, int site) {
    const unsigned k = p->warm;
    if (site == WARM_RIDE)
        return k & GOT_REPLY;
    if (site >= POOL_TAP && site < POOL_TAP + WARM_POOLS)
        return k & MET_SCORCH && !(k & POOLS_RIGHT);
    if (site == SOAK_STEP)
        return k & POOLS_RIGHT;
    if (site >= NEST_EGG && site < NEST_EGG + WARM_NESTS)
        return k & MET_SCORCH;
    if (site == WARM_EDGE)
        return k & READ_REPLY;
    if (site == SCORCH || site == LITTLE_ONES)
        return !warmAway(p) && (site != SCORCH || kindPlace(p, KIND_NAN) == WARM_ROCK);
    return true;
}

// clang-format off
static const Chapter reply = {1, {0, JOSS, "Joss has finished his letter"},
    "They lit their lamps for us. Joss is writing back to them. He's been at it since we gave him his. He's got ink on his nose.",
    "Joss is by the ferry in Bellbough."};
static const Chapter ride = {1, {0, WARM_RIDE, "Take the letter down the old road"},
    "I've got a letter for whoever put those lamps on. It's the first one down that road in three hundred years.",
    "Somebody's landed at the far end, past the ninth lamp. They're being very careful of the paving."};
static const Chapter hello = {1, {0, SCORCH, "Say hello to Nan Scorch"},
    "It's called Warm Rock, because it is. Six post dragons couldn't see the way home in the dark. They only stopped for the evening.",
    "She's on the north side, by a flat rock. She's got a class in front of her, and none of them are looking."};
static const Chapter baths = {1, {0, POOL_TAP, "Get three baths just right"},
    "There are three baths, and nobody's happy in any of them. Each tap runs into two.",
    "Turn a tap with A and see what they all say. If it's all gone wrong, just keep turning. They like the attention."};
static const Chapter nests = {1, {0, NEST_EGG, "Listen to an egg"},
    "Five nests, five eggs. They're not ready yet, and nobody's in a hurry. They'd each like something, though.",
    "Press A to have a listen, then pick what you think it's after. It'll only roll over if you're wrong."};
static const Chapter lesson = {1, {0, SCORCH, "Teach a very small class"},
    "Up, Fetch and Mind the Curtains. I know this one! And now I'm the TEACHER.",
    "Nan Scorch will hold up a card. Do each move on it, and they'll copy you. More or less."};
static const Chapter readIt = {1, {0, PARCEL, "Give Parcel the letter"},
    "Everybody's warm, and everybody's cozy, and nobody's on fire. It's a good time for a letter.",
    "Parcel's where you landed, at the south end."};
static const Chapter look_ = {1, {0, WARM_EDGE, "See what they're all looking at"},
    "They've gone up to the edge to look at something. They're all in a row, and the very small ones too.",
    "Right up at the north end, behind the flat rock."};
static const Chapter over = {0, {0, -1, "You can see our lamps from there"},
    "They thought we'd all gone. We thought they had. They're going to come and see, and then they're coming back. You're allowed two homes.",
    "The way's always open now, both ways."};
// clang-format on
const Chapter *warmChapter(const Save *p) {
    static Chapter now;
    const unsigned k = p->warm;
    if (!(k & GOT_REPLY))
        return &reply;
    if (!(k & SAW_WARM))
        return &ride;
    if (!(k & MET_SCORCH))
        return &hello;
    if (!(k & POOLS_RIGHT))
        return &baths;
    if (warmNest(p) >= 0) {
        now = nests;
        now.task.site = NEST_EGG + warmNest(p);
        return &now;
    }
    return warmTaught(p) < WARM_CLASSES ? &lesson : !(k & READ_REPLY) ? &readIt : !(k & LAMPS_SEEN) ? &look_ : &over;
}
const Task *warmTask(const Save *p, int quest) {
    const bool here = p->area == WARM_ROCK;
    const bool onTheWay = (p->area == OLD_ROAD || p->area == SORTING_ROOM) && p->warm & GOT_REPLY;
    if ((here || onTheWay) && warmOpen(p) && !completed(p, Q_WARM)) // Whatever you came in with, there's something to do in here
        quest = Q_WARM;
    if (quest != Q_WARM || completed(p, Q_WARM))
        return here ? roadTo(p->area, HOP_HILL) : NULL;
    if (!warmOpen(p)) // The post comes first
        return postTask(p, Q_POST);
    static Task next;
    next = warmChapter(p)->task;
    const int to = liveSite(NULL, next.site).area;
    return to == p->area ? &next : roadTo(p->area, to);
}
const char *warmHint(const Save *p, int quest) {
    return quest == Q_WARM && warmOpen(p) ? warmChapter(p)->hint : NULL;
}

static const char *learn(Game *g, unsigned fact, int xp, int sound, const char *said) {
    g->p.warm |= fact;
    if (xp)
        gainExperience(&g->p, xp);
    g->save = 1;
    g->sound = sound;
    leadQuest(g, Q_WARM);
    return said;
}
const char *warmLetter(Game *g, int site) { // Joss, once he's blotted it
    if (site != JOSS || !warmOpen(&g->p) || g->p.warm & GOT_REPLY)
        return NULL;
    note(g, "A new story   /   Warm Rock");
    return learn(g, GOT_REPLY, 25, GUEST_CALL, "There. That's my best handwriting, that is. It's to whoever put those lamps on. You'd better take it. I'd only read it again.");
}
static const char *parcel(Game *g) {
    static const char *const words[] = {"I did mean to be back by morning, you know.", "I've still got my route off by heart. Left at the mill, right at the cross goose.", "People had to sign for a dragon. I kept all the signatures. Some of them are buns."};
    const unsigned k = g->p.warm;
    if (settledIn(k) && !(k & READ_REPLY))
        return learn(g, READ_REPLY, 80, TRUE_NOTE, "'Dear dragons. By the smile, there and back, as often as you like. The ferry's still here. Love, Joss.' Nobody says anything. Then: 'Read it again?'");
    if (k & LAMPS_SEEN)
        return TURN(words);
    if (k & READ_REPLY)
        return "They've gone up to the edge to look. I'm coming. I've just got something in my eye. It's a boulder, probably.";
    return k & MET_SCORCH ? "A letter? For US? Oh. Oh, no, not yet. Let's get everybody comfy first. I want them all to hear it." : "Mind the step. I'm Parcel. I'm so sorry I'm late. Nan's up by the flat rock. She'll want to know who's got a clean tail.";
}
static const char *scorch(Game *g) {
    static const char *const words[] = {"Same time tomorrow! Bring a hanky.", "Hiccup's set fire to the register. That's everybody present, then.", "Smudge fetched a turnip this morning. I said, who taught you THAT?"};
    const Save *p = &g->p;
    if (!(p->warm & MET_SCORCH))
        return learn(g, MET_SCORCH, 20, GUEST_CALL, "Somebody new! Tail, please. Lovely. I'm Nan Scorch. I've got three baths nobody will sit in, five eggs that want something, and THEM.");
    if (warmTaught(p) == WARM_CLASSES)
        return p->warm & LAMPS_SEEN || !settledIn(p->warm) ? TURN(words) : "Three lessons and only one small fire! Now, didn't you say something about a letter?";
    g->warm.class_ = warmTaught(p);
    g->warm.move = g->warm.wait = 0;
    g->warm.copy = -1;
    g->page = CLASS_PAGE;
    g->notice = 0;
    g->sound = RUSTLE;
    return NULL;
}
void classInput(Game *g, unsigned hit) {
    static const unsigned moves[WARM_MOVES] = {UP, LEFT, RIGHT, DOWN};
    WarmTrip *t = &g->warm;
    if (hit & (B | START | SELECT)) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    if (t->wait) { // Let them have their turn
        if (--t->wait)
            return;
        t->copy = -1;
        if (t->move < LONGEST_CLASS && classMoves[t->class_][t->move] >= 0)
            return;
        static const char *const done[WARM_CLASSES] = {"Lesson one!   /   Doze is up, and still asleep", "Lesson two!   /   Somebody's fetched your hat", "Lesson three!   /   Only one curtain, and it's fine"};
        const int k = t->class_;
        g->page = PLAY;
        learn(g, (unsigned)TAUGHT << k, 25, k == WARM_CLASSES - 1 ? BELL : CHIME, NULL);
        note(g, done[k]);
        return;
    }
    for (int i = 0; i < WARM_MOVES; i++)
        if (hit & moves[i]) {
            const bool right = classMoves[t->class_][t->move] == i;
            g->sound = right ? CHIME : TONE_LOW; // Nobody minds. It isn't in the lesson, that's all
            if (right)
                t->copy = i, t->move++, t->wait = 46;
            return;
        }
}

static const char *turnTap(Game *g, int k) {
    static const char *const feels[] = {"Brrr!", "Ooh, chilly", "Mmm", "Toasty", "HOT HOT HOT"};
    WarmTrip *t = &g->warm;
    t->tap[k] = (t->tap[k] + 1) % (POOL_MOST + 1);
    g->sound = RUSTLE;
    int right = 0;
    char said[90];
    const char *each[WARM_POOLS];
    for (int i = 0; i < WARM_POOLS; i++) {
        const bool ok = poolWarmth(t, i) == poolLikes[i];
        right += ok;
        each[i] = ok ? "Aaaah" : feels[poolWarmth(t, i)];
    }
    if (right == WARM_POOLS) {
        learn(g, POOLS_RIGHT, 60, BELL, NULL);
        note(g, "Aaaah. Aaaah. Aaaah.   /   All three, just right");
        return NULL;
    }
    snprintf(said, sizeof said, "%s   /   %s   /   %s", each[0], each[1], each[2]);
    note(g, said);
    return NULL;
}
static void openNest(Game *g, int k) {
    g->warm.egg = k;
    g->warm.choice = g->warm.rolled = 0;
    g->page = NEST_PAGE;
    g->notice = 0;
    g->sound = RUSTLE;
}
void nestInput(Game *g, unsigned hit) {
    WarmTrip *t = &g->warm;
    t->rolled -= t->rolled > 0;
    if (hit & (B | START | SELECT)) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    const int turn = !!(hit & (RIGHT | R)) - !!(hit & (LEFT | L));
    if (turn)
        t->choice = (t->choice + WARM_NESTS + turn) % WARM_NESTS, g->sound = UI;
    if (!(hit & A))
        return;
    if (t->choice != t->egg) { // Not that
        t->rolled = 40;
        g->sound = TONE_LOW;
        return;
    }
    g->page = TALK;
    g->dialog = NEST_EGG + t->egg;
    g->speaking = 0;
    snprintf(g->msg, sizeof g->msg, "%s", learn(g, (unsigned)NEST_COZY << t->egg, 20, CHIME, warmEggs[t->egg].cozy));
}

static void through(Game *g, int area, float x, float z, float yaw) {
    const int pin = guidedTravel(g) || visitingSite(g) >= 0 ? g->pin : 0;
    g->page = PLAY;
    enter(g, area, x, z);
    g->p.yaw = g->face = yaw;
    g->pitch = .05f;
    g->pin = pin;
    placePets(g);
}
const char *warmVisit(Game *g, int site) {
    const unsigned k = g->p.warm;
    if (site == WARM_RIDE) {
        through(g, WARM_ROCK, 0, -15.6f, 0);
        if (!(k & SAW_WARM)) {
            learn(g, SAW_WARM, 30, BELL, NULL);
            note(g, "Warm Rock   /   The ground's as warm as toast");
        }
        return NULL;
    }
    if (site == WARM_HOME) {
        through(g, OLD_ROAD, 0, 29, PI);
        return NULL;
    }
    if (site == PARCEL)
        return parcel(g);
    if (site == SCORCH)
        return scorch(g);
    if (site == LITTLE_ONES) {
        static const char *const words[] = {"HIC! Sorry. That was the last hanky.", "Look what I fetched! It's a LEAF. It's for you. Can I have it back?", "Zzz. Present, Miss. Zzz.", "Is that one YOURS? Did you get to choose? Does she do turnips?"};
        return TURN(words);
    }
    if (site >= POOL_TAP && site < POOL_TAP + WARM_POOLS)
        return turnTap(g, site - POOL_TAP);
    if (site >= NEST_EGG && site < NEST_EGG + WARM_NESTS) {
        const int i = site - NEST_EGG;
        if (k & (unsigned)NEST_COZY << i)
            return i == 3 ? "Knock, knock. Again? You've done it four times. All right. There was once a snail, who'd forgotten their hat." : "It's warm, and it's cozy, and it isn't ready yet. There's no hurry.";
        openNest(g, i);
        return NULL;
    }
    if (site == SOAK_STEP) {
        g->warm.soak = 240;
        g->p.hp = 100;
        g->energy = g->mana = 100;
        if (!(k & SOAKED))
            learn(g, SOAKED, 15, CHIME, NULL);
        g->sound = CHIME;
        note(g, "Boots off, toes in   /   Aaaah");
        return NULL;
    }
    if (site == WARM_EDGE) {
        if (k & LAMPS_SEEN)
            return "There's our road, a long way off. All nine. Somebody's told Express about it. They should be here by spring.";
        g->warm.look = 420;
        return learn(g, LAMPS_SEEN, 120, BELL, "That's what they've been looking at. It's US. Nine little lamps, all the way home. 'Could we come and see?' says Parcel. 'Whenever you like.'");
    }
    return NULL;
}
void warmTick(Game *g) {
    WarmTrip *t = &g->warm;
    t->soak -= t->soak > 0;
    t->look -= t->look > 0;
    if (g->p.area != WARM_ROCK)
        for (int i = 0; i < WARM_POOLS; i++)
            t->tap[i] = 0;
}
