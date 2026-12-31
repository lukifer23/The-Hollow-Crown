#include <stdlib.h>
#include "interface.h"
#include "conversations.h"
#include "room.h"
#if defined(__APPLE__)
#include "DFPanels.h"
#endif

int goodsIcon(int id) {
    switch (id) {
    case SUN_TEA:
        return I_TEA;
    case NECTAR:
        return I_SPARK;
    case SUPPER:
    case BELL_SOUP:
        return I_HEART;
    case STARBLOOM:
        return I_BLOOM;
    case TROUT:
    case HUSHFIN_FISH:
    case STAIR_EEL:
        return I_FISH;
    case COMB:
        return I_LEAF;
    case SKY_GLASS:
        return I_SUN;
    default:
        return I_PACK;
    }
}
Color goodsTint(int id) {
    if (id == SUN_TEA || id == SUPPER)
        return RUST;
    if (id == COMB)
        return GOLD;
    if (id == TROUT || id == SKY_GLASS)
        return 0x8bdff6;
    if (id == HUSHFIN_FISH)
        return MUTED;
    if (id == BELL_SOUP)
        return GOLD;
    return TEAL;
}
// More rows than fit slide under small arrows. The chosen one stays in view.
static void slider(int x, int top, int bottom, int first, int rows, int shown) {
    if (first)
        label(x, top, 0, GOLD, "^");
    if (first + shown < rows)
        label(x, bottom, 0, GOLD, "v");
}
static void description(const Game *g, int id) {
    if (id == SUN_TEA) {
        label(56, 316, 0, CREAM, "Restores %d HP. Crafting improves this brew.", teaHealing(&g->p));
    } else
        paragraph(item(id)->detail, 56, 316, 522, CREAM);
}
static void bag(const Game *g) {
    const Save *p = &g->p;
    label(52, 34, 1, GOLD, "Supplies");
    label(319, 40, 0, TEAL, TOUCH_UI ? "Quick   %s" : "Down   %s", item(quickItem(p))->name);
    int first = listTop(g->row), rows = bagRows(p);
    slider(577, 86, 272, first, rows, LIST_ROWS);
    for (int i = first; i < rows && i < first + LIST_ROWS; i++) {
        int id = goods[i].id;
        int y = 83 + (i - first) * 31;
        touchRegion(45, y, 550, 31, i, 0, 0);
        touchName(goods[i].name);
        if (i == g->row)
            rect(45, y, 550, 30, SELECTED, 255);
        icon(54, y + 2, 26, goodsIcon(id), goodsTint(id));
        label(94, y + 3, 0, stock(p, id) ? CREAM : MUTED, "%s", goods[i].name);
        if (quickItem(p) == id)
            label(338, y + 3, 0, TEAL, "Quick");
        label(495, y + 3, 0, GOLD, "x %d", stock(p, id));
    }
    int id = goods[g->row].id;
    description(g, id);
    const char *stove = bears(p, POCKET_STOVE) ? "Y  Cook     " : panInHand(p) ? "Y  Pan     " : "";
    label(-320, 418, 0, CREAM, "%s%sB  Pack", edible(id) ? "A  Use     X  Set quick item     " : "",
          stove);
}
static void recipe(const Save *p, const Deal *deal) {
    int x = 54;
    for (int i = 0; i < COUNT(deal->needs); i++) {
        Cost c = deal->needs[i];
        if (!c.item)
            continue;
        int n = stock(p, c.item);
        icon(x, 279, 25, goodsIcon(c.item), goodsTint(c.item));
        label(x + 31, 280, 0, n >= c.count ? TEAL : RUST, "%s    %d / %d", item(c.item)->name, n,
              c.count);
        x += 263;
    }
}
static const char *foundNear(int id) {
    switch (id) {
    case STARBLOOM:
        return "Look for blue flowers by the cottage or near the inn. Vico sells them too.";
    case COMB:
        return "Look for the wild hives in Hearthvale. Vico also sells honeycomb.";
    case SKY_GLASS:
        return "Mine the blue seams on the watchtower road. Vico sells sky glass too.";
    case TROUT:
        return "Cast a line in the river at Brindlewick. Wait for the splash, then press A.";
    case HUSHFIN_FISH:
        return "Cast a line off the cup house quay in the March.";
    case STAIR_EEL:
        return "Fish by the red steps in the March once the market boats are in place.";
    }
    return "";
}
static void materials(const Game *g) {
    const Save *p = &g->p;
    const Deal *d = stalls[g->shop].deals + g->row;
    int pick = g->shopNeeds - 1;
    Cost want = d->needs[pick];
    int shortBy = want.count - stock(p, want.item);
    int target = shortBy > 0 ? recipeSource(g, want.item) : -1;
    label(52, 35, 1, GOLD, "%s", d->item ? item(d->item)->name : weapon(d->make ? d->make : d->improve)->name);
    rect(49, 74, 540, 1, MUTED, 130);
    label(54, 93, 0, MUTED, "Bring");
    label(306, 93, 0, MUTED, "Need");
    label(404, 93, 0, MUTED, "Pack");
    label(500, 93, 0, MUTED, "%s", target == CLASS_PANTRY ||
          ((p->lark & EIGHTH_LIGHT) && !(p->flags & DEED)) ? "School" : "Pantry");
    for (int i = 0; i < COUNT(d->needs); i++) {
        Cost c = d->needs[i];
        if (!c.count)
            continue;
        int y = 129 + i * 39, n = stock(p, c.item);
        if (i == pick) {
            rect(43, y - 7, 553, 35, SELECTED, 255);
            label(50, y, 0, GOLD, ">");
        }
        icon(69, y - 2, 25, goodsIcon(c.item), goodsTint(c.item));
        label(103, y, 0, CREAM, "%s", item(c.item)->name);
        label(322, y, 0, CREAM, "%d", c.count);
        label(420, y, 0, n >= c.count ? TEAL : GOLD, "%d", n);
        label(520, y, 0, CREAM, "%d", inPantry(p, c.item));
    }
    rect(49, 207, 540, 1, MUTED, 130);
    if (shortBy > 0)
        label(53, 228, 0, GOLD, "Bring %d more %s.", shortBy, item(want.item)->name);
    else
        label(53, 228, 0, TEAL, "You have enough in your pack.");
    paragraph(target == CLASS_PANTRY ? "Fetch it from the parcel cupboard at Willowwood School."
              : target == STORE ? "Fetch it from your cottage pantry. Only things in your pack can go in here."
              : foundNear(want.item), 53, 263, 530, CREAM);
    if (d->improve)
        label(53, 346, 0, TEAL, "Permanent upgrade    /    %d coins too", -d->coins);
    else if (d->make)
        label(53, 346, 0, TEAL, "Keep the maul. Swap weapons at will.");
    else if (g->shop == KITCHEN && g->row >= BASE_RECIPES)
        label(53, 346, 0, TEAL, "%s", d->item == NECTAR ? "Flower nectar takes the place of honey." :
              d->item == SUPPER ? "The second trout takes the place of honey." : "Pollard's recipe, cooked on your stove.");
    else
        label(53, 346, 0, MUTED, "You'll find it in your pack.");
    const char *find = target == STORE ? "A  Pin pantry" :
                       target == CLASS_PANTRY ? "A  Pin school" : target == TRADER ? "A  Pin Vico" :
                       target < 0 ? "" : "A  Pin source";
    rect(49, 406, 542, 1, GOLD, 110);
    label(-320, 418, 0, CREAM, "%s    %s    B  Back", d->needs[1].count ? "Up / Down" : "", find);
}
static void station(const Game *g) {
    const Save *p = &g->p;
    const Stall *s = stalls + g->shop;
    bool merchant = g->shop == BUY || g->shop == SELL;
    bool cooking = g->shop == KITCHEN || g->shop == SOUP_BOAT;
    label(50, 35, 1, GOLD, "%s", g->campKitchen ? "Pocket Stove" : merchant && canTradeOutside(p) ? "Tippet's market" : s->title);
    icon(445, 39, 25, I_COIN, GOLD);
    label(478, 40, 0, CREAM, "%d", p->gold);
    if (merchant) {
        label(50, 81, 0, GOLD, "<");
        for (int j = 0; j < 2; j++) {
            int x = 76 + j * 122;
            touchCell(x, 70, 120, 44, TOUCH_ACTION, 0, g->shop == j ? 0 : j == SELL ? RIGHT : LEFT);
            touchName(stalls[j].verb);
            if (g->shop == j)
                rect(x, 78, 115, 30, SELECTED, 255);
            label(-x - 57, 81, 0, j == g->shop ? GOLD : CREAM, "%s", stalls[j].verb);
        }
        label(327, 81, 0, GOLD, ">");
        touchCell(37, 70, 38, 44, TOUCH_ACTION, 0, LEFT);
        touchCell(319, 70, 37, 44, TOUCH_ACTION, 0, RIGHT);
        label(357, 81, 0, MUTED, "You have");
        label(480, 81, 0, MUTED, "%s", g->shop == BUY ? "Costs" : "Pays");
    } else {
        if (g->shop == ANVIL) {
            label(54, 82, 0, TEAL, "Y   Talla's bench");
            if (canDiscuss(p, SMITH))
                label(268, 82, 0, GOLD, "R1   Ask Talla");
        } else {
            label(54, 82, 0, TEAL, "%s", cooking ? "Choose a recipe" : "Choose a weapon");
        }
        label(cooking ? 436 : 460, 82, 0, MUTED, "%s", cooking ? "You have" : "Costs");
    }
    int rows = stallRows(p, g->shop), row = (unsigned)g->row < (unsigned)rows ? g->row : 0;
    const Deal *sel = s->deals + row;
    int visible = merchant ? 6 : 4;
    int first = row < visible ? 0 : row - visible + 1;
    slider(577, 119, merchant ? 284 : 219, first, rows, visible);
    for (int i = first; i < rows && i < first + visible; i++) {
        const Deal *d = s->deals + i;
        bool compact = merchant || rows > 3;
        int y = 116 + (i - first) * (compact ? 33 : 44);
        touchRegion(45, y, 550, compact ? 33 : 44, i, 0, 0);
        if (row == i)
            rect(45, y, 550, compact ? 31 : 39, SELECTED, 255);
        int v = y + (compact ? 3 : 7);
        if (d->make) {
            icon(57, v, 26, I_HAMMER, GOLD);
            label(94, v, 0, CREAM, "Make a bell maul");
            label(441, v, 0, p->maul ? TEAL : GOLD, "%s", p->maul ? "Made" : "Supplies");
        } else if (d->improve) {
            icon(57, v, 26, discipline(d->improve), GOLD);
            label(94, v, 0, CREAM, "%s", weapon(d->improve)->name);
            if (improved(p, d->improve))
                label(441, v, 0, TEAL, "Done");
            else {
                icon(431, v, 23, I_COIN, GOLD);
                label(463, v, 0, CREAM, "%d", -d->coins);
            }
        } else {
            bool can = !tradeProblem(p, g->shop, i); // What you can't do yet is dimmer
            icon(57, v, 25, goodsIcon(d->item), can ? goodsTint(d->item) : MUTED);
            if (g->shop == KITCHEN && i >= BASE_RECIPES) {
                const char *method = d->item == SUPPER ? "pan-fried" : d->item == NECTAR ? "wild" : "Pollard";
                label(94, v, 0, can ? CREAM : MUTED, "%s   /   %s", item(d->item)->name, method);
            } else
                label(94, v, 0, can ? CREAM : MUTED, "%s", item(d->item)->name);
            label(merchant ? 384 : 463, v, 0, CREAM, "%d", stock(p, d->item));
            if (merchant)
                icon(480, v + 2, 21, I_COIN, can ? GOLD : MUTED), label(507, v, 0, can ? CREAM : MUTED, "%d", abs(d->coins));
        }
    }
    if (!merchant) {
        rect(48, 259, 543, 1, MUTED, 122);
        recipe(p, sel);
    }
    if (sel->make)
        paragraph("Forge a two-handed maul. Hold X to send a wave across the ground.", 56, 316, 525,
                  CREAM);
    else if (sel->improve) {
        const char *changes[] = {"A tempered edge adds 9 damage per strike.",
                                 "Sky glass tips add 6 damage. Fire arrows faster.",
                                 "Save 5 mana per cast. Add 4 spell damage."};
        paragraph(changes[discipline(sel->improve)], 56, 316, 525, CREAM);
    } else if (g->shop == BUY && sel->item == NECTAR) {
        label(56, 316, 0, CREAM, "From Ivi in Jemima's pail. Fills mana.");
        label(56, 341, 0, CREAM, "Restores 30 stamina. Or brew it at the inn.");
    } else
        description(g, sel->item);
    if (!g->notice) {
        const char *issue = tradeProblem(p, g->shop, row);
        if (issue)
            label(56, 374, 0, RUST, "%s", issue);
        else if (sel->item) { // And what you'd have afterwards, before you say yes
            int n = stock(p, sel->item) + (g->shop == SELL ? -1 : 1);
            if (merchant)
                label(56, 374, 0, TEAL, "%s one, and you'll have %d of these and %d coins.", s->verb, n, p->gold + sel->coins);
            else
                label(56, 374, 0, TEAL, "Cook one, and you'll have %d.", n);
        } else if (sel->improve)
            label(56, 374, 0, TEAL, "Permanent upgrade. Leaves %d coins.", p->gold + sel->coins);
    }
    if (merchant) {
        label(-320, 418, 0, CREAM, "A   %s one        Y   Pretty things        B   Leave", s->verb);
        return;
    }
    if (g->shop == KITCHEN)
        label(-320, 418, 0, CREAM, "A  Cook    X  Supplies    Y  Pot    B  %s", g->campKitchen ? "Pack" : "Leave");
    else if (showIngredients(p, sel))
        label(-320, 418, 0, CREAM, "A  %s     X  Supplies     B  Leave", sel->make ? "Make" : s->verb);
    else
        label(-320, 418, 0, CREAM, "A   %s one      Up / Down   Browse       B   Leave", sel->make ? "Make" : s->verb);
}

void drawShop(Game *g) {
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfMarket(g,foundNear);
        return;
    }
#endif
    panel(25, 19, 590, 443);
    if (g->page == SUPPLIES)
        bag(g);
    else if (g->shopNeeds)
        materials(g);
    else
        station(g);
    if (g->notice)
        label(56, 374, 0, GOLD, "%s", g->msg);
    rect(49, 406, 542, 1, GOLD, 110);
}

static void hamperPanel(Game *g) {
    const Save *p = &g->p;
    HamperPrice b = basketPrice(g);
    bool bill = g->hamper.confirm, wagon = g->hamper.wagon;
    int n = g->hamper.count;
    panel(24, 18, 592, 445);
    icon(49, 37, 30, I_PACK, GOLD);
    label(94, 35, 1, GOLD, "Iris's basket");
    label(359, 42, 0, TEAL, "Cottage delivery");
    label(53, 89, 0, MUTED, "From the wagon");
    label(300, 89, 0, MUTED, "In pantry");
    label(476, 89, 0, MUTED, "Each");
    for (int i = 0; i < p->partnership; ++i) {
        int y = 117 + i * 29, id = runs[i].offer.item;
        bool hot = i == g->hamper.run;
        if (hot)
            rect(48, y, 544, 29, SELECTED, 255);
        icon(56, y + 3, 22, goodsIcon(id), goodsTint(id));
        label(92, y + 2, 0, hot ? GOLD : CREAM, "%s", item(id)->name);
        label(-344, y + 2, 0, CREAM, "%d / 99", inPantry(p, id));
        label(-494, y + 2, 0, TEAL, "%d coins", unitCost(p, i));
    }
    if (p->partnership < RUNS)
        label(56, 120 + p->partnership * 29, 0, MUTED, "Back another run with Iris for more goods.");
    rect(48, 273, 544, 1, MUTED, 130);
    label(55, 286, 0, GOLD, "%d x %d coins   +   %d delivery", n, b.unit, DROP_FEE);
    label(419, 286, 0, GOLD, "Total   %d", b.cost);
    label(55, 320, 0, CREAM, "%s    %d coins", wagon ? "Wagon" : "Purse", b.balance);
    if (b.problem)
        label(299, 320, 0, GOLD, "%s", b.problem);
    else
        label(419, 320, 0, TEAL, "Left    %d", b.balance - b.cost);
    if (bill) {
        label(-320, 370, 0, GOLD, "Send %d to the pantry?   %s", n, item(b.item)->name);
        label(-320, 414, 0, CREAM, "A   Pay %d from %s       B   Go back", b.cost, wagon ? "wagon" : "purse");
    } else {
        label(-320, 370, 0, CREAM, "Up / Down   Goods     Left / Right   How many");
        label(-320, 414, 0, CREAM, "X   Pay from %s     A   Review     B   Back", wagon ? "purse" : "wagon");
    }
}

void pantryPanel(Game *g) {
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfPantry(g);
        return;
    }
#endif
    if (g->hamper.count && servesCottage(&g->p)) {
        hamperPanel(g);
        return;
    }
    panel(24, 18, 592, 445);
    icon(48, 39, 31, I_HOME, GOLD);
    label(98, 36, 1, GOLD, "%s", g->p.area == SCHOOLROOM ? "Parcel cupboard" : "Cottage pantry");
    if (hasMusicBox(&g->p))
        label(406, 42, 0, TEAL, "Y   Music box");
    label(51, 85, 0, MUTED, "<   Change direction   >");
    for (int i = 0; i < 2; i++) {
        int x = 310 + 131 * i;
        if (i == g->take)
            rect(x, 82, 121, 32, SELECTED, 255);
        label(-x - 60, 85, 0, i == g->take ? GOLD : CREAM, "%s", i ? "To pack" : "To pantry");
    }
    int first = listTop(g->row), rows = bagRows(&g->p);
    slider(577, 128, 326, first, rows, LIST_ROWS);
    for (int i = first; i < rows && i < first + LIST_ROWS; i++) {
        int y = 124 + 33 * (i - first);
        touchRegion(45, y, 550, 33, i, 0, 0);
        int id = goods[i].id;
        if (i == g->row)
            rect(47, y, 548, 31, SELECTED, 255);
        icon(56, y + 3, 26, goodsIcon(id), goodsTint(id));
        label(94, y + 4, 0, CREAM, "%s", goods[i].name);
        label(-370, y + 4, 0, GOLD, "%d", inPantry(&g->p, id));
        label(-501, y + 4, 0, TEAL, "%d", stock(&g->p, id));
    }
    rect(51, 361, 536, 1, GOLD, 123);
    label(-320, 376, 0, g->notice ? GOLD : MUTED, "%s",
          g->notice ? g->msg
          : servesCottage(&g->p) ? "R2   Iris's basket   /   Order from the wagon"
          : g->take ? "Take supplies from home"
                    : "Put supplies away");
    label(-320, 419, 0, CREAM, "A   Move one     X   Move stack     B   Close");
}

void loomPanel(Game *g) {
    const char *fabrics[] = {"Summer meadow", "Lantern festival", "Midnight sky", "Peach orchard"};
    const char *banners[] = {"Dewdrop", "Dawn", "Star", "Frost"};
    const char *display[] = {"Flowers", "Lanterns", "Sky glass"};
    const char *what[] = {"Rug and quilt", "Banner", "Windowsills"};
    const char *which[] = {fabrics[g->loom.fabric], banners[g->loom.emblem],
                           display[g->loom.shelf - 1]};
#if defined(__APPLE__)
    if (TOUCH_UI) {
        touchBox(26,202,588,206,10,INK,242);
        for (int i=0;i<3;++i) {
            int y=210+65*i;
            Color ink=i==g->row ? GOLD : CREAM;
            if (i==g->row) touchBox(33,y,574,60,7,SELECTED,238);
            label(45,y+18,0,ink,"%s",what[i]);
            touchChoiceButton(245,y,63,60,"<",TOUCH_ROW,i,LEFT);
            char name[64];
            snprintf(name,sizeof name,"Previous %s",what[i]);
            touchName(name);
            drawText(-423,y+18,0,ink,which[i],209);
            touchChoiceButton(538,y,63,60,">",TOUCH_ROW,i,RIGHT);
            snprintf(name,sizeof name,"Next %s",what[i]);
            touchName(name);
        }
        bool sails=(g->p.fleet&SHARED_LIGHT)!=0;
        touchButton(16,414,126,60,"Arrange",R);
        if (sails) touchButton(148,414,112,60,"Sails",X);
        touchButton(sails?266:148,414,sails?119:182,60,"Wardrobe",Y);
        touchButton(sails?391:336,414,sails?113:168,60,"Keep",A);
        touchButton(510,414,114,60,"Cancel",B);
        return;
    }
#endif
    panel(30, 283, 580, 180);
    for (int i = 0; i < 3; i++) {
        int y = 296 + i * 37;
        touchRegion(270, y, 315, 37, i, 0, 425);
        row(g, i, 49, y, 540, what[i]);
        label(-425, y + 4, 0, g->row == i ? GOLD : CREAM, "<   %s   >", which[i]);
    }
    label(-320, 409, 0, GOLD, "%s",
          g->p.fleet & SHARED_LIGHT ? "R1   Furniture and shelves      X   Seven sails"
                                    : "R1   Arrange furniture and shelves");
    label(-320, 434, 0, TEAL, "A   Keep decor      Y   Wardrobe      B   Cancel");
}
