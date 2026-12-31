#include <stdio.h>
#include "level.h"
#include "interface.h"
#include "rig.h"
#if defined(__APPLE__)
#include "DFPanels.h"
#endif

void demonstration(const Game *g) {
    yaw = 0;
    day = 1;
    pitch = .073f;
    eye = (V){0, 1.649f, -4.55f};
    if (g->lesson.form == SUNFALL || g->lesson.form == SLIPCUT || g->lesson.form == SWING_BELL ||
        g->lesson.form == GREAT_TOLL) {
        eye.z = -5.247f;
        eye.y = 1.969f;
    }
    bool maul = g->lesson.form == GREAT_TOLL || g->lesson.form == SWING_BELL;
    if (maul) {
        pitch = .172f;
        eye.z = -5.464f;
    }
    if (g->lesson.form == SUNWHEEL) {
        eye = (V){0, 3.756f, -4.816f};
        pitch = .559f;
    }
    if (g->lesson.form == KESTREL) {
        eye = (V){0, 2.31f, -5.831f};
        pitch = .178f;
    }
    trainingGround(true);
    trainingMotion(g);
    Game actor = *g;
#if defined(__APPLE__)
    // Discrete face frames, including blinks, stop with the timeline.
    actor.poseTime = (int)renderPose(g);
#endif
    int f = g->lesson.form;
    RenderAge age = renderLesson(g);
    bool parry = f == FORMS;
    if (parry)
        f = SWEEP_OUT;
    int id = formWeapon(f);
    actor.p.weapon = id;
    actor.p.riding = 0;
    actor.p.yaw = PI -
                  (f == SUNSTRING ? 1.56f
                   : maul         ? .736f
                   : f == MEND    ? .397f
                                  : 1.02f) +
                  g->spin;
    actor.walk = actor.stride = actor.y = actor.vy = 0;
    actor.dodge = 0;
    actor.gait = (Locomotion){0};
    actor.shield = parry;
    actor.attackId = id;
    actor.fight = (Fight){.action.form = f, .brace = parry ? BRACE_TICKS : 0};
    if (f == STARWEAVE) {
        StarPath *path = &actor.fight.action.stars;
        // Three teaching targets are placed around the wrist's bearing.
        static const V pins[LINKS] = {
            {0, 1.111f, 2.156f}, {.59f, 1.849f, 1.884f}, {.665f, 2.273f, .709f}};
        for (int i = 0; i < LINKS; i++) {
            float s = sinf(actor.p.yaw), c = cosf(actor.p.yaw);
            V t = pins[i];
            RayEnd pt = {t.z * s + t.x * c, t.y, t.z * c - t.x * s};
            bool lit = age >= WEAVE_CAST + i * LINK_BEATS;
            path->end[i] = pt;
            if (lit)
                ++path->count;
            taper(pt.x, pt.y - .116f, pt.z, 0, .09f, .116f, 4, lit ? 0xffc14a : 0x826b92);
            taper(pt.x, pt.y, pt.z, .09f, 0, .116f, 4, lit ? 0xfffacc : 0xcab3d1);
        }
    }
    if (f == SUNSTRING)
        actor.fight.action.tension = (int)clamp(age - NOCKED, 0, STRING_POWER);
    actor.fight.action.clearNote = f == GREAT_TOLL && age >= NOTE_OPEN;
    actor.attack = parry ? 0 : (int)fmaxf(0, forms[f].duration - (int)age);
    V feet = {0, .025f, 0};
    if (f == KESTREL) {
        Dive d = {1, .47f, true};
        actor.fight.action.dive = d;
        actor.y = diveHeight(d, age);
        actor.vy = age >= DIVE_LAND ? 0 : (actor.y - diveHeight(d, age - 1)) / DT;
        actor.gait.landing = age < DIVE_LAND ? 0 : (int)fmaxf(0, 12 + DIVE_LAND - age);
        float z = diveReach(age) - 1.11f;
        feet = (V){z * sinf(actor.p.yaw), actor.y + .025f, z * cosf(actor.p.yaw)};
    }
    traveler(&actor, feet, actor.p.yaw);
    if (f == KESTREL)
        divePlume(TRAINING, feet, actor.p.yaw, age, true);
    if (f == SWING_BELL)
        halfSwing(TRAINING, (V){0, .025f, 0}, actor.p.yaw, age);
    if (f == GREAT_TOLL)
        bellWave(TRAINING, (Point){1.566f * sinf(actor.p.yaw), 1.566f * cosf(actor.p.yaw)}, age,
                 true);
    if (f == FROST_FAN)
        frostFan(TRAINING, (V){0, .025f, 0}, actor.p.yaw, age);
    if (f == MEND && age >= forms[f].contact) {
        actor.p.x = actor.p.z = 0;
        actor.p.area = TRAINING;
        actor.fight.healing = (int)fmaxf(0, 38 + forms[f].contact - age);
        showMarks(&actor);
    }
    if ((id == BOW || id == STAFF) && f != MEND && f != STARWEAVE && f != FROST_FAN && f != GLOW_RING && f != LULL_SONG && age >= forms[f].contact) {
        const Weapon *w = weapon(id);
        float flight = (age - forms[f].contact) * (id == BOW ? 32.f : 21.f) * DT;
        float range = w->release + flight;
        float dx = sinf(actor.p.yaw), dz = cosf(actor.p.yaw);
        if (range <= w->reach && dz * range > eye.z + 1)
            projectile(NULL, .025f,
                       &(Missile){.x = dx * range,
                                  .z = dz * range,
                                  .dx = dx,
                                  .dz = dz,
                                  .weapon = id,
                                  .charged = f == SUNSTRING,
                                  .owner = -1,
                                  .left = w->reach - range,
                                  .rise = (w->height - 1.23f) * clamp(1 - flight / 3, 0, 1)});
    }
    stats.actors = 1;
}

static const char *lessonPrompt(int f) {
    static const char *const prompt[] = {
        "Equip Sunsteel. Press X to sweep across your path.",
        "Press X again as the first swing ends, or hold X.",
        "Chain three swings to stun a small foe.",
        "Time L1 just before a hit. Then tap X to counter.",
        "Face your target. Press R2 or use X with the bow.",
        "Use R1 or press X with the staff. Mana refills over time.",
        "Wear Slipcut. Dodge, then press X with Sunsteel.",
        "Wear Hearthfire. Hold L1 and tap R1 to heal.",
        "Forge a maul with Talla. Tap X for a wide swing.",
        "Hold X. Release on the blue mark for a stronger wave.",
        "Hold L1 + R2. Let go of R2 to fire. B dodges away.",
        "Blades 2. Hold L1 and tap X with Sunsteel to turn.",
        "Magic 2. Staff in hand, hold L1 and tap X to link foes.",
        "Sunsteel. Jump and tap X at the top for extra power.",
        "Joss's Frost. Hold L1 and tap A to slow a foe. Strike!",
        "Tuck's Glow. Hold L1 and tap Y. Shadows turn solid.",
        "Dot's song. Tire a foe, then hold L1 and tap A for sleep.",
        "Hold L1 to guard. Watch your stamina."};
    _Static_assert(COUNT(prompt) == FORMS + 1, "each move has a prompt");
    return prompt[f];
}

bool proofArmory(void) {
    bool ok = true;
    for (int i = 0; i <= FORMS; ++i) {
        int width = textWidth(lessonPrompt(i), 0);
        if (width > 574) {
            fprintf(stderr, "Move %d needs %d pixels in a 574 pixel panel\n", i, width);
            ok = false;
        }
    }
    for (int i = 0; i < noutfits; ++i) {
        const Outfit *o = outfits + i;
        if (textWidth(o->source, 0) > 321 || textWidth(o->name, 0) > 190 ||
            proofParagraph(o->benefit, 284, 333, 321, CREAM) > 408) {
            fprintf(stderr, "Check the name, source and three lines for %s\n", o->name);
            ok = false;
        }
    }
    if (ok)
        printf("PASS %d move instructions and %d outfit cards\n", FORMS + 1, noutfits);
    return ok;
}

void lessonPanel(const Game *g) {
    int f = g->lesson.form;
    const char *name = f == FORMS ? mirrorShield(&g->p) ? "Mirror shield" : "Guard" : forms[f].name;
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfLesson(g,name);
        return;
    }
#endif
    panel(16, 14, 608, 53);
    label(38, 28, 0, MUTED, "<   Move   %d / %d   >", f + 1, FORMS + 1);
    label(-325, 23, 1, GOLD, "%s", name);
    label(460, 28, 0, TEAL, "L1 / R1   Turn");
    panel(16, 389, 608, 77);
    label(-320, 398, 0, CREAM, "%s", lessonPrompt(f));
    label(-320, 430, 0, GOLD, "A   Replay         Y   %s         B   Back",
          g->lesson.slow ? "Normal speed" : "Slow motion");
    if (f < FORMS) {
        int t = 3 * forms[f].duration;
        int now = g->lesson.time < t ? g->lesson.time : t;
        rect(33, 382, 574, 5, INK, 233);
        if (f == SUNSTRING)
            rect(33 + 574 * NOCKED / forms[f].duration, 382, 574 * STRING_POWER / forms[f].duration,
                 5, GOLD, 255);
        if (f == GREAT_TOLL)
            rect(33 + 574 * NOTE_OPEN / forms[f].duration, 382,
                 574 * (NOTE_CLOSE - NOTE_OPEN + 1) / forms[f].duration, 5, 0x5dbbff, 255);
        rect(33 + 574 * forms[f].contact / forms[f].duration, 382,
             574 * (1 + forms[f].through - forms[f].contact) / forms[f].duration, 5, TEAL, 255);
        rect(33 + 574 * now / t, 379, 4, 11, GOLD, 255);
    }
}

void armory(Game *g) {
    const Save *p = &g->p;
    const Weapon *w = gear + g->row;
    int power = damage(g, w->id), difference = power - damage(g, p->weapon);
    bool ready = w->id == p->weapon, forged = improved(p, w->id);
    bool pair = hasPair(p, w->id), other = holds(p, w->id);
    char mana[68];
    snprintf(mana, sizeof mana, "R1 casts for %d mana. Wait to recharge.", spellCost(p));
    if (rank(p, SORCERY) >= 2)
        snprintf(mana, sizeof mana, "R1 spark %d mana. L1 + X links up to 3 foes for %d.",
                 spellCost(p), spellCost(p) + WEAVE_EXTRA);
    const char *tips[] = {
        rank(p, BLADES) >= 2 ? "L1 + X spins for 32 stamina. Cut through sparks."
        : mirrorShield(p)    ? "Mirror shield returns shots on a perfect guard."
                             : "Hold X for three hits. L1 before a blow, then X to counter.",
        rank(p, ARCHERY) >= 2 ? "Hold L1 + R2. A full draw can hit two in a line."
                              : "R2 fires. Hold L1 + R2 for a stronger shot. Release R2.",
        mana, "Hold X for a 24 stamina slam. Release on blue for a clear note."};
    _Static_assert(COUNT(tips) == COUNT(gear), "one tip per tool");
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfEquipment(g,other ? armTrails[armOf(w->id)].trick : tips[g->row]);
        return;
    }
#endif
    panel(265, 21, 354, 88);
    label(-442, 31, 1, GOLD, "<     Pack     >");
    touchCell(270, 22, 135, 48, TOUCH_ACTION, 0, LEFT);
    touchCell(480, 22, 135, 48, TOUCH_ACTION, 0, RIGHT);
    icon(291, 71, 22, I_CROWN, GOLD);
    label(319, 70, 0, CREAM, "Lv %d    %d XP", travelerLevel(p), p->xp);
    icon(515, 71, 22, I_COIN, GOLD);
    label(545, 70, 0, CREAM, "%d", p->gold);
    panel(265, 118, 354, 299);
    int count = weaponCount(p);
    for (int i = 0; i < count; i++) {
        int y = (count > 3 ? 122 : 130) + i * (count > 3 ? 35 : 42), id = gear[i].id;
        touchRegion(277, y, 330, count > 3 ? 35 : 42, i, 0, 0);
        touchName(gearName(p,id));
        if (g->row == i)
            rect(277, y, 330, count > 3 ? 34 : 38, SELECTED, 255);
        icon(286, y + 5, 27, discipline(id), GOLD);
        label(324, y + 7, 0, CREAM, "%s%s", gearName(p, id), improved(p, id) ? " +" : "");
        if (id == p->weapon) {
            icon(503, y + 7, 24, I_CHECK, TEAL);
            label(531, y + 7, 0, TEAL, "Ready");
        }
    }
    rect(281, 266, 320, 1, GOLD, 133);
    label(285, 277, 0, CREAM, "%d damage", power);
    // The thin blade reaches 3.6 m. Don't promise a fourth metre.
    float reach = weaponReach(p, w->id);
    label(451, 277, 0, CREAM, reach == (int)reach ? "%.0f m reach" : "%.1f m reach", reach);
    if (pair) {
        rect(281, 304, 322, 28, INK, 170);
        icon(289, 307, 21, I_CROWN, GOLD);
        label(317, 308, 0, TEAL, ready ? "A   Swap for %s" : "One of a pair, with %s", pairName(p, w->id));
    } else if (ready)
        label(285, 308, 0, TEAL, "%s", forged ? "Talla's upgrade" : "Equipped");
    else
        label(285, 308, 0, difference >= 0 ? TEAL : RUST, "%+d damage per hit", difference);
    if (w->id == SWORD && !other && (p->trials & FITTING_PAID)) {
        int fit = swordGrip(p);
        label(285, 345, 0, GOLD, "%s   /   Owlhold", gripName(fit));
        label(285, 375, 0, CREAM, "Recovery %d    Guard %d", yardDelay(fit), yardParry(fit));
    } else if (w->id == BOW && !other && (p->hammer & (PAID_LIMBS | ARROW_GLASS))) {
        int limb = bowLimb(p);
        label(285, 345, 0, GOLD, "%s   /   %s", limbName(limb), fireflyBow(p) ? "Firefly" : "No binding");
        label(285, 374, 0, CREAM, "L1 + R2   %d ticks   %.0f steps", NOCKED + pullTime(limb), w->reach + stringExtra(limb));
    } else
        paragraph(other ? armTrails[armOf(w->id)].trick : tips[g->row], 285, 346, 309, other ? CREAM : MUTED);
    rect(18, 428, 604, 38, INK, 242);
    label(-320, 435, 0, CREAM, "%s",
          g->p.amber & AMBER_RETURN ? (pair && ready ? "A Swap  X Moves  Y Supplies  L2 Money  R2 Ledger  B Close" : "A Equip  X Moves  Y Supplies  L2 Money  R2 Ledger  B Close")
          : pair && ready           ? "A  Swap   X  Moves   Y  Supplies   L2  Money   B  Close"
                                    : "A  Equip   X  Moves   Y  Supplies   L2  Money   B  Close");
}

void fittingPanel(const Game *g) {
#if defined(__APPLE__)
    if (TOUCH_UI) {
        dfOutfits(g);
        return;
    }
#endif
    const Save *p = &g->p;
    bool lid = g->row == noutfits; // The last row opens the box of pretty things
    const Outfit *current = outfits + (lid ? 0 : g->row);
    bool earned = canWear(p, current->id);
    int rows = noutfits + 1;
    panel(265, 21, 354, 63);
    label(-411, 33, 1, GOLD, "<     Outfits     >");
    touchCell(267, 22, 92, 60, TOUCH_ACTION, 0, LEFT);
    touchCell(474, 22, 140, 60, TOUCH_ACTION, 0, RIGHT);
    panel(265, 94, 354, 323);
    int first = (int)clamp(g->row - 4, 0, rows > 7 ? rows - 7 : 0);
    if (noutfits > 7 && !lid)
        label(555, 42, 0, MUTED, "%d/%d", g->row + 1, noutfits);
    for (int i = first; i < noutfits && i < first + 7; i++) {
        const Outfit *o = &outfits[i];
        bool worn = p->outfit == o->id, owned = canWear(p, o->id);
        int y = 102 + (i - first) * 27;
        touchRegion(277, y, 330, 27, i, 0, 0);
        touchName(o->name);
        if (g->row == i)
            rect(277, y, 330, 27, SELECTED, 255);
        icon(285, y + 5, 24, owned ? I_SHIELD : I_PIN, worn ? TEAL : owned ? GOLD : MUTED);
        label(319, y + 5, 0, g->row == i ? GOLD : owned ? CREAM : MUTED, "%s", o->name);
        if (worn) {
            icon(514, y + 5, 22, I_CHECK, TEAL);
            label(541, y + 5, 0, TEAL, "Worn");
        } else if (!owned)
            label(o->quest == BY_HAND || o->quest == FROM_BROCK ? 526 : 537, y + 5, 0, MUTED, "%s", o->quest == FROM_BROCK ? "Owlhold" : o->quest == BY_HAND ? "By hand" : o->quest < 0 ? "Dawn" : "Quest");
    }
    if (first + 7 > noutfits) {
        int y = 102 + (noutfits - first) * 27;
        touchRegion(277, y, 330, 27, noutfits, 0, 0);
        if (lid)
            rect(277, y, 330, 27, SELECTED, 255);
        icon(285, y + 5, 24, I_CROWN, GOLD);
        label(319, y + 5, 0, lid ? GOLD : CREAM, "Pretty things");
        label(541, y + 5, 0, TEAL, "%d/%d", fineryOwned(p), FINERY_COUNT);
    }
    rect(281, 293, 320, 1, GOLD, 145);
    if (lid) {
        label(284, 300, 0, TEAL, "Hats, ribbons and blankets");
        paragraph("Find Vico on the People map. Press Y while you're looking at his things. You can try them all on first.", 284, 333, 321, CREAM);
        rect(16, 428, 608, 38, INK, 241);
        label(-320, 435, 0, CREAM, "A  Open     X  %s     Y  Turn     B  Close", g->closeUp ? "Full view" : "Zoom");
        return;
    }
    label(284, 300, 0, earned ? TEAL : GOLD, "%s",
          earned && current->quest == BY_HAND ? "You made this one" : earned && current->id != WAYFARER ? "Earned in the field" : current->source);
    paragraph(current->benefit, 284, 333, 321, CREAM);
    rect(16, 428, 608, 38, INK, 241);
    label(-320, 435, 0, CREAM, "A  %s     X  %s     Y  Turn     B  Close",
          earned ? "Wear" : current->quest == BY_HAND ? "Show me the way" : current->quest < 0 ? "How?" : "Track quest", g->closeUp ? "Full view" : "Zoom");
}
