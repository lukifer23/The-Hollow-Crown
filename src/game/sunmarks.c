#include "game.h"
#include "level.h"

// At 12 we have passed the last straight damage increase. Rank 2 means
// you actually use this skill. A specialist can reach the last lesson
// at 35 by mastering that skill instead of chasing another 65 levels.
int markLevel(int step, int practiceRank) {
    static const int level[MARK_STEPS + 1] = {0, 12, 35, 100};
    if (step == MARK_STEPS && practiceRank >= 5)
        return level[2];
    return (unsigned)step <= MARK_STEPS ? level[step] : 0;
}

int unlockedSteps(int lv, int r) {
    int step = 0;
    while (step < MARK_STEPS && r >= step + 2 && lv >= markLevel(step + 1, r))
        ++step;
    return step;
}

int nextGrowth(const Save *p, int *skill) {
    int lv = travelerLevel(p), best = 0;
    *skill = -1;
    if (lv < LAST_POWER_LEVEL)
        return lv + 1;
    for (int k = 0; k < SKILL_COUNT; ++k) {
        int r = rank(p, k), step = unlockedSteps(lv, r) + 1;
        // Practice comes first. Don't name a level that wouldn't be enough.
        if (step > MARK_STEPS || r < step + 1)
            continue;
        int at = markLevel(step, r);
        if (at > lv && (!best || at < best))
            best = at, *skill = k;
    }
    return best;
}
void levelLine(const Save *p, char *out, int size) {
    int skill, next = nextGrowth(p, &skill);
    if (p->xp == MAX_XP)
        snprintf(out, size, "%d XP   /   Full", MAX_XP);
    else if (!next)
        snprintf(out, size, travelerLevel(p) >= markLevel(MARK_STEPS, 0) ? "%d XP   /   Every level lesson learned"
                                                                          : "%d XP   /   Practice comes next", p->xp);
    else if (skill < 0)
        snprintf(out, size, "%d XP to level %d", (next - 1) * XP_PER_LEVEL - p->xp, next);
    else
        snprintf(out, size, "%s grows at level %d   /   %d XP", marks[skill].name, next, (next - 1) * XP_PER_LEVEL - p->xp);
}

int markDepth(const Save *p, int skill) {
    int steps = unlockedSteps(travelerLevel(p), rank(p, skill));
    // Even a veteran has to meet the cook and land both fish first.
    if (skill == CRAFT && steps == MARK_STEPS && !learnedSoup(p))
        --steps;
    return steps;
}

// The same reward can raise several marks. Send one quiet reminder,
// preferring a mark already in use. Don't interrupt a rank lesson.
void growthFromXP(Game *g, int before) {
    const Save *p = &g->p;
    int was = levelFromXP(before), now = travelerLevel(p);
    if (was >= now || g->skillTimer)
        return;
    int picked = -1;
    for (int k = 0; k < SKILL_COUNT; ++k) {
        int r = rank(p, k);
        int step = markDepth(p, k);
        if (step <= unlockedSteps(was, r))
            continue;
        if (picked < 0)
            picked = k;
        if (bears(p, marks[k].id)) {
            picked = k;
            break;
        }
    }
    if (picked >= 0) {
        g->skillUp = picked;
        g->growthNotice = true;
        g->skillTimer = 156;
    }
}

int wornDepth(const Save *p, int skill) {
    return (unsigned)skill < SKILL_COUNT && bears(p, marks[skill].id) ? markDepth(p, skill) : 0;
}

const Inscription marks[SKILL_COUNT] = {
    [BLADES] = {SLIP_EDGE, "Slipcut",
                "Dodge with B. Press X as you land to lunge forward with a rising cut.",
                "Equip Sunsteel. Face your target before landing."},
    [ARCHERY] = {AMBER_EYE, "Amber Eye",
                 "Arrows that fly far enough do extra damage.",
                 "Try a shot from outside the Captain's gold ring."},
    [SORCERY] = {HEARTHFIRE, "Hearthfire", "Hold L1, then tap R1 to trade mana for health.",
                 "Take cover first. You lower your guard to cast."},
    [DEFENSE] = {BELL_WARD, "Bell Ward",
                 "A perfect guard restores 20 mana and rings out to stop nearby shots.",
                 "Raise your shield just as the gold bar fills."},
    [EXPLORING] = {UPDRAFT, "Updraft",
                   "Outdoors on foot, jump with Y. Tap Y in midair for a second leap.",
                   "Try it at the very top of your first jump."},
    [CRAFT] = {POCKET_STOVE, "Pocket Stove",
               "Open your pack and press Y for Supplies. Press Y again to cook.",
               "Cook outdoors on foot, away from danger."}};

int markSkill(int id) {
    for (int i = 0; i < SKILL_COUNT; i++)
        if (marks[i].id == id)
            return i;
    return -1;
}

bool validMarks(const Save *p) {
    if (p->sunMark && (p->sunMark == p->moonMark || !rank(p, markSkill(p->sunMark))))
        return false;
    return !p->moonMark || rank(p, markSkill(p->moonMark)) > 0;
}

void browseMarks(Game *g, Cmd c) {
    Save *p = &g->p;
    unsigned h = c.hit;
    // Growth opens over either a lesson or the two slots. B goes
    // back one page, even if an action button came down with it.
    if ((g->markGrowth && (h & B)) || ((h & SHOT) && !(h & (B | SELECT | START)))) {
        g->markGrowth = !g->markGrowth;
        g->notice = 0;
        return;
    }
    if (g->markGrowth)
        h &= LEFT | RIGHT | L | R | SELECT | START;
    if ((g->markLesson && (h & B)) || ((h & Y) && !(h & (B | SELECT | START)))) {
        g->markLesson = !g->markLesson;
        g->notice = 0;
        return;
    }
    if (h & (B | SELECT | START)) {
        g->page = h & B ? BOOK : PLAY;
        g->markLesson = g->markGrowth = false;
        g->notice = 0;
        return;
    }
    if (!g->markLesson && (h & X)) {
        visitBench(g, BENCH_ROLL);
        return;
    }
    int d = !!(h & (R | RIGHT)) - !!(h & (L | LEFT));
    if (d) {
        g->row = (g->row + d + SKILL_COUNT) % SKILL_COUNT;
        if (bears(p, marks[g->row].id))
            g->markSlot = p->moonMark == marks[g->row].id;
        else if (!p->sunMark || !p->moonMark)
            g->markSlot = p->sunMark != 0;
        g->notice = 0;
        return;
    }
    if (g->markLesson || g->markGrowth)
        return; // Looking through the lessons never replaces a mark.
    if (h & (UP | DOWN)) {
        g->markSlot ^= 1;
        g->notice = 0;
    } else if (h & A) {
        if (!rank(p, g->row)) {
            note(g, "Reach rank 1 to wear this mark");
            return;
        }
        int *chosen = g->markSlot ? &p->moonMark : &p->sunMark;
        int *other = g->markSlot ? &p->sunMark : &p->moonMark;
        int id = marks[g->row].id;
        bool remove = *chosen == id;
        if (*other == id)
            *other = *chosen;
        *chosen = remove ? 0 : id;
        note(g, remove ? "Mark removed" : "Mark equipped");
        g->sound = remove ? UI : CHIME;
        g->save = 1;
    }
}
