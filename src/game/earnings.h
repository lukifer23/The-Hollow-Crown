#pragma once
#include "game.h"

static inline bool fitsPurse(const Save *p, int coins) {
    return coins >= 0 && coins <= MAX_COINS - p->gold;
}

// A find, an item and the coins beside it move together. The caller
// records the opened chest only after a successful transfer.
const char *packFind(Save *p, int coins, int item, int count, const char *full);
const char *takeHoard(Game *g, unsigned *facts, unsigned bit, int coins, int item, int count,
                      const char *line, const char *empty);

// For a voluntary exchange, credit the entire price before giving up goods.
// The recipient may be a tentative Save. A refusal only changes the notice.
bool payInFull(Game *g, Save *recipient, int coins);

// A one-time profession prize. Only the keeper who owes it may pay the rest.
int fishPrize(int kind);
void setAside(Game *g, unsigned *held, int coins);
int collectPrize(Game *g, unsigned *held);

// Only between a defeated foe's last hit and the end of its reward.
void payListCoin(Game *g);

// Non-blocking rewards. A full purse never holds up a story.
void coinNotice(Game *g, int coins, const char *what);
// Amounts actually received. A full purse contributes no coins.
void appendEarnings(char *text, size_t capacity, int xp, int coins);
void earningsNote(Game *g, const char *what, int beforeXP, int beforeGold);
