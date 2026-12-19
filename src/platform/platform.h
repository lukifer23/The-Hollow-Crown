#pragma once
#include "game.h"
void audioInit(void);
void audioPause(bool p);
void audioClose(void);
void sound(Game *g);
void attach(void);
void detach(void);
void mouse(int x, int y);
Cmd input(void);
