#include "DFPanels.h"
#include <stdio.h>

// Both layouts project the authored chart into the space left by the
// finger-sized navigation controls. Badge art can be much smaller than
// its hit area. Nearby stops share the map's existing choice sheet.
typedef struct {
    DFPrompt paper, card;
    int x[FAR_STOPS], y[FAR_STOPS], states[FAR_STOPS];
    int here, pin, star;
    bool current, side;
    const Task *deed;
    int quest;
} World;

static const char *nameOf(const Save *p,int i) {
    if (i==MAP_INN) return p->inn&OWN_INN ? innTitle(p) : "The old inn";
    return places[farStops[i].area].name;
}

static void worldRoad(const World *m,int i) {
    int a = farStops[i].from;
    if (a<0 || m->states[a]==PLACE_HIDDEN || m->states[i]==PLACE_HIDDEN) return;
    int x = m->x[a], y = m->y[a], dx = m->x[i]-x, dy = m->y[i]-y;
    int steps = (int)roundf(hypotf(dx,dy)/8.f);
    bool walked = m->states[i]==PLACE_BEEN;
    for (int j=1; j<steps; ++j) {
        int u = x+dx*j/steps, v = y+dy*j/steps;
        int s = walked ? 3 : 2;
        touchBox(u-s,v-s,2*s,2*s,s,0xffe9ae,218);
        touchBox(u-s+1,v-s+1,2*s-2,2*s-2,s-1,walked ? 0x5b3226 : 0xa35138,255);
    }
}

static void disc(int x,int y,int r,Color ink,int alpha) {
    touchBox(x-r,y-r,2*r,2*r,r,ink,alpha);
}

static void badge(const Game *g,const World *m,int i,int mark) {
    int x = m->x[i], y = m->y[i], state = m->states[i];
    bool hot = i==g->far.at, danger = farStops[i].danger;
    int r = danger ? 12 : 14;
    if (hot) {
        disc(x,y,21,0x301e32,255);
        disc(x,y,20,0xfff7d6,255);
        disc(x,y,18,0xbe3336,255);
    } else disc(x,y+2,r+3,0x351e2d,105);
    disc(x,y,r+2,0x3b2430,255);
    disc(x,y,r+1,0xfade96,255);
    disc(x,y,r,state==PLACE_NEW ? 0xffedb3 : danger ? 0x953648 : 0x184859,255);
    if (state==PLACE_NEW) {
        touchBox(x-2,y-9,4,12,2,0xab342c,255);
        disc(x,y+7,2,0xab342c,255);
    } else {
        icon(x-r+3,y-r+3,2*r-6,mark,danger ? 0xffecd0 : 0xffd878);
        if (g->far.ring && i!=m->here) {
            disc(x+11,y-11,9,0x402231,255);
            icon(x+4,y-18,14,I_BELL,0xffe48c);
        }
    }
    int side = (int)fmax(appleDisplay.minTap,46);
    DFPrompt p = m->paper;
    touchCell((int)clamp(x-side/2,p.x,p.x+p.w-side),(int)clamp(y-side/2,p.y,p.y+p.h-side),
              side,side,TOUCH_FAR,i,0);
    touchName(nameOf(&g->p,i));
}

static void worldMarks(const Game *g,const World *m) {
    float t = g->opt.steady ? 0 : g->poseTime*DT;
    if (m->star>=0 && m->states[m->star]!=PLACE_HIDDEN) {
        int x = m->x[m->star]-14, y = m->y[m->star]-13+(int)(1.7f*sinf(2.4f*t));
        disc(x,y,10,0x9a3031,255);
        icon(x-8,y-8,16,I_SPARK,0xffda55);
    }
    if (m->pin>=0 && m->states[m->pin]!=PLACE_HIDDEN) {
        int x = m->x[m->pin], y = m->y[m->pin]-18;
        icon(x-12,y-12,24,I_PIN,INK);
        icon(x-10,y-10,20,I_PIN,0xff533e);
    }
    int x = m->x[m->here]+12, y = m->y[m->here]-10;
    if (m->here==m->pin) y += 21;
    int wave = (int)(2*sinf(3*t));
    rect(x,y-16,2,20,INK,255);
    inkFace((Point){x+2,y-16},(Point){x+20,y-10+wave},(Point){x+2,y-3},INK,255);
    inkFace((Point){x+2,y-15},(Point){x+17,y-10+wave},(Point){x+2,y-5},0xfb493c,255);
}

static void placeCard(const Game *g,const World *m) {
    int i = g->far.at;
    const Save *p = &g->p;
    const FarStop *s = farStops+i;
    bool here = i==m->here, pinned = i==m->pin, star = i==m->star;
    bool fresh = m->states[i]==PLACE_NEW, ring = g->far.ring;
    const char *title = nameOf(p,i);
    const char *tag = s->danger ? "Optional danger" : here && pinned ? "Here with your pin"
                      : here ? "You are here" : pinned ? "Your pin"
                      : star ? (m->current ? "Your story" : "A story to try")
                      : fresh ? "Somewhere new!" : ring ? bellName(i) : "Visited";
    const char *words = ring && here ? bellWords(p,i) : fresh ? s->news
                        : i==MAP_INN && !(p->inn&OWN_INN) ?
                          "An old inn with a very good kettle. The price is on the board outside."
                        : s->words;
    char reply[256], hint[256] = {0};
    if (g->notice) {
        touchWording(g->msg,reply,sizeof reply);
        words = reply;
    } else if (pinned) snprintf(hint,sizeof hint,"%s",pinTitle(g));
    else if (star) snprintf(hint,sizeof hint,"%s",m->current ? m->deed->goal : questTitle(m->quest));
    else if (!fresh) {
        for (int k=0; k<SIDE_NOTICES; ++k) {
            if (sideOpen(p,k) && farStopOf(sideArea(p,k))==i) {
                snprintf(hint,sizeof hint,"On the board: %s",sideNotice(k)->title);
                break;
            }
        }
    }

    DFPrompt c = m->card;
    Color tone = s->danger ? RUST : pinned ? GOLD : TEAL;
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s. %s%s%s",
             title,tag,words,*hint ? " " : "",hint);
    appleDisplay.readingFrame = c;
    int x = c.x+6, y = c.y, w = c.w-12;
    if (m->side) {
        touchBox(c.x,c.y,c.w,c.h,12,0x1a3047,255);
        x += 8;
        w -= 16;
        drawText(x,y+15,1,GOLD,title,w);
        drawText(x,y+54,0,tone,tag,w);
        rect(x,y+89,w,1,0x65808c,255);
        y = dfPanelWrap(x,y+99,w,5,words,g->notice ? GOLD : CREAM);
        if (*hint) {
            y += 14;
            icon(x,y,23,pinned ? I_PIN : star ? I_SPARK : I_BOOK,GOLD);
            dfPanelWrap(x+30,y,w-30,(c.y+c.h-y)/25,hint,GOLD);
        }
    } else {
        int tagWidth = (int)fminf(w*.43f,textWidth(tag,0));
        drawText(x,y,1,GOLD,title,w-tagWidth-12);
        drawText(x+w-tagWidth,y+6,0,tone,tag,tagWidth);
        int end = dfPanelWrap(x,y+35,w,2,words,g->notice ? GOLD : CREAM);
        if (*hint && end+24<=y+c.h) {
            icon(x,end,23,pinned ? I_PIN : star ? I_SPARK : I_BOOK,GOLD);
            drawText(x+30,end,0,GOLD,hint,w-30);
        }
    }
}

void dfWorldPanel(const Game *g,const unsigned char badges[FAR_STOPS]) {
    const Save *p = &g->p;
    int width = touchWidth(), at = g->far.at;
    bool ring = g->far.ring;
    World m = {.here=farStopOf(p->area),.pin=pinnedStop(g),.side=width>=807};
    farStates(p,m.states);
    m.quest = completed(p,p->tracked) ? nextStory(p,0) : p->tracked;
    int story = p->area;
    m.deed = m.quest>=0 ? journeysEnd(g,m.quest,&story) : NULL;
    m.star = m.deed ? farStopOf(story) : -1;
    m.current = m.quest==p->tracked && m.quest>=0 && !completed(p,m.quest);
    int h = (int)fmax(appleDisplay.minTap,48), top = 21+h, foot = 460-h;
    dfPanelPaper(width);
    int header = 13+(h-24)/2;
    int right = width-20, arrow = h>62 ? h : 62;
    int prev = right-2*arrow-120;
    drawText(26,header-5,1,GOLD,ring ? "Ring for where?" : "The world",width-418);
    char count[48];
    snprintf(count,sizeof count,"%d visited",farFound(p));
    drawText(prev-18-textWidth(count,0),header,0,TEAL,count,122);
    touchButton(prev,13,arrow,h,"<",L);
    touchName("Previous place");
    touchChoiceButton(prev+arrow+6,13,108,h,"Places",TOUCH_FAR_LIST,at,0);
    touchButton(right-arrow,13,arrow,h,">",R);
    touchName("Next place");

    int split = width-281;
    m.paper = (DFPrompt){21,top,m.side ? split-34 : width-42,foot-top-(m.side ? 11 : 102)};
    m.card = m.side ? (DFPrompt){split,top,width-20-split,foot-top-11} :
                      (DFPrompt){20,foot-94,width-40,88};
    DFPrompt a = m.paper;
    rect(a.x-2,a.y-2,a.w+4,a.h+4,0xac814e,255);
    dfWorldPicture(a.x,a.y,a.w,a.h);
    for (int i=0; i<FAR_STOPS; ++i) {
        m.x[i] = a.x+(farStops[i].x*a.w+320)/640;
        m.y[i] = a.y+((farStops[i].y-42)*a.h+150)/300;
    }
    for (int i=0; i<FAR_STOPS; ++i) worldRoad(&m,i);
    for (int i=0; i<FAR_STOPS; ++i)
        if (m.states[i]!=PLACE_HIDDEN && i!=at)
            badge(g,&m,i,i==MAP_DRIP ? I_FISH : badges[i]);
    badge(g,&m,at,at==MAP_DRIP ? I_FISH : badges[at]);
    worldMarks(g,&m);
    placeCard(g,&m);

    bool fresh = m.states[at]==PLACE_NEW, visit = !ring && !fresh;
    const char *action = ring && at==m.here ? NULL : ring && !fresh ? "Ring!"
                       : at==m.pin ? "Follow pin" : ring ? "Walk there"
                       : at==m.here ? (p->area==farStops[at].area ? "Find bell" : NULL)
                       : "Pin area";
    int columns = 1+visit+!!action, col = (width-34)/columns;
    touchButton(20,foot,col-6,h,ring ? "Let go" : "Back",B);
    if (visit) touchButton(20+col,foot,col-6,h,"Closer",X);
    if (action) touchButton(20+(columns-1)*col,foot,col-6,h,action,A);
}
