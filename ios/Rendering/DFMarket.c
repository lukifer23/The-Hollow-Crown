#include "DFPanels.h"
#include "conversations.h"
#include "room.h"
#include <stdlib.h>
#include <string.h>

// A row only inspects. Purchases, crafting, using an item and setting
// a destination are separate actions through the original game commands.
typedef struct {
    int width, split, left, room, top, pitch, first;
    bool supplies, merchant;
    const Stall *stall;
} MarketLayout;

static const char *dealName(const Deal *d) {
    return d->item ? item(d->item)->name : weapon(d->make ? d->make : d->improve)->name;
}
static const char *method(const Game *g,int i) {
    if (g->shop!=KITCHEN || i<BASE_RECIPES) return NULL;
    int id = stalls[KITCHEN].deals[i].item;
    return id==SUPPER ? "Pan-fried" : id==NECTAR ? "Wild nectar" : "Pollard's recipe";
}
static void shopButton(int w,int i,int n,const char *s,int command) {
    int x = 20+(w-34)*i/n, end = 20+(w-34)*(i+1)/n;
    touchButton(x,400,end-x-6,62,s,command);
}
static void shopTitle(const Game *g,const MarketLayout *c) {
    const Save *p = &g->p;
    int w = c->width;
    dfPanelPaper(w);
    int em = c->supplies ? I_PACK : c->merchant ? I_COIN : g->shop==ANVIL ? I_HAMMER : I_TEA;
    icon(24,30,33,em,GOLD);
    const char *name = c->supplies ? "Supplies" : g->campKitchen ? "Pocket Stove" :
                       c->merchant && canTradeOutside(p) ? "Tippet's market" : c->stall->title;
    drawText(68,26,1,GOLD,name,w-(c->merchant ? 422 : 258));
    if (c->supplies) {
        int id = quickItem(p);
        label(w-274,33,0,MUTED,"Quick");
        icon(w-200,29,29,goodsIcon(id),goodsTint(id));
        drawText(w-160,33,0,TEAL,item(id)->name,135);
    } else {
        if (c->merchant) {
            for (int i=0; i<2; ++i) {
                int x = w-339+i*103;
                if (i==g->shop) {
                    touchBox(x,15,98,62,9,SELECTED,255);
                    label(-x-49,34,0,GOLD,"%s",stalls[i].verb);
                    rect(x+16,72,66,3,GOLD,255);
                } else touchButton(x,15,98,62,stalls[i].verb,i==BUY ? LEFT : RIGHT);
            }
        }
        icon(w-119,32,26,I_COIN,GOLD);
        label(w-84,34,0,CREAM,"%d",p->gold);
    }
    dfPanelDivider(w,84);
    dfPanelDivider(w,391);
}
static void inventoryRow(const Game *g,const MarketLayout *c,int i,int focus) {
    const Save *p = &g->p;
    const Deal *d = c->supplies ? NULL : c->stall->deals+i;
    int id = d ? d->item : goods[i].id;
    bool hot = focus==i;
    const char *name = d ? dealName(d) : goods[i].name;
    bool ready = d ? !tradeProblem(p,g->shop,i) : stock(p,id)>0;
    Color ink = hot ? GOLD : ready ? CREAM : MUTED;
    int x = 20, w = c->split-37;
    int y = c->top+(i-c->first)*c->pitch, center = y+c->pitch/2;
    touchBox(x,y+2,w,c->pitch-4,9,hot ? SELECTED : 0x1e3147,252);
    int pic = id ? goodsIcon(id) : d->make ? I_HAMMER : discipline(d->improve);
    icon(x+10,center-14,28,pic,id ? goodsTint(id) : GOLD);
    char desc[92] = "";
    if (c->supplies) {
        if (quickItem(p)==id) snprintf(desc,sizeof desc,"Quick item");
    } else if (d->improve || d->make) {
        bool done = d->make ? p->maul : improved(p,d->improve);
        snprintf(desc,sizeof desc,"%s",done ? (d->make ? "Already made" : "Upgraded") :
                 d->make ? "Forge" : "Permanent upgrade");
    } else if (c->merchant) snprintf(desc,sizeof desc,"In pack   %d",stock(p,id));
    else if (method(g,i)) snprintf(desc,sizeof desc,"%s",method(g,i));
    bool price = d && d->coins;
    int reserve = price ? 66 : id ? 45 : 10;
    drawText(x+47,center-(*desc ? 24 : 12),0,ink,name,w-47-reserve);
    if (*desc) drawText(x+47,center+1,0,hot ? CREAM : MUTED,desc,w-47-reserve);
    if (price) {
        icon(x+w-61,center-10,21,I_COIN,GOLD);
        label(-x-w+23,center-11,0,GOLD,"%d",abs(d->coins));
    } else if (id) label(-x-w+25,center-12,0,hot ? GOLD : TEAL,"%d",stock(p,id));
    touchRegion(x,y,w,c->pitch,i,0,0);
    char caption[128];
    if (d && method(g,i)) snprintf(caption,sizeof caption,"%s, %s",name,method(g,i));
    else snprintf(caption,sizeof caption,"%s",name);
    touchName(caption);
}
static void supplyCard(const Game *g,const MarketLayout *c,int row) {
    const Save *p = &g->p;
    int id = goods[row].id, x = c->left, w = c->room;
    bool usable = edible(id);
    const char *kit = bears(p,POCKET_STOVE) ? "Cook" : panInHand(p) ? "Pan" : NULL;
    const char *name = item(id)->name;
    icon(x,110,46,goodsIcon(id),goodsTint(id));
    drawText(x+58,98,1,GOLD,name,w-58);
    label(x+59,135,0,TEAL,"In pack   %d",stock(p,id));
    char text[220], status[192]="";
    if (id==SUN_TEA) snprintf(text,sizeof text,"Restores %d health. %s",teaHealing(p),
                             p->outfit==PATCHWORK ? "Patchwork also fills mana and stamina." :
                             "Crafting improves this brew.");
    else touchWording(item(id)->detail,text,sizeof text);
    dfPanelWrap(x,184,w,4,text,CREAM);
    if (g->notice && !strcmp(g->msg,"Ready on Down"))
        snprintf(status,sizeof status,"Ready. Open Gear and tap Item to use it.");
    else if (g->notice) touchWording(g->msg,status,sizeof status);
    else if (quickItem(p)==id)
        snprintf(status,sizeof status,"Open Gear and tap Item to use this item.");
    else if (usable)
        snprintf(status,sizeof status,"Set this as your quick item. To use it, open Gear and tap Item.");
    else snprintf(status,sizeof status,"In storage   %d",inPantry(p,id));
    dfPanelWrap(x,293,w,3,status,g->notice ? GOLD : MUTED);
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. In pack %d. %s %s",
             name,stock(p,id),text,status);
    int n = 1+2*usable+!!kit;
    shopButton(c->width,0,n,"Pack",B);
    if (kit) shopButton(c->width,1,n,kit,Y);
    if (usable) {
        shopButton(c->width,n-2,n,"Set quick item",X);
        shopButton(c->width,n-1,n,"Use",A);
    }
}

static void dealCard(const Game *g,const MarketLayout *c,int row) {
    const Save *p = &g->p;
    const Deal *d = c->stall->deals+row;
    int id = d->item, x = c->left, w = c->room;
    const char *name = dealName(d);
    int pic = id ? goodsIcon(id) : d->make ? I_HAMMER : discipline(d->improve);
    icon(x,101,37,pic,id ? goodsTint(id) : GOLD);
    drawText(x+50,102,1,GOLD,name,w-50);

    char info[208], status[244], summary[112], needs[144]="";
    if (c->merchant)
        snprintf(summary,sizeof summary,"%s   %d coins each",c->stall->verb,abs(d->coins));
    else if (d->improve) snprintf(summary,sizeof summary,"Upgrade   %d coins",-d->coins);
    else if (d->make) snprintf(summary,sizeof summary,"Two-handed hammer");
    else snprintf(summary,sizeof summary,"%s",method(g,row) ? method(g,row) :
                  g->shop==SOUP_BOAT ? "Pollard's recipe" : "Recipe");
    drawText(x,146,0,TEAL,summary,w);
    if (d->make)
        snprintf(info,sizeof info,"Hold Attack to send a wave across the ground.");
    else if (d->improve)
        snprintf(info,sizeof info,"%s",d->improve==SWORD ? "A tempered edge adds 9 damage per strike." :
                 d->improve==BOW ? "Sky glass tips add 6 damage. Fire arrows faster." :
                 "Save 5 mana per cast. Add 4 spell damage.");
    else if (id==SUN_TEA) snprintf(info,sizeof info,"Restores %d health. Crafting improves this brew.",teaHealing(p));
    else if (g->shop==BUY && id==NECTAR)
        snprintf(info,sizeof info,"From Ivi in Jemima's pail. Fills mana and restores 30 stamina. Or brew it at the inn.");
    else touchWording(item(id)->detail,info,sizeof info);
    dfPanelWrap(x,180,w,d->needs[0].count ? 3 : 4,info,CREAM);
    for (int i=0; i<2 && d->needs[i].count; ++i) {
        Cost cost = d->needs[i];
        int n = stock(p,cost.item), y = 255+i*28;
        icon(x,y,23,goodsIcon(cost.item),goodsTint(cost.item));
        drawText(x+30,y,0,CREAM,item(cost.item)->name,w-120);
        label(-x-w+43,y,0,n>=cost.count ? TEAL : RUST,"%d / %d",n,cost.count);
        int len = (int)strlen(needs);
        snprintf(needs+len,sizeof needs-len,"%s %d of %d. ",item(cost.item)->name,n,cost.count);
    }
    const char *issue = tradeProblem(p,g->shop,row);
    if (g->notice) touchWording(g->msg,status,sizeof status);
    else if (issue) touchWording(issue,status,sizeof status);
    else if (c->merchant)
        snprintf(status,sizeof status,"After this trade, %d in your pack and %d coins.",
                 stock(p,id)+(g->shop==BUY ? 1 : -1),p->gold+d->coins);
    else if (id) snprintf(status,sizeof status,"Cook one to have %d in your pack.",stock(p,id)+1);
    else if (d->make) snprintf(status,sizeof status,"Keep the maul. Swap weapons at will.");
    else snprintf(status,sizeof status,"Permanent upgrade. Leaves %d coins.",p->gold+d->coins);
    dfPanelWrap(x,320,w,2,status,g->notice ? GOLD : issue ? RUST : TEAL);
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,"%s. %s. %s %s%s",name,summary,info,needs,status);

    bool recipe = !c->merchant && showIngredients(p,d);
    const char *extra = c->merchant ? "Pretty things" : g->shop==KITCHEN ? "Pot" :
                        g->shop==ANVIL && (p->flags&ARMED) ? "Talla's bench" : NULL;
    bool talk = g->shop==ANVIL && canDiscuss(p,SMITH);
    int n = 2+recipe+!!extra+talk, at = 0;
    shopButton(c->width,at++,n,g->campKitchen ? "Pack" : "Leave",B);
    if (talk) shopButton(c->width,at++,n,"Ask Talla",R);
    if (extra) shopButton(c->width,at++,n,extra,Y);
    if (recipe) shopButton(c->width,at++,n,"Supplies",X);
    const char *confirm = d->make ? "Make" : g->shop==BUY ? "Buy one" :
                          g->shop==SELL ? "Sell one" : c->stall->verb;
    shopButton(c->width,at,n,confirm,A);
}

static void recipeCard(const Game *g,const MarketLayout *c,const Deal *d,const char *source) {
    const Save *p = &g->p;
    int w = c->width, choice = g->shopNeeds-1;
    Cost want = d->needs[choice];
    int missing = want.count-stock(p,want.item);
    int sourceSite = missing>0 ? recipeSource(g,want.item) : -1;
    bool school = sourceSite==CLASS_PANTRY || ((p->lark&EIGHTH_LIGHT) && !(p->flags&DEED));
    label(40,93,0,TEAL,"Bring");
    const char *columns[] = {"Need","Pack",school ? "School" : "Pantry"};
    for (int i=0; i<3; ++i)
        label(-w+265-96*i,93,0,MUTED,"%s",columns[i]);
    for (int i=0; i<2 && d->needs[i].count; ++i) {
        Cost need = d->needs[i];
        int y = 122+64*i, held = stock(p,need.item);
        Color pen = i==choice ? GOLD : CREAM;
        touchBox(25,y+2,w-50,60,9,i==choice ? SELECTED : 0x20354c,253);
        icon(41,y+17,30,goodsIcon(need.item),goodsTint(need.item));
        drawText(86,y+20,0,pen,item(need.item)->name,w-411);
        label(-w+265,y+20,0,pen,"%d",need.count);
        label(-w+169,y+20,0,held>=need.count ? TEAL : GOLD,"%d",held);
        label(-w+73,y+20,0,CREAM,"%d",inPantry(p,need.item));
        touchCell(25,y,w-50,64,TOUCH_INGREDIENT,i,0);
        touchName(item(need.item)->name);
    }
    char hint[236], extra[180], more[128];
    if (missing>0) snprintf(more,sizeof more,"Bring %d more %s.",missing,item(want.item)->name);
    else snprintf(more,sizeof more,"You have enough in your pack.");
    drawText(37,255,0,missing>0 ? GOLD : TEAL,more,w-74);
    touchWording(sourceSite==CLASS_PANTRY ? "Fetch it from the parcel cupboard at Willowwood School." :
                 sourceSite==STORE ? "Fetch it from your cottage pantry. Only things in your pack can go in here." :
                 source,hint,sizeof hint);
    dfPanelWrap(37,286,w-74,2,hint,CREAM);
    if (d->improve) snprintf(extra,sizeof extra,"Permanent upgrade   /   %d coins too",-d->coins);
    else if (d->make) snprintf(extra,sizeof extra,"Keep the maul. Swap weapons at will.");
    else if (method(g,g->row)) snprintf(extra,sizeof extra,"%s",d->item==NECTAR ?
         "Flower nectar takes the place of honey." : d->item==SUPPER ?
         "The second trout takes the place of honey." : "Pollard's recipe, cooked on your stove.");
    else snprintf(extra,sizeof extra,"You'll find it in your pack.");
    drawText(37,349,0,TEAL,extra,w-74);
    snprintf(appleDisplay.reading,sizeof appleDisplay.reading,
             "%s. %s. Need %d. Pack %d. %s %d. %s %s %s",dealName(d),item(want.item)->name,
             want.count,stock(p,want.item),columns[2],inPantry(p,want.item),more,hint,extra);
    const char *pin = sourceSite==STORE ? "Pin pantry" : sourceSite==CLASS_PANTRY ? "Pin school" :
                      sourceSite==TRADER ? "Pin Vico" : "Pin source";
    shopButton(w,0,sourceSite<0 ? 1 : 2,"Back",B);
    if (sourceSite>=0) shopButton(w,1,2,pin,A);
}

void dfMarket(const Game *g,const char *(*foundNear)(int)) {
    int w = touchWidth();
    bool bag = g->page==SUPPLIES;
    MarketLayout c = {.width=w,.split=w*46/100,.top=89,
                 .supplies=bag,.merchant=!bag && (g->shop==BUY || g->shop==SELL),
                 .stall=bag ? NULL : stalls+g->shop};
    c.left = c.split+11;
    c.room = w-c.left-26;
    int rows = bag ? bagRows(&g->p) : stallRows(&g->p,g->shop);
    int row = (unsigned)g->row<(unsigned)rows ? g->row : 0;
    if (!bag && g->shopNeeds) {
        const Deal *d = c.stall->deals+row;
        dfPanelPaper(w);
        drawText(31,25,1,GOLD,dealName(d),w-213);
        label(w-159,32,0,TEAL,"Ingredients");
        dfPanelDivider(w,83);
        dfPanelDivider(w,391);
        const int id = d->needs[g->shopNeeds-1].item;
        const char *hint = id==TROUT ?
            "Cast a line in the river at Brindlewick. At the splash, touch the float and drag to reel in." :
            foundNear(id);
        appleDisplay.readingFrame = (DFPrompt){37,252,w-74,132};
        recipeCard(g,&c,d,hint);
        return;
    }
    shopTitle(g,&c);
    appleDisplay.readingFrame = (DFPrompt){c.left,c.top,c.room,300};
    int visible = dfPanelRows(300,5);
    appleDisplay.list.pitch = c.pitch = 300/visible;
    c.first = touchList(row,rows,visible,row-visible/2);
    for (int i=c.first; i<c.first+visible && i<rows; ++i)
        inventoryRow(g,&c,i,row);
    dfPanelTrack(c.split-11,c.top+3,294,c.first,rows,visible);
    if (bag) supplyCard(g,&c,row);
    else dealCard(g,&c,row);
}
