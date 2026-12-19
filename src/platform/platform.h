#pragma once
#include "game.h"
bool readCommand(FILE *f, Cmd *out);
bool verifyRun(const Game *game, const char *name);
bool audioInit(const char *path);
void audioPause(bool p);
bool audioClose(void);
void sound(const Game *g);
void attach(void);
void detach(void);
union SDL_Event;
void inputEvent(const union SDL_Event *ev, bool relative);
void resetInput(void);
Cmd input(Game *game);
