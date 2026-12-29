#include "fieldcraft.h"

const FieldStyle fieldStyles[] = {
    [HEARTH_GUARD] = {"Hearthguard", DEFENSE,
        "Hold L1 early. You take some damage. If your guard holds, X counters with your sword."},
    [GLASS_WALKER] = {"Glasswalker", BLADES,
        "L1 + A to chill a foe. Roll with B through its blow. As you land, X cuts or B rolls free."},
    [LANTERN_KEEPER] = {"Lantern Keeper", SORCERY,
        "L1 + Y for Glow. Hold L1 in the light. Turn one early block into a perfect guard."},
    [GREENWRIGHT] = {"Greenwright", CRAFT,
        "Hold L1 and click a stick. Let go of L1. Stay inside the roots to stop one blow."},
};

int fieldStyleFor(int skill) {
    for (int i = 0; i < FIELD_STYLES; i++)
        if (fieldStyles[i].skill == skill)
            return i;
    return -1;
}

// Return a single next step. Re-evaluate when the player changes hands,
// fitting, coat, school or mark. Nothing here belongs in a save.
const char *styleGear(const Save *p, int style) {
    switch (style) {
    case HEARTH_GUARD:
        return p->weapon == MAUL || (p->weapon == SWORD &&
               (swordGrip(p) == HEAVY_GRIP || ovenRing(p, SWORD))) ? NULL :
               "Try a maul or Bell guard.";
    case GLASS_WALKER:
        if (!knowsFrost(p))
            return "Learn Frost first.";
        if (p->weapon != SWORD)
            return "Take up your sword.";
        return swordGrip(p) == QUICK_GRIP || p->outfit == FEATHER_MAIL ? NULL :
               "Try Reed grip or Feather mail.";
    case LANTERN_KEEPER:
        if (!(p->deep & KNOWS_GLOW))
            return "Learn Glow first.";
        if (!(p->school & PAN_LESSON))
            return "Ask Tuck about the pans.";
        return p->weapon == STAFF ? NULL : "Take up your staff.";
    case GREENWRIGHT:
        if (!(p->school & BED_LESSON))
            return "Learn Growing first.";
        return p->school & ROOT_REACH ? "Try the shelter at Osier." : NULL;
    default:
        return "Choose a lesson.";
    }
}

bool styleReady(const Save *p, int style) {
    if ((unsigned)style >= FIELD_STYLES)
        return false;
    int skill = fieldStyles[style].skill;
    return bears(p, marks[skill].id) && rank(p, skill) >= FIELD_RANK && !styleGear(p, style);
}

bool fieldContact(const Game *g, int n) {
    return n != CAPTAIN && (n < BOLT || n > VESPER) && !g->parade.active && !g->p.riding &&
           hostile(g, n) && !behindLine(g, n) && !decoy(n);
}

bool keepLight(const Game *g) {
    return g->fight.lampGuard && g->magic.beacon && g->fight.glow && !g->y &&
           dist(g->p.x - g->magic.bx, g->p.z - g->magic.bz) <= LIGHT_POOL &&
           styleReady(&g->p, LANTERN_KEEPER);
}

bool keepRoots(const Game *g) {
    return g->fight.rootGuard && g->magic.roots && g->magic.shelter && !g->y &&
           dist(g->p.x - g->magic.x, g->p.z - g->magic.z) <= ROOT_CIRCLE &&
           styleReady(&g->p, GREENWRIGHT);
}
