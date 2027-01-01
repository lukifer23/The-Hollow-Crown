#include "interface.h"
#if defined(__APPLE__)
#include "DFPanels.h"
#endif

static int finished(const Save *p) {
    int count = 0;
    for (int i = 0; i < POST_BAG; i++)
        count += (p->sent >> i) & 1;
    return count;
}
static int postIcon(int n) {
    static const int ids[PERCHES] = {I_BLOOM, I_RUSH, I_PAW, I_LAMP, I_HOME};
    return ids[n];
}
static bool done(const Save *p, int n) {
    return n == SKY_HEARTH ? p->firstFire : n < POST_BAG && (p->sent & (1 << n));
}
void skyHUD(const Game *g) {
    const Flight *f = &g->flight;
    const Save *p = &g->p;
    const Perch *to = perches + f->goal;
    int post = postAt(p);
    if (!TOUCH_UI) {
        rect(12, 12, 187, 39, INK, 207);
        icon(20, 20, 23, I_BOOK, GOLD);
        label(47, 19, 0, CREAM, "%d/3", finished(p));
        icon(96, 19, 24, I_UPDRAFT, TEAL);
        label(125, 19, 0, CREAM, "%d/12", blueFeathers(p));
        if (f->burst)
            rect(12, 51, 187 * f->burst / 105, 5, TEAL, 255);
    }
    int mid = 320 + touchInset();
    if (storyGuide(g) || TOUCH_UI) {
        float dx = to->sky.x - p->x, dz = to->sky.z - p->z;
        float a = remainderf(atan2f(dx, dz) - p->yaw, 2 * PI), d = dist(dx, dz);
        const char *turn = d < 13 ? "" : a < -.18f ? "<<" : a > .18f ? ">>" : "^";
#if defined(__APPLE__)
        if (TOUCH_UI)
            dfWindPost(g, post, postIcon(f->goal), turn, d, finished(p));
        else
#endif
        {
            rect(279, 12, 349, 39, INK, 209);
            icon(289, 18, 26, postIcon(f->goal), to->paint);
            label(323, 19, 0, CREAM, "%s", to->name);
            label(-564, 19, 0, GOLD, "%s %.0fm", turn, d);
            if (post < 0 && d < 13)
                label(-553, 58, 0, INK, "B   Dive");
            else if (post < 0 && !f->steer && d > 13) {
                rect(449, 53, 179, 31, INK, 194);
                label(-538, 57, 0, CREAM, "Up   Line up");
            }
        }
    }
    if (!TOUCH_UI) {
        rect(12, 55, 139, 31, INK, 184);
        label(20, 58, 0, CREAM, "Height  %dm", (int)f->altitude);
        rect(12, 90, 187, 31, INK, 184);
        label(20, 93, 0, CREAM, "Hold Down   Home");
    }
    if (g->saved) {
        int sx=TOUCH_UI ? mid+62 : 505;
        rect(sx, 379, 123, 35, INK, 214);
        label(-sx-60, 385, 0, TEAL, "Saved");
    }
    if (f->recall > 0) {
        int margin=TOUCH_UI ? 147 : 130;
        int left=margin+touchInset();
        panel(left, 405, 640-2*margin, 61);
        label(-mid, 411, 0, GOLD, "Return to the White Spine");
        int track=614-2*margin;
        rect(left+13, 445, track, 9, 0x525075, 255);
        rect(left+13, 445, track * f->recall / CALL_HOME, 9, TEAL, 255);
    } else if (post >= 0) {
        const char *verb = post == WIND_DOOR    ? "Land"
                           : post == SKY_HEARTH ? p->firstFire          ? "Listen"
                                                  : p->sent == ALL_SENT ? "Light the fire"
                                                                        : "Inspect"
                           : done(p, post)      ? "Listen"
                                                : "Deliver";
        if (TOUCH_UI) {
            char name[96];
            snprintf(name,sizeof name,"%s   /   %s",verb,perches[post].name);
#if defined(__APPLE__)
            int h = appleDisplay.minTap>64 ? appleDisplay.minTap : 64;
            touchButton(mid-173,474-h,346,h,name,A);
#endif
        } else {
            panel(101,421,438,44);
            label(-320,431,0,GOLD,"A   %s    /    %s",verb,perches[post].name);
        }
    } else if (TOUCH_UI && storyGuide(g)) {
        // Let the view open once the pilot is moving. A boundary
        // warning takes priority even in a fast dive.
        bool edge = dist(p->x, p->z) > 92;
        if (edge || (fabsf(f->speed) < .5f && fabsf(f->climb) < .5f)) {
            const char *hint = edge ? "Edge of the wind. Tap Line up." :
                               f->steer ? "Drag forward to fly to the pin." :
                               TOUCH_MOVE_RIGHT ? "Drag on the right. Push forward for speed." :
                                                  "Drag on the left. Push forward for speed.";
            touchBox(mid-199,421,398,47,16,INK,213);
            drawText(-mid,432,0,CREAM,hint,382);
        }
    } else if (storyGuide(g)) {
        rect(58, 427, 524, 38, INK, 213);
        if (dist(p->x, p->z) > 92)
            label(-320, 433, 0, CREAM, "Edge of the wind    /    Up   Turn back");
        else if (f->steer)
            label(-320, 433, 0, CREAM, "Forward   Fly to pin      L2   Swift      X   Letters");
        else
            label(-320, 433, 0, CREAM, "Y   Climb      B   Dive      L2   Swift      X   Letters");
    }
}
static void mailStrip(const Game *g, const char *title, const char *body, const char *keys, int symbol) {
#if defined(DF_IOS_PORT)
    if (TOUCH_UI) {
        dfFlightMessage(g, title, body, symbol);
        return;
    }
#else
    (void)g;
#endif
    panel(35, 264, 570, 198);
    icon(53, 276, 32, symbol, GOLD);
    label(97, 276, 1, GOLD, "%s", title);
    paragraph(body, 56, 317, 529, CREAM);
    rect(55, 411, 529, 1, GOLD, 163);
    label(-320, 422, 0, TEAL, "%s", keys);
}
void mailPanel(const Game *g) {
    const Flight *f = &g->flight;
    const Save *p = &g->p;
    if (f->card == WIND_READY) {
        mailStrip(g, "Rime   /   The Kite Sea",
                  p->firstFire ? "Shall we fly again? I can still hear the bells on a clear "
                                 "morning. Hold Down to come home."
                               : "Three letters waited in my bag for three hundred years. Help me "
                                 "find their homes. Hold Down to come back here.",
                  "A   Fly with Rime           B   Stay here", I_UPDRAFT);
        return;
    }
    if (f->card == GATE_RETURN) {
        mailStrip(g, "South Gate",
                  "Ready to go down? Rime can carry you up again from the sanctuary. Your letters "
                  "will be safe.",
                  "A   Return to the pass           B   Keep flying", I_HOME);
        return;
    }
    if (f->card == FIRST_LIGHT) {
        mailStrip(g, "The first fire",
                  firstLightStory(p),
                  p->ledger & KEYSTONE ? "First fire set in the crown      A   Fly on"
                                       : "First fire collected      A   Fly on",
                  I_LAMP);
        return;
    }
    const Letter *l = letters + f->paper;
    const Perch *where = perches + l->to;
    if (f->card == MAIL_REPLY) {
        mailStrip(g, where->name, l->reply, "A   Fold the reply", postIcon(l->to));
        return;
    }
    int post = postAt(p);
#if defined(__APPLE__)
    if (TOUCH_UI) { dfPostBag(g,post,postIcon(l->to)); return; }
#endif
    bool handing = f->card == MAIL_CHOOSER && post >= 0;
    Color paper = 0xffedc0, brown = 0x472b37;
    panel(42, 19, 556, 52);
    label(-320, 28, 1, GOLD, "%s", handing ? perches[post].name : "Letters from the Night");
    rect(54, 176, 540, 241, INK, 96);
    rect(49, 171, 540, 241, 0xbd824f, 255);
    rect(52, 174, 534, 235, paper, 255);
    for (int i = 0; i < 23; i++) {
        rect(55 + i * 23, 180, 9, 3, 0xbf6145, 255);
        rect(65 + i * 23, 180, 9, 3, 0x418199, 255);
    }
    icon(69, 194, 38, postIcon(l->to), 0xb94933);
    label(124, 198, 1, brown, "%s", l->seal);
    label(463, 203, 0, 0x7b493d, "<  %d / 3  >", f->paper + 1);
    paragraph(l->letter, 72, 248, 496, brown);
    rect(72, 357, 493, 1, 0xb47652, 255);
    if (f->wrong)
        label(-320, 367, 0, 0x992923, "The bell stays quiet. Try another letter.");
    else if (done(p, l->to))
        label(-320, 367, 0, 0x185b53, "Delivered   /   %s", where->name);
    else if (f->reveal)
        label(-320, 367, 0, 0x185b53, "For   /   %s", where->name);
    else
        label(-320, 367, 0, 0x7d4834, "Y   Read the faded address");
    rect(49, 422, 540, 43, INK, 236);
    label(-320, 431, 0, CREAM, "Left / Right   Letter     A   %s     B   Close",
          handing ? "Offer" : "Pin address");
}
void flightControls(void) {
#if defined(__APPLE__)
    if (TOUCH_UI) { dfFlightNotes(); return; }
#endif
    panel(42, 18, 556, 444);
    icon(68, 42, 32, I_UPDRAFT, GOLD);
    label(117, 42, 1, GOLD, "Rime's flight notes");
    const char *lines[] = {"Push forward to fly. Let go to hover.",
                           "Left / Right on the stick   Turn",
                           "Right stick   Look around      L2   Fly fast",
                           "Y   Climb       B   Dive       X   Letters",
                           "A   Deliver a letter or land at South Gate",
                           "D-pad Left / Right   Choose a post",
                           "Up   Face the pin and match its height",
                           "Select then A   Open the flight chart",
                           "Hold Down   Return to the White Spine"};
    for (int i = 0; i < COUNT(lines); i++)
        label(67, 96 + 34 * i, 0, i == 8 ? GOLD : CREAM, "%s", lines[i]);
    label(-320, 415, 0, TEAL, "B   Back to pause");
}

void skyMap(const Game *g) {
    const Save *p = &g->p;
#if defined(__APPLE__)
    if (TOUCH_UI) dfPanelPaper(640);
    else
#endif
    panel(17, 17, 606, 446);
    label(38, 34, 1, GOLD, "The Kite Sea");
    label(364, 41, 0, TEAL, "Letters    %d / 3", finished(p));
    rect(33, 82, 323, 323, 0x2b3b61, 255);
    for (int i = 0; i < 121; i++) {
        float a = i * 2.4f;
        float r = 153;
        rect(193 + r * sinf(a), 242 + r * cosf(a), 3, 3, 0x92b2d7, 255);
    }
    label(43, 88, 0, CREAM, "N");
    for (int i = 0; i < PLUMES; i++) {
        if (!(p->feathers & (1 << i)))
            icon(188 + 1.58f * plumes[i].x, 237 - 1.58f * plumes[i].z, 13, I_UPDRAFT, TEAL);
    }
    for (int i = 0; i < PERCHES; i++) {
        SkyPoint a = perches[i].sky;
        bool sel = i == g->row;
        int x = 194 + 1.58f * a.x, z = 243 - 1.58f * a.z;
        Color c = perches[i].paint;
        icon(x - 20, z - 20, 40, I_BEZEL, sel ? GOLD : INK);
        icon(x - 13, z - 13, 26, postIcon(i), c);
#if defined(__APPLE__)
        if (TOUCH_UI) {
            int y=72+i*61;
            touchMapCell(x,z,TOUCH_MARK,i);
            touchName(perches[i].name);
            touchBox(380,y+2,237,57,10,sel ? SELECTED : 0x1e334b,255);
            icon(389,y+17,27,done(p,i) ? I_CHECK : postIcon(i),c);
            drawText(424,y+18,0,sel ? GOLD : CREAM,perches[i].name,184);
            touchCell(380,y,237,61,TOUCH_ROW,i,0);
            touchName(perches[i].name);
            continue;
        }
#endif
        if (sel)
            rect(366, 88 + 42 * i, 242, 39, SELECTED, 255);
        icon(373, 94 + i * 42, 27, done(p, i) ? I_CHECK : postIcon(i), c);
        label(408, 96 + i * 42, 0, sel ? GOLD : CREAM, "%s", perches[i].name);
    }
    int x = 194 + 1.58f * p->x, z = 243 - 1.58f * p->z;
    for (int i = 0; i <= 17; i++)
        rect(x - 1 + sinf(p->yaw) * i, z - 1 - cosf(p->yaw) * i, 3, 3, CREAM, 255);
    rect(x - 5, z - 5, 11, 11, INK, 255);
    rect(x - 3, z - 3, 7, 7, CREAM, 255);
#if defined(__APPLE__)
    if (TOUCH_UI) {
        icon(385,381,24,I_UPDRAFT,TEAL);
        label(416,381,0,TEAL,"%d / 12 feathers",blueFeathers(p));
        label(218,375,0,CREAM,"White   You");
        touchButton(23,413,206,61,"Back",B);
        touchButton(236,413,381,61,"Pin and face",A);
        return;
    }
#endif
    label(375, 313, 0, CREAM, "White   You");
    icon(375, 346, 23, I_UPDRAFT, TEAL);
    label(408, 346, 0, TEAL, "%d / 12 feathers", blueFeathers(p));
    label(-320, 420, 0, CREAM, "Up / Down   Browse     A   Pin and face     B   Back");
}
