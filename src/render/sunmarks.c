#include "interface.h"
#include "fieldcraft.h"
#include "level.h"

Color gemTint(int mark) {
    static const Color light[] = {[BLADES] = 0xff6659,    [ARCHERY] = 0xffad28,
                                  [SORCERY] = 0x4aff9e,   [DEFENSE] = 0x36e6ff,
                                  [EXPLORING] = 0xb88aff, [CRAFT] = 0xff9abb};
    _Static_assert(COUNT(light) == SKILL_COUNT, "all Sunmark gems");
    int skill = markSkill(mark);
    return skill < 0 ? 0x91c6d9 : light[skill];
}

static void socketRow(const Game *g, int slot) {
    bool hot = g->markSlot == slot;
    int y = 277 + slot * 41;
    int skill = markSkill(slot ? g->p.moonMark : g->p.sunMark);
    rect(53, y, 534, 37, hot ? SELECTED : 0x1d3047, 239);
    if (hot)
        rect(53, y, 4, 37, GOLD, 255);
    icon(70, y + 5, 27, slot ? I_MOON : I_SUN, slot ? TEAL : GOLD);
    label(106, y + 7, 0, CREAM, "%s", slot ? "Moon" : "Sun");
    if (skill < 0) {
        label(240, y + 7, 0, MUTED, "Empty");
        return;
    }
    icon(201, y + 4, 29, I_RUSH + skill, TEAL);
    icon(402, y + 7, 23, I_SPARK, gemTint(marks[skill].id));
    label(240, y + 7, 0, TEAL, "%s", marks[skill].name);
    label(435, y + 7, 0, CREAM, "%s", disciplines[skill].name);
}

// Read at the sockets, using what is actually in hand. A preview of a
// spare roll stays in Gear. A matching kit still needs a well timed move.
static const char *fieldTip(const Save *p, int k, bool fits) {
    switch (k) {
    case BLADES:
        if (!knowsFrost(p))
            return "Ask Joss in Bellbough about the rain tub.";
        if (!fits)
            return !p->weapon ? "Ask Talla in Brindlewick for a sword." :
                   "Try a Reed grip in the yard at Owlhold.";
        return "One chance per cast. Some foes never chill.";
    case ARCHERY:
        return p->weapon ? "Hold L1 and R2. Aim. Let go of R2 to shoot."
                         : "Ask Talla at the Brindlewick forge for a bow.";
    case SORCERY:
        if (!(p->deep & KNOWS_GLOW) || !(p->school & PAN_LESSON))
            return "Find Tuck in Hushwater.";
        if (!p->weapon)
            return "Talla has a staff at the Brindlewick forge.";
        return "Try it against a shot. Stay near your light.";
    case DEFENSE:
        return fits ? "Watch for Counter. Save stamina for the hit."
                     : "For a maul, see Talla in Brindlewick.";
    case EXPLORING:
        return "Start on flat ground. Leave room to land.";
    case CRAFT:
        return !(p->school & BED_LESSON) ? "Look for Cress at the Osier nursery."
             : p->school & ROOT_REACH ? "Trade Reach for Shelter at the table."
             : "Let the roots rest before you cast again.";
    default:
        return "";
    }
}

// Read a mark before committing a slot. Use the same price and range as
// the cast and the arrow, even on an old traveler visiting for the first time.
const char *markAction(const Save *p, int k, char *text, size_t n) {
    int step = markDepth(p, k);
    if (k == ARCHERY)
        snprintf(text, n, "Arrows deal %d more damage from %.1f meters away or farther.",
                 FAR_BONUS, amberRange(step));
    else if (k == SORCERY)
        snprintf(text, n, TOUCH_UI ? "Slide from Guard to Heal. Restore %d health for %d mana." :
                 "Hold L1, then tap R1 to heal %d health for %d mana.", HEAL_AMOUNT, mendPrice(step));
    else
        return marks[k].action;
    return text;
}

static void improvement(char *text, size_t n, int k, int step, const Save *p) {
    switch (k) {
    case BLADES:
        if (step == 1)
            snprintf(text, n, TOUCH_UI ? "A little longer to strike after a roll." :
                     "A little longer to press X after a roll.");
        else
            snprintf(text, n, "Land the cut. Get up to %d stamina back.", slipReturn(step));
        break;
    case ARCHERY:
        snprintf(text, n, "+%d arrow damage from %.1f meters.", FAR_BONUS, amberRange(step));
        break;
    case SORCERY:
        snprintf(text, n, "Spend %d mana to heal %d health.", mendPrice(step), HEAL_AMOUNT);
        break;
    case DEFENSE:
        snprintf(text, n, "Stop shots for %.2f s on a perfect guard.", wardTicks(step) / 60.);
        break;
    case EXPLORING:
        snprintf(text, n, "Sprint costs %d%% less. %d%% on a second leap.",
                 windSaving(step, false), windSaving(step, true));
        break;
    case CRAFT:
        snprintf(text, n, "%s", step == 1 ? "Fry two trout for supper. No honey needed." :
                 step == 2 ? "Brew cordial from three starblooms." :
                 learnedSoup(p) ? "Cook bell soup with your two March fish." :
                 !(p->march & MET_POLLARD) ? "For bell soup, find Pollard in the March." :
                 !p->marchCatch[0] && !p->marchCatch[1] ? "For soup, land a hushfin and a stair eel." :
                 !p->marchCatch[0] ? "Catch a hushfin by the cup house." :
                 "Catch a stair eel by the red steps.");
        break;
    }
}

static void growthPanel(const Save *p, int k) {
    const Inscription *m = marks + k;
    int r = rank(p, k), depth = markDepth(p, k);
    bool worn = bears(p, m->id);
    icon(51, 35, 38, I_RUSH + k, gemTint(m->id));
    label(102, 37, 1, GOLD, "%s", m->name);
    label(409, 44, 0, worn ? TEAL : CREAM, "%s", worn ? "Wearing" : r ? "Wear for effect" : "Wear at rank 1");
    rect(49, 85, 542, 1, GOLD, 110);
    label(54, 98, 0, CREAM, "Level %d    /    %s    Rank %d", travelerLevel(p), disciplines[k].name, r);
    int need = nextRank(r) - training(p, k);
    if (need > 0)
        label(54, 126, 0, TEAL, "%d to next rank. %s", need, disciplines[k].practice);
    else
        label(54, 126, 0, TEAL, "Top rank. %s", disciplines[k].practice);
    for (int step = 1; step <= MARK_STEPS; ++step) {
        int y = 166 + 78 * (step - 1);
        bool learned = step <= depth;
        bool next = step == depth + 1;
        Color color = learned ? TEAL : next ? GOLD : MUTED;
        rect(49, y, 542, 71, next ? SELECTED : 0x1d3047, 239);
        icon(60, y + 8, 25, learned ? I_CHECK : next ? I_SPARK : I_LOCK, color);
        if (step == MARK_STEPS)
            label(95, y + 7, 0, color, "Lv %d + Rank %d   or   Lv %d + Rank 5",
                  markLevel(step, 4), step + 1, markLevel(step, 5));
        else
            label(95, y + 7, 0, color, "Lv %d + Rank %d", markLevel(step, r), step + 1);
        // Recipes accumulate. A longer guard or a cheaper heal replaces the old value.
        bool replaces = k != CRAFT && !(k == BLADES && step == 1);
        const char *status = !learned ? (next ? "Next" : "Later") :
                             !replaces ? "Learned" : step < depth ? "Earlier" :
                             worn ? "Active" : "Best";
        label(486, y + 7, 0, color, "%s", status);
        char text[96] = {0};
        improvement(text, sizeof text, k, step, p);
        label(62, y + 36, 0, CREAM, "%s", text);
    }
    rect(49, 410, 542, 1, GOLD, 110);
    label(-320,420,0,CREAM, TOUCH_UI ? "Left   Previous     Right   Next     B   Back" :
                                       "Left / Right   Change skill       B   Back");
}

static void fieldLesson(const Save *p, int k) {
    int style = fieldStyleFor(k), r = rank(p, k);
    const Inscription *m = marks + k;
    const FieldStyle *art = style < 0 ? NULL : fieldStyles + style;
    int target = art ? FIELD_RANK : 1;
    const char *missing = art ? styleGear(p, style) :
                          k == ARCHERY && !p->weapon ? "You need a bow." : NULL;
    icon(51, 35, 38, I_RUSH + k, gemTint(m->id));
    label(102, 37, 1, GOLD, "%s", art ? art->name : m->name);
    label(386, 44, 0, TEAL, "%s   Rank %d", disciplines[k].name, r);
    rect(49, 85, 542, 1, GOLD, 110);
    if (r < target)
        label(54, 98, 0, GOLD, "For rank %d    %d / %d", target, training(p, k), nextRank(target - 1));
    else
        label(54, 98, 0, TEAL, "Rank %d reached", target);
    label(54, 126, 0, CREAM, "%s", disciplines[k].practice);
    bool worn = bears(p, m->id);
    label(54, 165, 0, worn ? TEAL : GOLD, "%s   /   %s", m->name,
          worn ? "Wearing" : r ? (TOUCH_UI ? "Tap Sun or Moon in Sunmarks" :
                                               "B, pick a slot, then A to wear") : "Wear from rank 1");
    if (missing)
        label(54, 194, 0, GOLD, "%s", missing);
    else
        label(54, 194, 0, TEAL, "%s", (art ? styleReady(p, style) : worn) ?
              "All set for the field" : k == EXPLORING ? "No special gear needed" : "Gear fits");
    label(54, 222, 0, CREAM, "%s", fieldTip(p, k, !missing));
    rect(49, 264, 542, 1, GOLD, 110);
    if (style == HEARTH_GUARD)
        label(54, 277, 0, GOLD, "On the road    /    %d stamina to block a light hit", guardCost(p));
    else if (art)
        label(54, 277, 0, GOLD, "On the road    /    %d mana", style == GLASS_WALKER ?
              frostCost(p) : style == LANTERN_KEEPER ? GLOW_COST : ROOT_COST);
    else
        label(54, 277, 0, GOLD, "%s", m->tip);
    char text[100];
    paragraph(art ? art->lesson : markAction(p, k, text, sizeof text), 54, 310, 532, CREAM);
    rect(49, 410, 542, 1, GOLD, 110);
    label(-320,420,0,CREAM, TOUCH_UI ? "Left   Previous    Right   Next    R2   Growth    B   Sunmarks" :
                                       "Left / Right   Lessons    R2   Growth    B   Sunmarks");
}

void marksPanel(const Game *g) {
    const Save *p = &g->p;
    int k = g->row;
    const Inscription *m = marks + k;
    const Discipline *d = disciplines + k;
    int level = rank(p, k);
    _Static_assert(I_STOVE - I_RUSH + 1 == SKILL_COUNT, "one inscription per skill");
    panel(25, 19, 590, 443);
    if (g->markGrowth) {
        growthPanel(p, k);
        return;
    }
    if (g->markLesson) {
        fieldLesson(p, k);
        return;
    }
    label(49, 35, 1, GOLD, "Sunmarks");
    label(238, 42, 0, CREAM, "Wear up to two");
    if (TOUCH_UI) touchButton(445,8,150,62,"Growth",SHOT);
    else {
        label(444, 42, 0, TEAL, "R2  Growth");
        label(50, 98, 0, GOLD, "<");
        label(576, 98, 0, GOLD, ">");
    }
    for (int i = 0; i < SKILL_COUNT; i++) {
        bool learned = rank(p, i) > 0;
        int x = 108 + 85 * i;
        Color dye = i == k ? GOLD : learned ? TEAL : 0x7895b1;
        if (i == k)
            rect(x - 36, 75, 72, 70, SELECTED, 229);
        icon(x - 33, 77, 66, I_BEZEL, dye);
        icon(x - 17, 93, 34, I_RUSH + i, dye);
        if (bears(p, marks[i].id))
            icon(x + 15, 76, 20, I_CHECK, TEAL);
        else if (!learned)
            icon(x + 14, 76, 19, I_LOCK, MUTED);
        if (TOUCH_UI) {
            touchCell(x-36,75,72,70,TOUCH_INSCRIPTION,i,0);
            touchName(marks[i].name);
            touchStatus(!learned ? "Locked" : bears(p,marks[i].id) ? "Worn" : "",i==k);
        }
    }
    label(53, 156, 1, GOLD, "%s", m->name);
    label(330, 163, 0, level ? TEAL : MUTED, "%s    Rank %d", d->name, level);
    char text[100];
    paragraph(markAction(p, k, text, sizeof text), 54, 202, 531, CREAM);
    if (TOUCH_UI) {
        for (int i=0;i<2;++i) {
            int skill=markSkill(i ? p->moonMark : p->sunMark),x=49+i*275;
            bool pick=g->markSlot==i;
            const char *slot=i ? "Moon" : "Sun",*name=skill<0 ? "Empty" : marks[skill].name;
            touchBox(x,281,265,64,10,pick ? GOLD : MUTED,255);
            touchBox(x+2,283,261,60,8,pick ? SELECTED : 0x1d3047,255);
            icon(x+12,296,34,i ? I_MOON : I_SUN,i ? TEAL : GOLD);
            label(x+56,288,0,CREAM,"%s",slot);
            label(x+56,315,0,pick ? GOLD : TEAL,"%s",name);
            if (skill>=0) icon(x+225,298,28,I_SPARK,gemTint(marks[skill].id));
            touchCell(x,281,265,64,TOUCH_SOCKET,i,pick ? 0 : DOWN);
            touchName(slot);
            touchStatus(name,pick);
        }
    } else {
        socketRow(g, 0);
        socketRow(g, 1);
    }
    int active = g->markSlot ? p->moonMark : p->sunMark;
    const char *verb = active == m->id   ? "Remove"
                       : bears(p, m->id) ? "Swap"
                       : active          ? "Replace"
                                         : "Wear";
    if (g->notice)
        label(-320, 370, 0, GOLD, "%s", g->msg);
    else if (!level)
        label(-320, 370, 0, MUTED, "Rank 1 needed. %s", d->practice);
    else
        paragraph(m->tip, 54, 360, 532, MUTED);
    rect(49, 410, 542, 1, GOLD, 110);
    label(-320, 420, 0, CREAM, TOUCH_UI ? "A   %s     X   Roll     Y   Lessons     B   Back" :
          "Up/Down  Slot   A  %s   X  Roll   Y  Lessons   B  Back",
          level ? verb : "Check");
}

// A pair of wind feathers opens at each boot and folds on the descent.
static void feather(V root, float x, float z, float t, int sign) {
    float w = sinf(PI * t);
    for (int i = 0; i < 3; i++) {
        float q = w * (1 - i * .2f);
        V tip = {root.x + sign * x * (q + .195f), root.y + q * .825f - i * .078f,
                 root.z + sign * z * (q + .195f)};
        V elbow = {root.x + sign * x * (q * .57f + .19f), root.y + q * .113f - i * .037f,
                   root.z + sign * z * (q * .57f + .19f)};
        limb(root, elbow, .007f, .056f * q, 4, 0x8fffe6);
        limb(elbow, tip, .086f * q, .003f, 4, i ? 0x82ffeb : 0xffecb5);
    }
}

void showMarks(const Game *g) {
    if (!g->gait.updraft && !g->fight.healing && !g->fight.ward)
        return;
    float x = g->p.x, z = g->p.z;
    float y = surface(g->p.area, x, z) + g->y;
    if (g->fight.ward) {
        float duration = g->fight.wardStart ? g->fight.wardStart : WARD_TICKS;
        float t = 1 - g->fight.ward / duration;
        float r = .38f + 1.78f * clamp((duration - g->fight.ward) / 7.f, 0, 1);
        float wave = .196f * sinf(t * 9);
        for (int i = 0; i < 18; i++) {
            float a = PI * (i / 9.f + t * .86f), b = a + PI * .084f;
            V left = {x + sinf(a) * r, y + .82f + wave, z + cosf(a) * r};
            V right = {x + sinf(b) * r, y + .82f + wave, z + cosf(b) * r};
            limb(left, right, .046f * (1 - t), .032f * (1 - t), 3, i % 3 ? 0x6cebe8 : 0xffecac);
        }
    }
    if (g->fight.healing) {
        float t = 1 - g->fight.healing / 38.f;
        for (int i = 0; i < 13; i++) {
            float a = 2.4f * i + 3.31f * t;
            float u = clamp(t * 1.44f - .071f * (i % 6), 0, 1);
            float k = sinf(PI * u), radius = .36f + .52f * k;
            if (k < .01f)
                continue;
            float cx = x + sinf(a) * radius, cz = z + cosf(a) * radius;
            float h = y + .15f + 1.93f * u, s = .096f * k;
            taper(cx, h - s, cz, 0, s * .68f, s, 4, 0x3bf8ad);
            taper(cx, h, cz, s * .68f, 0, s * 1.7f, 4, 0xffefaa);
        }
    }
    if (g->gait.updraft) {
        V root = {g->p.x, y + .122f, g->p.z};
        for (int s = -1; s <= 1; s += 2)
            feather(root, cosf(g->face), -sinf(g->face), 1 - g->gait.updraft / 27.f, s);
    }
}
