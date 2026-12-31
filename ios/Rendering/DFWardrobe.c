#include "DFPanels.h"

// Keep the live traveler and the arched window clear on the left.
// The six commands share the same geometry for drawing, tapping and
// accessibility as every row of the mirror.
void dfMirror(const Game *g,const char *who,const char *const keys[],const char *const values[],
              const Color picks[]) {
    const bool home = g->page==DRESSING;
    const int x = 269, w = 359;
    touchBox(x,10,w,398,13,INK,248);
    const char *title = *who ? who : home ? "Your wardrobe" : "A road in the light";
    drawText(-x-w/2,15,1,GOLD,title,w-28);
    const char *hint = g->trims ? "Finishing touches" : home ? "Hair and clothing" : "The first dawn in 300 years.";
    const char *help = home ? "Back leaves your look unchanged." :
                       g->trims ? "Turn to see your cloak sign." : "And a bell without a clapper.";
    drawText(-x-w/2,48,0,TEAL,hint,w-22);
    drawText(-x-w/2,72,0,CREAM,help,w-22);
    int rows = lookRows(g), pitch = 305/rows;
    for (int i=0; i<rows; ++i) {
        int part = lookRow(g,i), y = 99+i*pitch;
        bool hot = i==g->row;
        int top = y+(pitch-24)/2;
        touchBox(x+6,y+2,w-12,pitch-4,9,hot ? SELECTED : 0x1f3249,255);
        touchBox(x+6,y+2,56,pitch-4,9,hot ? 0x3e7075 : 0x284159,255);
        static const int glyphs[] = {I_SHIELD,I_RUSH,I_LEAF,I_SUN,I_PEOPLE,
                                     I_WARD,I_MEND,I_SPARK,I_CROWN,I_PACK};
        _Static_assert(COUNT(glyphs)==LOOK_CHOICES,"mirror glyphs");
        icon(x+69,top+1,23,glyphs[part],hot ? GOLD : TEAL);
        drawText(-x-34,top,0,TEAL,"<",36);
        drawText(x+100,top,0,hot ? GOLD : CREAM,keys[part],95);
        drawText(-x-w+29,top,0,TEAL,">",36);
        if (picks[part]) {
            touchBox(x+212,top-4,82,32,7,0x101829,255);
            touchBox(x+214,top-2,78,28,5,picks[part],255);
        } else drawText(-x-254,top,0,CREAM,values[part],111);
        char previous[80];
        snprintf(previous,sizeof previous,"Previous %s",keys[part]);
        touchRegion(x+4,y,61,pitch,i,LEFT,0);
        touchName(previous);
        touchRegion(x+65,y,w-69,pitch,i,RIGHT,0);
        touchName(keys[part]);
        if (hot) {
            snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s. %s %s",
                     title,hint,keys[part],picks[part] ? "" : values[part]);
            appleDisplay.readingFrame = (DFPrompt){x,12,w,83};
        }
    }
    touchButton(12,414,85,61,"Back",B);
    touchButton(103,414,103,61,g->closeUp ? "Full view" : "Zoom",X);
    touchButton(212,414,84,61,"Turn",Y);
    if (!home) touchButton(302,414,89,61,"Name",START);
    touchButton(home ? 302 : 397,414,home ? 196 : 101,61,g->trims ? "Style" : "Details",SELECT);
    touchButton(504,414,124,61,home ? "Keep" : "Begin",A);
}

void dfNamePanel(const Game *g) {
    const Pen *pen = &g->pen;
    bool pet = g->page==NAMING;
    char nickname[7] = {0};
    if (pet) nameText(g->nickname,nickname);
    const char *text = pet ? nickname : pen->text;
    int n = (int)strlen(text), length = pet ? 6 : NAME_LETTERS;
    int focus = pet ? g->letter : pen->letter;
    rect(0,0,640,480,INK,179);
    dfPanelPaper(640);
    const char *title = pet ? (g->naming ? "A name for Cinder" : "A name for Reed") :
                        "What's your name, traveler?";
    drawText(-320,28,1,GOLD,title,565);
    int left = 320-length*24;
    for (int i=0; i<length; ++i) {
        int x = left+48*i;
        touchBox(x+2,83,44,50,8,i==n ? SELECTED : 0x1e3249,255);
        if (i<n) label(-x-24,91,1,CREAM,"%c",text[i]);
    }
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"Name, %s. %d of %d letters.",
             n ? text : "empty",n,length);
    appleDisplay.readingFrame = (DFPrompt){left,83,length*48,50};
    drawText(-320,144,0,MUTED,pet ? "An empty name restores the original." :
             "Up to twelve letters. You can change it later.",563);
    for (int i=0; i<27; ++i) {
        int x = 23+i%9*66, y = 181+i/9*68;
        bool hot = i==focus;
        char letter[] = {(char)('A'+i),0};
        touchBox(x+3,y+3,60,62,9,hot ? SELECTED : 0x243b53,255);
        if (i==26) icon(x+17,y+18,32,I_CHECK,TEAL);
        else drawText(-x-33,y+17,1,hot ? GOLD : CREAM,letter,52);
        touchCell(x,y,66,68,TOUCH_LETTER,i,A);
        touchName(i==26 ? "Done" : letter);
    }
    touchButton(26,397,180,61,"Back",B);
    touchButton(215,397,195,61,"Delete",X);
    touchButton(419,397,195,61,"Keep",Y);
}

static float ease(float fraction) {
    float t = clamp(fraction,0,1);
    return t*t*(3-2*t);
}

// Button turns and changes of lens take a fraction of a second. Free
// drags still drive the model directly. Apply only at presentation time,
// keeping a committed choice, input and the save independent of the lens.
void dfMirrorPose(const Game *g,float *angle,float *zoom) {
    DFMirrorState *m = &appleDisplay.mirror;
    int key = 1+g->page+256*((g->page==BOOK ? g->bookTab : 0)+16*g->slot);
    float time = renderPose(g);
    float delta = remainderf(g->spin-m->target,2*PI);
    float close = g->closeUp ? 1.f : 0.f;
    if (m->key!=key || g->poseTime<m->tick || g->poseTime-m->tick>6 || g->opt.steady) {
        *m = (DFMirrorState){.key=key,.target=g->spin,.angle=g->spin,
                             .zoom=close,.zoomFrom=close,.zoomTo=close};
    } else {
        if (fabsf(delta)>1.45f && m->dragTick!=g->poseTime) {
            m->offset = remainderf(m->angle-g->spin,2*PI);
            m->turnStart = g->poseTime-1;
        } else if (fabsf(delta)>.0001f) {
            // Continuous stick movement takes over from the button.
            m->offset = 0;
        }
        if (close!=m->zoomTo) {
            m->zoomFrom = m->zoom;
            m->zoomTo = close;
            m->zoomStart = g->poseTime-1;
        }
        if (time-m->turnStart>=17) m->offset = 0;
        m->target = g->spin;
        m->angle = g->spin + m->offset*(1-ease((time-m->turnStart)/17.f));
        m->zoom = m->zoomFrom+(m->zoomTo-m->zoomFrom)*ease((time-m->zoomStart)/13.f);
    }
    m->tick = g->poseTime;
    *angle = m->angle;
    *zoom = m->zoom;
}
