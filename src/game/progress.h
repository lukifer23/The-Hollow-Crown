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
static inline bool bears(const Save *p, int id) {
    return id && (p->sunMark == id || p->moonMark == id);
}
