#include "fieldcraft.h"
#include "level.h"
#include "interface.h"

// The hands, the pack and the portrait all point into the same roll.
// Keep headings in one place and leave the bottom two lines to the pad.
static void mast(const Game *g) {
    static const char *const tabs[] = {"Traveler", "Gear", "Mastery", "Magic", "Honors"};
    static const int pictures[] = {I_HEART, I_PACK, I_HAMMER, I_SPARK, I_CROWN};
    _Static_assert(COUNT(tabs) == PORTRAIT_TABS && COUNT(pictures) == PORTRAIT_TABS, "Name each leaf");
    panel(10, 9, 620, 46);
    for (int j = 0; j < PORTRAIT_TABS; ++j) {
        bool here = g->portrait.tab == j;
        int x = 17 + 122 * j;
        if (here) {
            rect(x, 15, 118, 32, SELECTED, 254);
            rect(x, 47, 118, 3, GOLD, 255);
        }
        icon(x + 5, 21, 21, pictures[j], here ? GOLD : TEAL);
        label(x + 30, 20, 0, here ? CREAM : MUTED, "%s", tabs[j]);
    }
    panel(251, 63, 379, 336);
    panel(10, 406, 620, 67);
}

static void seam(int y) {
    rect(269, y, 341, 1, GOLD, 140);
}

static void partners(const Save *p, int row) {
    int n = sittingCount(p);
    int k = sittingWith(p, row);
    char name[7] = {0};
    if (k == SITTING_HARE || k == SITTING_DRAKE)
        nameText(petName(p, k == SITTING_HARE ? HARE : BELLWING), name);
    const char *who = *name ? name : k == SITTING_DOG   ? "Sasha"
                                   : k == SITTING_BIRD  ? "Stellum"
                                   : k == SITTING_HARE  ? "Reed"
                                   : k == SITTING_DRAKE ? "Cinder"
                                                       : "On my own";
    label(269, 329, 0, TEAL, "%s", n ? "Along for the walk" : "On the road");
    label(269, 358, 0, CREAM, "%s", who);
    if (n > 1)
        label(482, 358, 0, GOLD, "Up / Down  %d/%d", row + 1, n);
    else
        label(459, 358, 0, MUTED, "%s", TOUCH_UI ? "Book / Friends" : "Select   Friends");
}

static void myCoat(const Game *g, const Save *p) {
    char name[NAME_LETTERS + 1];
    travelerName(p, name);
    label(269, 77, 1, GOLD, "%s", *name ? name : "My traveler");
    label(269, 118, 0, TEAL, "%s", distinction(p) ? watchTitle(p, distinction(p)) :
          *rankName(p) ? rankName(p) : "Traveler of Avarra");
    seam(151);
    label(269, 165, 0, CREAM, "Level %d", travelerLevel(p));
    label(455, 165, 0, CREAM, "%d XP", p->xp);
    icon(269, 199, 22, I_HEART, RUST);
    label(300, 197, 0, CREAM, "%d / 100", p->hp);
    icon(455, 199, 22, I_COIN, GOLD);
    label(487, 197, 0, CREAM, "%d", p->gold);
    seam(232);
    icon(269, 247, 22, I_CROWN, GOLD);
    label(300, 246, 0, CREAM, "%s", outfits[outfitRow(p->outfit)].name);
    icon(269, 279, 22, I_PACK, GOLD);
    label(300, 278, 0, CREAM, "%s", p->weapon ? gearName(p, p->weapon) : "Empty hands");
    seam(314);
    partners(p, g->portrait.row);
}

static void tools(const Game *g, const Save *p) {
    const Portrait *q = &g->portrait;
    const Save *now = &g->p;
    int id = p->weapon;
    if (!id) {
        label(269, 88, 1, GOLD, "Empty hands");
        paragraph("Talla has a sword, a bow and a staff waiting at her forge in Brindlewick.", 269, 160, 341, CREAM);
        paragraph("You can take all three for free. Come back here to try them on.", 269, 270, 341, TEAL);
        return;
    }
    bool other = holds(p, id), change = p != now && !q->spare;
    label(269, 78, 1, GOLD, "%s", gearName(p, id));
    label(269, 118, 0, TEAL, "%s", q->spare ? "In the spare roll" : change ? "Trying on" : "In hand");
    label(500, 118, 0, CREAM, "%d of %d", q->row + 1, weaponCount(p));
    seam(151);
    if (p != now)
        label(408, 164, 0, MUTED, "Now");
    label(512, 164, 0, TEAL, "%s", q->spare ? "Spare" : change ? "Try" : "Now");
    label(269, 194, 0, CREAM, "Base hit");
    label(269, 223, 0, CREAM, "Reach");
    for (int i = p == now; i < 2; ++i) {
        const Save *v = i ? p : now;
        int x = i ? 512 : 408;
        label(x, 194, 0, i ? GOLD : CREAM, "%d", armDamage(v, v->weapon));
        label(x, 223, 0, i ? GOLD : CREAM, "%.1f m", weaponReach(v, v->weapon));
    }
    seam(257);
    if (q->confirm) {
        label(269, 276, 0, GOLD, "Put away %s?", gearName(now, now->weapon));
        label(269, 310, 0, CREAM, "You keep both weapons.");
        label(269, 345, 0, TEAL, "Switch back here for free.");
        return;
    }
    if (other) {
        paragraph(armTrails[armOf(id)].trick, 269, 269, 341, CREAM);
    } else if (id == SWORD) {
        int fit = swordGrip(p);
        label(269, 270, 0, GOLD, "%s", gripName(fit));
        label(269, 299, 0, CREAM, "Swing again in %.2f s", weaponDelay(p, id) * DT);
        label(269, 328, 0, CREAM, "Perfect guard   %.2f s", guardWindow(p, !g->opt.mode) * DT);
    } else if (id == BOW) {
        int limb = bowLimb(p);
        label(269, 270, 0, GOLD, "%s limbs   /   %s", limbName(limb), fireflyBow(p) ? "Firefly" : "No binding");
        label(269, 299, 0, CREAM, TOUCH_UI ? "Full draw   %.2f s" : "L1 + R2   Draw for %.2f s", (NOCKED + pullTime(limb)) * DT);
        label(269, 328, 0, CREAM, "Full reach   %.0f m", weapon(id)->reach + stringExtra(limb));
    } else {
        paragraph(id == STAFF ? "Tap R1 to cast a spark. It uses mana, which comes back as you travel."
                              : "Hold X for a slam. Release as the mallet rings for a clear note.",
                  269, 269, 341, CREAM);
    }
    if (!q->spare && ownsArm(p, armOf(id)))
        label(269, 363, 0, TEAL, "Left / Right   %s", pairName(p, id));
}

static void hitBreakdown(const Save *p) {
    int id = p->weapon, level = travelerLevel(p);
    label(269, 79, 1, GOLD, "%s", id ? gearName(p, id) : "First steps");
    if (p->xp == MAX_XP)
        label(269, 121, 0, TEAL, "%d XP   /   Full", MAX_XP);
    else if (level == 1 + MAX_XP / XP_PER_LEVEL)
        label(269, 121, 0, TEAL, "Last level   /   %d XP left", MAX_XP - p->xp);
    else
        label(269, 121, 0, TEAL, "%d XP to level %d", XP_PER_LEVEL - p->xp % XP_PER_LEVEL, level + 1);
    seam(153);
    if (!id) {
        label(269, 167, 0, CREAM, "Level %d", level);
        label(269, 198, 0, GOLD, "From XP    +%d to each hit", experienceBonus(p));
        paragraph("You grow by helping people, too. Visit Talla in Brindlewick to pick up your first kit.",
                  269, 245, 341, CREAM);
        return;
    }
    int skill = discipline(id);
    label(269, 163, 0, CREAM, "Weapon");
    label(536, 163, 0, CREAM, "%d", weapon(id)->damage);
    label(269, 193, 0, CREAM, "Level %d", level);
    label(536, 193, 0, TEAL, "+%d", experienceBonus(p));
    label(269, 223, 0, CREAM, "%s   /   Rank %d", disciplines[skill].name, rank(p, skill));
    label(536, 223, 0, TEAL, "+%d", mastery(p, id));
    label(269, 253, 0, CREAM, "Other gear");
    label(536, 253, 0, TEAL, "%+d", kitBonus(p, id));
    seam(285);
    label(269, 294, 0, GOLD, "Base hit");
    label(536, 294, 0, GOLD, "%d", armDamage(p, id));
    int goal = nextRank(rank(p, skill));
    label(269, 332, 0, MUTED, "Last XP hit bonus at level %d.", LAST_POWER_LEVEL);
    if (goal)
        label(269, 360, 0, CREAM, "%s   %d / %d to next rank", disciplines[skill].name, training(p, skill), goal);
    else
        label(269, 360, 0, CREAM, "%s at top rank.", disciplines[skill].name);
}

static void tryStyle(const Save *p, int style) {
    const FieldStyle *lesson = fieldStyles + style;
    int skill = lesson->skill;
    const Inscription *mark = marks + skill;
    const char *gear = styleGear(p, style);
    bool worn = bears(p, mark->id);
    int r = rank(p, skill);
    label(269, 79, 1, GOLD, "%s", lesson->name);
    label(269, 121, 0, TEAL, "%s   /   Rank %d", disciplines[skill].name, r);
    seam(153);
    // The first missing step in each column. Never pretend an unlocked
    // mark is on the traveler, or apply a fitting while looking at it.
    if (r < FIELD_RANK)
        label(269, 164, 0, CREAM, "Reach rank %d    %d / %d", FIELD_RANK, training(p, skill), nextRank(FIELD_RANK - 1));
    else
        label(269, 164, 0, TEAL, "Rank %d reached", FIELD_RANK);
    if (worn)
        label(269, 193, 0, TEAL, "Wearing   %s", mark->name);
    else
        label(269, 193, 0, CREAM, "Select / Skills / %s", mark->name);
    label(269, 222, 0, gear ? CREAM : TEAL, "%s", gear ? gear : styleReady(p, style) ? "Ready to use" : "Kit ready");
    seam(254);
    paragraph(lesson->lesson, 269, 266, 341, CREAM);
}

static void trainingCard(const Portrait *q, const Save *p) {
    const int k = q->row;
    const Discipline *d = &disciplines[k];
    const Inscription *m = &marks[k];
    int r = rank(p, k), goal = nextRank(r);
    label(269, 78, 1, GOLD, "%s", d->name);
    label(269, 119, 0, TEAL, "Rank %d", r);
    if (goal)
        label(444, 119, 0, CREAM, "%d / %d", training(p, k), goal);
    else
        label(444, 119, 0, CREAM, "Full rank");
    seam(151);
    if (!q->detail) {
        label(269, 167, 0, GOLD, "%s", goal ? "Practice" : "How you earned it");
        paragraph(d->practice, 269, 196, 341, CREAM);
        label(269, 251, 0, TEAL, "%s", r ? "What it adds" : "At the first rank");
        paragraph(d->effect, 269, 280, 341, CREAM);
        label(269, 351, 0, GOLD, "%s   /   %s", m->name, bears(p, m->id) ? "Ready" : r ? "Earned" : "Rank 1");
    } else {
        label(269, 166, 0, GOLD, "%s", m->name);
        char text[100];
        paragraph(markAction(p, k, text, sizeof text), 269, 199, 341, CREAM);
        paragraph(!r ? "Earn rank one to wear this mark." : bears(p, m->id) ? m->tip :
                  "Select, then Skills. Press A to choose a Sunmark.", 269, 298, 341, TEAL);
    }
}

static void magicCard(const Portrait *q, const Save *p) {
    static const char *const hand[] = {"Frost", "Glow", "Growing"};
    static const char *const pad[] = {"L1 + A", "L1 + Y", "L1 + click a stick"};
    static const char *const learn[] = {
        "Ask Joss in Bellbough about his boat. Try the rain tub beside him.",
        "Find Tuck beside the pan shelf in Hushwater. Lend him a quiet hand.",
        "Find Cress under the green arch by Osier. Help a seedling reach the cloud."};
    static const char *const ways[][2] = {
        {"Cool a wider patch. Try a heavy blow on a chilled shield.",
         "Get close. Cold seal keeps the chill for longer."},
        {"Leave a pool of light behind you for nine seconds.",
         "A shorter burst keeps foes dazzled for longer."},
        {"Catch nearby foes. The leaves soften the next hit.",
         "Roots reach farther and hold for longer. You lose the shelter."}};
    static const char *const trick[] = {
        "At a hot pipe, try freezing the light left by Glow.",
        "Light the pip by the honeycomb. Try Growing before the light goes out.",
        "Find the pip near the honeycomb. Try Growing in a pool of Glow."};
    int k = q->row;
    bool trained = handLearned(p->school, k);
    bool known = trained || (k == ICE_HAND && knowsFrost(p)) || (k == BRIGHT_HAND && (p->deep & KNOWS_GLOW));
    bool nursery = p->school & MET_CRESS;
    label(269, 78, 1, GOLD, "%s", hand[k]);
    label(269, 120, 0, TEAL, "%s", known ? pad[k] : "A lesson to try");
    seam(151);
    if (trained) {
        label(269, 165, 0, GOLD, "%s", rollText(p, 11 + k));
        paragraph(q->detail ? trick[k] : ways[k][!!(p->school & (LONG_FROST << k))], 269, 197, 341, CREAM);
    } else {
        const char *tip = learn[k];
        if (known)
            tip = k == ICE_HAND ? "Frost slows a foe. Face the one you want and stand still."
                                : "Glow can dazzle a foe. Look for places where a light might help.";
        else if (k == GREEN_HAND && !schoolOpen(p))
            tip = !(p->deep & KNOWS_GLOW) ? "Begin with Glow. Someone who knows how to coax a light can help a seedling too."
                                          : "Listen for the bell at Osier. A gardener works by the water.";
        paragraph(tip, 269, 169, 341, CREAM);
    }
    seam(284);
    if (!trained) {
        const char *next = !known ? "Come back here after the lesson to see how to use it."
                            : !nursery ? "The next lesson begins with Cress at Osier."
                            : k == ICE_HAND ? "Try the narrow channel beside the tub in Bellbough."
                                            : "Try the pans south of Tuck in Hushwater.";
        paragraph(next, 269, 302, 341, TEAL);
    } else if (q->detail) {
        paragraph("To change the trick, open Skills. Press L2 for magic, then X.", 269, 302, 341, TEAL);
    } else if (p->school & HAS_CUFF) {
        label(269, 302, 0, GOLD, "%s", rollText(p, 9));
        paragraph(cuffHand(p->school) == k ? "Catch a blow to set it off." : "Change at the nursery bench.",
                  269, 338, 341, CREAM);
    } else
        paragraph("Hold L1 first. Let go to talk or pick things up.", 269, 305, 341, TEAL);
}

static void honors(const Portrait *q, const Save *p) {
    static const char *const what[] = {"Stories finished", "Nightwardens", "Tunes heard", "Fish found", "Recipes"};
    static const int images[] = {I_BOOK, I_MOON, I_BELL, I_FISH, I_TEA};
    static const char *const why[] = {
        "Keep your place in the journal. R2 on Pause brings back the way.",
        "Look for the lamp outside Owlhold. Your rank follows the work you finish.",
        "Some tunes come home with you. Listen in a new place.",
        "Even the smallest fish counts here. Try casting from a different bank.",
        "Different kitchens have their own specialties. Talk to a cook."};
    int values[] = {pageCount(finishedStories(p)), wardenRank(p), tunesHeard(p), fishKnown(p), dishesKnown(p)};
    for (int i = 0; i < COUNT(what); ++i) {
        int y = 86 + i * 39;
        if (q->row == i)
            rect(263, y - 4, 355, 32, SELECTED, 255);
        icon(269, y, 22, images[i], q->row == i ? GOLD : MUTED);
        label(300, y, 0, CREAM, "%s", what[i]);
        if (i == 1) {
            const char *s = *rankName(p) ? rankName(p) : "-";
            label(605 - textWidth(s, 0), y, 0, TEAL, "%s", s);
        } else
            label(554, y, 0, TEAL, "%d", values[i]);
    }
    seam(286);
    paragraph(q->detail ? why[q->row] : "A few things you bring home, no matter how far you go.", 269, 303, 341, CREAM);
}

void showPortrait(const Game *g) {
    const Portrait *q = &g->portrait;
    Save spare;
    const Save *p = portraitKit(g, &spare);
    mast(g);
    const char *action = NULL;
    switch (q->tab) {
    case PORTRAIT_SELF:
        myCoat(g, p);
        action = q->detail ? "A   Step back" : "A   Look closer";
        break;
    case PORTRAIT_GEAR:
        if (q->study) {
            if (q->study == 1)
                hitBreakdown(p);
            else
                tryStyle(p, q->study - 2);
            label(29, TOUCH_UI ? 388 : 414, 0, TEAL, "%s", q->spare ? "Spare roll" : p == &g->p ? "In hand" : "Trying on");
            label(265, TOUCH_UI ? 388 : 414, 0, GOLD, "Hit and styles    %d / %d", q->study, FIELD_STYLES + 1);
            label(-320, 441, 0, MUTED, "Up / Down   Read      Right stick   Turn      B   Back");
            return;
        }
        tools(g, p);
        if (q->confirm)
            action = "A   Equip     B   Cancel";
        else if (q->spare)
            action = "Only a preview";
        else if (p != &g->p) {
            action = gearTrouble(g);
            if (!action)
                action = "Up / Down   Try     A   Choose";
        } else
            action = p->weapon ? "Up / Down   Try another" : "B   Return to Pause";
        break;
    case PORTRAIT_SKILLS:
        trainingCard(q, p);
        action = q->spare ? "Y   Return to your lessons" :
                 q->detail ? "A  Back     L2  Lessons" : "Up / Down   A  Mark   L2  Lessons";
        break;
    case PORTRAIT_MAGIC:
        magicCard(q, p);
        action = !handLearned(p->school, q->row) ? "Up / Down   School" :
                  q->detail ? "A   Back to lesson" : "Up / Down   School    A   A hint";
        break;
    case PORTRAIT_ROAD:
        honors(q, p);
        action = q->detail ? "A   Back" : "Up / Down   Pick    A   Read";
        break;
    }
    if (TOUCH_UI && !q->confirm) {
        label(-320,388,0,GOLD,"%s",action);
        if (g->p.spare) label(-320,414,0,TEAL,q->spare ? "Y   Close spare" : "Y   See spare");
        label(-320,441,0,MUTED,q->tab == PORTRAIT_GEAR ?
              "L2   Hit and styles    X   Spare roll    B   Back" : "X   Spare roll    B   Back");
        return;
    }
    if (!q->confirm) {
        if (g->p.spare) {
            label(29, 414, 0, q->spare ? GOLD : TEAL, "%s", q->spare ? "Y   Close spare" : "Y   See spare");
            if (q->spare)
                rect(17, 410, 3, 26, GOLD, 255);
        }
        label(-320, 441, 0, MUTED, "%s", q->tab == PORTRAIT_GEAR ?
              "L1 / R1  Page    L2  Hit and styles    X  Spare roll    B  Back" :
              "L1 / R1  Page    Right stick  Turn    X  Spare roll    B  Back");
    }
    label(g->p.spare && !q->confirm ? -405 : -320, q->confirm ? 426 : 414, 0, GOLD, "%s", action);
}
