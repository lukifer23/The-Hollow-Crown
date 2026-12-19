#include "interface.h"

static int glyph(int id) {
    switch (id) {
    case SUN_TEA:
        return I_TEA;
    case NECTAR:
        return I_SPARK;
    case SUPPER:
        return I_HEART;
    case STARBLOOM:
        return I_BLOOM;
    case TROUT:
        return I_FISH;
    case COMB:
        return I_LEAF;
    case SKY_GLASS:
        return I_SUN;
    default:
        return I_PACK;
    }
}
static Color tint(int id) {
    if (id == SUN_TEA || id == SUPPER)
        return RUST;
    if (id == COMB)
        return GOLD;
    if (id == TROUT || id == SKY_GLASS)
        return 0x8bdff6;
    return TEAL;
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
    label(319, 40, 0, TEAL, "Down   %s", item(quickItem(p))->name);
    for (int i = 0; i < ngoods; i++) {
        int id = goods[i].id;
        int y = 83 + i * 31;
        if (i == g->row)
            rect(45, y, 550, 30, SELECTED, 255);
        icon(54, y + 2, 26, glyph(id), tint(id));
        label(94, y + 3, 0, stock(p, id) ? CREAM : MUTED, "%s", goods[i].name);
        if (quickItem(p) == id)
            label(338, y + 3, 0, TEAL, "Quick");
        label(495, y + 3, 0, GOLD, "x %d", stock(p, id));
    }
    int id = goods[g->row].id;
    description(g, id);
    label(-320, 418, 0, CREAM, "%s",
          edible(id) ? "A  Use      X  Set quick item      B  Pack" : "B   Return to pack");
}
static void recipe(const Save *p, const Deal *deal) {
    int x = 54;
    for (int i = 0; i < COUNT(deal->needs); i++) {
        Cost c = deal->needs[i];
        if (!c.item)
            continue;
        int n = stock(p, c.item);
        icon(x, 279, 25, glyph(c.item), tint(c.item));
        label(x + 31, 280, 0, n >= c.count ? TEAL : RUST, "%s    %d / %d", item(c.item)->name, n,
              c.count);
        x += 263;
    }
}
static void station(const Game *g) {
    const Save *p = &g->p;
    const Stall *s = stalls + g->shop;
    bool merchant = g->shop == BUY || g->shop == SELL;
    label(50, 35, 1, GOLD, "%s", s->title);
    icon(445, 39, 25, I_COIN, GOLD);
    label(478, 40, 0, CREAM, "%d", p->gold);
    if (merchant) {
        label(50, 81, 0, GOLD, "<");
        for (int j = 0; j < 2; j++) {
            int x = 76 + j * 122;
            if (g->shop == j)
                rect(x, 78, 115, 30, SELECTED, 255);
            label(-x - 57, 81, 0, j == g->shop ? GOLD : CREAM, "%s", stalls[j].verb);
        }
        label(327, 81, 0, GOLD, ">");
        label(375, 81, 0, MUTED, "Held");
        label(480, 81, 0, MUTED, "Coins");
    } else {
        label(54, 82, 0, TEAL, "%s", g->shop == KITCHEN ? "Choose a recipe" : "Choose a weapon");
        label(460, 82, 0, MUTED, "%s", g->shop == KITCHEN ? "Held" : "Cost");
    }
    const Deal *sel = s->deals + g->row;
    for (int i = 0; i < s->count; i++) {
        const Deal *d = s->deals + i;
        int y = 116 + i * (merchant ? 31 : 44);
        if (g->row == i)
            rect(45, y, 550, merchant ? 30 : 39, SELECTED, 255);
        int v = y + (merchant ? 3 : 7);
        if (d->improve) {
            icon(57, v, 26, discipline(d->improve), GOLD);
            label(94, v, 0, CREAM, "%s", weapon(d->improve)->name);
            if (improved(p, d->improve))
                label(441, v, 0, TEAL, "Done");
            else {
                icon(431, v, 23, I_COIN, GOLD);
                label(463, v, 0, CREAM, "%d", -d->coins);
            }
        } else {
            icon(57, v, 25, glyph(d->item), tint(d->item));
            label(94, v, 0, CREAM, "%s", item(d->item)->name);
            label(merchant ? 384 : 463, v, 0, CREAM, "%d", stock(p, d->item));
            if (merchant)
                label(487, v, 0, d->coins > 0 ? TEAL : GOLD, "%+d", d->coins);
        }
    }
    if (!merchant) {
        rect(48, 259, 543, 1, MUTED, 122);
        recipe(p, sel);
    }
    if (sel->improve) {
        const char *changes[] = {"A tempered edge adds 9 damage per strike.",
                                 "Sky glass tips add 6 damage. Fire arrows faster.",
                                 "Focus spells for 15 mana. Add 4 spell damage."};
        paragraph(changes[discipline(sel->improve)], 56, 316, 525, CREAM);
    } else
        description(g, sel->item);
    if (!g->notice) {
        const char *issue = tradeProblem(p, g->shop, g->row);
        if (issue)
            label(56, 374, 0, RUST, "%s", issue);
    }
    label(-320, 418, 0, CREAM, "A   %s one      Up / Down   Browse       B   Leave", s->verb);
}

void drawShop(Game *g) {
    panel(25, 19, 590, 443);
    if (g->page == SUPPLIES)
        bag(g);
    else
        station(g);
    if (g->notice)
        label(56, 374, 0, GOLD, "%s", g->msg);
    rect(49, 406, 542, 1, GOLD, 110);
}
