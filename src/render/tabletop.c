#include "interface.h"
#if defined(__APPLE__)
#include "DFPanels.h"
#endif
#include <stdio.h>

// The round table, from above. Everything here has room round it, because it's
// played on a small screen by people who are leaning on each other.
enum { FELT = 0x2f6b66, FELTDARK = 0x285c58, CRATE = 0xb07a48, CRATELIT = 0xcf9a60, CRATEDARK = 0x6a4230, APPLERED = 0xe0463c, APPLEGREEN = 0x9ccc4e };
static const struct {
    int icon;
    Color c;
} faces[] = {{I_BELL, 0xd9922e}, {I_FISH, 0x2f86b8}, {I_MOON, 0x6a5ab0}, {I_HEART, 0xd8485a}, {I_LEAF, 0x4e9a48}, {I_CROWN, 0xb8862a}, {I_TEA, 0x2f8f86}, {I_PAW, 0x9a5a3a}, {I_HOME, 0xc0603a}, {I_SUN, 0xe08a2a}};
_Static_assert(COUNT(faces) >= MANY_CARDS / 2, "a face for every pair");

static void round12(float x, float y, float r, Color c, int alpha) {
    for (int i = 1; i < 11; i++) {
        float a = i * PI / 6, b = a + PI / 6;
        inkFace((Point){x + r, y}, (Point){x + r * cosf(a), y + r * sinf(a)}, (Point){x + r * cosf(b), y + r * sinf(b)}, c, alpha);
    }
}
static void apple(float x, float y, float r, int whose) { // Red ones have a star and green ones have a stripe, so nobody has to go by color
    bool red = whose == YOURS;
    round12(x, y, r, red ? APPLERED : APPLEGREEN, 255);
    round12(x - .3f * r, y - .34f * r, .24f * r, red ? 0xff9a8a : 0xe2f5a8, 255);
    if (red) {
        inkFace((Point){x, y - .3f * r}, (Point){x + .42f * r, y + .42f * r}, (Point){x - .42f * r, y + .42f * r}, 0xffe08a, 255);
        inkFace((Point){x, y + .68f * r}, (Point){x - .42f * r, y - .04f * r}, (Point){x + .42f * r, y - .04f * r}, 0xffe08a, 255);
    } else
        for (int k = 0; k < 2; k++)
            rect((int)(x - .55f * r), (int)(y + (.02f + .34f * k) * r), (int)(1.1f * r), (int)fmaxf(2, .14f * r), 0x44722c, 255);
    rect((int)x - 1, (int)(y - 1.22f * r), 3, (int)(.36f * r), 0x5a3a28, 255);
}
static void heading(const char *title, const char *more, Color c) {
    int width=640;
#if defined(DF_IOS_PORT)
    if (TOUCH_UI) width=touchWidth();
#endif
    panel(16, 12, width-32, 52);
    label(38, 23, 1, GOLD, "%s", title);
    label(width-36-textWidth(more, 0), 30, 0, c, "%s", more);
}
static void foot(const Game *g, const char *keys) {
    if (!TOUCH_UI) rect(16, 432, 608, 36, INK, 241);
    if (TOUCH_UI && g->notice) {
        rect(80,65,480,35,INK,232);
        drawText(-320,70,0,GOLD,g->msg,452);
    }
    label(-320,438,0,g->notice ? GOLD : CREAM,"%s",g->notice && !TOUCH_UI ? g->msg : keys);
}
static void menu(const Game *g) {
    static const char *const names[MENU_LINES] = {"A jigsaw", "Pairs", "More pairs", "Apples"};
    static const char *const words[MENU_LINES] = {"Sixteen pictures of things you've really done. Swap the pieces until they're all home. It goes on the wall.",
                                                  "Twelve cards, face down. Turn over two. If they match, they stay.", "The same, with twenty. It's harder than it sounds.",
                                                  "Drop apples in the crate. Four of yours in a row, any way you like, and you win."};
    static const int marks[MENU_LINES] = {I_SUN, I_HEART, I_BELL, I_PEOPLE};
    const Save *p = &g->p;
    char more[48];
    snprintf(more, sizeof more, "%d of %d on the wall", picturesHung(p), JIGSAWS);
    heading("The round table", more, TEAL);
#if defined(__APPLE__)
    if (TOUCH_UI) {
        int done=(picturesHung(p)==JIGSAWS)<<MENU_JIGSAW |
                 (!!(p->games&PAIRED))<<MENU_PAIRS |
                 (!!(p->games&(PAIRED<<1)))<<MENU_MORE_PAIRS |
                 (!(~p->games&(7u*BEATEN)))<<MENU_APPLES;
        dfTableChoices(g,MENU_LINES,marks,names,NULL,words[g->row],done);
        return;
    }
#endif
    panel(62, 88, 516, 314);
    for (int i = 0; i < MENU_LINES; i++) {
        int y = 106 + 46 * i;
        bool hot = g->row == i, done = i == MENU_JIGSAW ? picturesHung(p) == JIGSAWS : i == MENU_APPLES ? !(~p->games & 7u * BEATEN) : p->games & (i == MENU_PAIRS ? PAIRED : PAIRED << 1);
        if (hot)
            rect(76, y - 5, 488, 40, SELECTED, 255);
        icon(90, y, 28, marks[i], hot ? GOLD : CREAM);
        label(136, y + 3, 1, hot ? GOLD : CREAM, "%s", names[i]);
        touchRegion(76,y-5,488,44,i,0,0);
        touchName(names[i]);
        if (done)
            icon(526, y + 2, 24, I_CHECK, TEAL);
    }
    rect(84, 296, 472, 1, GOLD, 145);
    paragraph(words[g->row], 90, 312, 460, CREAM);
    foot(g, "A   Play          B   Get up");
}
static void pictures(const Game *g) {
    const Save *p = &g->p;
    char more[48];
    snprintf(more, sizeof more, "%d to choose from", jigsawsKnown(p));
    heading("Which picture?", more, TEAL);
    panel(16, 76, 608, 302);
    for (int i = 0; i < JIGSAWS; i++) {
        int x = 34 + 73 * (i % 8), y = 92 + 142 * (i / 8);
        bool hot = g->row == i, known = jigsawKnown(p, i);
        rect(x - 3, y - 3, 66, 77, hot ? GOLD : 0x40556a, 255);
        if (!known) {
            rect(x, y, 60, 71, 0x223a4c, 255);
            icon(x + 17, y + 22, 26, I_LOCK, MUTED);
        }
        touchRegion(x-3,y-3,66,77,i,0,0);
        touchName(known ? jigsaws[i].name : "Locked picture");
        if (pictureHung(p, i))
            icon(x + 18, y + 82, 24, I_CHECK, TEAL);
    }
    for (int i = 0; i < JIGSAWS; i++)
        if (jigsawKnown(p, i))
            drawChapterAt(34 + 73 * (i % 8), 92 + 142 * (i / 8), 60, 71, jigsaws[i].plate);
    panel(16, TOUCH_UI ? 371 : 388, 608, 38);
    bool known = jigsawKnown(p, g->row);
    label(-320, TOUCH_UI ? 378 : 396, 0, known ? GOLD : MUTED, "%s", known ? jigsaws[g->row].name : "Something that you haven't done yet");
    foot(g, "A   Tip out the pieces          B   Back");
}
static void jigsaw(const Game *g) {
    const TableTop *t = &g->table;
    const int AT=TOUCH_UI ? 46 : 38, TOP=78, WIDE=TOUCH_UI ? 70 : 74, HIGH=TOUCH_UI ? 81 : 86;
    char more[48];
    snprintf(more, sizeof more, "%d of %d home", t->homes, JIGSAW_PIECES);
    heading(jigsaws[t->picture].name, t->finished ? "Finished!" : more, t->finished ? GOLD : TEAL);
    rect(AT - 10, TOP - 8, 4 * WIDE + 20, 4 * HIGH + 16, 0x4a2f30, 255);
    rect(AT - 5, TOP - 4, 4 * WIDE + 10, 4 * HIGH + 8, FELT, 255);
    jigsawSheet(AT, TOP, WIDE, HIGH, jigsaws[t->picture].plate, JIGSAW_SIDE, t->order, 3);
    if (TOUCH_UI && !t->finished)
        for (int i=0; i<JIGSAW_PIECES; i++) {
            char name[32];
            snprintf(name,sizeof name,"Piece %d",i+1);
            touchCell(AT+i%4*WIDE,TOP+i/4*HIGH,WIDE,HIGH,TOUCH_PIECE,i,A);
            touchName(name);
        }
    if (!t->finished)
        for (int k = 0; k < 2; k++) {
            int i = k ? t->spot : t->held;
            if (i < 0)
                continue;
            int x = AT + i % 4 * WIDE, y = TOP + i / 4 * HIGH;
            Color c = k ? CREAM : GOLD;
            for (int e = 0; e < 2; e++) {
                rect(x, y + e * (HIGH - 5), WIDE, 5, c, 255);
                rect(x + e * (WIDE - 5), y, 5, HIGH, c, 255);
            }
        }
    panel(366, 74, 258, TOUCH_UI ? 336 : 346);
    label(-495, 86, 0, CREAM, "On the lid");
    rect(424, 114, 142, 162, GOLD, 255);
    drawChapterAt(427, 117, 136, 156, jigsaws[t->picture].plate);
    paragraph(t->finished   ? "Every piece is home. It goes in the frame, and the frame goes on the wall."
              : t->held >= 0 ? "Now pick where it goes, and the two pieces swap."
              : t->homes > 11 ? "Nearly! Only the awkward ones left. It's always the awkward ones."
                              : "Pick a piece, then pick another. Pieces that are home lose their gaps.",
              386, 292, 222, t->finished ? GOLD : CREAM);
    foot(g, t->finished ? "B   Choose another" : t->held >= 0 ? "A   Swap          B   Put it down" : "A   Pick up          B   Stop for now");
}
static void pairs(const Game *g) {
    const TableTop *t = &g->table;
    bool few = t->cards == FEW_CARDS;
    int wide = few ? 4 : 5, high = t->cards / wide, w = few ? 96 : 84, h = few ? 106 : 80, x0 = 320 - (wide * w) / 2, y0 = (TOUCH_UI ? 71 : 78) + (350 - high * h) / 2;
    char more[48];
    snprintf(more, sizeof more, "%d of %d pairs", t->found / 2, t->cards / 2);
    heading(few ? "Pairs" : "More pairs", more, TEAL);
    rect(16, 74, 608, 350, FELTDARK, 255);
    rect(24, 82, 592, 334, FELT, 255);
    for (int i = 0; i < t->cards; i++) {
        int x = x0 + i % wide * w + 6, y = y0 + i / wide * h + 5, cw = w - 12, ch = h - 10;
        if (TOUCH_UI && !t->finished && !t->faceUp[i]) {
            char name[32];
            snprintf(name,sizeof name,"Card %d",i+1);
            touchCell(x-5,y-4,cw+10,ch+8,TOUCH_PIECE,i,A);
            touchName(name);
        }
        if (i == t->spot && !t->finished)
            rect(x - 5, y - 5, cw + 10, ch + 10, GOLD, 255);
        if (!t->faceUp[i]) { // The backs all match. That's rather the point
            rect(x, y, cw, ch, 0xa8443c, 255);
            rect(x + 5, y + 5, cw - 10, ch - 10, 0xc95c4a, 255);
            icon(x + cw / 2 - 11, y + ch / 2 - 11, 22, I_BLOOM, 0xffd9a0);
            continue;
        }
        bool asking = i == t->first || i == t->second;
        rect(x, y, cw, ch, asking ? CREAM : 0xdcebcf, 255);
        icon(x + cw / 2 - 24, y + ch / 2 - 24, 48, faces[t->card[i]].icon, faces[t->card[i]].c);
    }
    if (t->finished) {
        panel(130, 196, 380, 92);
        label(-320, 210, 1, GOLD, "All of them!");
        label(-320, 250, 0, CREAM, "It took you %d goes", t->turns);
    }
    foot(g, t->finished ? "A   Deal again          B   Stop" : "A   Turn one over          B   Stop");
}
static void players(const Game *g) {
    static const char *const words[APPLE_PLAYERS] = {"He isn't really playing. He likes pushing things off the edge, and the crate happens to be there.",
                                                     "Pip's quick, and sees nearly everything. Nearly.", "Velvet comes up from under the rug for this. Velvet has had three hundred years to practice."};
    static const char *const how[APPLE_PLAYERS] = {"Gentle", "Good", "Very good"};
    heading("Who's playing?", "Apples in a crate", TEAL);
#if defined(__APPLE__)
    if (TOUCH_UI) {
        const int icons[APPLE_PLAYERS]={I_PAW,I_HAMMER,I_LAMP};
        dfTableChoices(g,APPLE_PLAYERS,icons,applePlayers,how,words[g->row],g->p.games/BEATEN);
        return;
    }
#endif
    panel(62, 88, 516, 270);
    for (int i = 0; i < APPLE_PLAYERS; i++) {
        int y = 108 + 48 * i;
        if (g->row == i)
            rect(76, y - 6, 488, 42, SELECTED, 255);
        icon(90, y, 28, i == CLAUDE_PLAYS ? I_PAW : i == PIP_PLAYS ? I_HAMMER : I_LAMP, g->row == i ? GOLD : CREAM);
        label(136, y + 3, 1, g->row == i ? GOLD : CREAM, "%s", applePlayers[i]);
        label(370, y + 8, 0, MUTED, "%s", how[i]);
        touchRegion(76,y-6,488,44,i,0,0);
        touchName(applePlayers[i]);
        if (g->p.games & (unsigned)BEATEN << i)
            icon(526, y + 2, 24, I_CHECK, TEAL);
    }
    rect(84, 256, 472, 1, GOLD, 145);
    paragraph(words[g->row], 90, 272, 460, CREAM);
    foot(g, "A   Sit down          B   Back");
}
static const char *remark(const TableTop *t) {
    static const char *const going[APPLE_PLAYERS][4] = {
        {"Claude looks at you. Then he looks at the apple. Then, still looking at you, he pushes it.", "Claude has put his whole foot in the crate.", "He washes one ear. It might be a trick.", "Prrrp."},
        {"\"I've got a plan,\" says Pip. \"I'm not telling you. It's a good one, though.\"", "\"Ooh. Hang on. Ooooh.\"", "\"You weren't meant to see that!\"", "\"Is it my go? It's ALWAYS my go when I'm not looking.\""},
        {"Velvet turns the apple round twice before choosing.", "\"Interesting,\" says Velvet. \"Oh, VERY interesting.\"", "\"I once played this with a king. He sulked for a week.\"", "Velvet hums. It isn't clear whether that's good."}};
    static const char *const won[APPLE_PLAYERS] = {"Four in a row! Claude gets down and sits in the empty bowl.", "Four in a row! \"I KNEW you'd do that,\" says Pip. \"I just knew it a bit late.\"",
                                                   "Four in a row! \"Well, well,\" says Velvet. \"I shall be thinking about that all night. Thank you!\""};
    static const char *const lost[APPLE_PLAYERS] = {"That's four of his. He's got no idea. You could just not tell him.", "\"Four! Look! FOUR!\" Pip does a small dance, then helps you put the apples back.",
                                                    "\"Four,\" says Velvet, very kindly. \"You nearly had me on the left there. Again?\""};
    if (t->over == YOURS)
        return won[t->rival];
    if (t->over == THEIRS)
        return lost[t->rival];
    if (t->over)
        return "The crate's full, and nobody's got four. You both win. You both get an apple.";
    return going[t->rival][t->line / 3 % 4];
}
static void apples(const Game *g) {
    const TableTop *t = &g->table;
    const int AT=TOUCH_UI ? 22 : 34, TOP=TOUCH_UI ? 103 : 116, CELL=50;
    int col=TOUCH_UI ? 60 : 50;
#if defined(DF_IOS_PORT)
    if (TOUCH_UI && col<appleDisplay.minTap) col=appleDisplay.minTap;
#endif
    unsigned long long four = 0;
    if (t->over == YOURS || t->over == THEIRS)
        rowOfFour(t->crate, t->over, &four);
    char title[48];
    snprintf(title, sizeof title, "Apples with %s", applePlayers[t->rival]);
    heading(title, t->over == YOURS ? "You won!" : t->over == THEIRS ? "Good game" : t->over ? "Everybody wins" : t->turn == YOURS ? "Your go" : "Thinking...", t->over == YOURS ? GOLD : TEAL);
    rect(AT - 14, TOP - 10, 7 * col + 28, 6 * CELL + 20, CRATEDARK, 255);
    for (int y = 0; y < 6; y++)
        rect(AT - 8, TOP + CELL * y + 2, 7 * col + 16, CELL - 4, y % 2 ? CRATE : CRATELIT, 255);
    for (int i = 0; i < APPLES_WIDE * APPLES_HIGH; i++) {
        float x = AT + col * (i % 7 + .5f), y = TOP + CELL * (5 - i / 7 + .5f);
        if (four >> i & 1)
            round12(x, y, 24, GOLD, 255);
        round12(x, y, 20, 0x4a2c26, 255);
        if (t->crate[i] && !(i == t->landed && t->fall))
            apple(x, y, 17, t->crate[i]);
    }
    if (TOUCH_UI && !t->over && !t->fall && t->turn == YOURS)
        for (int i=0; i<APPLES_WIDE; i++) {
            char name[32];
            snprintf(name,sizeof name,"Column %d",i+1);
            touchCell(AT+i*col,TOP-35,col,6*CELL+35,TOUCH_COLUMN,i,A);
            touchName(name);
        }
    if (t->fall) // On its way down
        apple(AT + col * (t->landed % 7 + .5f), TOP + CELL * (5 - t->landed / 7 + .5f) - 10.f * t->fall, 17, t->crate[t->landed]);
    else if (!t->over && t->turn == YOURS) {
        apple(AT + col * (t->column + .5f), TOP - 28 + (g->opt.steady ? 0 : 2 * sinf(g->poseTime * DT * 5)), 14, YOURS);
        rect(AT + col * t->column + 8, TOP - 9, col - 16, 3, GOLD, 255);
    }
#if defined(__APPLE__)
    if (TOUCH_UI) {
        int left=AT+APPLES_WIDE*col+20,w=touchWidth()-left-8;
        panel(left,74,w,332);
        for (int k=0;k<2;k++) {
            apple(left+27,105+42*k,14,k ? THEIRS : YOURS);
            drawText(left+52,94+42*k,0,CREAM,k ? applePlayers[t->rival] : "You",w-62);
        }
        rect(left+12,174,w-24,1,GOLD,145);
        dfPanelWrap(left+12,187,w-24,8,remark(t),t->over ? GOLD : CREAM);
        if (t->finished) foot(g,"A   Again!          B   Stop");
        else if (t->fall || t->turn!=YOURS) foot(g,"B   Stop");
        else foot(g,"A   Drop it          B   Stop");
        return;
    }
#endif
    panel(412, 74, 212, 350);
    for (int k = 0; k < 2; k++) {
        apple(442, 108 + 42 * k, 14, k ? THEIRS : YOURS);
        label(468, 98 + 42 * k, 0, CREAM, "%s", k ? applePlayers[t->rival] : "You");
    }
    rect(430, 180, 176, 1, GOLD, 145);
    paragraph(remark(t), 430, 194, 180, t->over ? GOLD : CREAM);
    foot(g, t->finished ? "A   Again!          B   Stop" : "Left / Right   Choose          A   Drop it          B   Stop");
}
void gamesPanel(const Game *g) {
    switch (g->table.at) {
    case TABLE_PICTURES:
        pictures(g);
        break;
    case TABLE_JIGSAW:
        jigsaw(g);
        break;
    case TABLE_PAIRS:
        pairs(g);
        break;
    case TABLE_PLAYERS:
        players(g);
        break;
    case TABLE_APPLES:
        apples(g);
        break;
    default:
        menu(g);
    }
}

// The book of colors. The room's behind it, changing as you turn the pages.
void swatchPanel(const Game *g) {
    static const char *const words[SNUG_CHOICES] = {"The door at the front of the cottage. You can see it from the bell.", "It's on the very top of the tower, where only birds and dragons look.", "All the way round the Snug.",
                                                    "The curtains, the lamps and the rug. They like to match.", "Both of the armchairs by the fire."};
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfSwatchBook(g,words[g->row]);
        return;
    }
#endif
    panel(16, 226, 608, 200);
    for (int k = 0; k < SNUG_CHOICES; k++) {
        int y = 236 + 28 * k, now = snugColor(&g->p, k);
        bool hot = g->row == k;
        if (hot)
            rect(26, y - 1, 588, 27, SELECTED, 255);
        label(42, y + 2, 0, hot ? GOLD : CREAM, "%s", choiceNames[k]);
        touchRegion(26,y-1,150,28,k,0,0);
        touchName(choiceNames[k]);
        for (int c = 0; c < SNUG_COLORS; c++) {
            touchCell(180+38*c,y-1,38,28,TOUCH_SWATCH,k*SNUG_COLORS+c,0);
            touchName(choiceColors[k][c]);
            if (c == now)
                rect(186 + 38 * c - 3, y + 1, 32, 23, hot ? GOLD : CREAM, 255);
            rect(186 + 38 * c, y + 4, 26, 17, choiceInk(k, c), 255);
        }
        label(436, y + 2, 0, hot ? GOLD : TEAL, "%s", choiceColors[k][now]);
    }
    rect(34, 382, 572, 1, GOLD, 145);
    paragraph(words[g->row], 42, 390, 560, CREAM);
    foot(g, "Left / Right   Change it          B   Close the book");
}
