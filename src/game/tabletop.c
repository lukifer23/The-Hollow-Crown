#include "game.h"
#include <stdlib.h>
#include <string.h>

// Three things to do at the round table. A jigsaw of somewhere you've been,
// pairs, and apples in a crate against whoever's sitting opposite. You can get
// up whenever you like, and nobody minds who wins.
const Jigsaw jigsaws[JIGSAWS] = {{0, "The dawn bell"}, {9, "Soup for three"}, {8, "Fox post"}, {6, "Dragon post"}, {11, "The lamp bird"}, {12, "The crab's teapot"},
                                 {13, "The golden crook"}, {18, "Six feet, two eyes"}, {19, "The listener"}, {22, "The owl road"}, {24, "Otters at home"},
                                 {28, "The old hedge"}, {30, "The Copper Kettle"}, {37, "A big shy dim"}, {50, "Rime and the lamp"}, {51, "Five stars"}};
_Static_assert(STORY_PRINTS > 51, "every jigsaw has a picture");
const char *const applePlayers[APPLE_PLAYERS] = {"Claude", "Pip", "Velvet"};
enum { DROP_TICKS = 5, THINK_TICKS = 38, PEEK_TICKS = 55 };

static int roll(TableTop *t, int n) {
    t->seed = t->seed * 1664525u + 1013904223u;
    return (int)((t->seed >> 8) % (unsigned)n);
}
bool jigsawKnown(const Save *p, int k) {
    return printKnown(p, jigsaws[k].plate);
}
int jigsawsKnown(const Save *p) {
    int n = 0;
    for (int k = 0; k < JIGSAWS; k++)
        n += jigsawKnown(p, k);
    return n;
}
static void mix(TableTop *t, signed char *of, int n) {
    for (int i = n - 1; i > 0; i--) {
        int j = roll(t, i + 1), was = of[i];
        of[i] = of[j];
        of[j] = was;
    }
}
static int piecesHome(const TableTop *t) {
    int n = 0;
    for (int i = 0; i < JIGSAW_PIECES; i++)
        n += t->order[i] == i;
    return n;
}
static void startJigsaw(Game *g, int k) {
    TableTop *t = &g->table;
    t->at = TABLE_JIGSAW;
    t->picture = k;
    t->spot = 0;
    t->held = -1;
    t->finished = false;
    for (int i = 0; i < JIGSAW_PIECES; i++)
        t->order[i] = i;
    do
        mix(t, t->order, JIGSAW_PIECES);
    while (piecesHome(t) > 2);
    t->homes = piecesHome(t);
    g->sound = CRUNCH;
}
static void startPairs(Game *g, int cards) {
    TableTop *t = &g->table;
    t->at = TABLE_PAIRS;
    t->cards = cards;
    t->spot = t->turns = t->found = t->showing = 0;
    t->first = t->second = -1;
    t->finished = false;
    for (int i = 0; i < cards; i++) {
        t->card[i] = i / 2;
        t->faceUp[i] = false;
    }
    mix(t, t->card, cards);
    g->sound = RUSTLE;
}
static void startApples(Game *g, int rival) {
    TableTop *t = &g->table;
    t->at = TABLE_APPLES;
    t->rival = rival;
    t->column = APPLES_WIDE / 2;
    t->turn = YOURS;
    t->wait = t->fall = t->over = t->line = 0;
    t->landed = -1;
    t->finished = false;
    memset(t->crate, NOBODY, sizeof t->crate);
    g->sound = WOOD_LOW;
}
void openGames(Game *g) {
    TableTop *t = &g->table;
    unsigned seed = g->tick * 40503u + g->p.clock * 97u + g->p.sunrises + 17;
    *t = (TableTop){.at = TABLE_MENU, .seed = seed, .first = -1, .second = -1, .held = -1, .landed = -1};
    g->page = TABLE_GAMES;
    g->row = 0;
    g->notice = 0;
    g->sound = RUSTLE;
}
static bool earned(Game *g, unsigned bit) { // The first time only
    if (g->p.games & bit)
        return false;
    g->p.games |= bit;
    gainExperience(&g->p, 10);
    g->save = 1;
    return true;
}

// Four in a row, any way you like
int crateTop(const signed char *c, int x) {
    int y = 0;
    while (y < APPLES_HIGH && c[y * APPLES_WIDE + x])
        y++;
    return y;
}
bool rowOfFour(const signed char *c, int who, unsigned long long *where) {
    static const int ways[4][2] = {{1, 0}, {0, 1}, {1, 1}, {1, -1}};
    for (int y = 0; y < APPLES_HIGH; y++)
        for (int x = 0; x < APPLES_WIDE; x++)
            for (int w = 0; w < 4; w++) {
                unsigned long long line = 0;
                int n = 0;
                for (; n < APPLES_IN_ROW; n++) {
                    int u = x + ways[w][0] * n, v = y + ways[w][1] * n;
                    if (u >= APPLES_WIDE || v < 0 || v >= APPLES_HIGH || c[v * APPLES_WIDE + u] != who)
                        break;
                    line |= 1ull << (v * APPLES_WIDE + u);
                }
                if (n == APPLES_IN_ROW) {
                    if (where)
                        *where = line;
                    return true;
                }
            }
    return false;
}
static bool crateFull(const signed char *c) {
    for (int x = 0; x < APPLES_WIDE; x++)
        if (!c[(APPLES_HIGH - 1) * APPLES_WIDE + x])
            return false;
    return true;
}
static int winsAt(signed char *c, int who) { // A column that finishes it, or none
    for (int x = 0; x < APPLES_WIDE; x++) {
        int y = crateTop(c, x);
        if (y == APPLES_HIGH)
            continue;
        c[y * APPLES_WIDE + x] = who;
        bool won = rowOfFour(c, who, NULL);
        c[y * APPLES_WIDE + x] = NOBODY;
        if (won)
            return x;
    }
    return -1;
}
// How good it is for whoever's turn it is, looking a few apples ahead
static int worth(signed char *c, int who, int deep, int low, int high) {
    static const int middle[APPLES_WIDE] = {3, 2, 4, 1, 5, 0, 6};
    int other = YOURS + THEIRS - who;
    if (winsAt(c, who) >= 0)
        return 100 + deep;
    if (!deep || crateFull(c)) {
        int near = 0;
        for (int i = 0; i < APPLES_WIDE * APPLES_HIGH; i++)
            if (c[i])
                near += (3 - abs(i % APPLES_WIDE - 3)) * (c[i] == who ? 1 : -1);
        return clamp(near, -40, 40);
    }
    for (int i = 0; i < APPLES_WIDE; i++) {
        int x = middle[i], y = crateTop(c, x);
        if (y == APPLES_HIGH)
            continue;
        c[y * APPLES_WIDE + x] = who;
        int v = -worth(c, other, deep - 1, -high, -low);
        c[y * APPLES_WIDE + x] = NOBODY;
        if (v > low)
            low = v;
        if (low >= high)
            break;
    }
    return low;
}
static int anywhere(TableTop *t) {
    int x;
    do
        x = roll(t, APPLES_WIDE);
    while (crateTop(t->crate, x) == APPLES_HIGH);
    return x;
}
int rivalColumn(TableTop *t) {
    signed char *c = t->crate;
    if (t->rival == CLAUDE_PLAYS) // He isn't playing. He just likes pushing things off
        return anywhere(t);
    int win = winsAt(c, THEIRS), stop = winsAt(c, YOURS);
    if (win >= 0)
        return win;
    bool dreaming = t->rival == VELVET_PLAYS && !roll(t, 9); // Thinking about a sock
    if (t->rival == PIP_PLAYS || dreaming) { // Sees most things, but not all of them
        if (stop >= 0 && roll(t, 4))
            return stop;
        int x = APPLES_WIDE / 2 - 1 + roll(t, 3);
        return crateTop(c, x) < APPLES_HIGH && roll(t, 3) ? x : anywhere(t);
    }
    if (stop >= 0)
        return stop;
    int best = -1000, pick = -1;
    for (int k = 0, x = roll(t, APPLES_WIDE); k < APPLES_WIDE; k++, x = (x + 1) % APPLES_WIDE) {
        int y = crateTop(c, x);
        if (y == APPLES_HIGH)
            continue;
        c[y * APPLES_WIDE + x] = THEIRS;
        int v = -worth(c, YOURS, 2, -1000, 1000);
        c[y * APPLES_WIDE + x] = NOBODY;
        if (v > best)
            best = v, pick = x;
    }
    return pick;
}
static void dropApple(Game *g, int x) {
    TableTop *t = &g->table;
    int y = crateTop(t->crate, x);
    t->landed = y * APPLES_WIDE + x;
    t->crate[t->landed] = t->turn;
    t->fall = (APPLES_HIGH - y) * DROP_TICKS;
    t->wait = THINK_TICKS;
    t->line++;
}
static void applesLand(Game *g) {
    TableTop *t = &g->table;
    g->sound = WOOD_HIGH;
    if (rowOfFour(t->crate, t->turn, NULL)) {
        t->over = t->turn;
        t->finished = true;
        g->sound = t->turn == YOURS ? CHIME : BELL;
        if (t->turn == YOURS && earned(g, (unsigned)BEATEN << t->rival))
            note(g, "Four in a row! You won!");
    } else if (crateFull(t->crate)) {
        t->over = YOURS + THEIRS; // Nobody, or both of you
        t->finished = true;
        g->sound = CHIME;
    } else
        t->turn = YOURS + THEIRS - t->turn;
}
static void applesInput(Game *g, unsigned h) {
    TableTop *t = &g->table;
    if (t->fall) {
        if (!--t->fall)
            applesLand(g);
        return;
    }
    if (t->finished) {
        if (h & A)
            startApples(g, t->rival);
        return;
    }
    if (t->turn == THEIRS) {
        if (!--t->wait)
            dropApple(g, rivalColumn(t));
        return;
    }
    if (h & (LEFT | RIGHT)) {
        t->column = (t->column + (h & LEFT ? APPLES_WIDE - 1 : 1)) % APPLES_WIDE;
        g->sound = UI;
    } else if (h & (A | DOWN)) {
        if (crateTop(t->crate, t->column) == APPLES_HIGH)
            note(g, "That one's full to the top");
        else
            dropApple(g, t->column);
    }
}
static void stepAbout(Game *g, unsigned h, int wide, int count) {
    TableTop *t = &g->table;
    int x = t->spot % wide, y = t->spot / wide, high = count / wide;
    if (h & (LEFT | RIGHT))
        x = (x + (h & LEFT ? wide - 1 : 1)) % wide;
    if (h & (UP | DOWN))
        y = (y + (h & UP ? high - 1 : 1)) % high;
    if (h & (LEFT | RIGHT | UP | DOWN)) {
        t->spot = y * wide + x;
        g->sound = UI;
        g->notice = 0;
    }
}
static void jigsawInput(Game *g, unsigned h) {
    TableTop *t = &g->table;
    if (t->finished)
        return;
    stepAbout(g, h, JIGSAW_SIDE, JIGSAW_PIECES);
    if (!(h & A))
        return;
    if (t->order[t->spot] == t->spot) {
        note(g, "That one's home already");
        return;
    }
    if (t->held < 0) {
        t->held = t->spot;
        g->sound = RUSTLE;
        return;
    }
    if (t->held == t->spot) {
        t->held = -1;
        g->sound = UI;
        return;
    }
    int was = t->order[t->held];
    t->order[t->held] = t->order[t->spot];
    t->order[t->spot] = was;
    t->held = -1;
    int homes = piecesHome(t);
    g->sound = homes > t->homes ? WOOD_HIGH : WOOD_LOW;
    t->homes = homes;
    if (homes < JIGSAW_PIECES)
        return;
    t->finished = true;
    g->sound = CHIME;
    if (earned(g, (unsigned)HUNG << t->picture))
        note(g, "Finished! It's up on the wall now");
}
static void pairsInput(Game *g, unsigned h) {
    TableTop *t = &g->table;
    if (t->finished) {
        if (h & A)
            startPairs(g, t->cards);
        return;
    }
    stepAbout(g, h, t->cards == FEW_CARDS ? 4 : 5, t->cards);
    if (t->second >= 0 && (!--t->showing || h & A)) { // Not those two. Over they go
        t->faceUp[t->first] = t->faceUp[t->second] = false;
        t->first = t->second = -1;
        g->sound = RUSTLE;
        return;
    }
    if (!(h & A) || t->second >= 0 || t->faceUp[t->spot])
        return;
    t->faceUp[t->spot] = true;
    g->sound = RUSTLE;
    if (t->first < 0) {
        t->first = t->spot;
        return;
    }
    t->turns++;
    if (t->card[t->first] != t->card[t->spot]) {
        t->second = t->spot;
        t->showing = PEEK_TICKS;
        return;
    }
    t->first = -1;
    g->sound = TRUE_NOTE;
    if ((t->found += 2) < t->cards)
        return;
    t->finished = true;
    g->sound = CHIME;
    if (earned(g, t->cards == FEW_CARDS ? PAIRED : PAIRED << 1))
        note(g, "All of them! Every single one!");
}
void gamesInput(Game *g, unsigned h) {
    TableTop *t = &g->table;
    if (h & (START | SELECT)) {
        g->page = PLAY;
        g->row = 0;
        g->notice = 0;
        return;
    }
    if (h & B) {
        g->notice = 0;
        g->sound = UI;
        if (t->at == TABLE_JIGSAW && t->held >= 0) {
            t->held = -1;
            return;
        }
        if (t->at == TABLE_MENU)
            g->page = PLAY;
        g->row = t->at == TABLE_JIGSAW ? t->picture : t->at == TABLE_APPLES ? t->rival : t->at == TABLE_PICTURES ? MENU_JIGSAW : t->at == TABLE_PLAYERS ? MENU_APPLES : t->cards == MANY_CARDS ? MENU_MORE_PAIRS : t->at == TABLE_PAIRS ? MENU_PAIRS : 0;
        t->at = t->at == TABLE_JIGSAW ? TABLE_PICTURES : t->at == TABLE_APPLES ? TABLE_PLAYERS : TABLE_MENU;
        t->cards = 0;
        return;
    }
    switch (t->at) {
    case TABLE_JIGSAW:
        jigsawInput(g, h);
        return;
    case TABLE_PAIRS:
        pairsInput(g, h);
        return;
    case TABLE_APPLES:
        applesInput(g, h);
        return;
    }
    int lines = t->at == TABLE_MENU ? MENU_LINES : t->at == TABLE_PICTURES ? JIGSAWS : APPLE_PLAYERS;
    if (t->at == TABLE_PICTURES && h & (UP | DOWN)) // Two rows of eight, like the wall
        g->row = (g->row + JIGSAWS / 2) % JIGSAWS;
    else if (t->at == TABLE_PICTURES && h & (LEFT | RIGHT))
        g->row = (g->row + (h & LEFT ? JIGSAWS - 1 : 1)) % JIGSAWS;
    else if (h & (UP | DOWN))
        g->row = (g->row + (h & UP ? lines - 1 : 1)) % lines;
    if (h & (UP | DOWN | LEFT | RIGHT)) {
        g->notice = 0;
        g->sound = UI;
        return;
    }
    if (!(h & A))
        return;
    g->notice = 0;
    if (t->at == TABLE_PICTURES) {
        if (jigsawKnown(&g->p, g->row))
            startJigsaw(g, g->row);
        else
            note(g, "You haven't lived that one yet");
    } else if (t->at == TABLE_PLAYERS)
        startApples(g, g->row);
    else if (g->row == MENU_JIGSAW || g->row == MENU_APPLES) {
        t->at = g->row == MENU_JIGSAW ? TABLE_PICTURES : TABLE_PLAYERS;
        g->row = 0;
        g->sound = RUSTLE;
    } else
        startPairs(g, g->row == MENU_PAIRS ? FEW_CARDS : MANY_CARDS);
}
