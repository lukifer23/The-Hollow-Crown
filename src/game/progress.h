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
