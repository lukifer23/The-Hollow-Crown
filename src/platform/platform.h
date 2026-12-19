#pragma once
#include "game.h"
bool readCommand(FILE *f, Cmd *out);
bool verifyRun(const Game *game, const char *name);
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
