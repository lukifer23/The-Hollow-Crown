#include "game.h"

// Each fact and what has to come before it. A save that breaks the order was
// never written by this game.
bool validChoir(const Save *p) {
    static const unsigned after[][2] = {
        {CHOIR_BITS & ~PAID_FARE, PAID_FARE},
        {CHOIR_BITS & ~(PAID_FARE | ENTERED_CHOIR), ENTERED_CHOIR},
        {SECOND_LOCK, FIRST_LOCK},
        {THIRD_LOCK, SECOND_LOCK},
        {MET_WARDEN, THIRD_LOCK},
        {RANG_WINDOWS | READ_WATERLIGHT | SPARRED, MET_WARDEN},
        {HEARD_ORDER, RANG_WINDOWS | READ_WATERLIGHT},
        {HEARD_BREATHER, HEARD_ORDER},
        {ASKED_MARCH | ASKED_OSIER, HEARD_BREATHER},
        {BELL_CHOSEN, ASKED_MARCH | ASKED_OSIER},
    };
    unsigned k = p->choir;
    if (k & ~(unsigned)CHOIR_BITS)
        return false;
    if (!k)
        return p->area != CHOIR && (p->tracked != Q_KEEPER || hasLead(p, Q_KEEPER));
    // Joss only talks about the steps to someone who has brought Tansy her news.
    if (k && !(p->march & CARRIED_WORD))
        return false;
    for (int i = 0; i < COUNT(after); i++)
        if ((k & after[i][0]) && (k & after[i][1]) != after[i][1])
            return false;
    if ((k & BELL_CHOSEN) == BELL_CHOSEN)
        return false;
    if ((k & TOLD_JOSS) && !(k & BELL_CHOSEN))
        return false;
    if (p->area != CHOIR)
        return true;
    if (!(k & ENTERED_CHOIR))
        return false;
    // Nobody can be standing beyond a channel whose raft never came.
    for (int i = 0; i < CHANNELS; i++)
        if (p->z > channels[i] - CHANNEL_HALF && !(k & (FIRST_LOCK << i)))
            return false;
    return true;
}

// What can be used now. Anything past a channel is out of reach by itself, so
// only the ways in and the things that wait for a word are listed.
bool choirOpen(const Save *p, int site) {
    if (site == CHOIR_STEPS)
        return p->choir & PAID_FARE;
    if (site == CHANGE_ROPES_SITE || site == WATER_WALL || site == OAR_RACK)
        return p->choir & MET_WARDEN;
    if (site == PALACE_PIPE)
        return (p->choir & RANG_WINDOWS) && (p->choir & READ_WATERLIGHT);
    if (site == BREATH_GRATE)
        return p->choir & HEARD_ORDER;
    return true;
}
// One page for each thing that is still to do, in order.
static const struct {
    unsigned done;
    Chapter page;
} walk[] = {
    {PAID_FARE,
     {1,
      {0, JOSS, "Tell Joss about the red steps"},
      "Eleven red steps go down under the March. Joss used to tie his ferry there. He has been "
      "building a boat on a dry hill ever since.",
      "Joss is on the hill west of the Common Tree in Bellbough."}},
    {ENTERED_CHOIR,
     {1,
      {0, CHOIR_STEPS, "Go down to Joss's boat"},
      "Joss took a tale for the fare. His boat is tied up at the bottom of the red steps, and it "
      "floats!",
      "In the March, go south past the market. Take the red steps down to the water."}},
    {FIRST_LOCK,
     {1,
      {0, LOW_LOCK, "Open the low water doors"},
      "A hall as big as a hill, under the houses. The water in it goes up and down, very slowly, "
      "like somebody asleep.",
      "Press A at the levers on the left. Open the door when the water's highest. Shut it before it sinks."}},
    {SECOND_LOCK,
     {1,
      {0, MIDDLE_LOCK, "Open the middle water doors"},
      "One raft across. Somebody has kept the lamps lit down here for years, and swept.",
      "The next levers are on the right. Two basins, two different heights."}},
    {THIRD_LOCK,
     {1,
      {0, HIGH_LOCK, "Open the high water doors"},
      "Two rafts across. At the far end something very large is trying to look like a statue.",
      "The last levers are on the left. Fill all three basins first, then let one down at a time."}},
    {MET_WARDEN,
     {1,
      {0, RIVER_WARDEN, "Meet whoever keeps the lamps"},
      "It isn't a statue. It has a hat on.",
      "Cross the last raft. Walk up to the end of the hall and press A."}},
    {RANG_WINDOWS,
     {1,
      {0, CHANGE_ROPES_SITE, "Ring the window ropes"},
      "The River Warden hung Osier's bell, and wouldn't say why until I'd rung the small ones.",
      "The bell ropes are on the left, by the second raft. Put the bells in the order the window "
      "shows."}},
    {READ_WATERLIGHT,
     {1,
      {0, WATER_WALL, "Read the wall in the water's light"},
      "All three windows are lit. There are words on the east wall, but they're too worn to read "
      "with a plain lamp.",
      "The lamp is on the right, past the second raft. Bounce its light off the water."}},
    {HEARD_ORDER,
     {1,
      {0, PALACE_PIPE, "Listen at the brass pipe"},
      "They hung her low so the deep would hear her and sleep. So who wanted her moved in the "
      "first place?",
      "The big brass horn is on the right of the River Warden. Press A and listen twice."}},
    {HEARD_BREATHER,
     {1,
      {0, BREATH_GRATE, "Listen at the grating"},
      "The voice in the pipe said the same words, with the same cough, both times. Nobody was "
      "there.",
      "The round grating is on the left of the River Warden. Press A."}},
    {ASKED_MARCH,
     {1,
      {0, SEDGE, "Ask Sedge about the bell"},
      "Something enormous is asleep down there, and it's had a hard time of it. Osier's bell helps. But "
      "it's Osier's.",
      "Sedge is in her boat yard, up the last street in the March."}},
    {ASKED_OSIER,
     {1,
      {0, JORY, "Ask Jory about the bell"},
      "Sedge would miss it, and she'd still help carry it. Jory rode out of Osier in his socks. It "
      "was his bell first.",
      "Jory is by the old towpath, west of Brindlewick."}},
    {BELL_CHOSEN,
     {1,
      {0, RIVER_WARDEN, "Tell the River Warden"},
      "Both of them said the same thing. 'Whatever you choose, tell her we said hello.'",
      "Go back down the red steps and up to the end of the hall."}},
    {TOLD_JOSS,
     {1,
      {0, JOSS, "Tell Joss where his boat has been"},
      "It's settled. The River Warden is very pleased and has gone quiet, the way big people do.",
      "Joss is on the hill west of the Common Tree in Bellbough."}}};
static const Chapter finished[] = {
    {0,
     {0, -1, "Osier's bell   /   Home by the river"},
     "Osier's bell hangs by its own river again. In the March a little bell does the warning now. "
     "It's very proud of itself.",
     "Visit the old landing at Osier, or the River Warden. They like company."},
    {0,
     {0, -1, "Osier's name   /   Back in the stone"},
     "The bell stayed, and the deep sleeps easier for it. At the old landing somebody has cut the "
     "name back into the stone. Osier.",
     "Visit the old landing at Osier, or the River Warden. They like company."}};
const Chapter *choirChapter(const Save *p) {
    for (int i = 0; i < COUNT(walk); i++)
        if (!(p->choir & walk[i].done))
            return &walk[i].page;
    return finished + !!(p->choir & BELL_STAYS);
}
const Task *choirTask(const Save *p, int quest) {
    static const Task up = {0, CHOIR_OUT, "Back up the red steps"};
    static const Task west = {0, MARCH_OUT, "Back to Owlhold"};
    static const Task east = {0, MARCH_DOOR, "Through the east doors"};
    static const Task fort = {0, HOLD_DOOR, "East to Owlhold"};
    static const Task out = {0, HOLD_OUT, "Back to Bellbough"};
    static const Task steps = {0, CHOIR_STEPS, "Go down to Joss's boat"};
    const Task *next = &choirChapter(p)->task;
    bool mine = quest == Q_KEEPER && !completed(p, Q_KEEPER);
    int to = mine ? sites[next->site].area : -1;
    static const Task stairs = {0, CRYPT_OUT, "Back up to the choir"};
    if (p->area == CRYPT)
        return &stairs;
    if (p->area == CHOIR)
        return to == CHOIR ? next : &up;
    if (!mine || (p->area != OWLHOLD && !outside(p->area)))
        return NULL;
    if (to == p->area)
        return next;
    // Down through the fort for the March and the hall, and back the same way.
    bool below = to == CHOIR || to == MARCH;
    if (p->area == MARCH)
        return to == CHOIR ? &steps : &west;
    if (p->area == OWLHOLD)
        return below ? &east : &out;
    if (p->area == BELLBOUGH && below)
        return &fort;
    return roadTo(p->area, below ? BELLBOUGH : to);
}
const char *choirHint(const Game *g, int quest) {
    const Save *p = &g->p;
    if (p->area == CRYPT)
        return "The stairs are behind you, by the lamp. Nothing down here follows anyone over the "
               "brass line.";
    if (p->area == CHOIR && choirTask(p, quest)->site == CHOIR_OUT)
        return "The red steps are at the south end of the hall, past all three rafts.";
    return choirChapter(p)->hint;
}
static void sayAt(Game *g, int site, const char *line) {
    g->page = TALK;
    g->dialog = site;
    g->stories.mode = g->speaking = 0;
    snprintf(g->msg, sizeof g->msg, "%s", line);
}
static float waterLevel(int state, int i) {
    return i ? breathHeight(state, i - 1) : breathOutside(state);
}
static void openLock(Game *g, int board) {
    int state = breathBoards[board].start;
    g->page = WATER_DOORS;
    g->lock = (LockPanel){.board = board, .state = state};
    for (int i = 0; i < COUNT(g->lock.level); i++)
        g->lock.level[i] = waterLevel(state, i);
    g->notice = 0;
    g->sound = UI;
}
static void openRopes(Game *g) {
    g->page = WINDOW_ROPES;
    g->ropes = (RopePanel){.state = changeStart()};
    g->notice = 0;
    g->sound = UI;
}
static void openLight(Game *g) {
    int state = glimmerBoards[0].start;
    g->page = WATER_LIGHT;
    g->light = (LightPanel){.state = state, .lamp = state & 7, .level = state >> 3 & 3,
                            .tilt = state >> 5 & 3};
    g->notice = 0;
    g->sound = UI;
}
// Worn letters, three words to a turn. Together they are one sentence.
const char *const waterWords[GLIMMER_BOARDS][GLIMMER_WORDS] = {
    {"We hung", "her low", "so the deep"},
    {"would hear", "her sing", "and sleep."},
    {"We only", "kept her", "company."}};
void choirLight(Game *g, Cmd c) {
    static const int keys[GLIMMER_MOVES] = {LEFT, RIGHT, DOWN, UP, L, R};
    LightPanel *t = &g->light;
    const GlimmerBoard *b = glimmerBoards + t->round;
    unsigned h = c.hit;
    t->lamp += clamp((t->state & 7) - t->lamp, -.09f, .09f);
    t->level += clamp((t->state >> 3 & 3) - t->level, -.06f, .06f);
    t->tilt += clamp((t->state >> 5 & 3) - t->tilt, -.08f, .08f);
    if (t->flash)
        --t->flash;
    if (t->wait) {
        if (--t->wait)
            return;
        if (++t->round < GLIMMER_BOARDS) {
            t->state = glimmerBoards[t->round].start;
            t->moves = 0;
            t->help = false;
            return;
        }
        t->round = GLIMMER_BOARDS - 1;
        g->p.choir |= READ_WATERLIGHT;
        g->save = 1;
        sayAt(g, WATER_WALL,
              "'We hung her low so the deep would hear her sing and sleep. We only kept her "
              "company.' Below it are eleven names. The last is a very big thumbprint.");
        g->sound = GUEST_CALL;
        return;
    }
    if (h & B) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    if (h & Y) {
        t->help = !t->help;
        g->sound = UI;
        return;
    }
    if (h & X) {
        t->state = b->start;
        t->moves = 0;
        g->sound = RUSTLE;
        return;
    }
    for (int m = 0; m < GLIMMER_MOVES; m++) {
        if (!(h & keys[m]))
            continue;
        int next = glimmerMove(b, t->state, m);
        if (next == t->state) {
            g->sound = WOOD_LOW;
            return;
        }
        bool read = next >> 7 != t->state >> 7;
        t->state = next;
        g->sound = read ? CHIME : UI;
        if (read)
            t->flash = 40;
        if (++t->moves >= 24 && !g->opt.mode)
            t->help = true;
        if (glimmerRead(next)) {
            t->wait = 80;
            g->sound = TRUE_NOTE;
        }
        return;
    }
}
void choirDoors(Game *g, Cmd c) {
    static const char *const lines[BREATH_BOARDS] = {
        "The doors thump shut on a full breath. The raft bobs up and stops, exactly level.",
        "Two basins, two heights. The second raft slides across like a drawer.",
        "Three steps of still water. Far up the hall, something very large sits up to look."};
    LockPanel *t = &g->lock;
    const BreathBoard *b = breathBoards + t->board;
    unsigned h = c.hit;
    for (int i = 0; i < COUNT(t->level); i++)
        t->level[i] += clamp(waterLevel(t->state, i) - t->level[i], -.06f, .06f);
    if (h & B) {
        g->page = PLAY;
        g->sound = UI;
    } else if (h & Y) {
        t->help = !t->help;
        g->sound = UI;
    } else if (h & X) {
        openLock(g, t->board);
        g->sound = RUSTLE;
    } else if (h & (LEFT | RIGHT)) {
        t->door = (t->door + 3 + (h & RIGHT ? 1 : -1)) % 3;
        g->sound = UI;
    } else if (h & (A | DOWN)) {
        // A works the chosen door. Down waits for one step of the breath.
        t->state = breathMove(t->state, h & A ? t->door : 3);
        ++t->moves;
        g->sound = h & A ? WOOD_LOW : RUSTLE;
        // Story mode points at the next move after a good long try.
        if (!g->opt.mode && t->moves >= 24)
            t->help = true;
        if (breathSolved(b, t->state)) {
            g->p.choir |= FIRST_LOCK << t->board;
            g->save = 1;
            sayAt(g, LOW_LOCK + t->board, lines[t->board]);
            g->sound = CHIME;
        }
    }
}
void choirRopes(Game *g, Cmd c) {
    RopePanel *t = &g->ropes;
    const ChangeBoard *b = changeBoards + t->round;
    unsigned h = c.hit;
    if (t->swing)
        --t->swing;
    if (t->wait) {
        if (--t->wait)
            return;
        t->state = changeStart();
        t->rope = t->pulls = 0;
        t->help = false;
        if (++t->round < CHANGE_BOARDS)
            return;
        t->round = CHANGE_BOARDS - 1;
        g->p.choir |= RANG_WINDOWS;
        g->save = 1;
        sayAt(g, CHANGE_ROPES_SITE,
              "Five bells, three windows. The last one fills with light from underneath. Out in "
              "the water, something hums the tune back.");
        g->sound = DEEP_BELL;
        return;
    }
    if (h & B) {
        g->page = PLAY;
        g->sound = UI;
    } else if (h & Y) {
        t->help = !t->help;
        g->sound = UI;
    } else if (h & X) {
        t->state = changeStart();
        t->pulls = 0;
        g->sound = RUSTLE;
    } else if (h & (LEFT | RIGHT)) {
        t->rope = (t->rope + CHANGE_ROPES + (h & RIGHT ? 1 : -1)) % CHANGE_ROPES;
        g->sound = UI;
    } else if (h & A) {
        t->state = pullChange(b, t->state, t->rope);
        t->swing = 24;
        g->sound = CHIME;
        if (++t->pulls >= 16 && !g->opt.mode)
            t->help = true;
        if (changeRung(b, t->state)) {
            t->wait = 70;
            g->sound = TRUE_NOTE;
        }
    }
}
static const char *learn(Game *g, unsigned fact, int sound, const char *line) {
    g->p.choir |= fact;
    g->sound = sound;
    leadQuest(g, Q_KEEPER);
    g->save = 1;
    return line;
}
const char *ferryWord(Game *g) {
    Save *p = &g->p;
    if (!(p->march & CARRIED_WORD))
        return NULL;
    if (!(p->choir & PAID_FARE)) {
        p->knock |= MET_JOSS;
        return learn(g, PAID_FARE, GUEST_CALL,
                     "Three dry steps, a bell and a blue cup? That's the best fare I've had in "
                     "years. Get in! I'll have the boat at the red steps before you will.");
    }
    if ((p->choir & BELL_CHOSEN) && !(p->choir & TOLD_JOSS)) {
        gainExperience(p, 90);
        p->choir |= TOLD_JOSS;
        earnedOutfit(g, FERRY_COAT);
        return learn(g, TOLD_JOSS, TRUE_NOTE,
                     p->choir & BELL_HOME
                         ? "My gran got married down there. And you saw my giant! Carried the bell all "
                           "the way home? I'll row down and keep them company. Take my spare coat."
                         : "My gran got married down there. And you saw my giant! The bell stayed in the "
                           "choir? I'd like to get married there too. Take my spare coat.");
    }
    if (p->choir & TOLD_JOSS)
        return p->choir & BELL_HOME
                   ? "I ferry on Thursdays now. The Warden holds the rope and hums the tune of "
                     "Osier's bell. I hum too. It helps with the rowing."
                   : "I ferry on Thursdays now. The Warden holds the rope. You can feel the bell "
                     "sing right up it, all the way into your hands.";
    return "Boat's at the bottom of the red steps. Mind the third one. It wobbles. I meant to fix "
           "that.";
}
const char *bellWord(Game *g, int site) {
    Save *p = &g->p;
    if (!(p->choir & HEARD_BREATHER) || (p->choir & BELL_CHOSEN))
        return NULL;
    if (site == SEDGE && !(p->choir & ASKED_MARCH))
        return learn(g, ASKED_MARCH, GUEST_CALL,
                     "It was never ours. We only got used to it. If it goes, I'll carry a corner. "
                     "If it stays, I'll keep the glue shut. Say hello to her from me.");
    if (site == JORY && !(p->choir & ASKED_OSIER))
        return learn(g, ASKED_OSIER, GUEST_CALL,
                     "I used to nap under that bell. If something down there sleeps better for it, "
                     "well, so did I. Whatever you choose, tell her we said hello.");
    return NULL;
}
static const char *askWarden(Game *g) {
    unsigned k = g->p.choir;
    if (!(k & MET_WARDEN))
        return learn(g, MET_WARDEN, DEEP_BELL,
                     "Oh! A visitor. Mind the step. I'm the River Warden. I hung the bell. I'd "
                     "shake hands, but I'm holding a cup. Ring the small ones and I'll explain.");
    if (!(k & RANG_WINDOWS))
        return "The ropes are on your right as you go back. Five bells. They like to be asked "
               "nicely, and in order.";
    if (!(k & READ_WATERLIGHT))
        return "Beautifully rung. The people who helped me hang her wrote it all down on that "
               "wall. The letters are tired. Use the water. It's good at reading.";
    if (!(k & HEARD_ORDER))
        return "They hauled her here to call something. I only let her sing it to sleep. If you "
               "want to know who gave the order, that pipe still talks. I stuff a sock in it.";
    if (!(k & HEARD_BREATHER))
        return "Same words, same cough. For years I thought he was just very stubborn. Now put your "
               "ear to the grating. Gently. That one is real.";
    if ((k & (ASKED_MARCH | ASKED_OSIER)) != (ASKED_MARCH | ASKED_OSIER))
        return "She helps it sleep. But she isn't mine, and she isn't the March's. Ask someone who "
               "lives above her, and someone who was born beside her. Then come and tell me.";
    if (!(k & BELL_CHOSEN)) {
        g->page = BELL_CHOICE;
        g->ropes.rope = 0;
        g->notice = 0;
        g->sound = UI;
        return NULL;
    }
    if (g->p.table & RANG_HOME && g->p.sunrises & 1)
        return "So nobody was giving the orders. It was only a cough, going round. I've got my sock back. "
               "I'm wearing it. It's a bit stretched, but so am I.";
    return k & BELL_HOME
               ? "It's quiet without her. A good quiet. I hum her tune to the grating at bedtime. "
                 "Something hums back."
               : "She sang last night and the water hardly moved. I had a second cup. I never have "
                 "a second cup.";
}
static const char *listenPipe(Game *g) {
    if (g->p.choir & HEARD_ORDER && g->p.table & KING_UP)
        return "You listen. No order, and no cough. Only somebody a long way off, asking who'd like the last bun.";
    if (g->p.choir & HEARD_ORDER)
        return "'Bring me the bell. Leave no witnesses.' A small cough. You wait. 'Bring me the "
               "bell. Leave no witnesses.' A small cough. You put the sock back.";
    return learn(g, HEARD_ORDER, TONE_LOW,
                 "A tired, kind voice. 'Bring me the bell. Leave no witnesses.' A cough. Then the "
                 "same words, and the same cough. Nobody is talking. It's a very old echo.");
}
static const char *hearBreath(Game *g) {
    if (g->p.choir & HEARD_BREATHER)
        return "In. The water sinks. Out. The water climbs. You find you're breathing along with "
               "it. For a moment it goes a little slower.";
    if (g->p.ember & PULLED_SPLINTER)
        return learn(g, HEARD_BREATHER, DEEP_BELL,
                     "In. The water sinks. Out. The water climbs. It isn't the sea. You know that breath. "
                     "It's the mountain! And there's no catch at the end of it any more.");
    return learn(g, HEARD_BREATHER, DEEP_BELL,
                 "In. The water sinks. Out. The water climbs. It isn't the sea. Something enormous "
                 "is asleep down there, and every so often it winces.");
}
void bellChoice(Game *g, Cmd c) {
    unsigned h = c.hit;
    if (h & B) {
        g->page = PLAY;
        g->sound = UI;
    } else if (h & (UP | DOWN | LEFT | RIGHT)) {
        g->ropes.rope ^= 1;
        g->sound = UI;
    } else if (h & A) {
        bool home = !g->ropes.rope;
        const char *line = learn(
            g, home ? BELL_HOME : BELL_STAYS, DEEP_BELL,
            home ? "Then she goes home. I'll carry her myself. I'll walk on the bottom, so nobody "
                   "is startled. And I've a little bell here that has always wanted a job."
                 : "Then she stays, and they get their name back. I've the stone cutter's own chisel. "
                   "I've been keeping it dry. Osier. Five letters. I've been practising.");
        sayAt(g, RIVER_WARDEN, line);
    }
}
int oarSide(int turn) {
    static const signed char side[OAR_TURNS] = {-1, 1, 0, 1, -1, 0, 1};
    return side[turn % OAR_TURNS];
}
static void openBout(Game *g) {
    g->oars = (OarBout){0};
    g->page = OAR_BOUT;
    g->notice = 0;
    g->p.x = 0;
    g->p.z = 10.4f;
    g->p.yaw = 0;
    g->pitch = .02f;
    g->sound = RUSTLE;
}
void oarBout(Game *g, Cmd c) {
    OarBout *t = &g->oars;
    unsigned h = c.hit;
    int side = oarSide(t->turn);
    if (h & B) {
        g->page = PLAY;
        g->sound = UI;
        return;
    }
    if (t->land) {
        if (--t->land)
            return;
        t->clock = 0;
        t->swing = 0;
        t->guard = 0;
        if (!t->blocked || ++t->turn < OAR_TURNS)
            return;
        t->turn = OAR_TURNS - 1;
        bool first = !(g->p.choir & SPARRED);
        g->p.choir |= SPARRED;
        g->save |= first;
        sayAt(g, RIVER_WARDEN,
              first ? "Seven! You're very quick. I've not had a bout since the bridge at Osier was "
                      "new. Thank you. Now sit down. Cups are for winners, and we both won."
                    : "Seven again! I nearly spilled my tea. Nearly. Same time next tide?");
        g->sound = TRUE_NOTE;
        return;
    }
    // The gentlest mode holds the oar up until the traveler has chosen.
    if (g->opt.mode || t->clock < OAR_LIFT)
        ++t->clock;
    t->swing = clamp(t->clock / (float)OAR_LIFT, 0, 1);
    unsigned key = side < 0 ? LEFT : side > 0 ? RIGHT : UP, any = h & (LEFT | RIGHT | UP | DOWN);
    if (!any && t->clock < OAR_TIME)
        return;
    t->blocked = any == key;
    t->guard = any & LEFT ? -1 : any & RIGHT ? 1 : 0;
    t->land = OAR_LAND;
    t->missed += !t->blocked;
    g->sound = t->blocked ? (side ? WOOD_LOW : WOOD_HIGH) : RUSTLE;
}
const char *choirVisit(Game *g, int site) {
    Save *p = &g->p;
    if (site == OAR_RACK) {
        openBout(g);
        return NULL;
    }
    if (site >= LOW_LOCK && site <= HIGH_LOCK) {
        int board = site - LOW_LOCK;
        if (p->choir & (FIRST_LOCK << board))
            return "The doors are shut tight and the raft sits level with the stone. Somebody has "
                   "left a cushion on it.";
        openLock(g, board);
        return NULL;
    }
    if (site == RIVER_WARDEN)
        return askWarden(g);
    if (site == PALACE_PIPE)
        return listenPipe(g);
    if (site == BREATH_GRATE)
        return hearBreath(g);
    if (site == CHANGE_ROPES_SITE) {
        if (p->choir & RANG_WINDOWS)
            return "Five ropes, nicely coiled. The three windows are all lit now. Colored fish "
                   "swim slowly over the floor.";
        openRopes(g);
        return NULL;
    }
    if (site == WATER_WALL) {
        if (p->choir & READ_WATERLIGHT)
            return "'We hung her low so the deep would hear her sing and sleep. We only kept her company.' "
                   "Eleven names and a thumbprint. The letters are as deep as your thumb.";
        openLight(g);
        return NULL;
    }
    if (site != CHOIR_STEPS && site != CHOIR_OUT)
        return NULL;
    int pin = visitingSite(g) >= 0 || guidedTravel(g) ? g->pin : 0;
    bool first = site == CHOIR_STEPS && !(p->choir & ENTERED_CHOIR);
    if (site == CHOIR_STEPS) {
        p->choir |= ENTERED_CHOIR;
        vaultArrival(g, CHOIR_OUT, 0, 1);
    } else
        vaultArrival(g, CHOIR_STEPS, -1, 0);
    g->pin = pin;
    g->pitch = .04f;
    note(g, places[p->area].name);
    if (first) {
        leadQuest(g, Q_KEEPER);
        g->save = 1;
    }
    return NULL;
}
