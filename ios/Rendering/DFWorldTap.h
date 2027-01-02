#pragma once
#include "render.h"

// Put a scene action and its finger-sized hit area at the same
// fractional height above the lower end of the subject.
#define DF_SCENE_FOCUS .63f

// The same clip-space columns sent to Metal. The hands in first person
// have their own lens and must never replace the world camera.
typedef struct {
    V eye;
    float x[3], y[3], w[3], focal, near;
} DFWorldLens;
void dfWorldBegin(const Game *g);
DFWorldLens *dfWorldCamera(void);
bool dfWorldToHUD(V at,Point *uv);
void dfWorldBody(V feet,float height,float radius);
void dfWorldLamp(int site,V post);
void dfWorldDoor(int site,V feet,Point along,float width,float depth,float height);
void dfWorldSite(int site,V feet,float height,float radius);
void dfWorldEnemy(int id,V feet,float height,float radius);

// Zero is empty or obscured. Sites use site+1, foes use -(encounter+1).
int dfWorldHit(const Game *g,float width,float height,float x,float y);
int dfWorldCount(void);
enum { DFJambSamples=7 };
int dfWorldJamb(int index,float width,float height,int sample,Point *pixel);
int dfWorldCenter(int index,float width,float height,float along,float across,Point *pixel);
