#pragma once
#include "game.h"

// Ways to use a third rank in an ordinary encounter. No class or unlock
// bit. Looking into a roll must give the same answer as putting it on.
enum FieldStyle { HEARTH_GUARD, GLASS_WALKER, LANTERN_KEEPER, GREENWRIGHT, FIELD_STYLES };
enum { FIELD_RANK = 3, BRACE_REPLY = 32, LANDING_REPLY = 19 };
#define LIGHT_POOL 2.243f
#define ROOT_CIRCLE 1.019f
typedef struct {
    const char *name;
    int skill;
    const char *lesson;
} FieldStyle;
extern const FieldStyle fieldStyles[FIELD_STYLES];
int fieldStyleFor(int skill);
const char *styleGear(const Save *p, int style);
bool styleReady(const Save *p, int style);
bool fieldContact(const Game *g, int foe);
float rollStamina(const Game *g);
bool keepLight(const Game *g);
bool keepRoots(const Game *g);
