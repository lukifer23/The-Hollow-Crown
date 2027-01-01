#include "interface.h"
#include <string.h>

// The closed spine and page shadow lie outside the illustration. No alpha
// cut-outs over the scene, even on an RGBA framebuffer read by the shell.
#define PAPER 0xf6e4bd
#define PRESS 0x633424
#define SEA 0x195958
#define RIBBON 0x8e3c2a
#define RULE 0xbb874d
enum { MIDDLE = 155, TITLE_X = 466, TEXT_X = 325, TEXT_WIDTH = 282 };

static void paperBook(void) {
    rect(0, 0, 640, 480, INK, 255);
    rect(5, 6, 630, 403, 0x623522, 255);
    rect(8, 9, 624, 396, 0xa77340, 255);
    for (int i = 0; i < 3; i++) {
        rect(10 + 2 * i, 12, 620 - 4 * i, 390 - 2 * i, 0xcca872, 255);
        rect(11 + 2 * i, 12, 618 - 4 * i, 389 - 2 * i, 0x986f43, 255);
    }
    rect(15, 12, 610, 382, PAPER, 255);
    for (int i = 0; i < 7; i++)
        rect(287 + i * 2, 12, 27 - i * 4, 382, PRESS, 7 + i * 4);
    for (int i = 0; i < 4; i++) {
        int x = i < 2 ? 23 : 616, y = (i % 2) ? 385 : 20, s = i < 2 ? 1 : -1, t = i % 2 ? -1 : 1;
        for (int j = 0; j < 2; j++) {
            rect(x + (s < 0 ? -31 + j * 9 : 0), y + j * t * 5, 32 - j * 9, 1, RULE, 255);
            rect(x + j * s * 5, y + (t < 0 ? -31 + j * 9 : 0), 1, 32 - j * 9, RULE, 255);
        }
    }
    for (int y = 30; y < 394; y += 44) {
        rect(297, y, 7, 5, 0x63391e, 189);
        rect(296, y + 1, 9, 2, 0xe9c285, 255);
    }
    rect(35, 61, 241, 1, RULE, 255);
    rect(324, 61, 284, 1, RULE, 255);
}

static const char *const stageText[] = {"Unseen", "First sighting", "Illustrated", "Field note"};
static const char *const folkText[] = {"Not met yet", "Met", "Met", "Known well"};
enum { INDEX_ROWS = 8 };
static void plateSide(const Save *p, int k, int stage) {
    char buf[8];
    label(-MIDDLE, 23, 1, INK, "%s", plateName(p, k, buf));
    bool folk = k >= LEAF_FOLK;
    const char *so = folk ? folkText[stage] : stageText[stage];
    label(-MIDDLE, 67, 0, SEA, "%s", folk && !stage ? "Who could it be?" : folio[k].type);
    fieldPlate(k, MIDDLE - LEAF_WIDTH / 2, 91, stage);
    const char *home = folio[k].home;
    if (folk) {
        int site = folkSite(p, k - LEAF_FOLK);
        if (site == BUCKET_STALL)
            home = cartAge(p->wheel) < CART_TICKS ? "To Brindlewick" : "By Vico's";
        else if (site == GARDEN_MATE)
            home = "The kitchen garden";
        else if (site == INDOOR_MATE)
            home = "In your cottage";
        else if (site == WALK_MATE)
            home = p->riding ? "B to dismount" : walkingWithYou(p) ? "Walking with you" : "Waiting outside";
    }
    label(-MIDDLE, 310, 0, PRESS, "%s", home);
    rect(35, 340, 241, 1, RULE, 255);
    int x = MIDDLE - 22 - textWidth(so, 0) / 2;
    icon(x, 351, 24, stage == FIELD_NOTE ? I_CHECK : stage == PICTURE ? (folk ? I_PEOPLE : I_BOOK) : folk ? I_PEOPLE : I_PAW, SEA);
    label(x + 32, 351, 0, SEA, "%s", so);
    for (int j = 0; j < 3; j++)
        rect(111 + j * 30, 380, 26, 3, j < stage ? SEA : 0xcca872, 255);
}

static void leafIndex(const Save *p, int k, const int *list, int n) {
    label(-TITLE_X, 72, 0, SEA, "Contents");
    int at = 0;
    while (at < n - 1 && list[at] != k)
        at++;
    int rows=TOUCH_UI ? 4:INDEX_ROWS, pitch=TOUCH_UI ? 68:34;
#if defined(DF_IOS_PORT)
    if (TOUCH_UI && pitch<appleDisplay.minTap) {
        pitch=appleDisplay.minTap;
        rows=284/pitch;
        if (rows<1) rows=1;
    }
#endif
    int top = clamp(at - rows / 2, 0, n > rows ? n - rows : 0);
    top = touchList(at,n,rows,top);
#if defined(__APPLE__)
    if (TOUCH_UI) appleDisplay.list.pitch=pitch;
#endif
    if (n > rows) // Where you are in a long one
        rect(613, 104 + 268 * top / n, 3, 268 * rows / n, SEA, 255);
    for (int j = 0; j < n - top && j < rows; j++) {
        int y = (TOUCH_UI ? 123:104) + pitch * j, i = list[top + j], level = research(p, i);
        char buffer[8];
        bool active = i == k;
        touchRegion(320,y-(pitch-24)/2,292,pitch,i,A,0);
        touchName(plateName(p,i,buffer));
        if (active)
            rect(320, TOUCH_UI ? y-20:y-3, 292, TOUCH_UI ? pitch-4:31, SEA, 255);
        if (i >= LEAF_FOLK && !level) { // Whereabouts, until there's a name to go with it
            char place[40];
            snprintf(place, sizeof place, "%.*s", (int)strcspn(folio[i].home, ","), folio[i].home);
            label(329, y, 0, active ? 0xb9d6c8 : 0x96704e, "%s", place);
        } else
            label(329, y, 0, active ? CREAM : INK, "%s", plateName(p, i, buffer));
        if (level == FIELD_NOTE)
            icon(579, y, 22, I_CHECK, active ? GOLD : SEA);
        for (int m = 0; m < 3; m++)
            rect(505 + m * 23, y + 10, 19, 5,
                 m < level ? (active ? GOLD : SEA)
                 : active  ? 0x629390
                           : 0xc8ac80,
                 255);
    }
    label(-320, 415, 0, TEAL, "Up / Down   Choose a page      L1 / R1   Section");
    label(-320, 446, 0, CREAM, "A   Read       Y   All sections       B   Back");
}
bool folkFits(int k) {
    const Plate *q = folio + k;
    char place[40];
    snprintf(place, sizeof place, "%.*s", (int)strcspn(q->home, ","), q->home);
    if (textWidth(q->name, 1) <= 240 && textWidth(q->type, 0) <= 268 && textWidth(q->home, 0) <= 268 && textWidth(place, 0) <= 174 &&
        proofParagraph(q->opening, TEXT_X, 123, TEXT_WIDTH, INK) <= 330 && proofParagraph(q->question, TEXT_X, 123, TEXT_WIDTH, INK) <= 380 && proofParagraph(q->answer, TEXT_X, 123, TEXT_WIDTH, INK) <= 380)
        return true;
    fprintf(stderr, "%s doesn't fit: type %d, home %d, place %d, words to %d\n", q->name, textWidth(q->type, 0), textWidth(q->home, 0), textWidth(place, 0), proofParagraph(q->opening, TEXT_X, 123, TEXT_WIDTH, INK));
    return false;
}
// Every section, and how much of it you've got. Creatures on the left.
static void allSections(const Save *p, int k) {
#if defined(__APPLE__)
    if (TOUCH_UI) {
        bool people=folio[k].group>=BELL_FOLK;
        // Five rows collide with the binding and footer in short safe areas.
        bool compact=appleDisplay.minTap>61;
        int tabY=compact?12:17, tabHeight=compact?69:60;
        int list[PLATE_COUNT];
        for (int i=0;i<2;++i) {
            int s=i?BELL_FOLK:0, end=i?DIVISIONS:BELL_FOLK;
            while (s<end && !leafNumbers(p,s,list)) ++s;
            int x=i?318:29, w=i?296:252;
            const char *tab=i?"People":"Creatures";
            touchBox(x,tabY,w,tabHeight,9,people==i ? SEA:0xe7cca0,255);
            label(-x-w/2,30,1,people==i ? CREAM:PRESS,"%s",tab);
            if (s<end) {
                touchRegion(x,tabY,w,tabHeight,list[0],0,0);
                touchName(tab);
            }
        }
        int from=people ? BELL_FOLK:0, to=people ? DIVISIONS:BELL_FOLK;
        for (int s=from;s<to;++s) {
            int n=leafNumbers(p,s,list), have=0, all=0;
            for (int i=0;i<PLATE_COUNT;++i) all+=folio[i].group==s;
            for (int i=0;i<n;++i) have+=research(p,list[i])>=PICTURE;
            bool right=(s-from)%2, active=folio[k].group==s;
            int x=right?318:29, y=84+61*((s-from)/2), w=right?296:252;
            if (compact) {
                x=24+199*((s-from)%3);
                y=85+77*((s-from)/3);
                w=193;
                touchBox(x,y,w,73,8,active?SEA:0xf0d8ac,255);
                if (!n) { label(-x-w/2,y+24,0,RULE,"?"); continue; }
                drawText(-x-w/2,y+9,0,active?CREAM:INK,divisions[s],w-10);
                if (have==all) icon(x+w/2-12,y+39,24,I_CHECK,active?GOLD:SEA);
                else label(-x-w/2,y+39,0,active?GOLD:SEA,"%d of %d",have,all);
                touchRegion(x,y,w,74,list[0],A,0);
                touchName(divisions[s]);
                continue;
            }
            touchBox(x,y,w,58,7,active?SEA:0xf0d8ac,255);
            if (!n) { label(-x-w/2,y+17,0,RULE,"?"); continue; }
            drawText(x+11,y+17,0,active?CREAM:INK,divisions[s],w-76);
            if (have==all) icon(x+w-40,y+16,24,I_CHECK,active?GOLD:SEA);
            else label(-x-w+36,y+17,0,active?GOLD:SEA,"%d/%d",have,all);
            touchRegion(x,y,w,60,list[0],A,0);
            touchName(divisions[s]);
        }
        if (people) {
            label(-TITLE_X,274,1,RIBBON,"You've met %d of %d",folkCount(p),FOLK_PAGES);
            paragraph(folkCount(p)<FOLK_PAGES ? "Say hello to somebody, and they get a page of their own." :
                      "Everybody's in it. Every single one. Una's had to buy more thread.",TEXT_X,312,TEXT_WIDTH,INK);
        }
        label(-320,446,0,CREAM,"A   Open       X   I spy, %d of %d       B   Back",spiedCount(p),OUTINGS);
        return;
    }
#endif
    label(-MIDDLE, 25, 1, INK, "Creatures");
    label(-TITLE_X, 25, 1, INK, "People");
    for (int s = 0; s < DIVISIONS; s++) {
        int list[PLATE_COUNT], n = leafNumbers(p, s, list), have = 0, all = 0;
        for (int i = 0; i < PLATE_COUNT; i++)
            all += folio[i].group == s;
        for (int j = 0; j < n; j++)
            have += research(p, list[j]) >= PICTURE;
        int left = s < 10 ? 30 : 320, y = s < 10 ? 72 + 31 * s : 72 + 31 * (s - 10);
        bool active = folio[k].group == s;
        if (n) {
            touchRegion(left,y-4,s < 10 ? 250 : 292,31,list[0],A,0);
            touchName(divisions[s]);
        }
        if (active)
            rect(left, y - 3, s < 10 ? 250 : 292, 29, SEA, 255);
        label(left + 8, y, 0, active ? CREAM : n ? INK : RULE, "%s", n ? divisions[s] : "?");
        if (n && have == all)
            icon(left + (s < 10 ? 222 : 264), y, 22, I_CHECK, active ? GOLD : SEA);
        else if (n) {
            char count[16];
            snprintf(count, sizeof count, "%d of %d", have, all);
            label(left + (s < 10 ? 244 : 286) - textWidth(count, 0), y, 0, active ? GOLD : SEA, "%s", count);
        }
    }
    char line[60];
    snprintf(line, sizeof line, "You've met %d of %d", folkCount(p), FOLK_PAGES);
    label(-TITLE_X, 270, 1, RIBBON, "%s", line);
    paragraph(folkCount(p) < FOLK_PAGES ? "Say hello to somebody, and they get a page of their own." : "Everybody's in it. Every single one. Una's had to buy more thread.",
              TEXT_X, 312, TEXT_WIDTH, INK);
    label(-320, 415, 0, TEAL, "D-pad   Choose a section");
    label(-320, 446, 0, CREAM, "A   Open       X   I spy, %d of %d       B   Back", spiedCount(p), OUTINGS);
}
// Twelve things to spot. A clue until you have, and then the rest of it.
static void spyPage(const Game *g) {
    const Save *p = &g->p;
    int k = g->spying;
    label(-MIDDLE, 25, 1, INK, "I spy");
    int rows=TOUCH_UI ? 5:OUTINGS, pitch=TOUCH_UI ? 63:25;
#if defined(DF_IOS_PORT)
    if (TOUCH_UI && appleDisplay.minTap>pitch) { rows=4; pitch=78; }
#endif
    int first=TOUCH_UI ? touchList(k,OUTINGS,rows,k-2) : 0;
#if defined(__APPLE__)
    if (TOUCH_UI) {
        appleDisplay.list.pitch=pitch;
        rect(282,63+313*first/OUTINGS,3,313*rows/OUTINGS,SEA,255);
    }
#endif
    for (int i = first; i < first+rows; i++) {
        int y = (TOUCH_UI ? 63+(pitch-24)/2:73) + pitch*(i-first);
        bool seen = p->spied >> i & 1, active = i == k;
        touchCell(30,y-(pitch-24)/2,250,pitch,TOUCH_SPY,i,0);
        touchName(seen ? spied[i].name : canSpy(p,outings[i].area) ? places[outings[i].area].name : "Somewhere new");
        if (active)
            rect(30, TOUCH_UI ? y-(pitch-24)/2+2:y-2, 250, TOUCH_UI ? pitch-4:25, SEA, 255);
        label(38, y, 0, active ? CREAM : seen ? INK : 0x96704e, "%s", seen ? spied[i].name : canSpy(p, outings[i].area) ? places[outings[i].area].name : "Somewhere new");
        if (seen)
            icon(254, y - 1, 22, I_CHECK, active ? GOLD : SEA);
    }
    bool seen = p->spied >> k & 1;
    label(-TITLE_X, 25, 0, PRESS, "Spotted   %d of %d", spiedCount(p), OUTINGS);
    label(TEXT_X, 78, 1, seen ? SEA : RIBBON, "%s", seen ? "There it is!" : "Keep an eye out");
    paragraph(seen ? spied[k].story : spied[k].clue, TEXT_X, 123, TEXT_WIDTH, INK);
    label(TEXT_X, 290, 0, SEA, "%s", canSpy(p, outings[k].area) ? places[outings[k].area].name : "Somewhere you haven't been yet");
    label(TEXT_X, 315, 0, PRESS, "%s", spied[k].when);
    if (spiedCount(p) == OUTINGS)
        label(TEXT_X, 350, 0, RIBBON, "You've got very good eyes.");
    label(-320, 415, 0, TEAL, "Up / Down   Choose one");
    label(-320, 446, 0, CREAM, "A   Show me the way       B   Back");
}
bool spyFits(int k) {
    return textWidth(spied[k].name, 0) <= 212 && textWidth(places[outings[k].area].name, 0) <= 212 && textWidth(spied[k].when, 0) <= TEXT_WIDTH &&
           proofParagraph(spied[k].story, TEXT_X, 123, TEXT_WIDTH, INK) <= 285 && proofParagraph(spied[k].clue, TEXT_X, 123, TEXT_WIDTH, INK) <= 285;
}

void fieldBookPanel(const Game *g) {
    const Save *p = &g->p;
    int k = g->row, stage = research(p, k);
    const Plate *q = folio + k;
    int list[PLATE_COUNT], pos = 0, n = leafNumbers(p, q->group, list);
    while (pos < n && list[pos] != k)
        ++pos;
    paperBook();
    if (g->folioView == LEAF_SPY) {
        spyPage(g);
        return;
    }
    if (g->folioView == LEAF_SECTIONS) {
        allSections(p, k);
        return;
    }
    plateSide(p, k, stage);
#if defined(__APPLE__)
    if (TOUCH_UI) {
        drawText(-TITLE_X,14,0,PRESS,divisions[q->group],164);
        label(-TITLE_X,39,0,SEA,"%d / %d",pos+1,n);
        touchButton(320,11,60,60,"<",L);
        touchName("Previous section");
        touchButton(552,11,60,60,">",R);
        touchName("Next section");
    } else
#endif
        label(-TITLE_X, 25, 0, PRESS, "L1   %s   %d / %d   R1", divisions[q->group], pos + 1, n);
    if (g->folioView == LEAF_INDEX) {
        leafIndex(p, k, list, n);
        return;
    }
    bool folk = k >= LEAF_FOLK, wild = k < KINDS, illustrated = stage >= PICTURE, detail = g->folioView == LEAF_DETAIL;
    const char *title = folk ? (!stage ? "Where to look" : !detail ? "Hello!" : stage == FIELD_NOTE ? "Between friends" : "Get to know them")
                        : detail ? (stage == FIELD_NOTE ? "In the margin" : "What to watch for")
                        : wild && !illustrated ? "Where to look"
                                               : "From the field";
    label(TEXT_X, 78, 1, detail ? SEA : RIBBON, "%s", title);
    const char *copy = folk ? (!stage ? q->question : !detail ? q->opening : stage == FIELD_NOTE ? q->answer
                               : folkTalker(k - LEAF_FOLK) ? "Say hello, and then press R1. Ask them about something."
                                                           : "Say hello to somebody else, and then come back. They like it when you come back.")
                       : detail ? (stage == FIELD_NOTE ? q->answer : q->question)
                       : wild ? (illustrated ? kinds[k].notes : kinds[k].habitat)
                              : q->opening;
    if (folk && !detail && folkSite(p, k - LEAF_FOLK) == BUCKET_STALL)
        copy = cartAge(p->wheel) < CART_TICKS ?
               "The cart is on the road. Wait at the striped pitch next to Vico in Brindlewick." :
               "All four wheels made it. Look for the striped stall next to Vico in Brindlewick.";
    if (folk && !detail && livesWithYou(p) && everybody[k - LEAF_FOLK].site == JUNIPER + partnerOf(p)) {
        if (outWalking(p))
            copy = p->riding ? "Get down from Rowan to talk. Your friend will catch up with you on foot."
                   : walkingWithYou(p) ? "Stop and turn around to talk. Hang both hats by the cottage door when you get home."
                                       : "Your friend will catch up when you're back on the road. Both hats go on the hook at home.";
        else
            copy = gardenHours(p) ? "Look by the kitchen garden until six. Ask about a walk at the two hats by the door."
                                  : "Inside the cottage until eight in the morning. Ask about a walk at the two hats by the door.";
    }
    paragraph(copy, TEXT_X, 123, TEXT_WIDTH, INK);
    const char *place = firstPlace(p, k);
    if (place) {
        label(TEXT_X, 280, 0, SEA, "First seen    %s", place);
        unsigned v = firstStamp(p, k);
        label(TEXT_X, 305, 0, PRESS, "%s  /  %s", v & DUSK_NOTED ? "Night" : "Day",
              v & RAIN_NOTED ? "Rain" : "Dry");
    } else if (k == LEAF_TROUT) {
        label(TEXT_X, 280, 0, SEA, "Catches   %d     Best   %d cm", p->catches, p->longest);
    }
    if (wild && !illustrated) {
        paragraph(g->p.riding ? "B to dismount. Face it and hold L1 to draw."
                              : "Stand still, face it and hold L1 to sketch.",
                  TEXT_X, 332, TEXT_WIDTH, PRESS);
    } else if (wild && k >= IVI_PAGES) {
        if (TOUCH_UI) {
            bool call=p->area==FIELD;
            touchButton(320,334,call?112:292,60,call?"Call":"Imitate the call",X);
            if (call) touchButton(437,334,175,60,"Find Ivi",Y);
        } else {
        rect(318, 331, 290, 33, SEA, 255);
        label(-463, 335, 0, GOLD, "%s",
              p->area == FIELD ? "X   Call      Y   Find Ivi" : "X   Imitate the call");
        }
    } else if (!detail && stage == FIELD_NOTE) {
        if (TOUCH_UI) touchButton(320,334,292,60,folk?"Something you know":"Read the field note",SHOT);
        else label(TEXT_X, 343, 0, SEA, folk ? "R2   Something you know" : "R2   Read the field note");
    }
    label(-320, 415, 0, TEAL, "Left / Right   Page      %s      B   Back",
          p->latestNote ? "Down   Index      Up   Latest" : "Up / Down   Index");
    if (folk) {
        label(-320, 446, 0, CREAM, "A   Show me the way      %sY   All sections", !stage ? "" : detail ? "R2   Hello      " : "R2   Notes      ");
        return;
    }
    const char *action = !wild                           ? ""
                         : k < IVI_PAGES && !p->softStep ? "A   Track quest"
                         : fieldPin(g) == k              ? "A   End trail"
                         : outside(p->area)              ? "A   Find animal"
                                                         : "A   Return";
    label(-320, 446, 0, CREAM, "%s%s%s%s", action, wild ? "      R2   " : "A or R2   ",
          detail ? "Field page" : "Notes", wild && illustrated ? "      L2   Live model" : wild && detail ? "" : "      Y   All sections");
}
