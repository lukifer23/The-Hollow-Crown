#include "game.h"
#include "memories.h"

// Clockwise quarter turns, with the two legs of a straight pipe interchangeable.
// A route is traced from its source each time. Matching the drawing is optional.
const Wiring boughLines[STATIONS] = {
    [ON_GLASS] = {"The glass drum", 3, 2, 0, 0, {12, 6, 10, 3, 9, 0}, {0, 2, 0, 0, 1, 0}},
    [ON_REED] = {"The reed pipe",
                 4,
                 3,
                 2,
                 0,
                 {0, 0, 0, 6, 0, 6, 12, 5, 10, 9, 3, 9},
                 {0, 0, 0, 3, 0, 2, 1, 0, 1, 0, 0, 3}},
    [ON_CROWN] = {"The high exchange",
                  4,
                  3,
                  0,
                  0,
                  {12, 6, 10, 10, 3, 9, 6, 12, 10, 10, 9, 3},
                  {3, 1, 0, 1, 0, 2, 3, 0, 1, 0, 0, 3}}};
_Static_assert(COUNT(((Save *)0)->valves) == STATIONS && HIGH_RELAY - COPY_BELL + 1 == STATIONS,
               "New exchanges need stable save and site IDs");
static int period(int mask) {
    return !mask ? 1 : mask == 5 || mask == 10 ? 2 : 4;
}
static int position(const Save *p, int board, int cell) {
    return (p->valves[board] >> (cell * 2)) & 3;
}
int exitsAt(const Save *p, int board, int cell) {
    const Wiring *w = boughLines + board;
    int mask = w->path[cell];
    int n = (position(p, board, cell) + w->offset[cell]) % 4;
    return ((mask << n) | (mask >> (4 - n))) & 15;
}
int valveTurns(const Save *p, int board, int cell) {
    const Wiring *w = boughLines + board;
    return (8 - position(p, board, cell) - w->offset[cell]) % period(w->path[cell]);
}
int nextBend(const Save *p, int board) {
    for (int i = 0; i < 12; i++)
        if (valveTurns(p, board, i))
            return i;
    return -1;
}
unsigned connectedPipe(const Save *p, int board, bool back, bool *open) {
    const Wiring *w = boughLines + board;
    int x = back ? w->columns - 1 : 0, y = back ? 2 : w->start;
    int incoming = back ? VALVE_E : VALVE_W;
    unsigned visited = 0;
    *open = false;
    while (x >= 0 && x < w->columns && y >= 0 && y < w->rows) {
        int cell = x + y * w->columns, ports = exitsAt(p, board, cell);
        if (!(ports & incoming) || (visited & (1u << cell)))
            return visited;
        visited |= 1u << cell;
        switch (ports ^ incoming) {
        case VALVE_N:
            --y;
            incoming = VALVE_S;
            break;
        case VALVE_E:
            ++x;
            incoming = VALVE_W;
            break;
        case VALVE_S:
            ++y;
            incoming = VALVE_N;
            break;
        case VALVE_W:
            --x;
            incoming = VALVE_E;
            break;
        default:
            return visited;
        }
    }
    *open = back ? x == -1 && y == 2 : x == w->columns && y == w->finish;
    return visited;
}
static bool openLine(const Save *p, int board) {
    bool open;
    connectedPipe(p, board, false, &open);
    if (open && board == ON_CROWN)
        connectedPipe(p, board, true, &open);
    return open;
}
bool validKnock(const Save *p) {
    unsigned k = p->knock;
    // L1 + A can collect either patch before a formal introduction.
    if (!k && (heard(p) & (TANSY_BIT | JOSS_BIT)))
        return false;
    if ((k & ~KNOCK_BITS) || (k && !(k & ENTERED_BOUGH)) ||
        (p->tracked == Q_KNOCK && !k && !hasLead(p, Q_KNOCK)) ||
        ((p->area == BELLBOUGH || p->boughSites) && !(k & ENTERED_BOUGH)))
        return false;
    if ((k & FALSE_RECEIPT) && (k & BOTH_LINES) != BOTH_LINES)
        return false;
    if (!(k & FALSE_RECEIPT) && ((k & (TRIAL_NOTES | HEARD_SEDGE)) || p->valves[ON_CROWN]))
        return false;
    if ((k & SENT_SUPPER) && !(k & HEARD_SEDGE))
        return false;
    if ((k & RETURN_WIRE) && (!(k & HEARD_SEDGE) || !(k & MET_TANSY)))
        return false;
    for (int i = 0; i < STATIONS; i++) {
        if ((p->valves[i] & ~VALVE_BITS) || (!k && p->valves[i]))
            return false;
        for (int j = 0; j < 12; j++)
            if (position(p, i, j) >= period(boughLines[i].path[j]))
                return false;
        if ((k & (i == ON_GLASS  ? DRUM_LIVE
                  : i == ON_REED ? REED_LIVE
                                 : HEARD_SEDGE)) &&
            !openLine(p, i))
            return false;
    }
    return true;
}

const Chapter *knockChapter(const Save *p) {
    static const Chapter pages[] = {
        {1,
         {0, TANSY, "Find the line mender"},
         "A pair of copper pipes runs out of the great tree. The line mender can tell me what "
         "they're for.",
         "Head east past Wick. In Bellbough walk into the biggest tree. Tansy keeps the copper "
         "lines in repair."},
        {1,
         {0, COPY_BELL, "Try the glass drum"},
         "Two lines run over Chime Cut. One remembers a voice. The other should carry a new one. I "
         "can mend either first.",
         "West of the hollow tree, take the uphill fork to the drum. Press A to turn a bend and X "
         "to test. Y shows one turn."},
        {1,
         {0, REED_BELL, "Try the reed pipe"},
         "The glass saved a promise to keep every roof warm. Who put a king's voice on a family "
         "line?",
         "The blue horns are uphill east of the tree, south of the cut. Join the two circles. Try "
         "Y for a hint."},
        {1,
         {0, HIGH_RELAY, "Send three knocks"},
         "A household said no. A king promised warmth. Both lines end at the old exchange. Will it "
         "take a fresh message?",
         "Cross the long bridge north of the Common Tree. Tap any three notes, then press A to "
         "send a refusal."},
        {1,
         {0, HIGH_RELAY, "Free the return line"},
         "The receipt has my three marks. I sent NO and got YES. A crown stamp sits right over the "
         "return pipe.",
         "Join both pairs at the high exchange. Squares send a call back the other way. Use Y for "
         "one bend at a time."},
        {1,
         {0, TANSY, "Take the reply to Tansy"},
         "Sedge heard a great bell under the boats in the Drowned March. She left a message for "
         "Tansy, the line mender.",
         "Walk back south across Chime Cut and go inside the Common Tree. Look for Tansy's copper "
         "earpieces."},
        {0,
         {0, -1, "Return wire   /   Dodge for mana"},
         "Sedge is alive. A fresh refusal came back as a yes. The bell can be heard beneath the "
         "Drowned March.",
         "Dodge a blow outside training to recover 15 mana. Ask Tansy about the line or tell the "
         "bellkeeper in Brindlewick what happened."}};
    unsigned k = p->knock;
    return pages + ((k & RETURN_WIRE)                 ? 6
                    : (k & HEARD_SEDGE)               ? 5
                    : (k & FALSE_RECEIPT)             ? 4
                    : (k & BOTH_LINES) == BOTH_LINES  ? 3
                    : !(k & (MET_TANSY | BOTH_LINES)) ? 0
                    : k & DRUM_LIVE                   ? 2
                                                      : 1);
}
static const char *atLine(const Save *p, int site) {
    switch (site) {
    case COPY_BELL:
        return "Three falling notes. A man's voice, gentle and terribly tired. 'I'll leave no roof "
               "cold. Draw one hour from every house.' Then a cough.";
    case REED_BELL:
        return "Someone is banging on the pipe. 'NO, I said. The little ones need a turn at the "
               "window too.' A clunk. A new voice says, 'I say yes.'";
    default:
        return p->knock & SENT_SUPPER
                   ? "Tansy? Save me the burnt bit! It's Sedge. I'm in the Drowned March. There's "
                     "a great bell under us. Every time it rings, my soup jumps out of the cup."
                   : "Sedge here. The great bell? Right under our boats, in the Drowned March. It "
                     "rattles the cups off the hooks. Tell Tansy I still have the blue one.";
    }
}
static const char *askTansy(Game *g) {
    Save *p = &g->p;
    const char *word = sisterWord(g);
    if (word)
        return word;
    if ((p->march & CARRIED_WORD) && (p->knock & RETURN_WIRE)) // Not while she's still waiting for the reply
        return "I sent a pot of soup down with the wardens. Burnt, the way she likes it. She sent "
               "the pot back. Scraped clean, and full of nails for me.";
    if (p->knock & RETURN_WIRE)
        return p->knock & SENT_SUPPER
                   ? "She's always liked the burnt bit. I hope the cook on her boat knows."
                   : "Two blue cups. A stream of willow leaves painted on them. Mine's missing a "
                     "handle. Hers was the good one.";
    if (!(p->knock & MET_TANSY)) {
        p->knock |= MET_TANSY;
        if (p->knock & HEARD_SEDGE)
            return "You heard Sedge? That's my sister. Four weeks we've been trying to get a word "
                   "through. Let me put the cutters down. Tell me again.";
        if (p->knock & FALSE_RECEIPT)
            return "You got a yes too? My sister Sedge mends boats beyond the cut. Every word she "
                   "says comes out 'I say yes.' Can you get round that stamp?";
        return "I asked my sister if she'd like a bowl of cold nails. 'I say yes.' That's when I "
               "knew. Try the glass drum to the west or the reeds to the east.";
    }
    if (p->knock & HEARD_SEDGE) {
        p->knock |= RETURN_WIRE;
        gainExperience(p, 58);
        g->sound = TRUE_NOTE;
        return p->knock & SENT_SUPPER
                   ? "I'll burn the next pot for her. Here, catch! A coil of return wire for your "
                     "wrist. Dodge a blow and it'll send 15 mana back to you."
                   : "I still have my cup too. I'd like to put both on the same shelf again. Take "
                     "this return wire. Dodge a blow and you'll get 15 mana back.";
    }
    if (p->knock & FALSE_RECEIPT)
        return "My father used to pull the return pipe out from under the stamp to clean it. Can "
               "you run both lines round the outside?";
    if ((p->knock & BOTH_LINES) == BOTH_LINES)
        return "Try the exchange across the bridge. Knock three times to sign your name. Say no "
               "for once. Mind you look at the receipt.";
    if (p->knock & DRUM_LIVE)
        return "The drum only plays what it's given. Try the reeds on the east slope. A reed won't "
               "hold a sound when you stop blowing.";
    if (p->knock & REED_LIVE)
        return "The drum on the west bank has a very long memory. Let it play. I want to know what "
               "the children heard before they answered.";
    return "Try the drum to the west or the reeds to the east. Follow the pipe with your finger. "
           "If it goes the wrong way, turn that bend.";
}
static const char *operate(Game *g, int site) {
    Save *p = &g->p;
    int i = site - COPY_BELL;
    if (p->knock & (i == ON_GLASS ? DRUM_LIVE : i == ON_REED ? REED_LIVE : HEARD_SEDGE))
        return atLine(p, site);
    if (i == ON_CROWN && (p->knock & BOTH_LINES) != BOTH_LINES)
        return !(p->knock & DRUM_LIVE)
                   ? "A glass drum turns on the west bank. The needle under it is still. The old "
                     "exchange needs both lines."
                   : "The glass needle is moving. The other one points downhill to a cluster of "
                     "blue reeds. The exchange needs both lines.";
    g->page = SWITCHBOARD;
    g->board = (Switchboard){.station = i,
                             .cell = boughLines[i].start * boughLines[i].columns,
                             .mode = i == ON_CROWN && !(p->knock & FALSE_RECEIPT) ? KNOCK_THREE
                                                                                  : TURN_VALVES};
    g->notice = 0;
    g->sound = UI;
    return NULL;
}

const char *boughVisit(Game *g, int site) {
    Save *p = &g->p;
    unsigned before = p->knock;
    p->knock |= ENTERED_BOUGH;
    const char *line;
    switch (site) {
    case TANSY:
        line = askTansy(g);
        break;
    case COPY_BELL:
    case REED_BELL:
    case HIGH_RELAY:
        line = operate(g, site);
        break;
    case JOSS:
        line = ferryWord(g);
        if (line)
            break;
        line = p->knock & HEARD_SEDGE ? "Sedge is still on the water? I'll make her a boat with a "
                                        "cupboard for cups. A very tight cupboard."
               : p->knock & MET_JOSS
                   ? "Northwest of here are the old ferry steps. Used to be you could reach the "
                     "March by walking down them. Now the steps go straight into a tree."
                   : "Name's Joss. I make little boats till there's water for a big one. "
                     "Know what I miss? Walking home over the boats. The whole street went up and down.";
        p->knock |= MET_JOSS;
        break;
    case EVENING_POT:
        p->hp = 100;
        g->mana = g->energy = 100;
        g->sound = RUSTLE;
        line = p->knock & RETURN_WIRE
                   ? "Hot barley and leek. The pot has a new label. 'Leave the burnt bit for "
                     "Sedge.' Health, stamina and mana restored."
                   : "A bowl for every visitor. Today it's leek and barley with little islands of "
                     "toast. Health, stamina and mana restored.";
        break;
    case FERRY_SIGN:
        p->knock |= FLOOD_STEPS;
        line = "The old sign reads 'Drowned March. One copper. Babies and dogs ride free.' The "
               "steps vanish into the roots.";
        break;
    case MENDER_BENCH:
        p->knock |= READ_SPLICE;
        line = "Tansy's big book. 'Round mark sends a call. Square mark carries a reply. Always "
               "test with a word you wouldn't expect to hear.'";
        break;
    case FIRST_SPLICE:
        p->knock |= SEEN_SHRINE;
        line = "Two handprints in the sap. Two lines of copper held together by a strip of an old "
               "apron. 'We mended it before the kettle boiled.'";
        break;
    case SOUNDING_POST:
        p->knock |= BRIDGE_NOTE;
        g->sound = WOOD_LOW;
        line = "The plank hums under your hand. A thin line of brass runs all the way across the "
               "cut to a great open horn.";
        break;
    case RAIN_GAUGE:
        p->knock |= MEASURED_RAIN;
        g->sound = SPLASH;
        line = "A gardener's rain book. 'No rain in nine days. Water rose three fingers in the cut "
               "last night. It went down with a great sigh.'";
        break;
    default:
        return NULL;
    }
    if (p->knock != before) {
        leadQuest(g, Q_KNOCK);
        g->save = 1;
    }
    return line;
}

static void leaveLine(Game *g, unsigned changed) {
    // Flush edits once on leaving the board. Reading it, moving the cursor
    // and rehearsing a call never write a profile.
    if (changed) {
        leadQuest(g, Q_KNOCK);
        g->save = 1;
    }
    g->sound = UI;
    g->page = PLAY;
}

static void readBack(Game *g, int i) {
    g->p.knock |= i == ON_GLASS ? DRUM_LIVE : i == ON_REED ? REED_LIVE : HEARD_SEDGE;
    leaveLine(g, 1);
    g->page = TALK;
    g->dialog = COPY_BELL + i;
    g->stories.mode = g->speaking = 0;
    g->sound = i == ON_GLASS ? KING_CALL : i == ON_REED ? WOOD_LOW : TRUE_NOTE;
    snprintf(g->msg, sizeof g->msg, "%s", atLine(&g->p, g->dialog));
}

static void routeValves(Game *g, unsigned h) {
    Save *p = &g->p;
    Switchboard *b = &g->board;
    int i = b->station;
    const Wiring *w = boughLines + i;
    if (h & B) {
        leaveLine(g, b->turns);
    } else if (h & X) {
        if (!openLine(p, i)) {
            if (b->errors < 2)
                ++b->errors;
            b->wait = 96;
            g->sound = WOOD_LOW;
            if (!g->opt.mode && b->errors >= 2)
                b->help = true;
        } else if (i != ON_CROWN) {
            readBack(g, i);
        } else {
            b->mode = CHOOSE_CALL;
            g->sound = CHIME;
        }
    } else if (h & Y) {
        b->help = !b->help;
        g->sound = UI;
    } else if (h & A) {
        int cell = b->cell, periods = period(w->path[cell]);
        if (periods < 2)
            return;
        unsigned value = (position(p, i, cell) + 1) % periods;
        int shift = 2 * cell;
        p->valves[i] = (p->valves[i] & ~(3u << shift)) | (value << shift);
        b->wait = 0;
        b->turns = 1;
        g->sound = WOOD_HIGH;
    } else if (h & (LEFT | RIGHT | UP | DOWN)) {
        int x = b->cell % w->columns, y = b->cell / w->columns;
        int dx = (!!(h & RIGHT)) - (!!(h & LEFT)), dy = (!!(h & DOWN)) - (!!(h & UP));
        // Skip the sealed spaces. Wrap in both directions.
        for (int j = 0; j < 12; j++) {
            x = (x + dx + w->columns) % w->columns;
            y = (y + dy + w->rows) % w->rows;
            int cell = x + w->columns * y;
            if (w->path[cell]) {
                b->cell = cell;
                break;
            }
        }
        g->sound = UI;
    }
}

void switchInput(Game *g, Cmd c) {
    Switchboard *b = &g->board;
    unsigned h = c.hit;
    if (b->wait)
        --b->wait;
    if (b->mode == TURN_VALVES) {
        routeValves(g, h);
        return;
    }
    if (h & B) {
        if (b->mode == CHOOSE_CALL)
            b->mode = TURN_VALVES;
        else
            leaveLine(g, b->turns);
        return;
    }
    switch (b->mode) {
    case KNOCK_THREE:
        if ((h & (LEFT | RIGHT)) && b->length < 3) {
            int high = !!(h & RIGHT);
            b->tune |= high << b->length++;
            g->sound = high ? WOOD_HIGH : WOOD_LOW;
        } else if (h & X) {
            b->tune = b->length = 0;
            g->sound = UI;
        } else if ((h & A) && b->length == 3) {
            g->p.knock |= FALSE_RECEIPT | (b->tune << TUNE_SHIFT);
            g->save = 1;
            b->mode = PUNCHED;
            b->wait = 62;
            g->sound = TONGS;
        }
        break;
    case PUNCHED:
        if (b->wait >= 12 && b->wait <= 48 && !((48 - b->wait) % 18))
            g->sound = b->tune & (1 << ((48 - b->wait) / 18)) ? WOOD_HIGH : WOOD_LOW;
        if (!b->wait && (h & A)) {
            b->mode = TURN_VALVES;
            g->sound = UI;
        }
        break;
    case CHOOSE_CALL:
        if (h & (LEFT | RIGHT | UP | DOWN)) {
            b->meal = !b->meal;
            g->sound = UI;
        } else if (h & A) {
            if (b->meal)
                g->p.knock |= SENT_SUPPER;
            readBack(g, ON_CROWN);
        }
        break;
    }
}
