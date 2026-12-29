#include "fieldcraft.h"
#include "fieldmagic.h"
#include "roster.h"

// All durations count live play ticks. Windows on old mechanisms close
// when we leave. Their rewards, if claimed, live entirely in the save.
// No spell is a floor required to get off an island or out of a room.
bool nearRune(const Game *g, int site, float radius) {
    const Site *s = sites + site;
    return g->p.area == s->area && dist(g->p.x - s->x, g->p.z - s->z) < radius;
}
void tickMagic(Game *g) {
    Casts *c = &g->magic;
    if (c->shaft)
        --c->shaft;
    if (c->shaftDelay)
        --c->shaftDelay;
    if (c->cooldown)
        --c->cooldown;
    if (c->roots)
        --c->roots;
    if (c->sap)
        --c->sap;
    if (c->spark)
        --c->spark;
    if (c->ice)
        --c->ice;
    if (c->shelter)
        --c->shelter;
    if (c->beacon && !--c->beacon)
        g->fight.lampGuard = false;
    if (!c->roots || !c->shelter)
        g->fight.rootGuard = false;
    if (c->vent > 0 && --c->vent == 60 && !(g->p.school & VALVE_GLASS))
        note(g, "One second left   /   A   Reach in");
}
// Both orders work. Light trapped in the ice holds the safety catch
// for the rest of this visit, even after the beacon has faded.
static bool catchLight(Game *g) {
    Casts *c = &g->magic;
    if (c->vent <= 0 || !beaconNear(c, STEAM_VALVE) || !nearRune(g, STEAM_VALVE, 4.5f))
        return false;
    c->vent = VENT_LIT;
    g->sound = TRUE_NOTE;
    note(g, "Light in the ice   /   Take your time");
    return true;
}

void fieldMagic(Game *g, int hand) {
    Save *p = &g->p;
    Casts *c = &g->magic;
    unsigned k = p->school;
    if (!handLearned(k, hand))
        return;
    if (!c->spark)
        stillRim(g, hand);
    if (hand == ICE_HAND) {
        c->ice = 38;
        if (canCool(g) && c->vent != VENT_LIT) {
            c->vent = VENT_TIME + (k & LONG_FROST ? 120 : 0);
            if (!catchLight(g))
                note(g, "Iron cool   /   A   Reach in");
        }
    } else if (hand == BRIGHT_HAND) {
        c->bx = p->x;
        g->fight.lampGuard = false; // A new pool cannot inherit a reflection.
        c->bz = p->z;
        c->beacon = k & BRIEF_GLOW ? 150 : 540;
        if (catchLight(g))
            return;
        if (canReflect(g))
            note(g, "L1 + A   Freeze the light");
        else if (nearRune(g, LAMP_STEPS, 5) && !(k & SAW_FOOTING))
            note(g, "Footprints!   /   A   Read");
        else if (nearRune(g, APPLE_PIP, 4) && (k & FOUND_PIP) && !(k & APPLE_TREE))
            note(g, "Now hold L1 and click a stick");
    } else if (nearRune(g, WILLOW_BANK, 3.6f) && (k & OPEN_RUNS) == OPEN_RUNS &&
               !(k & WILLOW_ROOTS)) {
        c->sap = 54;
        p->school |= WILLOW_ROOTS;
        g->save = 1;
        g->sound = TRUE_NOTE;
        note(g, "The first willow   /   Tell Cress");
    } else if (nearRune(g, APPLE_PIP, 3.4f) && (k & FOUND_PIP) && !(k & APPLE_TREE)) {
        if ((k & PAN_LESSON) && beaconNear(c, APPLE_PIP)) {
            c->sap = 54;
            p->school |= APPLE_TREE;
            g->save = 1;
            g->sound = TRUE_NOTE;
            note(g, "An apple tree!   /   Remember this spot");
        } else
            note(g, "It wants Glow from Tuck's mirrors");
    }
}
// The player may plant a defensive screen anywhere. The long form
// needs a creature or soil it can actually reach.
static bool rootTarget(const Game *g, int n, float reach) {
    const Enemy *e = g->enemy + n;
    return canChill(g, n) && !is(encounters[n].kind, LEADER) &&
           dist(e->x - g->p.x, e->z - g->p.z) <= reach &&
           clear(g->p.area, g->p.x, g->p.z, e->x, e->z);
}
static int catchRoots(Game *g, float reach, int time) {
    int count = 0;
    for (FoeList local = foesIn(g->p.area); local.at != local.end; ++local.at) {
        int n = *local.at;
        Enemy *e = g->enemy + n;
        if (!rootTarget(g, n, reach))
            continue;
        // Don't shorten a longer parry or break the warning on a wave.
        if (e->stun < time)
            e->stun = time;
        e->wind = e->drive = 0;
        e->state = RECOVER;
        e->flash = 6;
        impact(g, e->x, e->z, .4f, 0x94e872, 2);
        count++;
    }
    return count;
}
void castGrowing(Game *g) {
    Save *p = &g->p;
    Casts *c = &g->magic;
    if (!(p->school & BED_LESSON))
        return;
    if (p->riding || g->y || g->parade.active || rowing(g) || p->area == TRAINING ||
        p->area == MERIDIAN || g->attack || g->cool || g->dodge || g->gait.gliding ||
        g->gait.over) {
        note(g, "Stand on the ground to grow roots");
        return;
    }
    if (c->roots) {
        note(g, "Let the roots rest");
        return;
    }
    unsigned k = p->school;
    bool longArm = k & ROOT_REACH;
    bool bed = nearRune(g, WILLOW_BANK, 3.6f) && !(k & WILLOW_ROOTS);
    bool apple = nearRune(g, APPLE_PIP, 3.4f) && !(k & APPLE_TREE);
    if (bed && (k & OPEN_RUNS) != OPEN_RUNS) {
        note(g, "The water runs backwards   /   Try the table");
        return;
    }
    if (apple && !(k & FOUND_PIP)) {
        note(g, "Find the pip with A first");
        return;
    }
    if (apple && (!(k & PAN_LESSON) || !beaconNear(c, APPLE_PIP))) {
        note(g,
             k & PAN_LESSON ? "The pip wants Glow here first" : "Try Tuck's mirrors in Hushwater");
        return;
    }
    if (longArm && !apple && !bed && !rimTarget(g, GREEN_HAND)) {
        FoeList local = foesIn(p->area);
        while (local.at != local.end && !rootTarget(g, *local.at, 6.4f))
            ++local.at;
        if (local.at == local.end) {
            note(g, "Nothing in reach   /   Move closer");
            return;
        }
    }
    if (g->mana < ROOT_COST) {
        note(g, "Growing needs 18 mana");
        return;
    }
    g->mana -= ROOT_COST;
    c->x = p->x;
    c->z = p->z;
    c->roots = ROOT_TIME;
    g->fight.rootGuard = styleReady(p, GREENWRIGHT);
    if (!longArm)
        c->shelter = WARD_TIME;
    g->sound = RUSTLE;
    if (catchRoots(g, longArm ? 6.4f : 3.4f, longArm ? 87 : 48))
        g->fight.conflict = 180;
    note(g, longArm ? "Reach   /   Roots out to six paces" :
            g->fight.rootGuard ? "Stay in the roots   /   One safe hit" : "Shelter   /   Half the next blow");
    fieldMagic(g, GREEN_HAND);
}
// Only real contacts charge a setting. Do not let drills, dodges,
// ripostes against decoys or a broken guard count as a successful block.
void guardMagic(Game *g, int n) {
    Casts *c = &g->magic;
    int hand = cuffHand(g->p.school);
    if (hand < 0 || c->cooldown || n == CAPTAIN || n == VESPER || g->parade.active || !g->shield)
        return;
    if (hand == ICE_HAND && !canChill(g, n))
        return;
    c->cooldown = CUFF_DELAY;
    c->spark = 43;
    if (hand == ICE_HAND) {
        Enemy *e = g->enemy + n;
        if (e->chill < 150) {
            // A new chill from the cuff can't revive a spent Frost fan.
            g->fight.iceReady &= ~foe(n);
            e->chill = 150;
        }
        fieldMagic(g, hand);
    } else if (hand == BRIGHT_HAND) {
        if (g->fight.glow < 180)
            g->fight.glow = 180;
        fieldMagic(g, hand);
    } else {
        c->shelter = WARD_TIME;
    }
}
