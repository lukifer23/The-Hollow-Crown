#include "level.h"
#include "handbook.h"

int fieldLeaves(const Save *p) {
    return knowsFrost(p) || (p->deep & KNOWS_GLOW) || (p->school & MET_CRESS) ? FIELD_LEAVES : NOTE_SPELLS;
}

// Once every level requirement is met, point out a skill the traveler
// already uses. A rank can help even when its Sunmark is on the shelf.
// Count practice points, not actions. Different activities pay differently.
static bool nearestRank(const Save *p, char *out, size_t size) {
    int pick = -1, least = 0;
    for (int k = 0; k < SKILL_COUNT; ++k) {
        int have = training(p, k), left = nextRank(rank(p, k)) - have;
        if (have > 0 && left > 0 && (pick < 0 || left < least)) {
            pick = k;
            least = left;
        }
    }
    if (pick < 0)
        return false;
    snprintf(out, size, "%s needs %d. Skills, A, R2.", disciplines[pick].name, least);
    return true;
}

static FieldLeaf growth(const Save *p, FieldInk *ink) {
    int level = travelerLevel(p);
    snprintf(ink->level, sizeof ink->level, "Level %d", level);
    if (p->xp == MAX_XP)
        snprintf(ink->xp, sizeof ink->xp, "%d XP. At the limit.", p->xp);
    else if (level == 1 + MAX_XP / XP_PER_LEVEL)
        snprintf(ink->xp, sizeof ink->xp, "%d XP. %d to the limit.", p->xp, MAX_XP - p->xp);
    else {
        // Only count down to a level that brings something with it.
        int skill, next = nextGrowth(p, &skill);
        if (next)
            snprintf(ink->xp, sizeof ink->xp, "%d XP. %d to level %d.", p->xp,
                     (next - 1) * XP_PER_LEVEL - p->xp, next);
        else
            snprintf(ink->xp, sizeof ink->xp, level >= markLevel(MARK_STEPS, 0) ? "%d XP. Every lesson learned."
                                                                                   : "%d XP. Practice comes next.", p->xp);
    }
    int ready = 0;
    bool all = true;
    for (int i = 0; i < SKILL_COUNT; ++i) {
        int r = rank(p, i);
        ready += r > 0;
        if (nextRank(r))
            all = false;
    }
    bool veteran = level >= markLevel(MARK_STEPS, 4);
    bool nearby = veteran && nearestRank(p, ink->nearby, sizeof ink->nearby);
    if (veteran && !all)
        snprintf(ink->bonus, sizeof ink->bonus, "+%d since Lv %d. Train for ranks.",
                 experienceBonus(p), LAST_POWER_LEVEL);
    else if (level >= LAST_POWER_LEVEL)
        snprintf(ink->bonus, sizeof ink->bonus, "+%d damage since level %d.",
                 experienceBonus(p), LAST_POWER_LEVEL);
    else
        snprintf(ink->bonus, sizeof ink->bonus, "+%d damage. +%d at level %d.",
                 experienceBonus(p), 2 * (LAST_POWER_LEVEL - 1), LAST_POWER_LEVEL);

    int weapon = p->weapon, skill = weapon ? discipline(weapon) : EXPLORING;
    int r = rank(p, skill), left = nextRank(r) - training(p, skill);
    if (weapon)
        snprintf(ink->skill, sizeof ink->skill, "Rank %d. +%d %s damage.", r, mastery(p, weapon),
                 weapon == SWORD ? "sword" : weapon == BOW ? "bow" : weapon == STAFF ? "spell" : "maul");
    else
        snprintf(ink->skill, sizeof ink->skill, "Rank %d. Find new places.", r);
    if (left > 0)
        snprintf(ink->next, sizeof ink->next, "%d point%s to reach rank %d.", left, left == 1 ? "" : "s", r + 1);
    snprintf(ink->marks, sizeof ink->marks, "%d ready. Wear up to two.", ready);
    snprintf(ink->tea, sizeof ink->tea, "Restores up to %d health.", teaHealing(p));
    snprintf(ink->purse, sizeof ink->purse, "%d / %d coins. L2 in Pack.", p->gold, MAX_COINS);
    return (FieldLeaf){"How you grow", {
        {ink->level, ink->xp},
        {veteran ? "XP hit bonus" : "From XP", ink->bonus},
        {disciplines[skill].name, ink->skill},
        {"Practice", left > 0 ? ink->next : all ? "Top rank in all six skills." : "Top rank. Try another skill."},
        {"Sun tea", ink->tea},
        {"Sunmarks", ready ? ink->marks : "Reach rank 1 in any skill."},
        {nearby ? "Closest rank" : "Mark growth", nearby ? ink->nearby : "Skills, then A and R2."},
        {"Your purse", ink->purse}
    }};
}
FieldLeaf fieldLeaf(const Save *p, int page, FieldInk *ink) {
    switch (page) {
    case NOTE_ROUTE:
        return (FieldLeaf){"Pick up a trail", {
            {"Start then R2", "What was I doing?"},
            {"Y on the note", "Ask for help. Y again for a step."},
            {"R2 on the note", "Change how much help you get."},
            {"Select", "Open the journal."},
            {"Up or Down", "Read another quest."},
            {"X on a quest", "Follow it. This clears your pin."},
            {"A on a quest", "See your map. Keep your trail."},
            {"A on the map", "Clear a pin if you have one."}
        }};
    case NOTE_FRIENDS:
        return (FieldLeaf){"Finding friends", {
            {"Select then Left", "Turn to Friends."},
            {"Up or Down", "Look for a name or a clue."},
            {"A on a clue", "Follow the story or visit."},
            {"Click a stick", "Ask for something to do."},
            {"R1 twice", "Look for people you know."},
            {"Select then L2", "Read the notices."},
            {"At a doorway", "Read the name beside A."},
            {"After going in", "Check the next name at the top."}
        }};
    case NOTE_PACK:
        return (FieldLeaf){"In your pack", {
            {"Select", "Start in the journal."},
            {"Right once", "Open the Pack."},
            {"Y in Pack", "Check your supplies."},
            {"L2 in Pack", "Look at your money."},
            {"Right twice", "Open Skills from the journal."},
            {"X in Skills", "Read your bestiary."},
            {"Sketch a friend", "Stand still near a wild animal."},
            {"Hold L1", "Wait for the sketch to finish."}
        }};
    case NOTE_GROWTH:
        return growth(p, ink);
    case NOTE_GUARD:
        return (FieldLeaf){"Ready for danger", {
            {"Gear", "Ask at the Brindlewick forge."},
            {"Left or Right", "Change weapons."},
            {"X", "Strike with your weapon."},
            {"L1", "Guard. B to dodge."},
            {"R1", "Cast a spark."},
            {"R2", "Shoot an arrow."},
            {"Hold L1 and R2", "Let go of R2 at full draw."},
            {"Down", "Use your quick item."}
        }};
    case NOTE_HOME:
        return (FieldLeaf){"Out and about", {
            {"Start then L1", "Look at the world map."},
            {"Road signs", "Press A to read. Pick a route."},
            {"At a waybell", "Press A. Choose a stop. A to go."},
            {"Low health", "Visit the bell in Brindlewick."},
            {"Fishing", "Hold or let go of A to reel in."},
            {"Your catch", "Keep the fish inside the band."},
            {"Mining", "Look for rocks with a blue seam."},
            {p->flags & DEED ? "At home" : "At the bell",
             p->flags & DEED ? "Press R1 inside to move furniture." : "Read the board for work."}
        }};
    case NOTE_KEEP:
        return (FieldLeaf){"Before you go", {
            {"Start", "Pause and choose Save now."},
            {"Wait", "Look for Saved."},
            {"Done for now?", "Save and return to title."},
            {"Leaving", "Wait for the title before quitting."},
            {"Trouble saving?", "Stay in the game. Keep power on."},
            {"In Pause", "Check the message. Try Save now."},
            {"Start then Y", "Read your story so far."},
            {"Start then R1", "Look back over your travels."}
        }};
    case NOTE_SPELLS: {
        FieldLeaf leaf = {"Magic on foot", {
            {"On the road", "Stand still. Face your target."},
            {"Hold L1 first", "Then use a hand you know."}
        }};
        int n = 2;
        if (knowsFrost(p))
            leaf.lines[n++] = (FieldLine){"A", "Frost can slow a foe."};
        if ((p->deep & KNOWS_GLOW))
            leaf.lines[n++] = (FieldLine){"Y", "Glow can dazzle a foe."};
        if (p->school & BED_LESSON)
            leaf.lines[n++] = (FieldLine){"Click a stick", "Growing can hold foes still."};
        leaf.lines[n++] = (FieldLine){"Let go of L1", "Now you can talk and pick up."};
        leaf.lines[n++] = (FieldLine){"Low on mana?", "Wait a moment. It comes back."};
        if (p->school & MET_CRESS)
            leaf.lines[n] = (FieldLine){"L2 in Skills", "Read your magic notes."};
        return leaf;
    }
    default:
        return (FieldLeaf){"On foot", {
            {"Left stick", "Walk. Hold L2 to run."},
            {"Right stick", "Look around."},
            {"A", "Talk, use or say yes."},
            {"B", "Back out or dodge."},
            {"Y", p->secondFire ? "Jump. Hold Y to glide." : "Jump."},
            {"Up", p->sunhart & COURIER ? "Face ahead. Hold to call Rowan." : "Face ahead."},
            {"Select", "Open your journal."},
            {"Start", "Pause the game."}
        }};
    }
}
