#include "interface.h"
#if defined(__APPLE__)
#include "DFPanels.h"
#endif

static void metres(int m, char *out, int size) {
    if (m < 1000)
        snprintf(out, size, "%d m", m);
    else if (m < 100000)
        snprintf(out, size, "%.1f km", m / 1000.f);
    else
        snprintf(out, size, "%d km", m / 1000);
}
static void hours(unsigned seconds, bool old, char *out, int size) {
    snprintf(out, size, "%s%uh %02um", old ? "~" : "", seconds / 3600, seconds / 60 % 60);
}
void playedTime(const Save *p, char *out, int size) {
    unsigned old = p->travels[LEDGER_SECONDS];
    hours(p->here ? p->here / 10 : old, !p->here && old, out, size);
}
int storiesTold(const Save *p) {
    StoryPages done = finishedStories(p);
    int n = 0;
    for (int q = 0; q < QUEST_COUNT; q++)
        n += hasPage(done, q);
    return n;
}
static void timeRow(int x, int y, const char *name, unsigned seconds, bool old) {
    char text[32];
    hours(seconds, old, text, sizeof text);
    if (!old && seconds < 60)
        snprintf(text, sizeof text, "%u s", seconds);
    rect(x + 14, y, 302, 30, 0x25374d, 184);
    label(x + 23, y + 3, 0, CREAM, "%s", name);
    label(x + 305 - textWidth(text, 0), y + 3, 0, TEAL, "%s", text);
}
static void timePage(const Game *g, const Save *p, int x) {
    int mid = -x - 165;
    panel(x, 10, 330, 460);
    label(mid, 18, 1, GOLD, "Time in Avarra");
    rect(x + 16, 54, 298, 1, GOLD, 110);
    timeRow(x, 68, "On the clock", p->here / 10, false);
    timeRow(x, 105, "In play", p->active / 10, false);
    if (g->page != TITLE)
        timeRow(x, 142, "This visit", g->visit.session / 10, false);
    else
        label(mid, 146, 0, MUTED, "As of your last save");
    label(mid, 192, 0, CREAM, "The clock stops at Pause.");
    label(mid, 220, 0, CREAM, "In play counts reading but");
    label(mid, 245, 0, CREAM, "skips long quiet spells.");
    rect(x + 16, 283, 298, 1, GOLD, 110);
    if (p->travels[LEDGER_SECONDS]) {
        timeRow(x, 302, "Old log", p->travels[LEDGER_SECONDS], true);
        label(mid, 353, 0, MUTED, "An estimate from before the");
        label(mid, 378, 0, MUTED, "clock. Kept apart from it.");
    } else {
        icon(x + 149, 301, 32, I_SUN, GOLD);
        label(mid, 357, 0, MUTED, "Each traveler keeps a clock.");
    }
    rect(x + 16, TOUCH_UI ? 412 : 425, 298, 1, GOLD, 110);
    if (TOUCH_UI) {
        touchButton(x+8,411,154,60,"Trips",X);
        touchButton(x+168,411,154,60,"Back",B);
    } else label(mid, 435, 0, CREAM, "X   Trips       B   Back");
}
void travelsPanel(const Game *g) {
    bool shelf = g->page == TITLE;
    const Save *p = shelf ? g->shelf.traveler + g->slot : &g->p;
    int x = shelf ? 14 : 155;
    if (g->visit.showTime) {
        timePage(g, p, x);
        return;
    }
    const char *foot = !shelf           ? "X  Time     Y  Name     B  Back"
                       : journeyDone(p) ? "X  Time    A  Another dawn    B  Back"
                                        : "X  Time       B  Back";
    enum { LINES = 12, W = 330 };
    const bool both = p->again && journeyDone(p);
    const int step = TOUCH_UI ? (both ? 25 : 27) : (both ? 27 : 28);
    const int last=TOUCH_UI ? 386 : (both ? 402 : 398);
    const int *t = p->travels;
    bool guess = ledgerGuessed(p);
    char value[LINES][32], name[NAME_LETTERS + 1];
    playedTime(p, value[0], sizeof value[0]);
    snprintf(value[1], sizeof value[1], "%d", p->sunrises + 1);
    metres(t[LEDGER_WALKED], value[2] + guess, sizeof value[2] - 1);
    metres(t[LEDGER_RIDDEN], value[3], sizeof value[3]);
    metres(t[LEDGER_FLOWN], value[4], sizeof value[4]);
    snprintf(value[5] + guess, sizeof value[5] - 1, "%d", t[LEDGER_FOES]);
    snprintf(value[6] + guess, sizeof value[6] - 1, "%d", t[LEDGER_EARNED]);
    snprintf(value[7] + guess, sizeof value[7] - 1, "%d", t[LEDGER_SPENT]);
    snprintf(value[8], sizeof value[8], "%d", t[LEDGER_JUMPS]);
    snprintf(value[9], sizeof value[9], "%d", p->catches);
    snprintf(value[10], sizeof value[10], "%d of %d", storiesTold(p), QUEST_COUNT);
    snprintf(value[11], sizeof value[11], "%d", visitCount(p));
    if (guess)
        value[2][0] = value[5][0] = value[6][0] = value[7][0] = '~';
    static const struct {
        int icon;
        const char *text;
    } lines[LINES] = {{I_SUN, "Time played"},     {I_HOME, "Days"},
                      {I_COMPASS, "On foot"},     {I_PAW, "Riding"},
                      {I_UPDRAFT, "Gliding and flying"}, {I_SHIELD, "Foes stilled"},
                      {I_COIN, "Coins earned"},   {I_TEA, "Coins spent"},
                      {I_RUSH, "Jumps"},          {I_FISH, "Fish caught"},
                      {I_BOOK, "Stories told"},   {I_PIN, "Places visited"}};
    travelerName(p, name);
    panel(x, 10, W, 460);
    label(-x - W / 2, 17, 1, GOLD, "%s", *name ? name : "Your travels");
    rect(x + 16, 52, W - 32, 1, GOLD, 110);
    for (int i = 0; i < LINES; i++) {
        int y = 58 + i * step;
        if (i % 2 == 0)
            rect(x + 10, y, W - 20, step - 1, 0x25374d, 150);
        icon(x + 17, y + 2, 23, lines[i].icon, GOLD);
        bool old = !i && !p->here && p->travels[LEDGER_SECONDS];
        label(x + 48, y + 2, 0, CREAM, "%s", old ? "Old log" : lines[i].text);
        label(x + W - 18 - textWidth(value[i], 0), y + 2, 0, TEAL, "%s", value[i]);
    }
    if (p->again) {
        char line[64];
        lightLine(p, line, sizeof line);
        label(-x - W / 2, both ? (TOUCH_UI ? 361 : 383) : last, 0, TEAL, "%s", line);
    }
    if (journeyDone(p)) {
        char line[80];
        newsLines(p, line, sizeof line);
        label(-x - W / 2, last, 0, TEAL, "%s", line);
    } else if (!p->again && guess)
        label(-x - W / 2, last, 0, MUTED, "~ best guess before day %d", t[LEDGER_SINCE] - 1);
    rect(x + 16, TOUCH_UI ? 412 : 425, W - 32, 1, GOLD, 110);
    if (TOUCH_UI && shelf) {
        bool done=journeyDone(p);
        touchButton(x+5,411,done?75:156,60,"Time",X);
        if (done) touchButton(x+86,411,158,60,"Another dawn",A);
        touchButton(x+(done?250:168),411,done?75:157,60,"Back",B);
    } else label(-x - W / 2, 435, 0, CREAM, "%s", foot);
}
void penPanel(const Game *g) {
    touchReset();
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfNamePanel(g);
        return;
    }
#endif
    const Pen *pen = &g->pen;
    int n = (int)strlen(pen->text);
    rect(0, 0, 640, 480, INK, 150);
    panel(47, 43, 546, 396);
    label(-320, 60, 1, GOLD, "What's your name, traveler?");
    for (int i = 0; i < NAME_LETTERS; i++) {
        int x = 71 + 42 * i;
        rect(x, 113, 37, 44, i == n ? SELECTED : 0x22314a, 255);
        if (i < n)
            label(-x - 18, 117, 1, CREAM, "%c", pen->text[i]);
    }
    label(-320, 169, 0, MUTED, "Up to twelve letters. You can change it later.");
    for (int i = 0; i < 27; i++) {
        int x = 91 + (i % 9) * 51, y = 213 + (i / 9) * 48;
        touchCell(x-2, y-2, 51, 48, TOUCH_LETTER, i, A);
        touchName(i == 26 ? "Done" : ((char[2]){'A'+i,0}));
        bool hot = i == pen->letter;
        rect(x, y, 47, 43, hot ? SELECTED : 0x22314a, 255);
        if (hot)
            rect(x, y, 47, 3, GOLD, 255);
        if (i == 26)
            icon(x + 9, y + 7, 29, I_CHECK, TEAL);
        else
            label(-x - 23, y + 8, 0, hot ? GOLD : CREAM, "%c", 'A' + i);
    }
    label(-320, 380, 0, CREAM, TOUCH_UI ? "X   Delete     Y   Keep     B   Back" : "A   Add     X   Erase     Y   Keep     B   Back");
}
