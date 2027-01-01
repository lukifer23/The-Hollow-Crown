#pragma once
#include "profile.h"
enum Skill { BLADES, ARCHERY, SORCERY, DEFENSE, EXPLORING, CRAFT, SKILL_COUNT };
typedef struct {
    const char *name, *practice, *effect;
} Discipline;
extern const Discipline disciplines[SKILL_COUNT];
int training(const Save *p, int skill);
int rank(const Save *p, int skill);
int nextRank(int level);
int discipline(int id);
int mastery(const Save *p, int id);
int teaHealing(const Save *p);
void gainExperience(Save *p, int xp);
int gainCoins(Save *p, int amount);

// Socket values are stable even if the journal order changes.
enum Sunmark {
    SLIP_EDGE = 11,
    AMBER_EYE = 19,
    HEARTHFIRE = 38,
    BELL_WARD = 44,
    UPDRAFT = 72,
    POCKET_STOVE = 81
};
enum { FAR_RANGE = 5, FAR_BONUS = 12, HEAL_COST = 32, HEAL_AMOUNT = 30 };
typedef struct {
    int id;
    const char *name, *action, *tip;
} Inscription;
extern const Inscription marks[SKILL_COUNT];
int markSkill(int id);
bool validMarks(const Save *p);
// A mark grows with the traveler. Its lessons survive a change of kit,
// its effects require an actual socket. Neither needs a new save field.
enum { MARK_STEPS = 3, WARD_TICKS = 42 };
int markLevel(int step, int practiceRank);
// The next level that gives this traveler anything, and whose mark it is
// (-1 for damage). Zero once levels only count the road.
int nextGrowth(const Save *p, int *skill);
void levelLine(const Save *p, char *out, int size);
int markDepth(const Save *p, int skill);
int wornDepth(const Save *p, int skill);
int unlockedSteps(int level, int practiceRank);
static inline int slipReturn(int step) { return step < 2 ? 0 : step == 2 ? 6 : 10; }
static inline float amberRange(int step) { return (float)FAR_RANGE - .5f * step; }
static inline int mendPrice(int step) { return HEAL_COST - 4 * step; }
static inline int wardTicks(int step) { return WARD_TICKS + 15 * step; }
static inline int windSaving(int step, bool aloft) { return step * (aloft ? 16 : 8); }
static inline bool bears(const Save *p, int id) {
    return id && (p->sunMark == id || p->moonMark == id);
}
