#include "game.h"
#include "earnings.h"

int piecesFound(const Save *p) {
    int n = 0;
    for (unsigned bit = PIECE_RIVER; bit <= PIECE_HAMMER; bit <<= 1)
        n += (p->coast & bit) != 0;
    return n;
}
bool validCoast(const Save *p) {
    static const unsigned after[][2] = {
        {COAST_BITS & ~ENTERED_COAST, ENTERED_COAST},
        {ALL_PIECES, MET_MARRAM},
        {PIECE_LAMP, ENTERED_CAVES},
        {WINDOW_WHOLE, ALL_PIECES | SAW_OBSERVATORY},
        {TURNED_SUN, WINDOW_WHOLE},
        {SAW_PICTURE, TURNED_SUN},
        {TOLD_MARRAM, SAW_PICTURE},
        {READ_LOOK, ENTERED_CAVES},
        {ENTERED_LOOK, READ_LOOK},
        {SAW_BOTTLER | SAW_GLIMMER | SAW_LOOKING | SHELL_HOARD | FRAME_HOARD, ENTERED_LOOK},
        {BEAT_BOTTLER, SAW_BOTTLER},
        {BEAT_GLIMMER, SAW_GLIMMER},
        {BEAT_LOOKING, SAW_LOOKING},
        {HAND_MIRROR, BEAT_LOOKING},
    };
    unsigned k = p->coast;
    if (k & ~(unsigned)COAST_BITS)
        return false;
    bool there = p->area >= GLASS_COAST && p->area <= LOOKING_ROOMS;
    if (!k)
        return !there && (p->tracked != Q_COAST || hasLead(p, Q_COAST));
    if (!(p->deep & SANG_LOW))
        return false; // There wasn't a gap until it turned over.
    for (int i = 0; i < COUNT(after); i++)
        if ((k & after[i][0]) && (k & after[i][1]) != after[i][1])
            return false;
    // The caves are only open while the tide is out, and nobody inside can turn it.
    if ((p->area == TIDE_CAVES || p->area == LOOKING_ROOMS) && !(k & SEA_OUT))
        return false;
    if (p->area == GLASS_COAST && seaStops(p, p->x, p->z, 0))
        return false;
    return p->area == TIDE_CAVES      ? (k & ENTERED_CAVES) != 0
           : p->area == OBSERVATORY   ? (k & SAW_OBSERVATORY) != 0
           : p->area == LOOKING_ROOMS ? (k & ENTERED_LOOK) != 0
                                      : true;
}
bool coastOpen(const Save *p, int site) {
    unsigned k = p->coast;
    switch (site) {
    case ROCK_POOL:
    case CAVE_MOUTH:
        return k & SEA_OUT;
    case SAFE_NET:
        return !(k & SEA_OUT);
    case GULL_NEST:
        return k & MET_MARRAM;
    case OLD_PICTURE:
        return k & TURNED_SUN;
    case LAST_MIRROR:
        return k & BEAT_LOOKING;
    default:
        return true;
    }
}

static const Task stepOut = {0, SEA_CRACK, "Through the new gap"};
static const Chapter begin = {1, {0, SEA_CRACK, "Through the new gap"},
                              "When the sleeper rolled over it left a gap in the Pillow. There's daylight up there, and gulls.",
                              "The gap is on the right-hand side of the Pillow, past Eider."};
static const Chapter hello = {1, {0, MARRAM, "Say hello to the glass worker"},
                              "A whole beach made of broken glass, and every bit worn smooth. Somebody is picking it up.",
                              "Marram's hut is on the left as you come out, by the kiln."};
static const Chapter pool = {1, {0, ROCK_POOL, "Look in the rock pool"},
                             "The palace had a window here with five colors in it. The sea has the pieces. The blue one is in a rock pool.",
                             "The rock pool is out on the flats, to the right. The tide has to be out."};
static const Chapter cave = {1, {0, CAVE_LAMP, "Find the yellow glass"},
                             "Marram says the yellow piece went into the caves on a big wave and never came out.",
                             "The cave is in the left-hand cliff, out on the flats. Wait for the blowholes to stop, then walk past."};
static const Chapter gull = {1, {0, GULL_NEST, "Sit with the gull"},
                             "There's a gull on the dune with something white and shiny under her. She isn't moving for anybody.",
                             "Walk up to the gull on the right-hand dune, then stand still for a little while. That's all."};
static const Chapter net = {1, {0, SAFE_NET, "Look in the net"},
                            "The red piece only ever comes in on the tide. Marram keeps a net out for it.",
                            "The net is at the end of the beach, on the right. The tide has to be in."};
static const Chapter green = {1, {0, MARRAM, "Ask Marram for the green"},
                              "Four pieces! The green one broke too small to mend. Marram says glass can always be made again.",
                              "Marram's hut is on the left as you come out of the gap."};
static const Chapter carry = {1, {0, STAR_WINDOW, "Mend the round window"},
                              "I've got all five. The window they came from is in the old observatory, out on the island.",
                              "The tide has to be in for the raft. The observatory is on the island, and the window is at the far end."};
static const Chapter sun = {1, {0, SUN_STAND, "Turn the mirrors"},
                            "The window's in one piece again, but it's dark behind it. The old mirrors are pointing every which way.",
                            "Press A at a mirror to turn it a notch. Send the sunbeam from one mirror to the next, then to the window."};
static const Chapter look = {1, {0, OLD_PICTURE, "Look at the picture"},
                             "The sun came through all five colors at once, and there's a picture on the wall!",
                             "The picture is on the right-hand wall of the observatory."};
static const Chapter tell = {1, {0, MARRAM, "Tell Marram about the chair"},
                             "Five neighbors, five chairs, and a small one with nobody in it. It was never a throne.",
                             "Take the raft back while the tide's in. Marram is by the kiln."};
static const Chapter finished = {
    0,
    {0, -1, "The glass coast   /   Mended"},
    "The sixth chair was for whoever lives here next year. They left it empty on purpose, and nobody minded a bit.",
    "On a clear day you can see King's Rest across the water. The big raft goes there when the tide's in."};
const Chapter *coastChapter(const Save *p) {
    unsigned k = p->coast;
    if (!(k & ENTERED_COAST))
        return &begin;
    if (!(k & MET_MARRAM))
        return &hello;
    if (k & TOLD_MARRAM)
        return &finished;
    if (k & SAW_PICTURE)
        return &tell;
    if (k & TURNED_SUN)
        return &look;
    if (k & WINDOW_WHOLE)
        return &sun;
    if ((k & ALL_PIECES) == ALL_PIECES)
        return &carry;
    // Whatever the tide has uncovered comes first, so nobody walks to and fro.
    bool out = k & SEA_OUT;
    const Chapter *low = !(k & PIECE_RIVER) ? &pool : !(k & PIECE_LAMP) ? &cave : NULL;
    const Chapter *high = !(k & PIECE_HAMMER) ? &net : NULL;
    if (out && low)
        return low;
    if (!out && high)
        return high;
    if (!(k & PIECE_WING))
        return &gull;
    return low ? low : high ? high : &green;
}
// Low, high, or don't mind.
static int tideFor(int site) {
    return site == ROCK_POOL || site == CAVE_MOUTH                      ? 1
           : site == SAFE_NET || site == RAFT_OUT || site == RAFT_HOME || site == CITY_RAFT ? -1
                                                                       : 0;
}
// Whatever the errand, the raft comes first, and before the raft, the tide.
const Task *overWater(const Save *p, const Task *next) {
    static const Task drain = {0, BEACH_SHELL, "Blow the shell   /   Tide out"};
    static const Task fill = {0, BEACH_SHELL, "Blow the shell   /   Tide in"};
    static const Task fillHere = {0, ISLE_SHELL, "Blow the shell   /   Tide in"};
    static const Task ferry = {0, RAFT_OUT, "Take the raft"};
    static const Task back = {0, RAFT_HOME, "Take the raft back"};
    if (p->area != GLASS_COAST)
        return next;
    int site = next->site;
    bool out = p->coast & SEA_OUT, isle = p->z > CHANNEL_Z;
    bool there = site == RAFT_HOME || site == ISLE_SHELL || site == STAR_DOOR || site == LONG_VIEW;
    if (isle != there)
        next = isle ? &back : &ferry;
    int want = tideFor(next->site);
    if (want < 0 && out)
        return isle ? &fillHere : &fill;
    return want > 0 && !out ? &drain : next;
}
const Task *coastTask(const Save *p, int quest) {
    static const Task lookOut = {0, LOOK_OUT, "Back to the caves"};
    static const Task caveOut = {0, CAVE_OUT, "Out to the flats"};
    static const Task starOut = {0, STAR_OUT, "Out to the island"};
    static const Task starDoor = {0, STAR_DOOR, "The old observatory"};
    static const Task mouth = {0, CAVE_MOUTH, "Into the tide caves"};
    static const Task gap = {0, COAST_OUT, "Back through the gap"};
    static const Task curtain = {0, PILLOW_DOOR, "Through the quiet curtain"};
    const Task *next = &coastChapter(p)->task;
    bool mine = quest == Q_COAST && !completed(p, Q_COAST);
    int to = mine ? sites[next->site].area : -1;
    if (p->area == LOOKING_ROOMS)
        return &lookOut;
    if (p->area == TIDE_CAVES)
        return to == TIDE_CAVES ? next : &caveOut;
    if (p->area == OBSERVATORY)
        return to == OBSERVATORY ? next : &starOut;
    if (p->area == GLASS_COAST)
        return overWater(p, to == OBSERVATORY ? &starDoor : to == TIDE_CAVES ? &mouth : to == GLASS_COAST ? next : &gap);
    if (!mine)
        return NULL;
    if (!(p->deep & SANG_LOW))
        return deepTask(p, Q_DEEP);
    if (p->area == PILLOW)
        return &stepOut;
    if (p->area == UNDERDEEP)
        return &curtain;
    if (p->area == UNLIT_ROOMS)
        return deepTask(p, Q_DEEP);
    return roadTo(p->area, UNDERDEEP);
}
const char *coastHint(const Game *g, int quest) {
    const Save *p = &g->p;
    if (p->area == LOOKING_ROOMS)
        return p->coast & BEAT_LOOKING
                   ? "It's quite happy now. The way out is at the south end."
                   : "They all stop to look at themselves after a swing. That's when to tap them. Going home is allowed.";
    const Task *t = coastTask(p, quest);
    int site = t ? t->site : -1;
    return site == BEACH_SHELL   ? "The big shell is in the middle of the beach, by the water. Blow it and the sea changes its mind."
           : site == ISLE_SHELL  ? "There's another big shell on the island, by the landing."
           : site == RAFT_OUT    ? "The raft is at the end of the beach, on the right. It floats when the tide's in."
           : site == RAFT_HOME   ? "The raft is on the south side of the island."
           : site == CAVE_MOUTH  ? "The cave is in the left-hand cliff, out on the flats."
           : site == CAVE_OUT    ? "The way out is at the south end. Mind the blowholes."
           : site == STAR_DOOR   ? "The observatory door is in the middle of the island."
           : site == STAR_OUT    ? "The door is at the south end."
           : site == COAST_OUT   ? "The gap back to the Pillow is at the south end of the beach."
           : site == PILLOW_DOOR ? "The curtain is at the north end of Hushwater, past the lake."
           : p->deep & SANG_LOW  ? coastChapter(p)->hint
                                 : deepHint(g, Q_DEEP);
}

static const char *learn(Game *g, unsigned fact, int sound, const char *line) {
    g->p.coast |= fact;
    g->sound = sound;
    leadQuest(g, Q_COAST);
    g->save = 1;
    return line;
}
static const char *piece(Game *g, unsigned bit, const char *line) {
    learn(g, bit, CHIME, line);
    if (piecesFound(&g->p) == 5)
        g->sound = TRUE_NOTE;
    return line;
}
static const char *askMarram(Game *g) {
    Save *p = &g->p;
    unsigned k = p->coast;
    if (!(k & MET_MARRAM))
        return learn(g, MET_MARRAM, GUEST_CALL,
                     "Mind your toes! No, it's all right, it's all gone smooth. I'm Marram. I'm mending a window. I've been at it nineteen years.");
    int found = piecesFound(p);
    if (found < 4)
        return p->sunrises & 1
                   ? "Five colors. Blue's in a rock pool, white's under a gull, yellow's in the caves and red comes in with the tide. Blow the big shell."
                   : "The shell? You blow it, the sea turns round. I don't know why. I did ask it once. It just went 'shhh'.";
    if (!(k & PIECE_GLASS))
        return piece(g, PIECE_GLASS,
                     "Four! Right. The green one went to crumbs, so we make a new one. Blow. Not that hard! There. Is it wonky? Good. Now it's yours as well.");
    if (!(k & WINDOW_WHOLE))
        return "The round window is on the island, in the observatory. I get wobbly on rafts, so you'll have to do it. Tide in, for the raft.";
    if (!(k & SAW_PICTURE))
        return "You put them in? All five? What does it look like? No, don't tell me. Get the sun through it, and THEN tell me.";
    if (!(k & TOLD_MARRAM)) {
        gainExperience(p, 100);
        p->coast |= TOLD_MARRAM;
        earnedOutfit(g, BEACH_COAT);
        return learn(g, TOLD_MARRAM, TRUE_NOTE,
                     "A little chair, and it's EMPTY? On purpose? Oh, I need to sit down. Not in that one. Here, have my good coat, and the wonky green pane.");
    }
    const char *lamp = lampWords(g, MARRAM);
    if (lamp)
        return lamp;
    const char *news = homeWords(p, MARRAM);
    if (news)
        return news;
    if (k & BEAT_LOOKING)
        return "You told a mirror it looked nice? And nobody ever had? Well, now I feel bad about all the mirrors.";
    return p->sunrises & 1 ? "I keep a chair by the kiln now. A small one. Nobody's sat in it yet. That's how I know it's working."
                           : "Nineteen years on one window. Tomorrow I'm going to start on the frame. No hurry. I've got a flask.";
}
// Hushwater's one loud person. He moved out so as not to wake anybody.
static const char *askBoom(Game *g) {
    Save *p = &g->p;
    if (!(p->coast & MET_BOOM)) {
        p->coast |= MET_BOOM;
        g->save = 1;
        g->sound = GUEST_CALL;
        return "GOOD MORNING! I'm Boom! Uncle Boom! I'm from Hushwater! I know! That's why I LIVE OUT HERE! That's my raft! It floats when the tide's in!";
    }
    if (p->table & RANG_HOME && p->sunrises & 1)
        return "I TOOK THE RAFT ROUND TO KING'S REST! I shouted GOOD MORNING! And it WAS! They've asked me to do it every day!";
    if (p->coast & SAW_PICTURE)
        return "A LITTLE CHAIR! I had to go and sit on a rock! I'm not crying! It's SPRAY!";
    return p->sunrises & 1 ? "I wrote to Nod about you! I used the BIG pencil! Nod wrote back 'shh', which is what Nod puts for love!"
                           : "I tried whispering once! A boat came in to see what was wrong!";
}

// The shell stays dry at high tide. Someone reaching it from behind may not.
static const char *blow(Game *g, int site) {
    Save *p = &g->p;
    if (!(p->coast & MET_MARRAM))
        return "A shell as big as a wheelbarrow, on a post. Somebody has written BLOW HERE on it, and then, smaller, ASK MARRAM FIRST.";
    if ((p->coast & SEA_OUT) && seaAt(p->x, p->z, 0, false)) {
        note(g, "Step onto the beach before calling the sea in");
        return NULL;
    }
    p->coast ^= SEA_OUT;
    g->save = 1;
    g->sound = DEEP_BELL;
    g->tideTurn = TIDE_TURN;
    if (site == ISLE_SHELL && (p->coast & SEA_OUT))
        note(g, "Hoooom!   /   The tide goes out, and the raft sits down");
    else
        note(g, p->coast & SEA_OUT ? "Hoooom!   /   The tide goes out" : "Hoooom!   /   The tide comes in");
    return NULL;
}
static void arrive(Game *g, int door, int dx, int dz) {
    int pin = visitingSite(g) >= 0 || guidedTravel(g) ? g->pin : 0;
    vaultArrival(g, door, dx, dz);
    wakeLooking(g);
    g->gullWait = 0;
    g->pin = pin;
    g->pitch = .05f;
    note(g, places[g->p.area].name);
}
static const char *raft(Game *g, bool home) {
    if (g->p.coast & SEA_OUT)
        return home ? "The raft is sitting on the sand, looking patient. Blow the shell and it'll float."
                    : "The raft is sitting on the sand, looking patient. It wants the tide in.";
    if (!(g->p.coast & MET_MARRAM))
        return "A raft made of doors. There's a hut just along the beach. It's nice to ask first.";
    arrive(g, home ? RAFT_OUT : RAFT_HOME, home ? -1 : 0, home ? 0 : 1);
    g->sound = RUSTLE;
    note(g, home ? "Bump   /   The beach" : "Bump   /   The island");
    return NULL;
}
static const char *hoard(Game *g, unsigned fact, int coins, int item, int count, const char *line, const char *empty) {
    Save *p = &g->p, next = *p;
    if (p->coast & fact)
        return empty;
    if (!changeStock(&next, item, count))
        return "There's something good in here, but your bag is full. It'll keep.";
    next.coast |= fact;
    next.gold = next.gold + coins > 9999 ? 9999 : next.gold + coins;
    *p = next;
    g->save = 1;
    g->sound = CHIME;
    return line;
}
static const char *remember(Game *g, unsigned fact, const char *line) {
    if (!(g->p.coast & fact)) {
        g->p.coast |= fact;
        g->save = 1;
    }
    g->sound = TONE_LOW;
    return line;
}
static const char *turnMirror(Game *g, int i) {
    unsigned k = g->p.coast;
    if (!(k & WINDOW_WHOLE))
        return "A round mirror on a stand. It turns, one click at a time. There's nothing to point it at yet.";
    if (k & TURNED_SUN)
        return "It's just right where it is. You keep your hands in your pockets.";
    SunPanel *t = &g->sunlight;
    t->turn[i] = (t->turn[i] + 1) % NOTCHES;
    g->sound = t->turn[i] == sunNotch(i) ? CHIME : WOOD_LOW;
    if (!sunHome(t->turn))
        return NULL;
    learn(g, TURNED_SUN, TRUE_NOTE, "");
    note(g, "Five colors on the wall!   /   It's a picture");
    return NULL;
}
const char *coastVisit(Game *g, int site) {
    Save *p = &g->p;
    unsigned k = p->coast;
    switch (site) {
    case SEA_CRACK: // It's a scramble, but somebody has left a rope.
        p->coast |= ENTERED_COAST;
        g->save |= !(k & ENTERED_COAST);
        if (!completed(p, Q_COAST))
            leadQuest(g, Q_COAST);
        arrive(g, COAST_OUT, 0, 1);
        return NULL;
    case COAST_OUT:
        arrive(g, SEA_CRACK, -1, 0);
        return NULL;
    case MARRAM:
        return askMarram(g);
    case BOOM:
        return askBoom(g);
    case BEACH_SHELL:
    case ISLE_SHELL:
        return blow(g, site);
    case KILN:
        p->hp = 100;
        g->mana = g->energy = 100;
        g->sound = RUSTLE;
        return "You sit by the kiln until your nose is warm. Marram's flask has soup in it. Health, stamina and mana restored.";
    case ROCK_POOL:
        if (!(k & MET_MARRAM))
            return "Something blue is winking at the bottom of the pool. A crab is guarding it. There's somebody on the beach you could ask.";
        if (!(k & PIECE_RIVER))
            return piece(g, PIECE_RIVER, "You put your hand in, slowly. The crab shakes it. Then it lets you have the blue glass. It has a little river cut into it.");
        return "The crab waves. You wave. This could go on for some time.";
    case GULL_NEST:
        if (k & PIECE_WING)
            return "She has one egg, and she's put it where the glass was. She lets you look. Then she stops letting you look.";
        return "She gives you a long, sideways look. You could stay here a bit, and not do anything at all.";
    case SAFE_NET:
        if (!(k & MET_MARRAM))
            return "A fishing net with a label. PLEASE LEAVE THE RED ONE. It's Marram's, from the hut along the beach.";
        if (!(k & PIECE_HAMMER))
            return piece(g, PIECE_HAMMER, "One boot, one very surprised fish, and one red piece of glass with a hammer cut into it! You put the fish back. And the boot.");
        return "The boot's back. You're starting to think it likes it here.";
    case TIDE_MARKS:
        return remember(g, READ_TIDEMARKS,
                        "Lines on a post, with names. 'The palace took too much light and the sea jumped. Up to HERE. Everybody got out. The window didn't.'");
    case RAFT_OUT:
        return raft(g, false);
    case RAFT_HOME:
        return raft(g, true);
    case CAVE_MOUTH:
        p->coast |= ENTERED_CAVES;
        g->save |= !(k & ENTERED_CAVES);
        arrive(g, CAVE_OUT, 0, 1);
        return NULL;
    case CAVE_OUT:
        arrive(g, CAVE_MOUTH, 1, 0);
        return NULL;
    case CAVE_LAMP:
        if (!(k & MET_MARRAM))
            return "Something yellow is stuck between two rocks. It isn't yours. It might belong to whoever is on the beach.";
        if (!(k & PIECE_LAMP))
            return piece(g, PIECE_LAMP, "Yellow, and warm, as if somebody had only just put it down. It has a little lamp cut into it. A shrimp wanted it to read by.");
        return "The shrimp has found a bit of ordinary glass. It holds it up and squints. It'll do.";
    case STAR_DOOR:
        p->coast |= SAW_OBSERVATORY;
        g->save |= !(k & SAW_OBSERVATORY);
        arrive(g, STAR_OUT, 0, 1);
        return NULL;
    case STAR_OUT:
        arrive(g, STAR_DOOR, 0, -1);
        return NULL;
    case STAR_WINDOW:
        if (k & WINDOW_WHOLE)
            return k & TURNED_SUN ? "River, wing, lamp and hammer, and a wonky green one in the middle. It's better than new."
                                  : "All five pieces, back where they live. It needs the sun behind it.";
        if ((k & ALL_PIECES) != ALL_PIECES)
            return "A round window frame with five empty shapes in it, like a face with all its teeth out.";
        return learn(g, WINDOW_WHOLE, TRUE_NOTE,
                     "Click. Click. Click. Click. And the wonky green one, which only goes in when you wiggle it. Now, where's that sun coming from?");
    case SUN_STAND:
    case SUN_STAND + 1:
    case SUN_STAND + 2:
        return turnMirror(g, site - SUN_STAND);
    case OLD_PICTURE:
        if (!(k & SAW_PICTURE))
            return learn(g, SAW_PICTURE, DEEP_BELL,
                         "Five neighbors at a table. Five chairs. And a sixth, much too small for any of them, with nobody in it. 'For whoever is here next year.'");
        return "They've all pulled their chairs in a bit, to make room. The pie is still steaming.";
    case LONG_VIEW:
        if (p->table & RANG_HOME)
            return "A big brass telescope. King's Rest is shining, right down to the quay. Somebody very small is on the steps, waving a bun.";
        return remember(g, SAW_KINGS_REST,
                        "A big brass telescope. Far over the water there's a city on a hill, King's Rest. Even at noon it has a round shadow sitting on it.");
    case LOOK_GATE:
        if (!(k & READ_LOOK)) {
            p->coast |= READ_LOOK;
            g->save = 1;
            g->sound = TONE_LOW;
            return "DANGER. The palace kept its mirrors down here. They've had nobody to look at. You never need to go in. The lamp by the door is safe.";
        }
        p->coast |= ENTERED_LOOK;
        g->save |= !(k & ENTERED_LOOK);
        arrive(g, LOOK_OUT, 0, 1);
        note(g, "The Looking Rooms   /   Danger past the gold line");
        return NULL;
    case LOOK_OUT:
        arrive(g, LOOK_GATE, -1, 0);
        return NULL;
    case LOOK_LAMP:
        p->hp = 100;
        g->mana = g->energy = 100;
        g->sound = RUSTLE;
        return "A lamp in a jam jar, and a cushion. The mirrors can't see you here. Health, stamina and mana restored.";
    case SHELL_CHEST:
        return hoard(g, SHELL_HOARD, 40, SKY_GLASS, 2,
                     "A box covered in shells, by somebody who had a lot of shells. 40 coins, and two bits of sky glass.",
                     "Just the shells now. There are a hundred and six. You counted.");
    case FRAME_CHEST:
        return hoard(g, FRAME_HOARD, 50, NECTAR, 1,
                     "A picture frame with a cupboard behind it! 50 coins, a bottle of cordial and a list called THINGS I LOOK LIKE. Number one is 'a hat'.",
                     "An empty frame. You stand behind it and make a face. It's a good likeness.");
    case LAST_MIRROR:
        if (k & HAND_MIRROR)
            return "You tell it that it's looking well. It goes a bit pink round the edges.";
        p->coast |= HAND_MIRROR;
        g->save = 1;
        g->sound = TRUE_NOTE;
        return "It gives you a little hand mirror. Raise your shield just in time and it sends back a bit more than it got.";
    default:
        return NULL;
    }
}

// The looking rooms. Mirrors that nobody has looked into for a very long time.
bool lookFoe(int n) {
    return n >= LOOK_FOES && n < LOOK_END;
}
void wakeLooking(Game *g) {
    for (int n = LOOK_FOES; n < LOOK_END; n++) {
        const Encounter *e = encounters + n;
        bool gone = g->p.area != LOOKING_ROOMS || (n == LOOKING_FOE && (g->p.coast & BEAT_LOOKING));
        g->enemy[n] = (Enemy){.x = e->x, .z = e->z, .hp = gone ? 0 : e->hp, .yaw = PI, .state = PATROL};
    }
}
// After every swing they stop to see how it looked. That's the moment.
bool admiring(const Game *g, int n) {
    const Enemy *e = g->enemy + n;
    return !e->wind && !e->drive && (e->stun || e->stagger || e->state == RECOVER);
}
int lookBlow(Game *g, int n, int amount) {
    int kind = encounters[n].kind;
    if (behindLine(g, n)) {
        if (!g->notice)
            note(g, "The gold line works both ways");
        return 0;
    }
    if (kind == GLIMMER || admiring(g, n))
        return kind == GLIMMER ? amount : amount + amount / 4;
    if (!g->notice)
        note(g, kind == BOTTLER ? "Clink!   /   Wait until it pops out" : "It saw that coming   /   Wait until it admires itself");
    return amount > 9 ? amount / 4 : 1;
}
static int leafOf(int kind) {
    return kind == BOTTLER ? LEAF_BOTTLER : kind == GLIMMER ? LEAF_GLIMMER : LEAF_LOOKING;
}
void lookWon(Game *g, int n) {
    Save *p = &g->p;
    int kind = encounters[n].kind, xp = p->xp, gold = p->gold;
    char line[80];
    g->enemy[n].drive = g->enemy[n].wave = 0;
    g->save = 1;
    p->coast |= (unsigned)(SAW_BOTTLER | BEAT_BOTTLER) << (kind - BOTTLER);
    bookmark(g, leafOf(kind));
    if (kind == LOOKING) {
        for (int i = 0; i < PROJECTILES; i++)
            if (g->fight.shots[i].owner >= 0)
                g->fight.shots[i].left = 0;
        gainExperience(p, 90);
        p->gold = p->gold > 9934 ? 9999 : p->gold + 65;
        g->sound = DEEP_BELL;
        snprintf(line, sizeof line, "It does look nice");
        appendEarnings(line, sizeof line, p->xp - xp, p->gold - gold);
    } else {
        gainExperience(p, 4);
        p->gold = p->gold < 9999 ? p->gold + 1 : 9999;
        g->sound = CHIME;
        snprintf(line, sizeof line, "%s", kind == BOTTLER ? "Bottler finds a quieter bottle" : "Glimmer blinks out");
        appendEarnings(line, sizeof line, p->xp - xp, p->gold - gold);
    }
    note(g, line);
}
// Swing, light, wave. Always in that order, so it can be learned.
void lookingMood(Game *g, int n, float d) {
    Enemy *e = g->enemy + n;
    int turn = e->attacks % 3;
    e->pulse = turn == 2 && d < 6;
    e->move = e->pulse ? 0 : turn == 1 || d > 3.7f ? BLOTS : 0;
}
static void blowholes(Game *g) {
    Save *p = &g->p;
    for (int i = 0; i < SPOUTS; i++) {
        float d = dist(p->x - spouts[i].x, p->z - spouts[i].z);
        int clock = spoutClock(g->tick, i);
        if (clock == 1 && d < 5 && (g->tick + i * SPOUT_ROUND / 2) % SPOUT_ROUND == 0)
            g->sound = RUSTLE;
        if (clock != 2 || d > SPOUT_R || g->dodge)
            continue;
        // Back the way you came, and not a mark on you.
        float dz = p->z < spouts[i].z ? -1 : 1;
        for (int k = 0; k < 24; k++)
            slide(p->area, &p->x, &p->z, 0, .1f * dz, .32f);
        impact(g, spouts[i].x, spouts[i].z, 1.2f, 0xbfeaf2, 3);
        g->sound = WHIRL;
        note(g, "Whoosh!   /   Wet, but fine");
    }
}
void coastTick(Game *g) {
    Save *p = &g->p;
    if (g->tideTurn)
        --g->tideTurn;
    if (g->page != PLAY)
        return;
    if (p->area == TIDE_CAVES)
        blowholes(g);
    if (p->area == GLASS_COAST) {
        // Nobody can hurry a gull.
        const Site *nest = sites + GULL_NEST;
        bool still = dist(p->x - g->gullAt.x, p->z - g->gullAt.z) < .01f;
        g->gullAt = (Point){p->x, p->z};
        if ((p->coast & (MET_MARRAM | PIECE_WING)) != MET_MARRAM || !still || dist(p->x - nest->x, p->z - nest->z) > 3)
            g->gullWait = 0;
        else if (++g->gullWait == GULL_TICKS) {
            piece(g, PIECE_WING, "");
            note(g, "She gets up, turns round and gives you the white glass");
            g->gullWait = 0;
        } else if (g->gullWait == 40 && !g->notice)
            note(g, "She's thinking about it   /   Stay still");
    }
    if (p->area != LOOKING_ROOMS)
        return;
    for (int n = LOOK_FOES; n < LOOK_END; n++) {
        const Enemy *e = g->enemy + n;
        int kind = encounters[n].kind;
        unsigned saw = (unsigned)SAW_BOTTLER << (kind - BOTTLER);
        if (e->hp <= 0 || (p->coast & saw) || dist(e->x - p->x, e->z - p->z) > 9 || !clear(p->area, p->x, p->z, e->x, e->z))
            continue;
        p->coast |= saw;
        bookmark(g, leafOf(kind));
        g->save = 1;
    }
}
