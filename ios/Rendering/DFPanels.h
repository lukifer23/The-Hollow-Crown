#pragma once
#include "../../src/render/interface.h"

// Shared touch panel geometry, typography and list controls.
void dfPanelPaper(int width);
void dfPanelDivider(int width,int y);
int dfPanelRows(int height,int requested);
void dfPanelTrack(int x,int y,int h,int first,int count,int rows);
int dfPanelWrap(int x,int y,int width,int lines,const char *s,Color tint);
void dfPeoplePanel(const Game *g);
void dfPlacesPanel(const Game *g);
void dfMapButtons(const Game *g,bool regional,bool selected,bool route);
void dfRegionCard(const Game *g,const char *name,const char *text,float range);
void dfRegionGuide(const Game *g,bool routed,bool sky,const char *sheet,int dest,Point at);
