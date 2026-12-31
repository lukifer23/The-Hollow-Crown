#include "dungeon.h"
#include "interface.h"
#include "earnings.h"
#include <stdio.h>
#include <string.h>

// The page on the left is a working model. Instructions, and a single
// step of help if asked for, fit along its right edge even at 480 wide.
static const int emblem[] = {I_SPARK, I_SUN, I_LEAF};
static const Color paint[] = {0x99e6ff, 0xffd06a, 0xc3e978};
static const char *const exercises[] = {"Joss's paper fleet", "Tuck's best pans",
                                        "Cress's little cloud"};
static const char *const catches[] = {"The hidden catch", "The hot catch", "The missing tooth"};
static const char *const ways[][2] = {
    {"Open hand", "Cold seal"}, {"Beacon", "Flash"}, {"Shelter", "Long roots"}};
static const char *const choices[][2] = {
    {"Wide sweep. Cool the vent from farther away for four seconds.",
     "Narrow sweep. Chill lasts longer. Cool the vent for six seconds up close."},
    {"Leave a beacon for nine seconds. A long light to follow home in the dark.",
     "Short light. Dazzle lasts longer and Whorl gives you more time to strike."},
    {"Catch nearby foes. Halve the next blow within 2.5 seconds.",
     "Reach six paces. Hold foes longer but lose the shelter."}};
static const char *bindingWords(unsigned k, int hand) {
    if (hand == ICE_HAND)
        return "Block to chill the attacker for 2.5 s.";
    if (hand == BRIGHT_HAND)
        return k & BRIEF_GLOW ? "Block to leave a light here for 2.5 s."
                              : "Block to leave a light here for 9 s.";
    return "Block to halve the next hit within 2.5 s.";
}
static const char *const gestures[] = {"L1 + A", "L1 + Y", "L1 + stick click"};
static const char *const teachers[] = {
    "In Bellbough, find Joss's rain tub. Try the paper boats east of it.",
    "At Hushwater, look south of Tuck. Light can turn a corner in a pan.",
    "By the nursery door. Cress keeps a little cloud in the seed bed."};
static const char *const fieldwork[] = {
    "Face a foe to chill it. Or cool the hot pipe in Emberfall, then reach in with A.",
    "Dazzle foes or look for Tuck's footprints. Try the south wall of the Midnight Kitchen.",
    "Raise roots to hold foes. Find a pip by the Windmere honeycomb. Give it Glow first."};
static int way(unsigned k, int hand) {
    return (k & (LONG_FROST << hand)) != 0;
}
static void heading(const char *title) {
    panel(18, 10, 604, 55);
    label(-320, 21, 1, GOLD, "%s", title);
}
static void keys(const char *line) {
    panel(13, 425, 614, 44);
    label(-320, 434, 0, CREAM, "%s", line);
}
static void card(const char *title, const char *copy, const char *help) {
    heading(title);
    panel(20, 275, 600, 141);
    paragraph(copy, 39, 288, 562, CREAM);
    keys(help);
}
static void mark(int x, int y, int id, Color c) {
    icon(x - 14, y - 14, 28, id, c);
}
static void arrow(int x, int y, int sign, Color c) {
    rect(x - 9, y - 2, 18, 5, c, 255);
    inkFace((Point){x + 15 * sign, y}, (Point){x + 3 * sign, y - 10}, (Point){x + 3 * sign, y + 10},
            c, 255);
}
static void beamBoard(const Millrace *m) {
    Beam b;
    millBeam(m, &b);
    int active = TOUCH_UI && m->hint ? mirrorHint(m) : m->row;
    int count = mirrorCount(m), chosen = mirrorCell(m, active);
    int pitch = TOUCH_UI ? 60 : 51;
    int half = pitch / 2;
    for (int i = 0; i < GLASS_CELLS; i++) {
        int x = 60 + i % 6 * pitch, y = (TOUCH_UI ? 78 : 112) + i / 6 * pitch;
        bool selected = i == chosen;
        rect(x - half + 1, y - half + 1, 2 * half - 1, 2 * half - 1, selected ? GOLD : b.face[i] ? 0x688591 : 0x24374b, 255);
        rect(x - half + 5, y - half + 5, 2 * half - 9, 2 * half - 9, selected ? 0x663e3a : 0x19293b, 255);
        for (int j = 0; j < 4; j++)
            if (b.show[i] & (1 << j)) {
                int u = j == 3 ? -half : 0, v = j == 0 ? -half : 0;
                rect(x + u - 3, y + v - 3, j % 2 ? half+6 : 7, j % 2 ? 7 : half+6, 0xf6a440, 255);
                rect(x + u - 1, y + v - 1, j % 2 ? half+3 : 3, j % 2 ? 3 : half+3, 0xfff9b9, 255);
            }
        if (b.face[i]) {
            int s = b.face[i] == 1 ? -1 : 1;
            Point p = {x - 14, y - 14 * s}, q = {x + 14, y + 14 * s}, a = {p.x - 5 * s, p.z + 5},
                  d = {q.x - 5 * s, q.z + 5};
            inkFace(p, q, a, 0xfcfaff, 255);
            inkFace(a, d, q, 0x9fdce8, 255);
            rect(x - 17, y - 14 * s - 3, 7, 7, TEAL, 255);
            rect(x + 11, y + 14 * s - 3, 7, 7, TEAL, 255);
        }
    }
#if defined(__APPLE__)
    if (TOUCH_UI) {
        for (int j=0;j<count;++j) {
            int cell=mirrorCell(m,j);
            touchCell(30+pitch*(cell%6),48+pitch*(cell/6),pitch,pitch,TOUCH_PAN,j,A);
            char name[32];
            snprintf(name,sizeof name,"Turn pan %d",j+1);
            touchName(name);
            const char *tilt=b.face[cell]==1 ? "Rising right" : "Falling right";
            char state[48];
            snprintf(state,sizeof state,"%s%s",m->hint && j==active ? "Turn this mirror. " : "",tilt);
            touchStatus(state,active==j);
        }
        arrow(19,78+4*pitch,1,GOLD);
        mark(m->race ? 404 : 300,m->race ? 78 : 30,I_SPARK,TEAL);
        drawText(-513,53,0,GOLD,m->race ? catches[0] : exercises[BRIGHT_HAND],185);
        label(-513,104,0,TEAL,"Pan %d of %d",active+1,count);
        paragraph("Tap a mirror to turn it. Guide the beam from the arrow to the star.",420,150,184,CREAM);
        if (m->hint) {
            paragraph("Turn the gold mirror.",420,307,184,GOLD);
        }
        return;
    }
#endif
    arrow(22, 112 + 4 * 51, 1, GOLD);
    mark(m->race ? 355 : 264, m->race ? 112 : 77, I_SPARK, TEAL);
    label(376, 96, 0, GOLD, "Pan %d of %d", m->row + 1, count);
    paragraph("Move to a pan. Turn it to bend the beam.", 376, 134, 218, CREAM);
    label(376, 239, 0, CREAM, "A    Turn pan");
    label(376, 272, 0, CREAM, "Left / Right");
    label(376, 298, 0, CREAM, "Pick a pan");
}
// Each row represents one length of the race. The path is left intact
// behind the boat or shoot so an undo is easy to understand.
static void fiveChannels(const Millrace *m) {
    int n = runLength(m), step = m->step;
    bool cold = m->hand == ICE_HAND;
    int high = n > 4 ? 37 : 55;
    int y0 = 377;
    int x0 = TOUCH_UI ? 67 : 75, wide = TOUCH_UI ? 60 : 56;
    for (int j = 0; j < n; j++) {
        int y = y0 - (j + 1) * high;
        int stakes = stakesAt(m, j), pool = poolAt(m, j);
        if (j == step)
            rect(33, y - high / 2, 308, high, GOLD, 255);
        for (int i = 0; i < 5; i++) {
            int x = x0 + wide * i;
            bool shut = stakes & (1 << i);
            Color back = shut ? 0x5c3835 : cold ? 0x255c76 : 0x235550;
            if (j == step && !shut)
                back = cold ? 0x347c99 : 0x337068;
            rect(x - 26, y - high / 2 + 2, 53, high - 4, back, 255);
            if (shut) {
                rect(x - 14, y - 9, 29, 17, 0xbb7351, 255);
                rect(x - 9, y - 7, 4, 12, GOLD, 255);
                rect(x + 6, y - 7, 4, 12, GOLD, 255);
            } else if (pool == i) {
                inkFace((Point){x, y - 14}, (Point){x - 10, y + 4}, (Point){x + 10, y + 4},
                        0xaeeaff, 255);
                rect(x - 8, y + 3, 17, 7, 0x82daff, 255);
            } else if (cold)
                arrow(x, y, flowAt(m, j), j == step ? CREAM : 0x83b7d0);
        }
        if (j == step) {
            // Bracket this row. An arrow here can point against the water.
            rect(30, y - 10, 5, 20, CREAM, 255);
            rect(339, y - 10, 5, 20, CREAM, 255);
        }
    }
    for (int j = 0; j < step; j++) {
        int from = x0 + wide * m->record[j], to = x0 + wide * m->record[j + 1], y = y0 - j * high;
        Color c = cold ? 0xeafaff : paint[GREEN_HAND];
        Point a = {from - 4, y}, b = {from + 4, y}, p = {to - 4, y - high}, q = {to + 4, y - high};
        inkFace(a, b, p, c, 255);
        inkFace(p, b, q, c, 255);
        mark(to, y - high, cold && m->move[j] & A ? I_SPARK : cold ? I_RUSH : I_LEAF, c);
    }
    int px = x0 + wide * m->at, py = y0 - high * step;
    rect(px - 19, py - 16, 39, 33, INK, 255);
    if (cold) {
        inkFace((Point){px + 1, py - 13}, (Point){px + 1, py + 3}, (Point){px + 15, py + 3}, CREAM,
                255);
        inkFace((Point){px - 15, py + 5}, (Point){px + 16, py + 5}, (Point){px, py + 13}, GOLD,
                255);
        rect(px - 3, py - 12, 3, 18, GOLD, 255);
    } else
        mark(px, py, I_LEAF, paint[GREEN_HAND]);
    int flag = x0 + rillFlag(m) * wide, top = y0 - n * high - high / 2 - 23;
    rect(flag - 3, top - 4, 5, 27, GOLD, 255);
    inkFace((Point){flag + 2, top - 4}, (Point){flag + 2, top + 15}, (Point){flag + 23, top + 6},
            RUST, 255);
#if defined(__APPLE__)
    if (TOUCH_UI) {
        label(363,88,0,GOLD,"%s  %d / %d",cold ? "Boat" : "Root",step,n);
        paragraph(cold ? "Tap ahead to freeze the current or follow the arrow to drift." :
                  "Tap the next row. Avoid posts and collect the drops.",363,122,242,CREAM);
        if (step<n) {
            const int acts[]={LEFT,A,RIGHT,X};
            const char *names[]={"Left","Ahead","Right","Drift"};
            for (int j=0;j<4;++j) {
                if (cold ? j==0 || j==2 : j==3) continue;
                int lane=rillAim(m,step,m->at,acts[j]);
                int column=cold ? j==3 : j, width=cold ? 120 : 78;
                int left=360+column*(width+6);
                touchButton(left,254,width,60,names[j],acts[j]);
                if ((unsigned)lane>=5) continue;
                int x=x0+wide*lane, y=y0-(step+1)*high;
                rect(x-25,y+high/2-6,51,4,rillBlock(m,step,lane) ? RUST : TEAL,255);
                touchCell(x-30,y-30,60,60,TOUCH_ACTION,0,acts[j]);
                touchName(names[j]);
            }
        }
        return;
    }
#endif
    label(366, 94, 0, GOLD, "%s  %d / %d", cold ? "Boat" : "Root", step, n);
    paragraph(cold ? "Follow the arrows or go straight on ice. Reach the flag."
                   : "Bend around the posts. A drop must be caught in its own row.",
              366, 129, 231, CREAM);
    if (step == n) {
        label(366, 264, 0, GOLD, "Try another channel.");
    } else if (cold) {
        int drift = rillAim(m, step, m->at, X);
        int block = rillBlock(m, step, drift);
        bool post = rillBlock(m, step, m->at) == RILL_POST;
        label(366, 249, 0, post ? RUST : CREAM, "A    %s", post ? "Ice hits posts" : "Ice ahead");
        const char *ride = drift < m->at ? "Drift left" : "Drift right";
        label(366, 279, 0, block ? RUST : CREAM, "X    %s",
              block == RILL_POST ? "Drift hits posts" : block == RILL_BANK ? "Drift hits bank" : ride);
    } else {
        label(366, 249, 0, CREAM, "A    Straight");
        label(366, 279, 0, CREAM, "Left / Right    Bend");
    }
    label(366, 309, 0, CREAM, "Up    Undo");
}
static void waterTable(const Millrace *m) {
    rect(8, 4, 624, 472, INK, 240);
    panel(15, 10, 610, 405);
#if defined(__APPLE__)
    if (TOUCH_UI && m->hand==BRIGHT_HAND) {
        beamBoard(m);
        touchButton(70,414,170,60,"Hint",Y);
        touchButton(246,414,142,60,"Reset",R);
        touchButton(394,414,170,60,"Leave",B);
        return;
    }
#endif
    mark(57, 42, emblem[m->hand], paint[m->hand]);
    label(-320, 26, 1, GOLD, "%s",
          m->race ? catches[m->hand == BRIGHT_HAND ? 0
                            : m->hand == ICE_HAND  ? 1
                                                   : 2]
                  : exercises[m->hand]);
    if (m->hand == BRIGHT_HAND)
        beamBoard(m);
    else
        fiveChannels(m);
#if defined(__APPLE__)
    if (TOUCH_UI) {
        const char *hint=millGuide(m);
        if (m->message==RILL_END || (!m->message && (m->hint==UP || m->step==runLength(m))))
            hint="Undo one move.";
        else if (!m->message && m->hint)
            hint=m->hint==X ? "Drift with the current." : m->hint==LEFT ? "Bend left." :
                 m->hint==RIGHT ? "Bend right." : "Go straight ahead.";
        touchBox(354,324,262,82,8,0x1c3b48,243);
        paragraph(hint,365,331,241,m->message ? RUST : m->hint ? GOLD : TEAL);
        if (m->step) touchButton(34,414,134,60,"Undo",UP);
        touchButton(174,414,146,60,"Hint",Y);
        touchButton(326,414,134,60,"Reset",R);
        touchButton(466,414,140,60,"Leave",B);
        return;
    }
#endif
    rect(355, 340, 251, 64, 0x1c3b48, 255);
    paragraph(millGuide(m), 366, 345, 230, m->message ? RUST : m->hint ? GOLD : TEAL);
    keys("Y   One hint      R1   Reset      B   Leave");
}
static void handBook(const Game *g) {
    int h = g->mill.row;
    unsigned k = g->p.school;
    bool taught = handLearned(k, h);
    heading("The three schools");
    panel(21, 74, 598, 344);
    for (int j = 0; j < HANDS; j++) {
        int x = 39 + j * 191;
        if (j == h)
            rect(x, 88, 182, 43, SELECTED, 255);
#if defined(__APPLE__)
        if (TOUCH_UI) {
            touchCell(x,79,182,60,TOUCH_SCHOOL,j,0);
            touchName(handName(j));
            touchStatus(handLearned(k,j) ? "Learned" : "Lesson needed",j==h);
        }
#endif
        mark(x + 27, 109, emblem[j], handLearned(k, j) ? paint[j] : MUTED);
        label(x + 51, 96, 0, j == h ? GOLD : CREAM, "%s", handName(j));
    }
    if (!taught) {
        label(46, 160, 0, GOLD, "Where to learn");
        paragraph(teachers[h], 46, 202, 546, CREAM);
        paragraph("Try the lesson as often as you like. A first success earns a choice of two "
                  "techniques.",
                  46, 301, 546, TEAL);
    } else {
        int style = way(k, h);
        if (TOUCH_UI)
            label(44, 147, 0, paint[h], "Technique    /    %s", ways[h][style]);
        else
            label(44, 147, 0, paint[h], "%s    /    %s", gestures[h], ways[h][style]);
        paragraph(TOUCH_UI && h==ICE_HAND ?
                  "Face a foe to chill it. Cool the hot pipe in Emberfall, then tap Use." :
                  fieldwork[h], 44, 188, 552, CREAM);
        paragraph(choices[h][style], 44, 271, 552, TEAL);
        label(44, 370, 0, GOLD, "Guard    /    %s", handName(cuffHand(k)));
    }
    keys(TOUCH_UI ? "B   Back to skills" : "Left / Right   School        B   Back to skills");
}
static void workbench(const Game *g) {
    const Millrace *m = &g->mill;
    unsigned k = g->p.school;
    int old = cuffHand(k);
    heading("Cress's binding bench");
    panel(17, 78, 608, 336);
    label(35, 94, 0, TEAL, "Guard    /    %s", handName(old));
    label(380, 94, 0, CREAM, "Sky glass    %d", stock(&g->p, SKY_GLASS));
    int pick = m->row - 1;
    for (int j = -1; j < HANDS; j++) {
        int y = TOUCH_UI ? 123 + 60 * (j + 1) : 138 + 52 * (j + 1);
        bool ready = j < 0 || handLearned(k, j);
#if defined(__APPLE__)
        if (TOUCH_UI) {
            touchCell(32,y-8,212,60,TOUCH_SCHOOL,j+1,0);
            touchName(handName(j));
            touchStatus(!ready ? "Lesson needed" : j==old ? "Current" : "",j==pick);
        }
#endif
        if (j == pick)
            rect(32, y, 212, 44, SELECTED, 255);
        mark(56, y + 22,
             !ready  ? I_LOCK
             : j < 0 ? I_SHIELD
                     : emblem[j],
             !ready  ? MUTED
             : j < 0 ? CREAM
                     : paint[j]);
        label(81, y + 10, 0, !ready ? MUTED : pick == j ? GOLD : CREAM, "%s", handName(j));
        if (j == old)
            mark(221, y + 22, I_CHECK, TEAL);
    }
    bool available = pick < 0 || handLearned(k, pick);
    if (!available) {
        label(266, 151, 0, GOLD, "Lesson needed");
        paragraph(teachers[pick], 266, 200, 329, CREAM);
    } else if (pick < 0) {
        paragraph("Leave the glass clear. The fitting stays yours. Your techniques stay with you.",
                  266, 145, 328, CREAM);
    } else {
        label(266, 145, 0, paint[pick], "Hand    /    %s", ways[pick][way(k, pick)]);
        paragraph(bindingWords(k, pick), 266, 192, 325, CREAM);
        paragraph("Wait five seconds between sparks.", 266, 283, 326, TEAL);
    }
    const char *cost =
        k & HAS_CUFF ? "Change or clear for free." : "First setting costs one sky glass.";
    label(-320, 370, 0, m->message ? RUST : TEAL, "%s",
          m->message == 1   ? "Try a lesson first."
          : m->message == 2 ? "Already fitted."
                            : cost);
    keys("A   Compare      X   Technique      B   Leave");
}
static void bindPage(const Game *g) {
    const Millrace *m = &g->mill;
    int h = m->hand;
    unsigned k = g->p.school;
    heading("Your guard");
    panel(24, 80, 592, 337);
    int was = cuffHand(k);
    label(48, 100, 0, CREAM, "Now    /    %s", handName(was));
    paragraph(was < 0 ? "No magic in this guard." : bindingWords(k, was), 48, 135, 539, MUTED);
    label(48, 209, 0, GOLD, "Proposed    /    %s", handName(h));
    paragraph(h < 0 ? "Clear the magic. The glass stays in your guard." : bindingWords(k, h), 48, 245, 536,
              CREAM);
    bool free = k & HAS_CUFF;
    bool can = free || stock(&g->p, SKY_GLASS) > 0;
    if (can && !free) {
        label(48, 327, 0, TEAL, "Sky glass in pack    %d now    %d after",
              stock(&g->p, SKY_GLASS), stock(&g->p, SKY_GLASS) - 1);
        label(48, 357, 0, TEAL, "Change or clear the magic here for free.");
    } else {
        paragraph(free ? "Free. Change the binding here any time."
                  : recipeSource(g, SKY_GLASS) == CLASS_PANTRY ? "Bring one sky glass from the cupboard in Willowwood School."
                  : inPantry(&g->p, SKY_GLASS) ? "You have sky glass in your pantry. Bring one piece."
                  : "Need one sky glass. Try Frost on the pipe in Emberfall. Then reach in with A.",
                  48, 327, 540, !can ? RUST : TEAL);
    }
    keys(!can   ? "B   Back"
         : free ? "A   Change binding      B   Cancel"
                : "A   Spend one sky glass      B   Cancel");
}
static void wayPage(const Game *g) {
    const Millrace *m = &g->mill;
    int h = m->hand;
    heading(handName(h));
    panel(17, 75, 606, 340);
    for (int j = 0; j < 2; j++) {
        int y = 88 + j * 143;
        if (m->row == j)
            rect(31, y, 577, 135, SELECTED, 255);
#if defined(__APPLE__)
        if (TOUCH_UI) {
            touchCell(31,y,577,135,TOUCH_SCHOOL,j,0);
            touchName(ways[h][j]);
            touchStatus(j==way(g->p.school,h) ? "Current" : "",j==m->row);
        }
#endif
        label(47, y + 9, 0, j == m->row ? GOLD : CREAM, "%s", ways[h][j]);
        if (j == way(g->p.school, h))
            label(421, y + 9, 0, TEAL, "Current");
        paragraph(choices[h][j], 47, y + 46, 536, CREAM);
    }
    label(-320, 378, 0, TEAL, "Switch here for free at any time.");
    keys(TOUCH_UI ? (m->bench ? "A   Learn      B   Back" : "A   Learn      B   Leave") :
         m->bench ? "Up / Down   Pick      A   Learn      B   Back"
                  : "Up / Down   Pick      A   Learn      B   Leave");
}
static void chamber(const Game *g) {
    const Whorl *w = &g->shell;
    bool open = w->state == WHORL_OPEN;
    bool live = whorlObstacle(g) == WHIRL_NONE;
    const char *urge = whorlCue(g);
    const char *note = w->room && !w->success ? "Clear water. More time this turn."
                     : w->returning && w->state == WHORL_TELL ? "The current turns back!"
                     : w->state == WHORL_TURN && w->hand == ICE_HAND && !w->returning ? "Cool him or he'll rush back."
                     : open ? "Tooth exposed"
                     : w->hand == ICE_HAND ? "Frost on the marked side"
                     : w->hand == GREEN_HAND ? "Growing before the leap"
                                               : "Glow on the dry side";
    panel(9, 7, 622, 65);
    label(25, 17, 0, CREAM, "Teeth  %d / %d", w->hits, w->round + 1);
    for (int j = 0; j < (g->opt.mode ? 3 : 5); j++)
        mark(40 + 29 * j, 55, I_BELL, j < w->life ? GOLD : SELECTED);
#if defined(__APPLE__)
    if (TOUCH_UI) {
        if (!strncmp(urge,"X   ",4)) urge="Strike to free a tooth!";
        else if (!strncmp(urge,"Y   ",4)) urge="Glow now!";
        else if (!strncmp(urge,"R1   ",5)) urge="Grow to hold him!";
        else if (!strncmp(urge,"A   ",4)) urge=w->returning ? "Frost stops the next rush!" : "Frost on the turn!";
        drawText(220,19,0,live ? paint[w->hand] : CREAM,urge,384);
    } else
#endif
        label(220, 19, 0, live ? paint[w->hand] : CREAM, "%s", urge);
    rect(218, 51, 385, 7, SELECTED, 255);
    if (w->duration > 0)
        rect(218, 51, 385 * (w->duration - w->age) / w->duration, 7,
             live ? paint[w->hand] : RUST, 255);
    int base=TOUCH_UI ? 374 : 401;
    panel(9, base, 622, 473-base);
    mark(34, base+19, open ? I_HAMMER : emblem[w->hand], paint[w->hand]);
    label(56, base+7, 0, w->message ? GOLD : CREAM, "%s",
          w->message ? whorlMessage(w) : note);
    int hand = cuffHand(g->p.school);
    rect(483, base+13, 109, 9, 0x412e3d, 255);
    if (w->energy)
        rect(483, base+13, w->energy * 109 / 100, 9, w->energy > 24 ? TEAL : RUST, 255);
    if (hand >= 0) {
        mark(610, base+20, emblem[hand], w->rune ? MUTED : paint[hand]);
        rect(483, base+27, (CUFF_DELAY - w->rune) * 109 / CUFF_DELAY, 4, paint[hand], 255);
    }
    label(-320,439,0,CREAM,"%s",TOUCH_UI ? "B   Dodge    Hold L1   Guard    A   Frost    Y   Glow    R   Grow    X   Strike    Start   Rest" :
                                            "B   Dodge     L1   Guard     X   Strike     Start   Rest");
}
static void receipt(const Millrace *m, const char *title, const char *description,
                    const char *keys_) {
    char line[96];
    snprintf(line, sizeof line, "%s", title);
    if (m->awarded)
        appendEarnings(line, sizeof line, m->earned, m->coins);
    card(line, description, keys_);
}
void millPanel(const Game *g) {
    const Millrace *m = &g->mill;
    const Save *p = &g->p;
    unsigned k = p->school;
    int h = m->hand;
    switch (m->mode) {
    case MILL_LESSON:
        card(exercises[h],
             h == ICE_HAND ? "The current will carry the boat sideways. To go straight, freeze one "
                             "length of water under it. Look two bends ahead."
             : h == BRIGHT_HAND ? "Three of my pans are polished on both sides. See the beam on "
                                  "the left? Can you turn the pans to light the star?"
                                : "The willows here hold up the bank. Steer a shoot towards the "
                                  "flag. Make sure the cloud gives it a drink on the way.",
             handLearned(k, h) ? "A   Practice     X   Technique     B   Leave"
                               : "A   Try the lesson      B   Leave");
        break;
    case MILL_RETURN:
        card(catches[h == BRIGHT_HAND ? 0
                     : h == ICE_HAND  ? 1
                                      : 2],
             h == BRIGHT_HAND
                 ? "A little daylight has come in through a crack. Send it up to the mark on the "
                   "right. The shadow will show where the catch has slipped."
             : h == ICE_HAND ? "Steam from the catch is bending the reeds. Carry ice to the other "
                               "side on a paper boat."
                             : "The new tooth must grow through both drops, exactly where the old "
                               "one broke. Guide it to the left flag.",
             m->practice ? "Left / Right   Pick    A   Practice    B   Leave"
                         : "A   Try the table      B   Leave");
        break;
    case MILL_PUZZLE:
        waterTable(m);
        break;
    case MILL_NOTES:
        handBook(g);
        break;
    case MILL_LEARNED:
        receipt(m, handName(h), fieldwork[h], "A   Done     X   Choose technique     B   Leave");
        break;
    case MILL_BENCH:
        workbench(g);
        break;
    case MILL_BIND:
        bindPage(g);
        break;
    case MILL_CHOICE:
        wayPage(g);
        break;
    case MILL_APPLIED:
        card(m->message ? "Lesson kept"
             : h < 0    ? "Clear glass"
                        : "Bound to the guard",
             m->message ? choices[h][way(k, h)]
             : h < 0    ? "No more sparks. All your lessons are still in the book."
                        : bindingWords(k, h),
             m->bench ? "A   Done      B   Back to the bench" : "A or B   Done");
        break;
    case MILL_ROUND:
        card(catches[m->practice ? m->practice - 1 : runsOpen(k)],
             h == BRIGHT_HAND ? "Shine Y from the marked side as I wind up. Run inside the new "
                                "ring. X knocks a tooth loose. Or use the table and let me sleep."
             : h == ICE_HAND ? "Dodge or guard. Follow the arrows to my open side. Press A to "
                               "cool me there. Miss it and I rush back. X inside the new ring."
                             : "Come close. Catch me with R1 just before I jump. X to free a "
                               "tooth. Watch my shell for the next two marks.",
             m->practice ? "Left / Right   Pick     A   Spar     B   Leave"
                         : "A   Spar     X   Find the table     B   Leave");
        break;
    case MILL_DUEL:
        chamber(g);
        break;
    case MILL_HOLD:
        heading("Whorl waits");
        panel(22, 238, 596, 178);
        paragraph("Y on the dry side. A on the arrows after a rush or as he turns back. R1 before "
                  "a leap. X inside the ring. Back out past the chalk to buy more time.",
                  40, 257, 554, CREAM);
        keys("A   Carry on      X   Leave the floor");
        break;
    case MILL_REST:
        card("Put your feet up",
             "No harm done. Lift L1 just before a hit to make time. A matching binding on your "
             "guard can open the shell for you.",
             "A   Retry     X   Find the table     B   Leave");
        break;
    case MILL_MENDED:
        receipt(m, catches[runsOpen(k) - 1],
                runsOpen(k) == 3 ? "For a moment nothing moves. Then water runs between the tiles "
                                   "again. Go to the bank under the wheel and try Growing."
                                 : "The wheel has begun to give. The snail offers his other side. "
                                   "You can still try the table.",
                "A   Stand up");
        break;
    case MILL_ANSWER:
        card("The first one up",
             m->row ? "I took two thousand cuttings. Now if the water comes again, no one tree has "
                      "to hold the bank on its own."
                    : "My mother planted one willow here. It held the bank the whole long night. "
                      "On the morning the sun came up it fell.",
             m->row ? "A   Sit with Cress     B   Come back" : "A   Listen     B   Come back");
        break;
    case MILL_WELCOME:
        receipt(m, "The new bank",
                "We sit in the mud until the sun goes down. Two thousand tiny trees. The first one "
                "is up to my thumb.",
                "A   Back to the garden");
        break;
    case MILL_PRACTICE:
        card("A willing pupil",
             g->shell.repeat ? "Whorl shakes a lettuce out of the works. The wheel is still "
                               "going the right way."
                             : "A cutting dips into the current. It turns once and heads for the "
                               "lake. Two thousand and one.",
             "A   Stand up");
        break;
    }
}
