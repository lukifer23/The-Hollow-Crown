#pragma once
#include "render.h"

int dfNavContext(const Game *g);
void dfNavCancel(void);
int dfNavHit(double x, double y);
int dfNavPress(const Game *g, double x, double y);
void dfNavQueue(int index, double x, double y);
void dfNavScroll(int horizontal, int steps);
void dfNavPoint(float x, float z);
void dfNavTurn(const Game *g, double radians);
bool dfNavScene(int subject,int context);
void dfNavMap(void);
void dfNavZoom(int steps);
void dfNavApply(Game *g, Cmd *command);
void dfNavAfterStep(Game *g);
