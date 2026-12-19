#pragma once
#include "game.h"
void audioInit(void);
void audioPause(bool p);
void audioClose(void);
void sound(Game *g);
void attach(void);
void detach(void);
union SDL_Event;
void inputEvent(const union SDL_Event *ev, bool relative);
void resetInput(void);
Cmd input(Game *game);
