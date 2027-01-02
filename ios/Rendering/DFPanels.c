#include "DFPanels.h"
#include "../../src/render/textflow.h"
#include "conversations.h"
#include "animal.h"
#include "naturalist.h"

// The UI keeps the game's type metrics and 480-line baseline. These
// screens also use the available safe width and the caller's point scale.
void dfPanelPaper(int width) {
    int h = appleDisplay.page==MAP ? 473 : 466;
    touchBox(9,12,width-16,h-5,19,0x061220,140);
    touchBox(6,6,width-12,h,18,0x826f4a,240);
    touchBox(7,7,width-14,h-2,17,0x10192b,249);
}
void dfPanelDivider(int width,int y) {
    rect(26,y,width-52,1,0x92784e,210);
}
void dfFooterButton(int w,int i,int n,const char *text,int command) {
    int x = 20+(w-34)*i/n, end = 20+(w-34)*(i+1)/n;
    touchButton(x,400,end-x-6,62,text,command);
}
int dfPanelRows(int height,int requested) {
    int available = height/(appleDisplay.minTap>0 ? appleDisplay.minTap : 44);
    return available<3 ? 3 : available<requested ? available : requested;
}
void dfPanelTrack(int x,int y,int h,int first,int n,int rows) {
    if (n<=rows) return;
    touchBox(x,y,5,h,2,0x31445c,255);
    int thumb = h*rows/n;
    if (thumb<14) thumb = 14;
    touchBox(x,y+(h-thumb)*first/(n-rows),5,thumb,2,0xe4b862,255);
}

// A short safe area makes the same printed button smaller in points.
// Give the fingertip the free space around it. Keep every original
// pixel, stop at the next control and leave overlapping map pins to
// the chart's own nearest-marker rule. UIKit reads these same bounds.
typedef struct {
    TouchRegion *control;
    int start, end, across, far, size, latest;
} HitSpan;

static void padAxis(bool vertical) {
    const int n=appleDisplay.count,minimum=appleDisplay.minTap;
    HitSpan row[COUNT(appleDisplay.regions)];
    int limit=vertical ? 480 : touchWidth();
    bool compact=false;
    for (int i=0;i<n;i++) {
        TouchRegion *r=appleDisplay.regions+i;
        int start=vertical ? r->y:r->x, size=vertical ? r->h:r->w;
        int across=vertical ? r->x:r->y, far=across+(vertical ? r->w:r->h);
        bool pin=r->target==TOUCH_MARK || r->target==TOUCH_REGION || r->target==TOUCH_FAR;
        int want=pin || size>=minimum ? size:minimum;
        compact |= want>size;
        row[i]=(HitSpan){r,start,start+size,across,far,want,start};
    }
    if (!compact) return;
    // Work in spatial order, independent of the painting order. In a
    // stack, a centered top row can otherwise starve the last one.
    for (int i=1;i<n;i++) {
        HitSpan r=row[i];
        int j=i;
        while (j && row[j-1].start>r.start) { row[j]=row[j-1]; j--; }
        row[j]=r;
    }
    // Reserve room for following rows before sharing any free space.
    for (int i=n-1;i>=0;i--) {
        HitSpan *r=row+i;
        if (r->size==r->end-r->start) continue;
        int high=limit;
        for (int j=i+1;j<n;j++) {
            HitSpan b=row[j];
            if (b.start>=r->end && r->across<b.far && b.across<r->far && b.latest<high)
                high=b.latest;
        }
        if (high<r->end) high=r->end;
        if (high-r->size<r->latest) r->latest=high-r->size;
    }
    for (int i=0;i<n;i++) {
        HitSpan *r=row+i;
        int extra=r->size-(r->end-r->start);
        if (!extra) continue;
        int low=0;
        for (int j=0;j<i;j++) {
            HitSpan b=row[j];
            if (b.end<=r->start && r->across<b.far && b.across<r->far) {
                int edge=b.latest+b.size;
                if (edge>low) low=edge;
            }
        }
        if (low>r->latest) {
            // A panel which cannot fit needs a new layout. Never take
            // existing pixels from its neighbor to mask the shortfall.
            r->size-=low-r->latest;
            r->latest=low;
        }
        int at=(int)clamp(r->start-extra/2,low,r->latest);
        r->latest=at;
        if (vertical) { r->control->y=at; r->control->h=r->size; }
        else { r->control->x=at; r->control->w=r->size; }
    }
}

void dfPanelPadding(void) {
    padAxis(false);
    padAxis(true);
}

void touchPause(const Game *g, const char *journey) {
    int width = touchWidth();
    dfPanelPaper(width);
    int split = width-198;
    icon(28,29,39,g->card || g->lowPower ? I_BELL : I_CROWN,GOLD);
    if (g->card) {
        char problem[144];
        snprintf(problem,sizeof problem,"Save failed! %s",cardReason(g->card));
        drawText(81,19,0,RUST,problem,split-96);
        drawText(81,48,0,CREAM,g->card==CARD_READ_ONLY ? "Your progress is read-only." :
                 "Keep the game open and try Save now.",split-96);
    } else {
        drawText(81,14,1,GOLD,places[g->p.area].name,split-96);
        char message[256];
        if (g->notice) touchWording(g->msg,message,sizeof message);
        else if (g->lowPower)
            snprintf(message,sizeof message,"Battery %d%%   Plug in and save now",g->battery);
        drawText(82,50,0,g->lowPower ? GOLD : TEAL,
                 g->notice || g->lowPower ? message : journey,split-98);
    }
    int resume=(int)fmax(61,appleDisplay.minTap);
    touchChoiceButton(split,(93-resume)/2,170,resume,"Resume",TOUCH_ROW,0,A);
    dfPanelDivider(width,87);
    const char *primary[] = {"What next?", "Field notes", "Save now", "Settings",
                             "Touch controls", "Save and return to title"};
    const char *secondary[] = {"Quests", "Story", "World map", "Travels", "Portrait", "Recap"};
    const int buttons[] = {X, Y, L, R, SPRINT, SHOT};
    const int icons[] = {I_COMPASS, I_LEAF, I_CHECK, I_HAMMER, I_WARD, I_HOME,
                         I_BOOK, I_LAMP, I_PIN, I_FAR, I_PEOPLE, I_MOON};
    // Four rows instead of six on the shortest phones. Keep the six
    // primary actions together, in reading order, above the quick links.
    bool wide=appleDisplay.minTap>61 && width>=802;
    int mid=width/2+18,h=wide ? 91 : 61;
    for (int i=0; i<6; ++i) for (int col=0; col<2; ++col) {
        int y = 94+i*h, x = col ? mid+4 : 22, w = col ? width-26-mid : mid-26;
        if (wide) {
            int pitch=(width-36)/3;
            y=94+(i/3+2*col)*h;
            x=22+i%3*pitch;
            w=pitch-8;
        }
        bool hot = !col && g->row==i+1;
        Color ink = hot ? GOLD : CREAM;
        touchBox(x,y+3,w,h-6,9,hot ? SELECTED : (col ? 0x1d3149 : 0x203952),255);
        icon(x+14,y+h/2-14,28,icons[i+6*col],hot ? GOLD : col ? TEAL : 0xe3be7b);
        const char *name = col ? secondary[i] : primary[i];
        bool saved = !col && i==2 && g->saved;
        drawText(x+54,y+h/2-12,0,ink,name,w-(saved ? 142 : 63));
        if (saved) drawText(x+w-77,y+h/2-12,0,TEAL,"Saved",70);
        if (col) touchCell(x,y,w,h,TOUCH_ACTION,0,buttons[i]);
        else touchRegion(x,y,w,h,i+1,A,0);
        touchName(name);
    }
}

void touchSettings(const Game *g) {
    const Settings *s = &g->opt;
    const char *names[] = {"Difficulty", "Default guide", "Aim assist", "Look speed", "Invert vertical",
                           "Master volume", "Music", "Effects", "World detail", "Performance",
                           "Movement dead zone", "Steady camera", "View", "Running", "Auto turn"};
    const char *mode[] = {"Story", "Adventure", "Legend"};
    const char *running[] = {"Rim or hold", "Tap Run", "Always"};
    const char *detail[] = {"Low", "Balanced", "High", "Ultra"};
    const char *values[] = {mode[s->mode], s->guide && s->trail ? "With lights" : NULL,
                            NULL,NULL,NULL,NULL,NULL,NULL,detail[s->res],NULL,NULL,
                            s->steady ? "On" : "Off", s->firstPerson ? "First person" : "Third person",
                            running[s->running], NULL};
    int numbers[] = {0,s->guide,s->assist,s->speed,s->invert,s->volume,s->music,s->effects,
                     0,s->stats,deadPercent(s->deadzone),
                     s->steady,s->firstPerson,s->running,s->follow};
    int width = touchWidth(), left = 25, right = width-36;
    dfPanelPaper(width);
    drawText(33,27,1,GOLD,"Settings",158);
    int rows = dfPanelRows(378,8), pitch = 378/rows;
    int first = touchList(g->row,COUNT(names),rows,g->row-rows/2);
    appleDisplay.list.pitch = pitch;
    char position[24];
    snprintf(position,sizeof position,"%d / %d",g->row+1,COUNT(names));
    drawText(193,32,0,MUTED,position,width-552);
    if (!g->shelf.settings) touchButton(width-338,15,132,61,"My guide",Y);
    touchButton(width-197,15,170,61,"Save and back",B);
    dfPanelDivider(width,83);
    for (int i=first; i<first+rows; ++i) {
        int y = 86+(i-first)*pitch, baseline = y+(pitch-24)/2;
        bool hot = i==g->row;
        touchBox(left,y+2,right-left,pitch-4,9,hot ? SELECTED : 0x1c3047,255);
        int edge = (int)fmax(64,pitch+2), minus = width/2-24, plus = right-edge;
        drawText(left+17,baseline,0,hot ? GOLD : CREAM,names[i],minus-left-24);
        char val[32];
        if (i == 10) snprintf(val,sizeof val,"%d%%",numbers[i]);
        else if (i == 3 || (i >= 5 && i <= 7)) snprintf(val,sizeof val,"%d",numbers[i]);
        else snprintf(val,sizeof val,"%s",values[i] ? values[i] : numbers[i] ? "On" : "Off");
        int middle = (minus+edge+plus)/2;
        drawText(-middle,baseline,0,TEAL,val,plus-minus-edge-8);
        for (int side=0; side<2; ++side) {
            int x = side ? plus : minus;
            touchBox(x+1,y+3,edge-2,pitch-6,8,hot ? 0x396f70 : 0x2b465e,255);
            int cx = x+edge/2, cy = y+pitch/2;
            touchBox(cx-10,cy-2,20,4,2,CREAM,245);
            if (side) touchBox(cx-2,cy-10,4,20,2,CREAM,245);
        }
        touchRegion(left,y,minus-left,pitch,i,0,0);
        touchName(names[i]);
        touchRegion(minus,y,edge,pitch,i,LEFT,0);
        char action[80];
        snprintf(action,sizeof action,"Decrease %s",names[i]);
        touchName(action);
        touchRegion(minus+edge,y,right-minus-edge,pitch,i,RIGHT,0);
        snprintf(action,sizeof action,"Increase %s, %s",names[i],val);
        touchName(action);
    }
    dfPanelTrack(right+10,88,pitch*rows-4,first,COUNT(names),rows);
}

// A board selection describes the current quest or job. All changes
// to the player's progress still go through browseContents on a tap.
typedef struct {
    const char *title, *line, *text;
    char heading[128], action[192], status[160];
    int icon;
    bool pin, done, paid;
} Slip;

static Slip jobSlip(const Game *g,int i) {
    static const int symbol[JOB_SLOTS] = {I_LEAF,I_PACK,I_COMPASS,I_PAW,I_SHIELD};
    const QuestList *q = &g->index;
    const Save *p = &g->p;
    bool receipt = i==q->slip && q->reply;
    int id = receipt ? q->reply : shownJob(p,i);
    const Job *j = jobAt(id);
    bool held = heldJob(p,i), ready = receipt || jobReady(p,i);
    // Payment advances the offer. The receipt belongs to the old
    // commission and the recorded verdict, even when the next ask varies.
    bool wrong=receipt && q->wrong;
    int coins=wrong ? j->pay/2 : j->pay;
    const char *text=receipt ? (wrong ? commissionAt(id)->wrong : j->thanks)
                             : jobAsk(p,i,id);
    Slip card = {.title=j->title,.line=j->client,.text=text,
                 .icon=ready ? I_CHECK : id==SOFT_PRINTS ? I_PAW : symbol[i],
                 .pin=held && workSlot(g)==i, .done=ready,.paid=receipt};
    snprintf(card.heading,sizeof card.heading,"%s    /    %d coins",j->client,coins);
    if (i!=q->slip) return card;
    if (receipt) snprintf(card.action,sizeof card.action,"%s paid %d coins",j->client,coins);
    else snprintf(card.action,sizeof card.action,"%s",
                  held ? jobTask(g,i)->goal : "On the board until sunrise");
    if (g->notice) touchWording(g->msg,card.status,sizeof card.status);
    else if (q->letGo) snprintf(card.status,sizeof card.status,"Give this job back? You can take it again.");
    else if (receipt) snprintf(card.status,sizeof card.status,"%s",wrong ? "Half pay this time" : "A new slip is up");
    else {
        char status[160];
        jobStatus(g,i,status,sizeof status);
        touchWording(status,card.status,sizeof card.status);
    }
    return card;
}

static Slip storySlip(const Game *g,int i,const char *kind,const char *result) {
    const QuestList *q = &g->index;
    const Save *p = &g->p;
    int id = q->ids[i], k = id-QUEST_COUNT;
    const SideNotice *side = sideNotice(k);
    int area = side ? sideArea(p,k) : -1;
    bool done = !q->leads && (side ? sideDone(p,k) : hasPage(q->complete,id));
    Slip card = {.title=side ? side->title : questTitle(id),
                 .line=side ? places[area].name : questRegion(id),
                 .icon=done ? I_CHECK : side ? I_COMPASS : questIcon(id), .done=done,
                 .pin=!done && (side ? areaPin(g)==area : p->tracked==id)};
    if (i!=q->cursor) return card;
    if (side) {
        card.text = side->paper;
        snprintf(card.heading,sizeof card.heading,"Side adventure    /    %s",card.line);
        snprintf(card.action,sizeof card.action,"%s",done ? "Done, and very well too" : noticeAction(p,k));
        if (signedDanger(area)) snprintf(card.status,sizeof card.status,"Only if you want to");
    } else if (q->leads) {
        int prior = leadFirst(p,id);
        card.text = leadText(id);
        snprintf(card.heading,sizeof card.heading,"%s    /    %s",kind,card.line);
        snprintf(card.action,sizeof card.action,"%s",leadAction(p,id));
        if (prior!=id) snprintf(card.status,sizeof card.status,"Follow first     %s",questTitle(prior));
        else snprintf(card.status,sizeof card.status,"%s",hasLead(p,id) ? "In your book" : "New lead");
    } else {
        card.text = result ? result : questStep(g,id)->goal;
        snprintf(card.heading,sizeof card.heading,"%s    /    %s",kind,card.line);
        if (done) snprintf(card.action,sizeof card.action,"Complete");
        else if (q->metres[id]>=0) snprintf(card.action,sizeof card.action,"%d m away",q->metres[id]);
        if (hasPage(activeLeads(p),id)) snprintf(card.status,sizeof card.status,"Copied lead");
        else if (card.pin) snprintf(card.status,sizeof card.status,"Following");
    }
    return card;
}

int dfPanelLines(const char *text,int width) {
    int rows = 0;
    while (*text) {
        ++rows;
        text = nextLine(text,lineSpan(text,width));
    }
    return rows;
}
// Wrap before drawing. On narrow panels fit a long description across
// all available lines, keeping even the last instruction on the paper.
int dfPanelWrap(int x,int y,int w,int lines,const char *s,Color tint) {
    if (lines<=0 || w<=0 || !*s) return y;
    int span = w;
    // Honor authored paragraph breaks where they fit. A translation with
    // more forced breaks than available rows must never stall the draw.
    char joined[1536];
    if (dfPanelLines(s,w)>lines) {
        snprintf(joined,sizeof joined,"%s",s);
        for (char *c=joined; *c; ++c) if (*c=='\n') *c=' ';
        s = joined;
        int low = w, high = textWidth(s,0);
        while (low<high) {
            int mid = low+(high-low)/2;
            if (dfPanelLines(s,mid)>lines) low=mid+1;
            else high=mid;
        }
        span = low;
    }
    while (*s && lines-- > 0) {
        char line[256];
        int n = lineSpan(s,span);
        snprintf(line,sizeof line,"%.*s",n,s);
        drawText(x,y,0,tint,line,w);
        s = nextLine(s,n);
        y += 25;
    }
    return y;
}

// The reward belongs to the first whistle even if the traveler stays.
// Reserve the action row before setting the text on very short screens.
void dfPerchCard(const Game *g,const char *name,const char *story,const char *action,bool flight) {
    const Save *p=&g->p;
    bool reward=flight && g->wind.first;
    // The chart can still be pointing to a pin while the journal
    // remembers this story. Track clears that pin at the player's request.
    bool active=!flight && sailKnown(p) && !completed(p,Q_WINGS);
    bool following=active && p->tracked==Q_WINGS && !g->pin;
    bool track=active && !following;
    char text[512];
    touchWording(story,text,sizeof text);
    int lines=(int)clamp(dfPanelLines(text,556),2,4);
    int h=appleDisplay.minTap>54 ? appleDisplay.minTap : 54;
    int buttons=458-h,top=buttons-25*lines-61;
    appleDisplay.readingFrame=(DFPrompt){22,top,596,buttons-top-4};
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s%s",name,text,
             reward ? (p->xp==MAX_XP ? " XP full." : " +40 XP.") : following ? " Following." : "");
    panel(22,top,596,470-top);
    icon(41,top+14,24,I_PAW,GOLD);
    drawText(77,top+9,1,GOLD,name,reward || following ? 378 : 517);
    if (reward) {
        touchBox(476,top+10,122,32,12,0x463625,252);
        icon(485,top+17,18,I_CHECK,GOLD);
        drawText(511,top+14,0,GOLD,p->xp==MAX_XP ? "XP full" : "+40 XP",80);
    } else if (following) {
        icon(466,top+17,18,I_PIN,TEAL);
        drawText(492,top+14,0,TEAL,"Following",105);
    }
    dfPanelWrap(42,top+48,556,lines,text,CREAM);
    int left=36;
    if (action) {
        int w=track ? 234 : 350;
        touchButton(left,buttons,w,h,action,A);
        left+=w+10;
    }
    if (track) {
        int w=action ? 153 : 230;
        touchButton(left,buttons,w,h,"Track",Y);
        left+=w+10;
    }
    touchButton(left,buttons,604-left,h,action ? "Stay" : "Close",action ? B : A);
}

static void readCard(Slip card,int x,int top,int w,int bottom,bool confirm) {
    char text[640], action[256];
    touchWording(card.text,text,sizeof text);
    touchWording(card.action,action,sizeof action);
    int h = bottom-top;
    appleDisplay.readingFrame = (DFPrompt){x,top,w,h};
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s. %s %s %s",
             card.title,card.heading,text,action,card.status);
    touchBox(x,top,w,h,13,0xf7dfae,255);
    touchBox(x+3,top+3,w-6,h-6,11,0xfbe8c3,255);
    drawText(x+16,top+11,1,0x573624,card.title,w-32);
    drawText(x+17,top+48,0,0x24665d,card.heading,w-34);
    rect(x+16,top+79,w-32,1,0xb4875c,185);
    int width = w-34;
    int room = (h-109)/25;
    int extra = (int)fmin(2,dfPanelLines(card.status,width));
    int goal = (int)fmin(2,dfPanelLines(action,width));
    int body = room-goal-extra;
    if (body<2) {
        if (extra>1) --extra;
        if (goal>1) --goal;
        body = room-goal-extra;
    }
    dfPanelWrap(x+17,top+89,width,body,text,0x352639);
    int y = bottom-10-(extra+goal)*25;
    if (goal+extra) rect(x+17,y-6,width,1,0xb4875c,170);
    y = dfPanelWrap(x+17,y,width,goal,action,0x593b26);
    dfPanelWrap(x+17,y,width,extra,card.status,confirm ? 0x9d3220 : 0x1b635a);
}

static void boardHeader(const Game *g,int width,bool board) {
    const QuestList *q = &g->index;
    bool resume=q->from!=PLAY;
    int x0=resume ? 138 : 67;
    if (resume) touchButton(21,8,104,69,"Resume",SELECT);
    else icon(23,27,33,board ? I_BELL : I_BOOK,GOLD);
    int end=board ? width-368 : width-374;
    drawText(x0,26,1,GOLD,board ? (eastward(&g->p) ? "Wardens' board" : "Bell board") :
             "Quest list",end-x0);
    if (board) {
        int x = width-355;
        for (int tab=0; tab<2; ++tab) {
            const char *name = tab ? "Work" : "Notices";
            if (!!q->work==tab) {
                touchBox(x,14,106,60,10,0x224848,255);
                drawText(-x-53,32,0,TEAL,name,98);
                touchBox(x+21,67,64,3,1,TEAL,230);
            } else touchButton(x,8,106,69,name,Y);
            x += 112;
        }
        touchButton(x,8,106,69,"Quests",SHOT);
    } else {
        char line[64];
        snprintf(line,sizeof line,"%d / %d complete",q->totals[LIST_DONE],QUEST_COUNT);
        drawText(width-363,32,0,TEAL,line,173);
        snprintf(line,sizeof line,"Notices  %d",pageCount(q->missing)+sidesOpen(&g->p));
        touchButton(width-180,8,157,69,line,SPRINT);
    }
    dfPanelDivider(width,80);
}

static void filters(const QuestList *q,int width) {
    static const char *const names[] = {"Book","Open","Here","Side","Done"};
    for (int i=0; i<LIST_FILTERS; ++i) {
        int x = 20+i*(width-35)/LIST_FILTERS;
        int w = 20+(i+1)*(width-35)/LIST_FILTERS-x-5;
        bool hot = q->filter==i;
        touchBox(x,87,w,53,9,hot ? SELECTED : 0x1c324a,255);
        char title[36];
        snprintf(title,sizeof title,"%s  %d",names[i],q->totals[i]);
        drawText(-x-w/2,101,0,hot ? CREAM : q->totals[i] ? MUTED : 0x8995a4,title,w-9);
        if (q->totals[i]) {
            touchCell(x,82,w,69,TOUCH_FILTER,i,0);
            touchName(names[i]);
        }
    }
}

typedef struct { const char *name; int key; } Choice;
static void boardActions(const Game *g,int width,int index,int count,bool done) {
    const QuestList *q = &g->index;
    Choice choices[4];
    int n = 0;
    if (q->work) {
        int i = q->slip;
        bool held = heldJob(&g->p,i), pay = jobReady(&g->p,i) && atBellBoard(g);
        if (q->reply) choices[n++] = (Choice){"Read next slip",A};
        else if (q->letGo) choices[n++] = (Choice){"Yes, give it back",X};
        else {
            Method method=jobMethod(shownJob(&g->p,i));
            const char *action=!held ? (method==SORTING ? "Choose cargo" : "Accept + follow") :
                               !pay ? "Show the way" : method==WITNESSING ? "Answer" : "Collect pay";
            choices[n++] = (Choice){action,A};
            if (held) choices[n++] = (Choice){"Give back",X};
            else if (mayChooseWork(&g->p)) choices[n++] = (Choice){"Another slip",X};
        }
    } else if (count && (q->leads || q->ids[index]>=QUEST_COUNT)) {
        if (!done) {
            choices[n++] = (Choice){"Follow + map",A};
            choices[n++] = (Choice){"Follow",X};
        }
    } else if (count) {
        choices[n++] = (Choice){"Read",A};
        choices[n++] = (Choice){"Hint",Y};
        if (!done) choices[n++] = (Choice){"Follow",X};
    }
    choices[n++] = (Choice){q->work && q->letGo ? "Keep job" : "Back",B};
    int x = width-24;
    for (int i=n-1; i>=0; --i) {
        int w = (int)fmax(93,textWidth(choices[i].name,0)+32);
        x -= w;
        touchButton(x,395,w,69,choices[i].name,choices[i].key);
        x -= 8;
    }
    char pos[64];
    if (q->work) snprintf(pos,sizeof pos,"Purse   %d",g->p.gold);
    else snprintf(pos,sizeof pos,"%d / %d",count ? index+1 : 0,count);
    drawText(31,417,0,MUTED,pos,x-40);
}

// The board cannot accept another slip while a commission is open.
// Keep all three replies visible, and require a separate confirmation.
static void commissionPanel(const Game *g,int width) {
    const QuestList *q=&g->index;
    const Save *p=&g->p;
    int slot=q->slip,id=shownJob(p,slot),variant=jobVariant(p,slot);
    const Job *j=jobAt(id);
    const Commission *c=commissionAt(id);
    bool witness=heldJob(p,slot)!=0;
    char notes[768],caption[112];
    if (witness) {
        _Static_assert(JOB_STOPS==3,"Review the number of clues in the witness notebook");
        snprintf(notes,sizeof notes,"%s\n%s\n%s",c->clue[variant][0],
                 c->clue[variant][1],c->clue[variant][2]);
    } else {
        touchWording(jobAsk(p,slot,id),notes,sizeof notes);
    }
    snprintf(caption,sizeof caption,"%s    /    %d coins",j->client,j->pay);
    icon(29,28,35,witness ? I_BOOK : I_PACK,GOLD);
    int right=(int)fmin(textWidth(caption,0)+16,width*.38f);
    drawText(77,28,1,GOLD,j->title,width-right-119);
    drawText(width-right-18,33,0,TEAL,caption,right);
    dfPanelDivider(width,79);
    touchBox(26,94,width-52,202,13,0xfbe8c3,255);
    const char *lead=witness ? "My notes" : "What should I take?";
    drawText(46,105,0,0x24665d,lead,width-92);
    rect(46,137,width-92,1,0xb4875c,185);
    dfPanelWrap(46,151,width-92,5,notes,0x352639);
    appleDisplay.readingFrame=(DFPrompt){26,94,width-52,202};
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s. %s %s",
             j->title,caption,lead,notes);
    for (int i=0;i<REPLIES;i++) {
        int x=26+(width-42)*i/REPLIES, w=26+(width-42)*(i+1)/REPLIES-x-10;
        bool selected=q->answer==i+1;
        touchBox(x,310,w,74,11,selected ? GOLD : 0x42597b,255);
        touchBox(x+2,312,w-4,70,10,selected ? 0x164c50 : 0x1c3048,255);
        if (selected) icon(x+12,334,25,I_CHECK,TEAL);
        drawText(-x-w/2-(selected ? 13 : 0),335,0,selected ? GOLD : CREAM,
                 c->answer[i],w-(selected ? 52 : 20));
        touchCell(x,310,w,74,TOUCH_JOB_ANSWER,i+1,0);
        touchName(c->answer[i]);
        touchStatus("",selected);
    }
    touchButton(26,396,150,69,"Not yet",B);
    touchButton(width-288,396,262,69,witness ? "That's my answer" : "Take this one",A);
    touchStatus(c->answer[q->answer-1],false);
}

void touchContents(const Game *g,const char *kind,const char *result) {
    const QuestList *q = &g->index;
    int width = touchWidth();
    bool board = q->work || q->leads;
    dfPanelPaper(width);
    if (q->work && q->choosing) {
        commissionPanel(g,width);
        return;
    }
    boardHeader(g,width,board);
    if (!board) filters(q,width);
    int count = q->work ? JOB_SLOTS : q->count, index = q->work ? q->slip : q->cursor;
    int top = board ? 84 : 152, room = 390-top;
    int rows = dfPanelRows(room,board ? 5 : 6), pitch = room/rows;
    int first = touchList(index,count,rows,index-rows/2);
    appleDisplay.list.pitch = pitch;
    int left = 21, w = 252+(width-640)*43/100, x = left+w+21;
    Slip selected = {0};
    for (int i=first; i<first+rows && i<count; ++i) {
        Slip row = q->work ? jobSlip(g,i) : storySlip(g,i,kind,result);
        bool hot = i==index;
        if (hot) selected = row;
        int y = top+(i-first)*pitch;
        touchBox(left,y+2,w,pitch-4,9,hot ? SELECTED : 0x1c3048,255);
        if (hot) touchBox(left,y+9,4,pitch-18,2,GOLD,255);
        icon(left+12,y+pitch/2-13,26,row.pin ? I_PIN : row.icon,
             row.pin || row.done ? TEAL : hot ? GOLD : MUTED);
        bool second = pitch>=55;
        int baseline = y+(pitch-(second ? 48 : 24))/2;
        drawText(left+46,baseline,0,hot ? GOLD : CREAM,row.title,w-55);
        if (second) drawText(left+46,baseline+24,0,hot ? CREAM : MUTED,
                             q->work ? row.heading : row.line,w-55);
        touchCell(left,y,w,pitch,q->work ? TOUCH_JOB : TOUCH_NOTICE,i,0);
        touchName(row.title);
        touchStatus(row.heading,hot);
    }
    dfPanelTrack(left+w+6,top+2,rows*pitch-4,first,count,rows);
    if (count)
        readCard(selected,x,top+3,width-23-x,room-5+top,q->work && q->letGo);
    else {
        bool all = q->totals[LIST_DONE]==QUEST_COUNT;
        icon(width/2-24,134,48,I_CHECK,TEAL);
        drawText(-width/2,200,1,GOLD,all ? "All the stories told" : "Nothing new today",width-110);
        drawText(-width/2,258,0,CREAM,q->totals[LIST_OPEN] ? "Look in Open for stories that still need you."
                 : all ? "A fine day to visit old friends." : "Keep exploring. More notices can go up later.",width-96);
    }
    dfPanelDivider(width,392);
    boardActions(g,width,index,count,selected.done);
}

// A full-size target with a directional glyph and a spoken destination.
void dfArrowButton(int x,int y,int side,int key,const char *title) {
    int dx=(key==RIGHT || key==R)-(key==LEFT || key==L);
    int dy=(key==DOWN)-(key==UP);
    touchBox(x,y,side,side,16,0x7394a5,247);
    touchBox(x+1,y+1,side-2,side-3,15,0x162e42,246);
    directionArrow(x+side/2,y+side/2-1,dx,dy,CREAM);
    touchCell(x,y,side,side,TOUCH_ACTION,0,key);
    touchName(title);
}
