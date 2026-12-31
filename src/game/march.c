#include "game.h"
#include "memories.h"
#include "cable.h"

const TideBoard tides[TIDES] = {
    {"The mooring row", 3, 2, {{0, 1, -1}, {1, 0, -1}}, {2, 0, 1}, {0, 1, 2}},
    {"The market stair",
     4,
     4,
     {{0, -1, 1, 0}, {1, 0, 0, 1}, {1, 0, -1, 0}, {0, 0, -1, 1}},
     {3, 0, 2, 3},
     {0, 1, 2, 3}},
    {"Sedge's street",
     5,
     5,
     {{-1, 1, 0, 0, 0}, {1, 0, 0, 0, -1}, {0, 0, 1, 0, 1}, {-1, 0, 0, 1, 0}, {0, 0, -1, 0, 1}},
     {2, 0, 3, 1, 1},
     {0, 1, 2, 3, 3}}};

int boatHeight(int state, int boat) {
    return state >> (2 * boat) & 3;
}
static int packed(const TideBoard *t, const signed char *heights) {
    int state = 0;
    for (int i = 0; i < t->boats; i++)
        state |= heights[i] << (2 * i);
    return state;
}
int tideStart(const TideBoard *t) {
    return packed(t, t->start);
}
bool stairSet(const TideBoard *t, int state) {
    return state == packed(t, t->stair);
}
int pullRope(const TideBoard *t, int state, int rope, int way, int *stuck) {
    int next = 0;
    *stuck = -1;
    for (int i = 0; i < t->boats; i++) {
        int h = boatHeight(state, i) + way * t->rope[rope][i];
        if (h < 0 || h >= BOAT_HEIGHTS) {
            *stuck = i;
            return state;
        }
        next |= h << (2 * i);
    }
    return next;
}
int tideTip(const TideBoard *t, int state, int *rope, int *way) {
    // Search back from the stair. Any pull can be let out again, so the step
    // that first reaches a state is the reverse of the one a player needs.
    int16_t pulls[TIDE_STATES], queue[TIDE_STATES];
    int8_t by[TIDE_STATES];
    int head = 0, tail = 0, stuck;
    *rope = *way = 0;
    if (state < 0 || state >= 1 << (2 * t->boats))
        return -1;
    memset(pulls, -1, sizeof pulls);
    int goal = packed(t, t->stair);
    pulls[goal] = 0;
    queue[tail++] = (int16_t)goal;
    while (head < tail && pulls[state] < 0) {
        int at = queue[head++];
        for (int k = 0; k < 2 * t->ropes; k++) {
            int next = pullRope(t, at, k / 2, k & 1 ? -1 : 1, &stuck);
            if (stuck >= 0 || pulls[next] >= 0)
                continue;
            pulls[next] = (int16_t)(pulls[at] + 1);
            by[next] = (int8_t)k;
            queue[tail++] = (int16_t)next;
        }
    }
    if (pulls[state] > 0) {
        *rope = by[state] / 2;
        *way = by[state] & 1 ? 1 : -1;
    }
    return pulls[state];
}

bool validMarch(const Save *p) {
    unsigned k = p->march, story = k & ~WALKED_ROUND;
    if ((k & ~MARCH_BITS) || (p->marchSites & ~MARCH_SIGHTS) || (unsigned)p->pupDay > 100000)
        return false;
    if (k && !(p->hold & OWL_BADGE))
        return false;
    if (p->pupDay && !roadsLit(p))
        return false;
    if (!story)
        return p->area != MARCH && !p->marchSites && !(heard(p) & (SEDGE_BIT | POLLARD_BIT)) &&
               (p->tracked != Q_WATERBELL || hasLead(p, Q_WATERBELL));
    // Each fact and the one that has to come first.
    static const unsigned after[][2] = {
        {~0u & (MARCH_BITS & ~(WALKED_ROUND | ENTERED_MARCH)), ENTERED_MARCH},
        {ANSWERED_BLUE | SEEN_HOOKS | SEEN_YOKES | MET_POLLARD, ROW_SET},
        {MARKET_SET, ANSWERED_BLUE},
        {MET_SEDGE | SEEN_STEPS, MARKET_SET},
        {STREET_SET, MET_SEDGE},
        {FOUND_BELL, STREET_SET},
        {READ_RUNNERS | READ_HEART, FOUND_BELL},
        {NAMED_BELL, READ_RUNNERS | READ_HEART},
        {CARRIED_WORD, NAMED_BELL}};
    for (int i = 0; i < COUNT(after); i++)
        if ((k & after[i][0]) && (k & after[i][1]) != after[i][1])
            return false;
    if (p->area != MARCH)
        return true;
    // Nobody can be standing where their boats haven't reached.
    int gap = gapAt(p->x, p->z, 0);
    return gap >= 0 ? (k & (ROW_SET << gap)) != 0 : !beyondBoats(p, p->x, p->z);
}
bool beyondBoats(const Save *p, float x, float z) {
    float floor = marchFloor(x, z);
    return (floor > 4 && !(p->march & STREET_SET)) || (floor > 3 && !(p->march & MARKET_SET)) || (floor > 1 && !(p->march & ROW_SET));
}
bool boatsStop(const Save *p, float x, float z, float r) {
    if (sideDoor(p, x, z, r) || seaStops(p, x, z, r))
        return true;
    if (p->area == LISTENING_MINE)
        return mineGap(z, r) && (fabsf(x) > 1.7f || !(p->ember & SET_CARTS));
    if (p->area == CHOIR) {
        int channel = choirGap(z, r);
        // The raft covers the middle. Columns and open water stay on both sides.
        return channel >= 0 && (fabsf(x) > 1.85f || !(p->choir & (FIRST_LOCK << channel)));
    }
    if (openWater(p, x, z, r) || poolBlocks(p, x, z, r))
        return true;
    int gap = p->area == MARCH ? gapAt(x, z, r) : -1;
    return gap >= 0 && !(p->march & (ROW_SET << gap));
}

float marchTide(int tick) {
    // Down a little as the ground breathes in, then slowly up and back.
    float u = (tick % TIDE_TICKS) / (float)TIDE_TICKS;
    float swell = .5f - .5f * cosf(2 * PI * u);
    float breath = sinf(PI * clamp(u / .12f, 0, 1));
    return -.52f + .62f * swell - .16f * breath;
}
float marchBell(int tick) {
    int t = tick % TIDE_TICKS;
    return t < STRIKE_TICKS ? 1.f - t / (float)STRIKE_TICKS : 0;
}
void marchTick(Game *g) {
    if (g->p.area != MARCH || g->page != PLAY)
        return;
    // Heard anywhere in town. It has never needed anybody to pull a rope.
    if (g->tick % TIDE_TICKS == 0 && !g->sound)
        g->sound = DEEP_BELL;
}

int pupStage(const Save *p) {
    static const int days[PUP_STAGES] = {0, 1, 3, 6, 10};
    if (!p->pupDay)
        return 0;
    int age = (p->sunrises + 1 - p->pupDay + 100000) % 100000, stage = 0;
    while (stage < PUP_STAGES - 1 && age >= days[stage + 1])
        stage++;
    return stage;
}
float pupSize(int stage) {
    return .4f + .075f * clamp(stage, 0, PUP_STAGES - 1);
}

// The first row is what Sedge blinked through the great lamp's long night.
#define WORD(n, bits) ((1 << (n)) | (bits))
const BlinkWord blinkWords[BLINK_WORDS] = {
    {"Are you awake?", "Wide awake", WORD(3, 1), WORD(3, 4)},
    {"Rain coming", "Buckets out", WORD(2, 1), WORD(3, 0)},
    {"Who is it?", "A friend", WORD(2, 2), WORD(2, 3)},
    {"Boat adrift", "Bring a rope", WORD(3, 3), WORD(3, 6)},
    {"Are you hungry?", "Yes please", WORD(3, 2), WORD(3, 5)}};
#undef WORD
const int blinkRounds[BLINK_ROUNDS] = {0, 2, 4};
int blinkCount(int word) {
    return word >= 8 ? 3 : word >= 4 ? 2 : word >= 2 ? 1 : 0;
}
// A long blink lasts three beats, a short one lasts one, with a beat between.
int blinkTicks(int word) {
    int total = 0;
    for (int i = 0; i < blinkCount(word); i++)
        total += (word >> i & 1 ? 4 : 2) * BEAT;
    return total;
}
bool blinkLit(int word, int tick) {
    for (int i = 0; tick >= 0 && i < blinkCount(word); i++) {
        int on = (word >> i & 1 ? 3 : 1) * BEAT;
        if (tick < on)
            return true;
        tick -= on + BEAT;
    }
    return false;
}

const Chapter *marchChapter(const Save *p) {
    static const Chapter pages[] = {
        {1,
         {0, MARCH_DOOR, "Lift the bar on the east doors"},
         "The road is lit down to the water and a blue light blinks at the far end. Something as "
         "big as a house once went out this way.",
         "In Owlhold the east doors are on the far right wall. The knitted owl means you may lift "
         "the bar."},
        {1,
         {0, ROW_ROPES, "Set the mooring row"},
         "The March. Streets, stairs and washing lines, and water where the ground floors used "
         "to be. Moored boats make the bridges.",
         "At the posts by the water press A. Left and right choose a rope. Up hauls it in and "
         "down lets it out. Match each deck to its mark."},
        {1,
         {0, SIGNAL_LAMP, "Answer the blue light"},
         "Somebody across the water is blinking a blue light. The market has a lamp with a "
         "shutter and a slate of blinks beside it.",
         "Look for the lamp at the east end of the market. Find her blinks on the slate and send "
         "the answer beside them. A is short, X is long."},
        {1,
         {0, MARKET_ROPES, "Set the market stair"},
         "She let go of her end of the rope. Four boats lie between the market and the blue "
         "light.",
         "The posts stand by the water on the east side of the market. Y shows one good pull at a "
         "time."},
        {1,
         {0, SEDGE, "Meet the person with the blue cup"},
         "The boats made a stair all the way up. There's a light in a cup at the top.",
         "Cross the boats east of the market. She works beside a boat with a blue light at the "
         "bow."},
        {1,
         {0, STREET_ROPES, "Set Sedge's street"},
         "Sedge mends boats and keeps a candle in her cup. The bell hangs at the top of her "
         "street. When it rings, soup jumps.",
         "The posts are on the north side of Sedge's landing. Five boats this time. Y shows one "
         "good pull."},
        {1,
         {0, MARCH_BELL, "Find what's ringing"},
         "Five boats in a row, right up to the old ropewalk. Something is humming up there.",
         "Walk north over the boats from Sedge's landing."},
        {1,
         {0, BELL_RUNNERS, "Look under the bell"},
         "A bell as big as a house, hung in the water on ropes as thick as my leg. The name on "
         "the front has been filed away.",
         "Go round the west side of the bell. Whoever moved it left something behind."},
        {1,
         {0, BELL_HEART, "Look inside the bell"},
         "Oak runners, still tied on, each as wide as a barrel. So this is what went past "
         "Owlhold in the dark.",
         "There's a gap under the east side of the rim. Rain never got in there and neither did "
         "the file."},
        {1,
         {0, SEDGE, "Tell Sedge whose bell it is"},
         "Inside the rim, where nobody thought to look, it still says Osier. A whole village is "
         "missing its bell.",
         "Walk back down the boats to Sedge's landing."},
        {1,
         {0, TANSY, "Take word to Tansy"},
         "Sedge has written Osier's name on her wall in tar so nobody can file it off. She has a "
         "message for her sister.",
         "Back through Owlhold and along the lit road to the Common Tree in Bellbough. Tansy "
         "works inside."},
        {0,
         {0, -1, "Little blue cup   /   A light at your feet after dark"},
         "Osier's bell is in the Drowned March. Somebody hid it there on purpose. Two sisters are "
         "writing to each other again.",
         "The cup lights itself outdoors after dark. Ask Bess, Joss, Brock and Dot what they make "
         "of the bell."},
        {0,
         {0, -1, "Little blue cup   /   A light at your feet after dark"},
         "Osier's bell has gone home, and the March has a small one of its own. Two sisters are "
         "writing to each other again.",
         "The cup lights itself outdoors after dark. Ask Bess, Joss, Brock and Dot what they make "
         "of the bell."}};
    unsigned k = p->march;
    return pages + ((k & CARRIED_WORD)    ? p->choir & BELL_HOME ? 12 : 11
                    : (k & NAMED_BELL)    ? 10
                    : (k & READ_HEART) && (k & READ_RUNNERS) ? 9
                    : (k & READ_RUNNERS)  ? 8
                    : (k & FOUND_BELL)    ? 7
                    : (k & STREET_SET)    ? 6
                    : (k & MET_SEDGE)     ? 5
                    : (k & MARKET_SET)    ? 4
                    : (k & ANSWERED_BLUE) ? 3
                    : (k & ROW_SET)       ? 2
                    : (k & ENTERED_MARCH) ? 1
                                          : 0);
}
const Task *marchTask(const Save *p, int quest) {
    static const Task west = {0, MARCH_OUT, "Back to Owlhold"};
    static const Task south = {0, HOLD_OUT, "Back to Bellbough"};
    static const Task east = {0, MARCH_DOOR, "Through the east doors"};
    static const Task fort = {0, HOLD_DOOR, "East to Owlhold"};
    const Task *next = &marchChapter(p)->task;
    bool done = completed(p, Q_WATERBELL), home = p->march & NAMED_BELL;
    if (p->area == MARCH)
        return quest != Q_WATERBELL || done || home ? &west : next;
    if (p->area == OWLHOLD)
        return done || home ? &south : &east;
    if (p->area == BELLBOUGH)
        return done || home ? next : &fort;
    return roadTo(p->area, BELLBOUGH);
}
const char *marchHint(const Game *g, int quest) {
    const Save *p = &g->p;
    if (p->area == MARCH && (quest != Q_WATERBELL || completed(p, Q_WATERBELL)))
        return "The doors to Owlhold are at the west end of the mooring row.";
    if (p->area == OWLHOLD && !(p->march & NAMED_BELL))
        return marchChapter(&(Save){0})->hint;
    return marchChapter(p)->hint;
}

static const char *askPollard(Save *p) {
    if ((p->march & (MARKET_SET | MET_POLLARD)) == (MARKET_SET | MET_POLLARD) &&
        !(p->march & NAMED_BELL) && !p->marchCatch[0])
        return "Bring me a hushfin and a stair eel and I'll do you a bowl of bell soup. Hushfins "
               "are by the cup house. They won't bite while she's ringing. Would you?";
    if ((p->tracks & JUNIOR) && !(p->soup || p->storedSoup))
        return "So that's who has been at my fish heads! I'll put a bowl out by the slipway. A "
               "hushfin and a stair eel makes bell soup, if you want one as well.";
    if (p->march & NAMED_BELL)
        return "Osier! I had a cousin went up there for the willow. Sent me a basket. I keep the "
               "onions in it. I never thought to ask what else they had.";
    if (!(p->march & MET_POLLARD)) {
        p->march |= MET_POLLARD;
        return "Mind the washing! Pollard. I cook, and I'm the only one who can stand up in every "
               "boat. If that blue light wants something, the lamp's behind you.";
    }
    if (!(p->march & ANSWERED_BLUE))
        return "She blinks, you look it up on the slate, you blink back. I always send 'Yes "
               "please.' You'd be surprised how often it's the right answer.";
    if (!(p->march & MARKET_SET))
        return "Haul one boat up and its neighbor goes down. That's ropes for you. Somebody has "
               "to give a bit.";
    return "Bowl goes on the hook, never on the table. When she rings, everything on a table is "
           "soup.";
}
static const char *askSedge(Game *g) {
    Save *p = &g->p;
    const char *word = bellWord(g, SEDGE);
    if (word)
        return word;
    if (p->march & CARRIED_WORD) {
        const char *news = homeWords(p, SEDGE);
        if (news)
            return news;
        return "Tansy sent a whole pot down the road with a warden. Burnt on the bottom! I ate the "
               "stuck bit standing up. It was perfect.";
    }
    if (p->march & NAMED_BELL)
        return "Tell her I'm still awake. She'll know. The blue light stays here on my bow, where "
               "people can see it.";
    if ((p->march & READ_HEART) && (p->march & READ_RUNNERS)) {
        p->march |= NAMED_BELL;
        g->sound = TRUE_NOTE;
        return "Osier? Then it isn't lost. It was put here. I'm painting that name on my wall, a "
               "yard high. Will you tell Tansy? She never forgets a name.";
    }
    if (p->march & FOUND_BELL)
        return "The front's been filed smooth. But I mend boats. If you want to know who made a "
               "thing, look underneath and look inside.";
    if (p->march & STREET_SET)
        return "Go on up. Walk slowly and it won't mind you. It only rings when the ground "
               "breathes in, just before the water climbs.";
    if (p->march & MET_SEDGE)
        return "Hear that? Then the water comes up, slow as a yawn. The bell's at the top of my "
               "street. The posts are behind me if you'd like to see it.";
    p->march |= MET_SEDGE;
    if (p->knock & RETURN_WIRE)
        return "Three knocks! That was you? I'm Sedge. Is Tansy eating? Does she still hum when "
               "she's cross? Sit. Tell me everything. Hold on to your cup.";
    return "So you're the gold light on the hill! I'm Sedge. I mend whatever floats. I've a "
           "sister in Bellbough called Tansy. Mind your cup. It jumps when the bell rings.";
}
static void openTide(Game *g, int board) {
    int state = tideStart(tides + board);
    g->page = TIDE_ROPES;
    g->tide = (TidePanel){.board = board, .state = state, .stuck = -1};
    for (int i = 0; i < tides[board].boats; i++)
        g->tide.deck[i] = boatHeight(state, i);
    g->notice = 0;
    g->sound = UI;
}
const char *marchVisit(Game *g, int site) {
    Save *p = &g->p;
    if (site == MARCH_DOOR || site == MARCH_OUT) {
        int pin = visitingSite(g) >= 0 || guidedTravel(g) ? g->pin : 0;
        if (site == MARCH_DOOR && !(p->hold & OWL_BADGE))
            return "Two doors wide enough for a house on wheels. The bar is down. Brock says only "
                   "a Nightwarden may lift it.";
        bool first = site == MARCH_DOOR && !(p->march & ENTERED_MARCH);
        if (site == MARCH_DOOR) {
            p->march |= ENTERED_MARCH;
            vaultArrival(g, MARCH_OUT, 1, 0);
        } else
            vaultArrival(g, MARCH_DOOR, -1, 0);
        g->pin = pin;
        g->pitch = .04f;
        note(g, places[p->area].name);
        if (first) {
            leadQuest(g, Q_WATERBELL);
            g->save = 1;
        }
        return NULL;
    }
    unsigned before = p->march;
    const char *line = NULL;
    switch (site) {
    case POLLARD:
        // Both fish in hand means supper. Everything else can wait.
        if ((p->march & MET_POLLARD) && p->hushfins && p->eels) {
            openShop(g, SOUP_BOAT);
            g->sound = UI;
            return NULL;
        }
        line = askPollard(p);
        break;
    case SEDGE:
        line = askSedge(g);
        break;
    case ROW_ROPES:
    case MARKET_ROPES:
    case STREET_ROPES: {
        int board = site - ROW_ROPES;
        if (p->march & (ROW_SET << board))
            line = "Every deck sits on its painted mark. The knots hold. Somebody has hung a towel "
                   "on the end post already.";
        else if (site == MARKET_ROPES && !(p->march & ANSWERED_BLUE))
            line = "These ropes won't budge. Somebody across the water has the other end tied "
                   "down. The blue light blinks again.";
        else if (site == STREET_ROPES && !(p->march & MET_SEDGE))
            line = "Five boats and somebody's washing. Better ask the owner first.";
        else {
            openTide(g, board);
            return NULL;
        }
        break;
    }
    case SIGNAL_LAMP:
        if (p->march & ANSWERED_BLUE) {
            g->sound = CHIME;
            line = "One long, two short. The blue light answers before you've let go of the "
                   "shutter.";
            break;
        }
        g->page = BLUE_SIGNAL;
        g->blue = (SignalPanel){.sent = 1};
        g->notice = 0;
        g->sound = UI;
        return NULL;
    case CUP_HOOKS:
        p->march |= SEEN_HOOKS;
        line = "Nineteen cups on nineteen hooks, each tied on with a bootlace. The bell hums. All "
               "nineteen jump and settle, tink tink tink, like birds on a wire.";
        break;
    case OLD_YOKES:
        p->march |= SEEN_YOKES;
        g->sound = WOOD_LOW;
        line = "Eight ox yokes on the slipway wall. No bells on them. Rags are stuffed where the "
               "bells should go. Somebody wanted this to be a quiet job.";
        break;
    case RED_STEPS:
        p->march |= SEEN_STEPS;
        line = "Eleven red steps go down to the old ferry. Three are dry. Someone has cut a line "
               "in the wall for every year. The lines are getting closer to the top.";
        break;
    case MARCH_BELL:
        p->march |= FOUND_BELL;
        g->sound = before & FOUND_BELL ? CHIME : DEEP_BELL;
        line = p->choir & BELL_HOME
                   ? "A bell the size of a bucket, on ropes meant for one the size of a house. It "
                     "rings as hard as it can. Someone has painted MARCH on it. Twice."
               : p->choir & BELL_STAYS
                   ? "Osier's bell. She's here because people asked her to stay. Under the filed "
                     "place someone has chalked 'Thank you.'"
               : before & NAMED_BELL
                   ? "Osier's bell. It hums in your teeth. There's a tarry thumbprint where the "
                     "name used to be. Sedge has been up to say good morning."
                   : "Big as a house, and green as a pond. Fat ropes hold it with its lip in the "
                     "water. Where the name should be, somebody has filed it smooth.";
        break;
    case BELL_RUNNERS:
        p->march |= FOUND_BELL | READ_RUNNERS; // You can walk round it before you touch it
        g->sound = WOOD_LOW;
        line = p->choir & BELL_HOME
                   ? "Two oak runners with nothing to carry. A family of ducks has moved in. They "
                     "look as if they've always lived here."
               : p->hold & SEEN_GROOVE
                   ? "Two oak runners, each as wide as a barrel. You know that width. Your hand "
                     "fits it. These made the grooves in Owlhold's floor."
                   : "Two oak runners, each as wide as a barrel, still tied to the rim. This came "
                     "by road, on a sledge, over a lot of stone.";
        break;
    case BELL_HEART:
        p->march |= FOUND_BELL | READ_HEART;
        g->sound = GLASS_CALL;
        line = p->choir & BELL_HOME
                   ? "You have to look up to look inside. Very small letters. 'I am new. I am doing "
                     "my best.'"
               : metWriter(p)
                   ? "Inside, in raised letters: 'Osier made me. I ring for all who sleep by the "
                     "river.' Low down is a small sticky thumbprint. Jam. Bess was here!"
               : p->line & WIRE_LETTER
                   ? "Inside, in raised letters: 'Osier made me. I ring for all who sleep by the "
                     "river.' Low down is a small sticky thumbprint. It smells of jam. Whose is it?"
               : p->lark & KEEL_PRINT
                   ? "Inside, in raised letters: 'Osier made me. I ring for all who sleep by the "
                     "river.' Under it, a bird. The same bird as on the old school boat."
                   : "Inside, in raised letters: 'Osier made me. I ring for all who sleep by the "
                     "river.' The file never came in here.";
        break;
    default:
        return NULL;
    }
    if (p->march != before) {
        leadQuest(g, Q_WATERBELL);
        g->save = 1;
    }
    return line;
}
// Tansy, at home, once her sister has something to tell her.
const char *sisterWord(Game *g) {
    Save *p = &g->p;
    if (!(p->march & NAMED_BELL) || (p->march & CARRIED_WORD))
        return NULL;
    p->march |= CARRIED_WORD;
    p->knock |= MET_TANSY;
    gainExperience(p, 72);
    leadQuest(g, Q_WATERBELL);
    g->save = 1;
    g->sound = TRUE_NOTE;
    return "Still awake! Of course she is. Here. We had a third blue cup, a little one, for "
           "visitors. Hang it on your belt. It'll light your feet after dark.";
}
bool cupLight(const Save *p) {
    return (p->march & CARRIED_WORD) && outside(p->area) &&
           (p->clock >= 29900 || p->clock < 1500);
}

static void sayAt(Game *g, int site, const char *line) {
    g->page = TALK;
    g->dialog = site;
    g->stories.mode = g->speaking = 0;
    snprintf(g->msg, sizeof g->msg, "%s", line);
}
void tideInput(Game *g, Cmd c) {
    static const char *const lines[TIDES] = {
        "The last deck bumps into place. Three boats make a stair. A window opens and somebody "
        "claps.",
        "Four decks, one above the other. At the top the blue light has gone very still, as if it "
        "were holding its breath.",
        "Five boats rise in a row right up the street. From the top comes one low note. The "
        "handrail tickles."};
    TidePanel *t = &g->tide;
    const TideBoard *b = tides + t->board;
    unsigned h = c.hit;
    if (t->wait && !--t->wait)
        t->stuck = -1;
    for (int i = 0; i < b->boats; i++)
        t->deck[i] += clamp(boatHeight(t->state, i) - t->deck[i], -.07f, .07f);
    if (h & B) {
        g->page = PLAY;
        g->sound = UI;
    } else if (h & Y) {
        t->help = !t->help;
        g->sound = UI;
    } else if (h & X) {
        openTide(g, t->board);
        g->sound = RUSTLE;
    } else if (h & (LEFT | RIGHT)) {
        t->rope = (t->rope + b->ropes + (h & RIGHT ? 1 : -1)) % b->ropes;
        g->sound = UI;
    } else if (h & (UP | DOWN)) {
        int stuck = -1, next = pullRope(b, t->state, t->rope, h & UP ? 1 : -1, &stuck);
        if (stuck >= 0) {
            t->stuck = stuck;
            t->wait = 96;
            g->sound = RUSTLE;
            return;
        }
        t->state = next;
        t->stuck = -1;
        t->wait = 0;
        ++t->pulls;
        g->sound = h & UP ? WOOD_HIGH : WOOD_LOW;
        // Two dozen honest pulls and Story mode points at the next one.
        if (!g->opt.mode && t->pulls >= 24)
            t->help = true;
        if (stairSet(b, next)) {
            g->p.march |= ROW_SET << t->board;
            leadQuest(g, Q_WATERBELL);
            g->save = 1;
            sayAt(g, ROW_ROPES + t->board, lines[t->board]);
            g->sound = GUEST_CALL;
        }
    }
}
void signalInput(Game *g, Cmd c) {
    SignalPanel *s = &g->blue;
    const BlinkWord *word = blinkWords + blinkRounds[s->round];
    unsigned h = c.hit;
    int length = blinkTicks(word->asked);
    ++s->tick;
    if (s->flash)
        --s->flash;
    if (s->wait && !--s->wait) {
        s->sent = 1;
        if (!s->wrong && ++s->round == BLINK_ROUNDS) {
            s->round = BLINK_ROUNDS - 1;
            g->p.march |= ANSWERED_BLUE;
            leadQuest(g, Q_WATERBELL);
            g->save = 1;
            sayAt(g, SIGNAL_LAMP,
                  "The blue light spins in a circle. Across the water a rope splashes free. "
                  "Somebody shouts, very faintly, 'Then come and have some!'");
            g->sound = GUEST_CALL;
            return;
        }
        s->wrong = false;
        s->tick = -30;
        return;
    }
    if (h & B) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    if (s->wait)
        return;
    // Each blink has its own note, so the pattern can be heard as well as seen.
    if (blinkLit(word->asked, s->tick) && !blinkLit(word->asked, s->tick - 1))
        g->sound = blinkLit(word->asked, s->tick + BEAT) ? TONE_LOW : TONE_TOP;
    if (s->tick > length + 150)
        s->tick = 0;
    if (h & Y) {
        s->tick = -1;
        g->sound = UI;
    } else if (h & DOWN) {
        s->sent = 1;
        g->sound = RUSTLE;
    } else if (h & (A | X)) {
        int n = blinkCount(s->sent), bit = h & X ? 1 : 0;
        s->sent = (2 << n) | (s->sent & ((1 << n) - 1)) | bit << n;
        s->flash = bit ? 2 * BEAT : BEAT / 2;
        g->sound = bit ? TONE_LOW : TONE_TOP;
        if (n + 1 == blinkCount(word->reply)) {
            s->wrong = s->sent != word->reply;
            s->wait = s->wrong ? 80 : 60;
            if (s->wrong && s->errors < 9)
                ++s->errors;
            g->sound = s->wrong ? WOOD_LOW : GLASS_CALL;
        }
    }
}
