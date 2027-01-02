#include "DFPanels.h"
#include "dungeon.h"
#include "conversations.h"
#include "room.h"
#include <stdlib.h>

// Keep quoted costs separate from the command that spends money or
// changes an active destination. Inspecting a row is always reversible.
typedef struct {
    int width, split, x, room, rows, pitch, first;
} Columns;

static Columns accounts(int glyph,const char *heading,int reserve) {
    int width = touchWidth(), split = 291+(width-640)*43/100, x = split+14;
    dfPanelPaper(width);
    icon(26,29,34,glyph,GOLD);
    drawText(70,26,1,GOLD,heading,width-reserve-82);
    dfPanelDivider(width,84);
    dfPanelDivider(width,391);
    appleDisplay.readingFrame = (DFPrompt){x,92,width-x-24,291};
    return (Columns){width,split,x,width-x-26,0,0,0};
}

static void list(Columns *c,int selected,int count) {
    c->rows = dfPanelRows(300,5);
    c->pitch = 300/c->rows;
    c->first = touchList(selected,count,c->rows,selected-c->rows/2);
    appleDisplay.list.pitch = c->pitch;
    dfPanelTrack(c->split-8,91,300,c->first,count,c->rows);
}

static void line(const Columns *c,int i,bool selected,enum TouchTarget target,int pic,Color tint,
                 const char *title,const char *status,bool active) {
    int y = 89+c->pitch*(i-c->first), w = c->split-35;
    int center = y+c->pitch/2;
    touchBox(20,y+2,w,c->pitch-4,8,selected ? SELECTED : 0x1f3146,255);
    icon(29,center-13,26,pic,tint);
    drawText(65,center-(*status ? 24 : 12),0,selected ? GOLD : active ? CREAM : MUTED,title,w-54);
    if (*status) drawText(65,center+1,0,selected ? CREAM : tint,status,w-54);
    if (active) {
        touchCell(20,y,w,c->pitch,target,i,0);
        touchName(title);
    }
}

static void readout(const char *s,const char *a,const char *b) {
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s %s",s,a,b);
}

static int tradeIcon(int k) {
    return k==WAGON_TRADE ? I_PACK : k==INN_TRADE ? I_HOME : I_HEART;
}

static bool heardOf(const Save *p,int k,const Business *b) {
    return k<FIRST_SHOP || farState(p,farStopOf(sites[b->site].area))!=PLACE_HIDDEN;
}

static void titleOf(const Save *p,int k,const Business *b,char *out,size_t size) {
    if (b->known) snprintf(out,size,"%s",b->name);
    else if (!heardOf(p,k,b)) snprintf(out,size,"Undiscovered shop %d",k-FIRST_SHOP+1);
    else snprintf(out,size,k==WAGON_TRADE ? "Wagon in %s" : k==INN_TRADE ? "Inn at %s" :
                                  "Shop in %s",b->place);
}

static void overview(const Game *g,const Business *b,Columns c) {
    const Save *p = &g->p;
    int w = c.width, x = c.x, room = c.room;
    list(&c,g->row,BUSINESSES);
    int waiting = 0, rate = 0, owned = 0;
    char title[80], status[96];
    for (int i=0; i<BUSINESSES; ++i) {
        Business entry = i==g->row ? *b : business(p,i);
        bool full = entry.owned && entry.waiting==entry.most;
        if (entry.owned) {
            waiting += entry.waiting;
            rate += full ? 0 : entry.rate;
            ++owned;
        }
        if (i<c.first || i>=c.first+c.rows) continue;
        titleOf(p,i,&entry,title,sizeof title);
        if (entry.owned) {
            if (full) snprintf(status,sizeof status,"Full   %d waiting",entry.waiting);
            else snprintf(status,sizeof status,"%d a day   %d waiting",entry.rate,entry.waiting);
        } else if (entry.known)
            snprintf(status,sizeof status,"%d coins to start",i==INN_TRADE ? INN_PRICE : entry.cost);
        else snprintf(status,sizeof status,"Find a lead");
        line(&c,i,i==g->row,TOUCH_ROW,tradeIcon(i),full ? GOLD : entry.owned ? TEAL : MUTED,
             title,status,true);
    }
    titleOf(p,g->row,b,title,sizeof title);
    drawText(x,99,1,GOLD,title,room);
    char tip[256];
    if (g->notice) touchWording(g->msg,tip,sizeof tip);
    else if (!b->known && g->row==WAGON_TRADE)
        snprintf(tip,sizeof tip,"Help the family with the broken orange wagon at the south end of Brindlewick.");
    else if (!b->known && g->row==INN_TRADE)
        snprintf(tip,sizeof tip,"Ring the bell in Brindlewick. Then look for the board by the inn at Bellwater.");
    else if (!b->known && !heardOf(p,g->row,b))
        snprintf(tip,sizeof tip,"A shop out there needs a partner. Keep an eye out for new towns.");
    else if (!b->known)
        snprintf(tip,sizeof tip,"A shop in %s needs a partner. Tap Find door to meet the keeper.",b->place);
    else if (g->row==INN_TRADE && !(p->inn&INN_OPENED)) {
        InnPlan plan = innPlan(p,true);
        if (!b->owned) snprintf(tip,sizeof tip,"Keys cost %d coins. Mend any three things with coins or supplies. Tap Repairs to compare.",INN_PRICE);
        else snprintf(tip,sizeof tip,"Finish %d more %s to open. With the supplies in your pack you need %d more coins.",
                      plan.jobs,plan.jobs==1 ? "job" : "jobs",plan.coins);
    } else if (b->waiting && b->waiting==b->most)
        snprintf(tip,sizeof tip,"Full! Visit to collect before more coins can come in. They will wait for you.");
    else if (b->more>0 && b->cost)
        snprintf(tip,sizeof tip,"%s costs %d coins and adds %d a day. Collect for %d %s to earn that back.",
                 b->next,b->cost,b->more,payback(b),payback(b)==1 ? "day" : "days");
    else if (b->cost) snprintf(tip,sizeof tip,"%s for %d coins.",b->next,b->cost);
    else snprintf(tip,sizeof tip,"Everything is paid for. The jar stops at %d coins and waits for you.",b->most);
    dfPanelWrap(x,146,room,4,tip,g->notice ? GOLD : CREAM);
    if (owned) snprintf(status,sizeof status,"Total   %d a day   %d waiting",rate,waiting);
    else snprintf(status,sizeof status,"A share earns coins as you travel.");
    drawText(x,257,0,TEAL,status,room);
    readout(title,tip,status);
    const int owed[] = {p->fishPay,p->clubPay,p->huntPay};
    const char *names[] = {"Fathom","Burdock","Brock"};
    const int find[] = {L,R,SHOT};
    int payouts = !!owed[0]+!!owed[1]+!!owed[2], at = 0;
    if (payouts) {
        appleDisplay.readingFrame.h = 193;
        drawText(x,289,0,MUTED,"Find your pay",room);
        for (int i=0; i<3; ++i) {
            if (!owed[i]) continue;
            int left = x+at*(room+5)/payouts;
            int right = x+(at+1)*(room+5)/payouts;
            char pay[48];
            snprintf(pay,sizeof pay,"%s %d",names[i],owed[i]);
            touchButton(left,319,right-left-5,62,pay,find[i]);
            ++at;
        }
    } else dfPanelWrap(x,318,room,2,"Buy shares and collect coins in person.",MUTED);
    bool orders = completed(p,Q_ADDRESS), fixing = g->row==INN_TRADE && !(p->inn&INN_OPENED);
    int n = 3+orders+b->known;
    at = 0;
    dfFooterButton(w,at++,n,"Back",B);
    dfFooterButton(w,at++,n,"Resume game",SELECT);
    if (orders) dfFooterButton(w,at++,n,"Orders",X);
    if (b->known) dfFooterButton(w,at++,n,fixing ? "Repairs" : "Details",Y);
    const char *dest = b->known ? "Show the way" : heardOf(p,g->row,b) && g->row>=FIRST_SHOP ? "Find door" : "Ask about it";
    dfFooterButton(w,at,n,dest,A);
}

static void repairsPanel(const Game *g,const Business *b,Columns c) {
    const Save *p = &g->p;
    InnPlan plan = innPlan(p,true);
    bool open = (p->inn&INN_OPENED)!=0;
    int pick = g->money.repair>=0 ? g->money.repair : plan.first;
    int x = c.x, w = c.room;
    list(&c,pick,REPAIRS);
    for (int i=c.first; i<REPAIRS && i<c.first+c.rows; ++i) {
        const Repair *job = repairs+i;
        bool done = mended(p,i);
        int have = stock(p,job->goods.item);
        char detail[64];
        if (done) snprintf(detail,sizeof detail,"Mended");
        else snprintf(detail,sizeof detail,"Need %d   Or %d coins",job->goods.count,job->coins);
        line(&c,i,i==pick,TOUCH_REPAIR,done ? I_CHECK : goodsIcon(job->goods.item),
             done || have>=job->goods.count ? TEAL : MUTED,job->name,detail,!done);
    }
    const Repair *job = repairs+pick;
    int id = job->goods.item;
    char supplies[144], summary[180];
    drawText(x,95,1,GOLD,job->job,w);
    snprintf(supplies,sizeof supplies,"%s   Pack %d   Need %d",item(id)->name,stock(p,id),job->goods.count);
    drawText(x,144,0,TEAL,supplies,w);
    label(x,177,0,CREAM,"Or pay %d coins on site",job->coins);
    rect(x,215,w,1,0x685345,254);
    if (open) {
        int shortBy = job->goods.count-stock(p,id);
        if (shortBy>0) snprintf(summary,sizeof summary,"Find %d more %s or pay in person. Finishing this job adds %d coins a day.",
                                shortBy,item(id)->name,b->more);
        else snprintf(summary,sizeof summary,"You have the supplies. Finishing this job adds %d coins a day.",b->more);
        dfPanelWrap(x,234,w,4,summary,CREAM);
    } else {
        char keys[72];
        if (b->owned) snprintf(keys,sizeof keys,"Keys paid for. Mend %d more to open.",plan.jobs);
        else snprintf(keys,sizeof keys,"Keys cost %d coins. Mend any %d to open.",INN_PRICE,OPENING);
        dfPanelWrap(x,224,w,2,keys,CREAM);
        label(x,280,0,GOLD,"Coins only");
        label(-x-w+29,280,0,GOLD,"%d",b->cost);
        label(x,313,0,TEAL,"With supplies");
        label(-x-w+29,313,0,TEAL,"%d",plan.coins);
        snprintf(summary,sizeof summary,"%s Coins alone %d. With supplies %d.",keys,b->cost,plan.coins);
    }
    drawText(x,354,0,MUTED,"Choose payment on site.",w);
    char offer[200];
    snprintf(offer,sizeof offer,"%s or %d coins.",supplies,job->coins);
    readout(job->job,offer,summary);
    dfFooterButton(c.width,0,3,"Back",B);
    dfFooterButton(c.width,1,3,"Resume game",SELECT);
    dfFooterButton(c.width,2,3,b->owned ? "Find this job" : "Find sale board",A);
}

static void businessDetails(const Game *g,const Business *b,Columns c) {
    const Save *p = &g->p;
    bool inn = g->row==INN_TRADE;
    if (inn && (!(p->inn&INN_OPENED) || (unsigned)g->money.repair<REPAIRS)) {
        repairsPanel(g,b,c);
        return;
    }
    const char *keeper = g->row==WAGON_TRADE ? "Iris" : inn ? "The inn desk" : counters[g->row-FIRST_SHOP].keeper;
    int w = c.width, split = w/2, x = split+20, room = w-x-30;
    char where[128], current[280], project[250];
    snprintf(where,sizeof where,"%s   /   %s",b->place,keeper);
    drawText(31,102,0,TEAL,where,split-44);
    if (b->owned) {
        int take = canCollect(p,b->waiting);
        const char *way = b->waiting>take ? "Make room. The rest will wait." :
                          b->waiting==b->most ? "Full! Collect to earn more." :
                          g->row==WAGON_TRADE ? "Use Ledger at the wagon to collect." :
                          inn ? "Choose Empty the till at the desk." : "Choose Your jar at the counter.";
        label(31,150,0,GOLD,"%d of %d waiting",b->waiting,b->most);
        rect(31,185,split-49,8,0x354e66,255);
        if (b->most) rect(31,185,(split-49)*b->waiting/b->most,8,GOLD,255);
        label(31,208,0,TEAL,"%d coins a day",b->rate);
        label(31,244,0,CREAM,"Fits in purse   %d",take);
        label(31,274,0,CREAM,"Left there   %d",b->waiting-take);
        dfPanelWrap(31,316,split-49,3,way,MUTED);
        snprintf(current,sizeof current,"%d of %d waiting. %d coins a day. %d fit in the purse. %s",
                 b->waiting,b->most,b->rate,take,way);
    } else {
        drawText(31,149,1,GOLD,"A first share",split-44);
        snprintf(current,sizeof current,"Pay in person. Coins come in as you travel. Sleeping or leaving the game never costs you anything.");
        dfPanelWrap(31,206,split-54,6,current,CREAM);
    }
    rect(split,102,1,265,0x665746,255);
    if (b->next) {
        dfPanelWrap(x,102,room,2,b->next,GOLD);
        label(x,180,0,TEAL,"%d coins   +%d a day",b->cost,b->more);
        int balance = p->gold-b->cost;
        char funds[80], choice[112];
        snprintf(funds,sizeof funds,balance<0 ? "Short by %d" : "%d left after paying",abs(balance));
        drawText(x,222,0,balance<0 ? RUST : CREAM,funds,room);
        if (inn) {
            const Repair *r = repairs+innPlan(p,false).first;
            snprintf(choice,sizeof choice,"Or offer %s x%d on site.",item(r->goods.item)->name,r->goods.count);
        } else snprintf(choice,sizeof choice,"Earn that back in %d %s if you collect.",payback(b),payback(b)==1 ? "day" : "days");
        dfPanelWrap(x,283,room,4,choice,CREAM);
        snprintf(project,sizeof project,"%s. %d coins, adds %d per day. %s. %s",b->next,b->cost,b->more,funds,choice);
    } else {
        dfPanelWrap(x,102,room,2,"All improvements paid for",GOLD);
        snprintf(project,sizeof project,"%s",g->row==WAGON_TRADE ?
                 "At the signs by your stops, each crew you supply adds a coin a day on that run." :
                 inn ? "Bram can cook for guests. Put fish, honeycomb or starbloom in the larder at the desk." :
                 "Your share keeps paying as you travel. Visit the counter to collect your coins.");
        dfPanelWrap(x,188,room,6,project,CREAM);
    }
    readout(where,current,project);
    appleDisplay.readingFrame = (DFPrompt){30,92,w-60,291};
    int actions = 3+(inn && b->next);
    dfFooterButton(w,0,actions,"Back",B);
    dfFooterButton(w,1,actions,"Resume game",SELECT);
    if (actions==4) dfFooterButton(w,2,actions,"Repairs",X);
    dfFooterButton(w,actions-1,actions,inn ? "Find desk" : "Show the way",A);
}

void dfMoney(const Game *g) {
    Business chosen = business(&g->p,g->row);
    bool details = g->money.details && chosen.known;
    Columns c = accounts(details ? tradeIcon(g->row) : I_COIN,details ? chosen.name : "Money",152);
    icon(c.width-126,28,29,I_COIN,GOLD);
    label(c.width-86,31,0,CREAM,"%d",g->p.gold);
    if (details) businessDetails(g,&chosen,c);
    else overview(g,&chosen,c);
}

static void delivery(const Game *g) {
    const Save *p = &g->p;
    Columns c = accounts(I_PACK,"Iris's basket",241);
    int w = c.width, x = c.x, room = c.room;
    bool bill = g->hamper.confirm, wagon = g->hamper.wagon;
    const char *account = wagon ? "wagon" : "purse";
    HamperPrice b = basketPrice(g);
    drawText(w-239,33,0,TEAL,"Cottage delivery",210);
    char detail[168], total[130], note[164];
    if (!bill) {
        list(&c,g->hamper.run,p->partnership);
        for (int i=c.first; i<p->partnership && i<c.first+c.rows; ++i) {
            int id = runs[i].offer.item;
            snprintf(detail,sizeof detail,"%d stored   %d each",inPantry(p,id),unitCost(p,i));
            line(&c,i,i==g->hamper.run,TOUCH_DELIVERY,goodsIcon(id),goodsTint(id),item(id)->name,detail,true);
        }
        if (p->partnership<4)
            dfPanelWrap(30,106+p->partnership*c.pitch,c.split-52,2,"Back another run with Iris for more goods.",MUTED);
        drawText(x,98,1,GOLD,item(b.item)->name,room);
        drawText(x,141,0,MUTED,"How many?",room);
        for (int i=0; i<HAMPER_LIMIT; ++i) {
            int left = x+room*i/HAMPER_LIMIT, right = x+room*(i+1)/HAMPER_LIMIT;
            char count[12];
            snprintf(count,sizeof count,"%d",i+1);
            bool hot = g->hamper.count==i+1;
            touchBox(left+2,173,right-left-4,59,9,hot ? SELECTED : 0x20364b,255);
            label(-(left+right)/2,190,0,hot ? GOLD : CREAM,"%s",count);
            touchCell(left,171,right-left,62,TOUCH_QUANTITY,i+1,0);
            touchName(count);
        }
    } else {
        // Cancel or pay for the exact quote. No stale item, swipe or
        // amount picker can change what the player is reviewing here.
        icon(45,101,55,goodsIcon(b.item),goodsTint(b.item));
        drawText(31,173,1,GOLD,item(b.item)->name,c.split-46);
        label(31,224,0,CREAM,"Deliver    %d",g->hamper.count);
        label(31,266,0,TEAL,"Stored now    %d",inPantry(p,b.item));
        label(31,303,0,TEAL,"After delivery    %d",inPantry(p,b.item)+g->hamper.count);
        rect(c.split,110,1,229,0x685345,250);
        dfPanelWrap(x,106,room,3,"Send this order to the cottage pantry?",GOLD);
        appleDisplay.readingFrame = (DFPrompt){27,92,w-54,291};
    }
    snprintf(detail,sizeof detail,"%d x %d coins + %d delivery",g->hamper.count,b.unit,DROP_FEE);
    drawText(x,bill ? 198 : 248,0,CREAM,detail,room);
    snprintf(total,sizeof total,"Total   %d coins",b.cost);
    drawText(x,bill ? 236 : 281,0,GOLD,total,room);
    snprintf(note,sizeof note,"%s balance   %d",wagon ? "Wagon" : "Purse",b.balance);
    drawText(x,bill ? 278 : 318,0,CREAM,note,room);
    if (b.problem) snprintf(note,sizeof note,"%s",b.problem);
    else snprintf(note,sizeof note,"Left in %s   %d",account,b.balance-b.cost);
    drawText(x,bill ? 322 : 350,0,b.problem ? RUST : TEAL,note,room);
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s. %s. %s balance %d. %s",
             item(b.item)->name,detail,total,account,b.balance,note);
    if (bill) {
        char pay[48];
        snprintf(pay,sizeof pay,"Pay %d from %s",b.cost,account);
        dfFooterButton(w,0,2,"Go back",B);
        dfFooterButton(w,1,2,pay,A);
    } else {
        dfFooterButton(w,0,3,"Back",B);
        dfFooterButton(w,1,3,wagon ? "Use purse" : "Use wagon",X);
        dfFooterButton(w,2,3,"Review",A);
    }
}

void dfPantry(const Game *g) {
    const Save *p = &g->p;
    bool home = p->area!=SCHOOLROOM, basket = servesCottage(p);
    if (g->hamper.count && basket) {
        delivery(g);
        return;
    }
    Columns c = accounts(I_HOME,home ? "Cottage pantry" : "Parcel cupboard",285);
    int width = c.width, x = c.x, w = c.room, n = bagRows(p);
    int id = goods[g->row].id;
    bool take = g->take;
    const char *where = home ? "To pantry" : "To cupboard";
    for (int i=0; i<2; ++i) {
        int left = width-286+i*135;
        const char *title = i ? "To pack" : where;
        if (i==take) {
            touchBox(left,15,129,62,9,SELECTED,255);
            drawText(-left-64,34,0,GOLD,title,118);
            rect(left+20,72,89,3,GOLD,255);
        } else touchButton(left,15,129,62,title,i ? RIGHT : LEFT);
    }
    list(&c,g->row,n);
    char summary[100];
    for (int i=c.first; i<n && i<c.first+c.rows; ++i) {
        int itemId = goods[i].id;
        snprintf(summary,sizeof summary,"Stored %d   Pack %d",inPantry(p,itemId),stock(p,itemId));
        line(&c,i,i==g->row,TOUCH_ROW,goodsIcon(itemId),goodsTint(itemId),goods[i].name,summary,true);
    }
    int packed = stock(p,id), stored = inPantry(p,id);
    int source = take ? stored : packed, space = 99-(take ? packed : stored);
    int stack = source<space ? source : space;
    drawText(x,100,1,GOLD,item(id)->name,w);
    label(x,151,0,TEAL,"Stored   %d / 99",stored);
    rect(x,184,w,8,0x354e66,255);
    if (stored) rect(x,184,w*stored/99,8,TEAL,255);
    label(x,214,0,GOLD,"In pack   %d / 99",packed);
    rect(x,247,w,8,0x354e66,255);
    if (packed) rect(x,247,w*packed/99,8,GOLD,255);
    char info[160];
    if (g->notice) touchWording(g->msg,info,sizeof info);
    else if (!source) snprintf(info,sizeof info,"%s",take ? "None stored." : "None in your pack.");
    else if (!space) snprintf(info,sizeof info,"%s",take ? "Your pack is full." : "No more room in storage.");
    else snprintf(info,sizeof info,"Move one or up to %d to %s.",stack,take ? "your pack" :
                  home ? "the pantry" : "the cupboard");
    dfPanelWrap(x,291,w,3,info,g->notice ? GOLD : CREAM);
    snprintf(summary,sizeof summary,"Stored %d. In pack %d. %s.",stored,packed,take ? "To pack" : where);
    readout(item(id)->name,summary,info);
    bool music = hasMusicBox(p);
    int count = 3+basket+music, i = 0;
    dfFooterButton(width,i++,count,"Close",B);
    if (music) dfFooterButton(width,i++,count,"Music box",Y);
    if (basket) dfFooterButton(width,i++,count,"Iris's basket",SHOT);
    dfFooterButton(width,i++,count,"Move stack",X);
    dfFooterButton(width,i,count,"Move one",A);
}

// The two ledgers share the same navigation. Tabs call the real page
// change handler, so the row and current message reset with the tab.
static Columns counterHead(const Game *g,bool inn) {
    const char *tabs[2][3]={{"Ledger","Stock","Routes"},{"Ledger","Work","Looks"}};
    _Static_assert(INN_TABS==3 && DESK_TABS==3,"Three ledger tabs");
    int tab=inn ? g->lodge.tab : g->deskBook.tab;
    int w=touchWidth(),split=291+(w-640)*43/100,x=split+14, start=267+(w-640)/3;
    dfPanelPaper(w);
    drawText(26,18,0,GOLD,inn ? innTitle(&g->p) : "The Amber Caravan",start-35);
    icon(26,46,24,I_COIN,GOLD);
    label(58,46,0,CREAM,"%d coins",g->p.gold);
    for (int i=0;i<3;++i) {
        int left=start+(w-start-14)*i/3, end=start+(w-start-14)*(i+1)/3-6;
        const char *name=tabs[inn][i];
        touchBox(left,16,end-left,62,12,tab==i ? 0x1b5557 : 0x223750,253);
        drawText(-(left+end)/2,34,0,tab==i ? GOLD : CREAM,name,end-left-10);
        if (tab==i) rect(left+14,72,end-left-28,3,GOLD,255);
        touchCell(left,16,end-left,62,TOUCH_ACTION,0,tab==i ? 0 : (tab+1)%3==i ? R : L);
        touchName(name);
    }
    dfPanelDivider(w,84);
    dfPanelDivider(w,391);
    appleDisplay.readingFrame=(DFPrompt){x,92,w-x-24,291};
    return (Columns){w,split,x,w-x-26,0,0,0};
}

static void counterNote(const Game *g,Columns c,const char *normal) {
    const char *message=g->notice ? g->msg : normal;
    if (!message || !*message) return;
    touchBox(c.x-3,317,c.room+8,68,10,g->notice ? 0x19414c : 0x192e45,241);
    dfPanelWrap(c.x+6,326,c.room-9,2,message,g->notice ? GOLD : TEAL);
    int used=(int)strlen(appleDisplay.reading);
    snprintf(appleDisplay.reading+used,sizeof appleDisplay.reading-used," %s",message);
}

static void caravanAccounts(const Game *g,Columns c) {
    const Save *p=&g->p;
    int k=p->partnership,coins=p->till/DAY_TICKS,cap=tillLimit(p);
    int left=33,wide=c.split-47;
    char balance[196],detail[226];
    if (!k) {
        drawText(left,111,1,GOLD,"Iris Wain",wide);
        dfPanelWrap(left,173,wide,6,"Dad says count the passengers. I say count the parcels. Everyone gets a seat if we can keep the wheels on.",CREAM);
        snprintf(balance,sizeof balance,"You can help Iris start a trading line.");
        dfPanelWrap(left,309,wide,3,balance,TEAL);
    } else {
        label(left,105,0,TEAL,"Stage %d of %d",k,RUNS);
        drawText(left,141,1,GOLD,runs[k-1].project,wide);
        label(left,193,0,CREAM,"%d coins invested",spendToDate(k));
        snprintf(balance,sizeof balance,"%d of %d coins available. %d per day on the road.",coins,cap,freightRate(p,k));
        dfPanelWrap(left,229,wide,3,balance,TEAL);
        int fill=coins==cap ? wide : wide*(p->till%DAY_TICKS)/DAY_TICKS;
        rect(left,309,wide,8,0x34445c,255);
        if (fill) rect(left,309,fill,8,GOLD,255);
        dfPanelWrap(left,331,wide,2,coins==cap ? "Full. Collect your share to earn more." :
                    "Next coin from time on foot or riding.",MUTED);
    }
    if (k<RUNS) {
        const Contract *n=runs+k;
        drawText(c.x,108,0,TEAL,k ? "Next investment" : "A proposal from Iris",c.room);
        drawText(c.x,153,1,GOLD,n->project,c.room);
        snprintf(detail,sizeof detail,"%s    /    %d coins\n%d per day with this run.\nStock    /    %s",n->road,n->cost,
                 freightRate(p,k+1),item(n->offer.item)->name);
        label(c.x,204,0,CREAM,"%s    /    %d coins",n->road,n->cost);
        label(c.x,242,0,CREAM,"%d per day with this run",freightRate(p,k+1));
        label(c.x,280,0,TEAL,"Stock    /    %s",item(n->offer.item)->name);
    } else {
        int open=0,done=0;
        for (int i=0;i<k;++i) {
            open+=openForBusiness(p,i);
            done+=!!delivered(p,i);
        }
        drawText(c.x,110,1,GOLD,"The whole route",c.room);
        label(c.x,168,0,CREAM,"%d of %d stops visited",open,RUNS);
        label(c.x,209,0,CREAM,"%d of %d orders filled",done,RUNS);
        snprintf(detail,sizeof detail,"%s",done==RUNS ? "Every stop supplied. Thank you!  - Iris" :
                 done<open ? "Supply a stop to change its terms." : "Visit a new stop to open its order.");
        dfPanelWrap(c.x,251,c.room,2,detail,TEAL);
    }
    readout(k ? runs[k-1].project : "A proposal from Iris",balance,detail);
    counterNote(g,c,k ? "Up to 8 days. Rest and cart trips pay nothing." : NULL);
    int take=k && !g->deskBook.copy, offer=g->deskBook.copy || k<RUNS;
    int buttons=1+take+offer;
    dfFooterButton(c.width,0,buttons,g->deskBook.copy ? "Pack" : "Close",B);
    if (offer) dfFooterButton(c.width,1,buttons,g->deskBook.copy ? "Find Iris" : "Read offer",X);
    if (take) dfFooterButton(c.width,buttons-1,buttons,"Collect",A);
}

void dfCaravan(const Game *g) {
    Columns c=counterHead(g,false);
    if (g->deskBook.tab==ACCOUNTS) {
        caravanAccounts(g,c);
        return;
    }
    const Save *p=&g->p;
    bool goods=g->deskBook.tab==STOCKROOM;
    int row=g->row;
    list(&c,row,RUNS);
    for (int i=c.first;i<c.first+c.rows && i<RUNS;++i) {
        const Contract *trip=runs+i;
        int id=trip->offer.item;
        bool funded=i<p->partnership, seat=openForBusiness(p,i);
        char summary[96];
        if (!funded) snprintf(summary,sizeof summary,"Stage %d",i+1);
        else if (goods) snprintf(summary,sizeof summary,"Held %d    /    %d coins",stock(p,id),unitCost(p,i));
        else snprintf(summary,sizeof summary,"%s    /    %d min",seat ? "Free seat" : "Visit first",trip->minutes);
        int glyph=goods ? goodsIcon(id) : delivered(p,i) ? I_CHECK : I_COMPASS;
        line(&c,i,i==row,TOUCH_ROW,funded ? glyph : I_LOCK,funded ? TEAL : MUTED,
             goods ? item(id)->name : trip->road,summary,true);
    }
    const Contract *trip=runs+row;
    bool known=lineVisited(p,row), funded=row<p->partnership;
    int id=trip->offer.item,done=delivered(p,row);
    const char *info=goods ? item(id)->detail : !known ? trip->visit :
        done==1 ? "The pantry has supplies. One coin off this line's goods." :
        done==2 ? "The crew has supplies. You earn an extra coin a day." :
        "At the stop, tap the sign and choose the wagon. Take the cart home or fill an order.";
    char detail[128];
    if (!funded) snprintf(detail,sizeof detail,"Back stage %d with Iris for this line.",row+1);
    else if (goods) snprintf(detail,sizeof detail,"%s    /    %d coins",item(id)->name,unitCost(p,row));
    else snprintf(detail,sizeof detail,"%d minutes    /    %s",trip->minutes,known ? "Free seat" : "Visit first");
    drawText(c.x,107,1,GOLD,trip->road,c.room);
    dfPanelWrap(c.x,162,c.room,2,detail,TEAL);
    dfPanelWrap(c.x,221,c.room,6,info,CREAM);
    readout(trip->road,detail,info);
    if (g->notice) counterNote(g,c,NULL);
    bool open=!g->deskBook.copy && funded && (goods || known);
    dfFooterButton(c.width,0,1+open,g->deskBook.copy ? "Pack" : "Back",B);
    if (open) dfFooterButton(c.width,1,2,goods ? "Review price" : "Book seat",A);
}

static void innLedger(const Game *g,Columns c) {
    const Save *p=&g->p;
    int row=g->row, guests=innGuests(p),wages=innWages(p),coins=p->innTill/DAY_TICKS;
    int nights=(p->innLarder+DAY_TICKS-1)/DAY_TICKS;
    // Four full rows. Tapping a supply selects it, and the footer states
    // exactly how many items will come out of the pack.
    int n=innRows(INN_ACCOUNT);
    int h=300/n;
    for (int i=0;i<n;++i) {
        int id=i ? larderGoods[i-1] : 0;
        char amount[68];
        if (i) snprintf(amount,sizeof amount,"Pack    /    %d",stock(p,id));
        else snprintf(amount,sizeof amount,"%d coins",coins);
        Columns rowLayout=c;
        rowLayout.pitch=h;
        line(&rowLayout,i,i==row,TOUCH_ROW,i ? goodsIcon(id) : I_COIN,
             i ? goodsTint(id) : GOLD,i ? item(id)->name : "Empty the till",amount,true);
    }
    char text[300];
    if (p->inn & INN_OPENED) {
        const char *staff=!wages ? "No staff" : wages>WAGE ? "Bram and Fig" :
                          p->inn&HIRED_BRAM ? "Bram" : "Fig";
        const char *food=suppers(p) ? "Hot suppers" : p->inn&HIRED_BRAM ? "Toast" : "No cook";
        snprintf(text,sizeof text,"%d guests tonight    +%d\n%s    +%d\n%s    -%d wages\nLarder    %d of %d nights",
                 guests,guests,food,suppers(p) ? guests : 0,staff,wages,nights,LARDER_DAYS);
        label(c.x,105,1,GOLD,"%d per day",innRate(p));
    } else {
        drawText(c.x,105,1,GOLD,"Not open yet",c.room);
        snprintf(text,sizeof text,"%d of %d repairs. Mend any three things and the first guests will come.",mendedCount(p),OPENING);
    }
    dfPanelWrap(c.x,164,c.room,6,text,CREAM);
    readout(innTitle(p),text,row ? item(larderGoods[row-1])->name : "Empty the till");
    counterNote(g,c,!row ? "Earn while out on the road." : p->inn&HIRED_BRAM ?
                "One item fills the larder for another night." : "Hire Bram to look after the larder.");
    dfFooterButton(c.width,0,2,"Close",B);
    dfFooterButton(c.width,1,2,row ? "Add one to larder" : "Collect from till",A);
}

static void innDeskWork(const Game *g,Columns c) {
    const Save *p=&g->p;
    int count=innRows(INN_WORK);
    list(&c,g->row,count);
    for (int i=c.first;i<c.first+c.rows && i<count;++i) {
        bool hire=i>=REPAIRS, cook=i==REPAIRS;
        bool done=hire ? (p->inn&(cook ? HIRED_BRAM : HIRED_FIG))!=0 : mended(p,i);
        char amount[60];
        if (done) snprintf(amount,sizeof amount,"%s",hire ? "Here to stay" : "Mended");
        else if (hire) snprintf(amount,sizeof amount,"%d coins a night",WAGE);
        else snprintf(amount,sizeof amount,"%d coins or supplies",repairs[i].coins);
        const char *name=hire ? (cook ? "Hire Bram" : "Hire Fig") : repairs[i].job;
        line(&c,i,i==g->row,TOUCH_ROW,done ? I_CHECK : hire ? I_PEOPLE : I_HAMMER,
             done ? TEAL : GOLD,name,amount,true);
    }
    int i=g->row;
    bool hire=i>=REPAIRS, cook=i==REPAIRS;
    bool done=hire ? (p->inn&(cook ? HIRED_BRAM : HIRED_FIG))!=0 : mended(p,i);
    const char *name=hire ? (cook ? "Bram, the cook" : "Fig, the musician") : repairs[i].job;
    const char *why=hire ? (cook ? "Hot suppers when the larder has supplies. Each guest pays one coin more." :
                            "Three more guests every night. They come for the slow one about the boat.") :
                            done ? repairs[i].after : repairs[i].before;
    drawText(c.x,108,1,GOLD,name,c.room);
    dfPanelWrap(c.x,166,c.room,5,why,CREAM);
    char detail[132];
    if (hire) snprintf(detail,sizeof detail,"%d coins per night from the till.",WAGE);
    else if (done) snprintf(detail,sizeof detail,"Mended    /    %s",repairs[i].name);
    else snprintf(detail,sizeof detail,"%d coins or %d %s",repairs[i].coins,
                  repairs[i].goods.count,item(repairs[i].goods.item)->name);
    readout(name,why,detail);
    counterNote(g,c,detail);
    dfFooterButton(c.width,0,done ? 1 : 2,"Close",B);
    if (!done) dfFooterButton(c.width,1,2,hire ? "Review wages" : "Review repair",A);
}

static void decorArrow(int x,int y,int row,const char *label,int key) {
    int start=appleDisplay.count;
    dfArrowButton(x,y,64,key,label);
    if (start<appleDisplay.count) {
        appleDisplay.regions[start].target=TOUCH_ROW;
        appleDisplay.regions[start].value=row;
    }
}

static void innDecor(const Game *g,Columns c) {
    const Save *p=&g->p;
    static const char *const paints[HOUSE_PAINTS]={"River blue","Barn red","Garden green","Lamp yellow"};
    const char *labels[]={"Name on the sign","Shutters and door","Over the fireplace"};
    const char *values[]={innTitle(p),paints[innPaint(p)],shelfName(innShelf(p))};
    const char *prev[]={"Previous name","Previous paint","Previous keepsake"};
    const char *next[]={"Next name","Next paint","Next keepsake"};
    for (int i=0;i<3;++i) {
        int y=94+79*i;
        bool hot=g->row==i;
        touchBox(24,y,c.width-48,73,12,hot ? SELECTED : 0x1f3146,255);
        if (i==1) touchBox(38,y+16,40,40,10,shutterPaints[innPaint(p)],255);
        else icon(39,y+17,38,i ? I_LAMP : I_HOME,hot ? GOLD : TEAL);
        drawText(93,y+24,0,hot ? CREAM : MUTED,labels[i],181);
        drawText(286,y+24,0,hot ? GOLD : TEAL,values[i],c.width-465);
        touchRegion(25,y,c.width-199,73,i,0,0);
        touchName(labels[i]);
        decorArrow(c.width-165,y+4,i,prev[i],LEFT);
        decorArrow(c.width-95,y+4,i,next[i],RIGHT);
    }
    const char *info="Change your mind any time. Find more keepsakes on your travels.";
    dfPanelWrap(35,338,c.width-70,2,info,TEAL);
    readout(labels[g->row],values[g->row],info);
    dfFooterButton(c.width,0,1,"Done",B);
}

void dfInnLedger(const Game *g) {
    Columns c=counterHead(g,true);
    if (g->lodge.tab==INN_ACCOUNT) innLedger(g,c);
    else if (g->lodge.tab==INN_WORK) innDeskWork(g,c);
    else innDecor(g,c);
}
