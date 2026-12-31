#include "dungeon.h"
#include "interface.h"
#include <stdio.h>

// The copper pot and the cookbook that goes with it.
enum { COPPERY = 0xc9713a, COPPERLIT = 0xf0a468, COPPERDARK = 0x8a4524 };
static const Color growing[CROPS + 1] = {0, 0xffd75a, 0xf09a4a, 0xc4e6f0, 0xff8258, 0x8fcf6a};
static int pictureOf(int k) {
    static const int goodsAt[] = {NO_ITEM, STARBLOOM, COMB, TROUT, HUSHFIN_FISH, STAIR_EEL};
    return k < COUNT(goodsAt) ? goodsIcon(goodsAt[k]) : k == LARDER - 2 ? I_MOON : k == LARDER - 4 ? I_SUN : I_LEAF;
}
static Color toneOf(int k) {
    static const int goodsAt[] = {NO_ITEM, STARBLOOM, COMB, TROUT, HUSHFIN_FISH, STAIR_EEL};
    return k < COUNT(goodsAt) ? goodsTint(goodsAt[k]) : growing[k - COUNT(goodsAt) + 1];
}
static void oval2(float x, float y, float rx, float ry, Color c, int alpha) {
    enum { N = 26 };
    for (int i = 0; i < N; i++) {
        float a = 2 * PI * i / N, b = 2 * PI * (i + 1) / N;
        inkFace((Point){x, y}, (Point){x + rx * cosf(a), y + ry * sinf(a)}, (Point){x + rx * cosf(b), y + ry * sinf(b)}, c, alpha);
    }
}
static Color stirred(Color a, Color b, float u) {
    int r = 0;
    for (int s = 0; s < 24; s += 8)
        r |= (int)((a >> s & 255) + ((int)(b >> s & 255) - (int)(a >> s & 255)) * u) << s;
    return (Color)r;
}
// Whatever's in it, going slowly round
static void thePot(const Game *g, float x, float y) {
    const CookingPot *c = &g->stew;
    float t = g->poseTime * DT;
    Color soup = 0x6a8fa0;
    for (int i = 0; i < c->count; i++)
        soup = stirred(soup, toneOf(c->in[i]), i ? .45f : .7f);
    if (c->came == SLUDGE)
        soup = stirred(soup, 0x7d8a5a, .8f);
    for (int s = -1; s <= 1; s += 2) {
        oval2(x + 101 * s, y + 24, 17, 15, COPPERDARK, 255);
        oval2(x + 101 * s, y + 24, 9, 7, INK, 255);
    }
    oval2(x, y + 78, 76, 20, COPPERDARK, 255);
    for (int i = 0; i < 9; i++) { // A round belly, a slice at a time
        float u = i / 9.f, v = (i + 1) / 9.f, a = 92 + 8 * sinf(u * PI) - 17 * u * u, b = 92 + 8 * sinf(v * PI) - 17 * v * v;
        float top = y + 80 * u, low = y + 80 * v;
        for (int k = 0; k < 8; k++) {
            float p = -1 + .25f * k, q = p + .25f;
            Color shine = stirred(COPPERDARK, k < 4 ? COPPERLIT : COPPERY, k < 3 ? .35f + .3f * k : 1 - .13f * (k - 3));
            inkFace((Point){x + a * p, top}, (Point){x + a * q, top}, (Point){x + b * q, low}, shine, 255);
            inkFace((Point){x + a * p, top}, (Point){x + b * q, low}, (Point){x + b * p, low}, shine, 255);
        }
    }
    oval2(x, y, 100, 25, COPPERLIT, 255);
    oval2(x, y + 1, 92, 21, COPPERDARK, 255);
    oval2(x, y + 4, 87, 17, soup, 255);
    for (int i = 0; i < 3; i++) { // Swirls
        float a = t * .8f + i * 2.1f;
        oval2(x + 46 * cosf(a), y + 4 + 9 * sinf(a), 20, 3.4f, stirred(soup, CREAM, .28f), 150);
    }
    for (int i = 0; i < 5; i++) { // Bubbles, in no hurry
        float u = fmodf(t * .35f + i * .23f, 1), a = i * 2.4f;
        oval2(x + 62 * sinf(a), y + 4 + 8 * cosf(a * 1.7f), 3 + 5 * u, 2 + 3.4f * u, stirred(soup, CREAM, .45f), (int)(200 * (1 - u)));
    }
    // The spoon goes round with it
    {
        float a = t * .8f, sx = x + 40 * cosf(a), sy = y + 3 + 7 * sinf(a);
        float ux = sx + 34, uy = sy - 74;
        inkFace((Point){sx - 5, sy}, (Point){sx + 5, sy}, (Point){ux, uy}, 0xb98a55, 255);
        inkFace((Point){sx + 5, sy}, (Point){ux + 7, uy}, (Point){ux, uy}, 0xd8ab72, 255);
    }
    if (c->count)
        for (int i = 0; i < 3; i++) { // Steam
            float u = fmodf(t * .22f + i * .33f, 1);
            oval2(x - 50 + 48 * i + 8 * sinf(t + i * 2), y - 16 - 46 * u, 9 + 11 * u, 6 + 7 * u, CREAM, (int)(46 * sinf(u * PI)));
        }
}
static void needsOf(const Save *p, const Dish *d, int x, int y) {
    for (int i = 0; i < IN_THE_POT; i++)
        if (d->needs[i]) {
            int k = d->needs[i], want = 0;
            for (int j = 0; j <= i; j++)
                want += d->needs[j] == k;
            int packed = larderHas(p, k);
            bool have = packed >= want, home = !have && packed + shelfHas(p, k) >= want;
            icon(x, y, 25, pictureOf(k), toneOf(k));
            label(x + 32, y + 2, 0, have ? TEAL : CREAM, "%s", larderName(k));
            label(x + 205, y + 2, 0, have ? TEAL : GOLD, "%s",
                  have ? "Ready" : home ? "Pantry" : "Need");
            y += 30;
        }
}
#if defined(__APPLE__)
// Leave the pot and recipe card visible while the player scrolls. A tap
// chooses a row. Only the labelled actions can spend an ingredient.
static void potRows(const Game *g,bool book) {
    const Save *p=&g->p;
    const bool home=!book && homePot(p);
    int n=book ? DISHES : LARDER;
    int first=touchList(g->row,n,4,g->row-1);
    const int pitch=68, width=book ? 250 : 296;
    appleDisplay.list.pitch=pitch;
    for (int i=first;i<first+4;++i) {
        int y=79+(i-first)*pitch,k=i+1;
        bool selected=i==g->row;
        char name[96];
        touchBox(40,y,width,64,8,selected ? SELECTED : 0x1b2e46,248);
        if (book) {
            bool known=knowsDish(p,k);
            const char *title=known ? dishes[k].name : "Unknown";
            icon(50,y+18,28,known ? I_STOVE : I_LEAF,known ? GOLD : MUTED);
            bool wanted=!panBook(g) && wantedNow(p,k);
            drawText(88,y+20,0,selected ? GOLD : known ? CREAM : MUTED,title,wanted ? 158 : 194);
            if (wanted) icon(254,y+19,26,I_COIN,GOLD);
            snprintf(name,sizeof name,"Recipe %d, %s%s%s",k,title,wanted ? ", requested" : "",
                     selected ? ", selected" : "");
        } else {
            int pack=leftToStir(g,k,false),stored=home ? leftToStir(g,k,true) : 0;
            icon(50,y+18,28,pictureOf(k),pack || stored ? toneOf(k) : MUTED);
            drawText(88,y+20,0,selected ? GOLD : pack || stored ? CREAM : MUTED,
                     larderName(k),home ? 138 : 180);
            label(home ? -248 : -303,y+20,0,pack ? TEAL : MUTED,"%d",pack);
            bool shelf=home && i<LARDER-BARROW_CROPS;
            if (shelf) label(-309,y+20,0,stored ? GOLD : MUTED,"%d",stored);
            snprintf(name,sizeof name,"%s%s, %d packed",larderName(k),selected ? ", selected" : "",pack);
            if (shelf) {
                size_t used=strlen(name);
                snprintf(name+used,sizeof name-used,", %d in pantry",stored);
            }
        }
        touchRegion(40,y,width,64,i,0,0);
        touchName(name);
    }
    rect(44+width,79,4,268,0x23364d,255);
    rect(44+width,79+268*first/n,4,268*4/n,TEAL,220);
}
#endif

static void cookbook(const Game *g) {
    const Save *p = &g->p;
#if defined(__APPLE__)
    if (TOUCH_UI) potRows(g,true);
    else
#endif
    for (int i = 0; i < DISHES; i++) {
        int d = i + 1, y = 84 + 27 * i;
        bool known = knowsDish(p, d);
        if (g->row == i)
            rect(42, y - 1, 250, 27, SELECTED, 255);
        icon(50, y + 2, 21, known ? I_STOVE : I_LEAF, known ? GOLD : MUTED);
        label(80, y + 2, 0, known ? g->row == i ? GOLD : CREAM : MUTED, "%s", known ? dishes[d].name : "? ? ?");
        if (!panBook(g) && wantedNow(p, d))
            icon(264, y + 3, 20, I_COIN, GOLD);
    }
    const Dish *d = dishes + g->row + 1;
    bool known = knowsDish(p, g->row + 1);
    label(314, 84, 1, known ? GOLD : MUTED, "%s", known ? d->name : "Not yet");
    if (known) {
        needsOf(p, d, 316, 132);
        paragraph(d->does, 316, 232, 270, CREAM);
    } else {
        paragraph(d->hint, 316, 134, 270, CREAM);
        if (!dishPossible(p, g->row + 1))
            paragraph("You haven't met everything that goes in it yet.", 316, 232, 270, MUTED);
    }
    if (panBook(g)) {
        if (!g->stew.came)
            label(-320, 432, 0, CREAM, known ? "A  Check meal     B  Supplies" : "Up / Down  Browse     B  Supplies");
        return;
    }
    label(-320, 432, 0, CREAM, !known ? "Up / Down      L1 / R1  The pot      B  Back"
                                    : homePot(p) ? "A  Pack    L2  Pack + pantry    R1  Pot    B  Back"
                                                 : "A  Put it all in      L1 / R1  The pot      B  Back");
}
static void ingredients(const Game *g) {
    const Save *p = &g->p;
    const CookingPot *c = &g->stew;
    bool home = homePot(p);
#if defined(__APPLE__)
    if (TOUCH_UI && !c->came) potRows(g,false);
    else
#endif
    for (int i = 0; i < LARDER; i++) {
        int k = i + 1, y = 84 + 27 * i, left = leftToStir(g, k, false);
        int stored = home ? leftToStir(g, k, true) : 0;
        if (g->row == i && !c->came)
            rect(42, y - 1, home ? 286 : 268, 27, SELECTED, 255);
        icon(50, y + 2, 21, pictureOf(k), left || stored ? toneOf(k) : MUTED);
        label(80, y + 2, 0, g->row == i ? GOLD : left || stored ? CREAM : MUTED, "%s", larderName(k));
        label(home ? -248 : 280, y + 2, 0, left > 0 ? TEAL : MUTED, "%d", left);
        if (home && i < LARDER - BARROW_CROPS)
            label(-309, y + 2, 0, stored ? GOLD : MUTED, "%d", stored);
    }
    for (int i = 0; i < IN_THE_POT; i++) { // What's gone in
        int x = 370 + 62 * i;
        rect(x, 84, 46, 40, 0x1f2e45, 255);
        if (i < c->count) {
            icon(x + 9, 90, 28, pictureOf(c->in[i]), toneOf(c->in[i]));
            if (c->pantry & (1u << i))
                label(-x - 23, 126, 0, GOLD, "Home");
        }
    }
    thePot(g, 456, 226);
}
static void served(const Game *g) {
    const Save *p = &g->p;
    const CookingPot *c = &g->stew;
    char text[220];
    if (c->came == A_DISH) {
        const Dish *d = dishes + c->which;
        int old = mealToday(p);
        if (old && old != c->which)
            snprintf(text, sizeof text, "%s! %s Eating it replaces %s until sunrise.", d->name,
                     d->does, dishes[old].name);
        else
            snprintf(text, sizeof text, "%s! %s %s", d->name, d->eaten, d->does);
        if (g->notice) {
            label(-320, TOUCH_UI ? 361 : 369, 0, GOLD, "%s", g->msg);
            if (old && old != c->which)
                label(-320, TOUCH_UI ? 387 : 400, 0, CREAM, "%s replaces %s.", d->name, dishes[old].name);
            else
                label(-320, TOUCH_UI ? 387 : 400, 0, CREAM, "%s    /    %s", d->name, d->does);
        } else
            paragraph(text, 52, 361, 536, CREAM);
        char foot[90];
        if (!panBook(g) && wantedNow(p, c->which)) {
            int who;
            orderToday(p, &who);
            snprintf(foot, sizeof foot, "A  Eat it     X  Send it to %s   +%d     B  Put it all back", hungry[who], d->coins);
        } else
            snprintf(foot, sizeof foot, "A  Eat it, until sunrise      B  Put it all back");
        label(-320, 436, 0, GOLD, "%s", foot);
    } else if (c->came == AN_OLD_FRIEND) {
        snprintf(text, sizeof text, "It's %s! You could do that one with your eyes shut. It'll keep in your pack.", item(c->which)->name);
        paragraph(g->notice ? g->msg : text, 52, 361, 536, g->notice ? GOLD : CREAM);
        label(-320, 436, 0, GOLD, "A  Keep it      B  Put it all back");
    } else {
        paragraph(sludges[c->which], 52, 361, 536, CREAM);
        label(-320, 436, 0, GOLD, "A  Try something else");
    }
}
void stewPanel(const Game *g) {
    const Save *p = &g->p;
    const CookingPot *c = &g->stew;
    rect(0, 0, 640, 480, INK, 124);
    panel(23, 14, 594, 452);
    icon(48, 31, 30, c->page ? I_BOOK : I_STOVE, GOLD);
    bool home = homePot(p) && !c->page;
    label(90, 28, 1, GOLD, "%s", panBook(g) ? "Number Nine" : c->page ? "Cookbook" : home ? "The pot" : "The copper pot");
    if (home) {
        label(-248, 36, 0, TEAL, "Pack");
        label(-309, 36, 0, GOLD, "Home");
        if (TOUCH_UI) {
            if (!c->came) {
                touchButton(352,9,90,61,"Add",A);
                touchButton(449,9,148,61,"Use pantry",SPRINT);
            }
        } else {
            label(353, 36, 0, TEAL, "A  Add");
            label(440, 36, 0, GOLD, "L2  Use pantry");
        }
    } else
        label(420, 36, 0, TEAL, "%d of %d dishes", dishesKnown(p), DISHES);
    rect(48, 72, 545, 2, GOLD, 132);
    if (c->page)
        cookbook(g);
    else
        ingredients(g);
    rect(48, 358, 545, 1, MUTED, 110);
    if (c->came) {
        served(g);
        return;
    }
    int who, wanted = orderToday(p, &who), had = mealToday(p);
    if (g->notice)
        label(-320, TOUCH_UI ? 361 : 368, 0, GOLD, "%s", g->msg);
    else if (panBook(g))
        label(-320, TOUCH_UI ? 361 : 368, 0, GOLD, "%s", knowsDish(p, g->row + 1) ? "One pan. One meal for you." :
              "Learn this at the inn. Open the pot with Y.");
    else if (p->pot & ORDER_SENT)
        label(-320, TOUCH_UI ? 361 : 368, 0, TEAL, "Nobody else is hungry until tomorrow");
    else
        label(-320, TOUCH_UI ? 361 : 368, 0, GOLD, "%s would like %s   /   %d coins", hungry[who], dishes[wanted].name, dishes[wanted].coins);
    if (had)
        label(-320, TOUCH_UI ? 387 : 398, 0, TEAL, "Today: %s", dishes[had].does);
    else
        label(-320, TOUCH_UI ? 387 : 398, 0, MUTED, "%s", c->page ? cookTitle(p) : "A dish does you good until sunrise");
    if (!c->page)
        label(-320, 432, 0, CREAM, home ? "X  Take out     Y  Stir     R1  Cookbook     B  Back"
                                       : "A  Put in    X  Take out    Y  Stir    R1  Cookbook    B  Back");
}
