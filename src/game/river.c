#include "game.h"
#include <stdlib.h>

// The old chart was right yesterday. Read any of the three landings
// first. A failed bout leaves both the chart and every tied muffler.
bool rainOpen(const Save *p) {
    return (p->passage & FIRST_VOYAGE) != 0;
}
bool validRain(const Save *p) {
    unsigned k = p->tallrain;
    if (!k)
        return p->area != TALLRAIN;
    if (!rainOpen(p) || !(k & SAILED_EAST) || k & ~(unsigned)RAIN_BITS)
        return false;
    // The lesson lasts even if the line is untied. Neither knot is a
    // material or an item. They cannot be equipped together.
    if ((k & TIDE_KNOT) == TIDE_KNOT || ((k & TIDE_KNOT) && !(k & TIDE_LESSON)))
        return false;
    if ((k & (TALL_CHART | TIDE_LESSON)) && !(k & FERRY_SHEET))
        return false;
    if ((k & (THREE_MUFFLES | CAUGHT_ECHO)) && (k & TALL_CHART) != TALL_CHART)
        return false;
    bool tied = (k & THREE_MUFFLES) == THREE_MUFFLES;
    if ((!!(k & CAUGHT_ECHO) + tied) != !!(k & NEW_CHANNEL))
        return false;
    if ((k & (FERRY_HOME | RINGER_STAR)) && !(k & NEW_CHANNEL))
        return false;
    if ((k & (MAP_POSTED | RETURN_CARGO | PINDA_POST)) && !(k & FERRY_HOME))
        return false;
    if ((k & POD_BOUGHT) && !(k & POD_FOUND))
        return false;
    if ((k & RESIN_SHOES) && !(k & POD_FOUND))
        return false;
    if ((k & SHOES_ON) && !(k & RESIN_SHOES))
        return false;
    return (!(k & VINE_PATH) || handLearned(p->school, GREEN_HAND)) &&
           (!(k & SAW_BEACON) || handLearned(p->school, BRIGHT_HAND)) &&
           (!(k & FROST_STONE) || handLearned(p->school, ICE_HAND));
}

static const Chapter bends[] = {
    {1,
     {0, RAIN_PASSAGE, "The eastward chart"},
     "The Long Table has a new passenger. A map with the middle rubbed out. A ferry is missing in "
     "Tallrain.",
     "Take the tender south of Saltwake. Look for the roll of paper on the right near the bow."},
    {1,
     {0, PINDA, "Two pencils"},
     "We passed the top of a tree on the way in. It had a front door in it.",
     "Pinda sells maps west of the landing. Look for a red awning."},
    {1,
     {0, TALL_MOTH, "Moth bend"},
     "The river went through the wrong valley last night. Half the bells are calling boats on to "
     "dry land.",
     "Try the board on the left before the first bridge. Shift the strips until the blue line "
     "joins the two pins."},
    {1,
     {0, TALL_FAN, "Fan bend"},
     "One bell on each bend still hangs over water. Pinda says the old ferry knows the calls "
     "better than the passengers.",
     "Across the first channel, go right. Each strip pulls the one just below it. Start at the "
     "top."},
    {1,
     {0, TALL_IBIS, "Ibis bend"},
     "Three dry bridges. Two channels. On a leaf by the last bridge somebody has written BACK IN A "
     "MINUTE.",
     "Upstream on the left beyond both channels. The strips turn the one above as well. Start at "
     "the bottom."},
    {1,
     {0, BELL_GROVE, "Tambour"},
     "The bronze keeper is still ringing the old route. I can wrap the three wrong clappers or "
     "face him on the bell floor.",
     "Go up to the grove. Press Y for the calls on my map. Leave a bell over water free to ring."},
    {1,
     {0, FERRY_POST, "A long red scarf"},
     "A bell rang downstream. Twice. The second sound was coming toward us.",
     "Go back down to the ferry steps east of the landing. Somebody is waving."},
    {0,
     {0, -1, "The ferry's home"},
     "We wrapped three tongues in cloth. Mum steered by the others. The new route has Pinda's name "
     "on it. And mine.",
     "Read my chart with Y. Take the oranges to Brim. The keeper will still meet me for a practice "
     "bout."},
    {0,
     {0, -1, "The ferry's home"},
     "I caught the keeper's echo. He set the bells to the new course. Pinda's mum brought the last "
     "ferry in.",
     "Read my chart with Y. Try a clean bout for a bell stamp or hang a copy of the map on the "
     "ship."},
};
const Chapter *rainChapter(const Save *p) {
    unsigned k = p->tallrain;
    if (!(k & SAILED_EAST))
        return bends;
    if (!(k & FERRY_SHEET))
        return bends + 1;
    for (int i = 0; i < RAIN_STATIONS; i++)
        if (!(k & (MOTH_BANK << i)))
            return bends + 2 + i;
    if (!(k & NEW_CHANNEL))
        return bends + 5;
    if (!(k & FERRY_HOME))
        return bends + 6;
    return bends + (k & CAUGHT_ECHO ? 8 : 7);
}
const Task *rainTask(const Save *p, int quest) {
    if (quest != Q_TALLRAIN || !rainOpen(p) || completed(p, quest))
        return NULL;
    const Task *t = &rainChapter(p)->task;
    int area = sites[t->site].area;
    return area == p->area ? t : roadTo(p->area, area);
}
const char *rainHint(const Save *p, int quest) {
    if (quest != Q_TALLRAIN || !rainOpen(p))
        return NULL;
    const Chapter *stage = rainChapter(p);
    if (p->tallrain & FAST_KNOT) {
        if (stage->task.site == TALL_FAN)
            return "Across the first channel, turn right. Your mooring knot holds the other two "
                   "strips still.";
        if (stage->task.site == TALL_IBIS)
            return "Upstream on the left, beyond both channels. Your mooring knot holds the other "
                   "strips still.";
    }
    return stage->hint;
}

static void rememberRain(Game *g, unsigned bit, int xp) {
    if (!(g->p.tallrain & bit)) {
        g->p.tallrain |= bit;
        if (xp)
            gainExperience(&g->p, xp);
        g->save = 1;
    }
}

const char *rainAsk(Game *g, int site) {
    unsigned k = g->p.tallrain;
    if (!(k & FERRY_HOME))
        return NULL;
    if (site == PINDA && !(k & PINDA_POST)) {
        rememberRain(g, PINDA_POST, 0);
        return "Mum's asleep on the map chest. I'm doing tomorrow's run. I've drawn a small black "
               "dot for every place we can stop and have tea.";
    }
    if ((site == GALLEY_BRIM || site == BRIM) && !(k & RETURN_CARGO)) {
        rememberRain(g, RETURN_CARGO, 0);
        return "From the ferry? Here, catch. Peel it all in one piece. I'll hang the rind over the "
               "stove and the whole ship will smell of Tallrain.";
    }
    return NULL;
}
void rainPage(Game *g, int mode) {
    Rainbook *r = &g->rain;
    r->mode = mode;
    r->age = r->blink = r->pick = r->score = r->message = 0;
    g->sound = UI;
}
static void visit(Game *g, int mode) {
    g->page = RAIN_PAGE;
    g->notice = 0;
    g->rain = (Rainbook){0};
    rainPage(g, mode);
}
void readRain(Game *g, bool book) {
    visit(g, RAIN_LEGEND);
    g->rain.book = book;
    g->rain.back = -1;
}
static void putAway(Game *g) {
    g->page = g->rain.book ? BOOK : PLAY;
    g->rain = (Rainbook){0};
    g->drum = (Tambour){0};
    g->sound = UI;
}
static void crossRiver(Game *g, int area, float x, float z) {
    putAway(g);
    enter(g, area, x, z);
    g->sound = SPLASH;
    g->save = 1;
}

int pitchCost(const Save *p) {
    return p->partnership ? 5 : 8;
}
const char *rainVisit(Game *g, int site) {
    Save *p = &g->p;
    unsigned k = p->tallrain;
    if (!rainOpen(p))
        return NULL;
    switch (site) {
    case RAIN_PASSAGE:
        visit(g, RAIN_OUT);
        break;
    case RAIN_JETTY:
        visit(g, RAIN_BACK);
        break;
    case PINDA:
        if (!(k & FERRY_SHEET))
            visit(g, RAIN_ASK);
        else if (k & FERRY_HOME)
            return k & MAP_POSTED ? "I've sold twelve copies already. They all want the ship's one."
                                  : "Hang a copy on the ship, will you? By the time it wears out "
                                    "we'll know where the river's going next.";
        else if (k & NEW_CHANNEL)
            return "See the red scarf? She flies it when she's got oranges. Hurry, down to the "
                   "steps!";
        else {
            readRain(g, false);
            g->rain.place =
                rainChapter(p)->task.site <= TALL_IBIS ? rainChapter(p)->task.site - TALL_MOTH : 0;
        }
        break;
    case TALL_MOTH:
    case TALL_FAN:
    case TALL_IBIS: {
        int i = site - TALL_MOTH;
        if (!(k & FERRY_SHEET))
            return "A brass frame. Three strips of bamboo. Somebody has left a note. 'Borrow a "
                   "sheet from Pinda at the landing.'";
        visit(g, k & (MOTH_BANK << i) ? RAIN_LINE : RAIN_CHART);
        g->rain.place = i;
        break;
    }
    case BELL_GROVE:
        if ((k & TALL_CHART) != TALL_CHART)
            return "Six bells. Only three are right. There are three boards by the river, one at "
                   "each bend. Make a chart before touching the ropes.";
        visit(g, RAIN_GATE);
        break;
    case FERRY_POST:
        if (k & FERRY_HOME)
            return "The run takes nine minutes longer now. Somebody has drawn a little orange sun "
                   "beside the very first boat.";
        if (!(k & NEW_CHANNEL))
            return "LAST BOAT. Five minutes before dark. A tin of tea, two cups, one of them full "
                   "of rain.";
        visit(g, RAIN_HOME);
        break;
    case POD_STALL:
        visit(g, RAIN_COAT);
        break;
    case RESIN_TREE:
        visit(g, RAIN_BASKET);
        break;
    case WATER_STAIR:
        visit(g, RAIN_STAIRWAY);
        break;
    case RAIN_LEDGE:
        visit(g, RAIN_STONE);
        break;
    }
    return NULL;
}

void warned(Game *g, bool fought) {
    unsigned k = g->p.tallrain;
    if (!(k & NEW_CHANNEL)) {
        rememberRain(g, NEW_CHANNEL, 0);
        if (fought)
            g->p.tallrain |= CAUGHT_ECHO;
    }
    rainPage(g, RAIN_REST);
    if (fought && g->drum.hits == 0 && !g->drum.miss && !(k & RINGER_STAR)) {
        rememberRain(g, RINGER_STAR, 0);
        g->rain.score = 1;
    }
    g->sound = TRUE_NOTE;
}

// Each strip has one continuous bend. A turn may push its far end
// off the edge. Reject any open edge, even when both pins line up.
static const int fall[RAIN_STATIONS][3] = {{2, -1, 1}, {-2, 1, -2}, {1, 2, -1}};
int bankPin(int i, bool lower) {
    static const int top[] = {1, 3, 0};
    return top[i] + (lower ? fall[i][0] + fall[i][1] + fall[i][2] : 0);
}
int passageSlot(int i, int row, int column) {
    int d = fall[i][row], end = abs(d);
    if (column < 0 || column > end)
        return 0;
    bool right = d > 0;
    return (column ? (right ? LINE_LEFT : LINE_RIGHT) : LINE_UP) |
           (column == end ? LINE_DOWN : (right ? LINE_RIGHT : LINE_LEFT));
}
// Edges in world order. Rotate a complete strip, never the bits.
int bendCell(const Rainbook *r, int row, int col) {
    int dir = fall[r->place][row] > 0 ? 1 : -1;
    return passageSlot(r->place, row, ((col - r->tile[row]) * dir + RIVER_SPAN) % RIVER_SPAN);
}
int firstGap(const Rainbook *r) {
    int at = bankPin(r->place, false);
    for (int row = 0; row < 3; row++) {
        if (at != r->tile[row])
            return row;
        at += fall[r->place][row];
        if ((unsigned)at >= RIVER_SPAN)
            return row;
    }
    return at == bankPin(r->place, true) ? -1 : 2;
}
bool soundMap(const Rainbook *r) {
    return firstGap(r) < 0;
}
static void roll(Rainbook *r, int d, bool anchored) {
    r->tile[r->row] = (r->tile[r->row] + RIVER_SPAN + d) % RIVER_SPAN;
    int neighbor = r->row + (r->place == 1 ? 1 : -1);
    if (!anchored && r->place && (unsigned)neighbor < 3)
        r->tile[neighbor] = (r->tile[neighbor] + RIVER_SPAN + d) % RIVER_SPAN;
}
const char *bankName(int place) {
    return ((const char *[]){"Moth", "Fan", "Ibis"})[place];
}
// Up to three beats. Match by rhythm, by shape, or by the words.
const char *bankSound(int call) {
    return ((const char *[]){"high low", "three lows", "low high low", "low high", "two lows",
                             "high low high"})[call];
}
int bankSign(int i) {
    return ((int[]){1, 0, 1})[i];
}
int bellCall(int i, int side) {
    return i + (bankSign(i) == side ? 0 : RAIN_STATIONS);
}
int callBeat(int call, int beat) {
    static const int beats[][3] = {{1, 0, -1}, {0, 0, 0},  {0, 1, 0},
                                   {0, 1, -1}, {0, 0, -1}, {1, 0, 1}};
    return (unsigned)beat < 3 ? beats[call][beat] : -1;
}
static void cue(Game *g, int call) {
    g->rain.ear = call;
    g->rain.blink = 1;
    g->sound = callBeat(call, 0) ? WOOD_HIGH : WOOD_LOW;
}
static void tryChart(Game *g, unsigned h) {
    Rainbook *r = &g->rain;
    int d = !!(h & RIGHT) - !!(h & LEFT), e = !!(h & DOWN) - !!(h & UP);
    if (h & A) {
        int gap = firstGap(r);
        if (gap < 0) {
            rememberRain(g, MOTH_BANK << r->place, 10);
            rainPage(g, RAIN_LINE);
            cue(g, r->place);
        } else {
            r->row = gap;
            r->message = 1;
            g->sound = WOOD_LOW;
        }
    } else if (h & X) {
        r->tile[0] = r->tile[1] = r->tile[2] = r->message = r->row = 0;
        g->sound = RUSTLE;
    } else if (e || d) {
        if (e)
            r->row = (r->row + e + 3) % 3;
        else
            roll(r, d, g->p.tallrain & FAST_KNOT);
        r->message = 0;
        g->sound = RUSTLE;
    }
}
static void hush(Game *g, unsigned h) {
    Rainbook *r = &g->rain;
    int d = !!(h & DOWN) - !!(h & UP);
    if (d || (h & (LEFT | RIGHT))) {
        r->place = (r->place + 3 + d) % 3;
        if (!d)
            r->pick ^= 1;
        r->message = 0;
    }
    if (d || (h & (LEFT | RIGHT | X | A)))
        cue(g, bellCall(r->place, r->pick));
    if (!(h & A))
        return;
    unsigned bit = MOTH_WRAP << r->place;
    if (g->p.tallrain & bit) {
        r->message = 2;
        return;
    }
    if (bankSign(r->place) == r->pick) {
        r->message = 1;
        return;
    }
    rememberRain(g, bit, 0);
    r->message = 2;
    r->blink = 0;
    g->sound = RUSTLE;
    if ((g->p.tallrain & THREE_MUFFLES) == THREE_MUFFLES)
        warned(g, false);
}

static void bench(Game *g, unsigned h) {
    Rainbook *r = &g->rain;
    Save *p = &g->p;
    if (r->mode == RAIN_PAY) {
        if (h & A) {
            if (!(p->tallrain & POD_FOUND) && p->gold >= pitchCost(p)) {
                p->gold -= pitchCost(p);
                rememberRain(g, POD_FOUND | POD_BOUGHT, 0);
                rainPage(g, RAIN_COAT);
                g->sound = CHIME;
            } else
                r->message = 1;
        }
    } else if (r->mode == RAIN_BENCH) {
        if (h & A) {
            if (p->tallrain & RESIN_SHOES)
                p->tallrain ^= SHOES_ON;
            else if (p->tallrain & POD_FOUND)
                p->tallrain |= RESIN_SHOES | SHOES_ON;
            g->save = 1;
            rainPage(g, RAIN_COAT);
            r->message = 1;
            g->sound = CHIME;
        }
    } else if (h & A)
        rainPage(g, p->tallrain & POD_FOUND ? RAIN_BENCH : RAIN_PAY);
}

static void waterStair(Game *g, unsigned h) {
    Rainbook *r = &g->rain;
    unsigned k = g->p.tallrain;
    if ((h & X) && (k & VINE_PATH)) {
        crossRiver(g, TALLRAIN, 20, 23.8f);
        return;
    }
    if (!(h & (A | R)))
        return;
    int hand = h & R ? GREEN_HAND : ICE_HAND;
    if (!handLearned(g->p.school, hand)) {
        r->message = 1;
        g->sound = WOOD_LOW;
        return;
    }
    rememberRain(g, hand == GREEN_HAND ? VINE_PATH : FROST_STONE, 0);
    r->message = hand == GREEN_HAND ? 3 : 2;
    g->sound = hand == GREEN_HAND ? RUSTLE : FROST_SOUND;
}

// Pinda folds one of the maps into a boat. The last watch on
// the Long Table and the working millrace are both durable proof
// of reading the current. Everyone else can show her here.
bool knotCredit(const Save *p) {
    return p->xp >= 5000 && ((p->passage & WATCH_STAR) || (p->school & WATER_RIGHT));
}
int paperDrift(const Rainbook *r) {
    return r->score ? -2 : 1;
}
int paperDock(const Rainbook *r) {
    return r->score ? 1 : 2;
}
static void chooseKnot(Game *g) {
    rainPage(g, RAIN_KNOTS);
    g->rain.pick = g->p.tallrain & SLIP_KNOT ? 1 : g->p.tallrain & FAST_KNOT ? 0 : 2;
    if (!(g->p.tallrain & TIDE_LESSON))
        g->rain.pick = 0;
}
static void paperFerry(Game *g, unsigned h) {
    Rainbook *r = &g->rain;
    if (h & A) {
        if (r->pick + paperDrift(r) != paperDock(r)) {
            r->message = 1;
            g->sound = WOOD_LOW;
        } else if (!r->score) {
            r->score = 1;
            r->message = 0;
            r->pick = 2;
            g->sound = WOOD_HIGH;
        } else {
            rememberRain(g, TIDE_LESSON, 0);
            chooseKnot(g);
            g->sound = TRUE_NOTE;
        }
    } else if (h & (LEFT | RIGHT)) {
        r->pick = clamp(r->pick + !!(h & RIGHT) - !!(h & LEFT), 0, RIVER_SPAN - 1);
        r->message = 0;
        g->sound = RUSTLE;
    }
}
static void tieKnot(Game *g, unsigned h) {
    unsigned k = g->p.tallrain;
    Rainbook *r = &g->rain;
    if (!(k & FERRY_SHEET))
        return;
    if ((h & X) || (!(k & TIDE_LESSON) && !knotCredit(&g->p))) {
        if (h & (A | X)) {
            rainPage(g, RAIN_TRY);
            r->pick = 2;
        }
        return;
    }
    if (h & A) {
        unsigned knot = r->pick == 0 ? FAST_KNOT : r->pick == 1 ? SLIP_KNOT : 0;
        unsigned now = (k & ~(unsigned)TIDE_KNOT) | TIDE_LESSON | knot;
        if (now != k) {
            g->p.tallrain = now;
            g->save = 1;
        }
        rainPage(g, RAIN_LEGEND);
        g->sound = TRUE_NOTE;
    } else if (h & (LEFT | RIGHT | UP | DOWN)) {
        r->pick = (r->pick + 3 + !!(h & (RIGHT | DOWN)) - !!(h & (LEFT | UP))) % 3;
        g->sound = RUSTLE;
    }
}

void rainInput(Game *g, Cmd c) {
    Rainbook *r = &g->rain;
    unsigned h = c.hit, k = g->p.tallrain;
    if (r->mode == RAIN_MARCH || r->mode == RAIN_STOP) {
        drumStep(g, c);
        return;
    }
    r->age = (r->age + 1) % 36000;
    if (r->blink) {
        if (++r->blink == 73)
            r->blink = 0;
        else if ((r->blink - 1) % 24 == 0) {
            int note = callBeat(r->ear, (r->blink - 1) / 24);
            if (note >= 0)
                g->sound = note ? WOOD_HIGH : WOOD_LOW;
        }
    }
    if (h & (B | SELECT)) {
        switch (r->mode) {
        case RAIN_TRY:
            chooseKnot(g);
            return;
        case RAIN_KNOTS:
            rainPage(g, RAIN_LEGEND);
            return;
        case RAIN_LEGEND:
            if (r->back == RAIN_ROPES) {
                r->place = r->view;
                rainPage(g, RAIN_ROPES);
                r->pick = r->read;
                return;
            }
            break;
        case RAIN_ROPES:
        case RAIN_LISTEN:
        case RAIN_KNOCKED:
            rainPage(g, RAIN_GATE);
            return;
        case RAIN_PAY:
        case RAIN_BENCH:
            rainPage(g, RAIN_COAT);
            return;
        }
        putAway(g);
        return;
    }
    switch (r->mode) {
    case RAIN_OUT:
        if (h & A) {
            if (!k) {
                rememberRain(g, SAILED_EAST, 0);
                leadQuest(g, Q_TALLRAIN);
            }
            crossRiver(g, TALLRAIN, 0, -31);
        } else if ((h & X) && (k & FERRY_HOME)) {
            rememberRain(g, MAP_POSTED, 0);
            readRain(g, false);
            g->sound = RUSTLE;
        }
        break;
    case RAIN_BACK:
        if (h & A)
            crossRiver(g, SHIP_DECK, 2.4f, 8.28f);
        break;
    case RAIN_ASK:
        if (h & A)
            rainPage(g, RAIN_STORY);
        break;
    case RAIN_STORY:
        if (h & A) {
            rememberRain(g, FERRY_SHEET, 0);
            readRain(g, false);
        }
        break;
    case RAIN_CHART:
        tryChart(g, h);
        break;
    case RAIN_LINE:
        if (h & X)
            cue(g, r->place);
        else if (h & A)
            putAway(g);
        break;
    case RAIN_TRY:
        paperFerry(g, h);
        break;
    case RAIN_KNOTS:
        tieKnot(g, h);
        break;
    case RAIN_LEGEND: {
        if ((h & R) && r->back != RAIN_ROPES && k & FERRY_SHEET) {
            chooseKnot(g);
            break;
        }
        int d = !!(h & (RIGHT | DOWN)) - !!(h & (LEFT | UP));
        if (d) {
            r->place = (r->place + 3 + d) % 3;
            g->sound = RUSTLE;
            r->blink = 0;
        }
        if ((h & (A | X)) && (k & (MOTH_BANK << r->place)))
            cue(g, r->place);
        break;
    }
    case RAIN_GATE:
        if ((h & A) && !(k & NEW_CHANNEL)) {
            rainPage(g, RAIN_ROPES);
            while (k & (MOTH_WRAP << r->place))
                r->place = (r->place + 1) % 3;
            cue(g, bellCall(r->place, 0));
        } else if (h & X)
            rainPage(g, RAIN_LISTEN);
        else if ((h & Y) && (k & NEW_CHANNEL))
            readRain(g, false);
        break;
    case RAIN_ROPES:
        if (h & Y) {
            r->view = r->place;
            r->read = r->pick;
            r->back = RAIN_ROPES;
            rainPage(g, RAIN_LEGEND);
        } else
            hush(g, h);
        break;
    case RAIN_LISTEN:
        if (h & A)
            drumStart(g);
        else if (h & (LEFT | RIGHT | Y))
            r->pick ^= 1;
        break;
    case RAIN_KNOCKED:
        if (h & A)
            drumStart(g);
        break;
    case RAIN_REST:
        if (h & A)
            putAway(g);
        break;
    case RAIN_HOME:
        if (h & A) {
            rememberRain(g, FERRY_HOME, 85);
            rainPage(g, RAIN_POST);
            g->sound = FOG_HORN;
        }
        break;
    case RAIN_POST:
        if (h & A)
            putAway(g);
        break;
    case RAIN_COAT:
    case RAIN_PAY:
    case RAIN_BENCH:
        bench(g, h);
        break;
    case RAIN_BASKET:
        if ((h & X) && (k & VINE_PATH))
            crossRiver(g, TALLRAIN, -17, -3.25f);
        else if (h & A) {
            if (k & POD_FOUND)
                putAway(g);
            else {
                rememberRain(g, POD_FOUND, 0);
                g->sound = RUSTLE;
            }
        }
        break;
    case RAIN_STAIRWAY:
        waterStair(g, h);
        break;
    case RAIN_STONE:
        if (h & Y) {
            if (handLearned(g->p.school, BRIGHT_HAND)) {
                rememberRain(g, SAW_BEACON, 0);
                g->sound = MAGIC;
                r->message = 2;
            } else
                r->message = 1;
        }
        break;
    }
}
