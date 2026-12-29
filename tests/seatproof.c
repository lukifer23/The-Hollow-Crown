#include "level.h"
#include "interface.h"
#include "textflow.h"
#include <assert.h>
#include <stdarg.h>
#include <stdlib.h>

// Use the actual page and packed font, with no device or GL calls. Check
// label against label and label against symbol, not just the right edge.
typedef struct { int x, y, w, h; char text[128]; } Piece;
static Piece ink[72];
static int used, layouts;
static Piece holder;
static void inside(int x, int y, int w, int h) {
    assert(x >= 0 && y >= 0 && w > 0 && h > 0 && x + w <= 640 && y + h <= 480);
}
static void place(int x, int y, int w, int h, const char *text) {
    inside(x, y, w, h);
    int l = y < 60 || y > 405 ? 14 : x < 250 ? 10 : 258;
    int r = y < 60 || y > 405 ? 626 : x < 250 ? 250 : 622;
    if (holder.w) {
        l = holder.x + 4;
        r = holder.x + holder.w - 4;
        if (y < holder.y || y + h > holder.y + holder.h)
            fprintf(stderr,"Vertical spill at %d for %s within %d..%d\n",y,text,holder.y,holder.y+holder.h);
        assert(y >= holder.y && y + h <= holder.y + holder.h);
    }
    if (x < l || x + w > r)
        fprintf(stderr, "At %d,%d width %d outside %d..%d: %s\n", x, y, w, l, r, text);
    assert(x >= l && x + w <= r);
    for (int i = 0; i < used; ++i) {
        const Piece *b = ink + i;
        if (x < b->x + b->w + 1 && b->x < x + w + 1 && y < b->y + b->h && b->y < y + h) {
            fprintf(stderr, "Portrait overlap at %d,%d: %s with %s\n", x, y, text, b->text);
            abort();
        }
    }
    assert(used < COUNT(ink));
    ink[used] = (Piece){.x=x, .y=y, .w=w, .h=h};
    snprintf(ink[used++].text, sizeof ink[0].text, "%s", text);
}
static void fitWords(int x, int y, int large, Color color, const char *text, ...) {
    (void)color;
    char words[256];
    va_list a;
    va_start(a, text);
    int len = vsnprintf(words, sizeof words, text, a);
    va_end(a);
    if (len <= 0)
        fprintf(stderr, "Empty portrait line at %d,%d\n", x, y);
    assert(len > 0 && (size_t)len < sizeof words);
    int w = textWidth(words, large);
    place(x < 0 ? -x - w / 2 : x, y, w, large ? 32 : 22, words);
}
static void bookLines(const char *s, int x, int y, int wide, Color c) {
    while (*s) {
        int n = lineSpan(s, wide);
        assert(n > 0);
        fitWords(x, y, 0, c, "%.*s", n, s);
        s = nextLine(s, n);
        y += 25;
    }
}
static void stamp(int x, int y, int w, int id, Color color) {
    (void)id;
    (void)color;
    place(x, y, w, w, "symbol");
}
#define rect(x,y,w,h,c,a) ((void)(c), (void)(a), inside(x,y,w,h))
#define panel inside
#define label fitWords
#define icon stamp
#define paragraph bookLines
#define showPortrait readPortrait
#include "../src/render/lookingglass.c"
#undef showPortrait
#undef panel
static void paperPanel(int x, int y, int w, int h) {
    inside(x,y,w,h);
    holder = (Piece){.x=x, .y=y, .w=w, .h=h};
}
#define panel paperPanel
#define escortPanel readEscort
#include "../src/render/boats.c"
#undef escortPanel
#undef paragraph
#undef icon
#undef label
#undef panel
#undef rect
static void readBoth(Game *g, int tab, int n) {
    for (int i = 0; i < n; ++i)
        for (int k = 0; k < 2; ++k) {
            g->portrait = (Portrait){.tab=tab, .row=i, .detail=k};
            if (tab == PORTRAIT_GEAR && k) {
                g->portrait.other = g->p.weapon && ownsArm(&g->p, armOf(gear[i].id));
                g->portrait.confirm = g->p.weapon && (g->portrait.other || g->p.weapon != gear[i].id);
            }
            used = 0;
            readPortrait(g);
            assert(used >= 14);
            layouts++;
            if (tab == PORTRAIT_GEAR) {
                Portrait chosen = g->portrait;
                g->portrait.confirm = false;
                for (int spare = 0; spare <= !!g->p.spare; ++spare) {
                    g->portrait.spare = spare;
                    for (int page = 1; page <= FIELD_STYLES + 1; ++page) {
                        g->portrait.study = page;
                        used = 0;
                        readPortrait(g);
                        assert(used >= 14);
                        layouts++;
                    }
                }
                g->portrait = chosen;
            }
            if (g->p.spare && !g->portrait.confirm) {
                g->portrait.spare = true;
                used = 0;
                readPortrait(g);
                assert(used >= 14);
                layouts++;
            }
        }
}
static void atCart(Game *g) {
    used = 0;
    readEscort(g);
    holder = (Piece){0};
    assert(used > 0);
    ++layouts;
}

static void cartWidths(void) {
    Game g = {.page = ESCORT_PAGE};
    Escort *e = &g.escort;
    for (int i = 0; i < SKILL_COUNT; ++i) {
        e->skill = i;
        e->mode = CART_LEAVES;
        atCart(&g);
        g.p.convoy = (PAPER_TRY | CART_SKILL) << i;
        atCart(&g);
        for (int n = 0; n < 2; ++n) {
            e->exercise = n;
            e->mode = CART_LESSON;
            e->message = CART_RETRY;
            atCart(&g);
        }
        e->message = 0;
        e->mode = CART_LEARNED;
        atCart(&g);
        e->mode = CART_NAMES;
        e->title = i + 1;
        atCart(&g);
    }
    for (int n = 0; n < 4; ++n) {
        g.p.convoy = DRIVER_NOTE | (BLUE_ROAD | RED_ROAD | RED_SMOOTH) * ((1 << n) - 1);
        for (int mode = CART_WELCOME; mode <= CART_RESULT; ++mode)
            for (int j = 0; j < 3; ++j) {
                *e = (Escort){.leg = n % WATCH_LEGS, .mode = mode, .choice = j, .armed = j == 1,
                             .length = 40, .connects = 4, .hurts = n, .first = true, .won = j != 2};
                if (mode != CART_WALK)
                    atCart(&g);
                else if (e->armed)
                    for (int phase = APPROACH_CART; phase <= SALUTE_STEP; ++phase) {
                        e->phase = phase;
                        atCart(&g);
                    }
                else
                    for (int r = 0; r < watchTurns(e->leg); ++r) {
                        e->turn = r;
                        atCart(&g);
                    }
            }
    }
}
void portraitWidths(void) {
    Game g = {.page=PORTRAIT_PAGE};
    Save *p = &g.p;
    p->hp = 100;
    readBoth(&g, PORTRAIT_SELF, 1);
    readBoth(&g, PORTRAIT_GEAR, 1);
    readBoth(&g, PORTRAIT_MAGIC, HANDS);
    readBoth(&g, PORTRAIT_SKILLS, SKILL_COUNT);
    readBoth(&g, PORTRAIT_ROAD, 5);
    p->xp = MAX_XP;
    p->gold = 9999;
    packName("Wwwwwwwwwwww", p->name);
    p->weapon = SWORD;
    p->flags = ARMED;
    p->maul = 1;
    p->arms = 255;
    p->pets = ON_SHOULDER | WALKIES;
    p->hold = OWL_BADGE;
    p->frost = FROST_KNOWN;
    p->deep = KNOWS_GLOW;
    readBoth(&g, PORTRAIT_MAGIC, HANDS);
    p->school = MET_CRESS;
    readBoth(&g, PORTRAIT_MAGIC, HANDS);
    p->school = SCHOOL_LESSONS | HAS_CUFF;
    for (int i = 0; i < noutfits; ++i) {
        p->outfit = outfits[i].id;
        readBoth(&g, PORTRAIT_SELF, sittingCount(p));
    }
    readBoth(&g, PORTRAIT_ROAD, 5);
    for (int i = 0; i < 2; ++i) {
        readBoth(&g, PORTRAIT_MAGIC, HANDS);
        for (int arm = 0; arm < weaponCount(p); ++arm) {
            p->weapon = gear[arm].id;
            readBoth(&g, PORTRAIT_GEAR, weaponCount(p));
        }
        p->arms |= 15 * ARM_READY;
        p->school |= ROLL_HANDS;
    }
    // A stored roll puts two commands on the first line of the footer.
    // Try the longest block reason, all five tabs and both sides of a roll.
    p->arms = 0;
    p->school = 0;
    p->weapon = SWORD;
    p->spare = tieRoll(p);
    assert(p->spare);
    g.fight.conflict = 1;
    readBoth(&g, PORTRAIT_GEAR, weaponCount(p));
    readBoth(&g, PORTRAIT_MAGIC, HANDS);
    readBoth(&g, PORTRAIT_SKILLS, SKILL_COUNT);
    readBoth(&g, PORTRAIT_ROAD, 5);
    readBoth(&g, PORTRAIT_SELF, sittingCount(p));
    cartWidths();
    printf("PASS portrait pages, two sizes of text, %d layouts\n", layouts);
}
