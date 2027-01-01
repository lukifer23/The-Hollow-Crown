#include "interface.h"
#include "animal.h"
#include "rig.h"
#include "humanoid.h"
#if defined(__APPLE__)
#include "DFPanels.h"
#include "visibility.h"
#endif

// The hill south-east of Brindlewick, ten minutes before the sun clears the
// ridge. The highlighted traveler stands here dressed as they were saved.
// Everything behind them is the live valley, lit by the ordinary renderer.
static const Point hill = {39, -57};
enum { CARD_X = 26, CARD_Y = 156, CARD_W = 316, CARD_H = 51, CARD_STEP = 54, FOOT_Y = 397 };
// Use the same one-based numbers as Another Dawn, even when three travelers
// share a name and cloak. Keep the whole column clear of the time and name.
enum { SLOT_MARGIN = 24, SLOT_TEXT = 57 + SLOT_MARGIN };

static int shown(const Game *g) {
    return g->shelf.mode || g->row >= TRAVELERS ? g->slot : g->row;
}
static bool someone(const Game *g, int slot) {
    return (unsigned)slot < TRAVELERS && (g->slotState[slot] > 0 || g->shelf.lost[slot]);
}
void coverScene(Game *view) {
    int slot = shown(view);
    view->slot = slot;
    view->p = someone(view, slot) ? view->shelf.traveler[slot] : (Save){.hp = 100};
    Save *p = &view->p;
    p->area = FIELD;
    p->x = hill.x;
    p->z = hill.z;
    p->riding = 0;
    p->clock = 0;
    p->sunrises = 3;
    p->yaw = view->face = 2.31f;
}
static V coverViewpoint(const Game *g, float *pan, float *tilt) {
    float t = g->poseTime * DT;
    // A slow breath, never enough to move a face behind the cards.
    *pan = -.1f + .012f * sinf(t * .21f);
    *tilt = .1f;
    float back = 4.25f, side = -1.46f + .06f * sinf(t * .17f);
    return (V){g->p.x - sinf(*pan) * back + cosf(*pan) * side, ground(g->p.x, g->p.z) + 2.04f,
               g->p.z - cosf(*pan) * back - sinf(*pan) * side};
}
#if defined(DF_IOS_PORT)
Frustum dfCoverLens(const Game *g) {
    float pan, tilt;
    V origin = coverViewpoint(g, &pan, &tilt);
    return openLens(pan, tilt, 1, origin);
}
#endif
void coverCamera(const Game *g) {
    day = .66f;
    eye = coverViewpoint(g, &yaw, &pitch);
}
bool coverTraveler(const Game *g) {
    return g->slotState[g->slot] > 0 || (g->shelf.mode == SHELF_LOST && g->shelf.lost[g->slot]);
}
void coverCompany(const Game *g) {
    const Save *p = &g->p;
    float t = g->poseTime * DT;
    if (!coverTraveler(g)) {
        // The first light of someone who has yet to arrive.
        float y = ground(p->x, p->z);
        contact(FIELD, p->x, p->z, .57f, .426f, 90);
        sparkle((V){p->x, y + 1.05f, p->z}, t, 1.1f, 0xffe08a);
        return;
    }
    if (following(p, HARE)) {
        Buddy b = {.active = true, .x = p->x - .48f, .z = p->z + .25f, .yaw = 2.6f};
        float y = ground(b.x, b.z);
        contact(FIELD, b.x, b.z, .31f, .379f, 150);
        trailHare(&b, FIELD, y, t, finerOn(p, RABBIT_PLACE));
        ++stats.actors;
    }
    if (following(p, BELLWING)) {
        // A grown dragon's eyes and wing tips cross the lettering in flight.
        // Rest beside the traveler, using the same folded wings and footing as at home.
        bool grown = cinderGrown(p);
        Buddy b = {.active = true, .x = p->x + 1.02f, .z = p->z + .9f, .yaw = 3.4f,
                   .settled = grown ? 1 : 0};
        float y = ground(b.x, b.z);
        contact(FIELD, b.x, b.z, .61f, .492f, 90);
        bellwingGrown(grown);
        trailDrake(&b, FIELD, y, t, cinderSize(p), false, finerOn(p, BELLWING_PLACE));
        ++stats.actors;
    }
    if (p->sunhart & COURIER) {
        float x = p->x - .55f, z = p->z + 6.4f, y = ground(x, z), a = 2.2f;
        contact(FIELD, x, z, .83f, .87f, 150);
        sunhart((V){x, y, z}, a, t, 0, 0, 1, rowansPost(p, finerOn(p, BLANKET_PLACE), finerOn(p, ANTLER_PLACE)), 0,
                footing(FIELD, x, z, a, 1), (HartSpring){0});
        ++stats.actors;
    }
}

static void card(int x, int y, int w, int h, bool hot) {
    rect(x + 3, y + 3, w, h, 0x0a1023, 90);
    rect(x, y, w, h, hot ? 0x27505c : INK, hot ? 238 : 196);
    if (hot) {
        rect(x, y, 5, h, GOLD, 255);
        rect(x + 5, y, w - 5, 1, GOLD, 150);
        rect(x + 5, y + h - 1, w - 5, 1, GOLD, 150);
    }
}
static void choice(int x, int y, int w, bool hot, const char *text) {
    card(x, y, w, 30, hot);
    label(x + 17, y + 3, 0, hot ? GOLD : CREAM, "%s", text);
}
// A cloak in the traveler's colours. It tells three travelers apart before
// anyone has read a word.
static void swatch(int x, int y, const Save *p, bool faint) {
    int alpha = faint ? 90 : 255;
    const Pattern *worn = design(p->outfit);
    Color cloth = worn ? worn->bright : coats[p->coat];
    Color thread = worn ? worn->piping : threads[p->stitching.trim];
    inkFace((Point){x + 9, y}, (Point){x + 23, y}, (Point){x + 31, y + 33}, cloth, alpha);
    inkFace((Point){x + 9, y}, (Point){x + 31, y + 33}, (Point){x + 1, y + 33}, cloth, alpha);
    rect(x + 8, y, 16, 5, thread, alpha);
    rect(x + 1, y + 31, 31, 3, thread, alpha);
}
static void facts(const Game *g, int slot, char *out, int size) {
    char time[32];
    int n = g->shelf.stories[slot];
    playedTime(g->shelf.traveler + slot, time, sizeof time);
    snprintf(out, size, "Lv %d  %d %s  %s", g->slotLevel[slot], n, n == 1 ? "story" : "stories",
             time);
}
// The traveler's own name, with where they are if there is room beside it.
static void heading(const Game *g, int slot, int x, int y, int width, bool backup, Color ink) {
    char name[NAME_LETTERS + 1];
    const char *where = backup ? "Recover backup" : places[g->slotArea[slot]].name;
    travelerName(g->shelf.traveler + slot, name);
    label(x, y, 0, ink, "%s", *name ? name : where);
    int left = CARD_X + width - 12 - textWidth(where, 0);
    if (*name && backup && left <= x + textWidth(name, 0) + 14) {
        where = "Backup";
        left = CARD_X + width - 12 - textWidth(where, 0);
    }
    if (*name && (backup || left > x + textWidth(name, 0) + 14))
        label(left, y, 0, MUTED, "%s", where);
}
static void slotCard(const Game *g, int i, const char *line, int width) {
    const Shelf *s = &g->shelf;
    int y = CARD_Y + i * CARD_STEP, state = g->slotState[i];
    bool hot = g->row == i;
#if defined(__APPLE__)
    if (TOUCH_UI) {
        int pitch=dfShelfPitch();
        int top=CARD_Y-dfShelfLift()+i*pitch;
        y=top+(pitch-51)/2;
        touchBox(CARD_X,top+2,width,pitch-4,10,hot ? GOLD : 0x526076,hot ? 241 : 212);
        touchBox(CARD_X+1,top+3,width-2,pitch-6,9,hot ? 0x254d58 : INK,245);
    } else
#endif
    card(CARD_X, y, width, CARD_H, hot);
    label(CARD_X + 12, y + 14, 0, hot ? GOLD : CREAM, "%d", i + 1);
    rect(CARD_X + 30, y + 10, 1, CARD_H - 20, hot ? GOLD : MUTED, 145);
    if (state > 0) {
        swatch(CARD_X + SLOT_MARGIN + 14, y + 9, s->traveler + i, false);
        heading(g, i, CARD_X + SLOT_TEXT, y + 2, width, state == SLOT_RECOVERED, hot ? GOLD : CREAM);
        if (TOUCH_UI) drawText(CARD_X+SLOT_TEXT,y+25,0,hot ? TEAL : MUTED,line,width-SLOT_TEXT-8);
        else label(CARD_X + SLOT_TEXT, y + 25, 0, hot ? TEAL : MUTED, "%s", line);
        return;
    }
    if (state < 0)
        icon(CARD_X + SLOT_MARGIN + 15, y + 10, 30, I_LOCK, RUST);
    else if (s->lost[i])
        swatch(CARD_X + SLOT_MARGIN + 14, y + 9, s->traveler + i, true);
    else
        icon(CARD_X + SLOT_MARGIN + 15, y + 10, 30, I_SUN, hot ? GOLD : MUTED);
    label(CARD_X + SLOT_TEXT, y + 2, 0, hot ? GOLD : CREAM, "%s",
          state < 0 ? "Protected save" : "New journey");
    label(CARD_X + SLOT_TEXT, y + 25, 0, hot ? TEAL : MUTED, "%s",
          state < 0    ? "From a newer game"
          : s->lost[i] ? (TOUCH_UI ? "Available to restore" : "X   Bring a traveler back")
                       : "Nobody here yet");
}
#if defined(__APPLE__)
// Keep the playable hill and the traveler's own cloak visible behind
// the shelf. A tap on a different occupied slot changes focus first.
static void touchShelf(const Game *g) {
    const Shelf *s = &g->shelf;
    const int x = CARD_X, width = 366;
    int lift=dfShelfLift(), pitch=dfShelfPitch();
    int state = (unsigned)g->row<TRAVELERS ? g->slotState[g->row] : 0;
    bool lost = (unsigned)g->row<TRAVELERS && s->lost[g->row];
    for (int i=0; i<TRAVELERS; ++i) {
        int y = CARD_Y-lift+i*pitch;
        bool hot = i==g->row;
        char name[NAME_LETTERS+1] = {0}, line[112] = {0}, title[88];
        if (g->slotState[i]>0) {
            facts(g,i,line,sizeof line);
            travelerName(s->traveler+i,name);
        }
        slotCard(g,i,line,width);
        touchRegion(x,y,width,pitch,i,A,0);
        snprintf(title,sizeof title,"Slot %d, %s",i+1,*name ? name :
                 g->slotState[i]>0 ? "Continue" : s->lost[i] ? "Restore" : "New journey");
        touchName(title);
        if (hot && *line) {
            snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s. %s",title,
                     places[g->slotArea[i]].name,line);
            appleDisplay.readingFrame = (DFPrompt){x,y,width,pitch};
        }
    }
    if (g->card) {
        panel(26,354,588,96);
        drawText(43,371,0,GOLD,cardReason(g->card),552);
        label(43,406,0,CREAM,"Tap a traveler to check again");
        return;
    }
    int y=lift ? CARD_Y-lift+TRAVELERS*pitch+2 : 347;
    int h=lift ? pitch-4 : 61;
    if (state>0) {
        touchButton(x,y,width-214,h,"Continue",A);
        touchButton(x+width-207,y,108,h,"Travels",Y);
        touchButton(x+width-92,y,92,h,"Erase",X);
    } else if (lost) {
        touchButton(x,y,width/2-4,h,"Begin",A);
        touchButton(x+width/2+4,y,width/2-4,h,"Restore",X);
    } else if (!state) {
        touchBox(x,y,width,h,10,INK,205);
        drawText(x+14,y+18,0,CREAM,"Tap a traveler to begin",width-30);
    }
    touchChoiceButton(x,lift ? y+pitch:414,149,h,"Settings",TOUCH_ROW,TRAVELERS,A);
    if (g->notice || g->lowPower) {
        char text[320];
        if (g->notice) touchWording(g->msg,text,sizeof text);
        else snprintf(text,sizeof text,"Battery %d%%   Plug in before you play",g->battery);
        touchBox(183,414,431,61,10,INK,235);
        dfPanelWrap(196,419,405,2,text,GOLD);
    }
}

static void touchShelfQuestion(const Game *g) {
    const Shelf *s = &g->shelf;
    bool erase = s->mode==SHELF_ERASE;
    int n = erase ? 2 : 3, x = CARD_X, width = 367;
    char line[112];
    facts(g,g->slot,line,sizeof line);
    int lift=dfShelfLift(),pitch=dfShelfPitch();
    touchBox(x,157-lift,width,316+lift,14,INK,245);
    label(x+15,165-lift,1,GOLD,"%s",erase ? "Erase traveler?" : "Set aside");
    label(x+width-74,170-lift,0,CREAM,"Slot %d",g->slot+1);
    swatch(x+17,209-lift,s->traveler+g->slot,!erase);
    heading(g,g->slot,x+62,201-lift,width,false,CREAM);
    drawText(x+62,225-lift,0,TEAL,line,width-74);
    if (erase) drawText(x+15,259-lift,0,MUTED,"Restore brings them back later.",width-28);
    for (int i=0; i<n; ++i) {
        bool last = i==n-1, hot = g->row==i;
        int y = (erase ? 290 : 254) - lift + i*pitch, w = width-26;
        const char *title = last ? (erase ? "Hold to erase" : "Hold to forget forever") :
                            erase ? "Keep this traveler" : i ? "Not now" : "Bring them back";
        Color tint = last ? 0xffc0a5 : hot ? GOLD : CREAM;
        touchBox(x+13,y+2,w,pitch-5,9,last ? (hot ? 0x743c38 : 0x4c3033) :
                 hot ? SELECTED : 0x24394f,255);
        drawText(x+29,y+18,0,tint,last && hot && !s->armed ? "Release first" : title,w-32);
        touchCell(x+13,y,w,pitch,last ? TOUCH_HOLD : TOUCH_ROW,i,A);
        touchName(title);
        if (last && s->hold) {
            rect(x+23,y+48,w-20,5,0x4a2834,255);
            rect(x+23,y+48,(w-20)*s->hold/ERASE_TICKS,5,RUST,255);
        }
    }
    drawText(x+16,erase ? 429 : 442,0,MUTED,"Select, then hold for two seconds",width-32);
}
#endif

static void question(const Game *g) {
    const Shelf *s = &g->shelf;
    bool erase = s->mode == SHELF_ERASE;
    char line[80];
    facts(g, g->slot, line, sizeof line);
    int width = textWidth(line, 0) + 62 + 12;
    if (width < CARD_W + 18)
        width = CARD_W + 18;
    panel(CARD_X, 156, width, 228);
    label(CARD_X + 18, 164, 1, GOLD, "%s", erase ? "Erase traveler?" : "Set aside");
    label(CARD_X + width - 76, 170, 0, CREAM, "Slot %d", g->slot + 1);
    swatch(CARD_X + 18, 206, s->traveler + g->slot, !erase);
    heading(g, g->slot, CARD_X + 62, 201, width, false, CREAM);
    label(CARD_X + 62, 224, 0, TEAL, "%s", line);
    static const char *const words[2][3] = {
        {"Keep this traveler", "Hold A to erase", ""},
        {"Bring them back", "Not now", "Hold A to forget forever"}};
    if (erase)
        label(CARD_X + 18, 352, 0, MUTED, "X can bring them back later.");
    int n = erase ? 2 : 3, w = width - 28;
    for (int i = 0; i < n; i++) {
        int y = (erase ? 262 : 258) + i * (erase ? 42 : 40);
        bool last = i == n - 1;
        touchCell(CARD_X + 14, y, w, 36, last ? TOUCH_HOLD : TOUCH_ROW, i, A);
        bool release = last && g->row == i && !s->armed;
        touchName(last ? (erase ? "Hold to erase" : "Hold to forget forever") : words[!erase][i]);
        choice(CARD_X + 14, y, w, g->row == i,
               release ? "Let go of A first" :
               TOUCH_UI && last ? (erase ? "Hold to erase" : "Hold to forget forever") : words[!erase][i]);
        if (last && s->hold) {
            rect(CARD_X + 14, y + 26, w, 4, 0x536075, 255);
            rect(CARD_X + 14, y + 26, w * s->hold / ERASE_TICKS, 4, RUST, 255);
        }
    }
}
static void emblem(void) {
    // An open crown. The sky shows through where a head would be.
    int lift=0;
#if defined(__APPLE__)
    lift=dfShelfLift();
#endif
    const Point points[] = {{297, 151-lift}, {301, 135-lift}, {309, 144-lift}, {320, 129-lift},
                            {331, 144-lift}, {339, 135-lift}, {343, 151-lift}};
    for (int i = 1; i + 1 < COUNT(points); i += 2)
        inkFace(points[i - 1], points[i], points[i + 1], GOLD, 255);
    rect(297, 150-lift, 46, 3, GOLD, 255);
    for (int side = -1; side <= 1; side += 2)
        rect(side < 0 ? 118 : 362, 143-lift, 160, 2, GOLD, 210);
}
// What comes along, and what doesn't. Nothing here has happened yet.
static void dawnPage(const Game *g) {
    const Shelf *s = &g->shelf;
    const Save *p = s->traveler + g->slot;
    char name[NAME_LETTERS + 1], line[96];
    travelerName(p, name);
    const char *who = *name ? name : "Your traveler";
    panel(14, 12, 400, 456);
    label(-214, 20, 1, GOLD, "Another dawn");
    rect(30, 56, 368, 1, GOLD, 110);
    if (s->mode == SHELF_FULL) {
        snprintf(line, sizeof line, "All three slots have somebody in them. %s would need an empty one.", who);
        int y = paragraph(line, 34, 74, 360, CREAM);
        y = paragraph("Nobody has to move. If you ever have a slot you don't want, you can erase it from the first page, and come back here.", 34, y + 14, 360, MUTED);
        if (TOUCH_UI) {
            touchButton(30,390,368,62,"All right",B);
            return;
        }
        choice(34, y + 24, 360, true, "All right");
        label(-214, 435, 0, CREAM, "A   Back          B   Back");
        return;
    }
    if (s->mode == SHELF_SURE) {
        snprintf(line, sizeof line, "%s stays in slot %d, with everything just as it is.", who, g->slot + 1);
        int y = paragraph(line, 34, 74, 360, CREAM);
        snprintf(line, sizeof line, "Another %s sets off from the first morning, in slot %d.", *name ? name : "traveler", s->into + 1);
        y = paragraph(line, 34, y + 14, 360, CREAM);
        if (s->lost[s->into])
            y = paragraph("Somebody you erased is set aside there. They'll be let go for good.", 34, y + 14, 360, RUST);
        else
            y = paragraph("You can change how you look first.", 34, y + 14, 360, MUTED);
#if defined(__APPLE__)
        if (TOUCH_UI) {
            touchChoiceButton(30,298,368,64,"Not yet",TOUCH_ROW,0,A);
            const char *title=!g->row ? "Select to set off" : s->armed ? "Hold to set off" : "Release first";
            touchBox(30,369,368,64,9,g->row?SELECTED:0x20364b,255);
            label(-214,387,0,g->row?GOLD:CREAM,"%s",title);
            touchCell(30,369,368,64,TOUCH_HOLD,1,A);
            touchName(title);
            if (s->hold) {
                rect(41,420,346,5,0x536075,255);
                rect(41,420,346*s->hold/ERASE_TICKS,5,GOLD,255);
            }
            label(-214,437,0,MUTED,"Select, then hold for two seconds");
            return;
        }
#endif
        choice(34, 316, 360, !g->row, "Not yet");
        touchRegion(34, 316, 360, 38, 0, A, 0);
        touchCell(34, 358, 360, 38, TOUCH_HOLD, 1, A);
        choice(34, 358, 360, g->row,
               g->row && !s->armed ? "Let go of A first" : "Hold A to set off");
        if (s->hold) {
            rect(34, 384, 360, 4, 0x536075, 255);
            rect(34, 384, 360 * s->hold / ERASE_TICKS, 4, GOLD, 255);
        }
        label(-214, 435, 0, CREAM, "Up / Down   Choose          B   Back");
        return;
    }
    static const char *const fresh[] = {"Every story, from the first morning", "Friends. They haven't met you yet", "Your house, keys and coins", "Weapons, magic and treasure"};
    int coats = coatsPacked(p), y = 66;
    label(34, y, 0, TEAL, "Comes along");
    snprintf(line, sizeof line, "%d %s, tricks and all", coats, coats == 1 ? "coat" : "coats");
    const char *const along[] = {"Your name, face and colors", line, "Guide setting and one gift"};
    for (int i = 0; i < COUNT(along); i++) {
        icon(36, y + 25 + 24 * i, 18, I_CHECK, TEAL);
        label(62, y + 23 + 24 * i, 0, CREAM, "%s", along[i]);
    }
    y = 168;
    label(34, y, 0, GOLD, "Starts again");
    for (int i = 0; i < COUNT(fresh); i++) {
        icon(36, y + 25 + 24 * i, 18, I_SUN, GOLD);
        label(62, y + 23 + 24 * i, 0, CREAM, "%s", fresh[i]);
    }
#if defined(__APPLE__)
    if (TOUCH_UI) {
        touchChoiceButton(29,294,62,60,"<",TOUCH_ROW,0,LEFT);
        touchName("Previous gift");
        touchChoiceButton(337,294,62,60,">",TOUCH_ROW,0,RIGHT);
        touchName("Next gift");
        touchChoiceButton(97,294,234,60,souvenirName(s->souvenir),TOUCH_ROW,0,A);
        drawText(-214,364,0,MUTED,souvenirWords(s->souvenir),376);
        touchChoiceButton(29,398,236,60,"Begin another dawn",TOUCH_ROW,1,A);
        touchChoiceButton(272,398,127,60,"Not now",TOUCH_ROW,2,A);
        return;
    }
#endif
    choice(34, 296, 360, !g->row, "");
    touchRegion(34, 296, 360, 34, 0, 0, 214);
    touchRegion(34, 356, 360, 34, 1, A, 0);
    touchRegion(34, 390, 360, 34, 2, A, 0);
    label(-214, 299, 0, g->row ? CREAM : GOLD, "<   %s   >", souvenirName(s->souvenir));
    label(-214, 328, 0, MUTED, "%s", souvenirWords(s->souvenir));
    choice(34, 356, 360, g->row == 1, "Begin another dawn");
    choice(34, 390, 360, g->row == 2, "Not now");
    label(-214, 435, 0, CREAM, "Up / Down   Choose          B   Back");
}
void coverPanel(const Game *g) {
    const Shelf *s = &g->shelf;
    if (!TOUCH_UI) {
        for (int i = 0; i < 17; i++)
            rect(0, i * 9, 640, 9, INK, 150 - i * 8);
        for (int i = 0; i < 10; i++)
            rect(i * 38, 153, 38, 327, INK, 90 - i * 9);
    }
    if (s->mode == SHELF_TRAVELS) {
        travelsPanel(g);
        return;
    }
    if (s->mode >= SHELF_DAWN) {
        dawnPage(g);
        return;
    }
    logo();
    emblem();
#if defined(__APPLE__)
    if (TOUCH_UI) {
        if (s->mode) touchShelfQuestion(g);
        else touchShelf(g);
        return;
    }
#endif
    if (s->mode)
        question(g);
    else {
        // Measure once, then align all three cards. A four-digit level,
        // an estimated time and a recovery notice must all fit together.
        char line[TRAVELERS][80] = {{0}};
        int width = CARD_W + SLOT_MARGIN;
        for (int i = 0; i < TRAVELERS; i++) {
            if (g->slotState[i] <= 0)
                continue;
            facts(g, i, line[i], sizeof line[i]);
            int need = SLOT_TEXT + textWidth(line[i], 0) + 12;
            if (g->slotState[i] == SLOT_RECOVERED) {
                char name[NAME_LETTERS + 1];
                travelerName(s->traveler + i, name);
                int both = SLOT_TEXT + textWidth(name, 0) + 15 + textWidth("Backup", 0) + 12;
                if (need < both)
                    need = both;
            }
            if (width < need)
                width = need;
        }
        for (int i = 0; i < TRAVELERS; i++)
            slotCard(g, i, line[i], width);
        choice(CARD_X, 322, width, g->row == TRAVELERS, "Settings");
#if !defined(__APPLE__)
        choice(CARD_X, 356, width, g->row == TRAVELERS + 1, "Exit game");
#endif
    }
    if (g->card) {
        panel(26, FOOT_Y, 588, 70);
        label(-320, FOOT_Y + 8, 0, GOLD, "%s", cardReason(g->card));
#if defined(__APPLE__)
        label(-320, FOOT_Y + 37, 0, CREAM, "Tap a traveler to check again");
#else
        label(-320, FOOT_Y + 37, 0, CREAM, "A  Check again     Choose Exit game to leave");
#endif
        return;
    }
    if (g->notice || g->lowPower) {
        int y = TOUCH_UI ? 428 : FOOT_Y;
        rect(26, y, 588, 33, INK, 232);
        if (g->notice)
            label(-320, y + 5, 0, GOLD, "%s", g->msg);
        else
            label(-320, y + 5, 0, GOLD, "Battery %d%%    Plug in before you play", g->battery);
    }
    int state = g->row < TRAVELERS ? g->slotState[g->row] : 0;
    bool lost = g->row < TRAVELERS && s->lost[g->row];
    rect(0, 438, 640, 42, INK, 205);
    label(-320, 446, 0, CREAM, "%s",
          s->mode == SHELF_ERASE  ? "Up / Down   Choose          B   Keep and go back"
          : s->mode               ? "Up / Down   Choose          B   Back"
          : g->row >= TRAVELERS   ? "Up / Down   Browse          A   Choose"
          : state > 0 && journeyDone(s->traveler + g->row) ? "A  Continue     Y  Travels, and another dawn     X  Erase"
          : state > 0           ? "A   Continue          Y   Travels          X   Erase"
          : lost                  ? "Up / Down   Browse       A   Begin       X   Bring back"
                                  : "Up / Down   Browse          A   Begin");
}
