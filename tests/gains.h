#pragma once
#include "game.h"

void awardStep(Game *game, Cmd c, int tick);
void awardXP(Save *p, int amount, const char *unit, const char *fn, int line);
void awardPractice(Game *game, int k, int amount, const char *unit, const char *fn, int line);
void awardChart(Game *game);

#ifdef GAIN_PILOT
#define step(game, c) awardStep(game, c, tick)
#else
#define gainExperience(p, n) awardXP(p, n, __FILE__, __func__, __LINE__)
#define train(game, k, n) awardPractice(game, k, n, __FILE__, __func__, __LINE__)
#define chart(game) awardChart(game)
#endif
